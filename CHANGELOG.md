# Changelog

All notable changes to FlitzSound are recorded here, in the same
commit as the change (docs/VERSIONING.md). Format follows
Keep a Changelog; software versions follow SemVer. The `.fls`
format version and C ABI version are separate axes and are stated
in every release section.

## [Unreleased]

### Added
- (nothing yet)

## [0.1.0] - UNRELEASED (date set at tagging)

First public preview. Software 0.1.0, `.fls` format 0.1, C ABI 1.

> **Pre-release format — do not archive sole copies as `.fls`.**
> Format 0.x may still change, and files written by 0.x encoders
> are not guaranteed to be readable by 1.0 decoders
> (docs/FORMAT.md). Keep your WAV/FLAC originals.

### Added
- Lossless codec core (dependency-free C++20) and `flitzsound` CLI:
  encode WAV → `.fls`, decode, info, test. Every encode verifies by
  decoding the produced file and comparing PCM bit-exactly before
  writing output; frames carry CRC-32C and whole-file encodes carry
  a SHA-256 of the canonical PCM (streaming encodes carry neither
  the hash nor a seek table).
- Stable-shape C ABI (`fs_abi_version()` = 1) with opaque streaming
  handles; see the struct-versioning caveat in docs/VERSIONING.md
  before treating it as frozen.
- Tags, embedded picture (JPEG/PNG/WebP, ≤ 2 MiB, magic-sniffed),
  seek table, streaming encode/decode.
- Release artefacts for Linux x86_64/arm64 and Windows x64/arm64
  (CLI + libraries + headers), corresponding-source tarball
  (AGPL-3.0-or-later), `SHA256SUMS`, SPDX SBOM, and Sigstore
  keyless build-provenance attestations. Windows binaries are
  unsigned — see the unsigned-binary disclosure before running.

### Changed — clean break from pre-preview builds
- `.fls` files now carry a mandatory TableVersion block naming the
  learned-table version that produced them. Files written by
  pre-preview development builds (no TableVersion block) are
  **refused** by this decoder, and old encoder checkpoints fail
  closed on resume. Re-encode from your WAV/FLAC originals.
- Default effort is Balanced (e5); Fast (e3, provisional) and
  Archival (e8) are named profiles. The earlier e8 ratio headline
  is not the default-effort claim.
- CLI hardening: unknown options are refused, output is written
  atomically, and `--version`/`--help` follow the usual stdout /
  exit-code conventions.

### Known limitations (stated, not buried)
- Encoder is archival-slow at high effort; the default effort is
  not a FLAC-speed default. Decode speed and ratio receipts, with
  corpus/preset/environment, are in docs/BENCHMARKS.md — the frozen
  held-out 33-excerpt e8 re-measure (pin `2c671d4`, pre-h48) is
  −5.36% vs FLAC-8 and still behind OptimFROG max and Sac
  `--high` (16-bit). No state-of-the-art claim is made.
- CLI input is integer-PCM WAV only; no stdin/stdout, no FLAC
  input, WAV metadata is not carried into tags.
- Players (Windows 11 / Android) are **not** part of this release:
  they are compile/unit-test-verified in CI only, with no
  real-device or DAC verification yet, and ship later as Tier B.
- GPU encoder search is experimental, off by default, verified
  only on software Vulkan (Lavapipe) in CI; no GPU speed claim.
- macOS is not supported in this release (no macOS CI exists).

### Security
- Decoder fails closed on corruption; bounded parser. See
  SECURITY.md for the reporting route and supported versions.
