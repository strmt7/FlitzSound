# Wave311 Track2 — H105 preregistration: rail-distance bounded-support forced-sign elision in a fused sign/reconstruction pass, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave311/track2/`). Repo
read-only at HEAD `bf0b415`, freeze F2, nothing
landed/committed/modified, no compile/encode/training/downloads,
**NOT run, no gain claimed**. Standing: frozen held-out 33/33 e8
total **90,411,667 B**, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG-max, NOT SOTA. Checker: `check.py` (stdlib);
its vectors are synthetic arithmetic/logic checks only, labelled
synthetic, **not evidence** of any compression effect. Real
licence-verified data only at any future stage; no synthetic
audio. Execution gated behind form-2 / explicit authorisation, as
H35–H104.

## 0. Distinctness (verified, not assumed)

Prior titles inventoried by grep over
`~/workspace/flitzsound-work/wave*/track2/REPORT.md` plus the
track2 `PREREG.md`/`H*.md`/`DESIGN.md`/`README.md` title lines
(H1–H104: side-info, IRLS LPC, tail truncation, lag-windowed LPC,
nonlinear taps, time-reversed leaf, predictor-trajectory sign
pass H15, cold-start priors, nibble lane, transmitted menus
H18–H22, max-plane elision H23, cross-band correction, two-phase
scan, decorrelation trajectory, zero-run, warped/median/ARMA/
Hilbert/LFO/fractional-difference/morphological predictors, BWT,
GARCH and the long trailing-statistic context run H36–H89,
plateau/geometric pulls, mirrored scan, backward Rice,
residual-delta, lag-2 context, joint two-bit symbol, cross-plane
seeding, dual-timescale ICM, affine-logit recalibration, IDBD,
Laplace shrinkage, Hedge reweighting, adaptation freeze, Walsh
block transform H104). No H1–H104 title describes exploiting the
finite PCM sample range to make a coded bit deterministic.

Zero-hit distinctness greps (re-run inside `check.py` over prior
`wave*/track2/REPORT.md`, waves ≤310, so this file cannot rot
the check): each of "rail-distance", "distance-to-rail",
"bounded-support", "forced sign", "sign elision",
"impossible sign", "clipping rail", "near-rail", "dBFS",
"truncated residual" returns **zero files** (also zero across
all prior track2–track6 `*.md` when checked by hand this wave).
Disclosed near neighbours, not hidden: H15 (wave220) fused
sign pass conditioned probabilistically on predictor trajectory
`pred[t] − x[t−1]` — H105 reuses only the structural opening
(sign plane last, predictor known in a fused pass) and codes
*nothing* for a subset of signs whose value is forced by the
sample-range bound, a deterministic support constraint H15 never
states; H23 per-group max-plane elision and H62 low-plane bypass
elide planes by magnitude structure, not per-sample sign by
range feasibility; H86 quantization-grid snapping and H90
held-level plateau concern predictor values, not coded-bit
feasibility; H11 arithmetic tail truncation is payload-level.
`H105` occurs in prior REPORTs only as a successor placeholder
inside H104's preregistration (checker-asserted, wave310/track2).

## 1. Mechanism (frozen; no tuning after seeing held-out data)

Observation (verified in repo at `bf0b415`, read-only):
`encode_residuals_bitplane` (`core/src/codec.cpp:701`) zigzag-codes
residuals (`z = 2r` for `r ≥ 0`, `z = −2r−1` for `r < 0`) and
codes planes plane-major, descending, so plane 0 — the sign bit —
is coded last; after planes ≥1 the decoder knows `m = z>>1` per
sample and the sign bit only distinguishes `r = m` from
`r = −(m+1)`. The entropy stack never sees the predictor or the
signal range, so it spends range-coder bits pricing sign bits
that are in fact already determined: a reconstructed PCM sample
must lie in `[lo, hi]` for its bit depth
(`lo = −2^(b−1)`, `hi = 2^(b−1)−1`). Whenever exactly one of the
two sign candidates reconstructs to a sample inside `[lo, hi]`,
the other candidate is impossible and the sign bit carries zero
information. Peak-normalised / loud mastered material puts the
predictor near a rail often, and LPC overshoot past the rail
makes the inward sign the only feasible one whenever the
residual magnitude exceeds the predictor's distance-to-rail.

1.1 Offered leaves: incumbent bitplane-method leaves only (not
Rice / arithmetic / mode-3 leaves; those are successor lanes),
and only leaves where, in a fused sample-major sign pass, the
decoder can evaluate both candidate reconstructions from its
state at sample `t`: it knows `x[<t]`, hence `pred[t]` and the
cascade state, knows `m[t]` from planes ≥1, and can run the
inverse-cascade step for each candidate `r ∈ {m, −(m+1)}` to get
candidate samples `x⁺[t]`, `x⁻[t]` (the fused-pass structure
H15 already established as decoder-feasible). Leaves where a
candidate sample is not computable from decoder state at `t`
(e.g. a decorrelation step needing the other channel's
not-yet-reconstructed sample) are not offered and pay nothing.
The future run must inventory offered vs non-offered leaves and
report both counts; a vacuous offered set is a kill by
construction, reported as such, not silently dropped.

1.2 Selector: 1 bit per offered leaf, charged exactly.
0 = incumbent leaf payload unchanged; 1 = variant (§1.3).
Ties resolve to 0. Admission is by exact total coded size
including the selector bit (§2), so the lane can lose at most
1 bit per offered leaf.

1.3 Variant coding: planes `max_plane … 1` coded exactly as
incumbent (contexts, mixer, correction/local-max, adaptation
unchanged). Plane 0 is coded in the fused sample-major pass:
for `t = 0…n−1`, compute `x⁺[t]`, `x⁻[t]` as in §1.1.
- If exactly one candidate lies in `[lo, hi]`, the sign bit is
  **elided**: nothing is range-coded for it; the decoder derives
  it. The bitplane model is still updated with the derived bit
  (frozen choice, so model trajectory stays closest to
  incumbent; skipping the update is a successor lane).
- If both candidates lie in `[lo, hi]`, the sign bit is coded
  with the unmodified incumbent plane-0 context/model machinery.
- If neither candidate lies in `[lo, hi]`, the scope assumption
  of §1.1 is false for that leaf: the run is void, the leaf is
  reported, and no number from that run is claimed. (For a valid
  stream under correct scope this cannot occur, since the true
  sample is in range by construction.)
Reconstruction proceeds in the same loop (`x[t]` from the
resolved candidate), exactly as H15's fused pass.

1.4 No other knobs: no probability model, no threshold, no
trained table, no side information beyond the 1 selector bit;
the predicate is exact integer range membership. Variants —
applying the bound to magnitude planes (needs a different scan),
mode-3/Rice leaves, probabilistic rail-distance contexts for
non-forced signs (H15-adjacent), skipping model update on
elided bits, joint two-channel candidate evaluation — are
successor lanes (H106+), not post-hoc tweaks.

1.5 Cost if ever landed: O(1) integer compares plus one extra
inverse-cascade evaluation per sample on admitted leaves,
0 MACs/sample beyond incumbent predictor/cascade work, no
tables or trained weights, no cross-leaf state; frame
independence and seeking preserved. New entropy mode value
must-understand (old decoders refuse), checkpoint manifest must
bind the trial flag — both to be verified at implementation
time, not assumed here.

## 2. Exact measurement protocol (future, gated; not run here)

- Corpus: frozen held-out 33 excerpts, incumbent e8
  configuration, identical predictor/segmentation; only §1
  differs. No parameter exists to tune, and none may be
  introduced after seeing held-out data.
- Per offered leaf, encoder codes both selector values and
  admits the minimum **exact total coded size including the
  1 selector bit**; no proxy/partial-plane admission.
  Non-offered leaves pay nothing and are unchanged.
- Lane effect = Σ over offered leaves (admitted size −
  incumbent size), selector charged, in bytes on the whole
  held-out total; per-track deltas reported, not hidden in the
  total. Also reported: offered/non-offered leaf counts,
  elided-sign count per track, and admitted-leaf count, so the
  mechanism's frequency is visible separately from its payoff.
- Bit-exactness: every encode verified by decode-and-compare
  against canonical PCM (SHA-256), as incumbent; any mismatch,
  or any neither-candidate-in-range event (§1.3), voids the run.
  Predicate round-trip unit-checked on synthetic integer vectors
  only (checker, labelled synthetic).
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
45,206 B = 361,648 net bits. If an elided sign saves on average
0.5 bit against the incumbent context price, that is ≈723,296
elided signs; the kill line at the same rate is ≈289,312
elided signs (checker-asserted). The true average saving per
elided sign is unknown — incumbent contexts may already price
many near-rail signs cheaply from magnitude/neighbour cues,
which would raise the required count; it cannot exceed ~1 bit
per elided sign by much, which bounds the count from below at
≈361,648.

**Modal outcome: kill** — net saving at or below 18,082 B.
Reasoning against itself: the forced condition needs the
predictor within one residual magnitude of a rail *and* the
actual sample falling inward by that magnitude; quiet,
dynamic, or 24-bit material with headroom rarely satisfies it,
and part of the held-out set is exactly that. Incumbent sign
contexts also already capture some of this indirectly (large
magnitude after a peak implies inward sign), so the marginal
saving per elided sign may be well under 0.5 bit. For it: unlike
the H83–H104 modelling lanes, every elided sign is a guaranteed
non-negative saving — the waste being removed is provably real
wherever the predicate fires, exact admission caps downside at
1 bit per offered leaf, and loud peak-normalised tracks (a real
fraction of any music corpus) fire the predicate at every
overshooting peak. The uncertainty is frequency × marginal
price, not existence. **P(advance ≥45,206 B) ≈ 5%.** Advance
needs the predicate to fire on the order of a million signs at
a healthy marginal price across the whole 33-track total,
including its quiet material; that is possible only if
near-rail overshoot is far more common in this corpus than the
modal expectation.

## 4. Risks / confounds / falsification (pre-declared)

(a) Predicate too rare → variant admitted on few leaves, net
≈ −1 bit per offered leaf (kill). (b) Incumbent contexts already
price forced signs near their true (zero) entropy via magnitude
cues → elision saves ≈0 per sign (kill); the elided-sign count
vs byte delta reporting in §2 distinguishes (a) from (b).
(c) Offered set small because most e8 leaves fail the §1.1
candidate-computability scope (cascade/decorrelation structure)
→ vacuous or near-vacuous lane (kill by construction, reported).
(d) Wins concentrated in a few loud tracks, not generalising —
per-track reporting exposes this; advance still requires the
total. (e) Implementation risk is the fused-pass candidate
evaluation (inverse-cascade for both signs, model-update
symmetry on elided bits) — mitigated by synthetic predicate
vectors before any real-data stage and by the void-on-
neither-candidate rule; never by tuning on held-out.
(f) Confound: any future H15 implementation would change the
sign-pass baseline; H105's effect is defined against the
incumbent at measurement time, and stacking order must be
declared before measuring if both ever exist.

**What would falsify the hypothesis:** a gated exact run in
which the elided-sign count is large (≥723,296, the advance-
scale count at 0.5 bit/sign) yet net saving is ≤18,082 B —
that would prove the incumbent already prices these signs at
≈0 marginal bits and the bounded-support waste does not exist
in practice. Conversely a small elided count with kill-level
saving falsifies only the frequency premise for this corpus,
not the mechanism, and the honest report must say which.

## 5. Status

Preregistration only. NOT run, no gain claimed, nothing landed.
Next step, if ever authorised post-form-2: implement behind the
selector exactly as §1–§2 and take the single gated measurement.
