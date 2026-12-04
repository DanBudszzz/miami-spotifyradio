#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
ffmpeg -v error -f lavfi -i 'sine=frequency=440:duration=1:sample_rate=44100' -ac 1 -y build/test.wav
clang++ -std=c++20 -O1 -g -DVI_YTM_HOST -I src -I vendor/yt -I/opt/homebrew/include tests/test_decode.cpp src/lang.c src/decode.cpp src/source.cpp src/account.cpp src/http_host.cpp vendor/yt/yt/{types,http,innertube,decipher,log,auth}.cpp vendor/yt/third_party/yyjson/yyjson.c -L/opt/homebrew/lib -lavformat -lavcodec -lavutil -lswresample -lcurl -o build/test-decode
build/test-decode build/test.wav
ffmpeg -v error -i build/test.wav -c:a aac -y build/test.m4a
build/test-decode build/test.m4a
ffmpeg -v error -i build/test.wav -c:a libopus -y build/test.webm
build/test-decode build/test.webm
