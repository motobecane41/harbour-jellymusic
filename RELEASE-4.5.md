Install **harbour-jellymusic-4.5-2.aarch64.rpm** on an ARM64 Sailfish OS phone.

- JellyMusic now saves the session in Sailfish Secrets. Passwords are never saved. On upgrade, JellyMusic verifies the stored session before replacing the old file with a reference. If migration fails, the old file stays in plain text until migration succeeds or you sign out.
- Tap **Download** in **Now playing**, long-press a queued track or pull down to download the queue.
- Album and track headers scroll with the list. Pull-down menus open at the top of the page and rows have room for the cover art.
- All new labels and warnings are available in French and English.

Built with the Sailfish OS 5.1.0.11 SDK. Offline tests passed with simulated secret storage. Device testing of Sailfish Secrets and the new layout is still pending. Sailjail remains disabled for audio playback.
