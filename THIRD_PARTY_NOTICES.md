# Third-party notices

Miami SpotifyRadio is licensed under the GNU General Public License v3.0 (see [LICENSE](LICENSE)). It is a fork of
[Miami YTRadio](https://github.com/tepaseointenso/miami-ytradio) and contains or links the following third-party
work. Each keeps its own copyright and licence.

## Source code included in this repository

| Component | Where | Author | Licence |
|---|---|---|---|
| [Miami YTRadio](https://github.com/tepaseointenso/miami-ytradio) (the fork base: game integration, service shape, page) | `src/radio_game.c`, `src/namehook.*`, upstream history | tepaseointenso | GPL-3.0 |
| [VI-Patch](https://github.com/ZiZc3/VI-Patch) 1.9.2 (Custom radio group and the payload core), adapted by upstream | `vendor/vipatch` | ZiZc3 and the contributors it credits (lowbit and others) | No licence file is published upstream; included with credit, see note below |
| dr_flac, dr_mp3, dr_wav ([dr_libs](https://github.com/mackron/dr_libs)) | `vendor/vipatch/radio/third_party` | David Reid (mackron) | Public domain / MIT-0 |
| stb_vorbis ([stb](https://github.com/nothings/stb)) | `vendor/vipatch/radio/third_party` | Sean Barrett | Public domain / MIT |
| [yyjson](https://github.com/ibireme/yyjson) | `vendor/yyjson`, `vendor/yt/third_party/yyjson` | YaoYuan | MIT (see its `LICENSE`) |
| [ytps5](https://github.com/haasele/ytps5) InnerTube client (search, player, URL decipher) | `vendor/yt` (commit `9d507d8`) | BlackBearReloaded and ytps5 contributors | GPL-3.0-or-later |
| [QR Code generator](https://github.com/nayuki/QR-Code-generator) v1.8.0 (C) | `vendor/qrcodegen` | Project Nayuki | MIT |
| TLS/HTTP layer (`src/tls.c`, `src/http.c`, console mbedTLS config, `/dev/urandom` entropy) | `src` | adapted from [ps5-discord](https://github.com/DanBudszzz/ps5-discord) by DanBudszzz | GPL-3.0 |
| SHA-256 (`src/sha256.c`), PKCE helpers, resampler | `src` | written for this fork | GPL-3.0 |

The FOV cave in `vendor/vipatch/asm` follows the method of
[Kemerd / VIctory-NVIDIA-RT](https://github.com/Kemerd/VIctory-NVIDIA-RT) (GPL-3), as noted in VI-Patch. Miami
SpotifyRadio does not use it.

**Note on VI-Patch:** the upstream repository publishes no licence file. Its code is included here with full
credit, as the base of this project. If the VI-Patch author asks for changes or removal, they will be made.

## Libraries linked into the payload

| Library | Use | Licence |
|---|---|---|
| [mbedTLS](https://github.com/Mbed-TLS/mbedtls) 3.6.4 (vendored by `tools/deps.sh`, pinned by SHA-256) | TLS 1.2 for the Spotify Web API and YouTube | Apache-2.0 |
| [FFmpeg](https://ffmpeg.org) 7.0.2, audio-only static build (`tools/build-ffmpeg.sh`) | Opus/AAC/Vorbis decoding and Matroska/MP4/Ogg demuxing, with LGPL components only (no `--enable-gpl`, no non-free parts) | LGPL-2.1-or-later |
| Mozilla CA roots, as published by [curl](https://curl.se/ca/) (`cacert-2026-10-20.pem`) | the trust store, embedded by `tools/make_ca.py` | MPL-2.0 |

The payload is built with the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) (GPL-3.0). Unlike upstream
there is no curl, OpenSSL, zlib, libpsl or libiconv: YouTube requests go through the payload's own mbedTLS HTTP
client, and the audio is decoded by the audio-only FFmpeg build above.

## Assets

- `assets/bg.jpg`: background picture, supplied with upstream.
- `assets/app-icon0.png`, `assets/spotify-icon.rgba`: drawn for this fork by `tools/` (a green equalizer mark, not
  Spotify's logo).
- The home-screen tile and wheel icon are generated from those by `tools/make_app_icon.py` and
  `vendor/vipatch/mk_icon_h.py`.

Spotify is a trademark of Spotify AB. This project is unofficial and not affiliated with or endorsed by Spotify.
