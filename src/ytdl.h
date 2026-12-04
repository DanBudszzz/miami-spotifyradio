/* YouTube as the console-side audio source.

   Spotify refuses audio keys to third-party clients for this account (docs/DRM.md), so the
   payload cannot decode Spotify itself. What it can do is take the track the Spotify Web API
   names, find the same song on YouTube, download it and decode it on the console. The radio
   then receives PCM from the console, not from the phone. */
#pragma once
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

struct ytdl_track {
    std::string title;
    std::string artist;
    std::string video_id;
    long duration_ms = 0; // Spotify's length, 0 when unknown
    double match = 0;     // how well the chosen video scored
};

/* Searches YouTube and picks the video that best matches the Spotify track. */
bool ytdl_resolve(const std::string &title, const std::string &artist, long duration_ms, ytdl_track *out,
                  std::string *error);
/* Downloads the audio track of one video (ranged GETs, up to 32 MiB). */
bool ytdl_download(const std::string &video_id, std::vector<unsigned char> *bytes, std::string *error);
/* Decodes a downloaded container to 48 kHz S16 interleaved stereo. */
bool ytdl_decode(const std::vector<unsigned char> &bytes, std::vector<int16_t> *pcm, std::string *error);
/* resolve + download + decode. */
bool ytdl_song(const ytdl_track &track, std::vector<int16_t> *pcm, std::string *error);
/* Play while it downloads: the sink gets 48 kHz S16 stereo as the frames decode, starting after the
   first few hundred kilobytes. cancellation() is polled while waiting for the network. */
bool ytdl_stream(const ytdl_track &track, const std::function<bool(const int16_t *, size_t)> &sink,
                 const std::function<bool()> &cancellation, std::string *error);
