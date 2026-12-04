#!/bin/bash
# Pinned third-party sources: mbedTLS (TLS for Spotify's API) and the CA roots it verifies.
# Everything lands in .deps/ and is ignored by git.
set -euo pipefail
cd "$(dirname "$0")/.."
deps=.deps
mkdir -p "$deps/src"

fetch() { # url sha256 out
    local url=$1 sha=$2 out=$3
    if [[ -f $out ]] && echo "$sha  $out" | sha256sum --check --quiet 2>/dev/null; then return 0; fi
    echo "  GET  $url"
    curl -fsSL --retry 3 -o "$out.part" "$url"
    echo "$sha  $out.part" | sha256sum --check --quiet
    mv "$out.part" "$out"
}

fetch https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.4/mbedtls-3.6.4.tar.bz2 \
    ec35b18a6c593cf98c3e30db8b98ff93e8940a8c4e690e66b41dfc011d678110 "$deps/mbedtls-3.6.4.tar.bz2"
[[ -d $deps/src/mbedtls-3.6.4 ]] || tar -xjf "$deps/mbedtls-3.6.4.tar.bz2" -C "$deps/src"

# The same roots curl ships, so every build trusts the same set.
fetch https://curl.se/ca/cacert-2026-10-20.pem \
    796f1389bfea13c0ed78f663b765baaff54a508e5483786bd6ece73c5e3e3cbe "$deps/cacert-2026-10-20.pem"

python3 tools/make_ca.py "$deps/cacert-2026-10-20.pem" src/ca_bundle.h
echo "deps ready in $deps"
