# Wave259 Track2 — H54 preregistration: mid-leaf entropy-context-state reset lane

Scratch only (`~/workspace/flitzsound-work/wave259/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H54 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H53 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **the lifecycle of the entropy-model state inside one
leaf, and nothing else.** The candidate codes the identical
residual bit sequence, in the identical plane-major order, with
identical predictor, cascade, segmentation, contexts, models,
mixer, ISSE stage, correction/local-max tables and Mode-3/mlp48
union as the incumbent enhanced bitplane leaf. The single change:
at one transmitted sample offset `s` within the leaf, applied in
**every plane**, all entropy-model state is reinitialised to its
leaf-start values immediately before coding sample `s` of that
plane (§2). No context is added, split or rekeyed; no value is
relabelled; no probability is transformed pointwise; nothing is
learned or trained. The only transmitted data are a selector bit
and a 2-bit reset-offset menu index, both charged (§3).

## 0. Duplication check (H1–H53 + integrated/closed negatives)

Scan method (light grep, this track, checker-verified with bounds
that cannot rot: track READMEs in waves ≤258, own directory
excluded, plus `supervision.log`): highest H number used is
**H53** (wave258 track2, per-context online prediction-bias
cancellation), so this lane is **H54**, unused elsewhere
(checker-asserted: zero `H54` word hits in the bounded corpus).
Lane names H1–H53 (wave258 track2 §0 consolidated list plus H53):

- H1 side-info predictive coding; H2 mixture-of-experts gating;
  H3 backward-adaptive LPC; H4 sparse long-lag taps; H5
  entropy-state inheritance; H6 range truncation + predicted-
  value context; H7 monotone warp predictor; H8 inter-channel
  fractional delay; H9 exact-pattern modes (killed); H10
  entropy-objective IRLS LPC; H11 arithmetic tail truncation
  (killed); H12 lag-windowed autocorrelation LPC (killed); H13
  nonlinear sign/envelope taps; H14 time-reversed leaf; H15
  fused sign pass; H16 population priors; H17 nibble-symbol
  lane; H18 mixer-weight menu; H19 intercept menu; H20 cascade
  stage-order menu; H21 adaptation-rate menu; H22 context-
  granularity menu; H23 max-plane elision; H24 cross-band
  harmonic correction; H25 two-phase scan; H26 decorrelation
  trajectory k(t); H27 zero-run tokens; H28 frequency-warped
  LPC; H29 median-clamped LPC; H30 pole-zero ARMA; H31 Hilbert
  quadrature; H32 modulated-delay; H33 fractional-difference;
  H34 morphological envelope pull; H35 BWT permutation; H36
  GARCH variance context; H37 distance-transform context; H38
  set-partitioning tree; H39 changepoint segment-age context;
  H40 top-share dominance; H41 mass-asymmetry; H42 own-
  magnitude-tier refinement; H43 leaf-position quartile; H44
  same-plane previous-bit; H45 next-sample magnitude mirror;
  H46 model-surprise; H47 visit-gap recency; H48 own parent-bit
  refinement; H49 own-excess-over-neighbourhood-max refinement;
  H50 Gray-coded zigzag residual bitplane; H51 per-leaf
  temperature (logit-scaling) recalibration; H52 same-plane
  current-bit streak-length (semi-Markov duration) context;
  H53 per-context online prediction-bias cancellation.

Keyword grep over the bounded corpus above (checker-verified):
"context-state reset", "entropy-state reset", "reset point",
"adaptation poisoning", "context ageing", "mid-leaf" — **zero
hits** each. Disclosed neighbours, not hidden: "state reset"
occurs once (wave241) for the incumbent leaf-boundary reset that
H5 inheritance would remove; EXTREME.md B/C/D/E lanes include
C8 DP segmentation with state-carryover pricing, C11 residual
reordering, D4 parity two-pass, E7 predictor-disagreement (also
already a Mode-3 feature), E8 rounding error-feedback — none
reinitialises entropy-model state mid-leaf.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H54 is not it |
|---|---|
| H5 entropy-state inheritance | Carries state *across* leaf/segment boundaries (more memory). H54 is the opposite direction *inside* one leaf: deliberately forgetting prefix-adapted state at offset `s` in every plane, carrying nothing across any boundary |
| H16 population priors | Changes the *initial* state values at leaf start. H54 keeps incumbent initial values exactly and only re-applies them mid-leaf; the mechanism is when state is forgotten, not what it starts from |
| H21 adaptation-rate menu / H22 context-granularity menu | Transmitted choice of learning rate / context partitioning, state evolving continuously. H54 transmits no rate or granularity; adaptation within prefix and suffix is incumbent, with one discontinuous reinitialisation between them |
| H39 changepoint segment-age context | Adds a context keyed by inferred regime age; all incumbent state keeps adapting through the changepoint. H54 infers nothing, adds no context, and discards the state itself at a transmitted offset |
| Incumbent segmentation / C8 DP segmentation | Splits the leaf: new predictor fit, new side-info, new residual sequence. H54 keeps one leaf, one predictor, identical residuals and bit order; only entropy-model state restarts, at 3 charged bits |
| H47 visit-gap recency / H52 streak-length context | Add context components keyed by state-history functionals. H54 adds no component and reads no history functional; it resets the components that exist |
| H51 temperature recalibration / H18 mixer-weight menu | Transform or reweight the final probability. H54 transforms no probability pointwise; probabilities differ only because the state producing them was reinitialised |
| Pooled/component (closed, charged negative to N=141); D1 non-causal FIR (rejected); h64 (failed gate); standalone MLP/GRU, B10 CTW (negatives); C9 integer MDCT / transform lanes | No cross-leaf/track sharing, no future sample (reset offset is transmitted and charged, state is a function of the decoded prefix only), no learned model or training, no context tree, no transform |

Incumbent grounding (`docs/FORMAT.md` method 3, as recorded
wave249–258): zigzag residuals plane by plane MSB-first,
primary `ctx[24][2][2][2]`, ICM count states, second model on
`prev_mag`, enhanced `p_mix` (mode 2 adds cross), ISSE logit
stage, correction + local-max learned tables, Mode-3/mlp48
union, exact-size portfolio admission. H54 is one more
exact-admission candidate in that discipline, differing only in
entropy-state lifecycle.

## 1. Observation / why it could help beyond the existing stack

Entropy contexts are adapted on the leaf prefix and then price
the suffix. Where a leaf straddles a regime change (onset,
instrument entry, level jump) that segmentation did not split —
because splitting costs a predictor refit plus side-info — the
prefix-adapted state is adaptation poisoning: every context
prices suffix bits from the wrong regime until it re-adapts.
Adaptation rate shift 5/6 re-adapts a single context in tens of
bits, but the stack has many contexts (primary × plane bucket ×
significance pattern, second, SSE/ISSE, ICM, local-max, cross),
each visited sparsely, so aggregate re-warmup after a regime
change is plausibly hundreds to thousands of bits per affected
leaf. A 3-bit transmitted reset isolates the suffix regime in
every plane at once, without paying segmentation side-info.
Advance needs 361,648 net bits (§3); illustratively that is
~362 bits saved on each of 1,000 regime-straddling leaves, or
~36 bits on each of 10,000 — reachable only if mid-leaf regime
changes are common at leaf granularity, which is precisely what
is unmeasured. The countervailing cost is real: on stationary
leaves the reset discards useful state and the suffix re-warms
from scratch, so exact admission (§3) must refuse those leaves.

## 2. Frozen mechanism (no tuning after seeing held-out data)

2.1 Offered leaves: incumbent enhanced bitplane leaves with
sample count `N ≥ 256`. Smaller leaves are never offered (no
selector bit charged for them).

2.2 Menu (frozen): reset fraction `f ∈ {1/4, 1/2, 3/4}`,
`s = floor(f·N)`, transmitted as a 2-bit index when selected
(index 3 unused/reserved, decoder must refuse it).

2.3 Reset semantics: in each plane, immediately before coding
sample `s`, reinitialise **all entropy-model state** to its
leaf-start values: primary/second/SSE/ISSE adaptive contexts,
ICM count states, cross contexts, primary-context bit
histories, and any mixer state. Learned correction/local-max
*tables* are constants, not state, and are untouched.
Decoded-data state is **not** reset: `significant[]`, bit-width
arrays and higher-plane values persist exactly as incumbent —
they are data the decoder has already recovered, and resetting
them would corrupt reconstruction.

2.4 Everything else incumbent: predictor, cascade, residuals,
zigzag, plane order, sample order, context definitions, model
weights, adaptation rates, arithmetic coder.

2.5 Decoder determinism/cost: `s` is derived from transmitted
`f` and leaf `N` by one integer multiply/shift; the decoder
compares the sample index against `s` once per coded bit and,
on equality in each plane, memsets bounded fixed-size state
arrays to their initial values. No division, no floating
point, no data-dependent branching beyond the index compare;
encoder and decoder state sequences are identical by
construction because both reset at the same coded-bit
coordinates. Decode cost is O(state size) per plane plus one
compare per bit — negligible against incumbent per-bit work,
and no extra memory.

2.6 Controls (diagnostic, not candidates): (i) placebo reset
at `s = 0` must reproduce incumbent bits exactly and lose by
exactly the charged selector+index bits — any other result
falsifies the implementation, not the lane; (ii) fixed
`f = 1/2`-only ablation prices how much of any win is menu
choice vs reset itself; (iii) state-halving (counts halved
instead of reinitialised) is a diagnostic only and may not be
substituted for the registered candidate after seeing data.

## 3. Exact-size admission and charged bits

Per offered leaf, the candidate is admitted only if its exact
coded size, **including 1 selector bit for every offered leaf
and the 2-bit menu index on selected leaves**, is strictly
smaller than the incumbent exact coded size for that leaf;
otherwise the incumbent leaf is coded (selector bit still
charged). No estimated sizes anywhere: admission and the
falsifier total use exact arithmetic-coded bytes. Downside is
therefore bounded by the selector/index charge alone:
net saving `S ≥ −(offered_leaves + 2·selected_leaves)/8` bytes
(illustration only: 10,000 offered leaves ⇒ selector cost
1,250 B before any win).

## 4. Gates (frozen)

Denominator: held-out 33 total **90,411,667 B**. Net saving `S`
= 90,411,667 − H54 exact total on the same held-out 33.

- **Kill:** `S ≤ 18,082 B` (= floor(0.02% × 90,411,667)).
- **Advance:** `S ≥ 45,206 B` (= ceil(0.05% × 90,411,667)
  = 361,648 bits).
- Between: undecided; no re-tuning of menu, fractions, `N`
  floor, or reset semantics on held-out data, and no second
  held-out shot with altered parameters.

## 5. Honest prior

Modal outcome: **kill/undecided**. P(advance) ≈ 2%. Prior range
for `S`: −4,521 B to +27,124 B (−0.005% to +0.03%). For: regime
changes inside leaves are real in music, segmentation is coarse
and side-info-expensive, and the reset is nearly free to
transmit. Against: incumbent adaptation is already fast,
segmentation plus per-plane-bucket context separation already
isolate much regime change, suffix re-warmup repays part of any
isolation win, and exact admission can only select leaves where
the reset already won — it cannot create headroom where the
mechanism has none. Most likely the win concentrates in too
few leaves to clear 18,082 B net of selector charges.

## 6. Status

Preregistered only. **No gain claimed. NOT run.** No repo edit,
no encode, no measurement on real audio this track; checker
synthetic illustrations are not evidence. Falsifier runs only
post-form-2 / as coordinator orders, behind the H13–H53 queue.
