/* One real round trip with the same TLS/HTTP code the payload runs, against Spotify's endpoints.
   A bogus request is enough: 400 invalid_client and 401 prove DNS, TLS, the trust store, the request
   framing and the reply parser all work. */
#include <stdio.h>
#include <string.h>

#include "http.h"
#include "tls.h"

static int failures;

static void report(const char *what, int rc, http_reply *r, int want) {
    int ok = rc == 0 && r->status == want;
    printf("%s %-24s status %d (want %d) %zu bytes\n", ok ? "ok  " : "FAIL", what, r->status, want, r->len);
    if (!ok) failures++;
}

int main(void) {
    if (tls_global_init() != 0) {
        printf("FAIL tls_global_init\n");
        return 1;
    }
    http_reply r;
    const char *form = "grant_type=authorization_code&code=bogus"
                       "&redirect_uri=http%3A%2F%2F127.0.0.1%3A9201%2Fcallback&client_id=bogus&code_verifier=x";
    int rc = http_request("POST", "accounts.spotify.com", "/api/token",
                          "Content-Type: application/x-www-form-urlencoded\r\n", form, strlen(form), &r);
    report("token: bogus client", rc, &r, 400);
    if (strstr(r.body ? r.body : "", "invalid_client") == NULL) {
        printf("FAIL expected invalid_client in the body\n");
        failures++;
    }
    http_reply_free(&r);

    rc = http_request("GET", "api.spotify.com", "/v1/me", NULL, NULL, 0, &r);
    report("me: no token", rc, &r, 401);
    http_reply_free(&r);

    printf(failures ? "\n%d FAILED\n" : "\nall passed\n", failures);
    return failures ? 1 : 0;
}
