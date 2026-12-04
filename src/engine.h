/* Playback engine: a queue of Spotify tracks, each resolved to a YouTube copy, downloaded and
   decoded on the console, then pushed into the game's radio at real time. This is the
   console-side source: once the queue starts, nothing is needed from the phone. */
#pragma once
#include <stddef.h>

#include "spotify.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int active;      // the engine owns what the radio plays
    int paused;
    int index;       // 0-based position in the queue, -1 idle
    int total;
    char state[64];  // "Finding the song on YouTube", "Playing", ...
    char title[192];
    char artist[192];
    char cover[512];
    char error[256];
    int pos_ms;      // into the current track
    int len_ms;
} engine_snapshot;

/* One worker thread; call once. */
void engine_start(void);
/* Replaces the queue and starts at index. */
void engine_play(const spotify_track *tracks, int count, int index);
void engine_next(int delta);
void engine_pause(int paused);
void engine_stop(void);
/* 1 = start playing while the song downloads (default), 0 = download and decode it whole first. */
void engine_stream(int on);
engine_snapshot engine_status(void);

#ifdef __cplusplus
}
#endif
