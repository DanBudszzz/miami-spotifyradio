/* PCM for the game's radio: any input rate/channel count to 48 kHz S16 stereo. */
#pragma once
#include <stddef.h>
#include <stdint.h>

typedef struct {
    double phase;
    double prev_l, prev_r;
} pcm_state;

void pcm_reset(pcm_state *s);
size_t pcm_convert(pcm_state *s, const int16_t *in, size_t frames, unsigned rate, unsigned channels,
                   int16_t *out, size_t out_cap);
