# [App] JellyMusic 4.4 – Your Jellyfin music library on Sailfish OS

Hi everyone,

I built JellyMusic because I wanted to take my Jellyfin music library with me on my Sailfish phone, even when I’m offline.

It’s a native Sailfish app. You can browse your artists, albums and genres, play existing Jellyfin playlists or start a shuffle from a genre. Long-press a track to play it next, add it to the queue or download it. For a whole album, open its track list and pull down the menu.

One detail I’d especially like feedback on is the lyrics view. Tap the song title in the player bar and choose **Lyrics**. If your server provides timed lyrics, the current line follows the music.

**[Download JellyMusic 4.4 for ARM64](https://github.com/motobecane41/harbour-jellymusic/releases/tag/v4.4)**

Install the aarch64 RPM and sign in with your Jellyfin server URL and account. The interface follows your system language, with French and English available. Other languages default to English.

This build uses the Sailfish OS 5.1.0.11 SDK. Audio plays in its original format, so codec support depends on your phone. Sailjail sandboxing is disabled for playback.

If you try it, I’d love to know how the controls fit on your screen and how well offline playback works for you. Please include your phone model, Sailfish OS version and Jellyfin version in any bug reports.

Thanks for giving it a spin!
