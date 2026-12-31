# Wave321 Track B — H115–H118 preregistrations (scratch only, NOT RUN)

Scratch only (`~/workspace/flitzsound-work/wave321/track_b/`). Repo not modified,
nothing committed, no encodes/builds/training run (RAM tight). **Status of every
hypothesis below: NOT RUN. No compression gain is claimed.**

## Duplicate audit (done before writing)

Searched `~/workspace/flitzsound-work/wave*/**/*.md` for `\bH(\d+)\b` and for
preregistration headings. Result: H1–H114 are all present (no gaps in 1–112;
H113 = wave319/track2, H114 = wave320/track2). "H115+" appears in wave320 only
as a successor-lane reference, not as a preregistration. Therefore the next
free IDs are **H115, H116, H117, H118** — using H113/H114 would duplicate.
Recent mechanisms avoided as duplicates: H92 mirrored scan, H93 adaptive Rice,
H94 delta-of-residual, H95 lag-2 context, H96 pair joint coding, H97 cross-plane
seeding, H98 dual-timescale ICM, H99 affine logit recalibration, H100 IDBD,
H101 Laplace shrinkage, H102 Hedge reweighting, H103 adaptation freeze,
H104 Walsh–sequency-8, H105 rail-distance elision, H106–H114 final-cascade
tap-weight/rounding bucket logit offsets. Earlier families also avoided
(H35 BWT, H50 Gray code, H60 modular wrap, H68 Haar pairs, H73/H76 moments,
H79–H83 trailing statistics, H42/H48/H70 refinement contexts).

## Common protocol (applies to H115–H118 verbatim)

- **Exact-size admission:** a variant leaf is admitted only if its complete
  coded size in bytes — payload + all signalling/seed/menu bits + arithmetic
  flush/alignment — is strictly smaller than the incumbent leaf's complete
  coded size for the identical PCM. Ties keep the incumbent. No estimated,
  entropy-proxy, or leaf-bits-only accounting counts as a result.
- **Thresholds (aggregate exact saving vs incumbent, charged):**
  kill ≤ 18,082 B; advance ≥ 45,206 B; between = undecided, no re-tuning on
  the evaluation set, revisit only under a new preregistration.
- **Data:** real, licence-verified audio only (the frozen corpus-449 lineage /
  same frozen evaluation set as H106–H114). No purely synthetic data for any
  claim; synthetic vectors, if ever used, are unit-test fixtures only and are
  never counted toward thresholds. Selection/tuning, if any, on validation
  material only; one guarded shot on held-out material.
- **Controls (each hypothesis):** (i) incumbent unchanged; (ii) mechanism-
  ablated control named per hypothesis, matched in signalling cost, to prove
  the named mechanism — not extra degrees of freedom — caused any saving.
- **Closed directions not reopened:** pooled many-song compression (closed
  negative at scale, charged), D1 non-causal FIR (rejected below kill gate),
  h64 (failed guarded gate; h48 kept). None of H115–H118 uses pooling across
  songs, non-causal/future-sample prediction, or a larger trained MLP; each is
  causal/decoder-derivable or per-leaf exact-admitted, so a result either way
  does not revive those directions.
- **NOT RUN:** no encode, build, or training was performed for this preregistration.

---

## H115 — Per-leaf transmitted probability-quantization dither seed for arithmetic-coder probability rounding, exact-admitted per leaf

- **Mechanism:** The arithmetic coder quantizes each predicted bit probability
  to its finite grid. Rounding is currently deterministic (e.g. nearest).
  H115 adds a per-leaf 2-bit transmitted seed selecting one of 4 frozen
  deterministic pseudo-random dither sequences (decoder-reproducible from the
  seed + bit index) added before quantization, i.e. stochastic rounding of
  probabilities. Encoder tries all 4 seeds plus incumbent, charges the 2 seed
  bits, admits only on strict exact-size win. No predictor, context, or
  probability model changes.
- **Why not duplicate:** No prior H lane touches coder probability
  quantization/rounding: H11 is arithmetic-payload tail truncation (flush
  length), H51/H99/H101 rescale/shrink the logit itself, H21 is adaptation
  rate. Dither changes only grid rounding of an unchanged probability.
  Not pooled, not D1 (fully causal), not h64 (no trained model).
- **Exact-size admission:** per common protocol; 2 seed bits + flush charged.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact saving.
- **Data:** real licence-verified only; NOT RUN.
- **Control:** same 2-bit menu selecting 4 fixed global probability-grid
  offsets (non-dithered) — if control matches H115, dither is not the cause.
- **Falsification:** broad seed occupancy (non-incumbent seeds often admitted)
  with aggregate saving ≤ 18,082 B, or control ≥ variant.

## H116 — Bit-reversed (van der Corput) sample-order bitplane entropy scan, exact-admitted per leaf

- **Mechanism:** Within a leaf, code bitplanes in bit-reversed sample order
  (index bit-reversal over the leaf length, frozen padding rule) instead of
  forward order, with all contexts/adaptation following the permuted order;
  decoder inverts the permutation exactly. One signalling bit per leaf
  (forward vs bit-reversed), charged; admitted only on strict exact-size win.
  Rationale: adaptation then sees a spatially dispersed subsequence first,
  changing ICM/mixer warm-up trajectory without any new model.
- **Why not duplicate:** H92 is mirror (reverse) order — a single reflection,
  which preserves adjacency reversed; bit-reversal destroys adjacency and
  interleaves distant samples, a different adaptation trajectory. H35 BWT is
  suffix-sort permutation of residuals; H25 is plane-phase ordering; H54 is
  mid-leaf state reset. None is index bit-reversal. Causal within the leaf
  entropy pass only; not pooled, not D1, not h64.
- **Exact-size admission:** per common protocol; 1 signalling bit charged.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact saving.
- **Data:** real licence-verified only; NOT RUN.
- **Control:** same 1-bit menu selecting a frozen stride permutation with
  matched signalling — if control matches H116, generic reordering, not
  bit-reversal dispersion, is the cause.
- **Falsification:** bit-reversed leaves frequently admitted yet aggregate
  saving ≤ 18,082 B, or control ≥ variant.

## H117 — Decoder-derivable trailing residual leading-digit (mantissa) context bucket for sign and low bitplanes, exact-admitted per leaf

- **Mechanism:** From already-decoded residuals, compute the leading decimal
  digit (1–9, with 0 for zero) of |residual| over a frozen trailing window;
  bucket the window's modal leading digit (frozen bucket map, ≤4 buckets) and
  use it as an added context split / logit-offset bucket for sign and low
  bitplanes only, online-adapted, no transmitted parameters. Exact-admitted
  per leaf against incumbent.
- **Why not duplicate:** Prior trailing statistics are moments/shape
  (H73 kurtosis, H76 skewness, H74 lag-1 correlation, H75 energy slope,
  H77 turning points, H79 distinct count, H80 mode share, H81 ordinal
  Simpson, H82 LZ complexity, H83 Fano) and refinement contexts use own
  magnitude tier/popcount (H42/H48/H70). Leading-digit mantissa distribution
  (Benford-type scale-invariance signal) is none of those statistics and is a
  trailing-window property, not own-sample refinement. Not pooled, not D1
  (trailing only), not h64 (no trained model).
- **Exact-size admission:** per common protocol; no signalling, but any
  context-state cost is inside exact coded size.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact saving.
- **Data:** real licence-verified only; NOT RUN.
- **Control:** identical bucket count/adaptation driven by trailing modal
  magnitude-tier instead of leading digit — if control matches H117, mantissa
  carries no information beyond scale.
- **Falsification:** all buckets materially populated with non-trivial adapted
  offsets yet saving ≤ 18,082 B, or control ≥ variant.

## H118 — Reversible integer 4-point cosine-like lifting transform of residual blocks before the incumbent bitplane stack, exact-admitted per leaf

- **Mechanism:** Group residuals in frozen blocks of 4; apply a fixed
  reversible integer lifting factorisation approximating a 4-point DCT-II
  (frozen integer coefficients/shifts, exact inverse, no transmitted
  parameters), then code transformed coefficients with the incumbent bitplane
  stack. One signalling bit per leaf (transform on/off), charged; admitted
  only on strict exact-size win. Block-boundary rule frozen before any run.
- **Why not duplicate:** H68 is Haar sum/difference on adjacent pairs
  (2-point, no frequency selectivity beyond DC/Nyquist); H104 is Walsh–
  sequency on 8-blocks (sign-only ±1 basis). A 4-point cosine-like lifting
  basis has graded coefficients and different energy compaction; neither
  prior lane tests it. H28 frequency-warped LPC and H65 damped-sinusoid atoms
  are predictor/atom-subtraction lanes, not a block transform of residuals.
  Not pooled, not D1 (transform is within already-predicted residuals, no
  future-sample prediction), not h64.
- **Exact-size admission:** per common protocol; 1 signalling bit + any
  coefficient range growth inside exact coded size.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact saving.
- **Data:** real licence-verified only; NOT RUN.
- **Control:** same block size/signalling with identity-basis rotation by a
  frozen orthogonal sign pattern (matched range growth, no cosine grading) —
  if control matches H118, blocking alone, not the cosine basis, is the cause.
- **Falsification:** transform leaves frequently admitted yet aggregate saving
  ≤ 18,082 B, or control ≥ variant.

---

## Summary

4 new hypotheses preregistered: H115, H116, H117, H118. Prior IDs found:
H1–H114 (114 IDs, contiguous). All NOT RUN, no gain claimed, scratch only.
