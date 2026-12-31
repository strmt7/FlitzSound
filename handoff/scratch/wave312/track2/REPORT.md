# Wave312 Track2 — H106 preregistration: final-cascade-stage rounding-residue bucket logit offset for low bitplanes in a fused pass, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave312/track2/`). Repo
read-only at HEAD `bf0b415`, freeze F2, nothing
landed/committed/modified, no compile/encode/training/downloads,
**NOT run, no gain claimed**. Standing: frozen held-out 33/33 e8
total **90,411,667 B**, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG-max, NOT SOTA. Checker: `check.py` (stdlib);
its vectors are synthetic arithmetic/logic checks only, labelled
synthetic, **not evidence** of any compression effect. Real
licence-verified data only at any future stage; no synthetic
audio. Execution gated behind form-2 / explicit authorisation, as
H35–H105.

## 0. Distinctness (verified, not assumed)

Prior titles inventoried by grep over
`~/workspace/flitzsound-work/wave*/track*/` markdown (629 files,
waves ≤311 for the checker, so this file cannot rot the check),
with H90–H105 read by title: H90 held-level plateau pull, H91
geometric difference-ratio pull, H92 mirrored bitplane scan, H93
backward-adaptive Rice EMA, H94 residual first-difference lane,
H95 lag-2 partial-magnitude context, H96 adjacent-pair joint
two-bit symbol, H97 cross-plane ICM seeding, H98 dual-timescale
ICM mixing, H99 affine logit recalibration, H100 IDBD learning
rate, H101 Laplace logit shrinkage, H102 Hedge reweighting, H103
adaptation freeze, H104 Walsh–sequency block transform, H105
rail-distance forced-sign elision. Earlier families (H1–H89,
from the H105/H86 registries): side-info, IRLS LPC, tail
truncation, lag-windowed LPC, nonlinear taps, time-reversed leaf,
predictor-trajectory sign pass H15, cold-start priors, nibble
lane, transmitted menus H18–H22, max-plane elision H23,
cross-band correction, two-phase scan, decorrelation trajectory,
zero-run, warped/median/ARMA/Hilbert/LFO/fractional-difference/
morphological predictors, BWT, GARCH and the long
trailing-statistic context run H36–H89. No H1–H105 title
conditions entropy coding on the discarded fractional part of
the predictor's own rounding.

Zero-hit distinctness greps (re-run inside `check.py` over all
prior `wave*/track*/*.md`, waves ≤311): each of
"rounding-residue", "rounding residue", "fractional part",
"accumulator residue", "sub-LSB context", "Q14 residue",
"residue bucket", "rounding offset", "unrounded prediction"
returns **zero files**. `H106` occurs in prior markdown only as
a successor placeholder inside H105's preregistration
(checker-asserted, wave311/track2).

Disclosed near neighbours, not hidden: **E8 rounding
error-feedback** (docs/EXTREME.md, proposed, not an H lane)
feeds the sub-LSB rounding error back into the *next
prediction*, changing the residual sequence, with a charged
strength parameter — H106 changes no prediction and no residual;
it conditions the *entropy model* for the current sample's low
planes on the current rounding residue, transmits nothing beyond
the selector bit, and has no strength parameter. **H6
predicted-value context** conditions on the integer predicted
value, which by construction does not contain the discarded
fraction. **H86 quantization-grid snapping** moves the
prediction onto a coarse grid based on history divisibility.
**H15/H105 fused sign passes** supply only the structural
opening (decoder recomputes predictor state sample-by-sample);
H15 conditions sign probability on predictor trajectory, H105
elides range-forced signs — neither reads the rounding residue.
**H99–H101 logit-stage lanes** recalibrate/shrink the incumbent
logit as a function of bucket/state already in the model; H106's
offset is indexed by a signal (residue bucket) no incumbent
context contains.

## 1. Mechanism (frozen; no tuning after seeing held-out data)

Observation (verified in repo at `bf0b415`, read-only): the
final cascade stage computes an exact integer accumulator `acc`
in Q14 and rounds it to the integer prediction
`pred = (acc + 8192) >> 14` (`cascade_prediction32` /
`NlmsCascade::prepare`, `core/src/codec.cpp`). The coded error
is `e = r − pred` for integer primary residual `r`. Writing
`u = ((acc + 8192) mod 16384) / 16384 ∈ [0,1)`, the unrounded
prediction exceeds `pred` by `δ = u − 0.5 ∈ [−0.5, 0.5)` LSB,
so `e = (r − pred_unrounded) + δ`: the conditional mean of the
coded error shifts by exactly `δ`, a quantity the decoder can
recompute exactly (it evaluates the same accumulator) but which
no incumbent bitplane context, mixer input, or correction table
ever sees — `encode_residuals_bitplane` receives only the
integer residuals. Where residual scale is a few LSB (quiet or
16-bit material), a ±0.5 LSB mean shift is a first-order effect
on the sign and low-magnitude planes; where scale is hundreds
of LSB it is negligible, which the per-leaf exact admission
prices automatically.

1.1 Offered leaves: incumbent enhanced bitplane-method leaves
with at least one cascade stage, where in a fused sample-major
pass the decoder can recompute the final stage's accumulator
`acc[t]` from its state at sample `t` (it reconstructs samples
in order, hence every cascade stage's history and weights).
Rice / arithmetic / mode-3 leaves and cascade-free leaves are
not offered and pay nothing (successor lanes). The future run
must inventory offered vs non-offered leaves and report both
counts; a vacuous offered set is a kill by construction,
reported as such, not silently dropped.

1.2 Selector: 1 bit per offered leaf, charged exactly.
0 = incumbent leaf payload unchanged; 1 = variant (§1.3).
Ties resolve to 0. Admission is by exact total coded size
including the selector bit (§2), so the lane can lose at most
1 bit per offered leaf.

1.3 Variant coding: planes `max_plane … 2` coded exactly as
incumbent (plane-major, contexts, mixer, correction/local-max,
adaptation unchanged). Planes 1 and 0 are coded in a fused
sample-major pass: for `t = 0…n−1`, code plane 1 then plane 0
of sample `t`, reconstructing `x[t]` in the same loop.
Context features are the incumbent formulas evaluated on the
state then available (frozen): `self_sig` = any already-coded
higher bit of sample `t` (planes ≥2, plus plane 1 when coding
plane 0); `prev_sig` = significance of sample `t−1` after its
plane-1 bit; `next_sig` = significance of sample `t+1` from
planes ≥2 only (its plane 1 is not yet coded — a disclosed,
frozen deviation from incumbent, isolated by the §2 control);
prev-magnitude bucket, window-max bucket, and cross bucket as
incumbent from already-coded data. The incumbent probability
`p_inc` is then adjusted by an online logit offset
`θ[plane][bucket]`, plane ∈ {0,1}, bucket
`b = floor(4u[t]) ∈ {0,1,2,3}` (δ quartiles), via the existing
logit/sigmoid tables: `p = sigmoid(logit(p_inc) + θ)`, θ in
Q12, initialised 0 at leaf start, updated after each plane-0/1
bit by the frozen rule `θ += ((bit ? 4096 : 0) − (p >> 3)) >> 6`
(arithmetic shift), clamped to ±2048. Incumbent model updates
proceed exactly as incumbent on every coded bit. θ and buckets
are decoder-derived: zero transmitted side information beyond
the selector bit.

1.4 No other knobs: bucket count 4, planes {0,1}, learning-rate
shift 6, and clamp ±2048 are frozen above; no trained table, no
per-leaf parameter. Variants — primary-LPC accumulator residue,
more buckets, all planes, per-stage residues, mode-3/Rice
leaves, a transmitted θ prior — are successor lanes (H107+),
not post-hoc tweaks.

1.5 Cost if ever landed: O(1) integer ops per sample on
admitted leaves (accumulator already computed by the cascade;
one bucket extraction, table lookup, offset update), 0 extra
MACs/sample, 8 Q12 words of state, no cross-leaf state; frame
independence and seeking preserved. New entropy mode value
must-understand (old decoders refuse), checkpoint manifest must
bind the trial flag — both to be verified at implementation
time, not assumed here.

## 2. Exact measurement protocol (future, gated; not run here)

- Corpus: frozen held-out 33 excerpts, incumbent e8
  configuration, identical predictor/segmentation; only §1
  differs. No parameter may be introduced or altered after
  seeing held-out data.
- Per offered leaf, encoder codes both selector values and
  admits the minimum **exact total coded size including the
  1 selector bit**; no proxy/partial-plane admission.
  Non-offered leaves pay nothing and are unchanged.
- Lane effect = Σ over offered leaves (admitted size −
  incumbent size), selector charged, in bytes on the whole
  held-out total; per-track deltas reported, not hidden in the
  total. Also reported: offered/non-offered leaf counts,
  admitted-leaf count, bucket occupancy per plane, and final
  |θ| magnitudes, so mechanism frequency is visible separately
  from payoff.
- **Scan-only control (diagnostic, pre-declared):** the same
  fused sample-major low-plane pass with θ forced to 0,
  exact-coded per offered leaf and reported as its own total.
  It is not an admission candidate and cannot be claimed as the
  lane effect; it exists so a scan-order artefact (e.g. the
  §1.3 `next_sig` deviation) cannot masquerade as a
  rounding-residue effect. If the control total accounts for
  the variant total, the hypothesis is falsified as stated (§4)
  even if the byte gate is passed.
- Bit-exactness: every encode verified by decode-and-compare
  against canonical PCM (SHA-256), as incumbent; any mismatch
  voids the run. Residue/bucket/θ arithmetic unit-checked on
  synthetic integer vectors only (checker, labelled synthetic).
- One shot at the frozen design. Report win/loss counts per
  leaf and per track alongside the byte total.

## 3. Gates, modal outcome, P(advance)

Frozen held-out total 90,411,667 B. Kill ≤ **18,082 B** net
saving; advance ≥ **45,206 B** net saving. Arithmetic verified:
0.02% × 90,411,667 = 18,082.3334, so an integer saving ≤18,082 B
is at/below the 0.02% kill line; 0.05% × 90,411,667 =
45,205.8335, so ≥45,206 B is the first integer at/above the
0.05% advance line (checker-asserted). Between the lines:
undecided, no integration, no re-tuning under this
preregistration.

Scale check (arithmetic, not a measurement): advance needs
45,206 B = 361,648 net bits; kill line 18,082 B = 144,656 bits.
At a mean saving of 0.005 bits per offered sample that is
72,329,600 offered samples for advance and 28,931,200 for the
kill line; at 0.001 bits/sample, 361,648,000 and 144,656,000
(checker-asserted). The true per-sample saving is unknown and
certainly heterogeneous: it is bounded by the mutual
information between residue bucket and the low-plane bits,
which vanishes as residual scale grows past a few LSB.

**Modal outcome: kill** — net saving at or below 18,082 B.
Reasoning against itself: much of the held-out total is loud
and/or 24-bit material whose residual scale dwarfs 0.5 LSB;
cascade weight adaptation already absorbs part of any rounding
bias into the weights themselves (the adaption error signal
contains δ, so weights drift to compensate its mean); incumbent
prev-magnitude/local-max contexts may proxy part of the effect;
and θ must be learned online per leaf from zero, paying
adaptation regret on every leaf before it can pay back. For it:
δ is an exact, decoder-free signal with a proven ±0.5 LSB
conditional-mean effect on every offered sample — unlike the
H83–H104 modelling lanes the waste is not conjectured, only its
surviving magnitude after adaptation and proxying is in doubt —
exact admission caps downside at 1 bit per offered leaf, and
quiet 16-bit passages are exactly where incumbent residuals are
smallest and every fraction of a bit is contested. **P(advance
≥45,206 B) ≈ 7%.** Advance needs the surviving effect to
average roughly 0.005 bits/offered-sample at corpus scale,
including loud/24-bit material where the mechanism is
negligible; that requires the quiet/small-residual fraction to
carry an effect several times larger, which is possible but not
the modal expectation. (P(undecided) ≈ 18%, P(kill) ≈ 75% by
complement — stated so the modal claim is falsifiable in
calibration, not as measurements.)

## 4. Risks / confounds / falsification (pre-declared)

(a) Residual scale too large on most offered bytes → θ learns
≈0, net ≈ −1 bit per offered leaf (kill). (b) Cascade adaptation
and/or incumbent contexts already absorb/proxy δ → bucket
occupancy healthy, final |θ| small, saving ≈0 (kill); the
bucket-occupancy and |θ| reporting in §2 distinguishes (a) from
(b). (c) Scan-order artefact: the fused pass itself (incl. the
`next_sig` deviation) changes size independent of θ — the §2
scan-only control exists precisely to expose this; a variant win
matched by the control is not evidence for H106. (d) Offered
set small because most e8 leaves lack a cascade stage or fail
the §1.1 recomputability scope → vacuous/near-vacuous lane
(kill by construction, reported). (e) Wins concentrated in a
few quiet tracks, not generalising — per-track reporting
exposes this; advance still requires the total. (f)
Implementation risk is accumulator recomputation symmetry
(SIMD vs scalar paths, clamp/saturation paths, sign-sign stage
variants): the residue must be taken from the exact accumulator
the incumbent rounding consumed, on every path, or encoder and
decoder buckets diverge silently — mitigated by synthetic
vectors before any real-data stage and by SHA-256
verify-by-readback; never by tuning on held-out. (g) Confound:
any future E8/H15/H105 implementation would change the
predictor or sign-pass baseline; H106's effect is defined
against the incumbent at measurement time, and stacking order
must be declared before measuring if any of those ever exist.

**What would falsify the hypothesis:** a gated exact run in
which bucket occupancy is broad and final |θ| values are
materially non-zero (the model finds the signal) yet net saving
is ≤18,082 B, or in which the scan-only control total matches
the variant total — either proves the rounding-residue waste
does not survive incumbent adaptation/proxying (or was never
the cause) at corpus scale. Conversely, near-zero |θ| with
kill-level saving falsifies only the surviving-magnitude
premise, not the existence of δ, and the honest report must say
which. **Revisit conditions:** only under a new preregistration
(H107+) if (i) a future incumbent change removes cascade
adaptation's absorption of δ, (ii) corpus composition shifts
materially toward small-residual material, or (iii) the §2
diagnostics show large |θ| with kill-level bytes, pointing at
the frozen bucket/rate choices — never by re-tuning this
design on held-out data.

## 5. Status

Preregistration only. NOT run, no gain claimed, nothing landed.
Next step, if ever authorised post-form-2: implement behind the
selector exactly as §1–§2 and take the single gated measurement.
