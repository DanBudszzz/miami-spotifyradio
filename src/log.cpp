#include "log.hpp"
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static FILE *file;

void log_open(const char *path) {
    pthread_mutex_lock(&lock);
    if (file) fclose(file);
    file = fopen(path, "a");
    pthread_mutex_unlock(&lock);
}

static void stamp(char *out, size_t cap) {
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    snprintf(out, cap, "%02d:%02d:%02d", tm.tm_hour, tm.tm_min, tm.tm_sec);
}

void log_line(const char *fmt, ...) {
    char text[1024], at[16];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    stamp(at, sizeof at);
    pthread_mutex_lock(&lock);
    if (!file) file = fopen("/data/vi-spr/radio.log", "a");
    if (file) {
        fprintf(file, "%s %s\n", at, text);
        fflush(file);
    }
    fprintf(stderr, "%s %s\n", at, text);
    pthread_mutex_unlock(&lock);
}
