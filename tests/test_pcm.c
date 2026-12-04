/* The cast path: whatever the phone sends becomes 48 kHz S16 stereo for the game's ring buffer. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pcm.h"

static int failures;
#define CHECK(cond, ...) do { if (!(cond)) { printf("FAIL "); failures++; } else printf("ok   "); printf(__VA_ARGS__); printf("\n"); } while (0)

int main(void) {
    pcm_state s;
    static int16_t in[200000], out[200000];

    /* 48 kHz stereo passes through untouched */
    pcm_reset(&s);
    for (int i = 0; i < 1000; i++) in[i * 2] = (int16_t)(i * 3), in[i * 2 + 1] = (int16_t)(-i * 3);
    size_t n = pcm_convert(&s, in, 1000, 48000, 2, out, 200000);
    CHECK(n == 1000, "48 kHz passthrough: %zu frames", n);
    CHECK(out[0] == 0 && out[1] == 0 && out[1998] == in[1998], "samples unchanged");

    /* 44.1 -> 48 kHz: one second becomes one second */
    pcm_reset(&s);
    for (int i = 0; i < 4410 * 2; i++) in[i] = 0;
    n = pcm_convert(&s, in, 4410, 44100, 2, out, 200000);
    CHECK(n >= 4795 && n <= 4805, "44.1k -> %zu frames for 4410 input", n);

    /* mono is duplicated to both sides */
    pcm_reset(&s);
    for (int i = 0; i < 4800; i++) in[i] = 1234;
    n = pcm_convert(&s, in, 4800, 48000, 1, out, 200000);
    CHECK(n > 4700 && out[4] == 1234 && out[5] == 1234, "mono -> stereo: %zu frames, L=%d R=%d", n, out[4], out[5]);

    /* a sine at 44.1 kHz comes out continuous: no full-scale discontinuity at the buffer seam */
    pcm_reset(&s);
    double peak = 0;
    for (int block = 0; block < 10; block++) {
        for (int i = 0; i < 4410; i++) {
            double v = sin(2 * M_PI * 440.0 * (block * 4410 + i) / 44100.0) * 20000;
            in[i * 2] = (int16_t)v;
            in[i * 2 + 1] = (int16_t)v;
        }
        n = pcm_convert(&s, in, 4410, 44100, 2, out, 200000);
        for (size_t i = 1; i < n; i++) {
            double d = fabs((double)out[i * 2] - out[(i - 1) * 2]);
            if (d > peak) peak = d;
        }
    }
    CHECK(peak < 4000, "seam step at 440 Hz: max delta %.0f (a wrap would be ~40000)", peak);

    printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
