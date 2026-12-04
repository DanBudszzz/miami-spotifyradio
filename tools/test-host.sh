#!/bin/bash
# Tests that run on this computer: PKCE, the redirect parsing and the PCM conversion.
#   bash tools/test-host.sh            pure C, no dependencies
#   bash tools/test-host.sh --https    also probes accounts.spotify.com with the console's TLS/HTTP code
set -euo pipefail
cd "$(dirname "$0")/.."
cc=${CC:-cc}
out=build/host
mkdir -p "$out"

echo "== pkce =="
$cc -std=gnu11 -O1 -Wall -Wextra -Werror -Isrc tests/test_pkce.c src/pkce.c src/sha256.c src/random.c -o "$out/test_pkce"
"$out/test_pkce"

echo
echo "== pcm =="
$cc -std=gnu11 -O1 -Wall -Wextra -Werror -Isrc tests/test_pcm.c src/pcm.c -lm -o "$out/test_pcm"
"$out/test_pcm"

if [[ ${1:-} == --https ]]; then
    echo
    echo "== https (needs .deps: bash tools/deps.sh) =="
    mb=.deps/src/mbedtls-3.6.4
    cxx=${CXX:-c++}
    $cc -std=gnu11 -O1 -w -I"$mb/include" -Isrc \
        '-DMBEDTLS_USER_CONFIG_FILE="platform/mbedtls_config_core.h"' -c src/tls.c -o "$out/tls.o"
    $cc -std=gnu11 -O1 -w -I"$mb/include" -Isrc -c src/http.c -o "$out/http.o"
    $cc -std=gnu11 -O1 -w -I"$mb/include" -Isrc -c tests/probe_https.c -o "$out/probe_https.o"
    $cxx -std=c++20 -O1 -w -Isrc -c src/log.cpp -o "$out/log.o"
    for f in "$mb"/library/*.c; do
        o="$out/mb_$(basename "${f%.c}").o"
        [[ -f $o ]] || $cc -O1 -w -I"$mb/include" -Isrc \
            '-DMBEDTLS_USER_CONFIG_FILE="platform/mbedtls_config_core.h"' -c "$f" -o "$o"
    done
    $cxx -o "$out/probe_https" "$out"/probe_https.o "$out"/tls.o "$out"/http.o "$out"/log.o "$out"/mb_*.o -lpthread
    "$out/probe_https"
fi
