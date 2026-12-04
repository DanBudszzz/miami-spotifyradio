# Miami SpotifyRadio

**Your Spotify library on the in-game radio of Miami Simulator, on a jailbroken PS5.** A fork of
[Miami YTRadio](https://github.com/tepaseointenso/miami-ytradio) that keeps the station, the wheel label and the
web page, and swaps the catalogue for Spotify.

The station is real: it is the last one on the radio wheel, its icon is there, the track and artist show under
the name **Spotify**, and **L2 / R2 change songs**. Your playlists, liked songs, search and a pasted link all
live on a page the console serves — and the audio is decoded **on the console**, not cast from your phone.

How that is possible when Spotify refuses audio keys to third-party clients: the Spotify Web API supplies the
metadata, and the console finds the same recording on YouTube, downloads it, decodes it with FFmpeg and feeds
the game's radio ring. The evidence for why Spotify's own audio cannot be used is in
[docs/DRM.md](docs/DRM.md); the trade-offs of the match are in [Known limitations](#known-limitations).

[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-1ED760)](LICENSE)
[![Platform: PS5](https://img.shields.io/badge/platform-PS5%20(jailbroken)-0B1A12)](https://github.com/ps5-payload-dev/sdk)
[![Status: hobby project](https://img.shields.io/badge/status-hobby%20project-FFCC66)](#about-this-project)

## What it is

| | |
|---|---|
| 📻 **A station of its own** | Last station on the wheel, own icon, live title and artist, *L2 / R2* hint. |
| 🔐 **Your Spotify account** | OAuth with PKCE. Scan the QR with your phone, approve, paste the address back. The token stays on the PS5 and renews itself. |
| 📚 **Playlists, liked songs and search** | Your playlists (private ones too), Liked Songs, and search — ten results at a time. |
| 🔗 **Play a specific song** | Tap a search result, or paste any `open.spotify.com` link (song, album or playlist) into the page. |
| 🎮 **Controller shortcuts** | On the station, **L2 / R2** skip within the queue; play/pause comes from the game. |
| 🔊 **Console-side audio** | The console fetches and decodes 48 kHz stereo PCM itself. No phone, no cast, no Spotify app needed while listening. |
| ⚡ **Stream or download** | A switch in the console tab: start playing while the song downloads (default), or fetch and decode each song whole first. |
| 🌐 **English interface** | The page, notifications and wheel texts are in English. |

## Requirements

| | |
|---|---|
| **Console** | Jailbroken PS5 with an ELF payload loader on port **9021** (elfldr) and **kstuff**. |
| **Game** | **Miami Simulator, `PPSA38500`, version 01.002.001.** The radio injection uses that version's addresses; other versions are detected and ignored. |
| **Network** | Internet on the PS5: the console talks to `api.spotify.com` and to YouTube. |
| **Spotify** | Any account (free or Premium). The Web API is only used for your library, search and metadata. |

The phone is only needed once, to approve the Spotify login.

## Installation

1. Download `miami-spotifyradio.elf` from [Releases](https://github.com/DanBudszzz/miami-spotifyradio/releases), or
   build it (see below).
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
2. **Pick a playlist**, **Liked Songs**, a **search result**, or **paste a link**. The console starts matching and
   decoding the first song immediately; the queue is the rest of that playlist (or album / track).
3. **Get in a car** and open the radio wheel: the last station is **Spotify**, already playing. The wheel shows
   the song and artist; the hint line reads **L2 / R2 — Change song**.
4. **L2 / R2** skip through the queue. Pause/resume comes from the game's own radio controls.

The page can be closed once playback starts: the console owns the queue.

### If nothing is heard

- With a full ring and position 0, the game is not consuming the station: select it in a car, not in a menu.
- `GET /api/status` shows the engine state (`Finding the song on YouTube`, `Buffering`, `Playing`, `Paused`) and
  the error for a track that could not be matched.

## Build

Requirements: the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), Python 3, and a host C toolchain.

```bash
bash tools/deps.sh                                  # mbedTLS + CA roots
FFMPEG_MIN=/path/to/ffmpeg-min bash tools/build-ffmpeg.sh   # audio-only FFmpeg 7.0.2
PS5_PAYLOAD_SDK=/path/to/sdk FFMPEG_MIN=/path/to/ffmpeg-min bash tools/build.sh
```

`tools/build-ffmpeg.sh` cross-compiles just the decoders and demuxers this payload needs (Opus, AAC, Vorbis;
Matroska/WebM, MP4, Ogg) into a prefix. The final ELF links them statically. `tools/build.sh` also builds
mbedTLS once and reuses it, and links FFmpeg with `--start-group` because its static libraries reference each
other in a cycle.

## Known limitations

- **The audio is a YouTube match, not Spotify's file.** The console searches YouTube with the Spotify title and
  artist (and the track length), and plays the best result. A live version, a remix or a region-blocked upload
  can differ from the album recording; the page reports when nothing close was found and skips it.
- **Quality follows the upload.** Opus is preferred, then the highest-bitrate AAC stream, decoded to 48 kHz
  stereo — the format the game's radio takes.
- **A song starts after a few seconds.** The search and the first network round trips take about 2–6 s; with
  *stream* on, playback begins as soon as the header and first packets arrive, not after the whole file.
- **Only one game version**, because the radio injection uses fixed addresses (same as upstream).
- **Spotify's Development-mode app allowlist** (25 users) applies.
- No downloads are kept: each track is fetched again when it plays.
- The old phone-cast path (TCP 9100, raw or `SPR1` PCM) is still compiled in as a second audio source, but it is
  no longer needed for Spotify.

## About this project

A hobby project, not affiliated with Spotify AB, YouTube or Rockstar Games. It is a fork of Miami YTRadio by
tepaseointenso and keeps its GPL-3.0 licence and credit; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)
and [docs/TECHNICAL.md](docs/TECHNICAL.md) for the internals.
