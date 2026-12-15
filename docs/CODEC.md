# Codec design: beating FLAC honestly

## The honest starting point

FLAC is already close to the practical entropy limit for 16-bit stereo
music. Thirty years of lossless codecs have moved only a few percent
beyond it:

| Codec | Typical size vs FLAC-8 | Notes |
| --- | --- | --- |
| ALAC | ~1-3% larger | Compatibility format, not a ratio target |
| WavPack | ~same | Features (hybrid, DSD), not max ratio |
| TAK | ~2-3% smaller | Very fast decode; closed-source encoder |
| Monkey's Audio | ~2-4% smaller | Slow decode at high presets |
| MPEG-4 ALS | ~2-8% smaller | ISO standard, patent pool, poor adoption |
| OptimFROG | ~4-5% smaller | Conventional ratio leader; very slow, closed |
| SAC | beyond OptimFROG on some corpora | Research codec, extreme encode cost |
| Large neural AR models | ~6-11% smaller on tested stereo music | 90M+ parameter decoder, orders of magnitude slower, worse at 24-bit |

Sources and methodology discussion: Hydrogenaudio lossless comparison,
the OLAC evaluation, and Long/Novack/Donahue (2026), "Benchmarking
Language Modeling for Lossless Compression of Full-Fidelity Audio".
Full citations are collected in [BENCHMARKS.md](BENCHMARKS.md).

Conclusion: **a verified 4-6% advantage over FLAC-8 across diverse
held-out music, at fast Android decoding speed, would place FlitzSound
among the best lossless codecs ever made.** Claims of 20%+ on general
music are not supported by any published evidence and will not be made
here. Where much larger gains are real — speech, mono, tonal/synthetic,
silence-heavy, hi-res sample rates, wasted-bits material — they are
reported as their own slices, never folded into a headline music number.

## Where the gains come from

Techniques, roughly in order of expected value (gains overlap, they do
not add):

1. **Ordinary least-squares prediction** instead of FLAC's autocorrelation
   LPC: optimize the actual segment residual, not a stationary
   approximation. (~1-3%)
2. **Backward-adaptive NLMS cascade** after the forward predictor: the
   decoder repeats the adaptation, so no side information is spent.
   (~0.5-2%)
3. **Generalized joint stereo**: optimal rational mixing coefficient,
   cross-channel prediction, interchannel delay — beyond FLAC's
   mid/side-only decorrelation. (~0.5-2%)
4. **Adaptive segmentation**: variable segment sizes chosen by exact
   coded size, long for stationary passages, short at transients.
   (~0.5-2%)
5. **Context-adaptive arithmetic coding** of residuals with local-scale
   contexts, replacing Rice coding where it wins. (~0.5-2%)
6. **Pitch/long-term prediction** where exact bit accounting proves it
   pays. (0-2%, material-dependent)
7. **Higher LPC orders** at hi-res sample rates, carefully regularized.
8. **Wasted-bits / sparse-LSB detection** for processed audio (reported
   separately; can be large, must not distort music claims).
9. **Portfolio selection** (the FlitzZip inheritance): every frame trials
   multiple complete encodings — decorrelation modes, predictors,
   entropy coders, segment splits — and keeps the strictly smallest
   complete payload, header bits included. The incumbent fallback
   guarantees never-worse-than-baseline per frame.
10. Later research profiles: bitplane context modeling (SAC-style),
    compact learned residual-context models, dictionary/repeat matching
    for loop-based material. A large neural profile, if ever shipped,
    is explicitly optional and never required for normal playback.

## Profiles

- **Fast** (default): TAK-class decode speed, target 2-4% better than
  FLAC-8.
- **Balanced**: stronger context modeling, target 4-6%.
- **Archival**: expensive encoder search (GPU-accelerated), slower decode
  accepted and declared in the file, target 5-8%.

Effort levels 0-9 in the encoder map onto these profiles; effort changes
only encoder search, never what a conforming decoder must implement,
except where a profile flag in the file declares otherwise.

## Non-negotiables

- Completely lossless: bit-exact PCM, CRC-32C per frame, SHA-256 of
  canonical PCM per file, verify-by-readback on every encode.
- Integer-only deterministic decoding on Windows x64/ARM64 and Android
  ARM; no floating point in the normative decode path.
- Independent frames: sample-accurate seeking, streaming, error
  containment.
- Decoder small, dependency-free, fuzzed; encoder may be complex and
  GPU-accelerated, decoder must be fast on a phone.
- No copied code from closed codecs (TAK, OptimFROG are targets, not
  sources); patent-sensitive standardized tools (MPEG-4 ALS, integer
  MDCT) require legal review before any adoption.

## Measured negatives (do not retry without new evidence)

- Coefficient coordinate-descent refinement after OLS quantization:
  +0.019% on Haydn excerpt frames (2026-12-14). Negligible.
- Interchannel delay search (-64..64): best delay is 0 on Haydn,
  Cohen and Rosevere excerpts (2026-12-14). Cross-channel FIR taps
  already cover the useful lag range.
- Library-level shared models: see docs/LIBRARY_MODEL.md verdict.
- Adaptive bitplane mixer weights (online gradient, several learning
  rates): worse than fixed 2:1:1 mix on pop excerpt (894,576 vs
  894,185 bytes, 2026-12-15). Fixed mix kept.
