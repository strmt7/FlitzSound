# FlitzSound

A completely lossless sound compression format and an elegant, simple media
player for **Windows 11** and **Android**, from the Flitz family
([FlitzZip](https://github.com/strmt7/FlitzZip),
[FlitzFS](https://github.com/strmt7/FlitzFS),
[FlitzRAM](https://github.com/strmt7/FlitzRAM)).

**Status: working codec and basic players, pre-release (format 0.1,
extension `.fls`).** Measured 2026-12-15, bit-exact, complete file
bytes on 20 s excerpts: 9-excerpt real-music set at effort 6 is
**3.80% smaller than FLAC-8** and 2.58% smaller than WavPack-5;
78 corpus tracks at effort 5 beat FLAC-8 on 78/78 (-2.46% total);
the frozen performer-disjoint held-out split (33 tracks) is -2.28%
vs FLAC-8. That is TAK/Monkey's territory on these corpora;
OptimFROG/SAC remain ahead, the encoder is archival-slow at high
effort, and no release exists yet. Both players play `.fls`
end-to-end at a basic level (Android library/queue/now-playing,
Windows queue/SMTC/library, unsigned AAB/MSIX in CI) and common
formats via OS decoders. The players are compile/unit-test-verified
in CI only: no real Android device/USB DAC or Windows 11 runtime
verification yet, so no bit-perfect or WASAPI-exclusive claim is
made (Android shows at most "bit-perfect preferred" on an exact
match; Windows exclusive is probe-only). Remaining hardware steps
are listed in [docs/PLAYER_OUTPUT.md](docs/PLAYER_OUTPUT.md).
See [docs/BENCHMARKS.md](docs/BENCHMARKS.md)
for methodology/receipts and [docs/ROADMAP.md](docs/ROADMAP.md) for
milestone state and remaining gaps.

## Goals

1. **World's best lossless compression ratio.** Beat FLAC — and the newer
   codecs that already beat FLAC (TAK, Monkey's Audio, MPEG-4 ALS,
   OptimFROG, SAC) — by measured, reproducible margins, while keeping
   decoding fast enough for a phone. Completely lossless: decoded PCM is
   bit-exact, verified by CRC-32C per frame and a SHA-256 of the canonical
   PCM in every file header. See [docs/CODEC.md](docs/CODEC.md) for the
   design and an honest account of how much headroom over FLAC exists.
2. **A super intuitive, super elegant, simple player.** Native shells —
   WinUI 3 on Windows 11, Kotlin/Compose/Media3 on Android — over one shared
   C++ core. Plays `.fls` plus common formats (MP3, AAC/M4A, FLAC, ALAC,
   Opus, Vorbis, WAV, WMA and long-tail formats via OS decoders first and a
   trimmed LGPL FFmpeg fallback). See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
3. **GPU acceleration** for compression (and batch decompression) on
   Windows and mobile GPUs, with a CPU path that is always complete and
   normative: a file must never require a GPU to decode. See
   [docs/GPU.md](docs/GPU.md).

## Quick start (codec CLI)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/flitzsound encode --effort 6 song.wav song.fls
./build/flitzsound test song.fls
./build/flitzsound decode song.fls song-restored.wav
./build/flitzsound info song.fls
```

Encoding always verifies by decoding the produced file and comparing PCM
bit-exactly before writing output.

## Repository layout

| Path | Contents |
| --- | --- |
| `core/` | Dependency-free C++20 codec/container core (Windows/Android/Linux) |
| `cli/` | `flitzsound` command-line encoder/decoder/verifier |
| `apps/windows/` | Windows 11 player (WinUI 3) |
| `apps/android/` | Android player (Kotlin, Compose, Media3) |
| `tests/` | Round-trip, corruption and conformance tests |
| `tools/` | Benchmark and corpus tooling |
| `docs/` | Format spec, codec design, architecture, GPU plan, benchmarks, roadmap |

## License

AGPL-3.0-or-later, like the other Flitz projects. See [LICENSE](LICENSE).
