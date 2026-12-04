/* Spike for the console-side source: search YouTube, download the audio, decode it.
   Usage on the console is fixed-query; prints one line per stage and per second of audio. */
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "log.hpp"
#include "tls.h"
#include "yt/log.hpp"
#include "ytdl.h"

int main(int argc, char **argv)
{
    log_open("/data/vi-spr/spike.log");
    tls_global_init();
    yt::log::open("/data/vi-spr/spike.log");

    std::string artist = "Taylor Davis", title = "A Million Dreams";
    if (argc > 1) {
        std::string all;
        for (int i = 1; i < argc; i++) {
            if (i > 1)
                all += " ";
            all += argv[i];
        }
        size_t dash = all.find(" - ");
        if (dash != std::string::npos) {
            artist = all.substr(0, dash);
            title = all.substr(dash + 3);
        } else {
            title = all;
        }
    }
    printf("spike: query \"%s\" / \"%s\"\n", artist.c_str(), title.c_str());
    fflush(stdout);

    ytdl_track track;
    std::string error;
    if (!ytdl_resolve(title, artist, 0, &track, &error)) {
        printf("spike: resolve failed: %s\n", error.c_str());
        return 1;
    }
    printf("spike: pick %s score %.2f \"%s\"\n", track.video_id.c_str(), track.match, track.title.c_str());
    fflush(stdout);

    std::vector<unsigned char> bytes;
    if (!ytdl_download(track.video_id, &bytes, &error)) {
        printf("spike: download failed: %s\n", error.c_str());
        return 2;
    }
    printf("spike: downloaded %zu bytes\n", bytes.size());
    fflush(stdout);

    std::vector<int16_t> pcm;
    if (!ytdl_decode(bytes, &pcm, &error)) {
        printf("spike: decode failed: %s\n", error.c_str());
        return 3;
    }
    size_t frames = pcm.size() / 2;
    printf("spike: decoded %zu frames (%.1f s)\n", frames, frames / 48000.0);
    for (size_t second = 0; second * 48000 < frames; second++) {
        size_t from = second * 48000, to = from + 48000;
        if (to > frames)
            to = frames;
        unsigned peak = 0;
        double sum = 0;
        for (size_t i = from * 2; i < to * 2; i++) {
            int v = pcm[i];
            if (v < 0)
                v = -v;
            if ((unsigned)v > peak)
                peak = (unsigned)v;
            sum += (double)pcm[i] * pcm[i];
        }
        printf("spike: t=%zus peak=%u rms=%.0f\n", second, peak, sum / (double)((to - from) * 2));
    }
    printf("spike: done\n");
    return 0;
}
