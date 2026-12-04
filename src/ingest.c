#include "ingest.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#include "log.hpp"
#include "pcm.h"
#include "radio_game.h"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int listen_port, client_fd = -1, listening;
static char peer[64];
static unsigned in_rate = 48000, in_channels = 2;
static unsigned long long frames_in, dropped_in, bytes_in;
static unsigned peak_in;
static struct timespec last_rx;

static int now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int)(t.tv_sec * 1000 + t.tv_nsec / 1000000);
}

static void note_rx(void) { clock_gettime(CLOCK_MONOTONIC, &last_rx); }

static int ms_since_last_rx(void) {
    if (!last_rx.tv_sec) return -1;
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int)((t.tv_sec - last_rx.tv_sec) * 1000 + (t.tv_nsec - last_rx.tv_nsec) / 1000000);
}

ingest_stats ingest_status(void) {
    ingest_stats s;
    memset(&s, 0, sizeof s);
    pthread_mutex_lock(&lock);
    s.listening = listening;
    s.connected = client_fd >= 0;
    snprintf(s.peer, sizeof s.peer, "%s", peer);
    s.rate = in_rate;
    s.channels = in_channels;
    s.frames = frames_in;
    s.dropped = dropped_in;
    s.bytes = bytes_in;
    s.peak = peak_in;
    s.last_rx_ms = ms_since_last_rx();
    pthread_mutex_unlock(&lock);
    return s;
}

int ingest_send(const char *line) {
    pthread_mutex_lock(&lock);
    int fd = client_fd;
    int rc = -1;
    if (fd >= 0) {
        char text[128];
        int n = snprintf(text, sizeof text, "%s\n", line);
        rc = send(fd, text, (size_t)n, MSG_NOSIGNAL) == n ? 0 : -1;
    }
    pthread_mutex_unlock(&lock);
    return rc;
}

static pcm_state pcm;

/* ---- one client ------------------------------------------------------------- */

static int read_full(int fd, void *buf, size_t want) {
    size_t got = 0;
    while (got < want) {
        ssize_t n = recv(fd, (char *)buf + got, want - got, 0);
        if (n <= 0) return -1;
        got += (size_t)n;
    }
    return 0;
}

static void serve(int fd) {
    unsigned char head[24];
    ssize_t n = recv(fd, head, 4, MSG_WAITALL);
    if (n != 4) return;
    unsigned rate = 48000, channels = 2;
    size_t extra = 0;
    if (!memcmp(head, "SPR1", 4)) {
        if (read_full(fd, head + 4, 16) != 0) return;
        uint32_t v[4];
        memcpy(v, head + 4, sizeof v);
        rate = v[1];
        channels = v[2];
        if (v[0] != 1 || rate < 8000 || rate > 192000 || (channels != 1 && channels != 2)) {
            LOG("cast: bad header v%u rate %u ch %u", v[0], rate, channels);
            return;
        }
        extra = 0;
    } else {
        /* raw: the first four bytes are already PCM */
        memcpy(head + 20, head, 4);
        extra = 4;
    }
    pthread_mutex_lock(&lock);
    in_rate = rate;
    in_channels = channels;
    pcm_reset(&pcm);
    unsigned long long bytes = 0;
    pthread_mutex_unlock(&lock);
    LOG("cast: client %s, %u Hz %u ch", peer, rate, channels);

    static __thread int16_t inbuf[16384 * 2];
    static __thread int16_t outbuf[20000 * 2];
    size_t have_bytes = extra;
    if (extra) memcpy(inbuf, head + 20, extra);
    for (;;) {
        ssize_t got = recv(fd, (char *)inbuf + have_bytes, sizeof inbuf - have_bytes, 0);
        if (got <= 0) break;
        size_t total = have_bytes + (size_t)got;
        size_t frames = total / 4;              // S16 stereo pairs
        have_bytes = total - frames * 4;
        if (frames) {
            size_t made = pcm_convert(&pcm, inbuf, frames, rate, channels, outbuf, 20000);
            if (made) {
                unsigned pk = 0;
                for (size_t i = 0; i < made * 2; i++) {
                    int v = outbuf[i];
                    if (v < 0) v = -v;
                    if ((unsigned)v > pk) pk = (unsigned)v;
                }
                int pushed = radio_pcm_push(outbuf, made);
                pthread_mutex_lock(&lock);
                if (pk > peak_in) peak_in = pk;
                bytes_in += (unsigned long long)got;
                bytes += (unsigned long long)got;
                if (pushed > 0) {
                    frames_in += (unsigned long long)pushed;
                    if ((size_t)pushed < made) dropped_in += made - (size_t)pushed;
                } else {
                    dropped_in += made;
                }
                pthread_mutex_unlock(&lock);
                note_rx();
            }
        }
        if (have_bytes)
            memmove(inbuf, (char *)inbuf + frames * 4, have_bytes);
    }
    LOG("cast: client gone after %llu bytes", bytes);
}

static void *server(void *unused) {
    (void)unused;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) return NULL;
    int one = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    struct sockaddr_in a;
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_port = htons((uint16_t)listen_port);
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(fd, (struct sockaddr *)&a, sizeof a) || listen(fd, 4)) {
        LOG("cast: port %d busy", listen_port);
        close(fd);
        return NULL;
    }
    pthread_mutex_lock(&lock);
    listening = 1;
    pthread_mutex_unlock(&lock);
    LOG("cast: listening on %d", listen_port);
    for (;;) {
        struct sockaddr_in p;
        socklen_t len = sizeof p;
        int c = accept(fd, (struct sockaddr *)&p, &len);
        if (c < 0) {
            usleep(100000);
            continue;
        }
        char ip[32] = "";
        inet_ntop(AF_INET, &p.sin_addr, ip, sizeof ip);
        pthread_mutex_lock(&lock);
        if (client_fd >= 0) close(client_fd);       // a newer phone takes over
        client_fd = c;
        snprintf(peer, sizeof peer, "%s", ip);
        frames_in = dropped_in = bytes_in = 0;
        peak_in = 0;
        pthread_mutex_unlock(&lock);
        send(c, "CMD:HELLO\n", 10, MSG_NOSIGNAL);
        serve(c);
        pthread_mutex_lock(&lock);
        if (client_fd == c) client_fd = -1;
        pthread_mutex_unlock(&lock);
        close(c);
    }
}

void ingest_start(int port) {
    listen_port = port;
    pthread_t t;
    pthread_create(&t, NULL, server, NULL);
    pthread_detach(t);
}
