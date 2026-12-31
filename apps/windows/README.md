# FlitzSound for Windows 11

WinUI 3 / Windows App SDK shell over the shared C++ core
(see ../../docs/ARCHITECTURE.md). Milestone M3 in ../../docs/ROADMAP.md:
library/albums/artists/playlists, now playing, gapless PCM pipeline,
WASAPI shared output with an exclusive-mode capability probe (the
exclusive renderer is not implemented), SMTC, MSIX packaging.
(Media Foundation + FFmpeg-fallback decoders and exclusive output
are milestone goals, not current state.)

.fls playback streams through a MediaStreamSource that decodes
bounded PCM chunks on demand via the core's fs_decode_range
(FlitzStreamSource.cs); common formats play through OS decoders.
Unknown-length (streaming-encoded) .fls files are not yet playable
on Windows — fs_decoder_* feeding is the follow-up.

Library / Albums / Artists / Playlists navigation is implemented,
plus .fls/.flsound file-type association with initial file
activation (double-click opens and plays; a second launch while
running opens a second instance — redirection not implemented):
folder scans read .fls header tags (header only, not the whole
file) and shell music properties for common formats; albums group
by (album artist, album) in disc/track order, artists by track
artist; clicking a group shows its tracks and queues exactly that
list. Playlists persist in a file in the app's local folder, with a
legacy LocalSettings value still read for migration (created
from the current library; missing/inaccessible tracks are counted and reported on
play, never silently dropped). SMTC carries title/artist/album/
track number for .fls (from its tags, with embedded artwork)
and for common formats (from the shell music properties,
filename title when the shell reports none; no artwork).
Compile-verified in CI only
(app-windows job: WinUI build + unsigned MSIX); no real Windows 11
runtime test yet — exact remaining steps in
../../docs/PLAYER_OUTPUT.md.

## Gapless queue advance

The queue plays through a MediaPlaybackList, which Microsoft
documents as rendering items gaplessly (encoder delay/padding
compensation for MP3/AAC; lossless formats need none). The list is
a rolling previous/current/next window: the next track is prepared
(file read, probe, tags, picture, MediaStreamSource) and appended
while the current track plays, with MaxPrefetchTime set so the
system opens it ahead of the transition. The whole queue is not
prepared up front because a prepared .fls track holds its
compressed bytes for decode_range seeking. Manual navigation
outside the window rebuilds the list and is not gapless. If
preloading fails or a track ends before its successor is prepared,
MediaEnded falls back to a direct play attempt that surfaces the
error. Compile-verified in CI only; gapless transitions, seek, and
SMTC behaviour on a real Windows 11 machine are untested.

## WASAPI exclusive: research and current state

Neither MediaPlayer nor AudioGraph has an exclusive-mode switch;
MediaPlayer.AudioCategory/AudioDeviceType (set to Media/Multimedia)
only describe the stream for shared-mode routing and policy. True
exclusive output requires owning the render pipeline: activate
IAudioClient on an endpoint (MMDeviceEnumerator in this full-trust
packaged app; ActivateAudioInterfaceAsync is the sandboxed-UWP
route), Initialize with AUDCLNT_SHAREMODE_EXCLUSIVE, and feed
IAudioRenderClient buffers from our own decoder thread. That
pipeline must handle exact-format negotiation (the endpoint
accepts the format or Initialize fails — no engine conversion),
AUDCLNT_E_DEVICE_IN_USE and AUDCLNT_E_EXCLUSIVE_MODE_NOT_ALLOWED,
device invalidation, MMCSS thread priority, relinquishing the
endpoint when not actively playing (exclusive streams silence
system sounds and other apps), format changes between queue items
(reinitialize, so gapless only within one format), and shared-mode
fallback. Common formats would additionally need decoding outside
MediaPlayer (e.g. Media Foundation source reader) to feed it.

Current state, plainly: playback is shared-mode. The
"WASAPI exclusive probe (experimental)" toggle runs a capability probe
(WasapiExclusiveProbe.cs) that asks the default multimedia render
endpoint, via IAudioClient::IsFormatSupported with
AUDCLNT_SHAREMODE_EXCLUSIVE, whether it accepts the current .fls
track's exact PCM format (with no .fls track loaded it probes an
assumed 48 kHz/16-bit/stereo format and labels it as assumed; the
probe re-runs on track change while the toggle is on) or a
lossless container variant
(24-in-32, 16-in-32, 8-in-16, plain PCM — each reported as the
variant it is), and reads the endpoint default/minimum device
period via GetDevicePeriod. The probe never calls Initialize, so
it never seizes the device. The toggle persists in LocalSettings.
The exclusive render pipeline itself is not implemented; its
design (event-driven render thread, buffer alignment retry,
format-grouped gapless, invalidation, relinquish-on-pause,
hardware matrix) is in ../../docs/PLAYER_OUTPUT.md. No
bit-perfect/exclusive claim is made until it is built and measured
on real hardware. Signing/Store blockers (owner-only) are listed
in ../../docs/PLAYER_OUTPUT.md.
