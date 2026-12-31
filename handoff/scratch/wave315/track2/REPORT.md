# Wave315 Track2 — H109 preregistration: final-cascade-stage tap-weight participation ratio (effective tap count) bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave315/track2/`). Freeze
F2 (repo HEAD bf0b415): repo READ-ONLY, nothing lands, no
builds/training/encoding runs, no downloads, **NOT run, no gain
claimed**. Standing: frozen held-out 33 e8 total **90,411,667 B**
(90411667 B), −5.36% vs FLAC-8, −0.99% vs Monkey's −c5000,
+1.15% vs OptimFROG-max, NOT SOTA. Checker `check.py` (stdlib,
exit 0, re-runnable); its vectors are synthetic arithmetic/logic
checks only, labelled synthetic, **not evidence** of any
compression effect. Real licence-verified data only at any future
stage; no synthetic audio. Execution gated behind form-2 /
explicit authorisation, as H35–H108.

AI / pool / component status (standing, named explicitly, no new
result this wave): AI Mode 3 integrated (−0.2792% exact held-out)
and h48 union integrated (−0.3203% leaf bits, 111/111; whole-file
unmeasured); h64 failed its guarded gate and was not integrated;
corpus-449 dumps/training remain gated. Pooled/library compression
is closed negative (leave-one-out ≤0.009% charged negative;
N=50–141 charged negative, no hierarchy gain). Component
decomposition / repeated-sound extraction has no new result and
is not reopened here: H109 is single-file, causal, per-leaf, no
pool, no trained model, no component extraction, no channel
mixing.

## 0. Distinctness (verified, not assumed)

Checked first: H103–H108 preregistrations read via
wave309–wave314/track2 REPORT.md (titles + mechanism sections;
H108 in full), and prior H-idea titles/inventories grepped in
`~/workspace/flitzsound-work/wave*/track*/REPORT.md` (239 prior
REPORT/PREREG files, waves ≤314). Inventory, compressed:
H1 side-info, H2 mixture-of-experts, H3 backward-adaptive LPC,
H4 sparse long-lag taps, H5 entropy-state inheritance, H6 range
truncation, H7 monotone warp, H8 fractional delay, H9 exact
pattern (killed), H10 IRLS LPC, H11 tail truncation (killed),
H12 lag-windowed LPC (killed), H13 nonlinear taps (undecided),
H14 time-reversed leaf, H15 fused sign pass, H16 population
priors, H17 nibble symbols, H18–H22 transmitted menus, H23
max-plane elision, H24 harmonic correction, H25 two-phase scan,
H26 decorrelation trajectory, H27 zero-run tokens, H28 warped
LPC, H29 median-clamped LPC, H30 ARMA, H31 Hilbert quadrature,
H32 fractional delay (LFO), H33 fractional-difference taps, H34
envelope pull, H35 BWT, H36 GARCH variance, H37 distance
transform, H38 dyadic set-partition tree, H39 changepoint age,
H40 top-share magnitude dominance, H41 mass asymmetry, H42
magnitude tier, H43 leaf-position quartile, H44 previous-bit
context, H45 next-sample magnitude mirror, H46 model-surprise,
H47 visit gap, H48 parent-bit, H49 excess-over-neighbourhood-max,
H50 Gray zigzag, H51 temperature recalibration, H52 streak
length, H53 prediction-bias cancellation, H54 mid-leaf reset,
H55 sign-pair deferral, H56 delay-embedding NN, H57 coset
syndrome, H58 signed digit, H59 sorted-gap, H60 modular wrap,
H61 partial pooling, H62 low-plane bypass, H63 prediction-gain
ramp, H64 quantized-coefficient descent, H65 damped-sinusoid
atoms, H66 move-to-front, H67 2-adic valuation, H68 Haar lifting,
H69 diagonal higher-plane, H70 popcount, H71 sign concordance,
H72 running median, H73 excess kurtosis, H74 lag-1 serial
correlation, H75 energy slope, H76 skewness, H77 turning point,
H78 LPC coefficient interpolation, H79 distinct-value count,
H80 mode share, H81 ordinal pattern, H82 sign grammar, H83
exceedance count, H84 term-cancellation shrinkage, H85
slope-streak damping, H86 quantization-grid snapping, H87
slew-rate clamp, H88 observed-range clamp, H89
alternating-difference pull, H90 plateau pull, H91 geometric
difference-ratio pull, H92 mirrored scan, H93 backward-adaptive
Rice EMA, H94 residual first-difference, H95 lag-2
partial-magnitude context, H96 adjacent-pair joint symbol, H97
cross-plane ICM seeding, H98 dual-timescale ICM, H99 affine
logit recalibration, H100 IDBD learning rates, H101 Laplace
logit shrinkage, H102 Hedge reweighting, H103 adaptation
freeze, H104 Walsh–sequency block transform, H105 rail-distance
forced-sign elision, H106 rounding-residue bucket, H107
weight-update-norm volatility bucket, H108 successive
weight-update direction-alignment bucket. No title in H1–H108
describes the *shape of the weight vector itself* — how many
taps effectively carry the predictor — as an entropy signal.

Zero-hit distinctness greps (re-run inside `check.py` over prior
`wave*/track*/REPORT.md` and `PREREG.md`, waves ≤314, so this
file cannot rot the check): each of "participation ratio",
"effective tap count", "weight sparsity", "tap-weight
concentration", "weight concentration", and "herfindahl"
returns **zero files** (also zero in
`~/memory/topics/flitzsound*.md`, grepped this wave). `H109`
occurs in prior markdown only as a successor placeholder inside
H108's preregistration (checker-asserted, wave314/track2).

Nearest neighbours, and why H109 is not them:

- **H107 weight-update-norm volatility / H108 update-direction
  alignment (nearest).** Both key on weight *updates* `Δw`
  (magnitude sequence, resp. signed alignment of successive
  updates). H109 keys on the weight *level* distribution and
  never looks at any update: a leaf whose weights are frozen
  (all `Δw = 0`, H107/H108 neutral throughout) can sit in an
  extreme H109 bucket for its whole length, and a leaf with
  violent updates can keep a constant participation ratio.
  Checker synthetic vectors exhibit both dissociations. The
  fused-pass + selector + exact-admission harness is
  deliberately reused from H106–H108 (disclosed, not claimed
  as novelty); the hypothesis is the signal.
- **H84 term-cancellation shrinkage.** Keys on prediction
  terms `w_i·x_i` — it is a function of the signal `x` as much
  as of `w`, and it *changes the prediction*. H109 ignores `x`
  entirely (same `w`, any `x`: bucket unchanged) and changes
  no prediction or residual, only sign/low-plane bit
  probabilities.
- **H40 top-share magnitude dominance.** Top-share of trailing
  residual *magnitudes*; H109 is a whole-vector shape statistic
  of predictor *weights*, sign-blind and scale-invariant in
  `w`, and is not determined by the largest weight alone
  (checker: equal top weight, different participation ratio,
  different bucket). The §2 top-tap-share control exists
  precisely to test whether that simpler weight statistic
  explains any H109 win.
- **H63 prediction-gain ramp / H36 GARCH variance / H75 energy
  slope.** Level estimates of gain/variance/energy. H109 is
  scale-invariant: multiplying every weight by a constant
  (louder prediction, same shape) leaves the bucket unchanged.
- **H4 sparse long-lag taps / H64 quantized-coefficient
  descent.** Predictor-construction lanes (which taps exist /
  how coefficients are searched); neither exposes the realised
  weight-shape to the entropy model, and H109 constructs
  nothing.
- **H99–H103/H106 logit/adaptation lanes.** Share the offset
  harness; none indexes an offset by weight-vector shape.
  H100 changes learning rates, H103 withholds updates; H109
  changes neither adaptation nor updates.
- Closed directions (pooled/library, component decomposition,
  standalone MLP/GRU, fractal/companding/CTW, stereo rotation,
  D1 non-causal FIR) are not reopened, per the status block
  above.

## 1. Mechanism (frozen; no tuning after seeing held-out data)

Observation: the final cascade stage's weight vector `w[t]`
(the weights that produced the prediction for sample `t`,
i.e. after the update from sample `t−1`) has a shape: on
tonal/periodic material adaptation plausibly concentrates
weight on a few lags (low effective tap count); on noisy or
complex material it plausibly spreads weight over many taps.
That shape is exactly recomputable by the decoder in a fused
sample-major pass, yet no incumbent bitplane context, mixer
input, or correction table sees it —
`encode_residuals_bitplane` receives only integer residuals.
Concentrated-vs-diffuse plausibly marks regimes whose residual
sign/low-plane distributions differ (structured, predictor-
locked residuals vs nearer-uniform ones) beyond what magnitude
contexts proxy. Either direction is exploitable by a learned
offset; the hypothesis is that the conditional distributions
differ by participation-ratio bucket at all, at corpus scale.

1.1 Offered leaves: incumbent enhanced bitplane-method leaves
with at least one cascade stage whose final-stage weights the
decoder can recompute sample-by-sample in the fused pass (same
scope rule as H106–H108 §1.1). Rice / arithmetic / mode-3
leaves and cascade-free leaves are not offered and pay nothing.
The future run must inventory offered vs non-offered leaves; a
vacuous offered set is a kill by construction, reported as such.

1.2 Selector: 1 bit per offered leaf, charged exactly.
0 = incumbent leaf payload unchanged; 1 = variant (§1.3).
Ties resolve to 0. Admission by exact total coded size
including the selector bit (§2): downside capped at 1 bit per
offered leaf. This selector bit is the **only** charged side
information; buckets and offsets below are decoder-derived,
zero transmitted side information beyond it. Initial weights,
if transmitted, are incumbent leaf-header cost, unchanged and
not double-charged; if they are not decoder-known, the leaf is
not offered (§2 fail-closed).

1.3 Variant coding: planes `max_plane … 2` coded exactly as
incumbent (plane-major, contexts, mixer, correction/local-max,
adaptation unchanged). Sign, plane 1, and plane 0 are coded in
a fused sample-major pass: for `t = 0…n−1`, code sign, plane 1,
plane 0 of sample `t` (only where incumbent codes them;
incumbent sign-elision rules, if any, unchanged and take
precedence), reconstructing `x[t]` in the same loop. Context
features are incumbent formulas on the state then available
(frozen, incl. the disclosed `next_sig` deviation inherited
from H106 §1.3: significance of `t+1` from planes ≥2 only).
The incumbent probability `p_inc` is adjusted by an online
logit offset `θ[plane][bucket]`, plane ∈ {sign, 1, 0}, via
existing logit/sigmoid tables:
`p = sigmoid(logit(p_inc) + θ)`, θ Q12, initialised 0 at leaf
start, updated after each coded sign/plane-0/1 bit by the
frozen rule `θ += ((bit ? 4096 : 0) − (p >> 3)) >> 6`
(arithmetic shift), clamped ±2048. Incumbent model updates
proceed exactly as incumbent on every coded bit.

Bucket (frozen, scale-free, decoder-derived, integer-exact):
let `w[t]` be the final stage's `K` weights in native
fixed-point units, as used to predict sample `t`. Define
`A[t] = Σ_i |w_i[t]|` and `Q[t] = Σ_i w_i[t]²`. The
participation ratio (effective tap count) is `A²/Q ∈ [1, K]`
for `Q > 0`. Bucket by absolute effective tap count,
thresholds {2, 4, 8}, with no division:
bucket 2 if `Q[t] = 0` (all-zero weights; neutral by
construction, occupancy reported);
else bucket 0 (concentrated, PR ≤ 2) if `A² ≤ 2Q`;
else bucket 1 (PR ≤ 4) if `A² ≤ 4Q`;
else bucket 2 (PR ≤ 8) if `A² ≤ 8Q`;
else bucket 3 (diffuse, PR > 8).
All comparisons are exact integer arithmetic (signed 128-bit
accumulation is sufficient iff the implementation proves the
bound for its weight units/tap count; otherwise
arbitrary-precision semantics are the specification and any
leaf where exactness cannot be proven is not offered, §2).
No floating point, no division, no square root anywhere in
the bucket rule: encoder and decoder buckets are bit-equal
whenever their weight vectors are. Direct recomputation from
`w[t]` is the reference semantics; an incremental `A`/`Q`
update is permitted only if proven to give identical buckets
on every sample.

1.4 No other knobs: bucket count 4, PR thresholds {2, 4, 8},
planes {sign, 1, 0}, learning-rate shift 6, clamp ±2048 are
frozen above; no trained table, no per-leaf parameter.
Variants — K-normalised PR thresholds, all-stage or per-stage
buckets, PR of updates (that is H107/H108 territory),
magnitude planes, mode-3/Rice leaves, transmitted θ prior,
PR-gated learning rate or predictor damping — are successor
lanes (H110+), not post-hoc tweaks.

1.5 Decode cost (MACs/sample, noted not a veto at this
phase): per sample on admitted leaves, `K` abs/add for `A`
plus `K` multiply-add (squares) for `Q` — i.e. `K` entropy-side
MACs/sample where `K` is the final stage's tap count, 0 extra
MACs/sample in the predictor sense (weights themselves are
already maintained by the cascade), O(1) bucket/offset work
per coded bit, 12 Q12 words of θ state, no cross-leaf state;
frame independence and seeking preserved (state resets per
leaf). Exact admission means the cost is paid only on leaves
where it buys bytes. New entropy mode value must-understand
(old decoders refuse), checkpoint manifest must bind the trial
flag — to be verified at implementation time, not assumed.

## 2. Exact measurement protocol (future, gated; not run here)

- Corpus: frozen held-out 33 excerpts, incumbent e8
  configuration, identical predictor/segmentation; only §1
  differs. Real licence-verified data only; no synthetic
  audio, no parameter introduced or altered after seeing
  held-out data.
- Per offered leaf, encoder codes both selector values and
  admits the minimum **exact total coded size including the
  1 selector bit**; no proxy/partial-plane admission.
  Non-offered leaves pay nothing and are unchanged.
  Fail-closed: any leaf where encoder/decoder weight-vector
  recomputation cannot be proven identical on every code path
  (initial weights, SIMD/scalar, clamp/saturation, sign-sign
  variants, weight decay if any), or where exact-integer
  `A²` vs `cQ` arithmetic cannot be proven overflow-free, is
  not offered, and that exclusion is reported with counts —
  never silently coded.
- Lane effect = Σ over offered leaves (admitted size −
  incumbent size), selector charged, in bytes on the whole
  held-out total; per-track deltas reported. Also reported:
  offered/non-offered/admitted leaf counts, tap count `K`
  distribution, bucket occupancy per plane (incl. the `Q = 0`
  neutral share), final |θ| magnitudes, so mechanism
  frequency is visible separately from payoff.
- **Scan-only control (diagnostic, pre-declared):** identical
  fused sample-major sign/low-plane pass with θ forced to 0,
  exact-coded per offered leaf, reported as its own total; not
  an admission candidate. If the control accounts for the
  variant total, the hypothesis is falsified as stated (§4)
  even if the byte gate is passed.
- **Top-tap-share control (diagnostic, pre-declared):** the
  identical harness with bucket keyed instead on the largest
  single weight's share of `A` — bucket 0 if `2·max|w_i| ≥ A`,
  else 1 if `4·max|w_i| ≥ A`, else 2 if `8·max|w_i| ≥ A`,
  else 3 (`A = 0` → bucket 2) — exact-coded per offered leaf,
  reported as its own total; not an admission candidate. If
  it matches or beats the H109 variant total, whole-vector
  shape adds nothing over the single dominant tap and H109 is
  falsified as a distinct signal even if the byte gate is
  passed (the win would belong to a top-share hypothesis).
- Bit-exactness: every encode verified by decode-and-compare
  against canonical PCM (SHA-256), as incumbent; any mismatch
  voids the run. Bucket/θ arithmetic unit-checked on synthetic
  integer vectors only (checker, labelled synthetic).
- One shot at the frozen design; win/loss counts per leaf and
  per track reported alongside the byte total.

## 3. Gates, modal outcome, P(advance)

Frozen held-out total 90,411,667 B. Kill ≤ **18,082 B** net
saving (18082 B); advance ≥ **45,206 B** net saving (45206 B).
Arithmetic verified: 0.02% × 90,411,667 = 18,082.3334, so an
integer saving ≤18,082 B is at/below the 0.02% kill line;
0.05% × 90,411,667 = 45,205.8335, so ≥45,206 B is the first
integer at/above the 0.05% advance line (checker-asserted).
Between the lines: undecided, no integration, no re-tuning
under this preregistration.

Scale check (arithmetic, not a measurement): advance needs
45,206 B = 361,648 net bits; kill line 18,082 B = 144,656
bits. At a mean saving of 0.005 bits per offered sample that
is 72,329,600 offered samples for advance and 28,931,200 for
the kill line; at 0.001 bits/sample, 361,648,000 and
144,656,000 (checker-asserted). The true per-sample saving is
unknown and bounded by the mutual information between
participation-ratio bucket and the sign/low-plane bits given
incumbent contexts.

**Modal outcome: kill** — net saving at or below 18,082 B.
Reasoning against itself: weight shape is slow-varying, so the
bucket mostly re-labels leaf/regime-level bias that incumbent
magnitude contexts and per-leaf adaptation may already absorb;
NLMS/sign-sign weight vectors may live almost entirely in one
PR bucket (always diffuse at large `K`, or always concentrated
if a few taps dominate), leaving θ nothing to separate; PR is
permutation-invariant, discarding *which* lags carry weight,
which is where the musical structure lives; θ is learned
online per leaf from zero, paying adaptation regret on every
leaf. For it: the signal is exact, decoder-free beyond the
selector, genuinely absent from the entropy model, and
orthogonal in construction to the update-based H107/H108
signals and to every residual-statistic context; slow
variation means θ per bucket is estimated from many samples
when buckets do occur; sign inclusion gives three planes per
sample for the offset to act on; exact admission caps
downside at 1 bit per offered leaf. **P(advance ≥45,206 B)
≈ 3%.** Advance needs ≈0.005 bits/offered-sample sustained at
corpus scale after proxying by incumbent contexts and after
beating the top-tap-share control — possible if weight shape
carries independent regime information, but not the modal
expectation. (P(undecided) ≈ 12%, P(kill) ≈ 85% by complement
— stated for calibration falsifiability, not as measurements.)

## 4. Risks / confounds / falsification (pre-declared)

(a) Proxying: PR ≈ function of recent residual magnitudes /
regime already in incumbent contexts → θ ≈ 0, net ≈ −1 bit
per offered leaf (kill). Bucket occupancy + final |θ|
reporting distinguishes this from (b).
(b) Rarity/coarseness: PR concentrated in a single bucket at
the realised `K` (incl. `K ≤ 8`, where bucket 3 is unreachable,
or `Q = 0` neutral dominating leaf starts), so buckets do not
separate conditionals (kill at corpus scale).
(c) Scan-order artefact: fused pass itself (incl. `next_sig`
deviation, sign inclusion) changes size independent of θ —
the §2 scan-only control exposes it; a variant win matched by
the control is not evidence for H109.
(d) Top-tap confound: any win is actually the dominant tap's
share leaking through PR boundaries — the §2 top-tap-share
control exposes it.
(e) Leaf-bias confound: slow bucket variation means θ fits
per-leaf sign/low-plane bias rather than within-leaf regime
contrast; per-track/per-leaf reporting and the scan-only
control bound, but do not fully eliminate, this reading — a
win concentrated in leaves that never change bucket must be
reported as such and does not support the regime mechanism.
(f) Offered set small (few cascade leaves / fail-closed
exclusions) → vacuous/near-vacuous lane (kill by construction,
reported).
(g) Wins concentrated in a few tonal/diffuse-contrast tracks
— per-track reporting exposes this; advance still requires
the total.
(h) Implementation risk is weight-vector recomputation
symmetry: `w[t]` must be the exact weights the incumbent
applied, on every path (initial state, SIMD vs scalar,
clamp/saturation, sign-sign stage variants, weight decay if
any), and `A²`/`Q` arithmetic must be overflow-exact, or
encoder/decoder buckets diverge silently — mitigated by
synthetic vectors before any real-data stage, fail-closed
offering (§2), and SHA-256 verify-by-readback; never by
tuning on held-out.
(i) Confound: any future H100/H103/H106/H107/H108
implementation changes the adaptation or entropy baseline;
H109's effect is defined against the incumbent at measurement
time, stacking order declared before measuring.

**What would falsify the hypothesis:** a gated exact run with
broad bucket occupancy and materially non-zero final |θ| yet
net saving ≤18,082 B, or a scan-only control total matching
the variant total, or a top-tap-share control matching/beating
it — each proves weight-shape information does not survive
incumbent proxying (or was never the cause) at corpus scale.
Near-zero |θ| with kill-level saving falsifies only the
surviving-magnitude premise, and the honest report must say
which. **Revisit conditions:** only under a new
preregistration (H110+) if (i) diagnostics show large |θ| with
kill-level bytes (frozen thresholds/rate implicated), (ii) a
future incumbent changes tap count/adaptation so PR occupancy
broadens materially, or (iii) corpus composition shifts
toward strongly tonal-vs-noisy contrast material — never by
re-tuning this design on held-out data.

## 5. Status

Preregistration only. NOT run, no gain claimed, nothing landed.
Next step, if ever authorised post-form-2: implement behind the
selector exactly as §1–§2 and take the single gated measurement.
