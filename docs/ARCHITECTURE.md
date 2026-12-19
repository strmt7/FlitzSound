# Architecture

One shared C++20 core, two genuinely native shells. A cross-platform UI
(Qt/Flutter) was considered and rejected: the hard parts of a great
player — OS media session, background playback, file access, audio
output paths, packaging — are platform-specific anyway, and native
shells are what make the interface feel elegant instead of imitated.

```
                 ┌────────────────────────────────────────┐
                 │  Shared C++20 core (core/)             │
                 │  .fls codec + container            │
                 │  metadata model, queue/gapless logic   │
                 │  decoder abstraction, DSP interfaces   │
                 └──────────────┬─────────────────────────┘
                    C ABI / JNI │            │ C ABI / P/Invoke
        ┌───────────────────────┴───┐  ┌─────┴────────────────────────┐
        │ Windows 11 shell          │  │ Android shell                │
        │ WinUI 3 / Windows App SDK │  │ Kotlin + Compose Material 3  │
        │ C# UI, WASAPI output,     │  │ Media3/ExoPlayer,            │
        │ Media Foundation decoders,│  │ MediaSessionService,         │
        │ SMTC, MSIX packaging      │  │ MediaStore + SAF, AAB/APK    │
        └───────────────────────────┘  └──────────────────────────────┘
```

## Shared core

- `.fls` encoder/decoder and container (see FORMAT.md).
- Abstract byte source: Windows files, Android SAF file descriptors and
  MediaStore URIs all feed the same codec; no POSIX-path assumption.
- Decoder interface: probe, open, decode PCM blocks with exact sample
  counts, seek to sample, report delay/padding/trim, rate/channels/depth.
- Queue and gapless policy, ReplayGain/EQ/resampler interfaces.
- Conformance tests, fuzz targets, golden files.

The core boundary is a narrow, versioned C ABI: opaque handles, explicit
buffers, error codes, no exceptions or STL types across the boundary.
The same ABI is wrapped by JNI on Android and P/Invoke on Windows.

## Windows 11 shell

- WinUI 3 (Microsoft's recommended framework for new desktop apps):
  Fluent controls, Mica, system theme/accent, NavigationView.
- One PCM pipeline: decoder backends (FlitzSound core / Media Foundation
  / FFmpeg fallback) → gapless queue with trim metadata → optional
  DSP/ReplayGain/resampler → WASAPI shared mode by default, exclusive
  mode as an explicit audiophile option. (Current state: shared
  MediaPlayer playback plus an exclusive capability probe only;
  the exclusive renderer is designed in PLAYER_OUTPUT.md, not built.)
- Media Foundation covers MP3, AAC/M4A, FLAC, ALAC, WMA, WAV. It does
  not cover Opus/Vorbis reliably, hence the FFmpeg fallback.
- Manual SMTC integration (media keys, volume-flyout controls, artwork),
  file activation, drag-and-drop, jump list.
- MSIX packaging primary (Store signing, file associations); signed
  unpackaged/portable build secondary. No release without owner approval.

## Android shell

- Kotlin + Jetpack Compose Material 3 (dynamic color, adaptive layouts).
- Media3 ExoPlayer + MediaSessionService: background playback, media
  notification, Bluetooth/headset controls, Android Auto/Wear discovery.
- FlitzSound as a custom Media3 extractor/decoder over the C++ core (JNI).
- MediaCodec covers AAC, MP3, FLAC, Opus, Vorbis, PCM; hi-res FLAC and
  long-tail formats (ALAC, WMA, APE, WavPack, DSD) go to bundled software
  decoders / FFmpeg fallback. Platform FLAC guarantees are conservative
  (≤48 kHz), so hi-res must not rely on it.
- MediaStore for library discovery + Storage Access Framework for
  user-chosen folders; no broad storage permission.
- Android 14+ preferred mixer attributes for USB-DAC output where
  supported; the UI shows at most "bit-perfect preferred" (exact
  mixer + direct native-depth sink) and otherwise mixed output.
  Hardware-unverified; claim rules and checklist in PLAYER_OUTPUT.md.
- AAB for Play (arm64-v8a primary, x86_64 for emulators/Chromebooks),
  16 KB page-size aligned native libraries.

## Common-format strategy

Decoder preference order, both platforms:

1. FlitzSound core for `.fls`.
2. OS decoder for MP3/AAC and other well-supported formats (patent
   licensing already handled by the platform vendor; best power use).
3. Trimmed, audio-only, LGPL-configured FFmpeg as fallback for formats
   the OS misses — dynamically linked, pinned source, recorded configure
   flags, corresponding source published. No GPL/nonfree components.
4. Clear error for DRM-protected or genuinely unsupported files.

## Interface principles

Super intuitive, super elegant, simple — restraint is the design:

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
