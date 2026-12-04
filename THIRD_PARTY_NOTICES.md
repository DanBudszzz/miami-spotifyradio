# Third-party notices

Miami YTRadio is licensed under the GNU General Public License v3.0 (see [LICENSE](LICENSE)). It contains or links the
following third-party work. Each keeps its own copyright and licence.

## Source code included in this repository

| Component | Where | Author | Licence |
|---|---|---|---|
| [VI-Patch](https://github.com/ZiZc3/VI-Patch) 1.9.2 (Custom radio group and the payload core), adapted | `vendor/vipatch` | ZiZc3 and the contributors it credits (lowbit and others) | No licence file is published upstream; it is included with credit, see note below |
| dr_flac, dr_mp3, dr_wav ([dr_libs](https://github.com/mackron/dr_libs)) | `vendor/vipatch/radio/third_party` | David Reid (mackron) | Public domain / MIT-0 |
| stb_vorbis ([stb](https://github.com/nothings/stb)) | `vendor/vipatch/radio/third_party` | Sean Barrett | Public domain / MIT |
| youtube-tv InnerTube client, from [ytps5](https://github.com/haasele/ytps5) | `vendor/yt` | BlackBearReloaded | GPL-3.0-or-later |
| [yyjson](https://github.com/ibireme/yyjson) | `vendor/yt/third_party/yyjson` | YaoYuan | MIT (see its `LICENSE`) |
| [QR Code generator](https://github.com/nayuki/QR-Code-generator) v1.8.0 (C) | `vendor/qrcodegen` | Project Nayuki | MIT |

The FOV cave in `vendor/vipatch/asm` follows the method of
[Kemerd / VIctory-NVIDIA-RT](https://github.com/Kemerd/VIctory-NVIDIA-RT) (GPL-3), as noted in VI-Patch. Miami YTRadio does
not use it.

**Note on VI-Patch:** the upstream repository publishes no licence file. Its code is included here with full credit,
as the base of this project. If the VI-Patch author asks for changes or removal, they will be made.

## Libraries linked into the payload

These are statically linked from [PacBrew](https://github.com/ps5-payload-dev/pacbrew-repo) v0.40.2 builds:

| Library | Use | Licence |
|---|---|---|
| [FFmpeg](https://ffmpeg.org/) (libavformat, libavcodec, libavutil, libswresample) | audio decoding | LGPL-2.1+ / GPL-2.0+ (this build includes x264, so GPL) |
| [x264](https://www.videolan.org/developers/x264.html) | linked as part of the FFmpeg build | GPL-2.0+ |
| [curl](https://curl.se/) | HTTPS | curl licence (MIT-style) |
| [OpenSSL](https://www.openssl.org/) | TLS | Apache-2.0 |
| zlib, bzip2, xz (liblzma), zstd, libpsl, libiconv | compression, cookies, text | zlib, bzip2, 0BSD / public domain, BSD, MIT, LGPL-2.1+ |

The payload is built with the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) (GPL-3.0).

## Assets

- `assets/bg.jpg`: background picture of the web pages (palm trees at sunset), supplied by the project author.
- The station and app icons are drawn by the scripts in `tools/` (YouTube Music style). YouTube and YouTube Music are
  trademarks of Google LLC.
