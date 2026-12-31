# Wave307 Track2 — H101 preregistration: Laplace posterior-variance predictive logit shrinkage for the incumbent online affine logit stage, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave307/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, **NOT run**, no gain claimed. Execution
is gated behind form-2 / explicit authorisation, exactly as for
H35–H100. Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on real
audio; preregistration only.** Checker: `check.py` (stdlib); its
synthetic vectors are arithmetic/fixed-point checks only, labelled
synthetic, and are **not evidence** of any compression effect. Real
data only at any future stage; no synthetic audio (§5).

## 0. Numbering, inventory, distinctness (verified, not assumed)

Prior H titles inventoried by grep over
`~/workspace/flitzsound-work/wave*/track*/*.md` (top-level
preregistration/report files, waves ≤306), plus `wave30*/track2`
read directly (H99 wave305, H100 wave306) and keyword greps over
named scratch dirs (below). What exists:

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
  affine logit recalibration after correction/local-max; H100
  per-state hypergradient (IDBD) adaptive learning rate for the
  incumbent online affine logit stage (wave306/track2, read
  directly; wave305/track2 H99 likewise).

`H101` occurs in prior waves **only** as a successor placeholder
inside H100's preregistration ("a successor lane (H101+)",
"(H101+) with its own preregistration", wave306/track2) — no H101
lane, mechanism, or measurement exists. Therefore this lane is
**H101**.

Zero-hit distinctness greps (run this wave; re-run inside
`check.py` over prior-wave top-level `.md` files, waves ≤306, and
over the named scratch dirs' `.md` files, bounded so this document
cannot rot the check):

```
for t in "laplace approximation" "posterior variance" \
  "predictive averaging" "fisher information" "logit shrinkage" \
  "probability flattening" "uncertainty-aware" "overconfidence" \
  "mackay" "spiegelhalter"; do
  grep -R -i -l -- "$t" wave*/track*/*.md        # waves <=306
  grep -R -i -l --include='*.md' -- "$t" coeff-scratch \
    competitors-scratch corpus10-scratch gap3-scratch moe-scratch \
    rotation-scratch scratch-neural-pred sparse-scratch \
    wave300 wave301 wave302 wave303 wave304 wave305 wave306
done
# result: no files listed for any term in either search (zero hits each)
grep -R -l -- "H101" wave*/track*/*.md
# result: wave306/track2/REPORT.md only (successor placeholder, above)
```

Disclosed low-hit neighbours, not hidden: the bare words
"bayesian"/"posterior" do occur in prior preregistrations, always
for other objects — B10 context-tree weighting (Bayesian mixture
over tree partitions, cited in H22/H61), H39 changepoint
run-length/regime-age posterior, and B-series classifier segment
posteriors (cited in H39/H52). None is a posterior over the
`iw0/iw1` weights, none computes a predictive variance for the
affine logit, and none shrinks a logit by an accumulated Fisher
information. §7 separates H101 from each.

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (method 3, modes 1/2;
`core/src/codec.cpp` at `bf0b415`, `Mode3BundleModel`), the mixed
probability's logit `pend_ix` passes through an online affine stage
`a = iw0[pend_sid]·ix + iw1[pend_sid]` (512 states, trained cold
start `kMode3Iw0/kMode3Iw1`, updated after every coded bit), and the
result is plugged into a sigmoid as if `iw0/iw1` were known exactly.
They are not: the cold start is a population fit, the per-leaf
optimum deviates from it, and within a leaf each state is visited a
very different number of times, so the plug-in probability is
overconfident by a state- and `|ix|`-dependent amount that no
incumbent stage reprices (the frozen correction/local-max/density
tables calibrate the *average* miscalibration per bucket; the
component confidence weights `visits/(visits+k)` in `add_comp`
discount component probabilities, not the affine stage's own
uncertainty). H101 applies the standard Laplace-approximation
predictive correction (MacKay–Spiegelhalter): maintain, per state,
diagonal Fisher information accumulators for the slope and
intercept of the affine stage, form the predictive variance of the
logit `var_a ≈ 1/(λ+F_int) + ix²/(λ+F_slope)` with frozen prior
precision λ=32, and code with the shrunk logit
`a' = a / sqrt(1 + (π/8)·var_a)` — probability flattening toward
1/2 that is strongest for rarely-visited states and extreme `ix`,
and decays toward the incumbent as Fisher information accumulates
within the leaf. This is predictive averaging over weight
uncertainty, not a transmitted temperature, not a second affine
stage, not a learning-rate change, and not a count-state change:
contexts, counts, correction/local-max/density tables, residuals
and scan order are bit-identical; only the sigmoid input of the
existing stage is scaled by a decoder-derivable factor in (0,1].
No parameter is transmitted; the Fisher state is a pure function
of already-decoded bits. The arm is exact-admitted per leaf
against the full incumbent portfolio with a charged 1-bit
selector. Honest counterweight: λ=32 is a frozen judgement, not a
fitted quantity; the diagonal approximation ignores slope/intercept
covariance and everything downstream of the sigmoid; and if the
frozen tables already absorb the average overconfidence, only the
*heterogeneity* across states/`ix`/leaf-position is left to win,
which may be far below the advance gate. §6 prices that; the
rotated-state placebo (§5.2b) separates genuine per-state
uncertainty tracking from generic logit flattening.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H101; any change is a successor lane (H102+), not a
re-roll:

1. **Scope / selector.** Offered leaves = leaves whose incumbent
   exact-trial portfolio includes the enhanced bitplane modes 1/2
   (`allow_arith` and ≥ 256 residuals in `write_residuals`, the same
   scope as H96–H100). Selector is 1 bit in the method-3 header,
   present iff the emitted leaf is method 3 mode 1 or 2, charged in
   exact coded size in both arms and both §5 totals whenever a
   mode-1/2 leaf is emitted, including leaves where the H101 arm is
   rejected. Selector `0` = incumbent coding, bit-identical apart
   from the selector bit. Selector `1` = §2.2–2.4. Leaves emitted
   as Rice, partitioned Rice, arithmetic, plain bitplane (mode 0),
   or mode-3 bundle/mlp48 carry no selector and are byte-identical;
   the H101 arm must beat all of them with its selector charged.
2. **State (complete list).** Per state `sid ∈ [0,512)`:
   `F0_q8[sid]` and `F1_q8[sid]` (int32, Q8 diagonal Fisher
   information for intercept and slope, cold start 0), reset at
   every leaf start. `iw0/iw1` cold start is the incumbent trained
   tables, unchanged. Nothing else is added; no state crosses a
   leaf, frame, track, or pool boundary.
3. **Predictive variance and shrinkage (before the bit is coded,
   replacing only the sigmoid input).** With incumbent quantities
   `ix = pend_ix` (Q12 logit), `a_q12` the incumbent clamped affine
   logit (`[-32768,32768]`), and `ix_q8 = clamp(ix>>4, -2048, 2048)`
   (Q8 normalised logit, arithmetic shift; clamp applies to the
   variance computation only, never to `a_q12`):
   - `var_q12 = min(4096, 1048576/(8192+F0_q8[sid])`
     `+ 16·ix_q8²/(8192+F1_q8[sid]))` (int64, truncating division
     per term). This is Q12 of `1/(32+F0/256) + ix_norm²/(32+F1/256)`
     with `ix_norm = ix_q8/256` and frozen prior precision λ=32
     (`8192 = 32·256`, `1048576 = 4096·256`).
   - `scale_q12 = kScale[var_q12>>4]`, a frozen 257-entry table
     `kScale[i] = round(4096 / sqrt(1 + (π/8)·(i/256)))` for
     `i ∈ [0,256]`, so `scale_q12 ∈ [3471,4096]` (shrinkage factor
     0.847–1.0; cold-start examples: `ix_norm=1` → var=0.0625,
     factor ≈0.988; `ix_norm=2` → var=0.15625, factor ≈0.971;
     `ix_norm=4` → var=0.53125, factor ≈0.910).
   - `a2_q12 = (a_q12 · scale_q12) >> 12` (int64, arithmetic shift),
     then `pend_p_logit = kSigmoidQ15[(a2_q12>>4) + 2048]`, exactly
     the incumbent sigmoid lookup on the shrunk logit. The frozen
     correction, local-max and density-delta stages then apply to
     the shrunk probability unchanged, in incumbent order.
4. **Update (exact, after the bit is coded/decoded).** All incumbent
   updates are unchanged in form, with one stated substitution:
   the `iw0/iw1` gradient error `err = (pend_p_logit>>3) − (bit?4096:0)`
   uses the *shrunk* `pend_p_logit` actually coded with (gradient
   of the predictive loss actually incurred), at the incumbent
   fixed rate (`iw1 -= err/10`, `iw0 -= err·pend_ix/40960`,
   incumbent clamps). Then the Fisher state for `pend_sid` absorbs
   this bit: `curv_q8 = (p·(32768−p))>>22 ∈ [0,64]` with
   `p = pend_p_logit` (Q15; `curv_q8/256 = p_prob·(1−p_prob)`),
   `F0_q8[sid] += curv_q8`,
   `F1_q8[sid] += (curv_q8 · ix_q8²) >> 16` (int64), each saturating
   at `1<<24`. Context/ISSE/cross counts, `cs_ctx`, history updates
   are incumbent and use incumbent quantities, so H101 cannot
   perturb any trajectory except through the coded probability and
   the `iw0/iw1` values themselves.
5. **Inverse / determinism.** Decoding mirrors encoding step for
   step: `F0/F1` are deterministic functions of already-decoded
   bits under identical state keying and update order; no
   transmitted parameter beyond the selector. Bit-exactness is
   verified by per-frame CRC-32C and whole-file SHA-256 of
   canonical PCM on every encode, as today.
6. **Admission.** Encoder computes exact total coded bytes for the
   incumbent portfolio (selector charged on mode-1/2 arms as in
   §2.1) and for the H101 arm (payload + selector, including
   flush/padding exactly as charged), and emits the smaller. Ties
   resolve to the incumbent, frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per emitted mode-1/2 leaf, exact coded size, inside admission and both §5 totals, including H101-rejecting mode-1/2 leaves |
| Transmitted parameters | **None.** λ=32, the `kScale` table, clamps and keying are frozen format constants; `F0/F1` are decoder-derived online state, never transmitted |
| Flattening cost | If the plug-in probability was already calibrated per state, shrinkage only misprices bits; the full cost is inside exact on-size and per-leaf admission rejects such leaves at selector-bit price. Rotated-state placebo (§5.2b) isolates per-state uncertainty tracking from generic flattening |
| Range / overflow | `var_q12 ∈ [0,4096]`, `scale_q12 ∈ [3471,4096]`, `a2_q12` within incumbent `a_q12` range, `F0/F1 ∈ [0,1<<24]` saturating, `curv_q8 ∈ [0,64]`; int64 intermediates specified in §2.3–2.4. Implementation must assert these bounds, not assume them |
| Encoder compute | One extra entropy pass per offered leaf (H101 trial); per bit ~8 extra integer multiplies, 2 divisions and 1 table lookup. Not a bit cost; stated for honesty |
| Decoder compute/state (MACs/sample note) | 1024 int32 state words (4 KiB) + 257-entry table; **0 extra predictor MACs/sample**, but per coded bit ~8 scalar multiplies + 2 integer divisions, i.e. ≈8·B multiplies and 2·B divisions per sample at B coded bits/sample on offered leaves. B is **not measured here and not asserted**; it must be reported at Stage A before any ship discussion, since the two divisions per bit are the real decoder-cost risk (a reciprocal-table variant would be a successor lane, §5.5). Hardware timing still needed before any ship decision, out of scope for the compression gate |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count, emitted mode-1/2 leaf count and byte mass as
  fraction `f` of the measured total (advance requires saving rate
  0.05%/`f` on offered mass), split mode 1 vs mode 2; coded
  bits/sample B on offered leaves (for the §3 decoder-cost note).
- Admission rate (leaves and bytes); saving concentration (top-1%
  of admitted leaves' share).
- `var_q12`/`scale_q12` distribution over coded bits (median, IQR,
  fraction at the var clamp), visits-per-state distribution, and
  saving by within-leaf position quartile and by `var_q12`
  quartile. The mechanism predicts saving concentrates in
  high-variance (rare-state, large-`|ix|`) bits and early leaf
  positions, decaying as Fisher information accumulates; saving at
  full strength in the lowest-variance quartile or late positions,
  or uncorrelated with `var_q12`, falsifies the stated mechanism
  even if positive.
- Selector overhead total (bits); rotated-state placebo net size;
  Fisher saturation fraction (states hitting `1<<24`).

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B) —
same basis as H92–H100, verified against their preregistrations.
Arithmetic re-verified this wave:
0.02% × 90411667 = 18082.3334 and 0.05% × 90411667 = 45205.8335.
Kill ≤ **18,082 B** = floor(0.02% × 90411667) = floor(18082.3334).
Advance ≥ **45,206 B** = ceil(0.05% × 90411667) = ceil(45205.8335).
Between kill and advance is neither: report and stop, no re-roll.

1. **Stage A (validation-87 only, post-form-2, only when
   authorised).** Implement in scratch; verify bit-exact round-trip
   (CRC + SHA-256) and frozen-scale identity (§5.2c) before any
   size is read. Real data only; no synthetic audio. Measure exact
   bytes, selector charged; report §4 diagnostics. Proceed to
   Stage B only if exact net saving rate on validation-87 is
   ≥ 0.02% of the validation-87 incumbent total. Below that, H101
   is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged incumbent control — selector `0` forced;
   must measure as pure selector overhead on mode-1/2 leaves;
   (b) rotated-state placebo — identical scope, selector, table,
   updates and charging, but the variance for a bit in state `sid`
   is read from `F0/F1[(sid+256)%512]`; Fisher updates still go to
   the true state. Shrinkage magnitudes and their decay shape are
   preserved; only the correspondence between a state's accumulated
   information and its own shrinkage is destroyed. If the placebo
   saves comparably to H101, the effect is generic logit
   flattening, not per-state uncertainty tracking, and the
   mechanism claim is falsified regardless of headline number;
   (c) frozen-scale identity check (pre-measurement unit check):
   with `scale_q12` pinned at 4096, the H101 arm must reproduce
   the incumbent payload bit-for-bit apart from the selector bit,
   on every offered leaf. Failure invalidates the implementation,
   not the lane; fix before any size is read.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism/settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H101 as registered is not to be re-rolled: no prior-precision
   variant (λ=8, 128), no full-covariance variant, no
   reciprocal-table/division-free variant, no keying variant
   (per bucket, per `[bucket][sid]`, global single Fisher pair),
   no placement variant (shrinking after correction/local-max, or
   applying predictive shrinkage to count-state probabilities or
   predictor NLMS), no `err`-source variant (unshrunk-probability
   gradient), no scope change after seeing Stage A/B numbers. Any
   of those is a successor lane (H102+) with its own
   preregistration. If any of H92–H100 lands first, H101 must be
   re-baselined against the new incumbent before measurement;
   savings are never summed across lanes without a joint
   preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **2%**;
P(between kill and advance) ≈ 11%; P(kill ≤ 18082B) ≈ 87%.
Reasoning for the 2%: plug-in overconfidence is a real, signed
effect, its size genuinely varies per state/`|ix|`/leaf-position in
a way no incumbent stage reprices, the correction is the principled
closed form requiring no transmitted bits, and exact per-leaf
admission caps the downside at the selector bit. Against it: the
frozen correction/local-max/density tables were fitted on the
plug-in probability, so they plausibly already absorb the average
overconfidence and H101 then double-corrects on typical bits,
leaving only heterogeneity to win; λ=32 is an unfitted judgement
and the true leaf-deviation prior precision could be far from it
in either direction; Fisher accumulation is slow (halving the
variance needs Σ p(1−p) ≈ 32 per state, i.e. hundreds of visits to
the same state), so on most states the shrinkage is nearly the
static cold-start factor all leaf — closer to a fixed
`ix`-dependent temperature than to the decaying predictive
correction advertised; the diagonal approximation ignores
slope/intercept covariance; and the long H35–H100 sequence shows
this stack's remaining headroom per lane is small, with no entropy
lane to date clearing the advance gate on its own. No gain is
claimed; nothing has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H101 is not them:

| Prior lane / direction | Difference |
|---|---|
| H51 per-leaf temperature recalibration — **nearest registered neighbour** | H51 transmits a per-leaf choice of one frozen slope `alpha` from a 4-value menu (2-bit index charged), applies it uniformly to the whole leaf, and learns nothing online. H101 transmits nothing, its factor varies per bit with state Fisher information and `ix²`, is always ≤1 with a frozen functional form (no menu, no encoder choice), and decays within the leaf. No H51 setting can reproduce a per-bit time-varying factor, and no H101 trajectory is a transmitted constant |
| H99 per-bucket affine logit recalibration after correction/local-max | H99 adds a *second* learned affine stage (slope+intercept per bucket) after the frozen tables. H101 adds no stage and learns no parameter; it scales the existing stage's logit by a factor derived from accumulated curvature, before the frozen tables |
| H100 per-state hypergradient (IDBD) adaptive learning rate | H100 changes the *step size* of the `iw0/iw1` update. H101 keeps the incumbent fixed rate and update form; it changes only the probability coded with, via predictive variance. (The `err` substitution in §2.4 is a consequence of coding with the shrunk probability, not a rate adaptation) |
| H98 dual-timescale ICM count-state mixing; H97 cross-plane seeding; H61 partial pooling; H54 mid-leaf reset; H16 frozen priors; H5 state inheritance | Mix/seed/pool/reset/carry count states or priors. H101 touches no count state, seeds nothing (cold-start factor is a formula, not a table of priors), pools nothing, inherits nothing across leaves |
| H18 mixer-weight menu; H21 adaptation-rate menu; H22 context-granularity menu | Transmitted per-leaf menus of weights/rates/granularity. H101 transmits nothing beyond the selector and changes no weight, rate, or granularity |
| H53 per-context online prediction-bias cancellation; H84 term-cancellation shrinkage | Correct/shrink the *predictor output* (residual domain). H101 shrinks the *entropy-stage logit* by posterior variance; residuals and predictions are bit-identical |
| B10 context-tree weighting; H39 changepoint posterior; B-series classifier posteriors (the disclosed "bayesian"/"posterior" hits, §0) | Mixtures/posteriors over tree partitions, regime age, or segment type. H101's posterior is over the two `iw0/iw1` weights of the incumbent state; no tree, no mixture, no regime, no classifier |
| H92–H96 (mirrored scan, adaptive Rice, residual delta, lag-2 context, pair-symbol coupling) | Scan order / Rice leaves / value transform / context feature / joint symbol respectively. H101 keeps incumbent order, values, keys, and symbols |
| Incumbent component confidence weights `visits/(visits+k)`; frozen correction/local-max/density tables | Confidence weights discount *component* probabilities before mixing; the tables reprice by bucket/`self_sig`/local-max/density. Neither reads the affine stage's per-state Fisher information or `ix²`; H101 is not a re-registration of either, and their possible absorption of average overconfidence is the honest redundancy risk priced in §6 and isolated by the §5.2b placebo |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR, E4 polyphase predictors | H101 is single-file, causal (already-decoded bits only), per-leaf, no pool, no components, no learned model (λ and table are frozen constants, nothing fitted on any corpus), no companding, no channel mixing beyond incumbent cross bucket, no non-causal taps. No closed direction is reopened (CTW in particular is not reopened: no tree mixture, see B10 row) |

Keyword greps backing the table are in §0 (commands + zero-hit
results), re-run by `check.py` over prior waves ≤306 and the named
scratch dirs: "laplace approximation", "posterior variance",
"predictive averaging", "fisher information", "logit shrinkage",
"probability flattening", "uncertainty-aware", "overconfidence",
"mackay" and "spiegelhalter" occur in **no** prior preregistration
and no searched scratch `.md`. H101 is therefore the first
preregistration of this mechanism.

## 8. Failure modes, kill and revisit conditions

- **Average overconfidence already absorbed:** frozen tables have
  priced it in; shrinkage double-corrects, admission rejects,
  selector overhead remains. Kill at Stage A if §5.1 rate not met;
  do not touch held-out.
- **λ badly wrong:** λ=32 either over-flattens (true prior
  precision much higher; typical-bit mispricing dominates) or
  under-flattens (heterogeneity left unpriced). Same kill path; a
  between-gates Stage B result is reported and stopped, not
  re-rolled with another λ.
- **Placebo parity:** rotated-state control saves comparably →
  generic logit flattening, mechanism falsified (§5.2b), regardless
  of headline saving.
- **Near-static factor:** Fisher accumulation too slow for the
  decay to matter, so H101 behaves as a fixed `ix`-dependent
  temperature the tables may already span; reported via §4
  variance/quartile diagnostics.
- **Confounds:** selector overhead on rejecting leaves (charged,
  §5.2a validates); var-clamp saturation at extreme `ix` (reported,
  §4); leaf-length and state-visit mix (report admission/saving by
  leaf-length band); mode 1 vs mode 2 mix; decoder division cost
  (§3) can kill shipping even if compression advances.
- **Interaction:** if H92–H100 (overlapping offered leaves) lands
  first, probability statistics and baseline change; §5.5
  re-baselining is mandatory.
- **Revisit conditions (only as successor lane, fresh
  preregistration):** a changed incumbent (e.g. `iw0/iw1` retrained
  or re-keyed, or frozen tables refitted) invalidating §6, Stage A
  evidence that per-state overconfidence heterogeneity is real but
  at a different prior precision, or applying predictive shrinkage
  to a different stage as its own lane. Absent one of those, a
  killed H101 stays killed; λ tuning on seen numbers is explicitly
  not a revisit condition.

## 9. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
