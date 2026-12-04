#!/bin/bash
# Builds the audio-only FFmpeg the payload links against (Opus, AAC and Vorbis in WebM, MP4 and Ogg).
# Usage: PS5_PAYLOAD_SDK=... FFMPEG_SRC=path/to/ffmpeg-7.0.2 FFMPEG_MIN=install/prefix bash tools/build-ffmpeg.sh
set -euo pipefail
: "${PS5_PAYLOAD_SDK:?Set PS5_PAYLOAD_SDK}"
: "${FFMPEG_SRC:?Set FFMPEG_SRC (FFmpeg 7.0.2 source from ffmpeg.org)}"
: "${FFMPEG_MIN:?Set FFMPEG_MIN (install prefix)}"
export PATH=/opt/homebrew/opt/llvm/bin:/opt/homebrew/opt/lld/bin:/opt/homebrew/bin:$PATH
export LLVM_CONFIG=/opt/homebrew/opt/llvm/bin/llvm-config
S="$PS5_PAYLOAD_SDK/bin"
cd "$FFMPEG_SRC"
./configure --prefix="$FFMPEG_MIN" --enable-cross-compile --arch=x86_64 --target-os=none \
 --cc="$S/prospero-clang" --cxx="$S/prospero-clang++" --ar="$S/prospero-ar" --ranlib="$S/prospero-ranlib" \
 --nm="$S/prospero-nm" --strip="$S/prospero-strip" --pkg-config=false \
 --disable-everything --disable-programs --disable-doc --disable-network --disable-autodetect --disable-asm \
 --disable-debug --disable-avdevice --disable-avfilter --disable-swscale --disable-postproc \
 --enable-static --disable-shared --enable-pthreads \
 --enable-decoder=opus,aac,vorbis --enable-demuxer=matroska,mov,ogg --enable-parser=opus,aac,vorbis \
 --extra-cflags="-ffunction-sections -fdata-sections"
make -j"$(sysctl -n hw.ncpu 2>/dev/null || nproc)"
make install
