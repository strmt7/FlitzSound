# Wave268 Track2 — H63 preregistration: leaf-local linear prediction-gain ramp lane

Scratch only (`~/workspace/flitzsound-work/wave268/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 total **90,411,667 B**
(−5.36% vs FLAC-8, +1.15% vs OptimFROG max, NOT SOTA). **No gain
claimed; nothing measured on real audio; NOT run.** Written before
any H63 measurement. Checker: `checker.py` (stdlib) verifies the
gate arithmetic, required sections, absence of gain-claim language,
and the bounded duplication greps; run it for the PASS count.

Family: **time-varying multiplicative scaling of the predictor
output within a leaf** — the incumbent integer prediction `P_i` is
scaled by a gain `alpha_i` that ramps linearly across the leaf,
`alpha_i = 1 + s * (i/(N-1) - 1/2)`, with slope `s` chosen per leaf
from a frozen 8-value menu and transmitted in 3 bits. Predictor
coefficients, residuals' entropy coder, contexts, mixer, ISSE,
correction/local-max tables, scan order and arithmetic coder are
incumbent; only the prediction each residual is taken against
changes, and only inside an admitted leaf. No model is learned or
trained, no table is fitted, nothing crosses a leaf, track, or pool
boundary.

## 0. Duplication / distinctness check

Verified this track: supervision.log tail and recent
`wave*/track2/README.md` titles inventoried — H55 wave260, H56
wave261, H57 wave262, H58 wave263, H59 wave264, H60 wave265, H61
wave266, H62 wave267 (low-plane raw-bit bypass), so the next number
is **H63**. Prior titles H1–H62 as consolidated in wave267 track2 §0
(H1 side-info predictive, H2 mixture-of-experts, H3 backward-adaptive
LPC, H4 sparse long-lag, H5 state inheritance, H6 residual
conditioning, H7 monotone warp, H8 inter-channel delay, H9 exact
patterns killed, H10 IRLS LPC, H11 tail truncation killed, H12
lag-windowed LPC killed, H13 nonlinear sign/envelope taps, H14
time-reversed, H15 fused sign, H16 population priors, H17 nibble
symbol, H18 mixer-weight menu, H19 residual intercept, H20 cascade
stage-order, H21 adaptation-rate menu, H22 context-granularity menu,
H23 max-plane elision, H24 harmonic correction, H25 two-phase scan,
H26 decorrelation trajectory k(t), H27 zero-run token, H28
frequency-warped LPC, H29 median-clamped LPC, H30 pole-zero ARMA,
H31 Hilbert quadrature, H32 LFO delay, H33 fractional-difference,
H34 morphological envelope, H35 Burrows–Wheeler, H36 GARCH context,
H37 distance-transform context, H38 set-partitioning tree, H39
changepoint-age context, H40 top-share context, H41 mass-asymmetry
context, H42 magnitude-tier context, H43 leaf-position context, H44
previous-bit context, H45 next-sample mirror, H46 model-surprise
context, H47 visit-gap context, H48 parent-bit context, H49
excess-over-max context, H50 Gray-coded bitplane, H51 temperature
recalibration, H52 streak-length context, H53 prediction-bias
cancellation, H54 entropy-state reset, H55 sign-pair deferral, H56
delay-embedding predictor, H57 coset-syndrome binning, H58
signed-digit representation, H59 sorted-residual gap + permutation,
H60 modular wrap-around, H61 parent-marginal partial pooling, H62
low-plane raw-bit bypass). Greps this track over prior
`wave*/track*/README.md` + repo `docs/*.md`: "gain ramp", "gain
trajectory", "time-varying gain", "prediction gain" and "alpha(t"
all have **zero hits**; "H63" has zero hits in prior scratch
(checker-asserted, bounded to waves ≤267 so this file and later
waves cannot rot it).

| Neighbour | Why H63 is not it |
|---|---|
| Incumbent coefficient coordinate descent (CODEC.md: entropy-aware, quantized coefficients, shift neighbours) | Searches *static* coefficient vectors; any static gain is one point in that space and is largely reachable axis-by-axis. H63's gain varies with sample position inside the leaf, which no static coefficient vector expresses. The diagonal-move weakness of coordinate descent is disclosed as calibration (§5), not claimed as the mechanism |
| H19 residual intercept / H53 prediction-bias cancellation | Additive correction to the prediction (constant, resp. online error-feedback). H63 is multiplicative and position-scheduled: it scales with `P_i` itself and is fixed before the leaf is coded, with no feedback from decoded residuals |
| H26 decorrelation trajectory k(t) | Time-varying *stereo* decorrelation coefficient between channels. H63 scales a single channel's own predictor output; channels, mid/side transform and k are untouched |
| H7 monotone warp / H13 nonlinear taps | Static nonlinear function of the prediction / extra nonlinear predictor inputs. H63 is linear in `P_i` at each position; the only new input is the sample index, which the decoder already knows |
| H43 leaf-position context | Uses position as an entropy-coder context key to price incumbent residuals. H63 changes the residuals themselves and adds no context |
| H3 backward-adaptive LPC / H21 adaptation-rate menu | Adapt coefficients or estimator rates from decoded history. H63 adapts nothing: slope is encoder-chosen, transmitted, and constant-rate across the leaf |
| H54 entropy-state reset / H39 changepoint-age context | Concern entropy-coder state / time since a changepoint. H63 leaves coder state and contexts incumbent |
| Detrending (repo docs mentions) | Subtracting a fitted linear trend from the *signal*. H63 subtracts nothing from the signal; it rescales the *prediction*, so a silent leaf (P_i = 0) is provably unchanged |

## 1. Hypothesis / observation

Observation: leaf predictor coefficients are fitted (OLS, then
quantized, then coordinate-descent refined) against the whole leaf,
so the fit is a compromise across whatever nonstationarity the leaf
contains — level drift, spectral drift, attack/decay envelopes. If
the locally optimal prediction scale drifts across the leaf (early
samples over-predicted, late samples under-predicted, or the
reverse), a static coefficient vector cannot express the correction,
but a one-parameter linear gain ramp can, at a transmitted cost of
3 bits per admitted leaf. Hypothesis: on a non-trivial share of
leaves, the exact coded size under the best menu slope is smaller
than incumbent by more than the side-info charge, and the aggregate
net saving `S` on the frozen held-out 33 clears the §4 advance gate.
The null is equally explicit: coordinate descent plus short leaves
may already leave no exploitable drift, in which case exact-size
admission rejects the ramp almost everywhere and `S` lands at or
below the kill gate. Both outcomes are decided by §4 only.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Offered set and slope menu

Offered on every leaf whose incumbent candidate produces a scalar
integer prediction `P_i` per sample (in practice the method-3
mode-1 leaf set at the trial effort) with leaf length `N >= 64`
samples. Frozen slope menu (8 values, 3-bit index, no zero — zero
is the selector-off incumbent):

`s ∈ {−0.06, −0.04, −0.02, −0.01, +0.01, +0.02, +0.04, +0.06}`

### 2.2 Exact integer arithmetic (encoder and decoder identical)

For sample index `i` in `0..N−1`, gain in Q14:

`A_i = 16384 + round_half_away(s_q * (2i − (N−1)) / (2(N−1)))`

where `s_q = round(s * 16384)` from the frozen menu
({−983, −655, −328, −164, +164, +328, +655, +983}). Scaled
prediction and residual:

`pred_i = floor_div(A_i * P_i + 8192, 16384)`, `r_i = x_i − pred_i`

`floor_div` is mathematical floor division (not truncation), so
negative predictions round identically on both sides. Decoder
recomputes `A_i` from `i`, `N` and the transmitted index — no
per-sample side information. Selector off ⇒ incumbent leaf,
byte-identical (placebo identity, §6). Overflow: `|A_i| ≤ 17367`
and `P_i` is an incumbent prediction bounded by the stream's sample
range handling; the implementation must still assert the product
fits the incumbent 64-bit prediction path before any trial encode.

### 2.3 Controls (diagnostic only, never substituted for the gate)

(i) Static-gain control: same menu applied as constant
`alpha = 1 + s` (no ramp) — separates "drift" from "diagonal move
coordinate descent missed"; if the control matches H63, the drift
story is falsified even if `S` is positive. (ii) Reversed-ramp
control: slope sign flipped after selection — must not win; a win
indicates accounting error. (iii) Oracle-slope diagnostic: per-leaf
best slope by exact size with side info uncharged — an upper bound
on the pool, reported alongside, never gated on.

## 3. Exact-size admission and side-info charging

Per offered leaf, exact-size admission: candidate admitted only if
its exact coded size — **including 1 selector bit for every offered
leaf** (selected or not) plus **3 slope-index bits when selected**,
and any stream-flush/packing difference — is strictly smaller than
the incumbent exact leaf size; otherwise the incumbent leaf is coded
(selector bit still charged). No estimated sizes anywhere; the
encoder trials all 8 slopes exactly (encoder cost is not gated at
this phase, §5). Downside bounded by selector charge alone:
`S >= −offered_leaves/8` bytes (illustration only: 10,000 offered
leaves ⇒ 1,250 B selector cost before any win).

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B** (the e8 proxy).
Net saving `S` = 90,411,667 − H63 exact total on the same held-out
33, same excerpts, same effort settings. Arithmetic
checker-verified: 0.02% × 90,411,667 = 18,082.3334, floor
**18,082** (18,082 / 90,411,667 ≈ 0.0199996%); 0.05% × 90,411,667
= 45,205.8335, ceil **45,206** (45,206 / 90,411,667 ≈ 0.0500002%).

- **Kill:** `S <= 18,082 B` (≤ 0.02% of the proxy).
- **Advance:** `S >= 45,206 B` (≥ 0.05% of the proxy).
- Between: undecided; no re-tuning of the slope menu, offered set,
  ramp shape, or admission rule on held-out data, and no second
  held-out shot with altered parameters.

Ceiling sanity (illustration only, checker-verified arithmetic):
advance needs 45,206 B net. If 10,000 leaves are offered and half
admit, that is ≈ 9.04 B net per admitted leaf after side info; at
2,000 admitted leaves it is ≈ 22.6 B per admitted leaf. Whether
per-leaf drift is worth that much is exactly what §5 doubts.

## 5. Honest prior, failure modes, risks

Modal outcome: **kill / undecided**. P(advance) ≈ 3%. Prior range
for `S`: −4,521 B to +36,165 B (−0.005% to +0.04% of the proxy;
checker-verified arithmetic). For: the mechanism is exact,
one-sided (admission bounds downside to selector bits), expresses
something static coefficients provably cannot, transmits only 3
bits, and needs no training data or fitted table. Against /
failure modes: (a) leaves may already be short enough, and
coordinate descent thorough enough, that residual drift is
negligible — the dominant risk; (b) drift may be real but
nonlinear (attack transients, envelope curvature) so a linear ramp
captures little of it — frozen shape either way; (c) the menu grid
(±1% finest step) may straddle the useful slopes, and widening it
after seeing data is prohibited by §4; (d) leaves where drift is
largest (transients) may be exactly the leaves coded by
Rice/verbatim methods outside the offered set, shrinking the pool;
(e) encoder trials 8 extra exact encodes per offered leaf — an
encode-cost increase that must be reported with any result, though
speed is not the gated quantity at this phase; (f) interaction:
orthogonal to entropy-coder lanes H44–H62 (residuals change, coder
does not) and to H19/H53 (additive vs multiplicative — composing
would need its own preregistration); if any predictor lane lands
first, H63 must be re-registered against that incumbent. No
pool/component resurrection.

Confounds, named in advance: (1) effort/settings drift between the
e8 proxy total and the trial encode would contaminate `S` — the
trial must re-encode the incumbent arm in the same run and report
both totals, with `S` computed against the same-run incumbent and
the proxy gates applied to that `S`; (2) selector-bit packing
differences masquerading as mechanism effect — bounded by §3
accounting and the reversed-ramp control; (3) slope selection
overfitting per leaf is real but is exactly what exact-size
admission charges for — it cannot inflate `S`, only waste encoder
time; (4) excerpt selection: the frozen held-out 33 only, no
substitution of easier material.

Decode-cost note: one extra 64-bit multiply-add and shift per
sample in admitted leaves (`A_i * P_i`), plus computing `A_i` —
incrementally, `A_i` changes by a near-constant step, but the
frozen form is the closed-form §2.2 expression; an incremental
form is admissible only if proven bit-identical. No extra memory,
no extra state across leaves, seek/frame independence preserved.
This is small next to the incumbent predictor MACs and bitplane
context work, but it is not zero and must be measured on real
hardware before any shipping claim — no decode-speed claim is made
here.

## 6. Gated execution plan / status

Preregistered only. **No gain claimed. NOT run.** No repo edit, no
encode, no build, no measurement on real audio this track.
Execution is gated: form-2 freeze F (`ed230ad`) is in force and
pin-fill is withheld on the RAM floor, so H63 runs only
post-form-2 / as the coordinator orders, behind the H13–H62 queue
and any Greg gates then in force. When ungated: (1) implement §2
exactly in a scratch patch, unit-test selector-off byte-identity,
§2.2 rounding on negative predictions, `N = 64` boundary, and
round-trip on synthetic leaves (labelled synthetic, not evidence);
(2) falsifier encodes the frozen held-out 33 (20 s excerpts, real
audio) at e8-equivalent settings, incumbent arm and H63 arm in the
same run, exact-size admission, verify-by-readback on every encode;
(3) report `S` against §4 gates plus offered/admitted leaf counts,
slope-index histogram, controls §2.3, and encoder wall-time ratio,
alongside — never substituted. Kill/advance decided solely by §4;
undecided means stop, not re-tune.
