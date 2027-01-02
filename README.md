<p align="left">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/brand/flitzsound-cover-dark.svg">
    <img src="docs/brand/flitzsound-cover-light.svg" alt="FlitzSound logo" width="760">
  </picture>
</p>

<!-- BEGIN FLITZ BADGES -->
[![License scope: see applicable terms](https://img.shields.io/static/v1?label=License&message=Scope&color=orange&style=flat)](LICENSING.md)
[![CI checks](https://img.shields.io/github/actions/workflow/status/strmt7/FlitzSound/ci.yml?branch=main&event=push&label=CI%20checks&style=flat)](https://github.com/strmt7/FlitzSound/actions/workflows/ci.yml)
[![Workflow guard](https://img.shields.io/github/actions/workflow/status/strmt7/FlitzSound/flitz-workflow-limit-guard.yml?branch=main&label=Workflow%20guard&style=flat)](https://github.com/strmt7/FlitzSound/actions/workflows/flitz-workflow-limit-guard.yml)
[![Shared lint: not enrolled](https://img.shields.io/static/v1?label=Lint&message=Not%20enrolled&color=lightgrey&style=flat)](CONTRIBUTING.md)
[![Commits](https://img.shields.io/github/commit-activity/m/strmt7/FlitzSound?label=Commits&style=flat)](https://github.com/strmt7/FlitzSound/commits/main)
<!-- END FLITZ BADGES -->

[README](README.md) · [License](LICENSING.md) · [Contributing](CONTRIBUTING.md) · [Security](SECURITY.md) · [Documentation](docs/README.md)

Workflow badges show the latest matching run on `main`, not coverage of every
commit. CI includes Windows, Android and portable checks, but can deliberately
select a smaller scope for documentation-only changes. The workflow guard
checks platform limits; it is not the shared workflow-security audit or a
product vulnerability scan. Shared lint and the shared workflow-security
audit have not yet been enrolled in FlitzSound.

[Coverage](https://codecov.io/gh/strmt7/FlitzSound) · [Dependency review](https://github.com/strmt7/FlitzSound/actions/workflows/dependency-review.yml) · [Release workflow](https://github.com/strmt7/FlitzSound/actions/workflows/release.yml) · [Dependabot](https://github.com/strmt7/FlitzSound/security/dependabot)

# FlitzSound

> **Continuing development?** Start with [docs/FUTURE_IMPLEMENTATION_PLAN.md](docs/FUTURE_IMPLEMENTATION_PLAN.md) (complete handoff plan, 2026-12-31) and [handoff/MANIFEST.md](handoff/MANIFEST.md) (bundled patch queues, preregistrations, and inventories).

A completely lossless sound compression format and an elegant, simple media
player for **Windows 11** and **Android**, from the Flitz family
([FlitzZip](https://github.com/strmt7/FlitzZip),
[FlitzFS](https://github.com/strmt7/FlitzFS),
[FlitzRAM](https://github.com/strmt7/FlitzRAM)).

**Status: working codec and basic players, pre-release (format 0.1,
extension `.fls`).** Bit-exact, complete file bytes on 20 s
excerpts: frozen held-out 33 cumulative-stack e8 re-measure
(pin `2c671d4`, pre-h48, complete 33/33 on 2026-12-26) is
90,411,667 B, **-5.36% vs FLAC-8** (33/33 wins), -0.99% vs
Monkey's `-c5000` (28/33), still behind OptimFROG max by
1.15% (5/33) and Sac `--high` far ahead on 16-bit — not SOTA; e9 16384-sample crops are 11/11
exact at -0.933% vs e8 (crop scope, pre-h48 pin); Mode 3 h48
is integrated at -0.3203% exact held-out **leaf-admission bits**, e5 hybrid crops
(111/111, whole-file gain unmeasured); h64 guarded gate
FAILED 2026-12-22 (union 237,819,397 > gate 237,799,409
bits, mlp48 kept). Corpus: 449 licence-verified tracks, no corpus-449 model trained yet.
Pool/library closed negative through N=141
(carrier/same-album-full-track revisit only);
component/pattern negative except bar-template/B12
lanes (B12 full-track 1/699 frames on disk, used_section:false — search asymmetry, not a copy win).
The encoder is archival-slow at high effort, and no release
exists yet. Receipts: docs/BENCHMARKS.md. Both players play `.fls`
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
   bit-exact, verified by CRC-32C per frame and, in whole-file encodes, a
   SHA-256 of the canonical PCM in the file header (streaming
   encodes carry no PCM hash or seek table). See [docs/CODEC.md](docs/CODEC.md) for the
   design and an honest account of how much headroom over FLAC exists.
2. **A super intuitive, super elegant, simple player.** Native shells —
   WinUI 3 on Windows 11, Kotlin/Compose/Media3 on Android — over one shared
   C++ core. Plays `.fls` plus common formats (MP3, AAC/M4A, FLAC, ALAC,
   Opus, Vorbis, WAV, WMA and long-tail formats via OS decoders first and a
   trimmed LGPL FFmpeg fallback). Current state: FFmpeg is not yet
   bundled, so WMA/long-tail playback is not available on both
   players today (Android has no WMA extractor in stock Media3);
   the format list is the goal, not current support. See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).
3. **GPU acceleration** for compression on Windows and mobile GPUs,
   with a CPU path that is always complete and normative: a file must
   never require a GPU to decode, and decoding never touches an
   accelerator. Current state: optional encoder search only
   (CPU-verified); batch decompression is not implemented. See
   [docs/GPU.md](docs/GPU.md).

## Quick start (codec CLI)

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/flitzsound encode song.wav song.fls   # balanced profile (default)
./build/flitzsound test song.fls
./build/flitzsound decode song.fls song-restored.wav
./build/flitzsound info song.fls
```

Profiles: `--profile fast|balanced|archival` (efforts 3/5/8;
balanced is the default and the profile headline ratios are
measured at), or `--effort 0..10` directly (9-10 expert
archival-plus). Archival encoding may take minutes per track.
CLI encode input is integer-PCM WAV only; output is written
atomically and never overwrites without `--force`. On Windows with the default Visual Studio generator the
binary is `build\Release\flitzsound.exe` instead of
`./build/flitzsound`.

Encoding always verifies by decoding the produced file and comparing PCM
bit-exactly before writing output.

## Repository layout

| Path | Contents |
| --- | --- |
| `core/` | Dependency-free C++20 codec/container core (Windows/Android/Linux) |
| `cli/` | `flitzsound` CLI (encode/decode/test/info, gpu-info, section-measure) |
| `gpu/` | Optional Vulkan encoder-search backend (off by default) |
| `apps/windows/` | Windows 11 player (WinUI 3) |
| `apps/android/` | Android player (Kotlin, Compose, Media3) |
| `tests/` | Round-trip, corruption and conformance tests |
| `tools/` | Benchmark and corpus tooling |
| `docs/` | Format spec, codec design, architecture, GPU plan, benchmarks, roadmap |

## License

The repository retains the GNU Affero General Public License, version 3
([complete preserved text](LICENSES/AGPL-3.0.txt)); the root
[LICENSE](LICENSE) is the scope index. Applicable per-file AGPL-3.0-or-later notices and
all other existing grants remain in effect. See the [licensing and
provenance index](LICENSING.md) for the limited parallel grant on specific
original development-study source and the separate third-party and
release-rights boundaries.
