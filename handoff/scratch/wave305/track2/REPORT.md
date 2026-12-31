# Wave305 Track2 — H99 preregistration: online per-bucket affine logit recalibration after correction/local-max, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave305/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2; pre-existing untracked `inherit-form2-ed230ad` left
untouched); nothing landed, **NOT run**, no gain claimed. Execution
is gated behind form-2 / explicit authorisation, exactly as for
H35–H98. Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on real
audio; preregistration only.** Checker: `check.py` (stdlib); its
synthetic vectors are arithmetic/fixed-point checks only, labelled
synthetic, and are **not evidence** of any compression effect. Real
data only at any future stage; no synthetic audio (§5).

## 0. Numbering and distinctness check (verified, not assumed)

Prior titles were inventoried from the preregistration documents
themselves (`wave*/track*/*.md`, waves ≤304): H1–H14 via the
consolidated registries chained in later preregistrations, H15–H91
from their own titles (waves 220–297), and directly read for the
nearest neighbours:

- wave301/track3 = **H95** lag-2 neighbour partial-magnitude context split
- wave302/track3 = **H96** adjacent-pair joint two-bit symbol / odds-ratio coupling
- wave303/track3 = **H97** cross-plane adaptation-state seeding (vertical ICM count inheritance)
- wave304/track3 = **H98** dual-timescale ICM count-state mixing (fast shadow counts, geometric-mean blend)

`H99` occurs in prior waves **only** as a successor placeholder
inside H98's preregistration ("a successor lane (H99+)", "Any of
those is a successor lane (H99+)") — no H99 lane, mechanism, or
measurement exists. Therefore this lane is **H99**. `check.py`
re-asserts the H95–H98 titles, the H99-placeholder-only status, and
the keyword absences in §7 by grep over waves ≤304 (bounded so this
document cannot rot the check).

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (method 3, modes 1/2;
`core/src/codec.cpp` at `bf0b415`, `BitplaneModel`), the final coded
probability is produced by ICM/ctx2/ISSE/cross mixing, an online
affine logit stage (`iw0/iw1`, keyed by `state_id`, updated by
gradient descent at lr 0.005), then two **frozen learned** stages:
the correction table and the local-max table, both int8 logit deltas
keyed by `[p>>10][bucket][self_sig]` (local-max additionally by
`lm_bucket`). Nothing after those frozen tables can correct any
residual miscalibration they leave on a particular leaf — their
deltas are quantised to int8 steps, fitted on training data, and
keyed without any within-leaf adaptation. H99 adds, per plane bucket
(24 buckets), an **online affine logit recalibration** applied to
the final probability *after* correction/local-max:
`p_out = sigmoid(A_bucket · logit(p_inc) + B_bucket)`, with
`A`/`B` cold-started at identity (1, 0) every leaf and updated by
frozen-rate gradient descent on each already-decoded bit in that
bucket (§2). No parameter is transmitted; `A`/`B` are pure functions
of already-decoded bits, so the decoder derives them exactly. The
arm is exact-admitted per leaf against the full incumbent portfolio
with a charged 1-bit selector. Why it might help at all: if the
frozen tables systematically over- or under-sharpen, or bias, the
final probability within a bucket on a given leaf (different genre,
level, or residual regime from the training fit), a two-parameter
per-bucket online correction is the cheapest possible fix, and exact
admission rejects leaves where it does not pay. Honest
counterweight, stated plainly: the incumbent already contains an
online affine logit stage (`iw0/iw1`) — H99 is a *second* such stage,
differing in placement (after the frozen tables, so it can correct
them; `iw0/iw1` cannot), keying (plane bucket, not `state_id`), and
cold start (identity every leaf). It may equally be redundant:
if the frozen tables plus `iw0/iw1` already leave the final
probability calibrated per bucket, H99 learns noise and admission
rejects it at selector cost. §6 prices that; the rotated-bucket
placebo (§5.2b) separates genuine per-bucket recalibration from
generic probability reshaping.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H99; any change is a successor lane (H100+), not a re-roll:

1. **Scope / selector.** Offered leaves = leaves whose incumbent
   exact-trial portfolio includes the enhanced bitplane modes 1/2
   (i.e. `allow_arith` and ≥ 256 residuals in `write_residuals`, the
   same scope as H96–H98). The selector is 1 bit in the method-3
   header, present iff the emitted leaf is method 3 mode 1 or 2,
   charged in exact coded size in both arms and in both §5 totals
   whenever a mode-1/2 leaf is emitted, including on leaves where
   the recalibration arm is rejected and the incumbent enhanced arm
   is emitted instead. Selector `0` = incumbent coding, bit-identical
   to today apart from the selector bit itself. Selector `1` =
   recalibration as below. Leaves emitted as Rice, partitioned Rice,
   arithmetic, plain bitplane (mode 0), or mode-3 bundle/mlp48 carry
   no selector and are byte-identical to today; the recalibration arm
   must beat all of them with its selector charged to be emitted.
2. **State (complete list).** Per bucket `b ∈ [0, 24)`:
   `A_q16[b]` (int32, Q16 slope, cold start 65536 = 1.0) and
   `B_q12[b]` (int32, Q12 intercept, cold start 0), reset at every
   leaf start. Nothing else is added; no state crosses a leaf,
   frame, track, or pool boundary.
3. **Transform (exact integer formula).** Let `p_inc ∈ [1, 32767]`
   be the incumbent final Q15 probability (after correction and
   local-max odds scaling, exactly as returned today) and
   `x = kLogitQ12[p_inc]` (the incumbent Q12 logit table).
   If `A_q16[b] == 65536` and `B_q12[b] == 0`, then
   `p_out = p_inc` exactly (identity shortcut: the cold-start arm
   must not pay logit/sigmoid table round-trip quantisation).
   Otherwise
   `y_q12 = clamp((A_q16[b] * x >> 16) + B_q12[b], -32768, 32768)`
   (int64 intermediate, arithmetic shift) and
   `p_out = clamp(kSigmoidQ15[(y_q12 >> 4) + 2048], 1, 32767)`,
   reusing the incumbent Q15 sigmoid table and index convention.
   `p_out` is the probability handed to the arithmetic coder.
4. **Update (exact, after the bit is coded/decoded).** With coded
   bit `bit ∈ {0,1}` in bucket `b`:
   `err_q12 = (p_out >> 3) - (bit ? 4096 : 0)` (Q12 probability
   error, incumbent convention);
   `B_q12[b] -= err_q12 / 200` and
   `A_q16[b] -= err_q12 * x / 51200`
   (int64 intermediates, C++ truncating division; this is gradient
   descent on log-loss at frozen lr 0.005 = 1/200 for both
   parameters, the same rate as the incumbent `iw0/iw1` stage);
   then clamp `A_q16[b] ∈ [32768, 131072]` (slope 0.5–2.0) and
   `B_q12[b] ∈ [-4096, 4096]` (intercept ±1.0 logit). Updates happen
   on exactly the bits coded in the recalibration arm, in coding
   order, bucket of the current bit only. **All incumbent updates
   are unchanged and use incumbent quantities** (`pend_p`, `pend_ix`,
   count states, ISSE/cross states evolve exactly as today, driven
   by `p_inc`-side values, never by `p_out`), so the recalibration
   layer cannot perturb the incumbent model trajectory — it only
   reprices the final probability.
5. **Inverse / determinism.** Decoding mirrors encoding step for
   step: `A`/`B` are deterministic functions of already-decoded bits
   under the identical bucket keying and update order, so the
   decoder derives identical `p_out` at every bit with no
   transmitted parameter beyond the selector. Bit-exactness is
   verified by the existing per-frame CRC-32C and whole-file SHA-256
   of canonical PCM on every encode, as today.
6. **Admission.** Encoder computes exact total coded bytes for the
   incumbent portfolio (selector charged on mode-1/2 arms as in
   §2.1) and for the recalibration arm (payload + selector,
   including flush/padding exactly as the format charges them), and
   emits the smaller. Ties resolve to the incumbent (selector `0`
   if a mode-1/2 leaf is emitted), frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per emitted mode-1/2 leaf, exact coded size, inside admission and both §5 totals, including recalibration-rejecting mode-1/2 leaves |
| Transmitted parameters | **None.** Learning rate (0.005), clamps, keying and transform are frozen format constants; `A`/`B` are decoder-derived online state, never transmitted |
| Miscalibration / noise cost | If `A`/`B` chase sampling noise, or the final probability was already calibrated, the full cost is inside exact on-size; per-leaf admission rejects such leaves at the price of the selector bit. The rotated-bucket placebo (§5.2b) isolates per-bucket recalibration from generic reshaping |
| Range / overflow | `A_q16 ∈ [32768, 131072]`, `B_q12 ∈ [-4096, 4096]` by clamping after every update; `y_q12` clamped before table indexing; `p_out ∈ [1, 32767]`. Implementation must assert these bounds, not assume them |
| Encoder compute | One extra entropy pass per offered leaf (recalibration trial); per bit one table lookup pair, two multiplies, two truncating divisions. Not a bit cost; stated for honesty |
| Decoder compute/state | 48 int32 state words (192 B); per bit the same transform+update; 0 extra MACs/sample beyond the incumbent stack in the multiply-accumulate sense (two scalar multiplies per coded bit). Hardware timing still needed before any ship decision (out of scope for the compression gate) |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count, emitted mode-1/2 leaf count and byte mass as a
  fraction `f` of the measured total (bounds the maximum reachable
  saving; advance requires a saving rate of 0.05%/`f` on offered
  mass), split by mode 1 vs mode 2.
- Admission rate (leaves and bytes), and saving concentration
  (top-1% of admitted leaves' share of total saving).
- Saving and admission by bucket band and by within-leaf position
  quartile. The mechanism predicts saving grows within a leaf as
  `A`/`B` converge from identity and concentrates in buckets whose
  final `|A−1|` or `|B|` departs materially from identity; saving
  uncorrelated with learned-parameter departure, or present from the
  first quartile at full strength, falsifies the stated mechanism
  even if the total is positive, and must be reported as such.
- Final `A`/`B` distribution per bucket (median, IQR), mean
  `|y_q12 − x|` (how much repricing actually happens), selector
  overhead total (bits), and the rotated-bucket placebo's net size.

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B) —
the same basis as H92–H98, verified against their preregistrations.
Arithmetic re-verified this wave:
0.02% × 90411667 = 18082.3334 and 0.05% × 90411667 = 45205.8335.
Kill ≤ **18,082 B** = floor(0.02% × 90411667) = floor(18082.3334).
Advance ≥ **45,206 B** = ceil(0.05% × 90411667) = ceil(45205.8335).
Between kill and advance is neither: report and stop, no re-roll.

1. **Stage A (validation-87 only, post-form-2, only when
   authorised).** Implement in scratch; verify bit-exact round-trip
   (CRC + SHA-256) and the frozen-state identity check (§5.2c)
   before any size is read. Real data only; no synthetic audio.
   Measure exact bytes, selector charged; report §4 diagnostics.
   Proceed to Stage B only if exact net saving rate on
   validation-87 is ≥ 0.02% of the validation-87 incumbent total.
   Below that, H99 is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged incumbent control — selector `0` forced;
   must measure as pure selector overhead on mode-1/2 leaves
   (validates charging);
   (b) rotated-bucket placebo control — identical scope, selector,
   transform, update and charging, but the `A`/`B` applied to a bit
   in bucket `b` are read from bucket `(b + 12) % 24`; updates still
   go to the true bucket. Learned-parameter magnitudes and
   reshaping shape are preserved; only the correspondence between
   a bucket's recalibration and its own bits is destroyed. If the
   placebo saves comparably to H99, the effect is generic
   probability reshaping, not per-bucket recalibration, and H99's
   mechanism claim is falsified regardless of the headline number;
   (c) frozen-state identity check (pre-measurement unit check, not
   a size arm): with updates disabled (`A`/`B` pinned at identity),
   the recalibration arm must reproduce the incumbent payload
   bit-for-bit apart from the selector bit, on every offered leaf.
   Failure invalidates the implementation, not the lane, and must
   be fixed before any size is read.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism and settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H99 as registered is not to be re-rolled: no learning-rate
   variant (0.001, 0.01, 0.02), no keying variant (per
   `state_id`, per `[bucket][self_sig]`, global single pair), no
   slope-only/intercept-only variant, no placement variant (before
   correction tables), no clamp variant, no scope change after
   seeing Stage A/B numbers. Any of those is a successor lane
   (H100+) with its own preregistration. If any of H92–H98 lands
   first, H99 must be re-baselined against the new incumbent before
   measurement; savings are never summed across lanes without a
   joint preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **3%**;
P(between kill and advance) ≈ 15%; P(kill ≤ 18082B) ≈ 82%.
Reasoning: the frozen correction/local-max tables are int8-quantised
and training-fitted, so *some* per-bucket residual miscalibration on
unseen material is plausible, the correction is two parameters per
bucket with exact per-leaf admission capping the downside at the
selector bit — that is the 3%. Against it: the incumbent stack is
already heavily calibrated (ICM counts, ISSE, online `iw0/iw1`
affine stage, two learned tables), so the final probability is
likely close to calibrated per bucket already; `A`/`B` start at
identity every leaf and must converge within one leaf at lr 0.005,
so short leaves and rare buckets barely move; two online stages in
series can interact (the second chasing the first's transients);
and the long H35–H98 sequence shows this stack's remaining headroom
per lane is small, with no entropy lane to date clearing the advance
gate on its own. No gain is claimed; nothing has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H99 is not them:

| Prior lane / direction | Difference |
|---|---|
| H98 dual-timescale ICM count-state mixing | H98 blends slow/fast ICM count probabilities *inside* the mixer, before ISSE/correction. H99 touches no count state and no mixer input; it reprices only the final probability after all incumbent stages |
| H97 cross-plane adaptation-state seeding | H97 initialises ICM counts across plane transitions. H99 seeds nothing, crosses no planes, and its state is two scalars per bucket, not count tables |
| H96 adjacent-pair joint two-bit symbol / odds-ratio coupling | H96 models a joint distribution of adjacent bits. H99 codes bits one at a time in incumbent order with a recalibrated marginal |
| H95 lag-2 neighbour partial-magnitude context split | H95 adds a context-key feature. H99 adds no key feature and no contexts; bucket is the incumbent plane bucket |
| H94 residual first-difference lane; H93 backward-adaptive Rice; H92 mirrored scan | Value transform / Rice leaves / scan order respectively. H99 transforms no value, never touches Rice leaves, keeps incumbent order, values and keys |
| H51 per-leaf temperature recalibration — **nearest registered neighbour** | H51 transmits a per-leaf choice of one frozen slope `alpha` from a 4-value menu (2-bit index charged), applies it uniformly to the whole leaf, has no intercept, and learns nothing online. H99 transmits nothing, has slope **and** intercept, keyed per bucket (24 pairs), learned online within the leaf from decoded bits at a frozen rate, cold-started at identity. No H51 setting can reproduce a per-bucket time-varying affine map, and no H99 trajectory is a transmitted constant. (H51's keyword greps in wave256 confirm "platt"/"isotonic" had no prior hits then; H99 is not Platt scaling fitted offline either — nothing is fitted on any corpus) |
| Incumbent `iw0/iw1` online affine logit stage (integrated) | Same functional family, different placement and keying: `iw0/iw1` is keyed by `state_id`, sits *before* the frozen correction/local-max tables, and therefore cannot correct miscalibration those tables introduce. H99 is keyed by plane bucket and sits *after* them. This is the honest redundancy risk priced in §6 and isolated by the §5.2b placebo; it is not a re-registration of the incumbent stage, whose parameters, keying and placement are untouched |
| H18 mixer-weight menu; H21 adaptation-rate menu; H22 context-granularity menu | Transmitted per-leaf menus of weights/rates/granularity. H99 transmits nothing beyond the 1-bit selector and changes no weight, rate or granularity |
| H53 per-context online prediction-bias cancellation | Corrects the *predictor output* (residual domain) online. H99 corrects the *final bit probability* (logit domain); residuals are bit-identical |
| H61 leaf-local parent-marginal partial pooling; H16 frozen population priors; H5 entropy-state inheritance; H54 mid-leaf reset | Pool/seed/carry/reset ICM count states. H99 has no count state, inherits nothing across leaves, uses no trained constants |
| H44/H48/H52/H67/H69/H70 and trailing-statistic context lanes H73–H83 | Add features to the context key. H99 adds no feature and no contexts |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR, E4 polyphase predictors (per `~/memory/topics/flitzsound.md` and prior preregistrations) | H99 is single-file, causal (already-decoded bits only), per-leaf, no pool, no components, no learned model, no companding, no channel mixing beyond the incumbent mode-2 cross bucket, no non-causal taps, no phase-split prediction. None of the closed directions is reopened |

Keyword greps backing the table (run by `check.py` over prior-wave
preregistration documents, waves ≤304): "online per-bucket affine",
"affine logit recalibration", "bucket-affine recalibration", and
"post-correction recalibration" occur in **no** prior
preregistration. H99 is therefore the first preregistration of this
mechanism.

## 8. Failure modes, kill and revisit conditions

- **Already calibrated:** final probability needs no per-bucket
  correction; `A`/`B` wander around identity, admission rejects,
  leaving selector overhead. Kill at Stage A if the §5.1 rate is
  not met; do not touch held-out.
- **Noise-chasing / slow convergence:** lr 0.005 either chases
  sampling noise in frequent buckets or barely moves in rare
  buckets/short leaves before the leaf ends. Same kill path; a
  between-gates Stage B result is reported and stopped, not
  re-rolled with a different rate or keying.
- **Placebo parity:** rotated-bucket control saves comparably →
  generic probability reshaping, mechanism falsified (§5.2b),
  regardless of headline saving. Any revival would need a successor
  preregistration whose mechanism is honestly "probability-shape
  recalibration", re-compared against H51.
- **Stage interaction:** H99 chases transients of the incumbent
  `iw0/iw1` stage or fights the frozen tables' `lm_bucket`
  structure it cannot see. Reported via the §4 parameter-departure
  and position-quartile diagnostics.
- **Confounds to control in reporting:** selector overhead on
  rejecting leaves (charged, §5.2a validates); table round-trip
  quantisation (eliminated at identity by §2.3 shortcut, present
  once `A`/`B` move — part of the arm's exact size, not adjusted
  away); leaf-length mix (long leaves give `A`/`B` more time to
  converge — report admission/saving by leaf-length band as well as
  §4 splits); mode 1 vs mode 2 mix (cross bucket changes `p_inc`
  distribution).
- **Interaction:** if H92/H94/H95/H96/H97/H98 (overlapping offered
  leaves) lands first, final-probability statistics and the baseline
  change; §5.5 re-baselining is mandatory, and joint admission would
  need its own preregistration.
- **Revisit conditions (only as a successor lane, fresh
  preregistration):** a materially different keying (e.g.
  `[bucket][self_sig]`), retrained correction/local-max tables
  fitted jointly with an online stage, a changed incumbent (e.g.
  `iw0/iw1` removed or re-keyed) that invalidates §6's reasoning, or
  Stage A evidence that miscalibration exists but at a different
  timescale. Absent one of those, a killed H99 stays killed;
  learning-rate/clamp tuning on seen numbers is explicitly not a
  revisit condition.

## 9. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
