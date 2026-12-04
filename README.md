# Miami SpotifyRadio

**Your Spotify, on the in-game radio of Miami Simulator, on a jailbroken PS5.** A fork of
[Miami YTRadio](https://github.com/tepaseointenso/miami-ytradio) that swaps YouTube Music for Spotify.

The station is real: it is the last one on the radio wheel, with its own icon, the current track and artist,
and **L2 / R2 change songs**. Your playlists, search and the queue live on a web page the console serves.
What changes is where the audio is decoded: **your phone plays Spotify and streams the PCM to the PS5**.
Spotify no longer hands audio keys to third-party clients, so a console-side download-and-decode client
cannot work for accounts created after 2024-25 — the evidence and the decision are in
[docs/DRM.md](docs/DRM.md). The phone already has the official decoder; the console gets the same
in-game result, without touching DRM.

[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-1ED760)](LICENSE)
[![Platform: PS5](https://img.shields.io/badge/platform-PS5%20(jailbroken)-0B1A12)](https://github.com/ps5-payload-dev/sdk)
[![Status: hobby project](https://img.shields.io/badge/status-hobby%20project-FFCC66)](#about-this-project)

## What it is

| | |
|---|---|
| 📻 **A station of its own** | Last station on the wheel, own icon, live title and artist, *L2 / R2* hint. |
| 🔐 **Your Spotify account** | OAuth with PKCE. Scan the QR with your phone, approve, paste the address back. The token stays on the PS5 and renews itself. |
| 📱 **QR for the phone** | The home-screen tile opens a page with a QR code and the address of the settings page. |
| 📚 **Playlists and search** | Your playlists (private ones too) and liked songs from the Spotify Web API; search a song and it plays next. |
| 🎮 **Controller shortcuts** | On the station, **L2 / R2** send next/previous to Spotify; a connected phone gets the same commands. |
| 🔊 **Phone-cast audio** | Your phone streams 48 kHz stereo PCM over Wi-Fi; the payload mixes it into the game's radio. Also accepts 44.1 kHz and mono. |
| 🌐 **English and Spanish** | English by default; one click on the page switches it (and the notifications) to Spanish. |

## Requirements

| | |
|---|---|
| **Console** | Jailbroken PS5 with an ELF payload loader on port **9021** (elfldr) and **kstuff**. |
| **Game** | **Miami Simulator, `PPSA38500`, version 01.002.001.** The radio injection uses that version's addresses; other versions are detected and ignored. |
| **Network** | Internet on the PS5. The phone must be on the **same Wi-Fi** as the console (for the audio, and for the settings page). |
| **Spotify** | Free account: playlists, search, and playback started from the page. **Premium** also allows the page and L2/R2 to control playback directly. |
| **Phone sender** | [ps5-cast-sender](https://github.com/DanBudszzz/ps5-cast-sender) (Android), or any sender that speaks the protocol below. |

## Installation

1. Download `miami-spotifyradio.elf` from [Releases](https://github.com/DanBudszzz/miami-spotifyradio/releases), or build it (see below).
2. Send it to the console (before or after starting the game):

   ```
   nc <PS5-IP> 9021 < miami-spotifyradio.elf
   ```

3. Wait for the notification with the settings address, e.g. `http://192.168.1.50:9201`. A **Miami SpotifyRadio**
   tile also appears on the home screen, with the QR code.

The payload coexists with Miami YTRadio only if that one is not running: both use the game's hidden station and
port 9201. Turn one of them off.

## Setup (once): your own Spotify app

The console cannot keep a shared client secret, so each install registers its own free Spotify app. It takes a
minute:

1. Open [developer.spotify.com/dashboard](https://developer.spotify.com/dashboard) and **Create app**. Any name,
   type **Web**.
2. In **Redirect URIs** add exactly `http://127.0.0.1:9201/callback` (loopback addresses may use any port).
3. Tick **Web API**, save, and copy the **Client ID**.
4. Open the settings page and paste it in the setup card.

While the app is in *Development mode*, only the Spotify accounts you add under **User management** can sign in
(up to 25). That is the only account this console needs.

## Using it

1. **Connect Spotify** on the page. It shows a QR and a link: open it on your phone, sign in and approve. The
   browser then tries to reach `http://127.0.0.1:9201/callback` on the phone and fails — that is expected; copy
   that address and paste it in the page. The token is stored at `/data/vi-spr/auth.json` and never shown.
2. **Pick a playlist** or **search** a song. The page tells your Spotify to play it.
3. **Start the phone sender** and press play. The audio reaches the console: gets in a car in the game and the
   last station on the wheel is the one playing.
4. **L2 / R2** on the wheel change songs. Premium accounts are controlled through the Web API; otherwise the
   command goes to the phone as `CMD:NEXT` / `CMD:PREV`.

### If the page says "waiting for the phone"

Spotify is playing, but no PCM is arriving: open the sender, check the phone is on the same Wi-Fi, and that the
console's IP is right (port `9100/tcp`). `tools/mock-sender.py` proves the console side without a phone.

## Protocol (for the phone side)

TCP `9100`, one client at a time. Two shapes:

```
raw     S16LE interleaved stereo 48 kHz             (what ps5-cast-sender sends)
framed  "SPR1" + u32 version(1) + u32 rate + u32 channels + u32 reserved, then S16LE
```

The console sends newline-terminated control lines back on the same socket: `CMD:HELLO` on accept, then
`CMD:NEXT`, `CMD:PREV`, `CMD:PAUSE`, `CMD:PLAY` when the game's controls fire. Audio is resampled to 48 kHz and
duplicated to stereo if needed; the game's ring buffer takes it from there.

## Troubleshooting

| Problem | What to try |
|---|---|
| The station is not on the wheel | Game version must be 01.002.001. Get in a vehicle and open the wheel: it is the **last** station. |
| Spotify never finishes the sign-in | The redirect URI in the Spotify app must be exactly `http://127.0.0.1:9201/callback`. Finish on the phone and paste the address it lands on into the page; the console browser is deliberately not used, because opening it takes the payload down with it. |
| "Premium is needed to control playback" | Free accounts can play what you pick from the page, but not be remote-controlled. L2/R2 fall back to the phone sender. |
| No sound, text updates | The Web API part works and the cast part does not: open the sender, check port 9100 and the console IP. |
| Nothing happens on play | Spotify must be open and logged in on the phone; the page only sends commands to it. |
| Page does not open | Exact address from the notification, same network, and no other payload holding port 9201. |

Logs: `/data/vi-spr/radio.log` (everything: Spotify, cast, game). `GET /api/status` has the live state.

## Known limitations

- **The phone must be awake and on the same network** while listening. There is no cloud relay.
- Audio quality is whatever the sender produces; the console does not re-encode.
- The Spotify Web API is used the way it is meant to be: no downloads, no DRM circumvention, nothing stored
  beyond the OAuth token.
- Only one game version, because the radio injection uses fixed addresses (same as upstream).
- Free accounts cannot be remote-controlled (Spotify's rule); they can only be *started* from the page.
- iPhone has no sender app yet (an AirPlay receiver is possible, but not written).
- Spotify's Development-mode app allowlist (25 users) applies.

## Building from source

Linux or macOS with the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk):

```
bash tools/deps.sh                                     # mbedTLS 3.6.4 + Mozilla CA roots
PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk bash tools/build.sh
# output: build/miami-spotifyradio.elf

bash tools/test-host.sh          # PKCE, redirect parsing, resampling
bash tools/test-host.sh --https  # same TLS/HTTP code against accounts.spotify.com and api.spotify.com
```

No FFmpeg, no curl, no pacbrew: TLS is mbedTLS (vendored at a pinned version), JSON is yyjson, and the game
integration is upstream's VI-Patch code. The ELF is ~2 MB.

## About this project

A hobby fork, shared **as is, with no warranty**. It builds on Miami YTRadio (tepaseointenso), VI-Patch (ZiZc3),
ps5-discord's TLS layer (DanBudszzz), yyjson, qrcodegen and mbedTLS. Details in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). GPL-3.0, like upstream.

Unofficial fan project. Not affiliated with or endorsed by Spotify, Sony or the Miami Simulator developers.
All trademarks belong to their respective owners.
