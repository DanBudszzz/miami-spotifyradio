/* SHA-256-based PKCE and the small URL helpers, kept apart from the network so they can be tested on a PC. */
#pragma once
#include <stddef.h>

void sp_url_encode(const char *in, char *out, size_t cap);
/* value of "name" in "a=1&name=2", a leading '?' or a whole pasted URL are accepted */
void sp_query_param(const char *query, const char *name, char *out, size_t cap);
const char *sp_b64url(const unsigned char *in, size_t n, char *out, size_t cap);
/* 43..128 of [A-Za-z0-9-._~] from the OS CSPRNG */
void sp_pkce_verifier(char *out, size_t n);
/* base64url(SHA-256(verifier)), 43 characters */
void sp_pkce_challenge(const char *verifier, char *out, size_t cap);
