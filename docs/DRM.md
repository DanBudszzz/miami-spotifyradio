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

**The phone decodes, the console plays.** Spotify's own app on the phone already has the keys it is entitled
to; it streams the decoded audio nowhere, so the sender captures the system mix (Android `REMOTE_SUBMIX` /
MediaProjection) and sends 48 kHz S16 PCM to the payload. The game's radio receives PCM and cannot tell the
difference. Nothing is decrypted, extracted or redistributed by this project.

Two independent halves keep the door open:

- `src/ingest.c` only knows "PCM in, game ring buffer out".
- `src/spotify.c` only knows the Web API (account, playlists, search, player control, now-playing).

If a console-side source becomes possible, it slots in as a third module that produces PCM; the station,
label, controls, web page and account code do not change.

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

## A note on the alternative that does exist

The phone-cast design also covers anything else the phone can play, but this fork deliberately stays
Spotify-shaped: the account, the playlists, the search, the now-playing label and the skip commands all come
from Spotify's Web API, so the station behaves like a Spotify station even though the bytes arrive from the
phone.
