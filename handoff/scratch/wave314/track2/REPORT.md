# Wave314 Track2 — H108 preregistration: successive final-cascade-stage weight-update direction-alignment bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave314/track2/`). Freeze
F2: repo READ-ONLY, nothing lands, no compilation/heavy compute,
no encode/training/downloads, **NOT run, no gain claimed**.
Standing: frozen held-out 33 e8 total **90,411,667 B**
(90411667 B), −5.36% vs FLAC-8, −0.99% vs Monkey's −c5000,
+1.15% vs OptimFROG-max, NOT SOTA. Checker `check.py` (stdlib,
exit 0, re-runnable); its vectors are synthetic arithmetic/logic
checks only, labelled synthetic, **not evidence** of any
compression effect. Real licence-verified data only at any future
stage; no synthetic audio. Execution gated behind form-2 /
explicit authorisation, as H35–H107.

## 0. Distinctness (verified, not assumed)

Checked first: wave313/track2 REPORT (H107, read in full);
prior H-idea titles grepped in
`~/workspace/flitzsound-work/wave3*/track2/REPORT.md` (waves
300–313 title lines + the H1–H98 inventories those reports carry)
and `~/memory/topics/flitzsound*.md` (H1–H98 summary, kill
≤18,082 B / advance ≥45,206 B basis). Inventory, compressed:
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
H40 top-share dominance, H41 mass asymmetry, H42 magnitude
tier, H43 leaf-position quartile, H44 previous-bit context, H45
next-sample magnitude mirror, H46 model-surprise, H47 visit gap,
H48 parent-bit, H49 excess-over-neighbourhood-max, H50 Gray
zigzag, H51 temperature recalibration, H52 streak length, H53
prediction-bias cancellation, H54 mid-leaf reset, H55 sign-pair
deferral, H56 delay-embedding NN, H57 coset syndrome, H58
signed digit, H59 sorted-gap, H60 modular wrap, H61 partial
pooling, H62 low-plane bypass, H63 prediction-gain ramp, H64
quantized-coefficient descent, H65 damped-sinusoid atoms, H66
move-to-front, H67 2-adic valuation, H68 Haar lifting, H69
diagonal higher-plane, H70 popcount, H71 sign concordance, H72
running median, H73 excess kurtosis, H74 lag-1 serial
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
weight-update-norm volatility bucket. No title in H1–H107
describes the *direction* relationship between two successive
predictor weight updates.

Zero-hit distinctness greps (re-run inside `check.py` over prior
`wave*/track*/REPORT.md` and `PREREG.md`, waves ≤313, so this
file cannot rot the check): each of "update alignment",
"gradient alignment", "update cosine", "adaptation oscillation",
"successive update" returns **zero files** (also zero in
`~/memory/topics/flitzsound*.md`, grepped this wave). `H108`
occurs in prior markdown only as a successor placeholder inside
H107's preregistration (checker-asserted, wave313/track2).

Nearest neighbours, and why H108 is not them:

- **H107 weight-update-norm volatility (nearest).** H107 keys
  only on the magnitude sequence `u[t] = Σ|Δw_i[t−1]|` relative
  to its EMA. It is direction-blind by construction: two leaves
  with identical `u` sequences but opposite update-direction
  behaviour (persistent drift vs sign-alternating oscillation)
  are indistinguishable to H107 and maximally separated by
  H108. H108 keys only on the signed alignment between two
  successive update vectors, normalised by their L1 norms; it
  contains no EMA and no absolute/relative magnitude level.
  The fused-pass + selector + exact-admission harness is
  deliberately reused from H106/H107 (disclosed, not claimed
  as novelty); the hypothesis is the signal.
- **H74 lag-1 serial-correlation context.** Correlates past
  *residual values*; H108 correlates past *predictor weight
  updates*. Residuals can be serially uncorrelated while
  updates oscillate (overshoot around a moving optimum), and
  vice versa.
- **H71 sign concordance / H82 sign grammar.** Key on decoded
  residual/sample sign patterns, never on internal predictor
  state. H108's bucket can change with no change in any
  decoded sign sequence if tap inputs differ.
- **H85 slope-streak damping / H89 alternating-difference
  pull.** Predictor-output pulls keyed on signal slope /
  difference alternation; they change predictions. H108
  changes no prediction or residual, only low-plane/sign bit
  probabilities, and its alternation is in weight space.
- **H100 IDBD.** Adapts per-weight learning rates (changes the
  updates); never exposes update direction to the entropy
  model. **H103 adaptation freeze** withholds entropy updates
  on top-plane transients; H108 withholds nothing.
- **H46 model-surprise.** Keys on the entropy model's own
  previous-bit surprise, not predictor state.
- **H99–H101/H106 logit lanes.** Share the offset harness;
  none indexes an offset by update-direction alignment.
- **E7 predictor disagreement** (docs, not an H lane) compares
  stage predictions at one instant; H108 compares one stage's
  updates across two instants.
- Closed directions (pooled/library, component decomposition,
  standalone MLP/GRU, fractal/companding/CTW, stereo rotation,
  D1 non-causal FIR) are not reopened: single-file, causal,
  per-leaf, no pool, no trained model, no channel mixing.

## 1. Mechanism (frozen; no tuning after seeing held-out data)

Observation: the final cascade stage adapts its weights every
sample (NLMS/sign-sign family). Whether successive updates
point the same way (the predictor is chasing a consistently
moving target — drift, crescendo, steady pitch glide) or
reverse (overshoot/oscillation around the optimum, alternating
regime, limit-cycle behaviour of sign-sign adaptation) is
exactly recomputable by the decoder in a fused sample-major
pass, yet no incumbent bitplane context, mixer input, or
correction table sees it — `encode_residuals_bitplane` receives
only integer residuals. Persistent alignment plausibly marks
samples whose residual sign/low planes are biased in the drift
direction relative to pooled contexts; strong reversal plausibly
marks samples where the predictor is over-correcting and the
next residual sign is anti-predictable or nearer uniform. Either
direction is exploitable by a learned offset; the hypothesis is
that the conditional distributions differ by alignment bucket
at all, at corpus scale, beyond what magnitude contexts proxy.

1.1 Offered leaves: incumbent enhanced bitplane-method leaves
with at least one cascade stage whose final-stage weight updates
the decoder can recompute sample-by-sample in the fused pass
(same scope rule as H106/H107 §1.1). Rice / arithmetic / mode-3
leaves and cascade-free leaves are not offered and pay nothing.
The future run must inventory offered vs non-offered leaves; a
vacuous offered set is a kill by construction, reported as such.

1.2 Selector: 1 bit per offered leaf, charged exactly.
0 = incumbent leaf payload unchanged; 1 = variant (§1.3).
Ties resolve to 0. Admission by exact total coded size
including the selector bit (§2): downside capped at 1 bit per
offered leaf. This selector bit is the **only** charged side
information; buckets and offsets below are decoder-derived,
zero transmitted side information beyond it.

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
let `Δ[t−1]`, `Δ[t−2]` be the final stage's weight-update
vectors applied after samples `t−1` and `t−2`, in native
fixed-point weight units. Define alignment
`a[t] = Σ_i Δ_i[t−1]·Δ_i[t−2]` and L1 norms
`u[t] = Σ_i |Δ_i[t−1]|`, `u[t−1] = Σ_i |Δ_i[t−2]|`, scale
`s[t] = u[t]·u[t−1]` (so `|a| ≤ s` by Cauchy–Schwarz composed
with L1 ≥ L2). For `t ≥ 2`:
bucket 2 if `s[t] = 0` (either update is the zero vector);
else bucket 0 (strong reversal) if `4·a[t] < −s[t]`;
else bucket 1 (weak reversal) if `a[t] < 0`;
else bucket 2 (weak/zero persistence) if `4·a[t] < s[t]`;
else bucket 3 (strong persistence).
For `t < 2`, bucket 2 by construction (no update pair yet).
Zero updates give `a = s = 0`, hence bucket 2. All of `a`, `s`,
and the comparisons `4a` vs `±s` are specified in exact integer
arithmetic (signed 128-bit accumulation is sufficient iff the
implementation proves the bound for its weight units/tap count;
otherwise arbitrary-precision semantics are the specification
and any leaf where exactness cannot be proven is not offered,
§2). No floating point, no division, no square root anywhere
in the bucket rule: encoder and decoder buckets are bit-equal
whenever their update vectors are.

1.4 No other knobs: bucket count 4, alignment thresholds
{−¼, 0, +¼} of `s`, planes {sign, 1, 0}, learning-rate shift 6,
clamp ±2048 are frozen above; no trained table, no per-leaf
parameter. Variants — all-stage alignment, L2-normalised
cosine with division, longer update lags, alignment of weight
vectors (not updates), magnitude planes, mode-3/Rice leaves,
transmitted θ prior, alignment-gated learning rate — are
successor lanes (H109+), not post-hoc tweaks.

1.5 Decode cost (noted, not a veto at this phase): storing two
update vectors (2×taps words) plus O(taps) integer
multiply-add per sample for `a[t]` and O(taps) abs/add for the
norms on admitted leaves (the updates themselves are already
computed by the cascade), O(1) bucket/offset work per coded
bit, 0 extra MACs/sample in the predictor sense (the alignment
dot product is taps multiplies/sample of entropy-side work,
stated plainly), 12 Q12 words of θ state, no cross-leaf state;
frame independence and seeking preserved (state resets per
leaf). Exact admission means the cost is paid only on leaves
where it buys bytes. New entropy mode value must-understand
(old decoders refuse), checkpoint manifest must bind the trial
flag — to be verified at implementation time, not assumed.

## 2. Exact measurement protocol (future, gated; not run here)

- Corpus: frozen held-out 33 excerpts, incumbent e8
  configuration, identical predictor/segmentation; only §1
  differs. No parameter introduced or altered after seeing
  held-out data.
- Per offered leaf, encoder codes both selector values and
  admits the minimum **exact total coded size including the
  1 selector bit**; no proxy/partial-plane admission.
  Non-offered leaves pay nothing and are unchanged.
  Fail-closed: any leaf where encoder/decoder update-vector
  recomputation cannot be proven identical on every code path
  (SIMD/scalar, clamp/saturation, sign-sign variants, weight
  decay if any), or where exact-integer alignment arithmetic
  cannot be proven overflow-free, is not offered, and that
  exclusion is reported with counts — never silently coded.
- Lane effect = Σ over offered leaves (admitted size −
  incumbent size), selector charged, in bytes on the whole
  held-out total; per-track deltas reported. Also reported:
  offered/non-offered/admitted leaf counts, bucket occupancy
  per plane, final |θ| magnitudes, so mechanism frequency is
  visible separately from payoff.
- **Scan-only control (diagnostic, pre-declared):** identical
  fused sample-major sign/low-plane pass with θ forced to 0,
  exact-coded per offered leaf, reported as its own total; not
  an admission candidate. If the control accounts for the
  variant total, the hypothesis is falsified as stated (§4)
  even if the byte gate is passed.
- **Magnitude-only control (diagnostic, pre-declared):** the
  H107 bucket rule (update-norm EMA-ratio buckets) in the
  identical harness, exact-coded per offered leaf, reported as
  its own total; not an admission candidate and not a
  re-measurement claim for H107. If it matches or beats the
  H108 variant total, direction adds nothing over magnitude
  and H108 is falsified as a distinct signal even if the byte
  gate is passed (the win would belong to H107's hypothesis).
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
alignment bucket and the sign/low-plane bits given incumbent
contexts.

**Modal outcome: kill** — net saving at or below 18,082 B.
Reasoning against itself: under sign-sign/NLMS updates, update
direction is largely determined by the sign pattern of recent
errors and tap inputs, which incumbent sign/magnitude contexts
may already proxy; alignment normalised by L1 norms is a
coarse 4-bucket summary that discards which taps reversed;
θ is learned online per leaf from zero, paying adaptation
regret on every leaf; and strong-persistence/strong-reversal
buckets may be rare (updates dominated by a few large taps
make `|a|/s` small), leaving most samples in buckets 1–2 with
near-identical conditionals. For it: the signal is exact,
decoder-free beyond the selector, and genuinely absent from
the entropy model; direction is information H107's magnitude
signal provably cannot carry; oscillation-vs-drift is
precisely a regime distinction pooled contexts misprice;
sign inclusion gives three planes per sample for the offset
to act on; exact admission caps downside at 1 bit per offered
leaf. **P(advance ≥45,206 B) ≈ 4%.** Advance needs ≈0.005
bits/offered-sample sustained at corpus scale after proxying
by incumbent contexts and after beating the magnitude-only
control — possible if adaptation direction carries independent
regime information, but not the modal expectation.
(P(undecided) ≈ 14%, P(kill) ≈ 82% by complement — stated for
calibration falsifiability, not as measurements.)

## 4. Risks / confounds / falsification (pre-declared)

(a) Proxying: alignment ≈ function of recent error signs →
bucket adds nothing over incumbent sign/magnitude contexts,
θ ≈ 0, net ≈ −1 bit per offered leaf (kill). Bucket occupancy
+ final |θ| reporting distinguishes this from (b).
(b) Rarity/coarseness: extreme buckets too infrequent, or
`|a|/s` concentrated near 0, so buckets 1–2 dominate with
near-identical conditionals (kill at corpus scale).
(c) Scan-order artefact: fused pass itself (incl. `next_sig`
deviation, sign inclusion) changes size independent of θ —
the §2 scan-only control exposes it; a variant win matched by
the control is not evidence for H108.
(d) Magnitude confound: any win is actually H107's magnitude
signal leaking through `s`-normalisation boundaries — the §2
magnitude-only control exposes it.
(e) Offered set small (few cascade leaves / fail-closed
exclusions) → vacuous/near-vacuous lane (kill by construction,
reported).
(f) Wins concentrated in a few drift/oscillation-heavy tracks
— per-track reporting exposes this; advance still requires
the total.
(g) Implementation risk is update-vector recomputation
symmetry: `Δ` must be the exact updates the incumbent applied,
on every path (SIMD vs scalar, clamp/saturation, sign-sign
stage variants, weight decay if any), and alignment arithmetic
must be overflow-exact, or encoder/decoder buckets diverge
silently — mitigated by synthetic vectors before any real-data
stage, fail-closed offering (§2), and SHA-256
verify-by-readback; never by tuning on held-out.
(h) Confound: any future H100/H103/H106/H107 implementation
changes the adaptation or entropy baseline; H108's effect is
defined against the incumbent at measurement time, stacking
order declared before measuring.

**What would falsify the hypothesis:** a gated exact run with
broad bucket occupancy and materially non-zero final |θ| yet
net saving ≤18,082 B, or a scan-only control total matching
the variant total, or a magnitude-only control matching/beating
it — each proves update-direction information does not survive
incumbent proxying (or was never the cause) at corpus scale.
Near-zero |θ| with kill-level saving falsifies only the
surviving-magnitude premise, and the honest report must say
which. **Revisit conditions:** only under a new
preregistration (H109+) if (i) diagnostics show large |θ| with
kill-level bytes (frozen thresholds/rate implicated), (ii) a
future incumbent removes sign contexts that proxy alignment,
or (iii) corpus composition shifts toward strongly
nonstationary material — never by re-tuning this design on
held-out data.

## 5. Status

Preregistration only. NOT run, no gain claimed, nothing landed.
Next step, if ever authorised post-form-2: implement behind the
selector exactly as §1–§2 and take the single gated measurement.
