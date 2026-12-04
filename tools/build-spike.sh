#!/bin/bash
# Builds build/ytspike.elf: the console-side source spike (YouTube search + download + decode).
set -euo pipefail
cd "$(dirname "$0")/.."
: "${PS5_PAYLOAD_SDK:?Set PS5_PAYLOAD_SDK}"
: "${FFMPEG_MIN:?Set FFMPEG_MIN (audio-only FFmpeg prefix)}"
deps=.deps
mb=$deps/src/mbedtls-3.6.4
[[ -f $mb/include/mbedtls/ssl.h ]] || { echo "run tools/deps.sh first" >&2; exit 1; }

cc="$PS5_PAYLOAD_SDK/bin/prospero-clang"
cxx="$PS5_PAYLOAD_SDK/bin/prospero-clang++"
mkdir -p build/spike

C=(-std=gnu11 -O2 -Isrc -Ivendor -I"$mb/include" -D__unix__)
X=(-std=c++20 -O2 -Isrc -Ivendor -Ivendor -I"$mb/include" -I"$FFMPEG_MIN/include" -D__unix__)

objs=()
for f in src/http.c src/tls.c src/log.cpp src/ytdl.cpp src/decode.cpp src/platform/http_yt.cpp \
         src/platform/entropy_ps5.c vendor/yyjson/yyjson.c; do
    o=build/spike/$(echo "${f%.*}" | tr / _).o
    echo "  CC   $f"
    if [[ $f == *.c ]]; then "$cc" "${C[@]}" -Ivendor/yt -c "$f" -o "$o"; else "$cxx" "${X[@]}" -Ivendor/yt -c "$f" -o "$o"; fi
    objs+=("$o")
done
for f in vendor/yt/yt/types.cpp vendor/yt/yt/http.cpp vendor/yt/yt/innertube.cpp vendor/yt/yt/decipher.cpp vendor/yt/yt/log.cpp; do
    o=build/spike/yt_$(basename "${f%.*}").o
    echo "  CXX  $f"
    "$cxx" "${X[@]}" -Ivendor/yt -c "$f" -o "$o"
    objs+=("$o")
done
o=build/spike/ytspike.o
"$cxx" "${X[@]}" -Ivendor/yt -c tools/ytspike.cpp -o "$o"
objs+=("$o")

echo "  LD   build/ytspike.elf"
"$cxx" -o build/ytspike.elf "${objs[@]}" "$deps/libmbedtls.a" \
    -L"$FFMPEG_MIN/lib" -Wl,--start-group -lavformat -lavcodec -lswresample -lavutil -Wl,--end-group \
    -lpthread -lSceSystemService -lSceNet -lkernel_sys -Wl,--gc-sections
ls -lh build/ytspike.elf
