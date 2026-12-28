<h1 align="center">
  <img src="romfs/gfx/logo.png" alt="3DSpotify" width="256">
</h1>

<p align="center">
  Unofficial Spotify client for the Nintendo 3DS
</p>

<p align="center">
  <a href="https://github.com/davidabejon/3DSpotify/releases/latest"><img src="https://img.shields.io/github/v/release/davidabejon/3DSpotify?label=Release&color=1DB954" alt="Release"></a>
  <a href="https://github.com/davidabejon/3DSpotify/releases"><img src="https://img.shields.io/github/downloads/davidabejon/3DSpotify/total?label=Downloads&color=007EC6" alt="Downloads"></a>
  <a href="https://db.universal-team.net/3ds/3dspotify"><img src="https://img.shields.io/badge/Universal--DB-Available-8A2BE2" alt="Universal-DB"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/davidabejon/3DSpotify?label=License&color=8A8A8A" alt="License"></a>
</p>

<p align="center">
  <a href="https://github.com/davidabejon/3DSpotify/releases/latest"><b>Download</b></a> ·
  <a href="#installation"><b>Install</b></a> ·
  <a href="https://davidabejon.github.io/3DSpotify/"><b>Website</b></a> ·
  <a href="README_es.md"><b>Español</b></a>
</p>

<p align="center">
  <img src="assets/playing.png" alt="Now playing" width="350">
  <img src="assets/results.png" alt="Search results" width="350">
</p>

> [!WARNING]
> **Spotify account compatibility**
>
> Some Premium accounts, apparently those created after a certain date, can no
> longer get the audio keys 3DSpotify needs. Sign-in and search work, but every
> song fails with `Audio key refused (0x0001)`, even though the account plays
> normally in the official apps.
>
> This is a Spotify-side restriction that affects every librespot-based client
> ([librespot#1649](https://github.com/librespot-org/librespot/issues/1649)),
> not a problem with the app or your console. A future remote-control mode, to
> control Spotify playing on another device, will work with every account.

## Overview
This repository contains:
- The native 3DS client, with its entry point in `source/main.c` and UI modules in [source/ui](source/ui), which pairs the account on-console, searches for songs, artists, albums and playlists, and plays audio locally with album artwork.
- Independent protocol probes and build/test tooling in `source` and `tests`.

## Requirements
- Spotify **Premium** account.
- A Nintendo 3DS with Homebrew Launcher and Wi-Fi access.
- To build from source: devkitPro with devkitARM, libctru, citro2d, citro3d and 3dsxtool, plus Python 3.12 or newer.

Audio preparation exchanges OAuth for reusable AP credentials, then
authenticates a new AP connection before requesting the audio key, following
librespot's login flow. These AP credentials stay in memory and are never logged
or saved. The library token they are traded for lasts about an hour: the app
renews it in the background before it expires, or after the server refuses it
(401), so a long session needs no reconnecting. A key refusal displays the server code; it does not by itself prove
that the account lacks Premium.

## Installation

Every release ships `3DSpotify.3dsx` (Homebrew Launcher) and `3DSpotify.cia`
(HOME Menu). Pick one of these methods:

### Universal Updater

1. Open **Universal Updater** on the console.
2. Search for **3DSpotify** and select it.
3. Install the `.cia` or the `.3dsx`.

### QR code with FBI (`.cia`)

- Open **FBI** and choose **Remote Install → Scan QR Code**.

<img src="site/assets/qr-cia.svg" alt="QR code with the download link of 3DSpotify.cia" width="180">

The code links to the [latest `.cia`](https://github.com/davidabejon/3DSpotify/releases/latest/download/3DSpotify.cia).

### Manually

- **`.3dsx`:** download [`3DSpotify.3dsx`](https://github.com/davidabejon/3DSpotify/releases/latest/download/3DSpotify.3dsx),
  copy it to `SD:/3ds/3DSpotify/` and open it from the Homebrew Launcher.
- **`.cia`:** download [`3DSpotify.cia`](https://github.com/davidabejon/3DSpotify/releases/latest/download/3DSpotify.cia),
  copy it to the SD card, install it with FBI and open it from the HOME Menu.

Settings and downloads are kept in `SD:/3ds/3DSpotify/`.

## Using the app

### Signing in

On first launch, the console shows a code on the top screen. Open
`spotify.com/pair` on a phone or computer, sign in, enter the code and accept,
or scan the QR code on the bottom screen. The credential is saved to the SD
card, so later launches connect on their own.

If the session can't start, the bottom screen explains why: **A** retries,
**Y** pairs again with a new code and **START** exits. **SELECT** switches the
language on any screen. Once signed in, **START** asks for a second press
before it closes the app.

### Tabs

| Tab | What it holds |
|---|---|
| **Home** | Liked Songs, your downloads and your six most recent playlists (**Show more** lists up to 24). |
| **Search** | Songs, artists, albums and playlists, plus your last three searches. |
| **Playing** | The current track, its controls and the volume. |
| **Settings** | General, Playback, Downloads, Account and Updates options. |

- Tap a tab, or use **L/R** (and **ZL/ZR** on New 3DS), to switch. Music keeps
  playing on every tab.
- The top screen shows a status bar (time, Wi-Fi, battery, sleep timer), and
  below it the logo, the now-playing card, or the card of whatever is
  highlighted.

### Controls

| Button | Home | Search | Playing | Lists (album, artist, playlist) |
|---|---|---|---|---|
| **A** | Open playlist | Play song / open result | Pause / resume | Play from that song |
| **B** | — | Back | Back to the tab you came from | Back one level |
| **X** | — | Song detail | Show/hide lyrics | Song detail |
| **Y** | Search | New search | Queue | Shuffle on/off |
| **Circle Pad** | Move | Move | Scroll plain lyrics | Move |
| **D-pad** | Move | Up/down: move · left/right: result type | Left/right: track · up/down: volume | Move |

On **Search**, you can also swipe sideways on the results to change the type.

On the **Playing** tab, tap the title, artist or album to open its detail, and
drag the progress bar to seek once the track is fully loaded. From then on,
**previous** starts the song over after its first 3 seconds. The buttons at
either side of the controls switch shuffle and cycle repeat (off, queue, song).
Tap "3 of 24", or press **Y**, to see the queue: play any song in it, or press
**X** twice to remove one. A single song is
followed by an endless radio of similar songs; an album or playlist plays its
own list, in order or shuffled.

The shuffle button beside a playlist's download one turns shuffle on and plays
one of its songs at random. The song playing is marked in albums, playlists and search results. You can
skip while a song loads or after it fails; online, a failed one is skipped on
its own, stopping after three failures in a row. Unplugging the headphones
pauses the music.

Closing the app keeps the queue, the position in the song, the volume and the
tab: the next start shows them, and **A** carries on from there, once the download gets to that point. **Settings →
General → Tab on start** can open a fixed tab instead.

### Lyrics

Press **X** on
the **Playing** tab to swap the cover for the lyrics on the top screen. Synced
lyrics follow the song; plain ones scroll with the Circle Pad. They are on by
default; **Settings → Playback → Lyrics** turns them off.

> [!IMPORTANT]
> Lyrics come from [LRCLIB](https://lrclib.net), a third party that is not
> Spotify. With the setting on, the app sends it the title, artist, album and
> length of each track you play. With it off, the app never contacts
> lrclib.net.

### Downloads and offline mode

Songs, albums and playlists (Liked Songs too) can be saved to the SD card from
their detail screen, or with the download icon on the **Playing** tab. They download in the
background, one song at a time. Spotify limits how many audio keys an account
can request, so a large playlist takes a while.

- A downloaded playlist shows **Sync (+3 −1)** when it changed on Spotify;
  **Sync** fetches the new songs and removes the old ones.
- **Settings → Downloads → Download manager** lists every download by state,
  with the space used and free on the SD card.
- Downloads stay encrypted and only play on the console and account that
  downloaded them.

Without Wi-Fi, or when Spotify can't be reached, the app starts offline and
plays only what is downloaded. It does the same if the Wi-Fi drops while it is
open: downloaded music keeps playing, and a download in progress waits for the
connection. **Retry connection** (Home) or **Reconnect**
(Settings) brings it back online without stopping the music.

### Settings

| Category | Options |
|---|---|
| **General** | Language, tab on start, status bar, what closing the lid does, clear recent searches. |
| **Playback** | Stereo or mono, streaming quality (96/160/320 kbps; a track too long to fit, about 5 minutes at 320, uses a lower one), lyrics, sleep timer. |
| **Downloads** | Download manager, sync playlists on start, download quality. |
| **Account** | Reconnect, pair another account. |
| **Updates** | Installed and latest version, check for updates, release notes, check on start. |

## Building the native client

Install devkitPro with devkitARM, libctru, citro2d, citro3d and 3dsxtool, plus
Python 3.12 or newer. From the repository root:

```powershell
python source\build.py --app 3dspotify --fetch-deps --debug
```

The default and only full-client target is `3dspotify`. Omit `--debug` for an
optimized release build. The pinned downloads
verify mbedTLS 3.6.7, `stb_vorbis` and `qrcodegen` 1.8.0 (the pairing QR code);
the Vorbis header is generated from that same verified source.
Once dependencies have been downloaded, builds can omit `--fetch-deps`.

Run the build and integration tests from the repository root with:

```powershell
python -m unittest discover -s tests
```

The C tests for search encoding, queue boundaries, and cancellation run when a
host C compiler is available; otherwise unittest reports them as skipped.

GitHub Actions ([ci.yml](.github/workflows/ci.yml)) runs these tests and the TLS
tests (`tests/tls3ds_test.c`) on Linux and builds the `.3dsx`, on every pull
request to `main`.

The artifact is written to
`source\dist\3ds\3DSpotify\3DSpotify.3dsx`. Copy it to
`SD:/3ds/3DSpotify/` and launch it from the Homebrew Launcher, or send it
from the PC with:

```powershell
3dslink.exe source\dist\3ds\3DSpotify\3DSpotify.3dsx -a <CONSOLE_IP>
```
`3dslink` is part of devkitPro's tools.

To install it on the Home Menu instead, build the CIA as well (needs
`makerom` and `bannertool`, both part of devkitPro's tools):

```powershell
python source\build.py --cia
```

This writes `source\dist\3ds\3DSpotify\3DSpotify.cia`; copy it to the SD
card and install it with FBI or a similar CIA installer (requires custom
firmware). The app creates `SD:/3ds/3DSpotify/` if needed and keeps its
settings and local data there.

Both the `.3dsx` and the `.cia` pack the repository's `romfs/` directory,
which the app reads as `romfs:/`; the build stops if it is missing. It holds
the logo of the top screen, `romfs/gfx/logo.png`:

- your own artwork, with no Spotify name or logo;
- an 8-bit RGBA PNG of at most 256×128 px, drawn 1:1 without scaling (a
  larger image is not loaded); its alpha channel is kept, soft edges
  included.

Without a usable logo the top screen shows the app name as text instead.

## Probes

The probes are small standalone apps, each testing one step of the client on
its own. They were used to build it up piece by piece and are still handy for
diagnosing problems on real hardware. Run them one after another in the order
below: each step builds on the previous ones (for example, the later probes use
the token that `probe_pair` stores), so the first one that fails points to the
problem.

| Target | What it checks |
|---|---|
| `probe_tls` | TLS 1.2 handshakes and an HTTPS request against Spotify's hosts, with timings. Writes `spotify-tls.log` beside the `.3dsx`. |
| `probe_pair` | Pairing the console through spotify.com/pair and storing the token on the SD card. |
| `probe_ap` | Logging in to Spotify's access point and keeping the session alive. |
| `probe_meta` | The full sign-in chain, then reading the library and a track's metadata. |
| `probe_audio` | Decoding Ogg Vorbis and playing it through NDSP (reads `test.ogg`; no network). |
| `probe_play` | One track end to end: every audio file it offers, audio key, download, decryption and playback. Reads the track from `spotify-play-uri.txt` (a URI or share link) next to the `.3dsx` when present. |
| `probe_search` | Search by type through the service Spotify's web player uses: finding its query hash on open.spotify.com, the headers it accepts, the shape and timing of every kind of result, a stale hash, and today's search for comparison. Writes `probe_search.log` and the replies (`probe_search_*.json`, with the username blotted out) beside the `.3dsx`. |
| `probe_artist` | What an artist's metadata carries for its detail view: size and fields of the reply, the biography, the albums, singles and compilations with their names, dates and order, and two candidate sources of monthly listeners with their timings. Reads up to three more artists from `probe_artist.txt` (an id, URI or link per line). Writes `probe_artist.log` and the replies (`probe_artist_*.json`, `probe_artist_1_metadata.bin`, with the username blotted out) beside the `.3dsx`. |
| `probe_sync` | What syncing a downloaded playlist relies on: the playlist's revision and whether it changes with its contents, the cost of its whole track list in one request and in pages, the list against the downloads index, and deleting a downloaded file while it is open (on a copy). Reads the playlist from `probe_sync.txt` (a URI or link, or `liked`); without it, the first playlist downloaded. Asks for an edit on another device and measures again. Writes `probe_sync.log` beside the `.3dsx`. |
| `probe_status` | What the status bar reads, once a second and timed: the clock, ptm's battery level, charge and charger, the MCU's battery percentage (if `mcu::HWC` opens), the Wi-Fi strength and AC's status, and the headphones. **A** marks the log, **START** quits. Writes `sdmc:/3ds/3DSpotify/probe_status.log`. |

Build one with `--app`, for example:

```powershell
python source\build.py --app probe_tls --fetch-deps
```

The output goes to `source/dist/3ds/<target>/`; copy that folder to
`SD:/3ds/<target>/` and launch it from the Homebrew Launcher.

## License and credits
- License: Apache License 2.0 — see the `LICENSE` file at the repository root.
- Author: David Abejón.
- Based on [SpotiBacan](https://github.com/ohquebacan/spotibacan) by
  [ohquebacan](https://github.com/ohquebacan). The `source/platform3ds/`
  directory, the `source/probe_*/` directories and `source/build.py` come from
  that project and have since been modified for 3DSpotify. See `NOTICE`.
- Included libraries: stbi (stb_image) at `include/stb_image.h` and other dependencies pinned by the native build.