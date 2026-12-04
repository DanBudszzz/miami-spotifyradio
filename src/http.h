/* A single HTTPS request/response. HTTP/1.1 with Connection: close, so the reply ends at EOF;
   chunked replies are decoded because some CDNs ignore the 1.0/close hint. */
#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int status;   // HTTP status, or -1 on transport failure
    char *body;   // NUL-terminated (JSON, or binary with body_len)
    size_t len;
    char location[2048]; // the Location header of a 3xx reply, empty otherwise
} http_reply;

int http_request(const char *method, const char *host, const char *path, const char *headers,
                 const char *body, size_t body_len, http_reply *out);

/* Same, but never buffers more than max_bytes of body, and (follow != 0) follows up to four
   redirects, switching to GET when a 301/302/303 follows a body. Used for media downloads. */
int http_request_ex(const char *method, const char *host, const char *path, const char *headers,
                    const char *body, size_t body_len, size_t max_bytes, int follow, http_reply *out);
void http_reply_free(http_reply *r);

// https://host/path -> host and path (host < 256, path < 3072). 0 on success.
int http_split_url(const char *url, char host[256], char path[3072]);

#ifdef __cplusplus
}
#endif
