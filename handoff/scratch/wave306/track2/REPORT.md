# Wave306 Track2 — H100 preregistration: per-state hypergradient (IDBD) adaptive learning rate for the incumbent online affine logit stage, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave306/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, **NOT run**, no gain claimed. Execution
is gated behind form-2 / explicit authorisation, exactly as for
H35–H99. Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on real
audio; preregistration only.** Checker: `check.py` (stdlib); its
synthetic vectors are arithmetic/fixed-point checks only, labelled
synthetic, and are **not evidence** of any compression effect. Real
data only at any future stage; no synthetic audio (§5).

## 0. Numbering, inventory, distinctness (verified, not assumed)

Prior H titles inventoried by grep over
`~/workspace/flitzsound-work/wave*/track*/REPORT.md` and `SUMMARY.md`
(plus the preregistration `.md` files those reports chain, waves
≤305). What exists:

- H1 side-info predictive coding; H2 causal mixture-of-experts;
  H3 backward-adaptive LPC refinement; H4 sparse long-lag taps;
  H5 entropy-state inheritance/flush carry; H6 range-truncation +
  predicted-value context; H7 monotone warp predictor; H8
  inter-channel fractional delay; H9 exact-pattern segment modes
  (killed); H10 entropy-objective IRLS LPC; H11 arithmetic-payload
  tail truncation (killed); H12 lag-windowed LPC (killed);
  H13 nonlinear feature taps (undecided); H14 time-reversed leaf.
- H15 fused sign pass; H16 frozen population priors; H17
  nibble-symbol lane; H18 mixer-weight menu; H19 residual intercept
  menu; H20 cascade stage-order permutation; H21 adaptation-rate
  menu; H22 context-granularity menu; H23 max-plane elision;
  H24 cross-band harmonic correction; H25 two-phase
  significance/refinement scan; H26 decorrelation trajectory k(t);
  H27 zero-run tokens; H28 frequency-warped LPC; H29 median-clamped
  LPC; H30 pole-zero ARMA; H31 Hilbert quadrature; H32 modulated
  delay; H33 fractional-difference taps; H34 morphological envelope
  pull; H35 Burrows–Wheeler permutation; H36 GARCH variance context;
  H37 distance-transform context; H38 dyadic set-partitioning tree;
  H39 changepoint segment-age context; H40 top-share dominance
  context; H41 mass-asymmetry context; H42 magnitude-tier refinement
  context; H43 leaf-position quartile context; H44 same-plane
  previous-bit context; H45 next-sample magnitude mirror; H46
  model-surprise context; H47 visit-gap recency context; H48
  parent-bit refinement context; H49 excess-over-neighbourhood-max
  context; H50 Gray-coded zigzag bitplanes; H51 per-leaf temperature
  recalibration; H52 streak-length context; H53 online
  prediction-bias cancellation; H54 mid-leaf context reset; H55
  magnitude-first sign-pair deferral; H56 delay-embedding
  nearest-neighbour predictor; H57 coset-syndrome sign binning;
  H58 signed-digit redundant residuals; H59 sorted-residual gap +
  permutation rank; H60 modular wrap-around remapping; H61
  parent-marginal partial pooling; H62 low-plane raw-bit bypass;
  H63 prediction-gain ramp; H64 quantized-coefficient exact descent;
  H65 damped-sinusoid atoms; H66 move-to-front value recoding; H67
  2-adic valuation context; H68 Haar lifting pairs; H69 diagonal
  higher-plane context; H70 popcount-threshold context; H71
  sign-concordance sign context; H72 running-median magnitude
  context; H73 excess-kurtosis context; H74 lag-1 serial-correlation
  context; H75 half-window energy-slope context; H76 skewness
  context; H77 turning-point context; H78 LPC coefficient
  interpolation; H79 distinct-value count context; H80 mode-share
  context; H81 ordinal-pattern Simpson context; H82 sign-sequence
  Lempel–Ziv context; H83 exceedance-count Fano context; H84
  term-cancellation shrinkage; H85 slope-streak damping; H86
  quantization-grid snapping; H87 slew-rate clamp; H88 observed-range
  clamp; H89 alternating-difference pull; H90 exact-repeat plateau
  pull; H91 geometric difference-ratio pull; H92 mirrored bitplane
  scan; H93 backward-adaptive Rice parameter; H94 residual
  first-difference lane; H95 lag-2 neighbour partial-magnitude
  context; H96 adjacent-pair joint two-bit symbol / odds-ratio
  coupling; H97 cross-plane adaptation-state seeding; H98
  dual-timescale ICM count-state mixing; H99 online per-bucket
  affine logit recalibration after correction/local-max
  (wave305/track2, read directly; wave304/track3 H98 likewise).

`H100` occurs in prior waves **only** as a successor placeholder
inside H99's preregistration ("a successor lane (H100+)", "(H100+)
with its own preregistration") — no H100 lane, mechanism, or
measurement exists. Therefore this lane is **H100**.

Zero-hit distinctness greps (run this wave; re-run inside
`check.py` over prior-wave `.md` files, waves ≤305, bounded so this
document cannot rot the check):

```
for t in hypergradient IDBD "delta-bar-delta" "meta-gradient" \
  "adaptive learning rate" "learning-rate adaptation" \
  "per-state learning rate" "eligibility trace" "hyper-gradient" \
  "rate multiplier"; do
  grep -R -i -l -- "$t" wave*/track*/*.md | grep -v wave306; done
# result: no files listed for any term (zero hits each)
grep -R -l -- "H100" wave*/track*/*.md | grep -v wave306
# result: wave305/track2/REPORT.md only (successor placeholder, above)
```

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (method 3, modes 1/2;
`core/src/codec.cpp` at `bf0b415`, `Mode3BundleModel`), the mixed
probability passes through an online affine logit stage
`iw0[pend_sid]`/`iw1[pend_sid]` (512 states, trained cold start
`kMode3Iw0/kMode3Iw1`), updated after every coded bit at a **fixed**
learning rate: `iw1 -= err/10`, `iw0 -= err*pend_ix/40960`, where
`err = (pend_p_logit>>3) - (bit?4096:0)`. One fixed rate must serve
all 512 states on every leaf: states whose optimal weights are
drifting (rate too slow — weights lag) and states already at their
optimum (rate too fast — weights jitter around it, repricing bits
with noise). H100 makes the rate itself a learned, per-state,
decoder-derivable quantity: each state carries a log-rate `beta`
and an eligibility trace `h` (the derivative of the intercept logit
with respect to `beta`), and `beta` is updated by the hypergradient
of log-loss — the IDBD (incremental delta-bar-delta) rule of Sutton
(1992), in frozen integer arithmetic (§2). This is an adaptive
learning rate driven by second-order information (correlation
between successive gradients, via `h`), not a transmitted menu, not
a second affine stage, and not a count-state change: the probability
formula, contexts, counts, correction/local-max tables, residuals
and scan order are all bit-identical to the incumbent; only the
step size of the existing `iw0/iw1` update varies per state over
time. No parameter is transmitted; `beta`/`h` are pure functions of
already-decoded bits. The arm is exact-admitted per leaf against
the full incumbent portfolio with a charged 1-bit selector.
Honest counterweight: the incumbent rate was presumably tuned, the
trained cold start already sits near good weights (so the optimal
rate may be near or below incumbent everywhere, leaving little to
win), and per-state `beta` must itself converge within one leaf
from a neutral start. §6 prices that; the rotated-state placebo
(§5.2b) separates genuine per-state rate adaptation from generic
step-size perturbation.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H100; any change is a successor lane (H101+), not a
re-roll:

1. **Scope / selector.** Offered leaves = leaves whose incumbent
   exact-trial portfolio includes the enhanced bitplane modes 1/2
   (`allow_arith` and ≥ 256 residuals in `write_residuals`, the same
   scope as H96–H99). Selector is 1 bit in the method-3 header,
   present iff the emitted leaf is method 3 mode 1 or 2, charged in
   exact coded size in both arms and both §5 totals whenever a
   mode-1/2 leaf is emitted, including leaves where the H100 arm is
   rejected. Selector `0` = incumbent coding, bit-identical apart
   from the selector bit. Selector `1` = §2.2–2.4. Leaves emitted
   as Rice, partitioned Rice, arithmetic, plain bitplane (mode 0),
   or mode-3 bundle/mlp48 carry no selector and are byte-identical;
   the H100 arm must beat all of them with its selector charged.
2. **State (complete list).** Per state `sid ∈ [0,512)`:
   `beta_q16[sid]` (int32, Q16 log2 rate multiplier, cold start 0)
   and `h_q12[sid]` (int32, Q12 eligibility trace, cold start 0),
   reset at every leaf start. `iw0/iw1` cold start is the incumbent
   trained tables, unchanged. Nothing else is added; no state
   crosses a leaf, frame, track, or pool boundary.
3. **Rate multiplier.** `m_q8 = kRateQ8[(beta_q16>>9) + 256]`, a
   frozen 513-entry table `kRateQ8[i] = round(256 * 2^((i-256)/128))`
   for `i ∈ [0,512]`, so `m_q8 ∈ [64,1024]` (multiplier 0.25×–4×)
   and `beta_q16` is clamped to `[-131072, 131072]` (±2 in log2).
   At cold start `beta=0`, `m_q8=256` (multiplier exactly 1).
4. **Update (exact, after the bit is coded/decoded, replacing only
   the incumbent `iw0/iw1` step).** With incumbent quantities
   `err = (pend_p_logit>>3) - (bit?4096:0)` (Q12) and
   `ix = pend_ix` (Q12 logit), and `m = m_q8` for `pend_sid` read
   **before** this bit's `beta` update:
   - `d_iw1 = -(m * err) / 2560` (int64, C++ truncating division);
     `iw1[sid] += d_iw1`. At `m=256` this is exactly the incumbent
     `-(err/10)` as a rational, hence identical after truncation.
   - `iw0[sid] -= (m * err * ix) / (40960 * 256)` (int64,
     truncating); at `m=256` exactly the incumbent step.
   - Incumbent clamps unchanged: `iw0 ∈ [0,262144]`,
     `iw1 ∈ [-262144,262144]`.
   - Hypergradient step (uses `h` from before this bit):
     `beta_q16[sid] -= clamp((err * h_q12[sid]) >> 14, -512, 512)`
     (int64 product, arithmetic shift), then clamp `beta_q16` to
     `[-131072,131072]`. This is gradient descent on log-loss in
     `beta` at frozen meta-rate θ=1/64 in normalised units
     (`Δbeta = -θ·err_prob·h_logit`), since
     `(err/4096)·(h/4096)·65536/64 = err·h/16384`.
   - Eligibility-trace step: let `d_logit_q12 = d_iw1 >> 4`
     (intercept logit change, Q12), `p = pend_p_logit` (Q15),
     `curv_q8 = (p * (32768 - p)) >> 22` (∈[0,64], Q8 of
     `p_prob·(1-p_prob)` scaled ×256). Then
     `h_q12[sid] -= (h_q12[sid] * m * curv_q8) >> 23`
     (frozen diagonal-curvature decay, effective intercept rate
     ≈1/128) and
     `h_q12[sid] += (d_logit_q12 * 181) >> 8`
     (`∂Δlogit/∂beta = Δlogit·ln2`, ln2≈181/256), then clamp
     `h_q12` to `[-8192,8192]`.
   All other incumbent updates (ctx/ISSE/cross counts, `cs_ctx`,
   history) are unchanged and use incumbent quantities, so H100
   cannot perturb any trajectory except through `iw0/iw1` values
   themselves. The slope path `iw0` shares the state's multiplier
   but contributes no trace term — a frozen diagonal approximation,
   stated as such, not exact IDBD for the two-parameter stage.
5. **Inverse / determinism.** Decoding mirrors encoding step for
   step: `beta`/`h` are deterministic functions of already-decoded
   bits under identical state keying and update order; no
   transmitted parameter beyond the selector. Bit-exactness is
   verified by per-frame CRC-32C and whole-file SHA-256 of
   canonical PCM on every encode, as today.
6. **Admission.** Encoder computes exact total coded bytes for the
   incumbent portfolio (selector charged on mode-1/2 arms as in
   §2.1) and for the H100 arm (payload + selector, including
   flush/padding exactly as charged), and emits the smaller. Ties
   resolve to the incumbent, frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per emitted mode-1/2 leaf, exact coded size, inside admission and both §5 totals, including H100-rejecting mode-1/2 leaves |
| Transmitted parameters | **None.** θ=1/64, clamps, table, keying are frozen format constants; `beta`/`h` are decoder-derived online state, never transmitted |
| Rate-perturbation cost | If `beta` chases noise or the fixed rate was already optimal per state, the full cost is inside exact on-size; per-leaf admission rejects such leaves at selector-bit price. Rotated-state placebo (§5.2b) isolates per-state adaptation from generic step-size jitter |
| Range / overflow | `beta_q16 ∈ [-131072,131072]`, `m_q8 ∈ [64,1024]`, `h_q12 ∈ [-8192,8192]`, `iw0/iw1` incumbent clamps; int64 intermediates specified in §2.4. Implementation must assert these bounds, not assume them |
| Encoder compute | One extra entropy pass per offered leaf (H100 trial); per bit ~6 extra integer multiplies/shifts. Not a bit cost; stated for honesty |
| Decoder compute/state | 1024 int32 state words (4 KiB) + 513-entry table; per coded bit ~6 scalar multiplies — 0 extra MACs/sample in the predictor sense, but not free per bit; hardware timing still needed before any ship decision (out of scope for the compression gate) |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count, emitted mode-1/2 leaf count and byte mass as
  fraction `f` of the measured total (advance requires saving rate
  0.05%/`f` on offered mass), split mode 1 vs mode 2.
- Admission rate (leaves and bytes); saving concentration (top-1%
  of admitted leaves' share).
- Final `beta` distribution over states actually visited (median,
  IQR, fraction at clamps), mean `|log2 multiplier|` weighted by
  visits, and saving by within-leaf position quartile. The
  mechanism predicts `beta` departs from 0 in a state-consistent
  direction, saving grows within a leaf as rates adapt, and saving
  concentrates on leaves/states with large `|beta|` departure;
  saving at full strength in quartile 1, or uncorrelated with
  `|beta|`, falsifies the stated mechanism even if positive.
- Selector overhead total (bits); rotated-state placebo net size;
  `h` saturation fraction (trace clamp hits).

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B) —
same basis as H92–H99, verified against their preregistrations.
Arithmetic re-verified this wave:
0.02% × 90411667 = 18082.3334 and 0.05% × 90411667 = 45205.8335.
Kill ≤ **18,082 B** = floor(0.02% × 90411667) = floor(18082.3334).
Advance ≥ **45,206 B** = ceil(0.05% × 90411667) = ceil(45205.8335).
Between kill and advance is neither: report and stop, no re-roll.

1. **Stage A (validation-87 only, post-form-2, only when
   authorised).** Implement in scratch; verify bit-exact round-trip
   (CRC + SHA-256) and frozen-state identity (§5.2c) before any
   size is read. Real data only; no synthetic audio. Measure exact
   bytes, selector charged; report §4 diagnostics. Proceed to
   Stage B only if exact net saving rate on validation-87 is
   ≥ 0.02% of the validation-87 incumbent total. Below that, H100
   is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged incumbent control — selector `0` forced;
   must measure as pure selector overhead on mode-1/2 leaves;
   (b) rotated-state placebo — identical scope, selector, table,
   updates and charging, but the multiplier applied to a bit in
   state `sid` is read from `beta[(sid+256)%512]`; `beta`/`h`
   updates still go to the true state. Multiplier magnitudes and
   jitter shape are preserved; only the correspondence between a
   state's learned rate and its own gradient history is destroyed.
   If the placebo saves comparably to H100, the effect is generic
   step-size perturbation, not per-state rate adaptation, and the
   mechanism claim is falsified regardless of headline number;
   (c) frozen-state identity check (pre-measurement unit check):
   with `beta` pinned at 0 (`m_q8=256`), the H100 arm must
   reproduce the incumbent payload bit-for-bit apart from the
   selector bit, on every offered leaf. Failure invalidates the
   implementation, not the lane; fix before any size is read.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism/settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H100 as registered is not to be re-rolled: no meta-rate variant
   (θ=1/16, 1/256), no clamp/range variant (0.125×–8×), no keying
   variant (per bucket, per `[bucket][sid]`, global single beta),
   no slope-trace variant, no placement variant (applying IDBD to
   count-state rates or predictor NLMS), no scope change after
   seeing Stage A/B numbers. Any of those is a successor lane
   (H101+) with its own preregistration. If any of H92–H99 lands
   first, H100 must be re-baselined against the new incumbent
   before measurement; savings are never summed across lanes
   without a joint preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **2%**;
P(between kill and advance) ≈ 13%; P(kill ≤ 18082B) ≈ 85%.
Reasoning for the 2%: a single fixed rate across 512 states and all
genres/levels is unlikely to be per-state optimal everywhere, IDBD
is the principled online fix requiring no transmitted bits, and
exact per-leaf admission caps the downside at the selector bit.
Against it: the incumbent rate and trained cold start were fitted
together, so weights may already sit where the fixed rate is near
optimal; `beta` starts neutral every leaf and needs many visits to
a state before its multiplier departs materially, while many of
the 512 states are visited rarely per leaf; the trace is a diagonal
approximation ignoring the slope path and the correction/local-max
tables downstream; and the long H35–H99 sequence shows this
stack's remaining headroom per lane is small, with no entropy lane
to date clearing the advance gate on its own. No gain is claimed;
nothing has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H100 is not them:

| Prior lane / direction | Difference |
|---|---|
| H99 per-bucket affine logit recalibration after correction/local-max | H99 adds a *second* affine stage after the frozen tables, keyed by bucket. H100 adds no stage and reprices nothing directly; it changes only the step size of the incumbent stage's existing update, keyed by its existing `pend_sid` |
| H98 dual-timescale ICM count-state mixing | H98 blends slow/fast count probabilities inside the mixer. H100 touches no count state, no mixer input, no probability formula — only `iw0/iw1` update magnitude |
| H97 cross-plane seeding; H61 partial pooling; H54 mid-leaf reset; H16 frozen priors; H5 state inheritance | Seed/pool/reset/carry count states. H100 seeds nothing (neutral `beta=0` = incumbent rate), pools nothing, inherits nothing across leaves |
| H21 per-leaf transmitted adaptation-rate menu — **nearest registered neighbour** | H21 transmits a per-leaf choice of one rate from a menu for the bitplane count adaptation, constant within the leaf, chosen by the encoder with side bits charged. H100 transmits nothing, applies to the `iw0/iw1` stage (not count adaptation), is per-state (512 rates, not one per leaf), and each rate evolves online within the leaf by hypergradient from decoded bits. No H21 menu entry can reproduce a per-state time-varying rate trajectory, and no H100 trajectory is a transmitted constant |
| H18 mixer-weight menu; H22 context-granularity menu; H51 temperature recalibration | Transmitted per-leaf menus/recalibration of weights, granularity, or final-probability slope. H100 transmits nothing beyond the selector and changes no weight, granularity, or probability map at fixed `iw0/iw1` |
| H53 per-context online prediction-bias cancellation | Corrects predictor output (residual domain) online. H100 corrects no output; residuals and predictions are bit-identical, only an entropy-stage step size adapts |
| H92–H96 (mirrored scan, adaptive Rice, residual delta, lag-2 context, pair-symbol coupling) | Scan order / Rice leaves / value transform / context feature / joint symbol respectively. H100 keeps incumbent order, values, keys, and symbols |
| Incumbent fixed-rate `iw0/iw1` stage; predictor NLMS (integrated) | H100 is not a re-registration of either: the stage, its keying, cold start and probability map are untouched, only its step size becomes state-adaptive; predictor NLMS coefficients and their step rule are entirely untouched (applying IDBD there is explicitly a successor lane, §5.5) |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR, E4 polyphase predictors | H100 is single-file, causal (already-decoded bits only), per-leaf, no pool, no components, no learned model (θ and table are frozen constants, nothing fitted on any corpus), no companding, no channel mixing beyond incumbent cross bucket, no non-causal taps. No closed direction is reopened |

Keyword greps backing the table are in §0 (commands + zero-hit
results), re-run by `check.py` over prior waves ≤305: "hypergradient",
"IDBD", "delta-bar-delta", "meta-gradient", "adaptive learning rate",
"learning-rate adaptation", "per-state learning rate", and
"eligibility trace" occur in **no** prior preregistration. H100 is
therefore the first preregistration of this mechanism.

## 8. Failure modes, kill and revisit conditions

- **Fixed rate already optimal:** `beta` wanders around 0, jitter
  costs more than adaptation gains, admission rejects, selector
  overhead remains. Kill at Stage A if §5.1 rate not met; do not
  touch held-out.
- **Too slow / too noisy meta-learning:** θ=1/64 either barely
  moves `beta` within a leaf (rare states) or chases gradient
  noise (frequent states). Same kill path; a between-gates Stage B
  result is reported and stopped, not re-rolled with another θ.
- **Placebo parity:** rotated-state control saves comparably →
  generic step-size perturbation, mechanism falsified (§5.2b),
  regardless of headline saving.
- **Trace-approximation failure:** diagonal trace ignoring slope
  path and downstream tables sends `beta` the wrong way on states
  where slope adaptation dominates; reported via §4 `beta`/quartile
  diagnostics and `h` saturation fraction.
- **Confounds:** selector overhead on rejecting leaves (charged,
  §5.2a validates); truncation dead-zone in scaled steps at small
  `m` (part of exact size, not adjusted away); leaf-length and
  state-visit mix (report admission/saving by leaf-length band);
  mode 1 vs mode 2 mix.
- **Interaction:** if H92–H99 (overlapping offered leaves) lands
  first, gradient statistics and baseline change; §5.5
  re-baselining is mandatory.
- **Revisit conditions (only as successor lane, fresh
  preregistration):** a changed incumbent (e.g. `iw0/iw1` retrained
  or re-keyed) invalidating §6, Stage A evidence that per-state
  optimal rates differ but at a different meta-timescale, or
  applying hypergradient adaptation to a different stage (count
  rates, NLMS) as its own lane. Absent one of those, a killed H100
  stays killed; θ/clamp tuning on seen numbers is explicitly not a
  revisit condition.

## 9. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
