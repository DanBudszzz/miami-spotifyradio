/* The phone's PCM arrives here. One TCP client at a time, on port 9100 by default.

   Wire formats accepted:
     raw    : S16LE interleaved stereo 48 kHz (what ps5-cast-sender already sends)
     framed : "SPR1" + uint32 version, rate, channels, reserved (little endian), then raw S16LE

   The payload mixes it into the game's radio station (radio_pcm_push), so the console never touches
   Spotify's DRM: the phone decodes, the console just plays PCM. */
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int listening;
    int connected;
    char peer[64];
    unsigned rate, channels;
    unsigned long long frames;      // accepted by the game's ring buffer
    unsigned long long dropped;     // the ring was full
    unsigned long long bytes;       // received
    unsigned peak;                  // loudest sample since the client connected, 0 = silence
    int last_rx_ms;                 // since the last byte, -1 = never
} ingest_stats;

void ingest_start(int port);
ingest_stats ingest_status(void);
/* A control line to the phone ("CMD:NEXT"); 0 when sent. */
int ingest_send(const char *line);

#ifdef __cplusplus
}
#endif
