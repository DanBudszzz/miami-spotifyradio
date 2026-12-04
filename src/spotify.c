#include "spotify.h"

#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "http.h"
#include "log.hpp"
#include "pkce.h"
#include "yyjson/yyjson.h"

#define AUTH_HOST "accounts.spotify.com"
#define API_HOST "api.spotify.com"
#define REDIRECT_PATH "/callback"
#define SCOPES "user-read-private user-read-email playlist-read-private playlist-read-collaborative " \
               "user-library-read user-read-playback-state user-modify-playback-state"

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t net_lock = PTHREAD_MUTEX_INITIALIZER;

static char root_dir[256];
static int listen_port = 9201;
static char client_id[96];
static char access_token[2048];
static char refresh_token[2048];
static char scope[512];
static char user_name[128];
static char product[32];
static long long expires_at;   // epoch seconds; 0 = unknown
static int configured, signed_in;
static char state_text[32] = "idle";
static char last_error[256];
static char device_id[128];

static char login_verifier[128];
static char login_state[64];
static long long login_until;

/* ---------------------------------------------------------------- small helpers */

static void set_error(char *err, size_t cap, const char *text) {
    if (err && cap)
        snprintf(err, cap, "%s", text ? text : "");
    if (text && *text)
        snprintf(last_error, sizeof last_error, "%s", text);
}

static void copy(char *dst, size_t cap, const char *src) {
    if (cap)
        snprintf(dst, cap, "%s", src ? src : "");
}

static const char *js(yyjson_val *o, const char *key) {
    const char *s = yyjson_get_str(yyjson_obj_get(o, key));
    return s ? s : "";
}

/* ---------------------------------------------------------------- persistence */

static void auth_path(char *out, size_t cap) { snprintf(out, cap, "%s/auth.json", root_dir); }
static void config_path(char *out, size_t cap) { snprintf(out, cap, "%s/config.json", root_dir); }

static void save_config(void) {
    char path[300], tmp[320];
    config_path(path, sizeof path);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f, "{\"client_id\":\"%s\"}\n", client_id);
    if (fclose(f) == 0) rename(tmp, path);
}

static void save_auth_locked(void) {
    char path[300], tmp[320];
    auth_path(path, sizeof path);
    snprintf(tmp, sizeof tmp, "%s.tmp", path);
    FILE *f = fopen(tmp, "w");
    if (!f) return;
    fprintf(f,
            "{\"access_token\":\"%s\",\"refresh_token\":\"%s\",\"scope\":\"%s\",\"expires_at\":%lld,"
            "\"user\":\"%s\",\"product\":\"%s\"}\n",
            access_token, refresh_token, scope, expires_at, user_name, product);
    if (fclose(f) == 0) rename(tmp, path);
}

static void read_file(const char *path, char *buf, size_t cap) {
    buf[0] = 0;
    FILE *f = fopen(path, "r");
    if (!f) return;
    size_t n = fread(buf, 1, cap - 1, f);
    fclose(f);
    buf[n] = 0;
}

void spotify_init(const char *root, int port) {
    snprintf(root_dir, sizeof root_dir, "%s", root);
    listen_port = port;
    char path[320], body[8192];
    config_path(path, sizeof path);
    read_file(path, body, sizeof body);
    yyjson_doc *d = yyjson_read(body, strlen(body), 0);
    if (d) {
        copy(client_id, sizeof client_id, js(yyjson_doc_get_root(d), "client_id"));
        yyjson_doc_free(d);
    }
    configured = client_id[0] != 0;
    auth_path(path, sizeof path);
    read_file(path, body, sizeof body);
    d = yyjson_read(body, strlen(body), 0);
    if (d) {
        yyjson_val *r = yyjson_doc_get_root(d);
        copy(access_token, sizeof access_token, js(r, "access_token"));
        copy(refresh_token, sizeof refresh_token, js(r, "refresh_token"));
        copy(scope, sizeof scope, js(r, "scope"));
        copy(user_name, sizeof user_name, js(r, "user"));
        copy(product, sizeof product, js(r, "product"));
        yyjson_val *e = yyjson_obj_get(r, "expires_at");
        expires_at = yyjson_is_int(e) ? (long long)yyjson_get_int(e) : 0;
        signed_in = refresh_token[0] != 0;
        yyjson_doc_free(d);
    }
    LOG("spotify: configured=%d signed_in=%d user=\"%s\"", configured, signed_in, user_name);
}

spotify_status spotify_state(void) {
    spotify_status s;
    memset(&s, 0, sizeof s);
    pthread_mutex_lock(&lock);
    s.configured = configured;
    s.signed_in = signed_in;
    s.premium = !strcmp(product, "premium");
    copy(s.user, sizeof s.user, user_name);
    copy(s.product, sizeof s.product, product);
    copy(s.state, sizeof s.state, state_text);
    copy(s.error, sizeof s.error, last_error);
    pthread_mutex_unlock(&lock);
    return s;
}

int spotify_configured(void) {
    pthread_mutex_lock(&lock);
    int v = configured;
    pthread_mutex_unlock(&lock);
    return v;
}

int spotify_set_client_id(const char *id, char *err, size_t errcap) {
    if (!id || strnlen(id, 96) < 16 || strpbrk(id, "\"\\ \t\r\n")) {
        set_error(err, errcap, "That does not look like a Spotify client ID (32 hex characters).");
        return -1;
    }
    pthread_mutex_lock(&lock);
    copy(client_id, sizeof client_id, id);
    configured = 1;
    save_config();
    pthread_mutex_unlock(&lock);
    LOG("spotify: client id stored");
    return 0;
}

const char *spotify_client_id(void) { return client_id; }

int spotify_signed_in(void) {
    pthread_mutex_lock(&lock);
    int v = signed_in;
    pthread_mutex_unlock(&lock);
    return v;
}

const char *spotify_device_id(void) { return device_id; }

/* ---------------------------------------------------------------- tokens */

static int token_post(const char *form, char *err, size_t errcap) {
    http_reply r;
    if (http_request("POST", AUTH_HOST, "/api/token",
                     "Content-Type: application/x-www-form-urlencoded\r\n", form, strlen(form), &r) != 0) {
        set_error(err, errcap, "Could not reach Spotify (accounts.spotify.com).");
        return -1;
    }
    if (r.status != 200) {
        char why[200] = "";
        yyjson_doc *d = yyjson_read(r.body, r.len, 0);
        if (d) {
            yyjson_val *e = yyjson_obj_get(yyjson_doc_get_root(d), "error");
            copy(why, sizeof why, yyjson_is_obj(e) ? js(e, "message") : yyjson_get_str(e));
            yyjson_doc_free(d);
        }
        LOG("spotify: token exchange %d %s", r.status, why);
        set_error(err, errcap, why[0] ? why : "Spotify refused the sign-in (token exchange failed).");
        http_reply_free(&r);
        return -1;
    }
    yyjson_doc *d = yyjson_read(r.body, r.len, 0);
    if (!d) {
        http_reply_free(&r);
        set_error(err, errcap, "Spotify sent an unreadable token.");
        return -1;
    }
    yyjson_val *root = yyjson_doc_get_root(d);
    copy(access_token, sizeof access_token, js(root, "access_token"));
    const char *rt = js(root, "refresh_token");
    if (*rt) copy(refresh_token, sizeof refresh_token, rt);
    const char *sc = js(root, "scope");
    if (*sc) copy(scope, sizeof scope, sc);
    yyjson_val *ex = yyjson_obj_get(root, "expires_in");
    expires_at = time(NULL) + (yyjson_is_int(ex) ? (long long)yyjson_get_int(ex) : 3600);
    signed_in = access_token[0] != 0;
    yyjson_doc_free(d);
    http_reply_free(&r);
    return 0;
}

/* Refresh when the token is missing or under two minutes from expiring. 0 = a usable token is in access_token. */
static int token_locked(char *err, size_t errcap) {
    if (!signed_in || !refresh_token[0]) {
        set_error(err, errcap, "Not signed in to Spotify.");
        return -1;
    }
    if (access_token[0] && expires_at && time(NULL) < expires_at - 120)
        return 0;
    char form[4200], enc[2600];
    sp_url_encode(refresh_token, enc, sizeof enc);
    snprintf(form, sizeof form, "grant_type=refresh_token&refresh_token=%s&client_id=%s", enc, client_id);
    LOG("spotify: refreshing the access token");
    if (token_post(form, err, errcap) != 0) {
        if (!strcmp(last_error, "invalid_grant")) {
            signed_in = 0;
            access_token[0] = refresh_token[0] = 0;
            save_auth_locked();
            set_error(err, errcap, "The Spotify session expired. Sign in again.");
        }
        return -1;
    }
    save_auth_locked();
    return 0;
}

const char *spotify_token(void) {
    pthread_mutex_lock(&lock);
    char err[128];
    if (token_locked(err, sizeof err) != 0) access_token[0] = 0;
    pthread_mutex_unlock(&lock);
    return access_token;
}

/* ---------------------------------------------------------------- API plumbing */

static const char *api_error_text(http_reply *r, char *out, size_t cap) {
    out[0] = 0;
    yyjson_doc *d = yyjson_read(r->body, r->len, 0);
    if (d) {
        yyjson_val *e = yyjson_obj_get(yyjson_doc_get_root(d), "error");
        if (yyjson_is_obj(e)) {
            copy(out, cap, js(e, "message"));
            const char *reason = js(e, "reason");
            if (*reason) snprintf(out + strlen(out), cap - strlen(out), " (%s)", reason);
        } else if (yyjson_is_str(e))
            copy(out, cap, yyjson_get_str(e));
        yyjson_doc_free(d);
    }
    if (!out[0]) snprintf(out, cap, "Spotify answered HTTP %d.", r->status);
    return out;
}

/* One API call with the bearer token; on 401 the token is refreshed once and the call retried.
   path may carry a query. 0 when the status is 2xx. */
static int api(const char *method, const char *path, const char *body, http_reply *r, char *err, size_t errcap) {
    pthread_mutex_lock(&net_lock);
    int rc = -1;
    for (int attempt = 0; attempt < 2; attempt++) {
        char tok[2048];
        pthread_mutex_lock(&lock);
        if (token_locked(err, errcap) != 0) {
            pthread_mutex_unlock(&lock);
            break;
        }
        copy(tok, sizeof tok, access_token);
        pthread_mutex_unlock(&lock);
        char head[2200];
        snprintf(head, sizeof head, "Authorization: Bearer %s\r\n", tok);
        char extra[2300];
        snprintf(extra, sizeof extra, "%s%s", head,
                 body ? "Content-Type: application/json\r\n" : "");
        if (http_request(method, API_HOST, path, extra, body, body ? strlen(body) : 0, r) != 0) {
            set_error(err, errcap, "Could not reach Spotify (api.spotify.com).");
            break;
        }
        if (r->status == 401 && attempt == 0) {
            LOG("spotify: 401, forcing a token refresh");
            http_reply_free(r);
            pthread_mutex_lock(&lock);
            expires_at = 0;
            token_locked(err, errcap);
            pthread_mutex_unlock(&lock);
            continue;
        }
        if (r->status >= 200 && r->status < 300) {
            pthread_mutex_lock(&lock);
            last_error[0] = 0;
            pthread_mutex_unlock(&lock);
            rc = 0;
        } else {
            char why[300];
            api_error_text(r, why, sizeof why);
            set_error(err, errcap, why);
            if (r->status == 403 && strstr(why, "PREMIUM"))
                set_error(err, errcap, "Spotify Premium is needed to control playback from the console.");
            else if (strstr(why, "NO_ACTIVE_DEVICE") || strstr(why, "No active device"))
                set_error(err, errcap, "Nothing is playing on Spotify yet: open Spotify on the phone, press play, then use these controls.");
            LOG("spotify: %s %s -> %d %s", method, path, r->status, why);
        }
        break;
    }
    pthread_mutex_unlock(&net_lock);
    return rc;
}

/* ---------------------------------------------------------------- sign-in */

int spotify_login_url(char *out, size_t cap, char *err, size_t errcap) {
    pthread_mutex_lock(&lock);
    if (!configured) {
        pthread_mutex_unlock(&lock);
        set_error(err, errcap, "A Spotify client ID is needed first (see the setup card).");
        return -1;
    }
    sp_pkce_verifier(login_verifier, 64);
    sp_pkce_verifier(login_state, 24);
    char challenge[64];
    sp_pkce_challenge(login_verifier, challenge, sizeof challenge);
    login_until = time(NULL) + 900;
    char redirect[160], enc_redirect[400], enc_scope[600];
    snprintf(redirect, sizeof redirect, "http://127.0.0.1:%d%s", listen_port, REDIRECT_PATH);
    sp_url_encode(redirect, enc_redirect, sizeof enc_redirect);
    sp_url_encode(SCOPES, enc_scope, sizeof enc_scope);
    int n = snprintf(out, cap,
                     "https://%s/authorize?response_type=code&client_id=%s&redirect_uri=%s&scope=%s"
                     "&state=%s&code_challenge_method=S256&code_challenge=%s&show_dialog=false",
                     AUTH_HOST, client_id, enc_redirect, enc_scope, login_state, challenge);
    copy(state_text, sizeof state_text, "waiting");
    last_error[0] = 0;
    pthread_mutex_unlock(&lock);
    LOG("spotify: sign-in started (state %s)", login_state);
    return n > 0 && (size_t)n < cap ? 0 : -1;
}

int spotify_login_finish(const char *query, char *err, size_t errcap) {
    char code[512], state[64], error[200];
    sp_query_param(query, "code", code, sizeof code);
    sp_query_param(query, "state", state, sizeof state);
    sp_query_param(query, "error", error, sizeof error);
    pthread_mutex_lock(&lock);
    if (error[0]) {
        copy(state_text, sizeof state_text, "idle");
        pthread_mutex_unlock(&lock);
        set_error(err, errcap, !strcmp(error, "access_denied") ? "You cancelled the Spotify sign-in." : error);
        return -1;
    }
    if (!login_verifier[0] || !code[0]) {
        pthread_mutex_unlock(&lock);
        set_error(err, errcap, "This is not a sign-in answer from Spotify. Start the sign-in again.");
        return -1;
    }
    if (time(NULL) > login_until) {
        login_verifier[0] = 0;
        pthread_mutex_unlock(&lock);
        set_error(err, errcap, "The sign-in took too long. Start it again.");
        return -1;
    }
    if (state[0] && strcmp(state, login_state)) {
        pthread_mutex_unlock(&lock);
        set_error(err, errcap, "The sign-in answer does not belong to this console. Start it again.");
        return -1;
    }
    char redirect[160], form[2600], e_code[1100], e_redirect[400], e_verifier[300];
    snprintf(redirect, sizeof redirect, "http://127.0.0.1:%d%s", listen_port, REDIRECT_PATH);
    sp_url_encode(code, e_code, sizeof e_code);
    sp_url_encode(redirect, e_redirect, sizeof e_redirect);
    sp_url_encode(login_verifier, e_verifier, sizeof e_verifier);
    snprintf(form, sizeof form,
             "grant_type=authorization_code&code=%s&redirect_uri=%s&client_id=%s&code_verifier=%s", e_code,
             e_redirect, client_id, e_verifier);
    login_verifier[0] = 0;
    int rc = token_post(form, err, errcap);
    if (rc == 0) save_auth_locked();
    copy(state_text, sizeof state_text, "idle");
    pthread_mutex_unlock(&lock);
    if (rc != 0)
        return -1;
    LOG("spotify: signed in");
    spotify_me(err, errcap);
    return 0;
}

void spotify_logout(void) {
    pthread_mutex_lock(&lock);
    access_token[0] = refresh_token[0] = scope[0] = user_name[0] = product[0] = 0;
    expires_at = 0;
    signed_in = 0;
    device_id[0] = 0;
    char path[300];
    auth_path(path, sizeof path);
    remove(path);
    pthread_mutex_unlock(&lock);
    LOG("spotify: signed out (token file removed)");
}

int spotify_me(char *err, size_t errcap) {
    http_reply r;
    if (api("GET", "/v1/me", NULL, &r, err, errcap) != 0) return -1;
    yyjson_doc *d = yyjson_read(r.body, r.len, 0);
    if (d) {
        yyjson_val *root = yyjson_doc_get_root(d);
        pthread_mutex_lock(&lock);
        copy(user_name, sizeof user_name, js(root, "display_name"));
        if (!user_name[0]) copy(user_name, sizeof user_name, js(root, "id"));
        copy(product, sizeof product, js(root, "product"));
        save_auth_locked();
        pthread_mutex_unlock(&lock);
        yyjson_doc_free(d);
    }
    http_reply_free(&r);
    return 0;
}

/* ---------------------------------------------------------------- library and search */

static void image_of(yyjson_val *images, char *out, size_t cap) {
    out[0] = 0;
    if (!yyjson_is_arr(images) || !yyjson_arr_size(images)) return;
    yyjson_val *img = yyjson_arr_get(images, 0);
    copy(out, cap, js(img, "url"));
}

int spotify_playlists(spotify_playlist *out, int cap, char *err, size_t errcap) {
    int count = 0;
    for (int offset = 0; offset < 100 && count < cap; offset += 50) {
        char path[128];
        snprintf(path, sizeof path, "/v1/me/playlists?limit=50&offset=%d", offset);
        http_reply r;
        if (api("GET", path, NULL, &r, err, errcap) != 0) return -1;
        yyjson_doc *d = yyjson_read(r.body, r.len, 0);
        if (!d) {
            http_reply_free(&r);
            set_error(err, errcap, "Unreadable playlist list.");
            return -1;
        }
        yyjson_val *items = yyjson_obj_get(yyjson_doc_get_root(d), "items");
        size_t n = yyjson_arr_size(items);
        for (size_t i = 0; i < n && count < cap; i++) {
            yyjson_val *p = yyjson_arr_get(items, i);
            if (!p) continue;
            spotify_playlist *dst = &out[count++];
            memset(dst, 0, sizeof *dst);
            copy(dst->id, sizeof dst->id, js(p, "id"));
            copy(dst->name, sizeof dst->name, js(p, "name"));
            copy(dst->owner, sizeof dst->owner, js(yyjson_obj_get(p, "owner"), "display_name"));
            yyjson_val *t = yyjson_obj_get(p, "items");
            if (!yyjson_is_obj(t)) t = yyjson_obj_get(p, "tracks");
            if (yyjson_is_int(yyjson_obj_get(t, "total")))
                dst->tracks = (int)yyjson_get_int(yyjson_obj_get(t, "total"));
            image_of(yyjson_obj_get(p, "images"), dst->image, sizeof dst->image);
        }
        yyjson_doc_free(d);
        http_reply_free(&r);
        if (n < 50) break;
    }
    return count;
}

static void track_of(yyjson_val *t, spotify_track *dst) {
    memset(dst, 0, sizeof *dst);
    copy(dst->uri, sizeof dst->uri, js(t, "uri"));
    copy(dst->title, sizeof dst->title, js(t, "name"));
    yyjson_val *artists = yyjson_obj_get(t, "artists");
    size_t n = yyjson_arr_size(artists);
    for (size_t i = 0; i < n; i++) {
        if (i) strncat(dst->artist, ", ", sizeof dst->artist - strlen(dst->artist) - 1);
        strncat(dst->artist, js(yyjson_arr_get(artists, i), "name"),
                sizeof dst->artist - strlen(dst->artist) - 1);
    }
    yyjson_val *album = yyjson_obj_get(t, "album");
    copy(dst->album, sizeof dst->album, js(album, "name"));
    yyjson_val *duration = yyjson_obj_get(t, "duration_ms");
    if (yyjson_is_int(duration))
        dst->duration_ms = (long)yyjson_get_int(duration);
    image_of(yyjson_obj_get(album, "images"), dst->image, sizeof dst->image);
}

int spotify_search(const char *query, spotify_track *out, int cap, char *err, size_t errcap) {
    char enc[600], path[760];
    sp_url_encode(query, enc, sizeof enc);
    int count = 0;
    /* Spotify caps search at 10 results per call (2026); page until the list is filled. */
    for (int offset = 0; offset < 40 && count < cap; offset += 10) {
        snprintf(path, sizeof path, "/v1/search?type=track&limit=10&offset=%d&q=%s", offset, enc);
        http_reply r;
        if (api("GET", path, NULL, &r, err, errcap) != 0) return count ? count : -1;
        yyjson_doc *d = yyjson_read(r.body, r.len, 0);
        if (!d) {
            http_reply_free(&r);
            if (count) break;
            set_error(err, errcap, "Unreadable search answer.");
            return -1;
        }
        yyjson_val *items = yyjson_obj_get(yyjson_obj_get(yyjson_doc_get_root(d), "tracks"), "items");
        size_t n = yyjson_arr_size(items);
        for (size_t i = 0; i < n && count < cap; i++)
            track_of(yyjson_arr_get(items, i), &out[count++]);
        yyjson_doc_free(d);
        http_reply_free(&r);
        if (n < 10) break;
    }
    return count;
}

/* ---------------------------------------------------------------- player */

static void pick_device(yyjson_val *devices) {
    const char *active = NULL, *first = NULL;
    for (size_t i = 0; i < yyjson_arr_size(devices); i++) {
        yyjson_val *d = yyjson_arr_get(devices, i);
        int restricted = yyjson_get_bool(yyjson_obj_get(d, "is_restricted"));
        const char *id = js(d, "id");
        if (!*id || restricted) continue;
        if (yyjson_get_bool(yyjson_obj_get(d, "is_active"))) {
            active = id;
            break;
        }
        if (!first) first = id;
    }
    const char *chosen = active ? active : first;
    if (chosen) copy(device_id, sizeof device_id, chosen);
}

void spotify_retry_device(void) {
    http_reply r;
    char err[128];
    if (api("GET", "/v1/me/player/devices", NULL, &r, err, sizeof err) != 0) return;
    yyjson_doc *d = yyjson_read(r.body, r.len, 0);
    if (d) {
        pick_device(yyjson_obj_get(yyjson_doc_get_root(d), "devices"));
        yyjson_doc_free(d);
    }
    http_reply_free(&r);
    LOG("spotify: device %s", device_id[0] ? device_id : "(none active)");
}



/* Playlists the user follows are no longer readable through the Web API (403 since Feb 2026);
   their public embed page still carries the first tracks as JSON. */
static int embed_tracks(const char *id, spotify_track *out, int cap, char *err, size_t errcap) {
    char path[256];
    snprintf(path, sizeof path, "/embed/playlist/%s", id);
    http_reply r;
    if (http_request_ex("GET", "open.spotify.com", path, NULL, NULL, 0, 1 << 20, 1, &r) != 0) {
        set_error(err, errcap, "Could not open the playlist page.");
        return -1;
    }
    int count = 0;
    char *mark = strstr(r.body, "id=\"__NEXT_DATA__\"");
    char *from = mark ? strchr(mark, '>') : NULL;
    char *to = from ? strstr(from, "</script>") : NULL;
    yyjson_doc *d = from && to ? yyjson_read(from + 1, (size_t)(to - from - 1), 0) : NULL;
    if (d) {
        yyjson_val *root = yyjson_doc_get_root(d);
        yyjson_val *entity = yyjson_obj_get(
            yyjson_obj_get(yyjson_obj_get(yyjson_obj_get(yyjson_obj_get(root, "props"), "pageProps"), "state"), "data"),
            "entity");
        yyjson_val *list = yyjson_obj_get(entity, "trackList");
        for (size_t i = 0; i < yyjson_arr_size(list) && count < cap; i++) {
            yyjson_val *e = yyjson_arr_get(list, i);
            const char *uri = js(e, "uri");
            if (strncmp(uri, "spotify:track:", 14) != 0) continue;
            spotify_track *dst = &out[count++];
            memset(dst, 0, sizeof *dst);
            copy(dst->uri, sizeof dst->uri, uri);
            copy(dst->title, sizeof dst->title, js(e, "title"));
            copy(dst->artist, sizeof dst->artist, js(e, "subtitle"));
            yyjson_val *duration = yyjson_obj_get(e, "duration");
            if (yyjson_is_int(duration)) dst->duration_ms = (long)yyjson_get_int(duration);
            yyjson_val *art = yyjson_obj_get(e, "coverArt");
            yyjson_val *sources = art ? yyjson_obj_get(art, "sources") : NULL;
            yyjson_val *first = yyjson_arr_size(sources) ? yyjson_arr_get(sources, 0) : NULL;
            if (first) copy(dst->image, sizeof dst->image, js(first, "url"));
        }
        yyjson_doc_free(d);
    }
    http_reply_free(&r);
    if (!count) {
        set_error(err, errcap, "Spotify shares only playlists you own; this one is not readable.");
        return -1;
    }
    return count;
}

int spotify_tracks_in(const char *uri, spotify_track *out, int cap, char *err, size_t errcap) {
    if (!uri || strncmp(uri, "spotify:", 8) != 0) {
        set_error(err, errcap, "Not a Spotify link.");
        return -1;
    }
    const char *rest = uri + 8, *colon = strchr(rest, ':');
    if (!colon) {
        set_error(err, errcap, "Not a Spotify link.");
        return -1;
    }
    char type[24], id[64];
    size_t tn = (size_t)(colon - rest);
    if (tn >= sizeof type) tn = sizeof type - 1;
    memcpy(type, rest, tn); type[tn] = 0;
    snprintf(id, sizeof id, "%s", colon + 1);
    char *q = strchr(id, '?');
    if (q) *q = 0;
    if (strcmp(type, "playlist") == 0 && strcmp(id, "liked") == 0) {
        snprintf(type, sizeof type, "collection");
        snprintf(id, sizeof id, "tracks");
    }
    if (!id[0]) {
        set_error(err, errcap, "The link has no id.");
        return -1;
    }
    if (strcmp(type, "track") == 0) {
        char path[160];
        snprintf(path, sizeof path, "/v1/tracks/%s", id);
        http_reply r;
        if (api("GET", path, NULL, &r, err, errcap) != 0) return -1;
        yyjson_doc *d = yyjson_read(r.body, r.len, 0);
        if (!d) {
            http_reply_free(&r);
            set_error(err, errcap, "Unreadable track answer.");
            return -1;
        }
        if (cap > 0) track_of(yyjson_doc_get_root(d), &out[0]);
        yyjson_doc_free(d);
        http_reply_free(&r);
        return cap > 0 ? 1 : 0;
    }
    if (strcmp(type, "album") == 0) {
        char path[200];
        snprintf(path, sizeof path, "/v1/albums/%s?limit=50", id);
        http_reply r;
        if (api("GET", path, NULL, &r, err, errcap) != 0) return -1;
        yyjson_doc *d = yyjson_read(r.body, r.len, 0);
        if (!d) {
            http_reply_free(&r);
            set_error(err, errcap, "Unreadable album answer.");
            return -1;
        }
        yyjson_val *root = yyjson_doc_get_root(d);
        char image[512] = "";
        image_of(yyjson_obj_get(root, "images"), image, sizeof image);
        yyjson_val *items = yyjson_obj_get(yyjson_obj_get(root, "tracks"), "items");
        int count = 0;
        for (size_t i = 0; i < yyjson_arr_size(items) && count < cap; i++) {
            track_of(yyjson_arr_get(items, i), &out[count]);
            copy(out[count].image, sizeof out[count].image, image);
            count++;
        }
        yyjson_doc_free(d);
        http_reply_free(&r);
        return count;
    }
    if (!strcmp(type, "collection") && !strcmp(id, "tracks")) {
        /* Liked Songs; the page's own id "liked" maps here too. */
        int count = 0;
        for (int offset = 0; offset < 400 && count < cap; offset += 50) {
            char path[128];
            snprintf(path, sizeof path, "/v1/me/tracks?limit=50&offset=%d", offset);
            http_reply r;
            if (api("GET", path, NULL, &r, err, errcap) != 0) return count ? count : -1;
            yyjson_doc *d = yyjson_read(r.body, r.len, 0);
            if (!d) {
                http_reply_free(&r);
                break;
            }
            yyjson_val *items = yyjson_obj_get(yyjson_doc_get_root(d), "items");
            size_t n = yyjson_arr_size(items);
            for (size_t i = 0; i < n && count < cap; i++)
                track_of(yyjson_obj_get(yyjson_arr_get(items, i), "track"), &out[count++]);
            yyjson_doc_free(d);
            http_reply_free(&r);
            if (n < 50) break;
        }
        if (!count) set_error(err, errcap, "No liked songs yet.");
        return count;
    }
    if (strcmp(type, "playlist") != 0) {
        set_error(err, errcap, "Pick a playlist, an album or a song.");
        return -1;
    }
    int count = 0;
    /* Spotify renamed the playlist entries endpoint from /tracks to /items (and the song moved
       from "track" to "item"). It now answers only for playlists the user owns or collaborates on;
       followed ones fall back to the public embed page. */
    for (int offset = 0; offset < 200 && count < cap; offset += 50) {
        char path[220];
        snprintf(path, sizeof path, "/v1/playlists/%s/items?limit=50&offset=%d", id, offset);
        http_reply r;
        if (api("GET", path, NULL, &r, err, errcap) != 0) {
            if (offset == 0) {
                int n = embed_tracks(id, out, cap, err, errcap);
                if (n > 0) { err[0] = 0; return n; }
            }
            return count ? count : -1;
        }
        yyjson_doc *d = yyjson_read(r.body, r.len, 0);
        if (!d) {
            http_reply_free(&r);
            set_error(err, errcap, "Unreadable playlist tracks.");
            return count ? count : -1;
        }
        yyjson_val *items = yyjson_obj_get(yyjson_doc_get_root(d), "items");
        size_t n = yyjson_arr_size(items);
        for (size_t i = 0; i < n && count < cap; i++) {
            yyjson_val *entry = yyjson_arr_get(items, i);
            yyjson_val *t = yyjson_obj_get(entry, "item");
            if (!t) t = yyjson_obj_get(entry, "track");
            if (!t || !strstr(js(t, "uri"), "spotify:track:")) continue;
            track_of(t, &out[count++]);
        }
        yyjson_doc_free(d);
        http_reply_free(&r);
        if (n < 50) break;
    }
    if (!count)
        set_error(err, errcap, "That playlist has no playable songs.");
    return count;
}

int spotify_now_refresh(spotify_now *out) {
    memset(out, 0, sizeof *out);
    if (!spotify_signed_in()) return -1;
    http_reply r;
    char err[200];
    if (api("GET", "/v1/me/player", NULL, &r, err, sizeof err) != 0) {
        copy(out->device, sizeof out->device, last_error);
        return -1;
    }
    if (r.status == 204 || !r.body || !r.len) {
        http_reply_free(&r);
        spotify_retry_device();
        return 0;
    }
    yyjson_doc *d = yyjson_read(r.body, r.len, 0);
    if (!d) {
        http_reply_free(&r);
        return -1;
    }
    yyjson_val *root = yyjson_doc_get_root(d);
    out->valid = 1;
    out->playing = yyjson_get_bool(yyjson_obj_get(root, "is_playing"));
    yyjson_val *pr = yyjson_obj_get(root, "progress_ms");
    if (yyjson_is_int(pr)) out->progress_ms = (int)yyjson_get_int(pr);
    copy(out->device, sizeof out->device, js(yyjson_obj_get(root, "device"), "name"));
    const char *dev_id = js(yyjson_obj_get(root, "device"), "id");
    if (*dev_id) copy(device_id, sizeof device_id, dev_id);
    yyjson_val *item = yyjson_obj_get(root, "item");
    if (yyjson_is_obj(item)) {
        copy(out->title, sizeof out->title, js(item, "name"));
        copy(out->uri, sizeof out->uri, js(item, "uri"));
        yyjson_val *artists = yyjson_obj_get(item, "artists");
        for (size_t i = 0; i < yyjson_arr_size(artists); i++) {
            if (i) strncat(out->artist, ", ", sizeof out->artist - strlen(out->artist) - 1);
            strncat(out->artist, js(yyjson_arr_get(artists, i), "name"),
                    sizeof out->artist - strlen(out->artist) - 1);
        }
        yyjson_val *album = yyjson_obj_get(item, "album");
        copy(out->album, sizeof out->album, js(album, "name"));
        image_of(yyjson_obj_get(album, "images"), out->image, sizeof out->image);
    }
    yyjson_val *ctx = yyjson_obj_get(root, "context");
    if (yyjson_is_obj(ctx))
        copy(out->context, sizeof out->context, js(ctx, "uri"));
    yyjson_doc_free(d);
    http_reply_free(&r);
    return 1;
}

int spotify_play(const char *uri, char *err, size_t errcap) {
    if (!uri || strncmp(uri, "spotify:", 8)) {
        set_error(err, errcap, "Not a Spotify link.");
        return -1;
    }
    if (!device_id[0]) spotify_retry_device();
    char path[200];
    if (device_id[0])
        snprintf(path, sizeof path, "/v1/me/player/play?device_id=%s", device_id);
    else
        snprintf(path, sizeof path, "/v1/me/player/play");
    char body[420];
    if (!strncmp(uri, "spotify:track:", 14))
        snprintf(body, sizeof body, "{\"uris\":[\"%s\"]}", uri);
    else
        snprintf(body, sizeof body, "{\"context_uri\":\"%s\"}", uri);
    http_reply r;
    int rc = api("PUT", path, body, &r, err, errcap);
    http_reply_free(&r);
    if (rc == 0) LOG("spotify: play %s", uri);
    return rc;
}

int spotify_action(const char *what, int volume, char *err, size_t errcap) {
    char path[220];
    const char *method = "POST";
    if (!strcmp(what, "next"))
        snprintf(path, sizeof path, "/v1/me/player/next");
    else if (!strcmp(what, "prev"))
        snprintf(path, sizeof path, "/v1/me/player/previous");
    else if (!strcmp(what, "pause")) {
        method = "PUT";
        snprintf(path, sizeof path, "/v1/me/player/pause");
    } else if (!strcmp(what, "resume")) {
        method = "PUT";
        snprintf(path, sizeof path, "/v1/me/player/play");
    } else if (!strcmp(what, "volume")) {
        method = "PUT";
        int v = volume < 0 ? 0 : volume > 100 ? 100 : volume;
        snprintf(path, sizeof path, "/v1/me/player/volume?volume_percent=%d", v);
    } else {
        set_error(err, errcap, "Unknown player action.");
        return -1;
    }
    if (device_id[0] && strcmp(what, "volume")) {
        size_t used = strlen(path), room = sizeof path - used - 1;
        snprintf(path + used, room, "%sdevice_id=%s", strchr(path, '?') ? "&" : "?", device_id);
    }
    http_reply r;
    int rc = api(method, path, NULL, &r, err, errcap);
    http_reply_free(&r);
    return rc;
}
