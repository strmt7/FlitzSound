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
