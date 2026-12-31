# Wave301 Track3 — H95 preregistration: decoder-derivable lag-2 neighbour partial-magnitude context split, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave301/track3/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, nothing run, no gain claimed. This lane is
**not executed** here: execution is gated behind form-2 / explicit
authorisation, exactly as for H35–H94.

## 0. Numbering (verified, not assumed)

- Wave298/track3 = **H92** mirrored (reverse-sample-order) bitplane
  entropy scan; wave299/track3 = **H93** backward-adaptive Rice
  parameter; wave300/track3 = **H94** residual first-difference
  (delta-of-residual) entropy lane. Confirmed in each wave's
  `SUMMARY.md` and preregistration title.
- `H95` occurs in prior waves **only** as a successor placeholder
  inside H94's preregistration ("new lane (H95+)", "a successor lane
  (H95+)") — no H95 lane, mechanism, or measurement exists. Therefore
  this lane is **H95**. `check.py` re-asserts this by grep.

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (method 3, plane-major,
MSB-first; `core/src/codec.cpp` at `bf0b415`), the primary context is
keyed by `[plane bucket][self_sig][prev_sig][next_sig]`, with a second
model keyed by the previous sample's higher-bit magnitude bucket and a
local-max bucket from a ±8-sample sliding window. No context key
isolates the **lag-2 neighbour** (`n−2`): its magnitude enters only
blurred into the window maximum, which cannot distinguish "the sample
two back is large" from "some sample within ±8 is large". H95 splits
the primary context by a frozen 4-class function of the lag-2
neighbour's decoder-known partial magnitude at the current plane, and
admits the split per leaf by exact coded size with a charged 1-bit
selector. Residuals, prediction, scan order, values, and every other
model (ctx2, SSE, ISSE, cross, mixer, ICM adaptation rules) are
unchanged. Why it might help at all: predictor ringing and
near-Nyquist / period-2-to-4 oscillatory residual structure make
`|r_{n−2}|` informative about the current bit beyond `|r_{n−1}|` and
the window max — specifically, an alternating-sign oscillation has
large lag-2 and small lag-1 magnitude correlation structure that the
incumbent keys conflate. Honest counterweight: the ±8 local-max
bucket and ctx2 already capture much of this, and a ×4 primary-table
split dilutes adaptation on short leaves. §6 prices that.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H95; any change is a new lane (H96+), not a re-roll:

1. **Scope.** Offered leaves = leaves coded with the enhanced bitplane
   entropy stack at the measurement head. Rice leaves (H93's
   territory), raw/fallback leaves, and leaves with fewer than 8
   samples are not offered and carry no selector bit.
2. **Selector.** 1 bit per offered leaf, charged in exact coded size
   in both arms and in both §5 totals, including on rejecting leaves.
   Selector `0` = incumbent context keying, bit-identical to today
   apart from the selector bit itself. Selector `1` = lag-2 split as
   below.
3. **Lag-2 class.** When coding sample `n` at plane `p` (plane-major
   order unchanged), all bits above plane `p` of every sample in the
   leaf are already decoded, so the partial zigzag value
   `a = z_{n−2} >> (p+1)` is decoder-known exactly. Frozen class:
   `0` if `a = 0`; `1` if `a = 1`; `2` if `a ∈ [2,3]`; `3` if
   `a ≥ 4`. For `n < 2`, class `0` (frozen warm-up, decoder-known).
   No other function of `r_{n−2}` is used; in particular its sign
   (zigzag LSB, not yet decoded at plane `p > 0`) is never used.
4. **Context split.** On-arm primary context table is
   `ctx[bucket][self_sig][prev_sig][next_sig][lag2_class]`
   (24·2·2·2·4 = 768 states vs incumbent 192), each state cold-started
   at the identical prior as the incumbent state it replicates. The
   ICM count states, bit-history, and last-bit arrays keyed by the
   primary context index are replicated by the same class index.
   ctx2, SSE, ISSE, cross-channel, local-max bucket, mixer weights
   and adaptation rules are byte-for-byte the incumbent rules.
5. **Inverse / determinism.** Decoding is incumbent decoding with the
   extended key; the class is a pure integer function of
   already-decoded higher-plane bits, so encoder and decoder derive
   identical keys at every bit with no transmitted parameter.
   Bit-exactness is verified by the existing per-frame CRC-32C and
   whole-file SHA-256 of canonical PCM on every encode, as today.
6. **Admission.** Encoder computes exact total coded bytes for both
   arms (payload + selector, including flush/padding exactly as the
   format charges them) and emits the smaller. Ties resolve to
   selector `0` (incumbent), frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including rejecting leaves |
| Transmitted parameters | **None.** Class boundaries (0 / 1 / 2–3 / ≥4) and warm-up rule are frozen format constants |
| Context dilution | ×4 primary/ICM states adapt on ¼ the data each; the full effect (good or bad) is inside exact on-size |
| Range / overflow | `a` is a right-shift of an existing bounded zigzag value; no new arithmetic range is introduced. Implementation must assert `n<2 → class 0`, not assume it |
| Encoder compute | One extra entropy pass per offered leaf. Not a bit cost; stated for honesty |
| Decoder compute/state | One shift + 2 comparisons per coded bit to form the class; primary table 768 vs 192 states; 0 extra MACs/sample beyond the incumbent mixer. Hardware timing still needed before any ship decision (out of scope for the compression gate) |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count and offered-leaf byte mass as a fraction `f` of
  the measured total (bounds the maximum reachable saving).
- Admission rate (leaves and bytes), and saving concentration
  (top-1% of admitted leaves' share of total saving).
- Lag-2 class occupancy distribution over coded bits, and
  admission/saving conditioned on class-3 bit share. The mechanism
  predicts saving concentrates in leaves with substantial class-2/3
  occupancy and oscillatory (sign-alternating) residuals; saving
  uniform across class occupancy falsifies the stated mechanism even
  if the total is positive, and must be reported as such.
- Selector overhead total (bits).

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B) —
the same basis as H92/H93/H94, verified against their
preregistrations.
Kill ≤ **18,082 B** = floor(0.02% × 90411667) = floor(18082.3334).
Advance ≥ **45,206 B** = ceil(0.05% × 90411667) = ceil(45205.8335).
Between kill and advance is neither: report and stop, no re-roll.

1. **Stage A (validation-87 only, post-form-2, only when authorised).**
   Implement in scratch; verify bit-exact round-trip (CRC + SHA-256)
   before any size is read. Real data only; no synthetic audio.
   Measure exact bytes, selector charged; report §4 diagnostics.
   Proceed to Stage B only if exact net saving rate on validation-87
   is ≥ 0.02% of the validation-87 incumbent total. Below that, H95
   is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged no-split control — must measure as pure
   overhead (validates charging);
   (b) lag-7 placebo control — identical ×4 split and charging, but
   the class is formed from `z_{n−7}` instead of `z_{n−2}` (same
   warm-up rule generalised: `n < 7 → class 0`). If the placebo saves
   comparably to H95, the effect is an artefact of table expansion,
   not of lag-2 structure, and H95's mechanism claim is falsified
   regardless of the headline number.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism and settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H95 as registered is not to be re-rolled: no class-boundary tuning,
   no lag-3 extension, no sign-of-lag-2 variant, no scope change
   after seeing Stage A/B numbers. Any of those is a successor lane
   (H96+) with its own preregistration. If H92, H93, or H94 lands
   first, H95 must be re-baselined against the new incumbent before
   measurement; savings are never summed across lanes without a joint
   preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **2%**;
P(between kill and advance) ≈ 10%; P(kill ≤ 18082B) ≈ 88%.
Reasoning: the ±8 local-max bucket already includes the lag-2
magnitude in max form and ctx2 keys on lag-1 magnitude, so the
*incremental* information in an isolated lag-2 class is small; the
×4 state split taxes every admitted leaf through slower adaptation,
worst on the short leaves that dominate leaf count; and the long
H67–H83 context-lane sequence shows this stack's context space is
already densely mined, with no context lane to date clearing the
advance gate on its own. The 2% is for material with genuine
period-2-to-4 residual oscillation (predictor ringing, near-Nyquist
content) on enough byte mass that exact per-leaf admission harvests
the tail while rejecting dilution losses elsewhere. No gain is
claimed; nothing has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H95 is not them:

| Prior lane / direction | Difference |
|---|---|
| H92 mirrored (reverse-sample-order) bitplane scan | H92 changes the order bits are presented to the model. H95 keeps incumbent order and values; only the primary context key gains a lag-2 class |
| H93 backward-adaptive Rice parameter | Rice leaves, parameter tracking. H95 excludes Rice leaves entirely and has no parameter |
| H94 residual first-difference entropy lane | H94 transforms the residual values (`d_n = r_n − r_{n−1}`). H95 transforms nothing; the identical residual bit sequence is coded with a richer context key |
| H67 previous-residual trailing-zero context; H69 diagonal previous-sample higher-plane bit context; H71 sign-concordance sign-bit context; H74 lag-1 serial-correlation context | All lag-1 (previous sample) context features. H95 is the first lag-2 context feature; keyword grep confirms "lag-2" occurs in prior waves only for LPC coefficients, never as an entropy context |
| H40 block magnitude-dominance context; incumbent ±8 local-max bucket | Window/block aggregate magnitude. H95 isolates the single lag-2 neighbour's partial magnitude; the placebo control (§5.2b) tests exactly this distinction |
| H54 mid-leaf context-state reset; H5 entropy-state inheritance | State lifecycle across/within leaves. H95 changes neither reset nor inheritance; state count grows, lifecycle is incumbent |
| H18–H22 per-leaf transmitted menus (mixer weights, intercept, stage order, adaptation rate, context granularity) | Transmitted-parameter menus. H95 transmits nothing beyond the 1-bit selector; class boundaries are frozen constants, not a menu |
| H35 BWT permutation; H59 sorted-residual gap+permutation; H66 move-to-front recoding | Permutation/recoding of values. H95 preserves values and order exactly |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR, E4 polyphase predictors (per `~/memory/topics/flitzsound.md` and prior preregistrations) | H95 is single-file, causal (higher-plane bits of `n−2` only, already decoded), per-leaf, no pool, no components, no learned model, no companding, no channel mixing, no non-causal taps, no phase-split prediction. None of the closed directions is reopened |

Keyword greps backing the table (run by `check.py` over prior-wave
preregistration documents): "lag-2 neighbour", "lag-2 context", and
"lag-2 class" occur in **no** prior preregistration. "lag-2" itself
occurs only in LPC-coefficient contexts, disclosed above rather than
hidden. H95 is therefore the first preregistration of this mechanism.

## 8. Failure modes

- **Dilution dominates:** ×4 states on short leaves lose more to slow
  adaptation than the class information gains; exact admission then
  rejects almost everywhere and the lane dies at selector cost.
- **Local-max redundancy:** the ±8 window max already carries the
  usable lag-2 magnitude signal; the split adds no information.
- **Placebo parity:** lag-7 control saves comparably → table-expansion
  artefact, mechanism falsified (§5.2b).
- **Warm-up / boundary bugs:** `n < 2` class or plane-boundary partial
  value derived differently by encoder and decoder would break
  bit-exactness; CRC/SHA-256 verification before any size is read
  (§5.1) is the guard, and any mismatch kills the run, not the gate.
- **Interaction:** if H92/H94 (same offered leaves) lands first, the
  baseline and the class statistics change; §5.5 re-baselining is
  mandatory, and joint admission would need its own preregistration.

## 9. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
