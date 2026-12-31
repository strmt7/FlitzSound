# Wave323 Track B — H123–H126 preregistrations (scratch only, NOT RUN)

Scratch only (`~/workspace/flitzsound-work/wave323/track_b/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only, not modified, nothing
committed. No build, download, encode, or training run.
**Status of every hypothesis below: NOT RUN. No compression gain is claimed.**

## Numbering verification (done before writing)

- `wave322/track_b/RESULT.md` title lines read directly: H119, H120, H121,
  H122 are its four preregistrations.
- Grep of `wave3*/` for `\bH12[3-9]\b|\bH13[0-9]\b` found only one H123
  occurrence: wave322's successor-lane mention ("a successor lane (H123+)"),
  plus its check.py asserting no H123+ was preregistered there. No H123–H126
  preregistration exists. Therefore next free IDs are **H123, H124, H125,
  H126**.
- Duplication keyword greps over `wave3*/**/*.md` (file counts): "median
  filter" 0, "harmonic.*percussive" 0, "onset-aligned" 0, "template
  subtraction" 0, "gain-scaled" 0, "scale mixture" 0, "Laplace mixture" 0,
  "spectral flux" 0, "prototype predictor" 0, "coefficient codebook" 1
  (disclosed under H126). Near neighbours disclosed per hypothesis.
- Direction note: Greg's named directions — **component-decomposition**,
  **pattern-library**, and **small-AI** — are named explicitly in H123–H126.
  This does not reopen closed claims: pooled many-song compression stays
  closed negative at scale (charged), and no lane below pools across files.
  Each lane is a narrower, fully charged, exact-admitted form; a kill result
  leaves the closure intact.

## Common protocol (applies to H123–H126 verbatim)

- **Exact-size admission:** variant admitted per leaf only if its complete
  coded size in bytes (payload + all signalling/menu/offset/gain bits +
  arithmetic flush/alignment) is strictly smaller than the incumbent leaf's
  complete coded size for identical PCM. Ties keep incumbent. No entropy
  proxy or leaf-bits-only accounting counts.
- **Thresholds (aggregate exact saving vs incumbent, charged, frozen
  held-out 33 basis, incumbent total 90,411,667 B):** kill ≤ 18,082 B
  (0.02%); advance ≥ 45,206 B (0.05%); between = undecided, no re-tuning on
  the evaluation set, revisit only under a new preregistration. Each
  hypothesis repeats its thresholds.
- **Real data only / frozen splits:** real, licence-verified audio only.
  Training (H125, H126) on corpus-449 train-244 only; any parameter choice
  not frozen here made on validation-87 only; then one guarded shot on
  frozen held-out 33 (threshold basis), corpus-449 heldout-118 reported as
  secondary confirmation, never for tuning. No purely synthetic data for any
  claim; synthetic vectors are unit-test fixtures only. Parameters frozen
  below; changing any after seeing held-out numbers is a successor lane
  (H127+), not a re-roll.
- **Controls:** (i) incumbent unchanged; (ii) the mechanism-ablated control
  named per hypothesis, matched in signalling cost, exact-coded and reported
  as its own total, not an admission candidate. If a control matches/beats
  its variant, the named mechanism is falsified as the cause even if the
  byte gate passes.
- **MACs/sample:** frozen budget ≤ 16 MACs/sample worst case for any
  small-AI lane (H125, H126), ≤ 4 for H123/H124 amortized; no per-sample
  transformer; decoder cost reported alongside bytes. Exceeding budget is
  out of scope of these preregistrations.
- **NOT RUN:** nothing was encoded, built, or trained for this document.

---

## H123 — Component-decomposition: reversible integer median-filter harmonic/percussive split of the residual, both components exact-coded separately

- **Direction:** component-decomposition (explicit).
- **Mechanism:** Per leaf, decompose residual `r[t]` into a smooth
  (harmonic-like) component `h[t] = median(r[t-2..t+2])` (5-point integer
  median, edge rule: replicate edge sample, frozen) and percussive remainder
  `p[t] = r[t] - h[t]`. Code `h` and `p` as two separate streams through the
  incumbent bitplane stack with independent context adaptation; decoder adds
  them back exactly. One selector bit per leaf (charged) chooses split vs
  incumbent; exact-admitted per leaf. Nothing else transmitted.
- **Why it could help:** A single entropy model must serve both sustained
  tonal residual structure and transient spikes; the median component is
  locally smooth (small, predictable increments) while `p` is sparse and
  heavy-tailed. Separate adaptation can price each regime better than one
  compromised model, if the extra stream overhead does not eat the gain.
- **Exact test protocol:** Common protocol. Offered leaves: incumbent
  enhanced-bitplane leaves; report offered-leaf inventory (vacuous = kill by
  construction), per-leaf exact sizes (variant/incumbent/control), aggregate
  exact saving on held-out 33, secondary heldout-118 untuned. Median width 5
  and edge rule frozen; no fitting on any split. Bit-exact round-trip check
  on every leaf before any size counts.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (selector bit inside exact size).
- **Control:** identical two-stream split with `h[t]` = 5-point integer
  *mean* (rounded, frozen) instead of median — if it matches H123, generic
  smoothing, not median harmonic/percussive separation, is the cause.
- **Prior probability / modal outcome:** P(advance ≥ 45,206 B) ≈ 4%;
  P(undecided) ≈ 14%; P(kill) ≈ 82%. **Modal outcome: kill.** Against: two
  streams pay double adaptation/flush overhead; `h` and `p` are strongly
  dependent, and separate coding discards that mutual information; incumbent
  magnitude contexts already proxy regime. For: median split is exactly
  reversible, free of signalling beyond 1 bit, and structurally absent from
  prior lanes (keyword greps 0 files).
- **Risks/duplication:** Not pooled, not D1 non-causal FIR (no prediction
  change; decomposition of already-computed residual, block-local), not a
  transform lane like H118 (no basis change; additive split). Risk: decode
  cost of two streams; measured and reported, budget above.

## H124 — Pattern-library: within-file onset-aligned repeated-transient template subtraction with charged offset and integer gain

- **Direction:** pattern-library (explicit).
- **Mechanism:** Within a single file only, encoder maintains a pattern
  library of earlier decoded onset segments (length 256 samples, frozen;
  onset = decoder-derivable energy-rise rule frozen before any run, applied
  identically at encoder/decoder to already-decoded audio). For a current
  onset segment, encoder may select one library template by signalling its
  onset index (charged, Elias-gamma) plus a signed integer gain in
  {-4..4}/4 excluding 0 (charged, 3 bits), subtract `gain * template`
  (integer arithmetic, frozen rounding) from the segment's residual, and
  code the difference with the incumbent stack; decoder reconstructs the
  template from already-decoded audio, so no template bytes are transmitted.
  Per-segment selector bit charged; exact-admitted per leaf (segment
  signalling charged inside leaf size).
- **Why it could help:** Repeated drum hits / note attacks within one track
  are near-copies at different gains; subtracting a gain-scaled earlier
  instance can leave a much smaller difference than any causal predictor
  produces, exploiting repetition the incumbent cannot see.
- **Exact test protocol:** Common protocol. Search limited to onsets earlier
  in the same file, at most 64 most recent library entries (frozen, bounds
  encoder cost; decoder cost is one scaled add per sample in selected
  segments). Report: onsets detected, segments offered/selected, signalling
  bytes charged, per-leaf exact sizes, aggregate saving held-out 33,
  secondary heldout-118 untuned. Onset rule, length 256, gain set, library
  cap frozen a priori; any tuning on validation-87 only, before the guarded
  shot. Bit-exact round-trip required.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, fully charged (selector + index + gain inside exact size).
- **Control:** identical signalling, but template chosen as the *most recent*
  onset regardless of match quality (same index/gain bit cost) — if it
  matches H124, generic recent-segment subtraction, not library matching, is
  the cause. A second disclosed neighbour: B12 copy exploration (copy, not
  gain-scaled subtraction; different mechanism and accounting).
- **Prior probability / modal outcome:** P(advance) ≈ 5%; P(undecided)
  ≈ 15%; P(kill) ≈ 80%. **Modal outcome: kill.** Against: real repeated
  hits differ in phase/mix context; signalling per segment is non-trivial;
  pooled/repeated-sound directions closed negative at scale when charged —
  this narrower within-file form may inherit that verdict. For: gain scaling
  plus onset alignment is exactly the structure copy-only tests lacked, and
  templates cost zero transmitted bytes.
- **Risks/duplication:** Keyword greps 0 files for onset-aligned / template
  subtraction / gain-scaled. Not pooled (single file, decoder-derived
  library), not motif-token coding (no token replaces samples; difference
  still coded sample-exact). Risk: encoder search cost — reported, not
  gated, at this phase; decoder budget above.

## H125 — Small-AI: tiny trained two-scale Laplace-mixture weight predictor from decoder-derivable spectral-flux features

- **Direction:** small-AI (explicit).
- **Mechanism:** A tiny trained model (single hidden layer, 8 units, int8
  weights, frozen architecture) predicts, per block of 64 samples (frozen),
  the mixture weight `w` between two frozen Laplace scales for the residual
  magnitude distribution, from decoder-derivable features only: trailing
  residual energy in 3 frozen bands of lag, sign-change rate, and spectral
  flux proxy (sum of absolute first differences of trailing decoded
  residuals, frozen window 256). Predicted `w` (quantized to 16 levels,
  frozen) sets the incumbent magnitude-context probability interpolation for
  that block. Weights are baked into the codec (model size disclosed in the
  report; no per-file transmission), trained on train-244 only with a frozen
  training recipe recorded before training; exact-admitted per leaf via
  selector bit (charged).
- **Why it could help:** Residual magnitude is a regime mixture (quiet tonal
  vs transient); a learned nonlinear map from cheap decoder features to
  mixture weight may price block-level scale better than the incumbent's
  online adaptation, which lags regime changes, without per-sample neural
  cost (one inference per 64 samples).
- **Exact test protocol:** Common protocol. Train on train-244 only;
  architecture, features, block size, quantization frozen above; early
  stopping / seed choice on validation-87 only; weights then frozen and
  hashed before the single guarded held-out 33 shot; heldout-118 secondary.
  Report model byte size, MACs/sample (amortized and worst case), per-leaf
  exact sizes, aggregate saving. No retraining after seeing held-out.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (selector bit; baked-in weights disclosed, not charged
  per file, consistent with prior trained-bundle accounting — if reviewers
  require amortized charging, that is a successor-lane question, stated
  here in advance).
- **Control:** identical architecture/features trained to predict a single
  Laplace scale (no mixture), same selector cost — if it matches H125, scale
  prediction, not mixture weighting, is the cause. Second control: `w` from
  trailing energy alone via frozen lookup (no learned model).
- **Prior probability / modal outcome:** P(advance) ≈ 6%; P(undecided)
  ≈ 18%; P(kill) ≈ 76%. **Modal outcome: kill.** Against: prior small-AI
  negatives (standalone MLP, mixture-of-experts gating negative 2026-12-16,
  h64 failed gate) show learned context signals often fail to survive exact
  charging; block-constant `w` is coarse. For: per-block (not per-sample)
  inference fits the MAC budget with huge margin, mixture weight is a
  different target than prior sign/magnitude prediction, and features are
  free at the decoder.
- **Risks/duplication:** Keyword greps 0 files for scale mixture / Laplace
  mixture / spectral flux. Not h48/h64 (different target, timescale, and
  features; h48 kept regardless), not MoE (no expert gating; one model, one
  scalar output). Risk: train/held-out distribution shift; validation-87
  selection is the only guard, disclosed.

## H126 — Pattern-library + small-AI: learned prototype predictor-coefficient library, leaf assigned to one of 16 frozen prototypes by 4 charged bits

- **Direction:** pattern-library and small-AI (both explicit).
- **Mechanism:** Offline, cluster per-leaf fitted predictor coefficient
  vectors from train-244 leaves into a pattern library of 16 prototype
  coefficient vectors (frozen count; clustering recipe recorded before
  training; prototypes quantized to the incumbent coefficient format and
  baked into the codec, size disclosed). At encode time each leaf may
  instead use one prototype, signalled by 4 bits (charged), chosen by exact
  coded size among the 16 (encoder search; decoder just reads 4 bits); a
  small-AI assignment variant is *not* used at decode — the learned part is
  the library itself. Selector bit charged; exact-admitted per leaf against
  incumbent (which fits/transmits coefficients its own way, charged as
  incumbent).
- **Why it could help:** If real leaves' optimal predictors cluster into a
  small set of archetypes (tonal, percussive, noisy, ...), 4 bits can buy
  near-optimal coefficients, saving whatever the incumbent spends fitting or
  signalling per-leaf coefficients and avoiding overfit to leaf noise.
- **Exact test protocol:** Common protocol. Library built from train-244
  only; prototype count 16, quantization, clustering seed/recipe frozen and
  recorded before building; validation-87 used only to confirm the library
  is not degenerate (occupancy report), not to re-cluster; one guarded
  held-out 33 shot, heldout-118 secondary. Report prototype occupancy,
  per-leaf exact sizes, aggregate saving, library byte size.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (selector + 4 prototype bits inside exact size).
- **Control:** 16 prototypes drawn as coefficient vectors of 16 randomly
  chosen train-244 leaves (seed frozen, same 4-bit cost) — if it matches
  H126, any coefficient menu helps and learned clustering is not the cause.
  Disclosed neighbour: "coefficient codebook" appears in 1 prior file;
  H126 differs by frozen 16-prototype library + exact-size assignment +
  random-leaf control, and claims no novelty beyond that combination.
- **Prior probability / modal outcome:** P(advance) ≈ 5%; P(undecided)
  ≈ 16%; P(kill) ≈ 79%. **Modal outcome: kill.** Against: incumbent
  coefficient signalling may already be cheap, capping possible saving below
  the advance gate; archetypes may not transfer across corpora. For: 4 bits
  is nearly free, assignment is exact-size chosen (no assignment-model
  error), and the control cleanly isolates the learned-library effect.
- **Risks/duplication:** Menu lanes H18–H22 (per prior inventory) offered
  encoder menus; H126's library is learned offline from train-244 and frozen
  into the codec, not a per-file menu — disclosed as the distinction, with
  the random-prototype control guarding the claim. Decoder cost: one table
  lookup per leaf, ~0 MACs/sample beyond incumbent prediction.

---

## Summary

| ID | Direction | Title (short) | P(advance) | Modal |
|----|-----------|----------------|-----------|-------|
| H123 | component-decomposition | median harmonic/percussive residual split | 4% | kill |
| H124 | pattern-library | onset-aligned template subtraction | 5% | kill |
| H125 | small-AI | two-scale Laplace-mixture weight predictor | 6% | kill |
| H126 | pattern-library + small-AI | 16-prototype predictor library | 5% | kill |

All four: NOT RUN, kill ≤ 18,082 B / advance ≥ 45,206 B, real data only,
exact-size admission, no gain claimed.
