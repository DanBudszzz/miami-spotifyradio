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

static int one_request(const char *method, const char *host, const char *path, const char *headers,
                       const char *body, size_t body_len, size_t max_bytes, http_reply *out) {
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
                     "%s %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: %s\r\nAccept: */*\r\n"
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

    if (max_bytes < 16384)
        max_bytes = 16384;
    size_t cap = 32768, len = 0, want = 0;
    int have_head = 0;
    char *buf = malloc(cap);
    for (; buf; ) {
        if (len + 4096 >= cap) {
            size_t next = cap * 2;
            if (next > max_bytes + 16384)
                next = max_bytes + 16384;
            if (next <= cap) {
                LOG("http: reply from %s over %zu bytes", host, max_bytes);
                break;
            }
            char *p = realloc(buf, next);
            if (!p) {
                free(buf);
                buf = NULL;
                break;
            }
            buf = p;
            cap = next;
        }
        int r = tls_read(&c, buf + len, cap - len - 1);
        if (r <= 0)
            break;
        len += (size_t)r;
        buf[len] = 0;
        if (!have_head) {
            char *sep = strstr(buf, "\r\n\r\n");
            if (sep) {
                char hdrs[4096];
                size_t hn = (size_t)(sep - buf);
                if (hn >= sizeof hdrs)
                    hn = sizeof hdrs - 1;
                memcpy(hdrs, buf, hn);
                hdrs[hn] = 0;
                char *loc = find_header(hdrs, "Location");
                if (loc) {
                    while (*loc == ' ')
                        loc++;
                    size_t k = strcspn(loc, "\r\n");
                    if (k >= sizeof out->location)
                        k = sizeof out->location - 1;
                    memcpy(out->location, loc, k);
                    out->location[k] = 0;
                }
                char *cl = find_header(hdrs, "Content-Length");
                if (cl) {
                    unsigned long long v = strtoull(cl, NULL, 10);
                    want = (size_t)(sep - buf) + 4;
                    want += (v <= max_bytes) ? (size_t)v : max_bytes;
                }
                have_head = 1;
            }
        }
        if (have_head && want && len >= want)
            break;
    }
    tls_close(&c);
    if (!buf || !len)
        return -1;
    char *sep = strstr(buf, "\r\n\r\n");
    if (!sep || sscanf(buf, "HTTP/%*s %d", &out->status) != 1) {
        LOG("http: bad reply from %s", host);
        free(buf);
        out->status = -1;
        return -1;
    }
    char head_copy[4096];
    size_t hn = (size_t)(sep - buf);
    if (hn >= sizeof head_copy)
        hn = sizeof head_copy - 1;
    memcpy(head_copy, buf, hn);
    head_copy[hn] = 0;
    int chunked = 0;
    char *te = find_header(head_copy, "Transfer-Encoding");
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

int http_request_ex(const char *method, const char *host, const char *path, const char *headers,
                    const char *body, size_t body_len, size_t max_bytes, int follow, http_reply *out) {
    char c_host[256], c_path[3072], c_method[8];
    snprintf(c_host, sizeof c_host, "%s", host);
    snprintf(c_path, sizeof c_path, "%s", path);
    snprintf(c_method, sizeof c_method, "%s", method);
    const char *c_body = body;
    size_t c_len = body_len;
    for (int hop = 0; hop < 5; hop++) {
        if (one_request(c_method, c_host, c_path, headers, c_body, c_len, max_bytes, out) != 0)
            return -1;
        if (!follow || hop == 4)
            return 0;
        int st = out->status;
        if (!((st >= 301 && st <= 303) || st == 307 || st == 308) || !out->location[0])
            return 0;
        char url[4096];
        if (!strncmp(out->location, "https://", 8))
            snprintf(url, sizeof url, "%s", out->location);
        else if (out->location[0] == '/')
            snprintf(url, sizeof url, "https://%s%s", c_host, out->location);
        else
            return 0;
        if (http_split_url(url, c_host, c_path) != 0)
            return 0;
        http_reply_free(out);
        if (st == 303 || ((st == 301 || st == 302) && strcmp(c_method, "GET"))) {
            snprintf(c_method, sizeof c_method, "GET");
            c_body = NULL;
            c_len = 0;
        }
        LOG("http: %d -> %s%s", st, c_host, c_path);
    }
    return 0;
}

int http_request(const char *method, const char *host, const char *path, const char *headers,
                 const char *body, size_t body_len, http_reply *out) {
    return http_request_ex(method, host, path, headers, body, body_len, HTTP_MAX_REPLY, 0, out);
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
