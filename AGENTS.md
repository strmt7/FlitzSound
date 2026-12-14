# FlitzSound agent instructions

Start with [README.md](README.md), then the relevant document in `docs/`
before editing. The owner has granted full permissions for this
repository; the sibling Flitz repositories (FlitzZip, FlitzFS, FlitzRAM)
are read-only sources of ideas and prior work. Reuse is explicitly
authorized by the owner for FlitzSound; record provenance when adapting
sibling code, and keep FlitzSound buildable and testable independently —
no build-time fetch from sibling repositories, no shared runtime
dependency.

## Mission and boundaries

- Completely lossless codec: bit-exact PCM or it does not ship.
  Verify-by-readback on every encode; CRC-32C per frame; SHA-256 of
  canonical PCM per file; fail closed on corruption.
- Beat FLAC and newer lossless codecs by measured margins on frozen
  corpora (docs/BENCHMARKS.md). Never claim a ratio that was not
  measured under those rules; never pool unlike results; quote claims
  with corpus, preset and environment.
- Elegant, simple, native player: WinUI 3 on Windows 11,
  Kotlin/Compose/Media3 on Android, one shared C++20 core.
- GPU acceleration for encoder search and batch work (Vulkan compute);
  CPU path always complete and normative; GPU candidates CPU-verified
  before selection; software Vulkan is correctness evidence only.
- Develop and publish on `main` only. No development branches or pull
  requests left open. No release, tag or publication without the
  owner's explicit permission.
- Never commit credentials, tokens, personal paths, build artifacts, or
  copyrighted/NC/ND benchmark audio. Corpus material follows the tier
  and licence rules in docs/BENCHMARKS.md.
- Pinned, provenance-recorded dependencies; new runtime dependencies
  need recorded rationale and licence check. FFmpeg, if bundled, is
  trimmed audio-only LGPL, dynamically linked, corresponding source
  published.
- Integer-only deterministic decoding; no floating point in the
  normative decode path; bounded allocations checked before trusting
  any length field; fuzz the parsers.

## Verification

- Build with warnings as errors; run the full test suite and, for codec
  changes, round-trip + corruption tests and a FLAC comparison receipt.
- Verify on the exact tree being committed; CI (Linux + Windows +
  Android) must be green on the pushed head before claiming green.
- Report what ran, what passed, and what remains unverified. Correct
  mistakes promptly and plainly.
