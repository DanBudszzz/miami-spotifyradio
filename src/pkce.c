#include "pkce.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sha256.h"

int os_random(void *buf, size_t n);

const char *sp_b64url(const unsigned char *in, size_t n, char *out, size_t cap) {
    static const char tab[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    size_t o = 0;
    for (size_t i = 0; i < n && o + 4 < cap; i += 3) {
        unsigned v = (unsigned)in[i] << 16;
        if (i + 1 < n) v |= (unsigned)in[i + 1] << 8;
        if (i + 2 < n) v |= in[i + 2];
        out[o++] = tab[(v >> 18) & 63];
        out[o++] = tab[(v >> 12) & 63];
        if (i + 1 < n) out[o++] = tab[(v >> 6) & 63];
        if (i + 2 < n) out[o++] = tab[v & 63];
    }
    out[o] = 0;
    return out;
}

void sp_url_encode(const char *in, char *out, size_t cap) {
    static const char hex[] = "0123456789ABCDEF";
    size_t o = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && o + 4 < cap; p++) {
        if (isalnum(*p) || *p == '-' || *p == '_' || *p == '.' || *p == '~')
            out[o++] = (char)*p;
        else {
            out[o++] = '%';
            out[o++] = hex[*p >> 4];
            out[o++] = hex[*p & 15];
        }
    }
    out[o] = 0;
}

void sp_query_param(const char *query, const char *name, char *out, size_t cap) {
    out[0] = 0;
    if (!query) return;
    const char *q = strchr(query, '?');
    if (q) query = q + 1;
    size_t n = strlen(name);
    for (const char *p = query; *p;) {
        const char *end = strchr(p, '&');
        size_t len = end ? (size_t)(end - p) : strlen(p);
        if (len > n && !strncmp(p, name, n) && p[n] == '=') {
            size_t o = 0;
            for (size_t i = n + 1; i < len && o + 1 < cap; i++) {
                if (p[i] == '%' && i + 2 < len && isxdigit((unsigned char)p[i + 1]) && isxdigit((unsigned char)p[i + 2])) {
                    char h[3] = {p[i + 1], p[i + 2], 0};
                    out[o++] = (char)strtol(h, NULL, 16);
                    i += 2;
                } else if (p[i] == '+')
                    out[o++] = ' ';
                else
                    out[o++] = p[i];
            }
            out[o] = 0;
            return;
        }
        if (!end) break;
        p = end + 1;
    }
}

void sp_pkce_verifier(char *out, size_t n) {
    static const char tab[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
    unsigned char raw[128];
    if (n >= sizeof raw) n = sizeof raw - 1;
    os_random(raw, sizeof raw);
    for (size_t i = 0; i < n; i++) out[i] = tab[raw[i] % (sizeof tab - 1)];
    out[n] = 0;
}

void sp_pkce_challenge(const char *verifier, char *out, size_t cap) {
    unsigned char digest[32];
    sha256(verifier, strlen(verifier), digest);
    sp_b64url(digest, sizeof digest, out, cap);
}
