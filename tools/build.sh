#!/bin/bash
# Builds build/miami-spotifyradio.elf.
#
#   bash tools/deps.sh        # once: mbedTLS + CA roots into .deps/
#   PS5_PAYLOAD_SDK=/path/to/sdk bash tools/build.sh
set -euo pipefail
cd "$(dirname "$0")/.."
: "${PS5_PAYLOAD_SDK:?Set PS5_PAYLOAD_SDK (https://github.com/ps5-payload-dev/sdk)}"
: "${FFMPEG_MIN:?Set FFMPEG_MIN to the audio-only FFmpeg prefix (tools/build-ffmpeg.sh)}"
deps=.deps
mb=$deps/src/mbedtls-3.6.4
[[ -f $mb/include/mbedtls/ssl.h ]] || { echo "run tools/deps.sh first" >&2; exit 1; }
[[ -f src/ca_bundle.h ]] || python3 tools/make_ca.py "$deps"/cacert-*.pem src/ca_bundle.h

cc="$PS5_PAYLOAD_SDK/bin/prospero-clang"
cxx="$PS5_PAYLOAD_SDK/bin/prospero-clang++"
ar="$PS5_PAYLOAD_SDK/bin/llvm-ar"
export LLVM_CONFIG="$PS5_PAYLOAD_SDK/bin/prospero-llvm-config"

mkdir -p build/obj

# mbedTLS is the slow part: compile once, reuse while its sources do not change.
lib=$deps/libmbedtls.a
# The config headers change struct layouts, so they must trigger a rebuild as well as the sources.
if [[ ! -f $lib ]] || [[ -n $(find "$mb/library" -name '*.c' -newer "$lib" | head -1) ]] \
   || [[ src/platform/mbedtls_config_ps5.h -nt $lib || src/platform/mbedtls_config_core.h -nt $lib ]]; then
    echo "  CC   mbedTLS"
    rm -rf "$deps/obj-mbedtls"; mkdir -p "$deps/obj-mbedtls"
    for f in "$mb"/library/*.c; do
        "$cc" -std=gnu11 -O2 -w -I"$mb/include" -Isrc \
            '-DMBEDTLS_USER_CONFIG_FILE="platform/mbedtls_config_ps5.h"' -D__unix__ \
            -c "$f" -o "$deps/obj-mbedtls/$(basename "${f%.c}").o"
    done
    rm -f "$lib"; "$ar" rcs "$lib" "$deps"/obj-mbedtls/*.o
fi

CFLAGS=(-std=gnu11 -O2 -Isrc -Ivendor -Ivendor/vipatch -Ivendor/yt -I"$mb/include" -fstack-protector-strong -D__unix__)
CXXFLAGS=(-std=c++20 -O2 -Isrc -Ivendor -Ivendor/yt -I"$mb/include" -I"$FFMPEG_MIN/include" -fstack-protector-strong)
objs=()
for f in src/lang.c src/crash.c src/spotify.c src/http.c src/tls.c src/ingest.c src/pcm.c src/pkce.c src/random.c \
         src/sha256.c src/radio_game.c src/platform/entropy_ps5.c vendor/qrcodegen/qrcodegen.c vendor/yyjson/yyjson.c; do
    o=build/obj/$(echo "${f%.c}" | tr / _).o
    echo "  CC   $f"
    "$cc" "${CFLAGS[@]}" -c "$f" -o "$o"
    objs+=("$o")
done
for f in src/main.cpp src/log.cpp src/homeapp.cpp src/engine.cpp src/ytdl.cpp src/decode.cpp \
         src/platform/http_yt.cpp vendor/yt/yt/types.cpp vendor/yt/yt/http.cpp vendor/yt/yt/innertube.cpp \
         vendor/yt/yt/decipher.cpp vendor/yt/yt/log.cpp; do
    o=build/obj/$(echo "${f%.cpp}" | tr / _).o
    echo "  CXX  $f"
    "$cxx" "${CXXFLAGS[@]}" -c "$f" -o "$o"
    objs+=("$o")
done

echo "  LD   build/miami-spotifyradio.elf"
"$cxx" -o build/miami-spotifyradio.elf "${objs[@]}" "$lib" \
    -L"$FFMPEG_MIN/lib" -Wl,--start-group -lavformat -lavcodec -lswresample -lavutil -Wl,--end-group \
    -lpthread -lSceSystemService -lSceUserService -lSceAppInstUtil -lSceNet -lSceIpmi \
    -Wl,--gc-sections
ls -lh build/miami-spotifyradio.elf
