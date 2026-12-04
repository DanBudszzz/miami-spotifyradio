/* RFC 7636 Appendix B (the PKCE example) and the URL helpers the sign-in depends on. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "pkce.h"

static int failures;

static void check(const char *what, const char *got, const char *want) {
    if (strcmp(got, want)) {
        printf("FAIL %-12s got \"%s\" want \"%s\"\n", what, got, want);
        failures++;
    } else
        printf("ok   %-12s %s\n", what, got);
}

int main(void) {
    char out[512];

    /* RFC 7636 B: verifier -> S256 challenge */
    sp_pkce_challenge("dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk", out, sizeof out);
    check("challenge", out, "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM");

    /* the redirect the console browser comes back with */
    sp_query_param("http://127.0.0.1:9201/callback?code=AQD%2F1x-z&state=abcd", "code", out, sizeof out);
    check("code", out, "AQD/1x-z");
    sp_query_param("?code=abc&state=st%2B1", "state", out, sizeof out);
    check("state", out, "st+1");
    sp_query_param("/callback?error=access_denied", "error", out, sizeof out);
    check("error", out, "access_denied");
    sp_query_param("?code=abc", "state", out, sizeof out);
    check("missing", out, "");
    sp_query_param("https://example.com/?code=abc&state=x#frag", "code", out, sizeof out);
    check("fragment", out, "abc");

    sp_url_encode("http://127.0.0.1:9201/callback", out, sizeof out);
    check("redirect", out, "http%3A%2F%2F127.0.0.1%3A9201%2Fcallback");
    sp_url_encode("a b+c&d=e/._~-", out, sizeof out);
    check("reserved", out, "a%20b%2Bc%26d%3De%2F._~-");

    /* a verifier must be 43..128 characters of the allowed set */
    sp_pkce_verifier(out, 64);
    printf("ok   verifier     %s\n", out);
    assert(strlen(out) == 64);
    assert(!strpbrk(out, " \"#%&+:;<=>?@[\\]^`{|}"));
    char again[128];
    sp_pkce_verifier(again, 64);
    assert(strcmp(out, again));

    printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
