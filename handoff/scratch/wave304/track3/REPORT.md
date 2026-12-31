# Wave304 Track3 — H98 preregistration: dual-timescale ICM count-state mixing (fast shadow counts, geometric-mean blend) over the enhanced bitplane stack, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave304/track3/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, nothing run, no gain claimed. This lane is
**not executed** here: execution is gated behind form-2 / explicit
authorisation, exactly as for H35–H97. Standing: frozen held-out 33/33
e8 total **90,411,667 B** (90411667B), −5.36% vs FLAC-8, −0.99% vs
Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; preregistration only.** Checker:
`check.py` (stdlib); its synthetic vectors are arithmetic checks
only, labelled synthetic, and are **not evidence** of any compression
effect. Real data only at any future stage; no synthetic audio (§5).

## 0. Numbering (verified, not assumed)

- Wave298/track3 = **H92** mirrored bitplane scan; wave299 = **H93**
  backward-adaptive Rice parameter; wave300 = **H94** residual
  first-difference entropy lane; wave301 = **H95** lag-2 neighbour
  partial-magnitude context split; wave302 = **H96** adjacent-pair
  joint two-bit symbol / odds-ratio coupling; wave303 = **H97**
  cross-plane adaptation-state seeding (vertical ICM count
  inheritance). Each title was read directly in its preregistration
  for this wave; the H97 preregistration in turn chains H1–H96, and a
  title grep over `wave*/track*/*.md` shows H48–H97 preregistration
  titles with no gaps (H1–H47 via their earlier titles/registries as
  chained by H97).
- `H98` occurs in prior waves **only** as a successor placeholder
  inside H97's preregistration ("a successor lane (H98+)", "Any of
  those is a successor lane (H98+)") — no H98 lane, mechanism, or
  measurement exists. Therefore this lane is **H98**. `check.py`
  re-asserts this by grep.

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (method 3, modes 1/2;
`core/src/codec.cpp` at `bf0b415`, `BitplaneModel`), each ICM context
(`cs_ctx[bucket][cidx]`, `cs_ctx2[bucket][pmb]`) is a single
`CountState` whose counts halve whenever `c0 + c1 > 256` — one fixed
adaptation timescale, an effective memory of a few hundred visits to
that context. A leaf's bit statistics are non-stationary (onsets,
sustains, decays, silence gaps), so a single timescale is a
compromise: slow enough to be stable in steady passages, too slow to
track regime changes within a plane; any single faster rate would be
noisier everywhere. H98 keeps the incumbent slow count state exactly
as-is and adds, per ICM context, a parallel **fast shadow count
state** with identical update rule but rescale threshold 32 instead
of 256 (effective memory ~8× shorter). The probability fed to the
incumbent mixer for each ICM term is the **geometric mean** of the
slow and fast probabilities (equal weight in log-odds space,
integer-exact, §2.3), replacing `cs_ctx[bucket][cidx].prob()` and
`cs_ctx2[bucket][pmb].prob()` in the `p_mix` formulas; mixer weights
(2:1, and 2:1:2 with cross), ISSE, correction/local-max tables,
`state_id` (slow counts only), scan order, values, context keys and
all other update rules are unchanged. Both states are pure functions
of already-decoded bits, so the lane is decoder-derivable with no
transmitted parameter, and exact-admitted per leaf against the full
incumbent portfolio with a charged 1-bit selector. Why it might help
at all: the geometric mean is a hedge — when slow and fast agree it
equals them; after a regime change the fast state moves first and
pulls the blend halfway (in log space) toward the new regime long
before the slow state gets there, while in steady passages the fast
state's extra variance is halved in log space by the slow anchor.
Honest counterweight: the incumbent stack already contains several
adaptation mechanisms at other timescales (AdaptiveProb ctx/ctx2/SSE
EMA stages at rate shift 6, ISSE, online logit weights `iw0/iw1`),
and the learned correction tables were trained against the
single-timescale ICM output, so the blend shifts the input
distribution those tables expect; the net effect could easily be
negative, which per-leaf admission caps at the selector bit. §6
prices that, and the rotated-fast placebo (§5.2b) separates genuine
fast-timescale tracking from generic probability sharpening/flattening.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H98; any change is a successor lane (H99+), not a re-roll:

1. **Scope / selector.** Offered leaves = leaves whose incumbent
   exact-trial portfolio includes the enhanced bitplane modes 1/2
   (i.e. `allow_arith` and ≥ 256 residuals in `write_residuals`, the
   same scope as H96/H97). The selector is 1 bit in the method-3
   header, present iff the emitted leaf is method 3 mode 1 or 2,
   charged in exact coded size in both arms and in both §5 totals
   whenever a mode-1/2 leaf is emitted, including on leaves where
   the dual-timescale arm is rejected and the incumbent enhanced arm
   is emitted instead. Selector `0` = incumbent single-timescale
   coding, bit-identical to today apart from the selector bit
   itself. Selector `1` = dual-timescale mixing as below. Leaves
   emitted as Rice, partitioned Rice, arithmetic, plain bitplane
   (mode 0), or mode-3 bundle/mlp48 carry no selector and are
   byte-identical to today; the dual-timescale arm must beat all of
   them with its selector charged to be emitted.
2. **Fast shadow states (complete list).** Two additional tables,
   `fast_ctx[24][8]` and `fast_ctx2[24][8]`, of the same
   `CountState` shape (`uint16_t c0, c1`, cold start `c0 = c1 = 0`
   at leaf start), keyed identically to `cs_ctx`/`cs_ctx2`. Update
   rule identical to incumbent except the rescale threshold:
   increment the observed count, then if `c0 + c1 > 32`,
   `c0 >>= 1; c1 >>= 1`. The threshold 32 is a frozen format
   constant, not a transmitted or tuned parameter. Fast states are
   updated on exactly the bits, and in exactly the order, that
   update their slow counterparts (in `update(bit)`, after the
   probability for that bit has been consumed), and on no others.
   Nothing else gains a shadow: AdaptiveProb ctx/ctx2/SSE/ISSE/cross
   states, `iw0/iw1`, `last_ctx`, `hist_ctx` keep incumbent
   evolution exactly. (Shadowing those too would be a different,
   successor mechanism.)
3. **Blend (exact integer formula).** Wherever the incumbent
   enhanced `p_mix` uses `cs_ctx[bucket][cidx].prob()` it instead
   uses `blend(cs_ctx[bucket][cidx].prob(), fast_ctx[bucket][cidx].prob())`,
   and likewise `cs_ctx2`/`fast_ctx2` for the second term, with
   `prob()` the incumbent exact rational (`alpha = 0.05`) for both
   states and
   `blend(a, b) = clamp(isqrt(a * b), 1, 32767)`,
   `isqrt` the exact integer floor square root of the 32-bit product
   `a * b` (a, b ∈ [1, 32767], product < 2^30). This is the
   geometric mean in Q15, equal log-space weight, frozen. Mixer
   weights, the subsequent ISSE logit stage, correction and
   local-max odds scaling are incumbent-exact. `pend_sid` /
   `state_id` continue to derive from the **slow** counts and
   `last_ctx` only, so ISSE weight indexing is unchanged.
4. **Bounds.** Fast counts satisfy `c0 + c1 ≤ 34` after any update
   (threshold 32 plus one increment, then halving), never overflow
   `uint16_t`, and `prob()`'s exact rational is unchanged; the
   blend of two values in [1, 32767] lies in [1, 32767] before
   clamping. Implementation must assert the fast-count bound, not
   assume it.
5. **Inverse / determinism.** Decoding mirrors encoding step for
   step: fast states are deterministic functions of already-decoded
   bits under the identical keying and update order, so the decoder
   derives identical blended probabilities at every bit with no
   transmitted parameter beyond the selector — the blend is
   decoder-known exactly. Bit-exactness is verified by the existing
   per-frame CRC-32C and whole-file SHA-256 of canonical PCM on
   every encode, as today.
6. **Admission.** Encoder computes exact total coded bytes for the
   incumbent portfolio (selector charged on mode-1/2 arms as in
   §2.1) and for the dual-timescale arm (payload + selector,
   including flush/padding exactly as the format charges them), and
   emits the smaller. Ties resolve to the incumbent (selector `0`
   if a mode-1/2 leaf is emitted), frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per emitted mode-1/2 leaf, exact coded size, inside admission and both §5 totals, including dual-timescale-rejecting mode-1/2 leaves |
| Transmitted parameters | **None.** Fast threshold (32), blend formula and shadowed-state list are frozen format constants; fast counts are decoder-derived online state, never transmitted |
| Miscalibration cost | If fast tracking misleads (noise-chasing in steady passages, correction-table input shift), the full cost is inside exact on-size; per-leaf admission rejects such leaves at the price of the selector bit. The rotated-fast placebo (§5.2b) isolates tracking from generic blend shape |
| Range / overflow | Fast pseudo-count mass ≤ 34 per state (§2.4); blended probabilities in [1, 32767] by construction |
| Encoder compute | One extra entropy pass per offered leaf (dual-timescale trial); per bit, two extra count updates and two integer square roots. Not a bit cost; stated for honesty |
| Decoder compute/state | 384 extra count states (24×8×2 tables × 4 B ≈ 1.5 KiB); per bit two extra updates + two `isqrt`; 0 extra MACs/sample beyond the incumbent mixer. Hardware timing still needed before any ship decision (out of scope for the compression gate) |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count, emitted mode-1/2 leaf count and byte mass as a
  fraction `f` of the measured total (bounds the maximum reachable
  saving), split by mode 1 vs mode 2.
- Admission rate (leaves and bytes), and saving concentration
  (top-1% of admitted leaves' share of total saving).
- Saving and admission by plane bucket band and by within-leaf
  position quartile. The mechanism predicts saving concentrates
  where bit statistics change within a leaf (transient-rich leaves,
  early portions after regime changes), not uniformly; saving
  uncorrelated with any non-stationarity proxy falsifies the stated
  mechanism even if the total is positive, and must be reported as
  such.
- Mean |log(p_fast/p_slow)| per bucket (how often the blend actually
  differs from slow), selector overhead total (bits), and the
  rotated-fast placebo's net size.

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B) —
the same basis as H92–H97, verified against their preregistrations.
Arithmetic re-verified this wave:
0.02% × 90411667 = 18082.3334 and 0.05% × 90411667 = 45205.8335.
Kill ≤ **18,082 B** = floor(0.02% × 90411667) = floor(18082.3334).
Advance ≥ **45,206 B** = ceil(0.05% × 90411667) = ceil(45205.8335).
Between kill and advance is neither: report and stop, no re-roll.

1. **Stage A (validation-87 only, post-form-2, only when
   authorised).** Implement in scratch; verify bit-exact round-trip
   (CRC + SHA-256) before any size is read. Real data only; no
   synthetic audio. Measure exact bytes, selector charged; report
   §4 diagnostics. Proceed to Stage B only if exact net saving rate
   on validation-87 is ≥ 0.02% of the validation-87 incumbent
   total. Below that, H98 is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged incumbent control — selector `0` forced;
   must measure as pure selector overhead on mode-1/2 leaves
   (validates charging);
   (b) rotated-fast placebo control — identical scope, selector,
   threshold, blend and charging, but the fast probability blended
   into context `c` is read from fast state `c ^ 4` (for both
   `fast_ctx` and `fast_ctx2`; fast updates still go to the true
   context). Fast-state mass and blend shape are preserved; only
   the correspondence between a context's fast history and its own
   bits is destroyed. If the placebo saves comparably to H98, the
   effect is generic blend shape (sharpening/flattening), not
   fast-timescale tracking, and H98's mechanism claim is falsified
   regardless of the headline number.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism and settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H98 as registered is not to be re-rolled: no threshold variant
   (16, 64, 128), no blend-weight variant (arithmetic mean,
   2:1 log weight, max/min), no shadowing of AdaptiveProb/SSE/ISSE
   states, no `state_id` change, no scope change after seeing
   Stage A/B numbers. Any of those is a successor lane (H99+) with
   its own preregistration. If any of H92–H97 lands first, H98 must
   be re-baselined against the new incumbent before measurement;
   savings are never summed across lanes without a joint
   preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **4%**;
P(between kill and advance) ≈ 18%; P(kill ≤ 18082B) ≈ 78%.
Reasoning: non-stationarity within leaves is real and the blend is
a principled hedge that exact admission can reject leaf-by-leaf —
that is the 4%. Against it: the stack already layers several
adaptive stages at differing rates (AdaptiveProb EMAs, ISSE, online
logit weights), so the marginal value of a second ICM timescale is
likely small; the correction/local-max tables were trained on
single-timescale ICM output and the blend shifts their input
distribution in a direction they were not fitted for; the fast
state's variance in steady passages is a real cost the geometric
mean only halves; and the long H35–H97 sequence shows this stack's
remaining headroom per lane is small, with no entropy lane to date
clearing the advance gate on its own. No gain is claimed; nothing
has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H98 is not them:

| Prior lane / direction | Difference |
|---|---|
| H97 cross-plane adaptation-state seeding | H97 initialises a fresh plane bucket from the bucket above, once per plane transition; update dynamics within a plane are incumbent. H98 seeds nothing and crosses no planes; it changes the within-plane adaptation dynamics of every ICM context for the whole leaf |
| H96 adjacent-pair joint two-bit symbol / odds-ratio coupling | H96 models the joint distribution of adjacent same-plane bits. H98 models no joint distribution; bits are coded one at a time in incumbent order with a blended marginal probability |
| H95 lag-2 neighbour partial-magnitude context split | H95 adds a context-key feature (more states, colder each). H98 adds no key feature; it adds a second timescale to the existing states |
| H94 residual first-difference entropy lane | H94 transforms residual values. H98 transforms nothing; identical residual bit sequence, different probability estimator |
| H93 backward-adaptive Rice parameter | Rice leaves, parameter tracking. H98 never touches Rice leaves and has no Rice parameter |
| H92 mirrored (reverse-sample-order) bitplane scan | H92 changes presentation order. H98 keeps incumbent order, values and keys |
| H21 adaptation-rate menu | Closest in spirit. H21 transmits a per-leaf choice of a **single** adaptation rate from a menu. H98 transmits nothing, keeps the incumbent rate for the slow state, and runs a second rate **in parallel**, blending the two estimates at every bit — a mixture, not a selection. (The phrase "two-timescale" occurs in prior documents only as a hypothetical revisit variant of other lanes, never as a preregistered mechanism; `check.py` verifies the specific phrases below) |
| H54 mid-leaf context-state reset; H61 leaf-local parent-marginal partial pooling of ICM states | H54 discards state mid-leaf; H61 pools ICM states toward a parent marginal. H98 neither resets nor pools; both states accumulate the context's own bits continuously, differing only in forgetting rate |
| H5 entropy-state inheritance; H16 frozen population priors for cold-start contexts | H5 carries state across leaves; H16 seeds cold starts from trained constants. H98 inherits nothing across leaves and uses no trained constants; both states cold-start at zero every leaf |
| H51 temperature recalibration; H18 mixer-weight menu; H22 context-granularity menu | Transmitted per-leaf recalibration/menus of the final probability or weights. H98 transmits nothing beyond the 1-bit selector, changes no weight, granularity or temperature; the blend is inside the ICM terms before the incumbent mixer |
| H44/H48/H52/H67/H69/H70 context-feature lanes | These add features to the context key. H98 adds no feature and no contexts |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR, E4 polyphase predictors (per `~/memory/topics/flitzsound.md` and prior preregistrations) | H98 is single-file, causal (already-decoded bits only), per-leaf, no pool, no components, no learned model, no companding, no channel mixing beyond the incumbent mode-2 cross bucket, no non-causal taps, no phase-split prediction. None of the closed directions is reopened |

Keyword greps backing the table (run by `check.py` over prior-wave
preregistration documents): "dual-timescale ICM", "fast shadow
count", "geometric-mean blend", and "parallel fast/slow count"
occur in **no** prior preregistration. H98 is therefore the first
preregistration of this mechanism.

## 8. Failure modes, kill and revisit conditions

- **Noise-chasing dominates:** fast states track sampling noise in
  steady passages; blend is worse than slow almost everywhere and
  admission rejects, leaving selector overhead. Kill at Stage A if
  the §5.1 rate is not met; do not touch held-out.
- **Correction-table mismatch:** blend shifts `p_mix` distribution
  away from what correction/local-max/ISSE stages were fitted for,
  costing more than tracking gains. Same kill path; a between-gates
  Stage B result is reported and stopped, not re-rolled with a
  different threshold or blend weight.
- **Placebo parity:** rotated-fast control saves comparably →
  generic blend shape, mechanism falsified (§5.2b), regardless of
  headline saving. Any revival would need a successor
  preregistration whose mechanism is honestly "probability-shape
  recalibration", re-compared against H51.
- **Timescale already covered:** AdaptiveProb/ISSE/logit stages
  already supply the fast adaptation, leaving < kill-gate headroom.
  Reported as such via the §4 |log(p_fast/p_slow)| diagnostic.
- **Interaction:** if H92/H94/H95/H96/H97 (overlapping offered
  leaves) lands first, ICM statistics and the baseline change;
  §5.5 re-baselining is mandatory, and joint admission would need
  its own preregistration.
- **Revisit conditions (only as a successor lane, fresh
  preregistration):** a materially different shadowed-state set
  (e.g. including SSE/ISSE), a learned or transmitted blend weight,
  retrained correction tables fitted to blended output, or a
  changed incumbent that invalidates §6's reasoning. Absent one of
  those, a killed H98 stays killed; threshold/blend tuning on seen
  numbers is explicitly not a revisit condition.

## 9. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
