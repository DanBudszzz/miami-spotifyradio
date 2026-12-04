#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void *radio_game_run(void *unused);
int radio_pcm_push(const int16_t *pcm,size_t frames);
void radio_pcm_flush(void);
void radio_track_title(const char *title,const char *artist);
/* the wheel name of the station (the playlist's title); empty = "YT Music" */
void radio_station_name(const char *name);
int radio_game_status(uint32_t values[8]);
void radio_volume(int volume);
int radio_game_diag(char *out,size_t cap);
/* a PS5 system notification with this text as it is (no prefix) */
void radio_notify(const char *text);
#ifdef __cplusplus
}
#endif
