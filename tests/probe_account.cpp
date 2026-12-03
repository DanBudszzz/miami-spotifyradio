// Host probe for the account features: device-flow sign-in and the answers YouTube gives for the user's playlists.
//   probe-account login <token.json>          shows a TV code, waits for the sign-in, keeps the refresh token
//   probe-account dump  <token.json> <outdir> writes the raw answers of each candidate call to <outdir>
#include "yt/auth.hpp"
#include "yt/http.hpp"
#include "yt/innertube.hpp"
#include <chrono>
#include <cstdio>
#include <string>
#include <thread>
using namespace yt;
static void save(const std::string &path, const std::string &s) { FILE *f = fopen(path.c_str(), "wb"); if (f) { fwrite(s.data(), 1, s.size(), f); fclose(f); } }
int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: %s login|dump token.json [outdir]\n", argv[0]); return 2; }
    std::string cmd = argv[1];
    Auth auth(argv[2]);
    if (cmd == "login") {
        DeviceCode c = auth.begin();
        if (!c.ok()) { fprintf(stderr, "begin: %s\n", c.error.c_str()); return 1; }
        printf("CODE %s URL %s\n", c.user_code.c_str(), c.verification_url.c_str()); fflush(stdout);
        for (int i = 0; i < 360; i++) {
            std::this_thread::sleep_for(std::chrono::seconds(c.interval_s));
            std::string err; Poll p = auth.poll(c, &err);
            if (p == Poll::done) { printf("SIGNED IN\n"); return 0; }
            if (p == Poll::denied || p == Poll::expired || p == Poll::failed) { fprintf(stderr, "poll: %d %s\n", (int)p, err.c_str()); return 1; }
        }
        return 1;
    }
    std::string err;
    if (!auth.refresh(&err)) { fprintf(stderr, "refresh: %s\n", err.c_str()); return 1; }
    std::string out = argc > 3 ? argv[3] : ".";
    std::vector<http::Header> h = { {"Authorization", "Bearer " + auth.access_token()} };
    const char *ua = "Mozilla/5.0 (ChromiumStylePlatform) Cobalt/25.lts.30.1034943-gold (unlike Gecko), Unknown_TV_Unknown_0/Unknown (Unknown, Unknown)";
    const char *vers[] = {"7.20260707.07.00", "7.20260114.12.00"};
    const char *browse[] = {"FEmy_youtube", "FElibrary", "FEplaylist_aggregation", "VLLL", "VLLM", "FEmusic_liked_playlists"};
    for (const char *v : vers) for (const char *b : browse) {
        std::string body = std::string("{\"context\":{\"client\":{\"clientName\":\"TVHTML5\",\"clientVersion\":\"") + v +
            "\",\"hl\":\"es\",\"gl\":\"ES\",\"deviceMake\":\"Sony\",\"deviceModel\":\"PS5\"}},\"browseId\":\"" + b + "\"}";
        auto hh = h; hh.push_back({"User-Agent", ua}); hh.push_back({"Content-Type", "application/json"});
        auto x = http::post_json("https://www.youtube.com/youtubei/v1/browse?key=AIzaSyAO_FJ2SlqU8Q4STEHLGCilw_Y9_11qcW8&prettyPrint=false", hh, body);
        printf("%s %s: %ld %zu %s\n", v, b, x.status, x.body.size(), x.error.c_str());
        save(out + "/tv_" + v + "_" + b + ".json", x.body);
    }
    for (const char *id : {"LM", "PLElbWQxcQEAk", "PLy6dPXcgZKmO-xbiT9HGPATFp7uRK5AZm"}) {
        InnerTube y; y.set_access_token(auth.access_token()); FeedPage p; std::string tok; size_t total = 0;
        for (int i = 0; i < 4; i++) { bool ok = y.playlist(id, &p, tok); total += p.items.size();
            printf("playlist %s page %d: ok %d status %ld items %zu cont %d err %s first %s / %s\n", id, i, ok, y.last_status(), p.items.size(), !p.continuation.empty(), p.error.c_str(),
                   p.items.empty() ? "" : p.items[0].title.c_str(), p.items.empty() ? "" : p.items[0].author.c_str());
            tok = p.continuation; if (tok.empty()) break; }
    }
    return 0;
}
