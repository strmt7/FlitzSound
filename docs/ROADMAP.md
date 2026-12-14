# Roadmap

Development is main-only. No release, tag or publication without the
owner's explicit permission. Each milestone is done when its evidence
exists, not when its code exists.

## M0 — Foundation (in progress)

- [x] Repository, license (AGPL-3.0), architecture/format/codec/GPU docs
- [x] Codec core v0: portfolio encoder (decorrelation modes, fixed/OLS/
      autocorrelation LPC, pitch+LPC, NLMS cascade, Rice + context
      arithmetic entropy coding, segment splitting), integer decoder,
      CRC-32C + PCM SHA-256, tags, seek table, verify-by-readback
- [x] CLI encode/decode/info/test; WAV integer PCM I/O
- [ ] Test suite green on Linux + Windows CI; corruption/fuzz smoke tests
- [ ] First measured comparison vs FLAC-8/ALAC/WavPack/TTA on synthetic +
      generated music-like corpus (methodology in BENCHMARKS.md)
- [ ] Encoder speed optimization (mode pre-ranking, candidate pruning,
      multithreaded frame encoding)

## M1 — Codec competitiveness

- [ ] Frozen benchmark corpus v1 (synthetic + CC0/CC-BY + manifest tier)
      with provenance ledger; held-out split reserved
- [ ] Cross-channel FIR prediction + interchannel delay search
- [ ] Coefficient refinement (quantization search / coordinate descent)
- [ ] Wasted-bits detection; sparse/constant segment lanes
- [ ] Bitplane context residual coding as archival candidate
- [ ] Streaming encode/decode API (unknown length, footer seek table),
      sample-accurate seek API, C ABI
- [ ] Fuzzing (decoder, tags, seek) with ASan/UBSan in CI
- [ ] Target: beat FLAC-8 on held-out music at fast decode; publish
      receipts either way

## M1.5 — Library-level compression (DEPRIORITIZED 2026-12-14: four held-out mechanisms showed ~zero gain vs the real codec; see docs/LIBRARY_MODEL.md verdict. Revisit only with loop/sample-based corpus evidence.)

Design and measurement contract: docs/LIBRARY_MODEL.md. Owner
direction 2026-12-14: compress the whole library with a small local
AI model (FlitzFS/FlitzZip experimental direction), amortized over
the library, instead of per-track only.

- [ ] Offline prototype: cross-track-trained residual context model
      vs per-track adaptation on held-out tracks (same-artist and
      different-artist splits), model bytes charged
- [ ] Shared dictionary + cross-track history references for repeated
      sections (coherence sketches, exact-size admission)
- [ ] Library pack format: versioned model pack (≤8 MB target,
      integer-only deterministic inference), per-track pack pinning,
      standalone fallback and lossless export
- [ ] Local training pipeline (GPU-accelerated, CPU fallback); model
      treated as private user data, never uploaded
- [ ] Target: measured held-out library total (model charged) beats
      standalone FlitzSound and FLAC-8; realtime phone decode for the
      balanced profile, archival profile labelled honestly

## M2 — GPU acceleration

- [ ] Vulkan compute backend: candidate evaluation, Gram/autocorrelation,
      pitch search; CPU verification of every GPU candidate
- [ ] Software-Vulkan (SwiftShader/Lavapipe) correctness in CI
- [ ] Physical-GPU measurements on Windows (AMD/NVIDIA/Intel) and Android
      (Adreno/Mali) with named-hardware receipts
- [ ] Batch decode/transcode path

## M3 — Windows 11 player

- [ ] WinUI 3 shell: library, albums/artists/playlists, now playing,
      queue, inspector; Fluent/Mica, keyboard, drag-and-drop
- [ ] PCM pipeline: core + Media Foundation + FFmpeg fallback decoders,
      gapless queue, WASAPI shared/exclusive, SMTC, file activation
- [ ] MSIX packaging; CI build + package verification on Windows runners

## M4 — Android player

- [ ] Kotlin/Compose Material 3 shell mirroring the same simple UX
- [ ] Media3 custom FlitzSound extractor/decoder over JNI core,
      MediaSessionService background playback
- [ ] MediaStore + SAF library, USB-DAC bit-perfect path (Android 14+)
- [ ] AAB/APK CI, emulator instrumented playback tests

## M5 — Format freeze and release readiness

- [ ] Format 1.0 spec freeze, conformance vectors (valid/invalid/edge),
      independent decoder check
- [ ] Held-out corpus final evaluation vs FLAC-8 and available
      TAK/Monkey's/OptimFROG/ALS; publish complete receipts
- [ ] Licence/patent review for bundled decoders and format publication
- [ ] Report ready to owner; release only on explicit permission
