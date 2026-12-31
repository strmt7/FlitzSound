# Wave302 Track3 — H96 preregistration: adjacent-pair joint two-bit symbol coding with online odds-ratio coupling over the enhanced bitplane stack, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave302/track3/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, nothing run, no gain claimed. This lane is
**not executed** here: execution is gated behind form-2 / explicit
authorisation, exactly as for H35–H95.

## 0. Numbering (verified, not assumed)

- Wave298/track3 = **H92** mirrored (reverse-sample-order) bitplane
  entropy scan; wave299/track3 = **H93** backward-adaptive Rice
  parameter; wave300/track3 = **H94** residual first-difference
  (delta-of-residual) entropy lane; wave301/track3 = **H95**
  decoder-derivable lag-2 neighbour partial-magnitude context split.
  Confirmed in the wave298–300 `SUMMARY.md` files and the H95
  preregistration title.
- `H96` occurs in prior waves **only** as a successor placeholder
  inside H95's preregistration ("a new lane (H96+)", "a successor lane
  (H96+)") — no H96 lane, mechanism, or measurement exists. Therefore
  this lane is **H96**. `check.py` re-asserts this by grep.

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (method 3, modes 1/2,
plane-major, MSB-first; `core/src/codec.cpp` at `bf0b415`,
`encode_residuals_bitplane` / `BitplaneModel`), every residual bit is
coded as an independent binary event given its context: the primary
key `[plane bucket][self_sig][prev_sig][next_sig]`, ctx2 keyed by the
previous sample's higher-bit magnitude bucket, the ±8 local-max
bucket, ICM/ISSE/SSE stages, the learned correction and local-max
tables, and (mode 2) the cross-channel bucket. Nothing in that stack
models the **joint** distribution of two adjacent samples' bits at the
same plane: `prev_sig`/`next_sig` carry only higher-plane
significance, never the neighbour's current-plane bit, so any residual
same-plane adjacency correlation (both-zero clustering on smooth
material, anti-correlation on oscillatory material) is invisible to
the coder. H96 codes each adjacent pair `(2i, 2i+1)` at each plane as
one joint two-bit symbol: the incumbent stack supplies both marginal
probabilities unchanged in form, and a small online-adapted
odds-ratio coupling state per `[bucket][sig_left][sig_right]` tilts
the independent product distribution toward (or away from) equal
bits. The pair is emitted as two binary range-coder events with the
exact joint marginal-then-conditional probabilities, so no new range
coder is needed. Residuals, prediction, scan order, values, pairing
alignment, and every incumbent model rule are otherwise unchanged,
and the lane is exact-admitted per leaf against the full incumbent
portfolio. Honest counterweight: the incumbent contexts already
explain much adjacency structure through significance and local-max
keys, the coupling is a single scalar per context (it cannot express
asymmetric joint structure), and deferring the left bit's model
update until after the pair (§2.4) slightly weakens the right
marginal versus incumbent sequential coding. §6 prices that.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H96; any change is a successor lane (H97+), not a re-roll:

1. **Scope / selector.** Offered leaves = leaves whose incumbent
   exact-trial portfolio includes the enhanced bitplane modes 1/2
   (i.e. `allow_arith` and ≥ 256 residuals in `write_residuals`).
   The selector is 1 bit in the method-3 header, present iff the
   emitted leaf is method 3 mode 1 or 2, charged in exact coded size
   in both arms and in both §5 totals whenever a mode-1/2 leaf is
   emitted, including on leaves where the pair arm is rejected and
   the incumbent enhanced arm is emitted instead. Selector `0` =
   incumbent sequential binary coding, bit-identical to today apart
   from the selector bit itself. Selector `1` = pair-symbol coding
   as below. Leaves emitted as Rice, partitioned Rice, arithmetic,
   plain bitplane (mode 0), or mode-3 bundle/mlp48 carry no selector
   and are byte-identical to today; the pair arm must beat all of
   them with its selector charged to be emitted.
2. **Pairing.** At every plane, samples are paired `(0,1), (2,3), …`
   in leaf-local index (frozen alignment, identical at all planes).
   An odd tail sample is coded with the incumbent binary probability
   and immediate update, unchanged.
3. **Marginals.** For a pair at plane `p`, both marginal
   probabilities `pL`, `pR` ∈ [1, 32767] are computed by the
   incumbent enhanced stack (including cross bucket in mode 2) from
   the **pre-pair** model state, before either bit's update is
   applied. The left marginal uses incumbent keys exactly. The right
   marginal uses incumbent keys with two frozen pre-pair
   substitutions, both decoder-known exactly because higher planes
   of the whole leaf are already decoded: `prev_sig` is the left
   sample's significance **before** plane `p` (not including its
   current-plane bit), and the local-max window is advanced to the
   right position over partial bit-widths (bits above `p` only),
   which the decoder reproduces exactly as it already does for
   `WindowMax`. The ctx2 magnitude bucket already depends only on
   higher bits (`prev_z >> (p+1)`) and is unchanged. No current-plane
   bit of either sample, and no sign bit not yet decoded, enters
   either marginal.
4. **Joint distribution / coupling.** Each context
   `[bucket][sig_left][sig_right]` (24·2·2 = 96 states) holds an
   integer coupling `theta_q8`, initialised to 0 at leaf start,
   clamped to [−512, 512]. With `A_q16 = round(65536 ·
   exp(theta_q8 / 512))` taken from a frozen format-constant table
   (one entry per reachable `theta_q8`; the table, not `exp`, is
   normative), the unnormalised joint weights are
   `w00 = (32768−pL)(32768−pR)·A_q16`,
   `w11 = pL·pR·A_q16`,
   `w01 = (32768−pL)·pR·65536`,
   `w10 = pL·(32768−pR)·65536`
   (64-bit integer arithmetic; maximum ≈ 2^48, no overflow). The
   left bit is coded with `P(bL=1) = clamp((w10+w11)·32768 /
   (w00+w01+w10+w11), 1, 32767)` (integer division, truncating), then
   the right bit with the exact conditional
   `P(bR=1|bL) = clamp((bL ? w11 : w01)·32768 /
   (bL ? w10+w11 : w00+w01), 1, 32767)`. At `theta_q8 = 0` this is
   exactly the independent product of the two marginals.
5. **Updates.** After both bits are coded/decoded, in frozen order:
   (a) incumbent `model.update(bL)` using the left marginal's
   pending state; (b) incumbent `model.update(bR)` using the right
   marginal's pending state (implementation must snapshot the
   `pend_*` state per position, since both marginals are computed
   before either update); (c) coupling update for the pair's
   context: with `e_q15 = (w00+w11)·32768 / (w00+w01+w10+w11)`
   (truncating), `err = (bL == bR ? 32768 : 0) − e_q15`,
   `theta_q8 = clamp(theta_q8 + (err >> 11), −512, 512)`, where
   `>>` on negative values is arithmetic shift (defined in C++20).
   Significance, partial bit-width, `prev_sig`, and window-max state
   then advance exactly as in incumbent sequential coding.
6. **Inverse / determinism.** Decoding mirrors encoding step for
   step: marginals, weights, and both coding probabilities are pure
   integer functions of already-decoded higher-plane bits, the
   transmitted mode/selector, and online state updated only from
   decoded bits, so encoder and decoder derive identical
   probabilities at every bit with no transmitted parameter beyond
   the selector. Bit-exactness is verified by the existing per-frame
   CRC-32C and whole-file SHA-256 of canonical PCM on every encode,
   as today.
7. **Admission.** Encoder computes exact total coded bytes for the
   incumbent portfolio (selector charged on mode-1/2 arms as in
   §2.1) and for the pair arm (payload + selector, including
   flush/padding exactly as the format charges them), and emits the
   smaller. Ties resolve to the incumbent (selector `0` if a
   mode-1/2 leaf is emitted), frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per emitted mode-1/2 leaf, exact coded size, inside admission and both §5 totals, including pair-rejecting mode-1/2 leaves |
| Transmitted parameters | **None.** Pairing alignment, coupling context shape, update rule, clamps, and the `A_q16` table are frozen format constants; `theta_q8` is online state, never transmitted |
| Deferred-update cost | The right marginal forgoes the left bit's immediate model update and its current-plane `prev_sig`; the full effect (good or bad) is inside exact on-size, and the θ≡0 control (§5.2b) isolates it |
| Range / overflow | Weights ≤ ~2^48 in `uint64_t`; probabilities clamped to [1, 32767] exactly as incumbent. Implementation must assert the weight bound and the odd-tail path, not assume them |
| Encoder compute | One extra entropy pass per offered leaf (pair arm trial) plus O(1) integer work per pair. Not a bit cost; stated for honesty |
| Decoder compute/state | 96 `int16` coupling states; per pair, two incumbent marginal evaluations (unchanged count) plus ~10 integer multiplies/divides for weights and conditionals; 0 extra MACs/sample beyond the incumbent mixer. Hardware timing still needed before any ship decision (out of scope for the compression gate) |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count, emitted mode-1/2 leaf count and byte mass as a
  fraction `f` of the measured total (bounds the maximum reachable
  saving), split by mode 1 vs mode 2.
- Admission rate (leaves and bytes), and saving concentration
  (top-1% of admitted leaves' share of total saving).
- Coupling-state occupancy and final `theta_q8` distribution over
  coded pairs, by bucket band. The mechanism predicts saving
  concentrates where |theta| grows large (genuine same-plane
  adjacency correlation the incumbent keys miss); saving with
  theta ≈ 0 everywhere falsifies the stated mechanism even if the
  total is positive, and must be reported as such.
- Selector overhead total (bits), and the θ≡0 control's net size
  (the deferred-update cost in isolation).

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B) —
the same basis as H92/H93/H94/H95, verified against their
preregistrations.
Kill ≤ **18,082 B** = floor(0.02% × 90411667) = floor(18082.3334).
Advance ≥ **45,206 B** = ceil(0.05% × 90411667) = ceil(45205.8335).
Between kill and advance is neither: report and stop, no re-roll.

1. **Stage A (validation-87 only, post-form-2, only when
   authorised).** Implement in scratch; verify bit-exact round-trip
   (CRC + SHA-256) before any size is read. Real data only; no
   synthetic audio. Measure exact bytes, selector charged; report
   §4 diagnostics. Proceed to Stage B only if exact net saving rate
   on validation-87 is ≥ 0.02% of the validation-87 incumbent
   total. Below that, H96 is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged incumbent control — selector `0` forced;
   must measure as pure selector overhead on mode-1/2 leaves
   (validates charging);
   (b) θ≡0 placebo control — identical pairing, deferred updates,
   pre-pair right-marginal keys, and charging, but coupling update
   disabled so `theta_q8` stays 0 (independent product). If the
   placebo saves comparably to H96, the effect is an artefact of
   deferred-update/pre-pair keying, not of joint adjacency
   modelling, and H96's mechanism claim is falsified regardless of
   the headline number.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism and settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H96 as registered is not to be re-rolled: no pairing-offset
   variant, no coupling-context reshaping, no update-rate tuning,
   no asymmetric-joint extension, no scope change after seeing
   Stage A/B numbers. Any of those is a successor lane (H97+) with
   its own preregistration. If any of H92–H95 lands first, H96 must
   be re-baselined against the new incumbent before measurement;
   savings are never summed across lanes without a joint
   preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **4%**;
P(between kill and advance) ≈ 16%; P(kill ≤ 18082B) ≈ 80%.
Reasoning: same-plane adjacency correlation is real in principle and
the incumbent stack provably cannot see the neighbour's current-plane
bit, and unlike context-split lanes the coupling adds only 96 states
so dilution is minimal — that is the 4%. Against it: significance
keys, ctx2, and the ±8 local-max bucket already absorb much of the
adjacency structure indirectly; a single symmetric odds-ratio scalar
per context is a coarse summary of the true joint; the deferred
update and pre-pair `prev_sig` weaken every right marginal; and the
long H35–H95 sequence shows this stack's remaining headroom per lane
is small, with no entropy lane to date clearing the advance gate on
its own. No gain is claimed; nothing has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H96 is not them:

| Prior lane / direction | Difference |
|---|---|
| H92 mirrored (reverse-sample-order) bitplane scan | H92 changes the order bits are presented to the model. H96 keeps incumbent order, values, and marginals; only the joint distribution of each adjacent pair is modelled |
| H93 backward-adaptive Rice parameter | Rice leaves, parameter tracking. H96 never touches Rice leaves and has no Rice parameter |
| H94 residual first-difference entropy lane | H94 transforms the residual values (`d_n = r_n − r_{n−1}`). H96 transforms nothing; the identical residual bit sequence is coded with a joint pair distribution |
| H95 lag-2 neighbour partial-magnitude context split | H95 enriches the marginal context key with a lag-2 class. H96 adds no context feature to either marginal; it couples the two marginals of an adjacent pair, a different mathematical object (joint vs marginal conditioning) |
| H44 same-plane previous-bit context | Closest neighbour. H44 splits the marginal context by the previous sample's current-plane bit (causal, asymmetric, state-diluting). H96 is symmetric in the pair, also adjusts the left bit's coding probability via the joint marginal, uses one scalar coupling per context instead of a split table, and defers updates — a different model family, with the θ≡0 control separating coupling from keying effects |
| H17 nibble-symbol arithmetic; H68 Haar pair transform; H55 cross-channel sign-pair deferral; H64 adjacent-pair coefficient descent | H17 groups bits vertically within one sample; H68 transforms pair values; H55 defers sign bits across channels; H64 optimises predictor coefficients. H96 groups horizontally across adjacent samples at one plane, transforms no values, and touches neither signs-as-a-class nor coefficients |
| H25 two-phase significance/refinement scan; H20 stage-order menu; H21 adaptation-rate menu; H22 context-granularity menu; H51 temperature recalibration; H61 partial pooling of ICM states | Scan order, transmitted menus, marginal recalibration, and state pooling respectively. H96 transmits nothing beyond the 1-bit selector, recalibrates no marginal, and pools no states; coupling is online joint structure, not a menu |
| H54 mid-leaf context-state reset; H5 entropy-state inheritance; H16 frozen population priors | State lifecycle / initialisation. H96 changes neither reset, inheritance, nor priors; incumbent state lifecycle is untouched apart from the frozen within-pair update deferral |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR, E4 polyphase predictors (per `~/memory/topics/flitzsound.md` and prior preregistrations) | H96 is single-file, causal (higher-plane bits and decoded pairs only), per-leaf, no pool, no components, no learned model, no companding, no channel mixing beyond the incumbent mode-2 cross bucket, no non-causal taps, no phase-split prediction. None of the closed directions is reopened |

Keyword greps backing the table (run by `check.py` over prior-wave
preregistration documents): "adjacent-pair joint", "two-bit symbol",
"odds-ratio coupling", and "pair-symbol" occur in **no** prior
preregistration. H96 is therefore the first preregistration of this
mechanism.

## 8. Failure modes

- **Adjacency already explained:** significance/local-max/ctx2 keys
  absorb the usable same-plane correlation; theta stays near 0 and
  the lane dies at selector plus deferred-update cost.
- **Deferred-update tax dominates:** weakening every right marginal
  costs more than the coupling recovers, worst on short leaves;
  exact admission then rejects almost everywhere.
- **Placebo parity:** θ≡0 control saves comparably → keying/deferral
  artefact, mechanism falsified (§5.2b).
- **Pending-state snapshot bugs:** computing both marginals before
  either update is the one structural change to `BitplaneModel`
  usage; a `pend_*` snapshot error would break bit-exactness.
  CRC/SHA-256 verification before any size is read (§5.1) is the
  guard, and any mismatch kills the run, not the gate.
- **Interaction:** if H92/H94/H95 (overlapping offered leaves) lands
  first, the baseline and adjacency statistics change; §5.5
  re-baselining is mandatory, and joint admission would need its
  own preregistration.

## 9. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
