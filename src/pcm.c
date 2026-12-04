#include "pcm.h"

#include <string.h>

void pcm_reset(pcm_state *s) {
    s->phase = 1.0;   // the first sample only becomes prev_l/prev_r, no seam interpolation
    s->prev_l = s->prev_r = 0;
}

size_t pcm_convert(pcm_state *s, const int16_t *in, size_t frames, unsigned rate, unsigned channels,
                   int16_t *out, size_t out_cap) {
    if (rate == 48000 && channels == 2) {
        size_t n = frames > out_cap ? out_cap : frames;
        memcpy(out, in, n * 4);
        return n;
    }
    const double step = (double)rate / 48000.0;
    size_t produced = 0;
    for (size_t i = 0; i < frames; i++) {
        double l, r;
        if (channels == 2) {
            l = in[i * 2] / 32768.0;
            r = in[i * 2 + 1] / 32768.0;
        } else {
            l = r = in[i] / 32768.0;
        }
        while (s->phase < 1.0) {
            if (produced >= out_cap) {
                s->prev_l = l;
                s->prev_r = r;
                return produced;
            }
            double a = s->phase;
            double ol = s->prev_l + (l - s->prev_l) * a;
            double orr = s->prev_r + (r - s->prev_r) * a;
            if (ol > 1) ol = 1;
            if (ol < -1) ol = -1;
            if (orr > 1) orr = 1;
            if (orr < -1) orr = -1;
            out[produced * 2] = (int16_t)(ol * 32767.0 + (ol < 0 ? -0.5 : 0.5));
            out[produced * 2 + 1] = (int16_t)(orr * 32767.0 + (orr < 0 ? -0.5 : 0.5));
            produced++;
            s->phase += step;
        }
        s->phase -= 1.0;
        s->prev_l = l;
        s->prev_r = r;
    }
    return produced;
}
