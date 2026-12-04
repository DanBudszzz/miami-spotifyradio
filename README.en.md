# VI-YTM · YouTube Music radio for Miami Simulator (PS5)

**[Versión en español](README.md)**

A payload for jailbroken PS5 consoles that adds one more station to the **Miami Simulator** radio wheel. It plays
**YouTube Music**: your playlists, "Liked music", public playlists or songs you search for. The PS5 itself searches,
downloads and decodes the audio, so no computer has to stay on. Everything is controlled from a web page the console
serves, from your phone, your computer or the PS5's own browser.

<p align="center">
  <img src="docs/images/web-es.jpg" width="62%" alt="Settings page">
  <img src="docs/images/web-phone-es.jpg" width="22%" alt="Settings page on a phone">
</p>

> [!IMPORTANT]
> **Disclaimer: a personal project made with AI.** This payload was developed with the help of artificial
> intelligence (Claude, by Anthropic), based on the **Custom radio** patch of
> [VI-Patch](https://github.com/ZiZc3/VI-Patch). It is a personal project, shared as is, **with no warranty** and
> **no commitment to keep updating it**. If a game, firmware or YouTube update breaks it, there may be no fix. Use it
> at your own risk.

## What it does

- **Its own station on the radio wheel**: the last one, with a YouTube Music icon and named after the playlist that
  is playing. Below the name it shows the song, the artist and an "L2 Change song R2" hint.
- **Your YouTube account**: sign in with a TV code (no cookies or passwords). Your playlists show up, private ones,
  "Liked music" and mixes included.
- **Song search**: the song you pick plays right away, then the radio goes on with your playlist.
- **Without an account**: paste a link to a public or unlisted playlist, or to a song.
- **Controls**: previous, next, pause, volume (0–200 %) and picking a song from the queue, all from the web page.
  - In the game, with the wheel open on the station: **R2** skips to the next song and **L2** goes back.
  - While driving: **L3 + D-pad right/left**.
- **Live title**: the wheel's text updates without closing it.
- **Home screen app** ("YT Music Radio"): opens the console's browser on a QR code and the address to set the radio up
  from your phone.
- **Console language**: the web page, notifications and texts are in English or Spanish.
- **Works alongside [another payload](another payload project)** without touching its settings or memory.

<p align="center"><img src="docs/images/app-qr-es.jpg" width="70%" alt="The app's page on the PS5, with a QR code"></p>

## Requirements

| | |
|---|---|
| **Console** | Jailbroken PS5 with an ELF payload loader on port **9021** (elfldr) and **kstuff**. Tested on firmware **10.01**. |
| **Game** | **Miami Simulator `PPSA38500`**, the same build **VI-Patch 1.9.2** targets. On another game version the payload changes nothing and says so in its log. |
| **Network** | Internet on the PS5. To set it up from a phone or computer, that device must be on the same network as the console. |
| **Account** | Optional. Without one, public and unlisted playlists, song links and search all work. |

**You don't need VI-Patch.** VI-YTM already carries the radio part it needs. If you also use VI-Patch, don't turn on
its "Custom radio" group at the same time: both use the same hidden station of the game.

## Installation

1. Download `vi-ytm.elf` from the latest [release](../../releases/latest).
2. Send it to the payload loader (port 9021) with PS5Upload, Payload Manager or from a computer:
   ```bash
   nc <PS5-IP> 9021 < vi-ytm.elf
   ```
   You can send it before or after starting the game. To have it start by itself, store it in your payload manager
   with autoload.
3. The PS5 shows a notification with the settings address: `http://<PS5-IP>:9201`. The first time, the
   **YT Music Radio** app also appears on the home screen.
4. Open that address and choose what plays:
   - **With your account**: press **Connect with YouTube**, open the address shown on your phone, enter the code and
     pick a playlist.
   - **Search**: type a song or an artist and tap it.
   - **Paste a link**: a YouTube or YouTube Music playlist or song.
5. In the game, get in a vehicle and open the radio wheel: the station is the last one.

**To update**, send the new payload: the new copy closes the old one and takes its place. The station is not
duplicated and the game doesn't need a restart. Still, save your game first, just in case.

## Use and privacy

- The YouTube session is stored only on the console (`/data/vi-ytm/auth.json`, the refresh token only) and renews
  itself. **Sign out** deletes it from the console. It is deliberately not revoked at Google: the grant is the
  "YouTube for TV" one, and revoking it would also sign out YouTube on your TVs.
- The web page never shows the token. Anyone on your local network can open the page, see your playlists and choose
  what plays. Don't expose port 9201 to the Internet.
- The playlist, its name, the volume and the current song are saved in `/data/vi-ytm/settings.json` and restored on
  the next start.
- To turn off the live wheel title, create `/data/vi-ytm/radio/radio.txt` with the line `live_label=0`.

## Known limitations

- If YouTube changes its clients or responses, search or audio download may stop working until the code is adapted.
- It only works with the game build above; the memory addresses are those of that version.
- At most about 1500 songs per playlist are loaded with an account (1000 without one). It starts playing with the
  first page.
- YouTube Music artist mixes can't be loaded. Song mixes bring about 13 songs.
- After updating or restarting the payload the song is kept, but not the position inside it.
- On the wheel, the song and artist use the same font size as the station name.
- **Live title**: to refresh it, the radio hops to the neighbouring station for an instant and back. With the wheel
  open, the new song starts after that hop, less than a second later. If anything fails, it turns itself off for that
  game session, and the new title shows when the wheel is reopened.
- Live streams and videos longer than 20 minutes are left out of search results.

## Building from source

Tested on macOS (Apple Silicon) with Homebrew.

- [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) (`PS5_PAYLOAD_SDK`).
- Libraries ported by [PacBrew](https://github.com/ps5-payload-dev/pacbrew-repo) v0.40.2 (`RADIO_PORTS`): curl,
  OpenSSL, FFmpeg and their dependencies.
- LLVM and lld from Homebrew (`brew install llvm lld`).

```bash
PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk RADIO_PORTS=/path/to/pacbrew bash tools/build.sh
# output: build/vi-ytm.elf
bash tools/test-host.sh        # tests on the computer (decoding, link validation)
```

Internals (how it hooks into the game, memory, coexistence with another payload, diagnostics and tools) are described, in
Spanish, in [docs/TECHNICAL.md](docs/TECHNICAL.md).

## Credits

This project exists thanks to other people's work:

- **[VI-Patch](https://github.com/ZiZc3/VI-Patch)** by **ZiZc3**: all the game integration comes from its
  **Custom radio** group. That covers the hidden station, injecting audio into the game's player, the name on the
  wheel, the icon, L2/R2 and the hop behind the live title. It lives in `vendor/vipatch`, adapted to stay clear of
  another payload.
- **[lowbit](https://github.com/lowbit)**: the work behind the song name on the wheel, L2/R2, live broadcast and
  loudness levelling of Custom radio (as credited by VI-Patch).
- **[ytps5](https://github.com/haasele/ytps5)** / youtube-tv by **BlackBearReloaded**: the YouTube client (InnerTube,
  URL deciphering and TV-code sign-in), in `vendor/yt` (GPL-3.0-or-later).
- **[another author / another payload](another payload project)**: the reference for living alongside its frame generator.
- **[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk)** and **PacBrew** (ps5-payload-dev, john-tornblom and
  contributors): the base for building payloads and the ported libraries.
- **[QR Code generator](https://github.com/nayuki/QR-Code-generator)** by Project Nayuki (MIT) and
  **[yyjson](https://github.com/ibireme/yyjson)** (MIT).
- **FFmpeg**, **curl** and **OpenSSL**: audio decoding and HTTPS.
- The home screen web app follows the approach of Payload Manager and Kraken Mount (`param.json` with `deeplinkUri`).
- Developed with the help of **Claude** (Anthropic).

More licence details in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Licence

[GPL-3.0](LICENSE). It includes code adapted from VI-Patch and from ytps5/youtube-tv, which keep their authors'
copyright.

Unofficial project, not affiliated with the developer Games, Take-Two, Sony or Google/YouTube. Miami Simulator, PlayStation and
YouTube are trademarks of their respective owners.
