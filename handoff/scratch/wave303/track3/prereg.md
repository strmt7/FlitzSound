# Wave303 Track3 — H97 preregistration: decoder-derivable cross-plane adaptation-state seeding (vertical ICM count inheritance) over the enhanced bitplane stack, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave303/track3/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, nothing run, no gain claimed. This lane is
**not executed** here: execution is gated behind form-2 / explicit
authorisation, exactly as for H35–H96. Standing: frozen held-out 33/33
e8 total **90,411,667 B** (90411667B), −5.36% vs FLAC-8, −0.99% vs
Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; preregistration only.** Checker:
`check.py` (stdlib); its synthetic vectors are arithmetic checks
only, labelled synthetic, and are **not evidence** of any compression
effect. Real data only at any future stage; no synthetic audio (§5).

## 0. Numbering (verified, not assumed)

- Wave298/track3 = **H92** mirrored (reverse-sample-order) bitplane
  entropy scan; wave299/track3 = **H93** backward-adaptive Rice
  parameter; wave300/track3 = **H94** residual first-difference
  (delta-of-residual) entropy lane; wave301/track3 = **H95**
  decoder-derivable lag-2 neighbour partial-magnitude context split;
  wave302/track3 = **H96** adjacent-pair joint two-bit symbol coding
  with online odds-ratio coupling. Each title was read directly in
  its preregistration for this wave; H92–H94 also confirmed in their
  wave `SUMMARY.md` files. The H96 preregistration in turn chains
  H1–H95, and a title grep over `wave*/track*/*.md` shows H17–H96
  preregistration titles with no gaps (H1–H16 via their wave212–221
  titles/registries as chained by H96).
- `H97` occurs in prior waves **only** as a successor placeholder
  inside H96's preregistration ("a successor lane (H97+)", "Any of
  those is a successor lane (H97+)") — no H97 lane, mechanism, or
  measurement exists. Therefore this lane is **H97**. `check.py`
  re-asserts this by grep.

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (method 3, modes 1/2,
plane-major, MSB-first; `core/src/codec.cpp` at `bf0b415`,
`encode_residuals_bitplane` / `BitplaneModel`), the plane bucket is
`bucket = min(plane, 23)` and every bucket's ICM count states
(`cs_ctx[bucket][cidx]`, `cs_ctx2[bucket][pmb]`) cold-start at
`c0 = c1 = 0` when the leaf begins. Because coding is plane-major,
when plane `p` starts, bucket `min(p,23)` has normally never been
touched in this leaf (planes ≥ 23 share bucket 23 and are the
exception), so each of the ~10–20 planes of a leaf pays a fresh
cold-start adaptation cost in all 16 count states, even though the
plane immediately above has just finished adapting the identically
keyed states (`cidx = self_sig·4 + prev_sig·2 + next_sig`, and the
ctx2 previous-magnitude bucket) on the same leaf's samples. H97
seeds each plane's ICM count states from the final state of the
plane above, damped by a frozen factor of 4 (counts `>> 2`), before
the plane's first bit is coded. The seeding is a pure function of
already-decoded higher-plane bits, so it is decoder-derivable with
no transmitted parameter; the lane is exact-admitted per leaf
against the full incumbent portfolio with a charged 1-bit selector.
Residuals, prediction, scan order, values, context keys, mixer,
SSE/ISSE/cross stages, correction tables and update rules are
unchanged. Why it might help at all: adjacent planes of the same
leaf have strongly related bit statistics per context (sparsity of
significance bits decays gradually downward; refinement-bit bias
persists), so a quarter-strength copy of the plane above's counts is
a much better prior than the uniform `alpha = 0.05` cold start, and
the saving is multiplied by every plane transition in every leaf.
Honest counterweight: context semantics shift across planes —
`self_sig` at plane `p` already includes the bit at plane `p+1`, so
significance saturates downward and lower-plane bits are
systematically less sparse / nearer uniform than the plane above;
an undamped copy would be badly miscalibrated, and even the damped
copy may mostly encode "bits get denser downward", which the
plane-bucketed learned correction tables may already capture. §6
prices that, and the rotated-source placebo (§5.2b) separates
genuine cross-plane correspondence from generic warm-start mass.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H97; any change is a successor lane (H98+), not a re-roll:

1. **Scope / selector.** Offered leaves = leaves whose incumbent
   exact-trial portfolio includes the enhanced bitplane modes 1/2
   (i.e. `allow_arith` and ≥ 256 residuals in `write_residuals`, the
   same scope as H96). The selector is 1 bit in the method-3 header,
   present iff the emitted leaf is method 3 mode 1 or 2, charged in
   exact coded size in both arms and in both §5 totals whenever a
   mode-1/2 leaf is emitted, including on leaves where the seeding
   arm is rejected and the incumbent enhanced arm is emitted
   instead. Selector `0` = incumbent cold-start-per-bucket coding,
   bit-identical to today apart from the selector bit itself.
   Selector `1` = cross-plane seeding as below. Leaves emitted as
   Rice, partitioned Rice, arithmetic, plain bitplane (mode 0), or
   mode-3 bundle/mlp48 carry no selector and are byte-identical to
   today; the seeding arm must beat all of them with its selector
   charged to be emitted.
2. **Seeding event.** Immediately before coding the first bit of
   plane `p`, if `p < max_plane` and `p ≤ 22` (so bucket `b = p`
   is still untouched in this leaf and bucket `b+1 ≤ 23` holds the
   final state after plane `p+1`), seed bucket `b` from bucket
   `b+1`. No seeding occurs into the shared bucket 23 (planes ≥ 23
   already share warm state, incumbent behaviour), none at
   `p = max_plane` (no plane above), and none is ever repeated for
   a bucket. If `max_plane ≥ 23`, the single transition into plane
   22 seeds from bucket 23's accumulated state; that is intended
   and frozen.
3. **Seeded state (complete list).** For each `c ∈ [0,8)`:
   `cs_ctx[b][c].c0 = cs_ctx[b+1][c].c0 >> 2`,
   `cs_ctx[b][c].c1 = cs_ctx[b+1][c].c1 >> 2`,
   `cs_ctx2[b][c].c0 = cs_ctx2[b+1][c].c0 >> 2`,
   `cs_ctx2[b][c].c1 = cs_ctx2[b+1][c].c1 >> 2`,
   `last_ctx[b][c] = last_ctx[b+1][c]`,
   `hist_ctx[b][c] = hist_ctx[b+1][c]`.
   The shift `>> 2` (quarter-strength pseudo-counts) is a frozen
   format constant, not a transmitted or tuned parameter. Nothing
   else is seeded: `ctx`/`ctx2` `AdaptiveProb` states, SSE, ISSE,
   cross states, ISSE logit weights `iw0/iw1`, significance,
   window-max and all update rules keep incumbent cold-start /
   evolution exactly. (Seeding SSE/ISSE/cross as well would be a
   different, successor mechanism.)
4. **Bounds.** Incumbent `CountState::update` rescales (halves both
   counts) whenever `c0 + c1 > 256`, so source counts satisfy
   `c0 + c1 ≤ 258` at any plane boundary and seeded pseudo-count
   mass per state is ≤ 64; seeded counts only shrink the distance
   to the rescale threshold, never overflow `uint16_t`, and
   `prob()`'s exact rational (`alpha = 0.05`) is unchanged.
   Implementation must assert the source-count bound at the seeding
   event, not assume it.
5. **Inverse / determinism.** Decoding mirrors encoding step for
   step: at the same plane boundary the decoder holds bucket `b+1`'s
   final state as a pure function of already-decoded higher-plane
   bits, applies the identical seeding, and thereafter derives
   identical probabilities at every bit, with no transmitted
   parameter beyond the selector — the seeding is
   decoder-known exactly. Bit-exactness is verified by the
   existing per-frame
   CRC-32C and whole-file SHA-256 of canonical PCM on every encode,
   as today.
6. **Admission.** Encoder computes exact total coded bytes for the
   incumbent portfolio (selector charged on mode-1/2 arms as in
   §2.1) and for the seeding arm (payload + selector, including
   flush/padding exactly as the format charges them), and emits the
   smaller. Ties resolve to the incumbent (selector `0` if a
   mode-1/2 leaf is emitted), frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per emitted mode-1/2 leaf, exact coded size, inside admission and both §5 totals, including seeding-rejecting mode-1/2 leaves |
| Transmitted parameters | **None.** Damping shift, seeded-state list, and seeding-event condition are frozen format constants; seeded counts are decoder-derived online state, never transmitted |
| Miscalibration cost | If the plane above's statistics mislead the plane below, the full cost is inside exact on-size; per-leaf admission rejects such leaves at the price of the selector bit. The rotated-source placebo (§5.2b) isolates correspondence from warm-start mass |
| Range / overflow | Seeded pseudo-count mass ≤ 64 per state (§2.4); probabilities remain clamped to [1, 32767] by the incumbent `prob()` rational |
| Encoder compute | One extra entropy pass per offered leaf (seeding-arm trial) plus 16 state copies per plane transition. Not a bit cost; stated for honesty |
| Decoder compute/state | No new state (seeding writes into existing bucket tables); 16 copies per plane transition; 0 extra MACs/sample beyond the incumbent mixer. Hardware timing still needed before any ship decision (out of scope for the compression gate) |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count, emitted mode-1/2 leaf count and byte mass as a
  fraction `f` of the measured total (bounds the maximum reachable
  saving), split by mode 1 vs mode 2.
- Admission rate (leaves and bytes), and saving concentration
  (top-1% of admitted leaves' share of total saving).
- Saving and admission by `max_plane` band and by plane-transition
  count per leaf. The mechanism predicts saving grows with the
  number of seeded transitions and concentrates in the first
  portion of each plane (cold-start region); saving uncorrelated
  with transition count falsifies the stated mechanism even if the
  total is positive, and must be reported as such.
- Seeded pseudo-count mass distribution, selector overhead total
  (bits), and the rotated-source placebo's net size.

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B) —
the same basis as H92/H93/H94/H95/H96, verified against their
preregistrations. Arithmetic re-verified this wave:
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
   total. Below that, H97 is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged incumbent control — selector `0` forced;
   must measure as pure selector overhead on mode-1/2 leaves
   (validates charging);
   (b) rotated-source placebo control — identical scope, selector,
   damping and charging, but bucket `b` state `c` is seeded from
   bucket `b+1` state `c ^ 4` (self-significance flipped) for both
   `cs_ctx` and `cs_ctx2`, with `last_ctx`/`hist_ctx` rotated the
   same way. Pseudo-count mass is identical; only the cross-plane
   context correspondence is destroyed. If the placebo saves
   comparably to H97, the effect is generic warm-start mass, not
   cross-plane correspondence, and H97's mechanism claim is
   falsified regardless of the headline number.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism and settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H97 as registered is not to be re-rolled: no damping-shift
   variant (`>> 1`, `>> 3`, per-plane-band damping), no seeding of
   SSE/ISSE/cross states, no source-plane offset (seed from
   `p+2`), no scope change after seeing Stage A/B numbers. Any of
   those is a successor lane (H98+) with its own preregistration.
   If any of H92–H96 lands first, H97 must be re-baselined against
   the new incumbent before measurement; savings are never summed
   across lanes without a joint preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **5%**;
P(between kill and advance) ≈ 20%; P(kill ≤ 18082B) ≈ 75%.
Reasoning: the cold-start cost is real, repeated at every plane
transition of every mode-1/2 leaf, and quarter-strength seeding is
a conservative prior that exact admission can reject leaf-by-leaf —
that is the 5%, slightly above H96's 4% because the multiplied
transition count gives more total headroom than a per-bit coupling.
Against it: cross-plane context semantics genuinely shift
(significance saturation, refinement bits tending to uniform), so
the plane above is a biased prior for the plane below; the
plane-bucketed learned correction/local-max tables and ISSE stage
already encode average per-plane statistics, harvesting part of
the cold-start loss; ICM counts adapt within tens of visits per
state, capping the per-transition saving; and the long H35–H96
sequence shows this stack's remaining headroom per lane is small,
with no entropy lane to date clearing the advance gate on its own.
No gain is claimed; nothing has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H97 is not them:

| Prior lane / direction | Difference |
|---|---|
| H92 mirrored (reverse-sample-order) bitplane scan | H92 changes the order bits are presented to the model. H97 keeps incumbent order, values and keys; only the initial adaptation state of each plane bucket changes |
| H93 backward-adaptive Rice parameter | Rice leaves, parameter tracking. H97 never touches Rice leaves and has no Rice parameter |
| H94 residual first-difference entropy lane | H94 transforms the residual values (`d_n = r_n − r_{n−1}`). H97 transforms nothing; the identical residual bit sequence is coded with warm-started plane states |
| H95 lag-2 neighbour partial-magnitude context split | H95 enriches the marginal context key with a lag-2 class (more states, colder each). H97 adds no key feature and no states; it warm-starts the existing states, the opposite direction of travel |
| H96 adjacent-pair joint two-bit symbol / odds-ratio coupling | H96 models the joint distribution of adjacent same-plane bits and defers updates within a pair. H97 models no joint distribution, defers nothing, and acts only at plane boundaries on initial state |
| H16 frozen population priors for cold-start contexts | Closest neighbour in intent. H16 seeds cold starts from frozen, population-trained constants identical for every leaf. H97 seeds from this leaf's own plane-above adapted state — leaf-specific, decoder-derived, nothing trained or frozen beyond the damping shift. If H16's priors were ever integrated, H97 must be re-baselined against them (§5.5 logic) |
| H5 entropy-state inheritance | H5 carries state across leaves/frames (horizontal, same bucket). H97 carries state across planes within one leaf (vertical, bucket to bucket) and inherits nothing across leaves |
| H54 mid-leaf context-state reset; H61 leaf-local parent-marginal partial pooling of ICM states | H54 discards state mid-leaf; H61 pools ICM states toward a parent marginal within a bucket during coding. H97 neither resets nor pools during a plane; it initialises a fresh bucket once, before its first bit, from the bucket above |
| H48 own parent-bit refinement context; H44 same-plane previous-bit context; H52 same-plane streak context | These add context features (parent/previous/streak bits) to the key. H97 adds no feature; the word "cross-plane" in H52/H72-era documents refers to streak/context features, not state seeding — no prior preregistration seeds adaptation state from another plane |
| H21 adaptation-rate menu; H18 mixer-weight menu; H22 context-granularity menu; H51 temperature recalibration | Transmitted per-leaf menus / marginal recalibration. H97 transmits nothing beyond the 1-bit selector, changes no rate, weight, granularity or temperature; update rules are incumbent-exact |
| H62 low-plane raw-bit bypass; H23 per-group max-plane elision; H25 two-phase scan | H62 bypasses low planes, H23 elides header information, H25 reorders significance/refinement phases. H97 codes every plane in incumbent order with incumbent headers |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR, E4 polyphase predictors (per `~/memory/topics/flitzsound.md` and prior preregistrations) | H97 is single-file, causal (higher-plane bits only), per-leaf, no pool, no components, no learned model, no companding, no channel mixing beyond the incumbent mode-2 cross bucket, no non-causal taps, no phase-split prediction. None of the closed directions is reopened |

Keyword greps backing the table (run by `check.py` over prior-wave
preregistration documents): "cross-plane adaptation-state seeding",
"vertical ICM", "count inheritance", and "plane-to-plane seeding"
occur in **no** prior preregistration. H97 is therefore the first
preregistration of this mechanism. (The bare phrase "cross-plane"
does occur before, in the H52/H72 context-feature sense noted
above; the checker asserts the specific mechanism phrases, not the
bare phrase.)

## 8. Failure modes, kill and revisit conditions

- **Cross-plane bias dominates:** the plane above's sparsity prior
  misleads the denser plane below; seeded states start worse than
  cold and admission rejects almost everywhere, leaving selector
  overhead. Kill at Stage A if the §5.1 rate is not met; do not
  touch held-out.
- **Cold-start already harvested:** correction/ISSE tables plus
  fast ICM adaptation leave < kill-gate headroom. Same kill path;
  a between-gates Stage B result is reported and stopped, not
  re-rolled with a different damping shift.
- **Placebo parity:** rotated-source control saves comparably →
  generic warm-start mass, mechanism falsified (§5.2b), regardless
  of headline saving. Any revival would need a successor
  preregistration whose mechanism is honestly "warm-start mass",
  re-compared against H16-style frozen priors.
- **Bucket-23 asymmetry:** leaves with `max_plane ≥ 23` seed plane
  22 from an accumulated multi-plane state while shorter leaves
  seed from a single plane; if diagnostics show the effect is
  confined to one regime, that is reported, not exploited by a
  scope change under this registration.
- **Interaction:** if H92/H94/H95/H96 (overlapping offered leaves)
  lands first, plane statistics and the baseline change; §5.5
  re-baselining is mandatory, and joint admission would need its
  own preregistration.
- **Revisit conditions (only as a successor lane, fresh
  preregistration):** a materially different seeded-state set
  (e.g. including SSE/ISSE), a bias-corrected seeding (density
  adjustment between planes), or a changed incumbent (H16 priors
  integrated, bucket definition changed, 24-bit-heavy corpus shift)
  that invalidates §6's reasoning. Absent one of those, a killed
  H97 stays killed; damping-shift tuning on seen numbers is
  explicitly not a revisit condition.

## 9. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
