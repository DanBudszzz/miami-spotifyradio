#include "engine.h"

#include <pthread.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "log.hpp"
#include "radio_game.h"
#include "ytdl.h"

namespace
{

/* Two threads: the decoder walks the queue and appends whole decoded tracks, the pacer feeds the
   game's ring at real time and pushes silence whenever the buffer runs dry. Silence keeps the
   station selected between tracks, so the game never falls back to its own music. */
constexpr size_t BLOCK = 960;              /* 20 ms at 48 kHz, interleaved stereo */
constexpr int64_t LEAD_US = 150000;        /* how far ahead of the mixer we stay */
constexpr size_t LEAD_SAMPLES = 48000u * 2 * 45; /* decode the next track when 45 s are left */

struct segment {
    std::vector<int16_t> pcm;
    size_t at = 0;
    long id = 0;
    int index = 0;
    bool finished = true;   /* false while a stream is still appending */
    spotify_track meta;
};

std::mutex m;
std::condition_variable_any cv;
std::vector<spotify_track> queue;
std::deque<segment> segs;
size_t queued = 0;              /* samples (interleaved) held by segs */
unsigned epoch = 0;             /* bumped when the queue or the position is replaced */
int decode_from = -1;           /* -1 idle, else the first index to decode */
int decode_total = 0;
bool no_more = false;           /* the decoder finished this epoch */
bool stopping = false;
long segment_id = 0;
engine_snapshot snap;
std::atomic<bool> paused{false};
std::atomic<bool> started{false};
std::atomic<bool> streaming{true};   /* start playing while the song downloads */

int64_t now_us()
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000 + t.tv_nsec / 1000;
}

/* Called with m held. */
void adopt(segment &s)
{
    snap.index = s.index;
    snap.pos_ms = (int)(s.at * 1000 / 48000);
    snap.len_ms = (int)(s.pcm.size() / 2 * 1000 / 48000);
    snprintf(snap.title, sizeof snap.title, "%s", s.meta.title);
    snprintf(snap.artist, sizeof snap.artist, "%s", s.meta.artist);
    snprintf(snap.cover, sizeof snap.cover, "%s", s.meta.image);
    snprintf(snap.state, sizeof snap.state, "%s", s.at < s.pcm.size() / 2 ? "Playing" : "Buffering");
}

void decoder()
{
    for (;;) {
        unsigned e;
        int from, total;
        {
            std::unique_lock<std::mutex> lock(m);
            cv.wait(lock, [] { return decode_from >= 0 || stopping; });
            if (stopping)
                return;
            e = epoch;
            from = decode_from;
            total = decode_total;
            decode_from = -1;
        }

        bool done = true;
        for (int i = from; i < total; i++) {
            {
                std::unique_lock<std::mutex> lock(m);
                cv.wait(lock, [&] { return queued < LEAD_SAMPLES || e != epoch || stopping; });
                if (stopping)
                    return;
                if (e != epoch) {
                    done = false;
                    break;
                }
                if (i >= (int)queue.size()) {
                    done = false;
                    break;
                }
            }
            spotify_track track;
            {
                std::lock_guard<std::mutex> lock(m);
                track = queue[(size_t)i];
                /* The pacer owns the labels; the decoder only announces work the listener is
                   actually waiting for (nothing buffered). */
                if (segs.empty()) {
                    snap.index = i;
                    snap.pos_ms = 0;
                    snap.len_ms = 0;
                    snap.error[0] = 0;
                    snprintf(snap.title, sizeof snap.title, "%s", track.title);
                    snprintf(snap.artist, sizeof snap.artist, "%s", track.artist);
                    snprintf(snap.cover, sizeof snap.cover, "%s", track.image);
                    snprintf(snap.state, sizeof snap.state, "Finding the song on YouTube");
                }
            }
            LOG("engine: %d/%d %s - %s", i + 1, total, track.artist, track.title);

            ytdl_track found;
            std::string error;
            bool ok = ytdl_resolve(track.title, track.artist, track.duration_ms, &found, &error);

            if (ok && streaming.load()) {
                /* The segment exists (and the label shows) before a byte of audio has arrived; the
                   decoder appends as the download progresses, so the song starts after a few
                   hundred kilobytes instead of after the whole file. */
                long id;
                {
                    std::lock_guard<std::mutex> lock(m);
                    if (e != epoch) {
                        done = false;
                        break;
                    }
                    segment s;
                    s.id = ++segment_id;
                    s.index = i;
                    s.finished = false;
                    s.meta = track;
                    id = s.id;
                    segs.push_back(std::move(s));
                    if (segs.size() == 1)
                        snprintf(snap.state, sizeof snap.state, "Buffering");
                    cv.notify_all();
                }
                LOG("engine: %d/%d %s - %s (streaming)", i + 1, total, track.artist, track.title);
                auto append = [&](const int16_t *data, size_t frames) -> bool {
                    std::lock_guard<std::mutex> lock(m);
                    if (e != epoch)
                        return false;
                    for (segment &sg : segs) {
                        if (sg.id != id)
                            continue;
                        sg.pcm.insert(sg.pcm.end(), data, data + frames * 2);
                        queued += frames * 2;
                        if (&sg == &segs.front())
                            snap.len_ms = (int)(sg.pcm.size() / 2 * 1000 / 48000);
                        cv.notify_all();
                        return true;
                    }
                    return false;
                };
                auto cancellation = [&] { return e != epoch || stopping; };
                bool streamed = ytdl_stream(found, append, cancellation, &error);
                std::lock_guard<std::mutex> lock(m);
                if (e != epoch) {
                    done = false;
                    break;
                }
                for (size_t k = 0; k < segs.size(); k++) {
                    if (segs[k].id != id)
                        continue;
                    segs[k].finished = true;
                    if (!streamed && segs[k].pcm.empty()) {
                        queued -= segs[k].pcm.size();
                        segs.erase(segs.begin() + (long)k);
                        if (segs.empty()) {
                            snprintf(snap.error, sizeof snap.error, "%s", error.c_str());
                            snprintf(snap.state, sizeof snap.state, "Skipped: no YouTube copy");
                        }
                    }
                    break;
                }
                if (!streamed)
                    LOG("engine: stream %s - %s: %s", track.artist, track.title, error.c_str());
                cv.notify_all();
                continue;
            }

            std::vector<int16_t> pcm;
            if (ok) {
                std::lock_guard<std::mutex> lock(m);
                if (e == epoch)
                    snprintf(snap.state, sizeof snap.state, "Downloading");
                if (e != epoch)
                    ok = false;
            }
            if (ok && e == epoch)
                ok = ytdl_song(found, &pcm, &error);

            std::lock_guard<std::mutex> lock(m);
            if (e != epoch) {
                done = false;
                break;
            }
            if (!ok || pcm.empty()) {
                if (segs.empty()) {
                    snprintf(snap.error, sizeof snap.error, "%s", error.c_str());
                    snprintf(snap.state, sizeof snap.state, "Skipped: no YouTube copy");
                }
                LOG("engine: %s - %s: %s", track.artist, track.title, error.c_str());
                cv.notify_all();
                continue;
            }
            segment s;
            s.pcm = std::move(pcm);
            s.id = ++segment_id;
            s.index = i;
            s.meta = track;
            queued += s.pcm.size();
            segs.push_back(std::move(s));
            LOG("engine: decoded %d/%d (%.1f s, %.1f s buffered)", i + 1, total,
                segs.back().pcm.size() / 2 / 48000.0, queued / 2 / 48000.0);
            cv.notify_all();
        }

        {
            std::unique_lock<std::mutex> lock(m);
            if (done && e == epoch) {
                no_more = true;
                cv.notify_all();
            }
            cv.wait(lock, [&] { return e != epoch || stopping; });
            if (stopping)
                return;
        }
    }
}

void pacer()
{
    int16_t silence[BLOCK * 2] = {0};
    long current = -1;
    int64_t due = now_us() - LEAD_US;

    for (;;) {
        std::unique_lock<std::mutex> lock(m);
        if (!snap.active) {
            cv.wait(lock);
            due = now_us() - LEAD_US;
            continue;
        }

        int taken = 0;
        if (paused.load()) {
            taken = radio_pcm_push(silence, BLOCK);
            if (taken > 0) {
                snprintf(snap.state, sizeof snap.state, "Paused");
            }
        } else if (!segs.empty()) {
            segment &s = segs.front();
            if (s.id != current) {
                current = s.id;
                adopt(s);
                radio_track_title(s.meta.title, s.meta.artist);
            }
            size_t left = s.pcm.size() / 2 - s.at;
            if (!left && !s.finished) {
                /* the stream has not reached the next frames yet: keep the station fed */
                taken = radio_pcm_push(silence, BLOCK);
            } else {
                size_t want = left < BLOCK ? left : BLOCK;
                taken = radio_pcm_push(s.pcm.data() + s.at * 2, want);
                if (taken > 0) {
                    s.at += (size_t)taken;
                    snap.pos_ms = (int)(s.at * 1000 / 48000);
                    if (snap.state[0] && strcmp(snap.state, "Playing") != 0)
                        snprintf(snap.state, sizeof snap.state, "Playing");
                    if (s.at >= s.pcm.size() / 2 && s.finished) {
                        queued -= s.pcm.size();
                        segs.pop_front();
                        current = -1;
                        cv.notify_all();
                        if (!segs.empty()) {
                            current = segs.front().id;
                            adopt(segs.front());
                            radio_track_title(segs.front().meta.title, segs.front().meta.artist);
                        }
                        LOG("engine: track done, %zu left", segs.size());
                    }
                }
            }
        } else if (no_more) {
            snap.active = 0;
            snap.index = -1;
            snap.pos_ms = 0;
            snap.len_ms = 0;
            snprintf(snap.state, sizeof snap.state, "Ready");
            LOG("engine: queue finished");
            cv.notify_all();
            continue;
        } else {
            /* the decoder is still working on this track: hold the station with silence */
            taken = radio_pcm_push(silence, BLOCK);
        }

        if (taken <= 0) {
            due = now_us() - LEAD_US;
            cv.wait_for(lock, std::chrono::milliseconds(4));
            continue;
        }
        due += (int64_t)taken * 1000000 / 48000;
        int64_t wait = due - now_us();
        if (wait > 0)
            cv.wait_for(lock, std::chrono::microseconds(wait));
        else if (wait < -250000)
            due = now_us() - LEAD_US;
    }
}

} // namespace

void engine_start(void)
{
    if (started.exchange(true))
        return;
    std::thread(decoder).detach();
    std::thread(pacer).detach();
}

void engine_play(const spotify_track *tracks, int count, int index)
{
    engine_start();
    std::lock_guard<std::mutex> lock(m);
    queue.assign(tracks, tracks + (count > 0 ? count : 0));
    if (queue.empty())
        return;
    if (index < 0 || index >= (int)queue.size())
        index = 0;
    segs.clear();
    queued = 0;
    no_more = false;
    decode_from = index;
    decode_total = (int)queue.size();
    paused = false;
    snap.active = 1;
    snap.paused = 0;
    snap.index = index;
    snap.total = (int)queue.size();
    snap.pos_ms = 0;
    snap.len_ms = 0;
    snap.error[0] = 0;
    snprintf(snap.title, sizeof snap.title, "%s", queue[(size_t)index].title);
    snprintf(snap.artist, sizeof snap.artist, "%s", queue[(size_t)index].artist);
    snprintf(snap.cover, sizeof snap.cover, "%s", queue[(size_t)index].image);
    snprintf(snap.state, sizeof snap.state, "Finding the song on YouTube");
    epoch++;
    cv.notify_all();
    LOG("engine: queue of %d, starting at %d", (int)queue.size(), index);
}

void engine_next(int delta)
{
    std::lock_guard<std::mutex> lock(m);
    if (queue.empty() || !snap.active)
        return;
    int next = snap.index + delta;
    if (next < 0 || next >= (int)queue.size())
        return;
    segs.clear();
    queued = 0;
    no_more = false;
    decode_from = next;
    decode_total = (int)queue.size();
    paused = false;
    snap.paused = 0;
    snap.index = next;
    snap.pos_ms = 0;
    snap.len_ms = 0;
    snap.error[0] = 0;
    epoch++;
    cv.notify_all();
    LOG("engine: skip to %d", next + 1);
}

void engine_pause(int value)
{
    paused = value != 0;
    std::lock_guard<std::mutex> lock(m);
    snap.paused = paused ? 1 : 0;
    if (snap.active)
        snprintf(snap.state, sizeof snap.state, "%s", paused ? "Paused" : "Playing");
    cv.notify_all();
}

void engine_stop(void)
{
    std::lock_guard<std::mutex> lock(m);
    queue.clear();
    segs.clear();
    queued = 0;
    no_more = false;
    decode_from = -1;
    decode_total = 0;
    paused = false;
    snap.active = 0;
    snap.paused = 0;
    snap.index = -1;
    snap.total = 0;
    snap.pos_ms = 0;
    snap.len_ms = 0;
    snprintf(snap.state, sizeof snap.state, "Ready");
    epoch++;
    cv.notify_all();
}

void engine_stream(int on)
{
    streaming = on != 0;
    LOG("engine: %s", streaming.load() ? "stream while downloading" : "download the whole song first");
}

engine_snapshot engine_status(void)
{
    std::lock_guard<std::mutex> lock(m);
    return snap;
}
