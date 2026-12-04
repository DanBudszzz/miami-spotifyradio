#include "http.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "log.hpp"
#include "tls.h"

#define USER_AGENT "MiamiSpotifyRadio/0.1 (PS5 payload)"
#define HTTP_MAX_REPLY (8 << 20)

static char *find_header(char *head, const char *name) {
    size_t n = strlen(name);
    for (char *p = head; (p = strchr(p, '\n')); ) {
        p++;
        if (!strncasecmp(p, name, n) && p[n] == ':')
            return p + n + 1;
    }
    return NULL;
}

/* A chunked body in place: "size\r\ndata\r\n...0\r\n\r\n" -> data only. */
static void dechunk(char *body, size_t *len) {
    char *in = body, *out = body, *end = body + *len;
    while (in < end) {
        char *eol = strstr(in, "\r\n");
        if (!eol) break;
        unsigned long size = strtoul(in, NULL, 16);
        in = eol + 2;
        if (size == 0 || in + size > end) break;
        memmove(out, in, size);
        out += size;
        in += size + 2;
    }
    *out = 0;
    *len = (size_t)(out - body);
}

int http_request(const char *method, const char *host, const char *path, const char *headers,
                 const char *body, size_t body_len, http_reply *out) {
    memset(out, 0, sizeof *out);
    out->status = -1;
    char head[4096], body_head[128] = "";
    if (body || (strcmp(method, "POST") && strcmp(method, "PUT"))) {
        if (body)
            snprintf(body_head, sizeof body_head, "Content-Length: %zu\r\n", body_len);
    } else {
        snprintf(body_head, sizeof body_head, "Content-Length: %zu\r\n", body_len);
    }
    int n = snprintf(head, sizeof head,
                     "%s %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: %s\r\nAccept: application/json\r\n"
                     "Connection: close\r\n%s%s\r\n",
                     method, path, host, USER_AGENT, body_head, headers ? headers : "");
    if (n <= 0 || (size_t)n >= sizeof head)
        return -1;

    tls_conn c;
    if (tls_connect(&c, host, "443") != 0) {
        tls_close(&c);
        LOG("http: connect %s failed", host);
        return -1;
    }
    if (tls_write_all(&c, head, (size_t)n) != 0 ||
        (body && body_len && tls_write_all(&c, body, body_len) != 0)) {
        tls_close(&c);
        LOG("http: write %s failed", host);
        return -1;
    }

    size_t len = 0, cap = 16384;
    char *buf = malloc(cap);
    for (int r; buf; len += (size_t)r) {
        if (cap - len < 4096) {
            if (cap >= HTTP_MAX_REPLY) {
                LOG("http: reply from %s over %d MiB", host, HTTP_MAX_REPLY >> 20);
                free(buf);
                buf = NULL;
                break;
            }
            char *p = realloc(buf, cap *= 2);
            if (!p) {
                free(buf);
                buf = NULL;
                break;
            }
            buf = p;
        }
        if ((r = tls_read(&c, buf + len, cap - len - 1)) <= 0)
            break;
    }
    tls_close(&c);
    if (!buf)
        return -1;
    buf[len] = 0;
    char *sep = strstr(buf, "\r\n\r\n");
    if (!sep || sscanf(buf, "HTTP/%*s %d", &out->status) != 1) {
        LOG("http: bad reply from %s", host);
        free(buf);
        out->status = -1;
        return -1;
    }
    *sep = 0; // headers only, for the search below
    int chunked = 0;
    char *te = find_header(buf, "Transfer-Encoding");
    if (te && !strncasecmp(te, " chunked", 8))
        chunked = 1;
    char *p = sep + 4;
    size_t body_at = (size_t)(p - buf);
    memmove(buf, p, len - body_at + 1);
    out->body = buf;
    out->len = len - body_at;
    if (chunked)
        dechunk(out->body, &out->len);
    return 0;
}

void http_reply_free(http_reply *r) {
    free(r->body);
    r->body = NULL;
    r->len = 0;
}

int http_split_url(const char *url, char host[256], char path[3072]) {
    if (strncmp(url, "https://", 8) != 0)
        return -1;
    const char *h = url + 8, *slash = strchr(h, '/');
    size_t n = slash ? (size_t)(slash - h) : strlen(h);
    if (n == 0 || n >= 256 || strcspn(h, ":@?#") < n || strlen(slash ? slash : "/") >= 3072)
        return -1;
    memcpy(host, h, n);
    host[n] = 0;
    snprintf(path, 3072, "%s", slash ? slash : "/");
    return 0;
}
