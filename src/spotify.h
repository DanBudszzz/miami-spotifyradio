/* Spotify account (OAuth 2.0 + PKCE, browser pop-up on the console) and the Web API calls the page uses.
   No audio goes through here: Spotify's audio keys are refused to every third-party client, so the phone
   plays and streams PCM to ingest.c. See docs/DRM.md. */
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SP_MAX_PLAYLISTS 64
#define SP_MAX_TRACKS 24

typedef struct {
    char id[64];
    char name[192];
    char owner[128];
    int tracks;
    char image[512];
} spotify_playlist;

typedef struct {
    char uri[96];
    char title[192];
    char artist[192];
    char album[192];
    char image[512];
    long duration_ms;
} spotify_track;

typedef struct {
    int valid;              // an active device answered
    int playing;
    int progress_ms;
    char device[128];
    char title[192];
    char artist[192];
    char album[192];
    char image[512];
    char uri[96];
    char context[192];
} spotify_now;

typedef struct {
    int configured;         // a client id is stored
    int signed_in;
    int premium;
    char user[128];
    char product[32];
    char state[32];         // idle | waiting | ... (the page shows it)
    char error[256];
} spotify_status;

void spotify_init(const char *root, int port);
spotify_status spotify_state(void);
int spotify_configured(void);
int spotify_set_client_id(const char *id, char *err, size_t errcap);
const char *spotify_client_id(void);

/* Starts the sign-in: stores the PKCE verifier and returns the authorize URL to open. */
int spotify_login_url(char *out, size_t cap, char *err, size_t errcap);
/* Finishes it with the query the redirect carried ("code=..&state=..", with or without '?'). */
int spotify_login_finish(const char *query, char *err, size_t errcap);
void spotify_logout(void);

int spotify_signed_in(void);
const char *spotify_token(void);              // refreshed when it is about to expire
int spotify_me(char *err, size_t errcap);
int spotify_playlists(spotify_playlist *out, int cap, char *err, size_t errcap);
/* The tracks of a playlist, album or single track URI, in order (up to cap). */
int spotify_tracks_in(const char *uri, spotify_track *out, int cap, char *err, size_t errcap);
int spotify_search(const char *query, spotify_track *out, int cap, char *err, size_t errcap);
int spotify_now_refresh(spotify_now *out);
int spotify_play(const char *uri, char *err, size_t errcap);
int spotify_action(const char *what, int volume, char *err, size_t errcap);
const char *spotify_device_id(void);
void spotify_retry_device(void);

#ifdef __cplusplus
}
#endif
