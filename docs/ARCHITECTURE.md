# Architecture

One shared C++20 core, two genuinely native shells. A cross-platform UI
(Qt/Flutter) was considered and rejected: the hard parts of a great
player — OS media session, background playback, file access, audio
output paths, packaging — are platform-specific anyway, and native
shells are what make the interface feel elegant instead of imitated.

```
                 ┌────────────────────────────────────────┐
                 │  Shared C++20 core (core/)             │
                 │  .fls codec + container + tags/picture │
                 │  (queue/gapless/DSP: shells or unbuilt)│
                 └──────────────┬─────────────────────────┘
                    C ABI / JNI │            │ C ABI / P/Invoke
        ┌───────────────────────┴───┐  ┌─────┴────────────────────────┐
        │ Windows 11 shell          │  │ Android shell                │
        │ WinUI 3 / Windows App SDK │  │ Kotlin + Compose Material 3  │
        │ C# UI, shared-mode output,│  │ Media3/ExoPlayer,            │
        │ Media Foundation decoders,│  │ MediaSessionService,         │
        │ SMTC, MSIX packaging      │  │ MediaStore + SAF, AAB/APK    │
        └───────────────────────────┘  └──────────────────────────────┘
```

## Shared core

- `.fls` encoder/decoder and container (see FORMAT.md), tags and
  embedded picture via the C ABI (probe/decode/decode-range/tags/
  picture/streaming encode/decode).
- Conformance tests, fuzz targets, golden files.
- NOT in the shared core today (target design only): metadata
  model, abstract byte source, decoder abstraction with delay/
  padding/trim reporting, queue/gapless policy, DSP/ReplayGain/
  EQ/resampler interfaces. Queue logic lives in the shells.

The core boundary is a narrow, versioned C ABI: opaque handles, explicit
buffers, error codes, no exceptions or STL types across the boundary.
The same ABI is wrapped by JNI on Android and P/Invoke on Windows.

## Windows 11 shell

- WinUI 3 (Microsoft's recommended framework for new desktop apps):
  Fluent controls, Mica, system theme/accent, NavigationView.
- Target design: one PCM pipeline (decoder backends → gapless
  queue with trim → DSP/ReplayGain/resampler → WASAPI shared/
  exclusive). Current state: shared-mode MediaPlayer playback of
  two source kinds (common formats via MediaSource, `.fls` via
  MediaStreamSource), no PCM/DSP stage, exclusive capability
  probe only; exclusive renderer designed in PLAYER_OUTPUT.md,
  not built.
- Media Foundation covers MP3, AAC/M4A, FLAC, ALAC, WMA, WAV. It does
  not cover Opus/Vorbis reliably; a trimmed FFmpeg fallback is
  planned for those formats but is not bundled today, so they
  are not reliably playable on Windows yet.
- Manual SMTC integration (media keys, volume-flyout controls, artwork)
  and file activation. Drag-and-drop and jump list are planned,
  not in code.
- Unsigned MSIX built in CI (file associations); Store signing
  and signed unpackaged/portable build are planned. No release
  without owner approval.

## Android shell

- Kotlin + Jetpack Compose Material 3 (plain MaterialTheme today;
  dynamic color / adaptive layouts planned).
- Media3 ExoPlayer + MediaSessionService: background playback, media
  notification, Bluetooth/headset controls. Android Auto/Wear
  discovery is planned, not in the manifest.
- FlitzSound as a custom Media3 extractor/decoder over the C++ core (JNI).
- MediaCodec covers AAC, MP3, FLAC, Opus, Vorbis, PCM. Hi-res FLAC
  and long-tail formats (ALAC, WMA, APE, WavPack, DSD) have no
  bundled software decoder / FFmpeg yet (planned; platform FLAC
  guarantees are conservative, ≤48 kHz, so hi-res must not rely
  on it once that fallback exists).
- MediaStore for library discovery + Storage Access Framework for
  user-chosen folders; no broad storage permission.
- Android 14+ preferred mixer attributes for USB-DAC output where
  supported; the UI shows at most "bit-perfect preferred" (exact
  mixer + direct native-depth sink) and otherwise mixed output.
  Hardware-unverified; claim rules and checklist in PLAYER_OUTPUT.md.
- AAB for Play (arm64-v8a primary, x86_64 for emulators/Chromebooks);
  16 KB page-size alignment of native libraries is a target, not
  verified in CI.

## Common-format strategy

Decoder preference order, both platforms:

1. FlitzSound core for `.fls`.
2. OS decoder for MP3/AAC and other well-supported formats (patent
   licensing already handled by the platform vendor; best power use).
3. Planned, not yet bundled: trimmed, audio-only, LGPL-configured
   FFmpeg as fallback for formats the OS misses — dynamically linked, pinned source, recorded configure
   flags, corresponding source published. No GPL/nonfree components.
4. Clear error for DRM-protected or genuinely unsupported files.

## Interface principles (target design, not current UI)

Super intuitive, super elegant, simple — restraint is the design.
The bullets below are the target; current shells are basic
(Windows: list/buttons, no seek bar/artwork/queue view/inspector;
Android: plain slider, no artwork/waveform/queue UI; no explicit
becoming-noisy handling beyond audio-focus attributes):

- Library / Albums / Artists / Playlists / Now Playing. No Winamp-style
  control panel, no settings maze on the main surface.
- Large artwork, one obvious play/pause control, queue visible but
  collapsible, seek bar with waveform where available.
- Format details (rate, depth, codec, output path) in an inspector, not
  cluttering playback.
- Full keyboard support on Windows; correct touch targets, audio focus
  and "becoming noisy" handling on Android.
- Gapless by default; sample-rate changes handled honestly per output
  mode (resample in shared mode; native-rate switching may briefly
  reopen the device in exclusive/bit-perfect mode, and the UI says so).

## Metadata

Vorbis-comment semantics (`NAME=value`, UTF-8, case-insensitive,
repeatable) with a normatively defined core set: TITLE, ARTIST,
ALBUMARTIST, ALBUM, TRACKNUMBER, TRACKTOTAL, DISCNUMBER, DISCTOTAL,
DATE, GENRE, COMPOSER, PERFORMER, ISRC, BARCODE, LABEL, CATALOGNUMBER,
COPYRIGHT, LICENSE, ENCODER, REPLAYGAIN_*/R128_*, LYRICS. Album art is a
picture block with a hard 2 MiB size limit and magic-sniffed
JPEG/PNG/WebP only (image dimensions are not currently checked),
never URL-only, never fetched from the network.
