# Autonomous AI compression program

Owner direction (2026-12-14): integrate autonomous AI into the
software to significantly enhance compression — extensive rounds of
architecture, testing many approaches, creating and training small
AI models. Full permissions, autonomous execution.

## Honest framing

Published evidence: large autoregressive transformers gain ~6.5%
smaller files than FLAC-8 on per-dataset 16-bit music, merely match
FLAC as generalists, and lose on 24-bit; decode is orders of
magnitude slower. The ratio leaders at phone-decodable cost (SAC,
OptimFROG, Monkey's) win via online adaptation: context mixing,
SSE, cascaded adaptive filters, bias correction — "AI" in the
PAQ sense, integer-friendly, no shipped training data.

Binding constraint is MACs/sample, not parameters: stereo 48 kHz
is 96k residual samples/s, autoregressive decode cannot batch.
Budgets: Fast ≤200, Balanced ≤2,000, Archival ≤20,000 MAC/sample.

## Tracks

- **A. Shipped generic neural context model** — tiny QAT int8
  bitplane-logit MLP on top of context mixing; needs ≥100-track
  legally clean corpus before claims.
- **B. Library fine-tune** — per-user local adaptation, model bytes
  charged, exact-size admission (docs/LIBRARY_MODEL.md).
- **E. Encoder-side autonomous search** — DDS/meta-parameter
  optimization against exact coded size, GPU-accelerated; zero
  decode cost. Ship-first track.

## Rounds and gates

0. Infrastructure: residual dumps from real codec, frozen splits,
   reproducible baselines.
1. Cheap strong baselines: bitplane context arithmetic (method 3,
   exact-size admission), context mixing/SSE, bias correction
   (measured negative 2026-12-14 on OLS residuals: bias worsened
   Haydn/Cohen/Rosevere log-magnitude estimate; NLMS already in
   codec, second stage small extra on Cohen/Rosevere only).
2. Architecture screening: MLP ladder, GRU-32/64, bitplane+SSE;
   kill families <0.3% better than round-1 baseline on validation
   or winning only same-album.
3. Corpus expansion + pretraining; ≥1.0% different-artist held-out
   to continue Track A.
4. Quantization: int8 QAT, integer inference, cross-platform
   bit-exact vectors; kill if quantization loss >0.05 bits/residual.
5. Integration: profile flag, exact-size admission, end-to-end
   benchmark vs FLAC-8/WavPack on frozen corpus.

Thresholds: 0.3% keep researching, 1.0% integrate, 2.5%+ headline.
Any >5% general-music claim from a phone-decodable model is a
measurement bug until proven otherwise.

## Rules

Integer-only deterministic decode; no float in normative path.
Exact-size admission per frame/segment: neural path only where
complete coded size wins. Model bytes always charged. Held-out by
artist/album, never by excerpt. Legally clean training data only.

## Round 2 first probe (2026-12-14)

Bitplane MLP (hidden 32, 1,377 params, 8 causal features) trained on
rock/pop + pop/electronic OLS-16 proxy residuals, held-out metal:
11.73 bits/residual vs 12.74 for static plane/significance tables.
The table baseline is weak (no online adaptation), so this is a
screening signal only — the bar is the real codec's arithmetic
coder on real residuals, per round 0/1 gates.

## Probe 2 (2026-12-15, artist-disjoint)

Same MLP trained on 3 Loyalty Freak excerpts, held-out Komiku
(performer-disjoint split): **11.83 bits/residual vs 11.56 table
baseline** — MLP loses cross-artist at this size/features/epochs.
Screening conclusion: tiny hand-feature MLP is not the path;
round 1 logistic mixer + SSE on real residuals remains the bar,
and any trained model needs richer features + far more data.
