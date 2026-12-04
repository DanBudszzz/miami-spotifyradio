#include "ytdl.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <thread>

extern "C" {
#include <libavutil/error.h>
}
#include "decode.h"
#include "log.hpp"
#include "yt/decipher.hpp"
#include "yt/http.hpp"
#include "yt/innertube.hpp"
#include "yt/log.hpp"
#include "yt/types.hpp"

namespace
{

std::string lower(std::string s)
{
    for (char &c : s)
        c = (char)tolower((unsigned char)c);
    return s;
}

std::string fold(const std::string &s)
{
    std::string out;
    out.reserve(s.size());
    bool space = true;
    for (unsigned char c : s) {
        if (isalnum(c))
            out.push_back((char)tolower(c)), space = false;
        else if (!space)
            out.push_back(' '), space = true;
    }
    while (!out.empty() && out.back() == ' ')
        out.pop_back();
    return out;
}

bool has_word(const std::string &text, const char *word)
{
    return text.find(word) != std::string::npos;
}

/* Words that mark a video as something other than the album recording. */
bool is_variant(const std::string &title)
{
    static const char *const words[] = {"karaoke", "cover", "nightcore", "8d",     "slowed",
                                        "reverb",  "remix", "live",    "reaction", "tutorial",
                                        "instrumental", "piano", "acoustic", "mashup", "sped up"};
    for (const char *w : words)
        if (has_word(title, w))
            return true;
    return false;
}

double score(const yt::FeedItem &item, const std::string &title, const std::string &artist, long duration_ms)
{
    std::string want = fold(title), have = fold(item.title);
    std::string who = fold(artist), author = fold(item.author);
    if (want.empty())
        return 0;
    double s = 0;
    if (!who.empty() && (author.find(who) != std::string::npos || who.find(author) != std::string::npos))
        s += 3;
    if (author.find("topic") != std::string::npos)
        s += 1.2;
    /* Share of the title's words that appear in the video's title. */
    int words = 0, hits = 0;
    for (size_t i = 0; i < want.size();) {
        size_t j = want.find(' ', i);
        if (j == std::string::npos)
            j = want.size();
        std::string w = want.substr(i, j - i);
        if (w.size() > 1) {
            words++;
            if (have.find(w) != std::string::npos)
                hits++;
        }
        i = j + 1;
    }
    s += words ? 4.0 * hits / words : 0;
    if (is_variant(have) && !is_variant(want))
        s -= 2.5;
    if (duration_ms > 0 && item.length_s > 0) {
        double diff = item.length_s - duration_ms / 1000.0;
        if (diff < 0)
            diff = -diff;
        s += 2.0 * (diff < 15 ? 1.0 - diff / 15.0 : 0.0);
    }
    return s;
}

/* One descrambler per player JS, kept across tracks: the file is about a megabyte. */
yt::Descrambler &descrambler()
{
    static yt::Descrambler instance;
    return instance;
}
std::string &descrambler_js()
{
    static std::string instance;
    return instance;
}

bool playable_url(const yt::VideoInfo &info, const yt::Format &format, std::string *url, std::string *error)
{
    if (!format.ciphered) {
        *url = format.url;
        return !url->empty();
    }
    if (descrambler_js() != info.player_js_url) {
        if (!descrambler().prepare(info.player_js_url, error))
            return false;
        descrambler_js() = info.player_js_url;
    }
    *url = descrambler().descramble(format.url, format.cipher_s, format.cipher_sp, error);
    return !url->empty();
}


/* The audio format to fetch: Opus first, then the highest bitrate; the same choice ytdl_download makes. */
const yt::Format *best_audio(const yt::VideoInfo &info)
{
    std::vector<const yt::Format *> audio;
    for (const yt::Format &f : info.formats)
        if (yt::is_audio_codec(f.codec) && f.content_length > 0 && f.content_length <= 32 * 1024 * 1024)
            audio.push_back(&f);
    std::sort(audio.begin(), audio.end(), [](const yt::Format *a, const yt::Format *b) {
        int oa = a->codec == yt::Codec::opus ? 0 : 1, ob = b->codec == yt::Codec::opus ? 0 : 1;
        if (oa != ob)
            return oa < ob;
        return a->bitrate > b->bitrate;
    });
    return audio.empty() ? nullptr : audio.front();
}

/* A container being downloaded right now: the decoder blocks in read() until the bytes it asks for
   have arrived, so playback starts as soon as the header and the first packets are there. */
struct StreamFeed {
    std::mutex m;
    std::condition_variable_any cv;
    std::vector<unsigned char> buf;
    size_t pos = 0;
    bool done = false;
    bool failed = false;
    bool cancel = false;
    std::string error;
};

void feed_download(std::shared_ptr<StreamFeed> feed, std::string url, size_t total)
{
    const size_t chunk = 1u << 20;
    size_t got = 0;
    for (int round = 0; round < 400 && got < total; round++) {
        {
            std::lock_guard<std::mutex> lock(feed->m);
            if (feed->cancel)
                break;
        }
        yt::http::Request request;
        request.url = url;
        request.timeout_s = 20;
        request.max_bytes = chunk + 65536;
        char range[64];
        snprintf(range, sizeof range, "bytes=%zu-%zu", got, got + chunk - 1);
        request.headers.push_back({"Range", range});
        yt::http::Response reply = yt::http::perform(request);
        if (!reply.http_ok() && reply.status != 206) {
            std::lock_guard<std::mutex> lock(feed->m);
            feed->error = "audio HTTP " + std::to_string(reply.status);
            feed->failed = true;
            break;
        }
        if (reply.body.empty()) {
            std::lock_guard<std::mutex> lock(feed->m);
            feed->error = "empty audio reply";
            feed->failed = true;
            break;
        }
        {
            std::lock_guard<std::mutex> lock(feed->m);
            feed->buf.insert(feed->buf.end(), reply.body.begin(), reply.body.end());
            got = feed->buf.size();
            feed->cv.notify_all();
        }
        if (reply.status == 200)
            break; /* the server ignored Range: that was the whole file */
        if (reply.body.size() < chunk && got >= total)
            break;
    }
    std::lock_guard<std::mutex> lock(feed->m);
    feed->done = true;
    feed->cv.notify_all();
    LOG("yt: stream %zu/%zu bytes", feed->buf.size(), total);
}

} // namespace

bool ytdl_resolve(const std::string &title, const std::string &artist, long duration_ms, ytdl_track *out,
                  std::string *error)
{
    std::string query = artist.empty() ? title : artist + " " + title;
    yt::InnerTube tube;
    tube.set_timeout(10);
    yt::FeedPage page;
    if (!tube.search(query, &page)) {
        *error = page.error.empty() ? "YouTube did not answer the search" : page.error;
        return false;
    }
    double best = 0;
    const yt::FeedItem *pick = nullptr;
    for (const yt::FeedItem &item : page.items) {
        if (item.video_id.size() != 11 || item.live)
            continue;
        double s = score(item, title, artist, duration_ms);
        if (s > best)
            best = s, pick = &item;
    }
    if (!pick || best < 2.5) {
        *error = "no close match on YouTube";
        return false;
    }
    out->video_id = pick->video_id;
    out->title = pick->title;
    out->artist = pick->author;
    out->duration_ms = duration_ms;
    out->match = best;
    LOG("yt: %s - %s -> %s (%.1f) %s", artist.c_str(), title.c_str(), pick->video_id.c_str(), best,
        pick->title.c_str());
    return true;
}

bool ytdl_download(const std::string &video_id, std::vector<unsigned char> *bytes, std::string *error)
{
    yt::InnerTube tube;
    tube.set_timeout(10);
    std::vector<yt::VideoInfo> variants;
    std::string why;
    if (!tube.player_variants(video_id, &variants, &why)) {
        *error = why.empty() ? "YouTube did not answer the player request" : why;
        return false;
    }
    for (const yt::VideoInfo &info : variants) {
        std::vector<const yt::Format *> audio;
        if (const yt::Format *best = best_audio(info))
            audio.push_back(best);
        for (const yt::Format *f : audio) {
            std::string url;
            if (!playable_url(info, *f, &url, error))
                continue;
            size_t total = (size_t)f->content_length, got = 0;
            const size_t chunk = 2u << 20;
            bytes->clear();
            for (int round = 0; round < 400 && got < total; round++) {
                yt::http::Request request;
                request.url = url;
                request.timeout_s = 60;
                request.max_bytes = chunk + 65536;
                char range[64];
                snprintf(range, sizeof range, "bytes=%zu-%zu", got, got + chunk - 1);
                request.headers.push_back({"Range", range});
                yt::http::Response reply = yt::http::perform(request);
                if (!reply.http_ok() && reply.status != 206) {
                    *error = "audio HTTP " + std::to_string(reply.status);
                    break;
                }
                if (reply.body.empty()) {
                    *error = "empty audio reply";
                    break;
                }
                bytes->insert(bytes->end(), reply.body.begin(), reply.body.end());
                size_t before = got;
                got = bytes->size();
                if (reply.status == 200)
                    break; /* the server ignored Range: that was the whole file */
                if (got <= before)
                    break;
                if (got < total && reply.body.size() < chunk)
                    break;
            }
            LOG("yt: %s itag=%d %.0fs %zu/%zu bytes", video_id.c_str(), f->itag, total / 32768.0,
                bytes->size(), total);
            if (!bytes->empty() && (bytes->size() >= total || (total > bytes->size() && bytes->size() > 65536)))
                return true;
        }
    }
    if (error->empty())
        *error = "YouTube offered no playable audio";
    return false;
}

bool ytdl_decode(const std::vector<unsigned char> &bytes, std::vector<int16_t> *pcm, std::string *error)
{
    pcm->clear();
    if (!decode_audio(bytes, [pcm](const int16_t *data, size_t frames) {
            pcm->insert(pcm->end(), data, data + frames * 2);
            return true;
        }, *error))
        return false;
    if (pcm->empty()) {
        *error = "the audio decoded to nothing";
        return false;
    }
    return true;
}

bool ytdl_song(const ytdl_track &track, std::vector<int16_t> *pcm, std::string *error)
{
    std::vector<unsigned char> bytes;
    if (!ytdl_download(track.video_id, &bytes, error))
        return false;
    return ytdl_decode(bytes, pcm, error);
}

bool ytdl_stream(const ytdl_track &track, const std::function<bool(const int16_t *, size_t)> &sink,
                 const std::function<bool()> &cancellation, std::string *error)
{
    yt::InnerTube tube;
    tube.set_timeout(10);
    std::vector<yt::VideoInfo> variants;
    std::string why;
    if (!tube.player_variants(track.video_id, &variants, &why)) {
        *error = why.empty() ? "YouTube did not answer the player request" : why;
        return false;
    }
    for (const yt::VideoInfo &info : variants) {
        const yt::Format *format = best_audio(info);
        if (!format)
            continue;
        std::string url;
        if (!playable_url(info, *format, &url, error))
            continue;
        auto feed = std::make_shared<StreamFeed>();
        size_t total = (size_t)format->content_length;
        LOG("yt: %s itag=%d %.0fs streaming", track.video_id.c_str(), format->itag, total / 32768.0);
        std::thread(feed_download, feed, url, total).detach();
        auto read = [feed](uint8_t *out, int n) -> int {
            std::unique_lock<std::mutex> lock(feed->m);
            for (;;) {
                if (feed->cancel)
                    return AVERROR_EXIT;
                if (feed->pos < feed->buf.size()) {
                    size_t k = std::min((size_t)n, feed->buf.size() - feed->pos);
                    memcpy(out, feed->buf.data() + feed->pos, k);
                    feed->pos += k;
                    return (int)k;
                }
                if (feed->done)
                    return feed->failed ? AVERROR_EXIT : AVERROR_EOF;
                feed->cv.wait_for(lock, std::chrono::milliseconds(100));
            }
        };
        std::string err;
        LOG("yt: decoding the stream");
        bool ok = decode_audio_stream(read, cancellation, sink, err);
        {
            std::lock_guard<std::mutex> lock(feed->m);
            feed->cancel = true;
            if (feed->failed && err.empty())
                err = feed->error;
        }
        feed->cv.notify_all();
        if (ok)
            return true;
        if (!err.empty())
            *error = err;
        if (cancellation && cancellation())
            return false;
    }
    if (error->empty())
        *error = "YouTube offered no playable audio";
    return false;
}
