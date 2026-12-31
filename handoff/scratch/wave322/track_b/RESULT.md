# Wave322 Track B — H119–H122 preregistrations (scratch only, NOT RUN)

Scratch only (`~/workspace/flitzsound-work/wave322/track_b/`). Repo
`~/workspace/flitzsound-work/FlitzSound` was read-only for this track: not
modified, nothing committed. No encode, build, or training was run.
**Status of every hypothesis below: NOT RUN. No compression gain is claimed.**

## Numbering verification (done before writing)

- Searched `~/workspace/flitzsound-work/wave*/**/*.md` for `\bH(\d+)\b`:
  every ID **H1–H118 is present, no gaps in 1–118, and no ID above 118**
  occurs anywhere in prior waves. (Scope note: this is mention-presence in
  the scratch record, cross-checked against the wave321 registry, which
  states H1–H114 existed before it preregistered H115–H118, and against
  title lines read directly for H111–H114 and H115–H118.)
- `supervision.log` tail (wave321 entry) confirms: "b H115-H118
  preregistered not run (H1-H114 existed) kill<=18082B advance>=45206B".
- Therefore the next free IDs are **H119, H120, H121, H122**. Using any ID
  ≤118 would duplicate; the brief's "H1–H118 exist" is verified as above.
- Distinctness keyword greps over prior `wave*/**/*.md` (re-run by
  `check.py` where stated): "carry-chain" / "carry chain" /
  "carry propagation" 0 files; "zero-crossing interval" 0 files; "Bowley"
  0 files; "bit balance" 0 files. Near neighbours are disclosed per
  hypothesis below rather than hidden. Recent families avoided as
  duplicates: H106–H114 final-cascade tap-weight/rounding bucket logit
  offsets, H115 probability-quantization dither seed, H116 bit-reversed
  scan, H117 leading-digit mantissa bucket, H118 4-point cosine-like
  lifting; earlier families per the H1–H109 inventory in wave316/track2
  (menus H18–H22, trailing statistics H73–H83, refinement contexts
  H42/H48/H70, transforms H68/H104, etc.).

## Common protocol (applies to H119–H122 verbatim)

- **Exact-size admission:** a variant leaf is admitted only if its complete
  coded size in bytes — payload + all signalling/seed/menu bits + arithmetic
  flush/alignment — is strictly smaller than the incumbent leaf's complete
  coded size for the identical PCM. Ties keep the incumbent. No estimated,
  entropy-proxy, or leaf-bits-only accounting counts as a result.
- **Thresholds (aggregate exact saving vs incumbent, charged, on the frozen
  held-out 33 basis whose incumbent total is 90,411,667 B):**
  kill ≤ 18,082 B (0.02%); advance ≥ 45,206 B (0.05%); between = undecided,
  no re-tuning on the evaluation set, revisit only under a new
  preregistration. Each hypothesis below repeats its own thresholds.
- **Frozen splits / real data only:** real, licence-verified audio only.
  Any parameter choice not frozen in this document must be made on
  validation material only (corpus-449 validation-87; train-244 only if a
  future lane trains anything — none of H119–H122 trains), followed by one
  guarded shot on held-out material (frozen held-out 33 for the threshold
  basis; corpus-449 heldout-118 reported as secondary confirmation, never
  for tuning). No purely synthetic data for any claim; synthetic vectors,
  if ever used, are unit-test fixtures only and never count toward
  thresholds. Bucket edges, window lengths, learning-rate shifts, and
  clamps stated below are frozen a priori; changing any of them after
  seeing held-out numbers is a successor lane (H123+), not a re-roll.
- **Controls (each hypothesis):** (i) incumbent unchanged; (ii) the
  mechanism-ablated control named per hypothesis, matched in signalling
  cost (all four lanes transmit nothing, so controls are matched by
  construction), exact-coded and reported as its own total, not an
  admission candidate. If a control matches or beats its variant, the named
  mechanism is falsified as the cause even if the byte gate is passed.
- **MACs/sample (binding constraint):** none of H119–H122 trains or runs a
  neural model; each is an online decoder-derivable statistic plus one
  logit-offset lookup and one shift-add update per coded sign/low-plane
  bit. Budget, frozen: ≤4 multiply-accumulates per sample worst case,
  amortized ≪1 MAC/sample (statistics update O(1) per sample or only at
  events such as zero crossings); no per-sample transformer/MLP, no
  lookahead beyond already-decoded data. A future implementation exceeding
  the budget is out of scope of these preregistrations.
- **Closed directions not reopened:** pooled many-song compression (closed
  negative at scale, charged), component decomposition / repeated-sound
  extraction (no new result), D1 non-causal FIR (rejected below kill gate),
  h64 (failed guarded gate; h48 kept). Each lane is single-file, causal
  (already-decoded samples/bits only), per-leaf exact-admitted, with no
  pool, no components, and no trained model.
- **Shared harness (disclosed, not claimed as novelty):** where a lane uses
  an online logit offset, it is `θ[plane][bucket]`, plane ∈ {sign, 1, 0}
  (or the subset named), Q12, initialised 0 at leaf start, updated after
  each coded bit in scope by `θ += ((bit ? 4096 : 0) − (p >> 3)) >> 6`
  (arithmetic shift), clamped ±2048, applied as
  `p = sigmoid(logit(p_inc) + θ)` via existing tables; incumbent model
  updates proceed exactly as incumbent on every coded bit. The hypothesis
  in each lane is the bucket signal, not the harness.
- **NOT RUN:** no encode, build, or training was performed for this
  preregistration. No gain is claimed for any lane.

---

## H119 — Decoder-derivable prediction-addition carry-chain-length bucket logit offset for low bitplanes, exact-admitted per leaf

- **Mechanism:** Reconstruction is `x[t] = pred[t] + residual[t]`. For the
  low planes, the arithmetic structure of that addition is invisible to the
  incumbent entropy model: whether adding the residual's low bits to
  `pred[t]`'s low bits generates a long carry chain depends on the run of
  trailing 1s (for a positive increment) or trailing 0s (negative) in
  `pred[t]`. H119 buckets, per sample, the frozen statistic
  `c[t] = length of the trailing run of identical bits in pred[t]` capped
  at 4 (buckets {0, 1, 2, 3+} after the frozen map, computed from the
  decoder-known `pred[t]` only, before the residual bits in scope are
  coded), and applies the shared-harness logit offset `θ[plane][bucket]`
  for planes {1, 0} only (sign excluded: carry structure is a low-plane
  phenomenon). Nothing is transmitted; exact-admitted per leaf.
- **Why not duplicate:** keyword greps above are zero-hit for carry-chain /
  carry propagation in all prior waves. Nearest neighbours: H50 Gray-code
  zigzag (recodes the residual value; no addition structure), H67 2-adic
  valuation (trailing zeros of the residual itself, not of the prediction
  being added to), H58 signed-digit (representation choice), H106
  rounding-residue bucket (fractional part of the final cascade stage, a
  continuous rounding signal, not the integer carry run of `pred[t]`), H86
  quantization-grid snapping (changes the prediction). H119 changes no
  prediction and no residual; it only exposes addition structure the
  decoder already knows. Not pooled, not D1 (causal), not h64 (no model).
- **Exact measurement plan:** common protocol. Offered leaves: incumbent
  enhanced-bitplane leaves where `pred[t]` is decoder-recomputable per
  sample; non-offered leaves pay nothing and are inventoried (a vacuous
  offered set is a kill by construction). Report per-leaf exact sizes
  (variant vs incumbent vs control), bucket occupancy, final |θ| per
  bucket, and aggregate exact saving on frozen held-out 33; secondary
  corpus-449 heldout-118 total reported, not tuned on. No parameter is
  fitted anywhere: buckets, planes, shift, and clamp are frozen above.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving (charged; nothing transmitted, so the charge is the selector bit
  if the implementation signals lane use per leaf — if it does, that bit is
  charged inside exact size).
- **MACs/sample:** trailing-run length is a count-trailing-zeros/ones
  operation on `pred[t]` plus one table lookup and shift-add per low-plane
  bit; 0 MACs/sample for the statistic, ≤1 MAC/sample all-in.
- **Control:** identical harness bucketed instead on the trailing-run
  length of the *previous decoded residual* `residual[t−1]` (same bucket
  count/map) — if it matches H119, generic trailing-run structure, not
  prediction-addition carry, is the cause.
- **Prior probability / modal outcome:** P(advance ≥ 45,206 B) ≈ 3%;
  P(undecided) ≈ 12%; P(kill) ≈ 85%. **Modal outcome: kill.** Against
  itself: incumbent contexts already see magnitude tiers of the residual,
  which correlate with carry behaviour; θ is relearned from zero per leaf,
  paying adaptation regret; the effect, if real, is confined to two planes.
  For it: the signal is exact, free at the decoder, and structurally absent
  from every registered context.
- **Falsification:** broad bucket occupancy with materially non-zero final
  |θ| yet aggregate saving ≤ 18,082 B, or control ≥ variant. Near-zero |θ|
  with kill-level saving falsifies only the surviving-magnitude premise and
  must be reported as such.

## H120 — Trailing zero-crossing-interval regularity (coefficient of variation) bucket logit offset for sign and low bitplanes, exact-admitted per leaf

- **Mechanism:** From already-decoded residuals, record intervals between
  successive sign changes (zero residuals handled by the frozen rule: they
  neither start nor end an interval). Over the trailing 32 completed
  intervals, compute the coefficient of variation (standard deviation /
  mean) of interval length, bucketed by frozen edges {0.35, 0.7, 1.2} into
  4 buckets (bucket 0 until 8 intervals exist), and apply the
  shared-harness offset `θ[plane][bucket]`, plane ∈ {sign, 1, 0}. Regular
  intervals indicate a locally periodic/oscillatory residual regime;
  irregular intervals indicate noise-like or transient material — a regime
  signal about *timing regularity*, not level. Nothing transmitted;
  exact-admitted per leaf.
- **Why not duplicate:** "zero-crossing interval" is zero-hit in prior
  waves. Nearest neighbours: H77 turning-point rate (counts direction
  changes per window — a rate, invariant to whether intervals are regular
  or bursty at the same rate; H120 is exactly that discarded regularity),
  H74 lag-1 serial correlation (linear dependence at one lag), H71 sign
  concordance / H52 streak length (sign persistence level), H24 harmonic
  correction / H65 damped-sinusoid atoms (predictor/atom construction that
  changes predictions; H120 constructs nothing), H82 sign grammar
  (symbol-sequence structure). Two residual streams with identical
  turning-point rate, streak distribution, and lag-1 correlation can differ
  arbitrarily in interval CV, and vice versa. Not pooled, not D1, not h64.
- **Exact measurement plan:** common protocol; offered-leaf inventory,
  per-leaf exact sizes (variant/incumbent/control), bucket occupancy
  (especially whether buckets 2–3 ever populate on tonal material), final
  |θ|, aggregate exact saving on frozen held-out 33, secondary heldout-118
  reported untuned. Interval window (32), minimum count (8), edges, shift,
  and clamp frozen above; nothing fitted on any split.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged as in H119.
- **MACs/sample:** interval statistics update only at sign changes
  (running sum and sum of squares over a 32-ring); per sample cost is one
  sign comparison plus the shared offset lookup/update. ≤1 MAC/sample
  amortized, well inside budget; the CV division happens at most once per
  sign change, or is replaced by the frozen squared comparison
  `var ≷ (edge·mean)²` to avoid division entirely.
- **Control:** identical harness bucketed on trailing turning-point *rate*
  (H77's statistic, same window and bucket count, edges frozen before any
  run) — if it matches H120, rate, not regularity, was the cause and H120
  is falsified as a distinct signal.
- **Prior probability / modal outcome:** P(advance) ≈ 4%; P(undecided)
  ≈ 14%; P(kill) ≈ 82%. **Modal outcome: kill.** Against: predictor and
  magnitude contexts may already proxy periodicity; CV is slow-varying, so
  the bucket may mostly relabel leaf-level regime that per-leaf adaptation
  absorbs; θ relearned per leaf. For: timing regularity is a musically
  real regime variable (sustained tone vs noise/transient) that level-based
  trailing statistics (H73–H83) do not measure, and sign-plane inclusion
  gives the offset three planes per sample to act on.
- **Falsification:** all buckets materially populated with non-trivial |θ|
  yet saving ≤ 18,082 B, or rate-control ≥ variant.

## H121 — Trailing plane-0 bit agreement-rate (source LSB-structure) regime bucket logit offset for plane 0 and plane 1, exact-admitted per leaf

- **Mechanism:** Real recordings differ in low-bit structure: TPDF-dithered
  material has near-independent LSBs, while undithered, faded, or
  gain-staged material often has correlated or patterned LSBs. H121
  measures, from already-decoded plane-0 bits of the residual stream, the
  trailing agreement rate over the last 256 samples,
  `a = #{t : bit0[t] = bit0[t−1]} / 256`, bucketed by frozen edges
  {0.44, 0.50, 0.56} (4 buckets; bucket 1, the near-independent bucket,
  until 64 samples exist), and applies the shared-harness offset
  `θ[plane][bucket]` for planes {0, 1}. This is a *regime* signal about
  source low-bit structure, estimated online per leaf; nothing transmitted,
  no dither detection threshold is fitted, exact-admitted per leaf.
- **Why not duplicate:** "bit balance" / "dither detection" are zero-hit as
  lanes in prior waves. Nearest neighbours: H44 previous-bit context (the
  single previous bit as a context input — a per-bit conditioning variable,
  not a trailing regime estimate; H121's bucket is unchanged by flipping any
  single bit and H44's context is unchanged by the agreement rate), H52
  streak length (current run length), H62 low-plane bypass (skips coding
  low planes under a rule; H121 always codes them, with a regime offset),
  H115 probability-quantization dither seed (encoder-side coder rounding;
  unrelated to source LSB structure despite the shared word "dither"),
  H70 popcount / H42 magnitude tier (own-sample refinement). Not pooled,
  not D1, not h64; no trained classifier — the bucket edges are frozen
  constants, nothing is fitted on train-244 or anywhere else.
- **Exact measurement plan:** common protocol; offered-leaf inventory,
  per-leaf exact sizes (variant/incumbent/control), bucket occupancy split
  by 16-bit vs 24-bit material (the mechanism predicts occupancy and any
  effect concentrate where residual scale is a few LSB — a pre-declared
  subgroup report, not a tuning dimension), final |θ|, aggregate exact
  saving on frozen held-out 33, secondary heldout-118 untuned.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged as in H119. Note the honest tension: if the effect is
  real but confined to a small 16-bit/quiet subset, it may land in
  undecided/kill on the aggregate basis — that is the gate working as
  designed, not grounds to re-scope the basis after the fact.
- **MACs/sample:** one XOR + ring-buffer count update per sample, one
  lookup/shift-add per plane-0/1 bit; 0 MACs/sample for the statistic,
  ≤1 MAC/sample all-in.
- **Control:** identical harness bucketed on trailing plane-0 *bit balance*
  (fraction of ones, same window/bucket count/edges mirrored) — if it
  matches H121, marginal bias, not sequential agreement structure, is the
  cause. (A DC-offset/bias explanation is thereby tested, not assumed.)
- **Prior probability / modal outcome:** P(advance) ≈ 3%; P(undecided)
  ≈ 15%; P(kill) ≈ 82%. **Modal outcome: kill.** Against: incumbent
  previous-bit and magnitude contexts may already capture LSB correlation;
  on 24-bit material residual LSBs are effectively noise and the bucket
  should sit in the independent regime contributing nothing; per-leaf θ
  regret. For: source dither/gain structure is a real, decoder-visible
  property no registered lane estimates, and plane 0 is the highest-entropy
  plane, so even a tiny per-bit calibration gain there aggregates.
- **Falsification:** buckets 0/2/3 materially populated (structured-LSB
  regimes actually occur) with non-trivial |θ| yet saving ≤ 18,082 B, or
  bit-balance control ≥ variant. If structured buckets never populate, the
  premise — not just the magnitude — is falsified on this corpus and must
  be reported that way.

## H122 — Trailing residual Bowley quantile-skewness bucket logit offset for sign and low bitplanes, exact-admitted per leaf

- **Mechanism:** Maintain a trailing histogram of decoded residuals over the
  last 512 samples in 32 frozen signed dyadic tiers (sign × magnitude tier,
  tier edges frozen as powers of two). From the histogram CDF read the
  approximate quartiles Q1, median, Q3 (tier-resolution, frozen
  interpolation rule) and compute Bowley skewness
  `B = (Q3 + Q1 − 2·median) / (Q3 − Q1)` (B = 0 if Q3 = Q1), bucketed by
  frozen edges {−0.25, −0.08, 0.08, 0.25} into 5 buckets, applying the
  shared-harness offset `θ[plane][bucket]`, plane ∈ {sign, 1, 0}. Bowley
  skewness is a robust, scale-free measure of distributional asymmetry of
  the recent residual stream — e.g. attack-heavy material whose residuals
  skew one way — insensitive to the outliers that dominate moment
  statistics. Nothing transmitted; exact-admitted per leaf.
- **Why not duplicate:** "Bowley" is zero-hit in prior waves. Nearest
  neighbours: H76 moment skewness (third standardized moment — dominated by
  rare large residuals, exactly what Bowley discards; streams with equal
  moment skewness can have opposite Bowley skewness and vice versa), H73
  excess kurtosis (tail weight, symmetric), H72 running median (level, not
  asymmetry), H40 top-share magnitude dominance / H49
  excess-over-neighbourhood-max (extremes), H53 prediction-bias
  cancellation (mean bias, changes prediction), H80 mode share / H79
  distinct count (concentration/cardinality). H122 changes no prediction;
  it exposes robust asymmetry of the trailing distribution to sign/low-plane
  probabilities. Not pooled, not D1, not h64.
- **Exact measurement plan:** common protocol; offered-leaf inventory,
  per-leaf exact sizes (variant/incumbent/control), bucket occupancy
  (pre-declared check: outer buckets must populate on real material or the
  premise fails), final |θ|, aggregate exact saving on frozen held-out 33,
  secondary heldout-118 untuned. Window (512), tiers (32), edges, shift,
  and clamp frozen above; nothing fitted on any split.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged as in H119.
- **MACs/sample:** histogram increment/decrement O(1) per sample; quartile
  read is a 32-tier CDF scan, done at most every 16 samples (frozen), i.e.
  ≤2 simple adds/sample amortized and 0 MACs/sample for the statistic;
  ≤2 MAC/sample all-in including the offset update, inside the ≤4 budget.
  No sorting, no per-sample quantile structure.
- **Control:** identical harness bucketed on trailing *moment* skewness
  (H76's statistic, same window and bucket count, edges frozen before any
  run) — if it matches H122, robust quantile asymmetry adds nothing over
  the already-registered moment statistic.
- **Prior probability / modal outcome:** P(advance) ≈ 2%; P(undecided)
  ≈ 10%; P(kill) ≈ 88%. **Modal outcome: kill.** Against: residual
  distributions after a good predictor are close to symmetric, so B may
  live almost entirely in the central bucket; sign contexts and per-leaf
  adaptation may already absorb asymmetry; tier-resolution quartiles are
  coarse; θ relearned per leaf. For: where asymmetry does occur (attacks,
  asymmetric waveforms), it is precisely sign-plane information, and the
  robust form is not proxied by outlier-driven moments.
- **Falsification:** outer buckets materially populated with non-trivial
  |θ| yet saving ≤ 18,082 B, or moment-skewness control ≥ variant; outer
  buckets never populating falsifies the premise on this corpus.

---

## Summary

4 new hypotheses preregistered: **H119** (carry-chain-length bucket),
**H120** (zero-crossing-interval regularity bucket), **H121** (plane-0
agreement-rate / source LSB-structure bucket), **H122** (Bowley
quantile-skewness bucket). Prior IDs verified present: H1–H118 (118 IDs,
contiguous, none above 118 in prior waves; supervision.log wave321 tail
confirms H115–H118 on top of H1–H114). All four are causal,
decoder-derivable, exact-admitted per leaf, ≤4 MACs/sample (in fact ≤2),
real-data-only under the frozen-split protocol, with kill ≤ 18,082 B and
advance ≥ 45,206 B each, prior P(advance) 2–4% and modal outcome kill for
each. **All NOT RUN, no compression gain claimed, scratch only, repo
unmodified.**
