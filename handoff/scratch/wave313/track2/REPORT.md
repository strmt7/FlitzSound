# Wave313 Track2 — H107 preregistration: final-cascade-stage weight-update-norm volatility bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave313/track2/`). Repo
READ-ONLY, freeze F2, nothing landed/committed/modified, no
compile/encode/training/downloads, **NOT run, no gain claimed**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667 B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. Checker: `check.py` (stdlib, exit 0,
re-runnable); its vectors are synthetic arithmetic/logic checks
only, labelled synthetic, **not evidence** of any compression
effect. Real licence-verified data only at any future stage; no
synthetic audio. Execution gated behind form-2 / explicit
authorisation, as H35–H106.

## 0. Distinctness (verified, not assumed)

H106 (wave312/track2, read in full) conditions low-plane entropy
coding on the discarded fractional part of the final cascade
stage's rounding — a static, per-sample arithmetic residue.
H105 is rail-distance forced-sign elision; H104 is a
Walsh–sequency block transform. H107's signal is none of these:
it is the *temporal volatility of the predictor's own
adaptation* — how much the final cascade stage's weights moved
on the previous sample — a nonstationarity signal no incumbent
context contains. The fused-pass + selector + exact-admission
harness is deliberately reused from H105/H106 (disclosed, not
claimed as novelty); the hypothesis is the signal.

Prior titles inventoried from the H106/H105 registries
(H90–H106 by title; H1–H89 families: side-info, IRLS LPC, tail
truncation, nonlinear taps, time-reversed leaf, H15
predictor-trajectory sign pass, cold-start/population priors
H16, transmitted menus H18–H22, max-plane elision H23, H35 BWT,
H46 previous-bit model-surprise, H47 visit-gap, H50 Gray zigzag,
H54 context-state reset, H57 coset-syndrome, H58 signed-digit,
H59 sorted-gap, H60 modular wrap, H61 partial pooling, H66
move-to-front, H68 Haar lifting, H75 trailing energy-slope, H77
turning-point, H82 sign grammar, H86 quantization-grid snapping,
H93 backward-adaptive Rice EMA, H97 cross-plane ICM seeding,
H98 dual-timescale ICM, H99 affine logit recalibration, H100
IDBD learning rates, H101 Laplace logit shrinkage, H102 Hedge,
H103 adaptation freeze, H104 Walsh, H105 rail-distance, H106
rounding-residue; plus H5 entropy-state inheritance — checked
and rejected as a candidate here precisely because H5 already
covers state carry across segments).

Zero-hit distinctness greps (re-run inside `check.py` over prior
`wave*/track*/REPORT.md` and `PREREG.md`, waves ≤312, so this
file cannot rot the check): each of "update norm", "weight
norm", "gradient norm", "adaptation volatility" returns **zero
files**. `H107` occurs in prior markdown only as a successor
placeholder inside H106's preregistration (checker-asserted,
wave312/track2).

Disclosed near neighbours, not hidden: **H100 IDBD** adapts
per-weight learning rates inside the predictor — it changes the
weights, never exposes update magnitude to the entropy model.
**H103 adaptation freeze** gates entropy-model adaptation on
top-plane transients — a binary significance trigger, not a
continuous predictor-volatility measure. **H46 model-surprise**
keys on the entropy model's own previous-bit surprise, not on
predictor state. **H75 energy-slope** keys on trailing signal
energy trend (level-based, sign-blind); weight churn can spike
at constant energy (timbre/phase change) and stay flat through
a pure gain ramp the predictor already tracks. **E7 predictor
disagreement** (docs, not an H lane) compares stage predictions
at one instant; H107 measures one stage's weight movement
across time. **H99–H101/H106 logit lanes** share the offset
harness; none indexes the offset by adaptation volatility.

## 1. Mechanism (frozen; no tuning after seeing held-out data)

Observation: the final cascade stage adapts its weights every
sample (NLMS/sign-sign family). The L1 norm of the weight
update applied after sample `t−1`,
`u[t] = Σ_i |Δw_i[t−1]|` in the stage's native fixed-point
weight units, is exactly recomputable by the decoder in a fused
sample-major pass (it reconstructs samples in order, hence
every weight update), yet no incumbent bitplane context, mixer
input, or correction table ever sees it —
`encode_residuals_bitplane` receives only integer residuals.
Large `u` marks samples where the predictor itself is
re-learning (onsets, timbre/phase changes, regime shifts):
residual scale there is plausibly larger and sign/low-plane
bits closer to uniform than incumbent prev-magnitude/window-max
contexts — which measure past residual size, not predictor
instability — predict. Small `u` marks a settled predictor
whose low planes should be *more* predictable than the pooled
model believes. Either direction is exploitable by a learned
offset; the hypothesis is that the conditional distributions
differ by bucket at all, at corpus scale.

1.1 Offered leaves: incumbent enhanced bitplane-method leaves
with at least one cascade stage whose final-stage weight updates
the decoder can recompute sample-by-sample in the fused pass
(same scope rule as H106 §1.1). Rice / arithmetic / mode-3
leaves and cascade-free leaves are not offered and pay nothing.
The future run must inventory offered vs non-offered leaves; a
vacuous offered set is a kill by construction, reported as
such, not silently dropped.

1.2 Selector: 1 bit per offered leaf, charged exactly.
0 = incumbent leaf payload unchanged; 1 = variant (§1.3).
Ties resolve to 0. Admission by exact total coded size
including the selector bit (§2): downside capped at 1 bit per
offered leaf.

1.3 Variant coding: planes `max_plane … 2` coded exactly as
incumbent (plane-major, contexts, mixer, correction/local-max,
adaptation unchanged). Sign, plane 1, and plane 0 are coded in
a fused sample-major pass: for `t = 0…n−1`, code sign, plane 1,
plane 0 of sample `t` (only where incumbent codes them;
sign elision rules, if any incumbent leaf applies them, are
unchanged and take precedence), reconstructing `x[t]` in the
same loop. Context features are incumbent formulas on the state
then available (frozen, incl. the disclosed `next_sig`
deviation inherited from H106 §1.3: significance of `t+1` from
planes ≥2 only). The incumbent probability `p_inc` is adjusted
by an online logit offset `θ[plane][bucket]`,
plane ∈ {sign, 1, 0}, via existing logit/sigmoid tables:
`p = sigmoid(logit(p_inc) + θ)`, θ Q12, initialised 0 at leaf
start, updated after each coded sign/plane-0/1 bit by the frozen
rule `θ += ((bit ? 4096 : 0) − (p >> 3)) >> 6` (arithmetic
shift), clamped ±2048. Incumbent model updates proceed exactly
as incumbent on every coded bit.

Bucket (frozen, scale-free, decoder-derived): maintain
`ema`, initialised to `u[0]`-equivalent state `ema = u` at
`t = 0` after computing `u[0] := 0` (no previous update;
bucket 1 by construction at `t = 0`). For `t ≥ 1`, before
coding sample `t`: bucket `b = 0` if `2u[t] < ema`, `1` if
`u[t] < ema`, `2` if `u[t] < 2·ema`, else `3` (with `ema = 0`
and `u[t] > 0` giving `b = 3`; `ema = u[t] = 0` giving
`b = 1`); then update `ema += (u[t] − ema) >> 6` (arithmetic
shift, signed 64-bit). θ, buckets, and `ema` are
decoder-derived: zero transmitted side information beyond the
selector bit.

1.4 No other knobs: bucket count 4, ratio thresholds
{½, 1, 2}×EMA, EMA shift 6, planes {sign, 1, 0}, learning-rate
shift 6, clamp ±2048 are frozen above; no trained table, no
per-leaf parameter. Variants — all-stage update norms, L2 norm,
sign-flip counts, longer lag, magnitude planes, mode-3/Rice
leaves, transmitted θ prior, volatility-gated ICM learning
rate — are successor lanes (H108+), not post-hoc tweaks.

1.5 Decode cost (noted, not a veto at this phase): O(taps)
integer abs/add per sample to form `u[t]` on admitted leaves
(the updates themselves are already computed by the cascade;
this sums their magnitudes), O(1) bucket/offset work per coded
bit, 0 extra MACs/sample, 12 Q12 words + 1 int64 of state, no
cross-leaf state; frame independence and seeking preserved
(state resets per leaf). If taps ≈ 32–128, the abs/add pass is
comparable to one extra cascade stage of adds — real but
bounded, and exact admission means it is paid only on leaves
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
  Fail-closed: any leaf where encoder/decoder update-norm
  recomputation cannot be proven identical on every code path
  (SIMD/scalar, clamp/saturation, sign-sign variants) is not
  offered, and that exclusion is reported with counts — never
  silently coded.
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
  even if the byte gate is passed. (Same control discipline as
  H106; if H106 is ever measured first, its control does not
  substitute — sign inclusion differs.)
- Bit-exactness: every encode verified by decode-and-compare
  against canonical PCM (SHA-256), as incumbent; any mismatch
  voids the run. Bucket/EMA/θ arithmetic unit-checked on
  synthetic integer vectors only (checker, labelled synthetic).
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
bits. At a mean saving of 0.005 bits per offered sample that is
72,329,600 offered samples for advance and 28,931,200 for the
kill line; at 0.001 bits/sample, 361,648,000 and 144,656,000
(checker-asserted). The true per-sample saving is unknown and
bounded by the mutual information between volatility bucket and
the sign/low-plane bits given incumbent contexts.

**Modal outcome: kill** — net saving at or below 18,082 B.
Reasoning against itself: `u[t]` is mechanically driven by the
previous sample's residual magnitude (NLMS updates scale with
error), so prev-magnitude/window-max contexts may already proxy
most of its information; the EMA-ratio bucket further discards
absolute scale, keeping only relative churn; θ is learned
online per leaf from zero, paying adaptation regret on every
leaf; and settled-predictor passages (bucket 0/1) may dominate
occupancy, leaving the informative high-volatility buckets too
rare to move the total. For it: the signal is exact,
decoder-free, and genuinely absent from the entropy model;
predictor churn at constant residual size (phase/timbre change,
onset anticipation) is precisely where pooled contexts are
miscalibrated; sign inclusion gives three planes per sample
for the offset to act on; exact admission caps downside at
1 bit per offered leaf. **P(advance ≥45,206 B) ≈ 5%.** Advance
needs ≈0.005 bits/offered-sample sustained at corpus scale
after proxying by incumbent magnitude contexts — possible if
churn carries independent nonstationarity information, but not
the modal expectation. (P(undecided) ≈ 15%, P(kill) ≈ 80% by
complement — stated for calibration falsifiability, not as
measurements.)

## 4. Risks / confounds / falsification (pre-declared)

(a) Proxying: `u` ≈ monotone in |previous residual| → bucket
adds nothing over prev-magnitude context, θ ≈ 0, net ≈ −1 bit
per offered leaf (kill). Bucket occupancy + final |θ|
reporting distinguishes this from (b). (b) Rarity: high
buckets too infrequent to matter even if per-sample effect is
real (kill at corpus scale). (c) Scan-order artefact: fused
pass itself (incl. `next_sig` deviation, sign inclusion)
changes size independent of θ — the §2 scan-only control
exposes it; a variant win matched by the control is not
evidence for H107. (d) Offered set small (few cascade leaves /
fail-closed exclusions) → vacuous/near-vacuous lane (kill by
construction, reported). (e) Wins concentrated in a few
transient-heavy tracks — per-track reporting exposes this;
advance still requires the total. (f) Implementation risk is
update-norm recomputation symmetry: `u` must sum the exact
updates the incumbent applied, on every path (SIMD vs scalar,
clamp/saturation, sign-sign stage variants, weight decay if
any), or encoder/decoder buckets diverge silently — mitigated
by synthetic vectors before any real-data stage, fail-closed
offering (§2), and SHA-256 verify-by-readback; never by tuning
on held-out. (g) Confound: any future H100/H103/H106/E7
implementation changes the adaptation or entropy baseline;
H107's effect is defined against the incumbent at measurement
time, stacking order declared before measuring. (h) EMA-ratio
bucketing is level-blind by design: a leaf that is uniformly
volatile throughout sits in bucket 1–2 and gains nothing —
accepted frozen-design cost, successor-lane material only.

**What would falsify the hypothesis:** a gated exact run with
broad bucket occupancy and materially non-zero final |θ| (the
model finds bucket-conditional structure) yet net saving
≤18,082 B, or a scan-only control total matching the variant
total — either proves adaptation-volatility information does
not survive incumbent proxying (or was never the cause) at
corpus scale. Near-zero |θ| with kill-level saving falsifies
only the surviving-magnitude premise, and the honest report
must say which. **Revisit conditions:** only under a new
preregistration (H108+) if (i) diagnostics show large |θ| with
kill-level bytes (frozen bucket/rate choices implicated),
(ii) a future incumbent removes magnitude contexts that proxy
`u`, or (iii) corpus composition shifts toward
transient/nonstationary material — never by re-tuning this
design on held-out data.

## 5. Status

Preregistration only. NOT run, no gain claimed, nothing landed.
Next step, if ever authorised post-form-2: implement behind the
selector exactly as §1–§2 and take the single gated measurement.
