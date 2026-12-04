/* Miami SpotifyRadio: service, web page, Spotify account, phone audio ingress and game radio.
   The payload never decodes Spotify audio (Spotify refuses audio keys to third-party clients); the phone
   plays the music and streams PCM to ingest.c. See docs/DRM.md. */
#include "engine.h"
#include "ingest.h"
#include "lang.h"
#include "homeapp.h"
#include "radio_game.h"
#include "spotify.h"
#include "tls.h"
#include "web_ui.h"
#include "bg_jpg.h"
#include "crash.h"
#include "log.hpp"
#include "yyjson/yyjson.h"

#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

static const char *ROOT = "/data/vi-spr";
static const int HTTP_PORT = 9201;
static const int CAST_PORT = 9100;

static std::mutex mutex_;
static std::string uri_, name_, state_, error_, title_, artist_, cover_;
static int volume_ = 100;
static int stream_ = 1;   /* 1 = start while downloading (default), 0 = fetch the whole song first */
static bool paused_ = true;
static spotify_now now_;
static std::atomic<unsigned> device_retry{0};

static void wait_ms(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static int64_t now_ms() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

static std::string quote(const std::string &s) {
    std::string o = "\"";
    const char *h = "0123456789abcdef";
    for (unsigned char c : s) {
        if (c == '"' || c == '\\') {
            o += '\\';
            o += (char)c;
        } else if (c < 32) {
            o += "\\u00";
            o += h[c >> 4];
            o += h[c & 15];
        } else
            o += (char)c;
    }
    return o + '"';
}
static std::string js(yyjson_val *v, const char *k) {
    const char *s = yyjson_get_str(yyjson_obj_get(v, k));
    return s ? s : "";
}
static std::string url_decode(const std::string &s) {
    std::string o;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+')
            o += ' ';
        else if (s[i] == '%' && i + 2 < s.size() && isxdigit((unsigned char)s[i + 1]) && isxdigit((unsigned char)s[i + 2])) {
            o += (char)strtol(s.substr(i + 1, 2).c_str(), nullptr, 16);
            i += 2;
        } else
            o += s[i];
    }
    return o;
}

/* ---------------------------------------------------------------- settings */

static void save_locked() {
    std::string s = "{\"uri\":" + quote(uri_) + ",\"volume\":" + std::to_string(volume_) +
                    ",\"stream\":" + std::to_string(stream_) + ",\"name\":" + quote(name_) + "}";
    std::string path = std::string(ROOT) + "/settings.json";
    FILE *f = fopen((path + ".tmp").c_str(), "w");
    if (!f) return;
    bool ok = fwrite(s.data(), 1, s.size(), f) == s.size();
    if (fclose(f)) ok = false;
    if (ok) rename((path + ".tmp").c_str(), path.c_str());
}
static void load_settings() {
    std::string path = std::string(ROOT) + "/settings.json";
    FILE *f = fopen(path.c_str(), "r");
    if (!f) return;
    char b[4096];
    size_t n = fread(b, 1, sizeof b, f);
    fclose(f);
    yyjson_doc *d = yyjson_read(b, n, 0);
    if (!d) return;
    auto *r = yyjson_doc_get_root(d);
    uri_ = js(r, "uri");
    name_ = js(r, "name");
    auto *v = yyjson_obj_get(r, "volume");
    if (yyjson_is_int(v)) volume_ = std::max(0, std::min(200, (int)yyjson_get_int(v)));
    auto *st = yyjson_obj_get(r, "stream");
    if (yyjson_is_int(st)) stream_ = yyjson_get_int(st) != 0;
    yyjson_doc_free(d);
    radio_station_name("Spotify");
}

/* ---------------------------------------------------------------- actions */

static void set_state(const std::string &s) {
    std::lock_guard<std::mutex> lock(mutex_);
    state_ = s;
}

/* next/prev/pause/resume: Spotify's player API (Premium); a phone connected to the cast port is the fallback
   because the sender maps CMD:NEXT/PREV/TOGGLE to the system media keys. */
static void action(const std::string &what, int value) {
    char err[256] = "";
    if (what == "volume") {
        std::lock_guard<std::mutex> lock(mutex_);
        volume_ = std::max(0, std::min(200, value));
        radio_volume(volume_);
        save_locked();
        return;
    }
    {
        engine_snapshot en = engine_status();
        if (en.active && (what == "next" || what == "prev" || what == "pause" || what == "resume")) {
            if (what == "next") engine_next(1);
            else if (what == "prev") engine_next(-1);
            else engine_pause(what == "pause");
            set_state(engine_status().state);
            LOG("action %s: console-side engine", what.c_str());
            return;
        }
    }
    const char *api_action = what == "resume" ? "resume" : what.c_str();
    if (spotify_signed_in()) {
        if (spotify_action(api_action, value, err, sizeof err) == 0) {
            if (what == "pause") { paused_ = true; set_state(L("Paused")); }
            else if (what == "resume") { paused_ = false; set_state(L("Playing")); }
            return;
        }
    } else {
        snprintf(err, sizeof err, "%s", L("Connect Spotify or the phone to control playback."));
    }
    const char *cmd = what == "next" ? "CMD:NEXT" : what == "prev" ? "CMD:PREV" :
                      what == "pause" ? "CMD:PAUSE" : what == "resume" ? "CMD:PLAY" : nullptr;
    if (cmd && ingest_send(cmd) == 0) {
        LOG("action %s: sent %s to the phone", what.c_str(), cmd);
        if (what == "pause") { paused_ = true; set_state(L("Paused")); }
        else if (what == "resume") { paused_ = false; set_state(L("Playing")); }
        return;
    }
    LOG("action %s failed: %s", what.c_str(), err);
    std::lock_guard<std::mutex> lock(mutex_);
    error_ = err;
}


/* A link as copied from Spotify ("https://open.spotify.com/track/ID?si=...", also the /intl-de/
   form) and a spotify: URI both name the same thing. */
static std::string spotify_uri(const std::string &raw) {
    std::string s = raw;
    size_t q = s.find_first_of("?#");
    if (q != std::string::npos) s = s.substr(0, q);
    while (!s.empty() && (s.back() == ' ' || s.back() == '/')) s.pop_back();
    size_t at = s.find("open.spotify.com/");
    if (at == std::string::npos) return s;
    std::string tail = s.substr(at + 17);
    if (tail.rfind("intl-", 0) == 0) {
        size_t slash = tail.find('/');
        if (slash == std::string::npos) return s;
        tail = tail.substr(slash + 1);
    }
    if (tail.rfind("embed/", 0) == 0) tail = tail.substr(6);
    size_t slash = tail.find('/');
    if (slash == std::string::npos || slash == 0 || slash + 1 >= tail.size()) return s;
    std::string kind = tail.substr(0, slash), id = tail.substr(slash + 1);
    if (kind != "track" && kind != "album" && kind != "playlist") return s;
    if (id.find('/') != std::string::npos) id = id.substr(0, id.find('/'));
    return "spotify:" + kind + ":" + id;
}

static void play_uri(const std::string &raw, const std::string &hint) {
    const std::string uri = spotify_uri(raw);
    if (uri.rfind("spotify:", 0) != 0) {
        std::lock_guard<std::mutex> lock(mutex_);
        error_ = L("Not a Spotify link");
        return;
    }
    char err[256] = "";
    spotify_track *tracks = new (std::nothrow) spotify_track[120];
    int count = tracks && spotify_signed_in() ? spotify_tracks_in(uri.c_str(), tracks, 120, err, sizeof err) : 0;
    if (count > 0) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            uri_ = uri;
            if (!hint.empty()) name_ = hint;
            error_.clear();
            paused_ = false;
            title_.clear();
            artist_.clear();
            cover_.clear();
            save_locked();
        }
        radio_station_name("Spotify");
        engine_play(tracks, count, 0);
        set_state(L("Finding the song on YouTube"));
        LOG("play %s: %d tracks decoded on the console", uri.c_str(), count);
        delete[] tracks;
        return;
    }
    delete[] tracks;
    if (spotify_signed_in()) {
        /* With an account the console does the decoding; a fetch failure is the real error, not a
           missing Spotify Connect device. */
        std::lock_guard<std::mutex> lock(mutex_);
        error_ = err[0] ? err : L("Spotify did not return the songs of that playlist.");
        LOG("play %s: cannot fetch tracks (%s)", uri.c_str(), err);
        return;
    }
    if (spotify_play(uri.c_str(), err, sizeof err) != 0) {
        std::lock_guard<std::mutex> lock(mutex_);
        error_ = err;
        return;
    }
    {
        std::lock_guard<std::mutex> lock(mutex_);
        uri_ = uri;
        if (!hint.empty()) name_ = hint;
        error_.clear();
        paused_ = false;
        save_locked();
    }
    radio_station_name("Spotify");
    paused_ = false;
    set_state(L("Playing"));
    LOG("play %s", uri.c_str());
}

/* ---------------------------------------------------------------- status */

static std::string status() {
    ingest_stats cast = ingest_status();
    spotify_status sp = spotify_state();
    engine_snapshot en = engine_status();
    std::lock_guard<std::mutex> lock(mutex_);
    std::string title = en.active && en.title[0] ? en.title : title_;
    std::string artist = en.active && en.artist[0] ? en.artist : artist_;
    std::string cover = en.active && en.cover[0] ? en.cover : cover_;
    std::string s = "{\"pid\":" + std::to_string(getpid()) + ",\"state\":" + quote(state_) + ",\"title\":" + quote(title) +
                    ",\"artist\":" + quote(artist) + ",\"cover\":" + quote(cover) + ",\"error\":" + quote(error_) +
                    ",\"uri\":" + quote(uri_) + ",\"name\":" + quote(name_) + ",\"volume\":" + std::to_string(volume_) +
                    ",\"stream\":" + (stream_ ? "true" : "false") + ",\"lang\":\"en\",\"paused\":" + (paused_ ? "true" : "false") +
                    ",\"account\":{\"configured\":" + (sp.configured ? "true" : "false") + ",\"signed_in\":" +
                    (sp.signed_in ? "true" : "false") + ",\"premium\":" + (sp.premium ? "true" : "false") + ",\"user\":" +
                    quote(sp.user) + ",\"product\":" + quote(sp.product) + ",\"state\":" + quote(sp.state) + ",\"error\":" +
                    quote(sp.error) + "},\"casting\":{\"listening\":" + (cast.listening ? "true" : "false") +
                    ",\"connected\":" + (cast.connected ? "true" : "false") + ",\"peer\":" + quote(cast.peer) +
                    ",\"rate\":" + std::to_string(cast.rate) + ",\"frames\":" + std::to_string(cast.frames) +
                    ",\"dropped\":" + std::to_string(cast.dropped) + ",\"peak\":" + std::to_string(cast.peak) + ",\"last_ms\":" + std::to_string(cast.last_rx_ms) +
                    "},\"engine\":{\"active\":" + (engine_status().active ? "true" : "false") +
                    ",\"paused\":" + (engine_status().paused ? "true" : "false") +
                    ",\"index\":" + std::to_string(engine_status().index) +
                    ",\"total\":" + std::to_string(engine_status().total) +
                    ",\"state\":" + quote(engine_status().state) +
                    ",\"position\":" + std::to_string(engine_status().pos_ms) +
                    ",\"length\":" + std::to_string(engine_status().len_ms) +
                    "},\"device\":" + quote(spotify_device_id()) + ",\"game\":" + [] { char d[512]; radio_game_diag(d, sizeof d); return std::string(d); }() + "}";
    return s;
}

/* ---------------------------------------------------------------- web plumbing */

static std::string lan_ip() {
    int s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return "";
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(53);
    a.sin_addr.s_addr = htonl(0x08080808);
    std::string ip;
    if (!connect(s, (sockaddr *)&a, sizeof a)) {
        sockaddr_in me{};
        socklen_t l = sizeof me;
        if (!getsockname(s, (sockaddr *)&me, &l) && me.sin_addr.s_addr) {
            char b[INET_ADDRSTRLEN];
            if (inet_ntop(AF_INET, &me.sin_addr, b, sizeof b)) ip = b;
        }
    }
    close(s);
    return ip;
}

static int bind_socket(int type, int port, bool loopback) {
    int fd = socket(AF_INET, type, 0);
    if (fd < 0) return -1;
    int one = 1;
    if (type == SOCK_STREAM) setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    sockaddr_in a{};
    a.sin_family = AF_INET;
    a.sin_port = htons(port);
    a.sin_addr.s_addr = htonl(loopback ? INADDR_LOOPBACK : INADDR_ANY);
    if (bind(fd, (sockaddr *)&a, sizeof a)) {
        close(fd);
        return -1;
    }
    return fd;
}
static bool send_all(int fd, const std::string &s) {
    size_t p = 0;
    while (p < s.size()) {
        ssize_t n = send(fd, s.data() + p, s.size() - p, MSG_NOSIGNAL);
        if (n <= 0) return false;
        p += (size_t)n;
    }
    return true;
}
static void reply(int fd, int code, const char *type, const std::string &body, const char *cache = "no-store") {
    std::string h = "HTTP/1.1 " + std::to_string(code) + (code == 200 ? " OK\r\n" : " Error\r\n") + "Content-Type: " + type +
                    "\r\nContent-Length: " + std::to_string(body.size()) + "\r\nConnection: close\r\nCache-Control: " + cache +
                    "\r\nX-Content-Type-Options: nosniff\r\n\r\n";
    send_all(fd, h);
    send_all(fd, body);
}

/* The OAuth redirect lands here: finish the sign-in and show a page that can be closed. */
static void callback_page(int fd, const std::string &query) {
    char err[300] = "";
    int ok = spotify_login_finish(query.c_str(), err, sizeof err) == 0;
    std::string title = ok ? L("Done") : L("Could not connect");
    std::string msg = ok ? L("Spotify is connected. You can close this page and go back to the radio.")
                         : std::string(err);
    std::string html = "<!doctype html><meta charset=\"utf-8\"><meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
                       "<title>Miami SpotifyRadio</title><style>body{margin:0;min-height:100vh;display:grid;place-items:center;"
                       "background:#0b1a12;color:#eafff3;font:20px/1.5 system-ui,sans-serif}div{max-width:640px;padding:40px;"
                       "border-radius:24px;background:#10281b;border:1px solid #1f5c3d}h1{margin:0 0 10px;color:#1ed760}</style>"
                       "<div><h1>" + title + "</h1><p>" + msg + "</p></div>";
    reply(fd, 200, "text/html; charset=utf-8", html);
}

/* ---------------------------------------------------------------- HTTP */

static void handle(int fd) {
    timeval timeout{3, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout);
    std::string raw;
    char chunk[2048];
    size_t end = std::string::npos;
    while ((end = raw.find("\r\n\r\n")) == std::string::npos) {
        ssize_t n = recv(fd, chunk, sizeof chunk, 0);
        if (n <= 0 || raw.size() + (size_t)n > 16384) return;
        raw.append(chunk, (size_t)n);
    }
    auto first = raw.find("\r\n");
    std::string line = raw.substr(0, first);
    bool get = line.rfind("GET ", 0) == 0, post = line.rfind("POST ", 0) == 0;
    auto space = line.find(' '), space2 = line.find(' ', space + 1);
    if (space == std::string::npos || space2 == std::string::npos) return;
    std::string path = line.substr(space + 1, space2 - space - 1);

    if (get) {
        if (path == "/")
            reply(fd, 200, "text/html; charset=utf-8", WEB_UI);
        else if (path == "/bg.jpg")
            reply(fd, 200, "image/jpeg", std::string((const char *)BG_JPG, sizeof BG_JPG), "public, max-age=86400");
        else if (path == "/logo.png")
            reply(fd, 200, "image/png", app_icon_png(), "public, max-age=86400");
        else if (path == "/app")
            reply(fd, 200, "text/html; charset=utf-8", app_page(lan_ip(), HTTP_PORT));
        else if (path.rfind("/callback", 0) == 0)
            callback_page(fd, path.size() > 9 ? path.substr(9) : "");
        else if (path == "/log" || path == "/log/payload") {
            const char *file = path == "/log" ? "/data/vi-spr/radio.log" : "/data/vi-spr/payload.log";
            std::string body;
            FILE *f = fopen(file, "r");
            if (f) {
                fseek(f, 0, SEEK_END);
                long n = ftell(f);
                long from = n > 128 * 1024 ? n - 128 * 1024 : 0;
                fseek(f, from, SEEK_SET);
                char buf[4096];
                size_t got;
                while ((got = fread(buf, 1, sizeof buf, f)) > 0) body.append(buf, got);
                fclose(f);
            } else
                body = "no log yet";
            reply(fd, 200, "text/plain; charset=utf-8", body);
        }
        else if (path.rfind("/api/qr.svg?text=", 0) == 0)
            reply(fd, 200, "image/svg+xml", qr_svg(url_decode(path.substr(17))), "no-store");
        else if (path == "/api/status")
            reply(fd, 200, "application/json; charset=utf-8", status());
        else if (path.rfind("/api/search?q=", 0) == 0) {
            std::string q = url_decode(path.substr(14));
            if (q.size() > 200) q.resize(200);
            spotify_track tracks[SP_MAX_TRACKS];
            char err[256] = "";
            int n = q.empty() ? 0 : spotify_search(q.c_str(), tracks, SP_MAX_TRACKS, err, sizeof err);
            std::string j = "{\"error\":" + quote(err) + ",\"songs\":[";
            for (int i = 0; i < n; i++) {
                if (i) j += ',';
                j += "{\"uri\":" + quote(tracks[i].uri) + ",\"title\":" + quote(tracks[i].title) + ",\"artist\":" +
                     quote(tracks[i].artist) + ",\"image\":" + quote(tracks[i].image) + "}";
            }
            reply(fd, 200, "application/json; charset=utf-8", j + "]}");
        } else if (path == "/api/account/playlists") {
            spotify_playlist lists[SP_MAX_PLAYLISTS];
            char err[256] = "";
            int n = spotify_playlists(lists, SP_MAX_PLAYLISTS, err, sizeof err);
            std::string j = "{\"error\":" + quote(err) + ",\"playlists\":[";
            j += "{\"id\":\"liked\",\"title\":\"Liked Songs\",\"subtitle\":\"Spotify\",\"tracks\":0,\"image\":\"\"}";
            for (int i = 0; i < n; i++) {
                if (i || n > 0) j += ',';
                j += "{\"id\":" + quote(lists[i].id) + ",\"title\":" + quote(lists[i].name) + ",\"subtitle\":" +
                     quote(lists[i].owner) + ",\"tracks\":" + std::to_string(lists[i].tracks) + ",\"image\":" +
                     quote(lists[i].image) + "}";
            }
            reply(fd, 200, "application/json; charset=utf-8", j + "]}");
        } else
            reply(fd, 404, "text/plain", L("Not found"));
        return;
    }
    if (!post) {
        reply(fd, 405, "text/plain", L("Method not allowed"));
        return;
    }
    size_t length = 0;
    bool marker = false;
    for (size_t p = first + 2; p < end;) {
        auto e = raw.find("\r\n", p);
        auto h = raw.substr(p, e - p);
        if (!strncasecmp(h.c_str(), "Content-Length:", 15)) {
            char *tail = nullptr;
            long n = strtol(h.c_str() + 15, &tail, 10);
            if (n < 0 || n > 8192 || !tail || *tail) {
                reply(fd, 413, "text/plain", L("Request too large"));
                return;
            }
            length = (size_t)n;
        }
        if (!strncasecmp(h.c_str(), "X-VI-SPR:", 9)) {
            auto value = h.substr(9);
            value.erase(0, value.find_first_not_of(" \t"));
            if (value == "1") marker = true;
        }
        p = e + 2;
    }
    if (!marker) {
        reply(fd, 403, "text/plain", L("Header required"));
        return;
    }
    size_t body_at = end + 4;
    while (raw.size() - body_at < length) {
        ssize_t n = recv(fd, chunk, std::min(sizeof chunk, length - (raw.size() - body_at)), 0);
        if (n <= 0) return;
        raw.append(chunk, (size_t)n);
    }
    yyjson_doc *d = yyjson_read(raw.data() + body_at, length, 0);
    if (!d) {
        reply(fd, 400, "text/plain", L("Invalid JSON"));
        return;
    }
    auto *r = yyjson_doc_get_root(d);
    bool valid = false;
    std::string out = "{\"ok\":true}";
    if (path == "/api/client_id") {
        char err[256] = "";
        valid = spotify_set_client_id(js(r, "client_id").c_str(), err, sizeof err) == 0;
        if (!valid) out = "{\"error\":" + quote(err) + "}";
    } else if (path == "/api/account/login") {
        char url[1200], err[256] = "";
        if (spotify_login_url(url, sizeof url, err, sizeof err) == 0) {
            valid = true;
            out = "{\"ok\":true,\"url\":" + quote(url) + "}";
        } else
            out = "{\"error\":" + quote(err) + "}";
    } else if (path == "/api/account/token") {
        char err[256] = "";
        valid = spotify_login_finish(js(r, "query").c_str(), err, sizeof err) == 0;
        if (!valid) out = "{\"error\":" + quote(err) + "}";
    } else if (path == "/api/account/logout") {
        spotify_logout();
        valid = true;
    } else if (path == "/api/load") {
        std::string uri = js(r, "uri");
        if (uri.empty()) uri = "spotify:playlist:" + js(r, "id");
        play_uri(uri, js(r, "name").substr(0, 120));
        valid = true;
    } else if (path == "/api/playnow") {
        play_uri(js(r, "uri"), "");
        valid = true;
    } else if (path == "/api/engine") {
        auto *st = yyjson_obj_get(r, "stream");
        if (yyjson_is_bool(st)) stream_ = yyjson_get_bool(st) ? 1 : 0;
        else if (yyjson_is_int(st)) stream_ = yyjson_get_int(st) != 0;
        engine_stream(stream_);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            save_locked();
        }
        valid = true;
    } else if (path == "/api/action") {
        std::string a = js(r, "action");
        int v = (int)yyjson_get_int(yyjson_obj_get(r, "value"));
        if (a == "next" || a == "prev" || a == "pause" || a == "resume" || a == "volume") {
            action(a, v);
            valid = true;
        }
    }
    yyjson_doc_free(d);
    if (valid)
        reply(fd, 200, "application/json", out);
    else
        reply(fd, 400, "application/json", out == "{\"ok\":true}" ? std::string("{\"error\":\"Bad request\"}") : out);
}

/* ---------------------------------------------------------------- phone + player threads */

/* The station label follows whatever Spotify is playing, so the wheel is right without the station-hop hack. */
static void player() {
    for (;;) {
        if (spotify_signed_in() && !engine_status().active) {
            spotify_now n;
            int r = spotify_now_refresh(&n);
            if (r >= 0) {
                std::lock_guard<std::mutex> lock(mutex_);
                now_ = n;
                if (n.valid) {
                    title_ = n.title;
                    artist_ = n.artist;
                    cover_ = n.image;
                    paused_ = !n.playing;
                    if (!n.title[0]) {
                        error_ = "";
                    }
                } else if (spotify_device_id()[0] == 0) {
                    /* no active device: the page explains what to do */
                }
                if (n.valid && n.title[0]) {
                    radio_track_title(n.title, n.artist);
                    if (n.context[0] && name_.empty()) radio_station_name("Spotify");
                }
            }
        }
        wait_ms(3000);
    }
}

/* Every few seconds: is a phone still feeding us? (the ingest thread owns the socket) */
static void cast_watch() {
    for (;;) {
        ingest_stats s = ingest_status();
        bool signed_in = spotify_signed_in();  /* takes the spotify lock: do it before mutex_ */
        {
            engine_snapshot en = engine_status();
            std::lock_guard<std::mutex> lock(mutex_);
            if (en.active) {
                state_ = en.state;
            } else if (s.connected && s.last_rx_ms >= 0 && s.last_rx_ms < 1500) {
                if (!paused_) state_ = L("Playing");
            } else if (s.connected && s.last_rx_ms > 4000) {
                state_ = L("Waiting for the phone");
            } else if (!s.connected) {
                if (!signed_in)
                    state_ = L("Set up Spotify on the page");
                else
                    state_ = paused_ ? L("Paused") : L("Ready: connect the phone");
            }
        }
        static int64_t beat;
        if (now_ms() > beat) {
            beat = now_ms() + 60000;
            LOG("alive pid %d: http up, cast %s, spotify %s", getpid(),
                s.connected ? "linked" : "idle", signed_in ? "signed in" : "signed out");
        }
        wait_ms(1000);
    }
}

static void announce() {
    std::string ip;
    for (int i = 0; i < 60 && ip.empty(); i++) {
        ip = lan_ip();
        if (ip.empty()) wait_ms(1000);
    }
    std::string msg = ip.empty() ? std::string(L("Miami SpotifyRadio: set up the radio on port 9201"))
                                 : std::string(L("Miami SpotifyRadio: set up at http://")) +
                                       ip + ":9201";
    radio_notify(msg.c_str());
    LOG("%s", msg.c_str());
}

int main() {
    mkdir(ROOT, 0777);
    log_open("/data/vi-spr/radio.log");
    crash_install();
    LOG("start: pid %d", getpid());
    radio_notify(L("Miami SpotifyRadio: starting…"));
    int lock = bind_socket(SOCK_DGRAM, 9118, true);
    if (lock < 0) {
        int s = socket(AF_INET, SOCK_DGRAM, 0);
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_port = htons(9112);
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        for (int i = 0; i < 50 && lock < 0; i++) {
            if (s >= 0 && i % 10 == 0) sendto(s, "quit", 4, 0, (sockaddr *)&a, sizeof a);
            wait_ms(100);
            lock = bind_socket(SOCK_DGRAM, 9118, true);
        }
        if (s >= 0) close(s);
        if (lock < 0) {
            radio_notify(L("Miami SpotifyRadio: another copy is running. Restart the PS5 and send it again."));
            return 1;
        }
    }
    int udp = -1, server = -1;
    for (int i = 0; i < 50 && (udp < 0 || server < 0); i++) {
        if (udp < 0) udp = bind_socket(SOCK_DGRAM, 9112, true);
        if (server < 0) server = bind_socket(SOCK_STREAM, HTTP_PORT, false);
        if (udp < 0 || server < 0) wait_ms(100);
    }
    if (udp < 0 || server < 0) {
        radio_notify(L("Miami SpotifyRadio: ports 9112/9201 are busy. Restart the PS5."));
        return 2;
    }
    if (listen(server, 8)) return 3;

    mkdir("/data/vi-spr/radio", 0777);
    LOG("start: ports bound");
    state_ = L("Getting the radio ready");
    load_settings();
    tls_global_init();
    spotify_init(ROOT, HTTP_PORT);
    if (spotify_signed_in()) {
        char err[128];
        spotify_me(err, sizeof err);
        spotify_retry_device();
    }
    radio_volume(volume_);
    pthread_t game;
    pthread_create(&game, nullptr, radio_game_run, nullptr);
    ingest_start(CAST_PORT);
    engine_stream(stream_);
    engine_start();
    std::thread(player).detach();
    std::thread(cast_watch).detach();
    std::thread(announce).detach();
    std::thread([] { home_app_install(HTTP_PORT); }).detach();
    LOG("Miami SpotifyRadio: HTTP %d, cast %d, Spotify %s", HTTP_PORT, CAST_PORT,
        spotify_signed_in() ? "signed in" : "signed out");

    /* the game's L2/R2 and the phone's own controls arrive on UDP 9112 */
    std::thread([udp] {
        for (;;) {
            char b[128];
            sockaddr_in peer{};
            socklen_t len = sizeof peer;
            ssize_t n = recvfrom(udp, b, sizeof b - 1, 0, (sockaddr *)&peer, &len);
            if (n <= 0) continue;
            b[n] = 0;
            std::string c = b;
            auto e = c.find_first_of("\r\n");
            if (e != std::string::npos) c.resize(e);
            if (c == "next" || c == "prev" || c == "pause" || c == "resume") {
                char from[32];
                inet_ntop(AF_INET, &peer.sin_addr, from, sizeof from);
                LOG("udp %s:%u: %s", from, ntohs(peer.sin_port), c.c_str());
                action(c, 0);
            }
            else if (c == "quit") {
                LOG("quit requested by a newer instance");
                _exit(0);
            } else if (c.rfind("vol ", 0) == 0)
                action("volume", atoi(c.c_str() + 4));
        }
    }).detach();

    /* Each request gets its own thread with a real stack: mbedTLS certificate verification needs far more
       than the payload's default thread stack, and a slow client must not block the page. */
    for (;;) {
        int client = accept(server, nullptr, nullptr);
        if (client >= 0) {
            pthread_attr_t attr;
            pthread_attr_init(&attr);
            pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
            pthread_attr_setstacksize(&attr, 1 << 20);
            pthread_t t;
            int made = pthread_create(&t, &attr, [](void *p) -> void * {
                    int fd = (int)(intptr_t)p;
                    handle(fd);
                    close(fd);
                    return nullptr;
                }, (void *)(intptr_t)client);
            if (made != 0) {
                LOG("http: request thread failed (%d), handling inline", made);
                handle(client);
                close(client);
            }
            pthread_attr_destroy(&attr);
        } else
            wait_ms(50);
    }
}
