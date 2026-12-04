# Miami SpotifyRadio · technical notes

Internal notes for anyone who wants to understand, build or adapt the payload. Normal use is in the
[README](../README.md). Upstream's technical notes (in Spanish) are still the reference for the game
integration: the VI-Patch memory map, the hidden station, the name hook and the live-label rules are unchanged
and apply verbatim.

## Repository map

| Path | What it is |
|---|---|
| `src/main.cpp` | Service: HTTP server (9201), Spotify actions, engine status, settings, notifications, home app. |
| `src/web_ui.h` | The settings page (HTML, CSS and JS in one string, English). |
| `src/spotify.c` | OAuth 2.0 + PKCE, token refresh, and the Web API calls (me, playlists, search, player, devices). |
| `src/http.c`, `src/tls.c` | HTTPS for the API: blocking mbedTLS client, one request per connection, chunked replies decoded. |
| `src/ingest.c` | TCP 9100: the old phone-cast path, raw or `SPR1`-framed PCM, converted and pushed into the game radio. Still compiled in as a second source. |
| `src/engine.cpp` | The queue: one decoder thread (search, fetch, decode, append) and one pacer thread (feeds the ring at real time, silence when dry). |
| `src/ytdl.cpp` | Finds the recording on YouTube, picks the audio format, streams or downloads it and hands it to the decoder. |
| `src/decode.cpp` | FFmpeg over a custom AVIO: memory buffer (download mode) or a live network feed (stream mode) → 48 kHz S16 stereo. |
| `src/source.cpp`, `vendor/yt` | ytps5's InnerTube client (search, player, decipher), used for the YouTube half. |
| `src/platform/http_yt.cpp` | YouTube HTTP on the payload's own mbedTLS client instead of libcurl. |
| `src/pcm.c` | Resampler (any rate → 48 kHz) and mono → stereo, with per-stream state. |
| `src/pkce.c`, `src/sha256.c` | PKCE verifier/challenge and the URL helpers, split out so they can be tested on a PC. |
| `src/radio_game.c` | Game integration, unchanged from upstream except the paths and the default station name. |
| `src/homeapp.cpp` | Home-screen tile (`VSPR00001`) and the QR page. |
| `src/lang.c` | UI strings: English only (`L()` keeps a single seam if translations return). |
| `vendor/vipatch` | VI-Patch 1.9.2's Custom radio code, adapted by upstream. |
| `vendor/qrcodegen`, `vendor/yyjson` | QR generator and JSON parser. |
| `src/platform` | mbedTLS overrides for the console and the kernel-CSPRNG entropy source. |
| `src/crash.c` | Fatal-signal handler: prints `sig/addr/rip/rsp` to stderr (the deploy terminal) and exits. Never writes to `/data` from signal context. |
| `tools` | Dependency fetch, build, host tests, a mock PCM sender, icon generators. |

## How it works

```
Spotify Web API (library, search, metadata) <-- HTTPS/TLS -- spotify.c
        |
        | tracks: title, artist, image, duration
        v
engine.cpp --queue--> ytdl.cpp --search/player--> YouTube (vendor/yt + mbedTLS)
   |                     |
   |                     +--> Opus/AAC/WebM bytes (ranged GETs, or a live feed while streaming)
   |                                  |
   |                            decode.cpp (FFmpeg) --> 48 kHz S16 stereo
   v                                  |
pacer: 150 ms ahead ----------------> radio_pcm_push() --> game ring (14400-frame lead)
   |
   +--> radio_track_title(title, artist) --> wheel label "Spotify"
```

- **Account.** `POST /api/account/login` builds an authorize URL with PKCE (S256, 64-character verifier) and
  opens it with `sceSystemServiceLaunchWebBrowser`. Spotify redirects to
  `http://127.0.0.1:9201/callback` — the console's own loopback, where this payload listens — and
  `spotify_login_finish()` exchanges the code. `state` is checked and the verifier expires after 15 minutes.
  Tokens: `/data/vi-spr/auth.json`, refreshed two minutes before expiry, `invalid_grant` signs the console out.
- **Library.** `/v1/me/playlists` (two pages of 50) and `/v1/me/tracks` for Liked Songs. Playlist entries use
  `/playlists/{id}/items` (owned or collaborative; followed playlists answer 403 and fall back to the public
  embed page). Search pages 10 at a time, Spotify's current maximum.
- **Choosing a song.** `play_uri()` normalises `spotify:` URIs and `open.spotify.com` links (including the
  `/intl-xx/` form) to a canonical URI, fetches the track list and hands it to `engine_play()`. A Spotify fetch
  failure is reported as such; there is no silent fallback to Spotify Connect.
- **Queue.** `engine.cpp` keeps a decoder thread that walks the queue and one pacer thread that feeds the ring.
  When 45 s of audio remain, the decoder starts the next track, so the station never drops between songs. The
  pacer pushes silence when the buffer is dry or paused, which is what keeps the station alive.
- **Matching.** `ytdl.cpp` searches YouTube with artist and title, scores the results (duration, official/audio
  markers, penalties for karaoke/cover/live/remix words), then asks the player endpoint for the formats. Opus is
  preferred, then the highest bitrate; only audio formats up to 32 MB are considered.
- **Streaming.** In stream mode the AVIO read callback blocks until the downloading thread has the bytes, so
  FFmpeg starts decoding while the file is still arriving. Download mode fetches the whole file into a vector
  and decodes from memory. `/api/engine {stream: true|false}` switches, and the choice is saved.
- **Label.** `radio_station_name("Spotify")` is fixed; the pacer calls `radio_track_title(title, artist)` when a
  segment starts. The vendored VI-Patch capture path renders the wheel label; the experimental live label
  (`radio.txt live_label=1`) stays off, as upstream warns.
- **Controls.** The game's L2/R2 arrive on UDP 9112 (`next`, `prev`, `pause`, `resume`). While the engine is
  active they drive the local queue; otherwise they fall back to the Web API, then to `CMD:NEXT`/`CMD:PREV` on
  the phone port.
- **Service.** UDP 9118 is the single-instance lock, UDP 9112 the control port, TCP 9201 the page. A newer
  payload asks the old one to quit and takes over.

## HTTP API

GET (no header): `/`, `/app`, `/bg.jpg`, `/logo.png`, `/callback?code=…`, `/api/status`,
`/api/account/playlists`, `/api/search?q=`.

POST (needs `X-VI-SPR: 1`, JSON body, at most 8 KB): `/api/client_id {client_id}`,
`/api/account/login`, `/api/account/token {query}`, `/api/account/logout`, `/api/load {uri,name}`,
`/api/playnow {uri}`, `/api/engine {stream}`, `/api/action {action: next|prev|pause|resume|volume, value}`.
`uri` accepts `spotify:track:…`, `spotify:album:…`, `spotify:playlist:…`, `spotify:playlist:liked`, and
`open.spotify.com` links.

`/api/status` returns the player state, the account block, the cast block (`connected`, `peer`, `rate`,
`frames`, `dropped`, `peak`, `last_ms`), the engine block (`active`, `paused`, `index`, `total`, `state`,
`position`, `length`), the stream setting and the game diagnostics block.

## Files on the console

| Path | Contents |
|---|---|
| `/data/vi-spr/config.json` | The Spotify client ID (not a secret). |
| `/data/vi-spr/auth.json` | Access/refresh token, expiry, display name, product. |
| `/data/vi-spr/settings.json` | Last context, station name, volume, stream mode. |
| `/data/vi-spr/radio.log` | Everything: account, cast, game. |
| `/user/app/VSPR00001` | Home-screen tile and its QR page. |

## Security

- The page is for a trusted LAN, like upstream: anyone on the network can pick what plays. Do not expose 9201
  to the internet.
- POSTs need the custom header, which stops a random form on a website from driving the API (no CORS preflight
  is answered).
- The OAuth `state` is per attempt; a callback from another console or an old attempt is rejected.
- No client secret exists, by design: PKCE is the only grant, and the token file is the only credential.

## What changed from upstream (porting map)

| Upstream | Here |
|---|---|
| YouTube Music account, `src/account.cpp` | Spotify OAuth 2.0 + PKCE (`src/spotify.c`); the catalogue comes from the Web API. |
| YouTube download → FFmpeg decode (curl-based HTTP) | Same shape, but HTTP/TLS is the payload's mbedTLS client (`src/platform/http_yt.cpp`); curl and the pacbrew ports are gone. |
| YouTube TV device flow (code + URL) | Browser pop-up with PKCE + loopback callback; phone fallback by pasting the redirect URL. |
| Queue, preloading, per-song download | `src/engine.cpp`: a streaming-aware queue with a real-time pacer and silence keepalive. |
| Station name = playlist title from YouTube | Fixed name **Spotify**; song/artist in the label's lines. |
| Live title by station-hopping (experimental) | Direct label writes from the pacer; no hop, no mixed-up stations. |
| File paths `/data/vi-ytm`, app `VYTM00001` | `/data/vi-spr`, app `VSPR00001`. |

Untouched: `vendor/vipatch` (and its cave relocations), `src/namehook.*`, `src/lang.c`, the QR page shape, the
single-instance scheme, the game memory map.

## Tests

`tools/test-host.sh` runs on a PC:

- PKCE against RFC 7636 Appendix B (verifier → challenge must match exactly);
- redirect parsing: full pasted URL, `%2B`, missing parameters, fragments;
- the resampler: 44.1 → 48 kHz duration, mono → stereo, and the seam step of a 440 Hz tone across buffers;
- the Spotify link normaliser (`https://open.spotify.com/intl-de/track/…?si=…` → `spotify:track:…`).

`--https` additionally builds the console's TLS/HTTP code for the host and makes two real requests: a token
exchange with a bogus client (must be `400 invalid_client`) and `/v1/me` without a token (must be `401`). That
proves DNS, TLS, the CA bundle, request framing and reply parsing.

`tools/mock-sender.py` sends a tone or a WAV to `9100`, so the old phone-cast path can be tested without a phone;
`tools/ytspike.cpp` exercises the YouTube resolve + decode path on its own.

## TLS on the console

mbedTLS's shared CTR_DRBG faults on this firmware the first time it is asked for bytes: the handshake reached
"client hello, current time", the line printed just before the client random is generated, and the process
died there (`SIGSEGV`, seen in `/devlog/system/sce_coredumps.0`). Reproduced with a bogus callback code, so it
is the RNG and not Spotify. `tls.c` therefore does not use the DRBG at all: `f_rng` reads the kernel CSPRNG
(`sysctl KERN_ARND`, the same source `entropy_ps5.c` feeds to mbedTLS) on every call. TLS is also capped at
1.2, because the 1.3 key-share path in `write client hello` crashes as well; Spotify serves 1.2.
