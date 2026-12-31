# Wave349 track2 — H194 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY for this
lane: no repo file edited, nothing landed/committed/released/tagged,
nothing compiled, encoded, trained, or measured.
**No compression gain claimed or measured. The experiment was not
run in this wave.** Status: **PREREGISTERED NOT RUN**, gated behind
form-2 / RAM and explicit authorization for a heavy exact run
(training plus exact encode). Freeze F2 stands; nothing landed.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total **90,411,667 B**, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.
Compression only; real licence-verified data only.

## Numbering / duplication check (done before writing)

Checked, in scratch under `~/workspace/flitzsound-work/`:

- `wave328/track-b/registry_h1_h138.tsv` — full H1–H138 titles.
- H139–H150 headings in wave328/wave329 (`track-b`/`hseries`),
  H151–H186 headings in wave330–wave338 `track2/REPORT.md`,
  H187–H190 in wave342–wave345, H191 (wave346 boustrophedon),
  H192 (wave347 zigzag XOR-delta), and
  `wave348/track2_h193_preregistration.md` (exponent/mantissa
  split), read for mechanism/protocol wording.
- Keyword scan over the H1–H138 registry and wave328–wave348
  Markdown: `hyperprior` 0 hits, `hyper-prior` 0, `autoencoder` 0,
  `VAE` 0, `transmitted latent` 0; `latent` occurs only as H176's
  state-space "latent component" wording (wave336) and an
  unrelated "latent, not live" audit remark (wave338 track4).
  `H194` occurs only as generic successor wording ("H194+",
  never a rerun) in the H193 preregistration — no H194 heading,
  title, or mechanism. **H194 is the next free number.**
- Closest priors are differentiated in the distinctness section
  below; no prior lane transmits a learned latent summary of the
  current leaf to condition the entropy model.

## H194 — Small-AI hyperprior: per-leaf transmitted quantized latent, chosen by analysis-by-synthesis, expanded by a frozen tiny decoder into a per-subblock probability-recalibration field over the incumbent bitplane stack, latent and selector fully charged, exact-admitted per leaf

- **Hypothesis / mechanism:** The incumbent entropy stack is
  causal/online: its probability for each residual bit is formed
  from past samples and transmitted leaf parameters, so it cannot
  know that *this* leaf is about to get louder, quieter, denser,
  or sparser than its recent past suggests until adaptation
  catches up. H194 buys exactly that missing information in
  compressed form, in the spirit of the hyperprior in learned
  compression, adapted losslessly and with no sample prediction:
  - For an eligible leaf (below) the encoder may transmit a
    quantized latent vector `z` of exactly 32 components, each
    in {−8, …, 7} (4 bits/component before entropy coding).
  - A frozen tiny hyper-decoder (architecture caps below; exact
    integer specification and weight hash frozen in the run
    amendment before any validation/held-out scoring) maps `z`
    to a recalibration field over 16 equal subblocks of the
    leaf: per subblock j, a temperature `a_j ∈ [0.5, 2.0]` and
    an intercept `b_j ∈ [−1, 1]`, linearly interpolated between
    subblock centres to each sample position t, giving
    `a(t), b(t)`. The incumbent's final bit probability p for
    every bitplane bit of sample t (sign plane included, same
    field; no per-plane parameters) is recalibrated as
    `logit p′ = a(t) · logit p + b(t)`, then handed to the
    arithmetic coder. Residual values, predictor, leaf
    boundaries, sample order, contexts, and adaptation are
    otherwise unchanged; adaptation updates on the true bits
    exactly as in the incumbent.
  - There is **no encoder network**. `z` is chosen per leaf by
    analysis-by-synthesis: deterministic coordinate descent
    from `z = 0`, each component tried over its full 16-value
    range in fixed order, at most 3 passes, minimising the
    estimated total `payload bits under p′ + latent bits under
    the frozen factorised prior P(z)`; ties keep the incumbent
    component value, and a final exact-size admission (below)
    decides on/off. The search procedure, pass count, and
    estimation method are frozen in the run amendment; changing
    them after seeing held-out numbers is a successor lane.
  - `P(z)` is a frozen factorised prior: one learned 16-entry
    probability table per component (32×16 entries, shipped
    with the model, disclosed), used both to arithmetic-code
    `z` and to price it during search/admission.
  - Rationale, strongest form: online adaptation prices a leaf
    as if its near future resembles its recent past; a 32-symbol
    summary chosen with whole-leaf knowledge can pre-position
    the probability scale for the leaf's actual trajectory
    (onset placement, decay, density changes) before the first
    sample of each subblock is coded. This is information no
    causal context, however large, contains at leaf start, and
    it is bought at latent rate, not at per-sample rate. It
    does not predict sample values, so it does not reopen the
    standalone-MLP / GRU / transformer negatives, and it is
    per-leaf and fully charged, so it does not reopen the
    pooled/library negatives. Conversely, the incumbent's
    adaptation may already recover most of this within a few
    hundred samples, the field is only a 2-parameter-per-subblock
    recalibration (it cannot create context structure the
    incumbent lacks), and the latent is a fixed per-leaf tax —
    so the modal outcome is kill (below), and admission is
    exact-size.
  - Worked example (definition check only, no audio, no gate
    number): subblock temperatures a = [0.5, 1.5] at adjacent
    centres interpolate to a = 1.0 at the midpoint; with
    b = 0 and incumbent p = 0.75, logit p′ = 1.0 · logit 0.75,
    so p′ = 0.75 exactly. `z = 0` is a legal latent and must
    decode to a field the amendment tabulates; it is not
    assumed to be the identity field.

## Why distinct (distinctness)

- **H125 / H145** (tiny trained shape-parameter predictors) are
  *decoder-derivable*: they see only past/decoder-known features
  and transmit nothing, so they cannot summarise the current
  leaf. H194's whole mechanism is the transmitted, charged
  summary of the current leaf, chosen with whole-leaf knowledge.
- **H51** (per-leaf transmitted temperature) transmits one
  scalar recalibration for the whole leaf from a menu; H194
  transmits a 32-component latent expanded by a learned decoder
  into a 16-subblock temperature+intercept *field*, priced by a
  learned factorised prior and optimised jointly against payload
  bits. **H18** (mixer-weight menu) and **H126/H128/H130**
  (prototype/snapshot/permutation libraries) choose one of a
  few frozen alternatives by a few charged bits; H194's latent
  space is 16^32, continuous in effect, and not a library
  lookup. **H148** (warm-start snapshot selector) is
  decoder-derivable and transmits nothing.
- **H99–H114** (online affine recalibration and bucket logit
  offsets) and Mode3/h48 are causal: they react to bits already
  coded. H194 is non-causal *within* the leaf by design, via
  charged side information — the decoder still decodes samples
  in order with no lookahead at sample values. This is not D1
  (non-causal FIR prediction of sample values, rejected below
  its kill gate): H194 predicts no sample, changes no residual,
  and touches only final bit probabilities.
- **H16** (population priors for cold-start contexts) is a
  fixed prior shared by all leaves; H194's field is per-leaf,
  content-chosen, and charged per leaf. **H176** (state-space
  trend+cycle "latent component") generates a waveform
  component that is subtracted; H194 generates no waveform and
  subtracts nothing. **H180** (seeded stochastic noise
  component) likewise synthesises signal; H194 synthesises
  only probability calibration. **H193** (exponent/mantissa
  split), **H150** (sign/magnitude split), and the other
  component splits change the coded sequences; H194 codes the
  identical residual sequence with recalibrated probabilities.
  **H157/H161/H165/H167/H171/H175/H179/H183** (micro-MLP
  selectors) pick a discrete configuration class from
  previous-leaf features; none transmits a current-leaf latent
  or produces a per-position field.
- Closed negatives are not reopened: not pooled/library
  compression (closed at scale, charged negative; nothing is
  shared across files and the latent is charged per leaf), not
  component decomposition (no component is split, subtracted,
  or separately coded), not a standalone MLP/GRU/transformer
  sample predictor (no sample prediction; decode cost below),
  not CTW/companding/fractal/rotation (no such transform), not
  h64 (failed guarded gate; this is a different, smaller,
  charged-side-information mechanism, and its training is
  separately gated below).

- **Eligibility / coverage:** eligible = leaf length N ≥ 2048
  samples, decided solely from decoder-known quantities (leaf
  length, coded-stream type) before any selector is read, so
  eligibility needs no signalling. Ineligible leaves are coded
  by the incumbent unchanged, carry no selector or latent, and
  can contribute no saving. Coverage reported three ways on
  every population scored — eligible leaves / all leaves,
  eligible samples / all samples, eligible incumbent bytes /
  total incumbent bytes. No per-eligible-leaf rate may be
  extrapolated to the held-out total without the measured
  coverage fraction; the decision quantity is exact whole-file
  bytes only, so coverage is already priced in.

- **Selector / side-info, fully charged:** one binary selector
  per eligible leaf over {off, hyperprior field},
  arithmetic-coded at frozen uniform p = 1/2. All selectors and
  all admitted leaves' latents for a file form one side stream,
  charged at its **actual coded byte cost** including
  flush/restart and byte-alignment padding — never free, never
  charged only on winning leaves (selectors are charged for
  every eligible leaf, on or off). Also charged: 1 byte/file
  lane-present flag and any header/version bytes the variant
  adds. The shipped model (hyper-decoder weights + factorised
  prior tables) is capped at 32 KiB, its exact size and hash
  disclosed in the run amendment; it is not charged per file
  (consistent with shipped incumbent model weights), but a
  secondary ledger adding the model bytes once to the variant
  total must be reported, and an advance that survives only
  without that line must be flagged as such. Any extra
  side-info an implementation adds enters the ledger or the
  run is void. Admission is exact-size per eligible leaf:
  variant admitted only if exact payload bytes + allocated
  side bits (1 selector bit + ceil(−log2 P(z)) latent bits,
  converted at 8 bits/byte with the allocation rule frozen in
  the amendment) is strictly smaller than the incumbent's
  exact size for the same span; ties keep the incumbent (off).
  Headline saving = incumbent exact total file bytes − variant
  exact total file bytes over the whole population, with an
  itemised ledger (payload, side stream, flags/headers,
  flush/padding, model-size secondary line) reconciling to
  that difference exactly; the headline, not the admission
  allocation, governs the verdict.

- **Model / training (frozen before scoring):** hyper-decoder
  caps: input 32, one hidden layer ≤ 64 units, output 32 values
  (16 temperatures + 16 intercepts, mapped into the ranges
  above by a frozen fixed-point output stage); total shipped
  model ≤ 32 KiB including prior tables. Training data:
  corpus-449 **train-244 only**, real licence-verified audio,
  no synthetic training data (synthetic signals solely for
  round-trip/unit tests, never for any gate number or training
  gradient). Training objective: estimated total bits
  (payload cross-entropy under recalibrated incumbent
  probabilities + latent rate under P(z)) with the incumbent
  frozen; the exact recipe (optimiser, epochs, quantisation of
  weights and activations to the shipped fixed-point form,
  checkpoint-selection rule on validation-87) is frozen in the
  run amendment before validation scoring, and the shipped
  fixed-point model — not a floating-point teacher — is what
  is scored. Validation-87 is used only for checkpoint/hyper-
  parameter selection from a frozen short list and implementation
  sanity; then **one** guarded held-out-33 shot. No held-out
  track, excerpt, or statistic may influence training, search,
  or selection.
- **Matched control (mandatory):** identical machinery,
  charging, eligibility, latent, search, and admission, but the
  decoded field is cyclically rotated by 8 subblocks (half the
  leaf) before interpolation, destroying position alignment
  while preserving latent cost, field-value distribution, and
  admission freedom. H194 must beat the control by > 18,082 B
  on held-out-33 **in addition to** clearing the headline
  gate; beating the incumbent but not the control is a kill of
  the claimed mechanism (generic recalibration/admission
  effects would be the explanation). Secondary diagnostics
  only (no gate): admitted-leaf fraction, mean latent bits per
  admitted leaf, field dispersion (std of a(t), b(t)) on
  admitted vs rejected leaves, and saving by leaf position
  quartile, to show whether wins concentrate where adaptation
  lag is expected (early subblocks, onsets).

## Exact measurement protocol / thresholds (frozen)

- **Population / basis:** frozen held-out 33, incumbent exact
  total **90,411,667 B** (e8 pin `2c671d4`). Real
  licence-verified audio only. Heldout-118 secondary must be
  same-sign for advance. Per-track savings, max single-track
  share, 16/24-bit and mono/stereo slices, admitted-leaf
  fraction: diagnostics only — no slice gates, no slice rescue.
- **Kill ≤ 18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334), i.e.
  0.02%); **advance ≥ 45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335), i.e.
  0.05%); strictly between is undecided. Thresholds are
  absolute bytes, never recomputed as a percentage of a
  different total.
- **Incumbent naming:** the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8
  at `2c671d4` (90,411,667 B), or (b) the then-current stack
  whose exact held-out-33 total is measured first in a
  separately gated heavy run — before H194 runs, must audit
  the named incumbent for any existing transmitted-latent or
  equivalent recalibration-field stage, and must confirm the
  incumbent exposes a final-bit-probability interface where
  the recalibration can be applied identically in encoder and
  decoder. No saving may be claimed against an unnamed
  incumbent.
- Changing the latent size/range, subblock count, field
  parameterisation, search procedure, eligibility, charging,
  control, model caps, or thresholds after seeing held-out
  numbers creates a successor lane (H195+), never a rerun.

- **Decode determinism / cost:** the hyper-decoder and field
  interpolation are specified in exact fixed-point integer
  arithmetic in the run amendment (weight/activation
  quantisation, rounding, saturation into a ∈ [0.5, 2.0],
  b ∈ [−1, 1]); encoder and decoder must produce bit-identical
  fields, verified by a frozen test-vector set before scoring.
  A shipped decoder must range-check the selector and reject
  side streams whose latent count disagrees with the eligible
  admitted-leaf count or whose declared length disagrees with
  the decoded sample count (fuzz required before any landing,
  not part of the trial verdict); `z` components are 4-bit by
  construction, so no out-of-range latent is representable.
  Decode cost: one hyper-decoder evaluation per admitted leaf
  (≤ 32·64 + 64·32 ≈ 4,096 MACs per leaf, i.e. ≤ 2 MACs/sample
  at the 2048-sample eligibility floor, falling with leaf
  length) plus per-sample interpolation and one affine logit
  recalibration; O(1) state beyond the 16-subblock field, no
  sample lookahead, no added latency. Speed is not a veto at
  this phase (compression only); cost is disclosed, not
  gating. Encoder cost is the analysis-by-synthesis search
  (≤ 3 passes × 32 components × 16 values of estimated-rate
  evaluations per eligible leaf) plus exact codings for
  admission and the control in the trial only — heavy, and
  disclosed as such.

- **Risks / confounds (stated pre-run):** (i) Online
  adaptation may already capture most leaf-trajectory
  information within the first subblocks, leaving less than
  the latent tax to recover. (ii) A 2-parameter-per-subblock
  recalibration cannot fix context-structure mismatches; if
  the incumbent's errors are structural rather than
  scale/temperature errors, the field buys little. (iii)
  Training on train-244 with validation-87 selection can
  overfit corpus idiosyncrasies; the one-shot held-out-33 and
  same-sign heldout-118 requirements are the guard, and a lone
  advance among 194 lanes is weak evidence until independently
  reproduced. (iv) Analysis-by-synthesis search optimises an
  estimated rate; estimation error can pick latents whose
  exact payload does not repay their charge — exact admission
  bounds the per-leaf loss to the charged selector, and the
  headline is exact bytes. (v) Fixed-point quantisation of the
  trained model can erase a floating-point training gain; the
  shipped fixed-point model is scored, so this is priced in,
  not hidden. (vi) Coverage: if eligible (N ≥ 2048) leaves
  carry a small share of incumbent bytes, attainable saving is
  capped before any mechanism effect (H15 lesson). (vii) The
  rotated-field control preserves field statistics but not
  field smoothness at the wrap point; it is a mechanism
  discriminator, not an exact null, and is disclosed as such.

- **Modal outcome: kill.** The latent tax (selector plus
  roughly 2–3 bits × 32 components per admitted leaf under any
  plausible prior) must be repaid by recalibration alone on a
  stack whose online adaptation already tracks local scale and
  whose Mode3/h48 stage already mixes probability estimates;
  the most likely result is a small positive admitted-leaf
  effect that does not clear 18,082 B charged on held-out-33,
  or clears the incumbent but not the rotated-field control.
  The lane is still worth its one exact shot because the
  mechanism — a charged, whole-leaf-knowledge latent summary
  conditioning the entropy model — is absent from H1–H193 as
  worded, it is the lossless-codec form of the hyperprior idea
  central to learned compression (Greg's small-AI direction,
  developed in its strongest form rather than dismissed on
  entropy-bound grounds), decode is near-free with exact
  determinism, and the matched control makes the verdict
  attributable to position-aligned leaf summary specifically.

- **Status / revisit:** PREREGISTERED NOT RUN. No gain
  claimed, no verdict. Revisit only via the gated exact
  protocol above, once form-2 / RAM gating clears and a heavy
  exact run (training on train-244 plus exact encode) is
  explicitly authorized, with the incumbent named and the
  model/search specification frozen in a run amendment first.
  A kill closes H194 as worded; any revival (different latent
  size, per-plane fields, encoder network, autoregressive
  hyperprior, scale/shape field instead of temperature/
  intercept) is a successor lane (H195+), never a rerun. An
  undecided result may be revisited only with a pre-registered
  larger-population exact run on licence-verified data not
  used for the first shot, at the same frozen gates.

## Checker

`python3 check_track2.py` (this directory) — must exit 0. It
verifies: this file exists; baseline 90,411,667 B and gates
18,082 B (0.02%) / 45,206 B (0.05%) present with correct
arithmetic; NOT RUN status and no-gain-claimed wording
present; H194 heading and distinctness section present; and
the worked-example interpolation/logit identity holds. It
runs no experiment, trains nothing, and measures no audio.
