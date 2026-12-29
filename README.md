# JellyMusic for Sailfish OS

JellyMusic is a native Sailfish OS music player for your Jellyfin server.
Browse your library, play existing playlists, follow synchronized lyrics
and download albums for offline listening.

**[Download JellyMusic 4.5 for ARM64](https://github.com/motobecane41/harbour-jellymusic/releases/download/v4.5/harbour-jellymusic-4.5-2.aarch64.rpm)** · [Release notes and checksums](https://github.com/motobecane41/harbour-jellymusic/releases/tag/v4.5)

## Getting started

1. Install the aarch64 RPM on your ARM64 Sailfish OS phone.
2. Open JellyMusic and enter your full Jellyfin server URL. Use HTTPS with a certificate your phone trusts.
3. Sign in with your Jellyfin username and password to access your favorites and listening history.
4. Open **My music**, choose an album and tap a track to play it.

JellyMusic checks the system language at launch. The interface appears in French on French-language systems and in English everywhere else.

The optional API key signs you in as the first user returned by the server.
JellyMusic stores your session, including the username and access token or API key, in Sailfish Secrets. Your password is never saved.
On upgrade, JellyMusic reads the session back from Secrets before replacing `session.json` with a reference. If migration fails, a warning appears and the previous file remains in plain text until migration succeeds or you sign out.
Open the pull-down menu in **My music** to change server settings. Signing out clears the session and playback queue.

## Listening to music

- **Browse and search.** Find recent albums in **My music**. Pull down to refresh the selection, switch libraries or open the queue. Sort artists and albums by name or date.
- **Manage tracks.** Long-press a track to select **Play next**, **Add to queue**, manage favorites or download it. In the queue, long-press a track to move or remove it.
- **Open the player.** Tap the track title in the player bar or swipe up on it to open **Now playing**. Drag the progress bar to seek. In landscape mode, playback controls move to the right when space permits.
- **Follow lyrics.** Tap **Lyrics** in **Now playing**. If Jellyfin supplies timestamps, the current line follows playback.
- **Save favorites.** Tap the heart while online. On narrow screens, use the pull-down menu in **Now playing**.
- **Shuffle and repeat.** Shuffle an album or genre, or shuffle the queue around the current track. Repeat cycles through off, repeat track and repeat queue. After five seconds of playback, the previous button restarts the current track.
- **Set a sleep timer.** In **Now playing**, choose **Sleep timer** to pause after 15, 30, 45 or 60 minutes, or stop at the end of the current track before it repeats or advances. Changing tracks cancels the end-of-track option. Closing the app clears the timer.

Library-wide shuffle requests 50 tracks at a time and asks Jellyfin for more as the queue runs low. JellyMusic skips duplicates. Playback can end if the server returns no new tracks.

JellyMusic saves your position every 15 seconds, when paused and on normal exit. It restores the queue and position on launch. Press play to resume.
Completed online plays are reported to Jellyfin. Offline plays stay on the phone.

## Offline listening

Downloads are grouped by server and user under `~/.local/share/io.github.motobecane41/harbour-jellymusic/offline/`. Track names and other metadata are in the `.audio.json` files next to the `.audio` files.

1. Long-press a track in an album or search results and choose **Download**. You can also tap **Download** in **Now playing**. Pull down in an album, playlist or queue to download the whole list.
2. Open **My music → Offline** to check progress and storage use or cancel active downloads. Filter by title, artist or album to shuffle only matching tracks.
3. Tap a track to play the local copy, even after restarting in airplane mode. Long-press to remove the local copy without changing the server.

Stay signed in. Signing out hides downloads until you sign back in to the same server with the same account.
Original audio files and available artwork use internal storage. If a download stops or artwork is missing, download the album again while online to retrieve missing files.

## Compatibility

The ARM64 package was built with the Sailfish OS 5.1.0.11 SDK. JellyMusic streams original files without transcoding, so playback depends on the codecs installed on your phone. System media controls use `Amber.Mpris` when available. Sailjail sandboxing is disabled to allow GStreamer playback.

## Building and deploying

From the repository root, use the Sailfish SDK to build an RPM in `RPMS/`.

```sh
sfdk -c no-fix-version build
```

To build, install and launch on a development phone with SSH access, set `PHONE` to its IP address or put the address on the first line of an untracked `.phone` file. Then run `./deploy.sh`. The script sets the global SDK target to `SailfishOS-5.1.0.11-aarch64` and uses the root and defaultuser accounts on the phone.

For local debugging, temporarily add `CONFIG += jellymusic_debug` before `contains(CONFIG, jellymusic_debug)` in `harbour-jellymusic.pro`. This enables the `grab-request` and `play-request` hooks and logs Qt and QML messages to `~/.local/share/io.github.motobecane41/harbour-jellymusic/qml-errors.log` on the phone.

## Source layout

| Path | Purpose |
| --- | --- |
| `src/jellyfinclient.*` | Authentication, library browsing, search, pagination, streaming URLs and sessions |
| `src/imagecache.*` | Cover loading and disk cache |
| `src/downloads.*` | Per-account audio and artwork storage |
| `src/rows.h` | Paginated list models |
| `src/player.*` | Qt Multimedia playback, queue, shuffle and track transitions |
| `qml/pages/` | Server settings, library, player and other screens |
| `qml/components/` | Reusable controls, artwork and track rows |
| `qml/cover/` | Sailfish application cover |

## License

[GNU General Public License, version 3 or later](LICENSE)
