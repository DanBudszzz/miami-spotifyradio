#pragma once
/* One log file (/data/vi-spr/radio.log) plus stderr on the host build. */
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
void log_open(const char *path);
void log_line(const char *fmt, ...);
#ifdef __cplusplus
}
#endif
#define LOG(...) log_line(__VA_ARGS__)
