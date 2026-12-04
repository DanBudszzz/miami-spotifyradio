# Miami SpotifyRadio · technical notes

Internal notes for anyone who wants to understand, build or adapt the payload. Normal use is in the
[README](../README.md). Upstream's technical notes (in Spanish) are still the reference for the game
integration: the VI-Patch memory map, the hidden station, the name hook and the live-label rules are unchanged
and apply verbatim.

## Repository map

| Path | What it is |
|---|---|
| `src/main.cpp` | Service: HTTP server (9201), Spotify actions, phone-cast status, settings, notifications, home app. |
| `src/web_ui.h` | The settings page (HTML, CSS and JS in one string, English). |
| `src/spotify.c` | OAuth 2.0 + PKCE, token refresh, and the Web API calls (me, playlists, search, player, devices). |
| `src/http.c`, `src/tls.c` | HTTPS for the API: blocking mbedTLS client, one request per connection, chunked replies decoded. |
| `src/ingest.c` | TCP 9100: raw or `SPR1`-framed PCM from the phone, converted and pushed into the game radio. |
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
Spotify app (phone) --plays--> system mix --sender--> TCP 9100 (PCM) --> ingest.c --> pcm.c --> game ring
        ^                                                                         |
        |____ Web API: playlists, search, play/pause/next, now-playing ___________|
                              spotify.c  <-- HTTPS/TLS --  api.spotify.com
```

- **Account.** `POST /api/account/login` builds an authorize URL with PKCE (S256, 64-character verifier) and
  opens it with `sceSystemServiceLaunchWebBrowser`. Spotify redirects to
  `http://127.0.0.1:9201/callback` — the console's own loopback, where this payload listens — and
  `spotify_login_finish()` exchanges the code. `state` is checked and the verifier expires after 15 minutes.
  Tokens: `/data/vi-spr/auth.json`, refreshed two minutes before expiry, `invalid_grant` signs the console out.
- **Library.** `/v1/me/playlists` (two pages of 50) and `/v1/search?type=track`. Playlists play with
  `PUT /v1/me/player/play` and a `context_uri`; a search result with `uris`.
- **Devices.** `/v1/me/player/devices` picks the active device (or the first unrestricted one); every command
  carries `device_id` so the phone's Spotify is the target rather than whatever was last active.
- **Now playing.** `player()` polls `GET /v1/me/player` every 3 s and feeds `radio_track_title()`. The wheel
  therefore shows the real song without upstream's experimental station-hop "live label".
- **Audio.** `ingest.c` accepts one client, sends `CMD:HELLO`, reads either raw S16LE 48 kHz stereo or a 20-byte
  `SPR1` header (version, rate, channels), resamples to 48 kHz, and pushes frames into the ring buffer the game
  reads (14400-frame window, 65536-frame ring). A full ring drops frames and counts them.
- **Controls.** The game's L2/R2 arrive on UDP 9112 (`next`, `prev`, `pause`, `resume`) exactly as upstream.
  Each one tries the Web API first; if that fails (free account, no device) it becomes `CMD:NEXT`/`CMD:PREV` to
  the connected phone. The phone's sender maps those to the system media keys.
- **Service.** UDP 9118 is the single-instance lock, UDP 9112 the control port, TCP 9201 the page. A newer
  payload asks the old one to quit and takes over.

## HTTP API

GET (no header): `/`, `/app`, `/bg.jpg`, `/logo.png`, `/callback?code=…`, `/api/status`,
`/api/account/playlists`, `/api/search?q=`.

POST (needs `X-VI-SPR: 1`, JSON body, at most 8 KB): `/api/client_id {client_id}`,
`/api/account/login`, `/api/account/token {query}`, `/api/account/logout`, `/api/load {uri,name}`,
`/api/playnow {uri}`, `/api/action {action: next|prev|pause|resume|volume, value}`.

`/api/status` returns the player state, the account block, the cast block (`connected`, `peer`, `rate`,
`frames`, `dropped`, `last_ms`), the chosen device and the game diagnostics block.

## Files on the console

| Path | Contents |
|---|---|
| `/data/vi-spr/config.json` | The Spotify client ID (not a secret). |
| `/data/vi-spr/auth.json` | Access/refresh token, expiry, display name, product. |
| `/data/vi-spr/settings.json` | Last context, station name, volume. |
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
| `vendor/yt` InnerTube client, `src/source.cpp`, `src/account.cpp` | `src/spotify.c` (Web API + PKCE). |
| `src/decode.cpp` + FFmpeg (Opus/AAC/Vorbis → PCM) | Nothing: the phone delivers PCM. FFmpeg, curl, OpenSSL, libpsl, zstd and the pacbrew ports are gone. |
| YouTube TV device flow (code + URL) | Browser pop-up with PKCE + loopback callback; phone fallback by pasting the redirect URL. |
| Queue, preloading, per-song download | `src/ingest.c` + `src/pcm.c`; the queue lives in Spotify and on the phone. |
| Station name = playlist title from YouTube | Station name from the playlist you picked; track/artist from `/v1/me/player`. |
| Live title by station-hopping (experimental) | Polling; no hop, no mixed-up stations. |
| File paths `/data/vi-ytm`, app `VYTM00001` | `/data/vi-spr`, app `VSPR00001`. |

Untouched: `src/radio_game.c`, `vendor/vipatch` (and its cave relocations), `src/namehook.*`, `src/lang.c`,
the QR page shape, the single-instance scheme, the game memory map.

## Tests

`tools/test-host.sh` runs on a PC:

- PKCE against RFC 7636 Appendix B (verifier → challenge must match exactly);
- redirect parsing: full pasted URL, `%2B`, missing parameters, fragments;
- the resampler: 44.1 → 48 kHz duration, mono → stereo, and the seam step of a 440 Hz tone across buffers.

`--https` additionally builds the console's TLS/HTTP code for the host and makes two real requests: a token
exchange with a bogus client (must be `400 invalid_client`) and `/v1/me` without a token (must be `401`). That
proves DNS, TLS, the CA bundle, request framing and reply parsing.

`tools/mock-sender.py` sends a tone or a WAV to `9100`, so the console side can be tested without a phone.

## TLS on the console

mbedTLS's shared CTR_DRBG faults on this firmware the first time it is asked for bytes: the handshake reached
"client hello, current time", the line printed just before the client random is generated, and the process
died there (`SIGSEGV`, seen in `/devlog/system/sce_coredumps.0`). Reproduced with a bogus callback code, so it
is the RNG and not Spotify. `tls.c` therefore does not use the DRBG at all: `f_rng` reads the kernel CSPRNG
(`sysctl KERN_ARND`, the same source `entropy_ps5.c` feeds to mbedTLS) on every call. TLS is also capped at
1.2, because the 1.3 key-share path in `write client hello` crashes as well; Spotify serves 1.2.
