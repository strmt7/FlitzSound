# FlitzSound for Windows 11

WinUI 3 / Windows App SDK shell over the shared C++ core
(see ../../docs/ARCHITECTURE.md). Milestone M3 in ../../docs/ROADMAP.md:
library/albums/artists/playlists, now playing, gapless PCM pipeline with
Media Foundation + FFmpeg-fallback decoders, WASAPI shared/exclusive
output, SMTC, MSIX packaging.

.fls playback streams through a MediaStreamSource that decodes
bounded PCM chunks on demand via the core's fs_decode_range
(FlitzStreamSource.cs); common formats play through OS decoders.
Unknown-length (streaming-encoded) .fls files are not yet playable
on Windows — fs_decoder_* feeding is the follow-up.
