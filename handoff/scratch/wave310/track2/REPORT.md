# Wave310 Track2 — H104 preregistration: reversible integer Walsh–sequency transform of 8-residual blocks before the incumbent bitplane stack, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave310/track2/`). Repo
read-only, nothing landed/committed/modified, no compile/encode/
training/downloads, **NOT run, no gain claimed**. Standing: frozen
held-out 33/33 e8 total **90,411,667 B**, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. Checker:
`check.py` (stdlib); its vectors are synthetic arithmetic/logic
checks only, labelled synthetic, **not evidence** of any
compression effect. Real licence-verified data only at any future
stage; no synthetic audio. Execution gated behind form-2 /
explicit authorisation, as H35–H103.

## 0. Distinctness (verified, not assumed)

Prior titles inventoried by grep over
`~/workspace/flitzsound-work/wave*/track2/REPORT.md` (H83–H89,
H99–H103 title lines read directly; H90–H98 titles via the
inventories inside wave305–wave309 track2 REPORTs: exact-repeat
plateau pull, geometric difference-ratio pull, mirrored bitplane
scan, backward-adaptive Rice, residual first-difference, lag-2
partial-magnitude context, adjacent-pair joint symbol, cross-plane
seeding, dual-timescale ICM mixing). H103 (wave309) is
significance-gated adaptation freeze — H104 withholds no updates
and touches no adaptation rule; it transforms the coded sequence
itself. No H1–H103 title describes a block transform of residuals.

Zero-hit distinctness greps (re-run inside `check.py` over prior
`wave*/track2/REPORT.md`, waves ≤309, so this file cannot rot the
check): each of "Walsh", "sequency", "reversible integer
transform", "lifting scheme", "sign-magnitude", "spectral
flatness", "DC offset", "channel swap", "demodulat" returns
**zero files**. Disclosed near neighbours, not hidden: H50
Gray-coded zigzag bitplanes (a per-sample magnitude recoding, no
cross-sample mixing); H94 residual first-difference (a 2-tap
difference, not an 8-point orthogonal-style block transform, no
sequency ordering); H92 mirrored scan (reorders coding, values
unchanged); H25 two-phase scan; MDCT/DCT/Hadamard appear only as
brainstorm family names in wave266/wave270 track2 READMEs, never
as a preregistered lane. `H104` occurs in prior REPORTs only as a
successor placeholder inside H103's preregistration (checker-
asserted, wave309/track2).

## 1. Mechanism (frozen; no tuning after seeing held-out data)

1.1 Offered leaves: incumbent enhanced-bitplane leaves only.
Predictor, decorrelation, segmentation and residual values are
incumbent and unchanged. The only change: the residual sequence
handed to the entropy stack may be block-transformed.

1.2 Selector: 1 bit per offered leaf, charged exactly.
0 = incumbent sequence; 1 = transformed sequence (§1.3). Ties
resolve to 0.

1.3 Transform: partition the leaf's residuals into consecutive
blocks of 8 (final short block zero-padded to 8; pad count is
decoder-known from leaf length, pads are coded as part of the
transformed sequence and discarded after inverse transform — their
cost is inside the exact size, §2). Each block passes through 3
butterfly stages of the reversible integer S-transform pair
`s = floor((a+b)/2)`, `d = a − b` (exact inverse
`a = s + ceil(d/2)`, `b = a − d`), with stage pairings/strides
following Walsh sequency order (stage strides 4, 2, 1 with the
standard sequency permutation frozen in the future implementation
spec before any measurement; the permutation is fixed here in
kind, and any change is a successor lane). Coefficients are coded
in sequency order, block by block, by the unmodified incumbent
bitplane stack (contexts, mixer, correction/local-max, adaptation
all incumbent). No quantisation, no coefficient truncation, no
side information beyond the 1 selector bit: the transform is
exactly invertible over the integers, so decoding is bit-exact.

1.4 Range bound: each stage at most doubles |d| and keeps |s|
within the input range; after 3 stages |coefficient| ≤ 8·max|residual|
in the worst case (≤3 extra magnitude planes, only on leaves that
admit the variant). No overflow beyond incumbent residual width
+3 bits; implementation must use ≥64-bit intermediates.

1.5 No other knobs: block size 8, S-transform, sequency order,
offered-leaf set frozen. Block 4/16, Haar-only, natural/Hadamard
order, per-block (vs per-leaf) selector, or transform before
prediction are successor lanes (H105+), not post-hoc tweaks.

## 2. Exact measurement protocol (future, gated; not run here)

- Corpus: frozen held-out 33 excerpts, incumbent e8 configuration,
  identical predictor/segmentation; only §1 differs.
- Per offered leaf, encoder codes both selector values and admits
  the minimum **exact total coded size including the 1 selector
  bit** and including pad-coefficient cost; no proxy/partial-plane
  admission. Non-offered leaves pay nothing and are unchanged.
- Lane effect = Σ over offered leaves (admitted size − incumbent
  size), selector charged, in bytes on the whole held-out total;
  per-track deltas reported, not hidden in the total.
- Bit-exactness: every encode verified by decode-and-compare
  against canonical PCM (SHA-256), as incumbent; any mismatch
  voids the run. Transform round-trip unit-checked on synthetic
  integer vectors only (checker, labelled synthetic).
- One shot at the frozen design: no parameter search on held-out;
  any variant is a new preregistration. Report win/loss counts per
  leaf and per track alongside the byte total.

## 3. Gates, modal outcome, P(advance)

Frozen held-out total 90,411,667 B. Kill ≤ **18,082 B** net
saving; advance ≥ **45,206 B** net saving. Arithmetic verified:
0.02% × 90,411,667 = 18,082.3334, so an integer saving ≤18,082 B
is at/below the 0.02% kill line; 0.05% × 90,411,667 =
45,205.8335, so ≥45,206 B is the first integer at/above the
0.05% advance line (checker-asserted). Between the lines:
undecided, no integration, no re-tuning under this preregistration.

**Modal outcome: kill** — net saving at or below 18,082 B, most
plausibly near zero (selector overhead on rejected leaves, small
wins on a minority of tonal/periodic leaves). Reasoning against
itself: LPC residuals are already near-whitened, so an 8-point
block transform has little energy compaction left to find, and
the S-transform's difference branches widen coefficient range;
exact admission caps downside at 1 bit per offered leaf but
cannot manufacture wins. For it: periodic/tonal passages where
the predictor leaves structured residual (harmonics, vibrato)
could concentrate energy into low-sequency coefficients whose
bitplanes the incumbent stack codes cheaply, and such leaves may
be common enough in real music to matter. **P(advance ≥45,206 B)
≈ 3%.** The advance line needs 0.05% of the whole held-out total
from residual re-representation alone, after H50/H92/H94-family
recodings already sit in this space.

## 4. Risks / failure modes (pre-declared)

(a) Residuals too white → variant rejected almost everywhere, net
≈ −1 bit per offered leaf (kill). (b) Range widening adds top
planes that eat any compaction (kill). (c) Wins concentrated in a
few tonal tracks, not generalising — per-track reporting exposes
this; advance still requires the total. (d) Interaction: incumbent
contexts tuned for residual statistics may misprice coefficients,
masking a real compaction (a context-retuned variant is H105+).
(e) Decode cost: 3 butterfly stages = O(1) integer ops/sample,
0 MACs/sample beyond incumbent, no tables/trained weights, no
cross-leaf state; frame independence and seeking preserved.
(f) Implementation risk is the sequency permutation/inverse
pairing — mitigated by synthetic round-trip vectors before any
real-data stage, never by tuning on held-out.

## 5. Status

Preregistration only. NOT run, no gain claimed, nothing landed.
Next step, if ever authorised post-form-2: implement behind the
selector exactly as §1–§2 and take the single gated measurement.
