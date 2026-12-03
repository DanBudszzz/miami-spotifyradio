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
int radio_game_status(uint32_t values[8]);
void radio_volume(int volume);
int radio_game_diag(char *out,size_t cap);
#ifdef __cplusplus
}
#endif
