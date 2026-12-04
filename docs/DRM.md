# Why the console does not decode Spotify audio

Miami YTRadio's shape — the payload downloads a song, decodes it with FFmpeg and writes PCM into the game's
radio — cannot be reproduced for Spotify. This is not a missing library or a hard port; it is a server-side
decision by Spotify. The fork is built around it, and this file records the evidence so nobody has to
rediscover it.

## What a third-party Spotify client needs

Spotify's audio files are Ogg Vorbis/AAC encrypted with a per-track AES key. A client authenticates, asks
Spotify's key master for that key, and decrypts locally. `librespot` (Rust), `go-librespot` and every
derivative — including the PS5 port tried before this fork — do exactly that.

## What Spotify changed

- **2025-11-21, [librespot#1649](https://github.com/librespot-org/librespot/issues/1649):** tracks fail with
  `error audio key 0 1`; "Unable to load key, continuing without decryption"; every track is skipped.
- **2026-11-07, maintainers:** *"Playback is broken for all Spotify accounts created after a certain cutoff
  (apparently sometime in 2024/2025). […] This is due to a Spotify-side change which prevents older accounts
  from obtaining audio decryption keys. It affects all versions of librespot. No workaround is currently
  known."*
- **2026-11-19, Spotify's answer (quoted by the maintainers):** *"these devices are being phased out for
  security reasons."*
- **2026-11-06, [cliamp#694](https://github.com/bjarneo/cliamp/issues/694):** with a Premium account, the token
  refresh (`/api/token`), `/v1/me`, playlists and track lists all return 200; every audio-key request is
  refused. The same account plays in the official app on the same IP at the same moment. Two independent
  implementations (Rust librespot and go-librespot) fail identically — so it is not a client bug.
- Accounts that predate the cutoff still work; new ones do not. The refusal is per account/cohort, permanent,
  and returned with code 1 from the key master.

## What we measured on this console

On 2026-12-04, firmware 11.60, a librespot-ps5 v2.0.0 build (commit `480e140`) authenticated, loaded the
library and resolved tracks, then failed every track with `error audio key 0 1` on this account — the same
result as the PC builds above. That console-side attempt is archived in the author's `spotify-1160` notes;
this fork does not repeat it.

## The decision

**The console plays a matched recording, not Spotify's file.** The fork keeps Spotify as the source of truth for
*what* to play — the account, playlists, liked songs, search, cover art, titles, durations — and the Web API is
used exactly as documented. For the *bytes*, the engine searches YouTube for the same artist and title, picks the
best-scoring result, downloads the audio stream and decodes it with FFmpeg into the game's radio ring. No Spotify
content is decrypted, extracted or redistributed, and no Spotify key is requested or emulated.

This was chosen over the phone-cast design that preceded it because the phone was doing the playing: the console
now owns the queue, starts the next song before the current one ends, and keeps the station fed with silence
between tracks. The phone is only used once, to approve the OAuth login. It is a match, not a remaster: a live
take, a cover or a region-blocked upload can differ, and the page says so when the match is poor.

The two halves stay separate, so the source can be replaced without touching anything else:

- `src/engine.cpp` only knows "queue of Spotify tracks in, PCM out".
- `src/spotify.c` only knows the Web API.
- `src/ytdl.cpp` and `src/decode.cpp` produce the PCM; `src/ingest.c` remains the alternative phone-cast source.

If Spotify ever lets this account (or any third-party client) fetch keys, the honest fix is to add a Spotify
source that produces PCM and leave the station, label, controls, page and account code as they are.

## What would change our mind

1. **An official headless client that runs on a PS5.** Spotify points people at
   [Spotify Soloist](https://developer.spotify.com/documentation/soloist) as the sanctioned headless path. It is
   an official binary with its own licensing; unless Spotify ships something that runs on a jailbroken console
   and is allowed to be used there, it does not fit. If that changes, this fork should use it.
2. **Evidence that an account can still get keys.** A five-minute test: run librespot 0.8 on a PC with the
   account, play one track, and look for `audio key` in the log. If a track plays, that account is outside the
   cutoff and a `librespot` source backend becomes worth building. Do not build it on the assumption that it
   will work; test the account first.
3. **Spotify reversing the change.** Watch issue #1649; it is locked but still the canonical place.

## What this project will not do

- Extract keys or client credentials from official clients.
- Patch a real Spotify binary, or ship one.
- Pretend that a build "works" when the key master refuses it. `spotify.c` reports refusals verbatim.

## A note on the phone-cast path that remains

The phone-cast design still exists as a second source (`TCP 9100`): it covers anything else the phone can play
and it is useful when a track cannot be matched. It is no longer the main path, and it is not needed to use the
station.
