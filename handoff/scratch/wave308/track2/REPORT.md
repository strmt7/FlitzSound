# Wave308 Track2 — H102 preregistration: per-bucket discounted-log-loss Hedge (multiplicative-weights) reweighting of the fixed enhanced-bitplane component mix, exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave308/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, **NOT run**, no gain claimed. Execution
is gated behind form-2 / explicit authorisation, exactly as for
H35–H101. Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on real
audio; preregistration only.** Checker: `check.py` (stdlib); its
synthetic vectors are arithmetic/fixed-point checks only, labelled
synthetic, and are **not evidence** of any compression effect. Real
data only at any future stage; no synthetic audio (§5).

## 0. Numbering, inventory, distinctness (verified, not assumed)

Prior H titles inventoried by grep over
`~/workspace/flitzsound-work/wave*/track*/*.md` (top-level
preregistration/report files, waves ≤307), with H90–H101 read from
their title lines: H90 exact-repeat plateau pull; H91 geometric
difference-ratio pull; H92 mirrored bitplane scan; H93
backward-adaptive Rice parameter; H94 residual first-difference
lane; H95 lag-2 neighbour partial-magnitude context; H96
adjacent-pair joint two-bit symbol / odds-ratio coupling; H97
cross-plane adaptation-state seeding; H98 dual-timescale ICM
count-state mixing; H99 online per-bucket affine logit
recalibration; H100 per-state hypergradient (IDBD) learning rate;
H101 Laplace posterior-variance predictive logit shrinkage. The
H1–H89 inventory is as listed in wave307/track2 §0 (read directly
this wave) and is not repeated here; no title in H1–H101 describes
reweighting mixture components by their own realised coding loss.
`H102` occurs in prior waves **only** as a successor placeholder
inside H101's preregistration ("a successor lane (H102+)", "of
those is a successor lane (H102+) with its own preregistration",
wave307/track2) — no H102 lane, mechanism, or measurement exists.
Therefore this lane is **H102**.

Zero-hit distinctness greps (run this wave; re-run inside
`check.py` over prior-wave top-level `.md` files, waves ≤307, and
over the named scratch dirs' `.md` files, bounded so this document
cannot rot the check):

```
for t in "hedge algorithm" "multiplicative weights" \
  "expert advice" "exponentiated gradient" "regret minim" \
  "online expert" "per-component loss" "component log-loss" \
  "discounted log-loss" "loss accumulator"; do
  grep -R -i -l -- "$t" wave*/track*/*.md        # waves <=307
  grep -R -i -l --include='*.md' -- "$t" coeff-scratch \
    competitors-scratch corpus10-scratch gap3-scratch moe-scratch \
    rotation-scratch scratch-neural-pred sparse-scratch \
    wave300 wave301 wave302 wave303 wave304 wave305 wave306 wave307
done
# result: no files listed for any term in either search (zero hits each)
grep -R -l -- "H102" wave*/track*/*.md
# result: wave307/track2/REPORT.md only (successor placeholder, above)
```

Disclosed neighbours, not hidden (§7 separates each): H18
mixer-weight *menu* (a transmitted/frozen choice among weight
sets, not loss-driven online reweighting); H98 dual-timescale ICM
count-state mixing (two count states of one component, not
component weights); H99/H100/H101 (affine logit stage after the
mix: recalibration, its learning rate, its shrinkage — none
touches the mix weights); H2 causal mixture-of-experts (predictor
experts gated by context, not entropy components weighted by
realised loss); H61 parent-marginal partial pooling (count
shrinkage); and the incumbent Mode-3 bundle's
`visits/(visits+k)` component confidence weights (a visit-count
discount inside the bundle/mlp48 path, not a per-component
log-loss tracker in the enhanced bitplane mix, which today uses
fixed weights — §1).

## 1. Idea in one paragraph

In the incumbent enhanced bitplane stack (`core/src/codec.cpp` at
`bf0b415`, `BitplaneModel::probability`, enhanced modes 1/2), the
pre-ISSE mixture is a **fixed** population-weighted average of
component probabilities: `p_mix = (2·cs_ctx + cs_ctx2 + isse)/4`,
or `(2·cs_ctx + cs_ctx2 + isse + 2·cross)/6` when cross-channel is
enabled. Those 2:1:1(:2) weights are the same for every plane
bucket, leaf, track and stereo relationship, even though the
relative quality of the components is not: cross is near-useless
when the channels decorrelate and dominant when they lock; the
ISSE table is strong on stationary tonal material and stale after
transients; `cs_ctx2` earns its weight only where previous-sample
magnitude is informative. Nothing downstream can repair a wrong
*relative* weighting — the affine ISSE logit stage, correction
and local-max tables all see only the already-mixed scalar.
H102 replaces the fixed weights with **per-bucket online expert
weighting** (Hedge / multiplicative weights, the classic
prediction-with-expert-advice scheme): each component accumulates
its own discounted realised log-loss within the leaf, weights are
`prior_j · exp(−L_j/8)` with the incumbent 2:1:1(:2) as the prior,
so the lane starts bit-identical to the incumbent mix and drifts
only as fast as realised evidence accumulates, per plane bucket.
No parameter is transmitted; the loss state is a pure function of
already-decoded bits and component probabilities the decoder
already computes. The arm is exact-admitted per leaf against the
full incumbent portfolio with a charged 1-bit selector. Honest
counterweight: the components are highly correlated (all estimate
the same bit), the frozen downstream tables were trained around
the fixed mix and may already absorb its average error, and
per-bucket loss tracking adds adaptation noise on short leaves —
only the *heterogeneity* of component quality across
buckets/leaves is left to win, which may be far below the advance
gate. §6 prices that; the rotated-bucket placebo (§5.2b) separates
genuine per-bucket loss tracking from generic weight jitter.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H102; any change is a successor lane (H103+), not a
re-roll:

1. **Scope / selector.** Offered leaves = leaves whose incumbent
   exact-trial portfolio includes the enhanced bitplane modes 1/2
   (`allow_arith` and ≥ 256 residuals in `write_residuals`, the
   same scope as H96–H101). Selector is 1 bit in the method-3
   header, present iff the emitted leaf is method 3 mode 1 or 2,
   charged in exact coded size in both arms and both §5 totals
   whenever a mode-1/2 leaf is emitted, including leaves where
   the H102 arm is rejected. Selector `0` = incumbent coding,
   bit-identical apart from the selector bit. Selector `1` =
   §2.2–2.4. Leaves emitted as Rice, partitioned Rice, arithmetic,
   plain bitplane (mode 0), or mode-3 bundle/mlp48 carry no
   selector and are byte-identical; the H102 arm must beat all of
   them with its selector charged.
2. **State (complete list).** Per plane bucket `b ∈ [0,24)` and
   component `j ∈ {cs_ctx, cs_ctx2, isse, cross}`:
   `L_q8[b][j]` (int32, Q8 discounted cumulative log-loss in
   bits), cold start 0, reset at every leaf start. Nothing else
   is added; no state crosses a leaf, frame, track, or pool
   boundary. (96 int32 = 384 B.)
3. **Mixture (before the bit is coded, replacing only the fixed
   weights).** Component probabilities are the incumbent Q15
   values `p_j` (clamped to `[1,32767]` as incumbent), priors
   `prior = (2,1,1)` or `(2,1,1,2)` with cross, exactly the
   incumbent numerators. With `Lmin = min_j L_q8[b][j]` over the
   active components and `d_j = min(255, (L_q8[b][j]−Lmin)>>4)`
   (units of 1/16 bit of excess discounted loss):
   `w_j = prior_j · kHedgeW[d_j]`, where the frozen table is
   `kHedgeW[d] = round(4096 · exp(−d/128))` for `d ∈ [0,255]`
   (i.e. `exp(−excess_loss_bits/8)`; a component running
   0.01 bits/bit worse than the best over the effective window
   loses ≈27% relative weight, 0.1 bits/bit worse loses ≈96%).
   `p_mix = clamp(Σ w_j·p_j / Σ w_j, 1, 32767)` (int64,
   truncating division). At cold start all `L_q8 = 0`, so
   `w_j ∝ prior_j` and `p_mix` is the incumbent mix exactly.
   Everything downstream is incumbent and unchanged in form and
   order: `pend_ix = kLogitQ12[p_mix]`, affine `iw0/iw1` stage,
   correction table, local-max table.
4. **Update (exact, after the bit is coded/decoded).** For each
   active component, with `q_j = bit ? p_j : 32768−p_j` (Q15
   probability the component assigned to the realised bit):
   `loss_q8 = kNegLog2Q8[q_j>>7]`, frozen 256-entry table
   `kNegLog2Q8[i] = round(−256·log2((i+0.5)/256))` capped at
   `256·8=2048`; then `L_q8[b][j] += loss_q8 − (L_q8[b][j]>>8)`
   (discount timescale 256 visits to bucket `b`; saturating
   arithmetic, `L_q8` bounded by ≈256·2048). All incumbent
   updates (context/ISSE/cross counts, `iw0/iw1` gradient using
   incumbent `pend_p`, history) are unchanged, so H102 cannot
   perturb any trajectory except through `p_mix` and the `iw0/iw1`
   values that follow from it. Cross is an active component iff
   `cross_enabled` for the leaf, exactly as incumbent; in
   mono/mode-1 leaves it neither mixes nor accumulates loss.

Decoder-derivable: the decoder computes the same `p_j` in the
same order, applies §2.3 before decoding each bit and §2.4 after,
so encoder/decoder `L_q8` trajectories are identical by
construction; no side information beyond the charged selector.

## 3. Why it could help (and why it might not)

- **Regret guarantee, scoped honestly.** Multiplicative weights
  is the minimax-optimal online scheme: per bucket, cumulative
  mixture log-loss stays within `O(sqrt(T·log K))` bits of the
  best *fixed* component in hindsight (K ≤ 4), and the discounted
  variant tracks a slowly drifting best component. The incumbent
  fixed mix has no such guarantee per bucket/leaf — it is optimal
  only on population average. Where one component is persistently
  better in a bucket (cross on locked stereo, ISSE on stationary
  planes, `cs_ctx` after transients), H102 moves weight there
  within ~hundreds of bucket visits; where components are equal,
  it stays at the incumbent prior.
- **Orthogonal axis.** H99–H101 all act on the scalar logit
  *after* mixing; none can express "trust cross less in bucket
  17 of this leaf". H102 is the first lane to make the mix itself
  adaptive, and it composes with (does not duplicate) any of
  them — but it is preregistered and would be measured alone
  against the incumbent, not stacked.
- **Counterweights.** Components are correlated, so the best
  fixed *mixture* usually beats the best single component and the
  headroom over 2:1:1(:2) may be small; downstream frozen tables
  were trained around the fixed mix, so reweighting shifts the
  `p_mix` distribution they calibrate; discount timescale 256 and
  temperature 8 bits are frozen judgements, not fitted; short
  leaves may not accumulate enough per-bucket evidence to repay
  adaptation noise (exact admission caps the downside at the
  selector bit, but also caps measured upside to leaves where it
  genuinely wins).

## 4. Cost / MACs note

Per coded bit: ≤4 table lookups + ≤4 multiply-adds for the
weighted mix and ≤4 lookups + ≤4 shift-adds for the loss update —
≈16 simple integer ops/bit, **0 MACs/sample** in the neural sense
(no matrix, no per-sample model; cf. Mode-3/h48 at 5,424
MACs/bit). At ≈10–16 coded bits/sample this is roughly
160–260 simple ops/sample worst case on mode-1/2 leaves only,
state 384 B, two small frozen tables (256×uint16 + 256×uint16).
Encode cost adds one exact trial of mode-1/2 leaves (same class
as H96–H101 arms); decode cost is the per-bit ops above. No GPU
relevance; speed is not the gate at this phase, but nothing here
forecloses the players.

## 5. Future protocol (NOT run; gated)

1. **Gate order.** Form-2 sequence first; H102 executes only on
   explicit authorisation after the freeze lifts, on real
   licence-verified audio only, exact coded bytes (not leaf-bit
   proxies) as the metric.
2. **Arms, frozen.** (a) Incumbent portfolio; (b) H102 as §2;
   (c) **placebo**: identical machinery but bucket index rotated
   (`b → (b+7) mod 24`) for loss lookup/update — same weight
   jitter, wrong bucket; H102 must beat the placebo, not just
   the incumbent, for the mechanism claim; (d) ablation with
   temperature halved/doubled is a successor lane, not a re-roll.
3. **Measurement.** Whole held-out 33 e8 exact bytes, selector
   charged as §2.1, per-track wins reported, no pooling across
   tracks beyond the stated total. One shot at the frozen
   constants; a miss is a kill, not a tuning invitation.

## 6. Gates and honest prior

Held-out total 90,411,667 B (90411667B). Arithmetic (verified in
`check.py`): 0.02% × 90,411,667 = 18,082.3334 → kill threshold
**≤18,082B** saved (18082B, floor); 0.05% × 90,411,667 =
45,205.8335 → advance threshold **≥45,206B** saved (45206B,
ceil). Saving ≤18,082B (or losing to the placebo) kills H102;
18,083–45,205B is undecided/no-land; ≥45,206B advances to a
landing proposal (still Greg's decision, still post-form-2).

**P(advance) = 3%**, P(undecided) = 12%, P(kill) = 85%.
Reasoning: base rate — of H1–H101, the few executed lanes were
killed at their gates (H9, H11, H12) or left undecided, and no
H-lane has yet cleared a 0.05% whole-file advance; recent
entropy-stack increments (h64's +0.0016 pp, Mode-3/h48's −0.3203%
leaf bits for a whole trained model) show how hard 0.05% of
whole-file bytes is for a single-stage change. In H102's favour:
it acts on every mode-1/2 bit, targets a genuinely unadapted
quantity (relative component weights), and cross-component
quality variance across stereo material is real (cross alone was
−0.154% vs enhanced on 27/33 in the incumbent's own probe, so
mis-weighting it per leaf plausibly costs a fraction of that).
Against: correlation of components, downstream tables trained
on the fixed mix, and adaptation noise. 3% is a judgement, stated
before any measurement; the placebo arm exists precisely because
a small positive could be jitter, not mechanism.

## 7. Relation to AI / pool / component tracks (by name)

- **AI Mode-3/h48:** shipped, −0.3203% exact held-out leaf bits
  (whole-file unmeasured), h64 gate FAILED and not integrated.
  H102 is not an AI lane: no training, no learned parameters
  beyond frozen constants, and it operates in the enhanced
  bitplane mix that Mode-3 bundle/mlp48 leaves bypass (selector
  absent there, §2.1). If both ever land, interaction must be
  re-measured, not assumed additive.
- **Corpus-449:** gated and untrained (dumps/training still
  blocked behind form-2/RAM and Greg's recorded choices). H102
  needs no corpus and no training; it neither uses nor unblocks
  corpus-449, and its frozen constants must not be fitted on it
  post hoc (that would be a successor lane).
- **Pooled compression:** closed negative at scale (leave-one-out
  ≤0.009% charged negative; N=50–141 scaling charged negative).
  H102 is strictly within-leaf, no cross-track state, no pool —
  it neither revives nor depends on pooling.
- **Component decomposition:** prior component/repeated-sound
  directions are negative or closed (exact-pattern H9 killed,
  stem-atom and related probes negative). H102's "components"
  are entropy-model components (cs_ctx/cs_ctx2/isse/cross), not
  audio components/atoms; no decomposition, dictionary, or
  pattern library is involved.
- **Nearest H neighbours:** H18 (transmitted mixer-weight menu —
  static choice, side info), H98 (dual-timescale counts within
  one component), H99/H100/H101 (post-mix affine stage), H2
  (context-gated predictor experts), H61 (count partial pooling).
  None tracks realised per-component log-loss to reweight the
  mix online; that is H102's sole claim to distinctness, backed
  by the zero-hit greps in §0.
