# Wave352 track2 — H197 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` HEAD `feda993` is
READ-ONLY for this lane: no repo file edited, nothing
landed/committed/released/tagged, nothing compiled, encoded,
trained, or measured. Light work only (RAM sampler running).
**No compression gain claimed or measured. The experiment was not
run in this wave.** Status: **PREREGISTERED NOT RUN**, gated behind
form-2 / RAM and explicit authorization for a heavy exact run.
Freeze F2 stands; nothing landed.

Held-out standing (unchanged, context only, not re-measured, as in
wave351 SUMMARY): frozen held-out 33/33, total **90,411,667 B**,
-5.36% vs FLAC-8, -0.99% vs Monkey's, +1.15% vs OptimFROG max,
**NOT SOTA**. Incumbent pinned for this lane: repo HEAD `feda993`
with the e8 held-out basis above (e8 pin `2c671d4`); see the
incumbent-naming rule in the protocol before any run.
Compression only; real licence-verified data only.

## Numbering / duplication check (done before writing)

Method, grep-efficient (no full read of prior bodies): (1) read
`wave351/track2_h196_preregistration.md` for format, thresholds,
and the nearest mechanism; (2) keyword-scanned the full H1-H138
title registry `wave328/track-b/registry_h1_h138.tsv` plus the
extracted `## H139`-`## H196` headings from the wave directories
(one title per number, no gaps in the extracted headings, no
`## H197` heading anywhere in `wave3*`), plus H-mentioning lines
of `wave*/SUMMARY.md`. Keyword hits in registry + H139-H196
headings for this mechanism's vocabulary: `hidden Markov` 0,
`Viterbi` 0, `transition matrix` 0, `state path` 0,
`latent state` 0, `Markov` 1 (H52, a decoder-derivable
semi-Markov streak-duration context), `regime` 2 (including H121,
a decoder-derivable regime bucket). **H197 is the next free
number.**

Limits of the check (stated honestly): it is title/heading-level
plus keyword scan, not a full-text semantic read of every
H1-H196 body; a prior lane could in principle contain a
transmitted regime-state sequence under different vocabulary
that titles and these keywords miss. The run amendment must
therefore re-audit the named incumbent and the closest priors
below at body level before any scoring, and if a prior lane is
found to already transmit a temporally chained (transition-
coded) latent regime path to condition entropy probabilities,
H197 is void as a duplicate, not reinterpreted.

## H197 — Per-file charged transmitted hidden-Markov regime path: Viterbi state sequence over fixed 1024-frame subblocks (K=4 frozen states), transition-coded, decoded into a per-state plane-significance logit offset over the incumbent bitplane stack, exact-admitted per file

- **Hypothesis / mechanism:** A recording is not one stationary
  residual source; it moves through persistent regimes (quiet
  intro, dense chorus, sparse verse, decay tail) whose residual
  magnitude scale differs, and regime persistence means the
  regime sequence is far cheaper to describe than independent
  per-subblock labels. Causal online adaptation must re-learn
  each regime after every transition and cannot use the file's
  future to know a regime is about to change or return. H197
  buys that non-causal, temporally structured summary
  explicitly and charges it in full:
  - The file is divided into fixed subblocks of **1024 frames**
    (both channels jointly; last subblock may be short; a file
    shorter than one subblock is a single subblock). Boundaries
    are fixed by frame count from file start, so no boundary
    signalling exists. Each subblock carries one of **K=4**
    frozen regime states.
  - Frozen shipped parameters, fitted offline (below): a 4x4
    transition matrix, an initial-state distribution, a
    per-state Laplace residual scale `scale_k`, a population
    scale `scale_pop`, and the derived per-state logit offset
    `a_k = beta * log(scale_k / scale_pop)` with `beta` from
    the frozen menu {0.25, 0.5, 1.0}. Larger-scale regimes get
    a positive significance-logit offset, smaller-scale regimes
    negative; the offset is one scalar per state, constant over
    the subblock and over bitplanes.
  - The encoder first runs the named incumbent exactly as
    shipped and collects its residuals (predictor, residuals,
    leaf/frame structure, contexts, scan order, and adaptation
    rules are bit-for-bit the incumbent's — nothing is
    transformed, reordered, split, subtracted, or
    re-predicted). It then computes the single most likely
    state path by **Viterbi** decoding under the frozen
    transition matrix and per-state Laplace emission likelihood
    of the incumbent residuals in each subblock, with
    deterministic tie-breaking (lowest state index wins).
    There is no exact-size search over paths and no per-file
    parameter fitting: the path is a deterministic function of
    the incumbent residuals and the frozen parameters (path
    search against exact coded size would be a successor lane).
  - The path is transmitted in the file header: initial state
    coded under the frozen initial distribution, each
    subsequent state arithmetic-coded under the frozen
    transition row of its predecessor. Persistence is therefore
    priced by the model itself — a path that switches every
    subblock pays near the full switch cost, a persistent path
    pays little. Actual coded bytes are charged (below).
  - The prior enters only as a logit offset on significance-bit
    probabilities: `logit p' = logit p_inc + a_{state}` for
    every significance bit in the subblock. Sign bits,
    refinement bits, contexts, and adaptation are untouched.
  - Worked example (definition check only, no audio, no gate
    number): two states A/B, initial log-probabilities
    A=0, B=-10, stay log-probability -0.1, switch -2, emission
    log-likelihoods per subblock (A,B) = (0,-5), (-4,0),
    (0,-4). Path A-B-A scores 0 + 0 - 2 + 0 - 2 + 0 = -4,
    beating A-A-A at -4.2: the path switches regimes when the
    emission evidence outweighs the transition cost, which is
    exactly the persistence/evidence trade-off being bought.
  - Illustrative size arithmetic only (not a measurement): a
    20 s excerpt at 44.1 kHz has 882,000 frames, i.e.
    ceil(882000/1024) = 862 subblocks, so the path is 862
    transition-coded symbols; its byte cost is whatever the
    frozen transition coding actually produces and is charged
    exactly, never estimated in the verdict.
  - Rationale, strongest form: the transmitted object is tiny
    and structured exactly where causal adaptation is weakest
    — at regime onsets and returns — while persistence makes
    it cheap. Conversely, the incumbent's adaptation and
    contexts may already track regime scale within a small
    fraction of a subblock, a single scalar offset per state is
    crude (no per-plane or per-channel shape), K=4 Laplace
    regimes fitted on train-244 may mismatch held-out material,
    and 1024-frame granularity both lags short events and
    wastes path symbols on long stationary stretches — so the
    modal outcome is kill (below), and admission is exact-size.

## Why distinct (distinctness)

- **H196** (per-file transmitted residual log-magnitude
  histogram prior) sends one static whole-file distribution
  summary decoded into a plane-indexed offset, constant over
  the whole file. H197 sends a time-varying sequence: where in
  the file each regime holds, priced by a transition matrix,
  decoded into a state-indexed scalar offset. H196 cannot
  express "quiet, then loud, then quiet again"; H197 cannot
  express the file's global magnitude shape. Different
  transmitted object, different conditioning axis.
- **H194** (transmitted latent hyperprior) sends a per-leaf
  latent chosen by analysis-by-synthesis search, expanded by a
  frozen trained tiny decoder into a per-subblock probability
  field. H197 has no trained decoder, no analysis-by-synthesis
  search, and no per-subblock field: an explicit probabilistic
  chain (transition matrix + Laplace scales), a Viterbi path
  over fixed subblocks, and one scalar offset per state. The
  temporal transition structure — the mechanism — is absent
  from H194.
- **H52** (semi-Markov streak-duration context) and **H121**
  (regime bucket logit offset) are decoder-derivable from the
  causal past and transmit nothing; H197 is non-causal
  whole-file information that exists at the decoder only
  because the path was transmitted and charged. **H39**
  (changepoint age) is likewise a causal context statistic,
  not a transmitted segmentation. **H154** (onset-anchored leaf
  boundaries) moves leaf boundaries and charges offsets; H197
  moves no boundary and charges a state sequence on a fixed
  grid. **H159** (piecewise-constant step component) subtracts
  a waveform component; H197 subtracts nothing and leaves
  every residual bit-for-bit unchanged.
- **H2** (causal mixture-of-experts per-sample gating) gates
  predictors per sample from causal features; H197 gates
  nothing per sample and changes no prediction — it offsets
  significance logits by a transmitted subblock state.
  **H18-H22** (per-leaf transmitted menus) choose one
  configuration per leaf independently, with no temporal chain
  and no transition cost coupling consecutive choices; H197's
  choices are explicitly coupled and priced by persistence.
  **H16** (population cold-start priors) and **H128/H148**
  (warm-start snapshots) ship one shared prior/state for all
  files; H197's path is file-specific, transmitted, and
  charged. **H195** (frame-cluster decode order) reorders
  frames; H197 reorders nothing.
- Closed negatives are not reopened: not pooled/library
  compression (closed at scale, charged negative; the path is
  computed from, transmitted with, and charged to one file
  only, with the per-file standalone incumbent as fallback),
  not component decomposition (nothing split or subtracted),
  not segment copy / pattern library (no waveform referenced),
  not a standalone MLP/GRU/transformer or any trained network
  in the decode path (only a 4-state chain's parameters are
  fitted offline), not CTW/PPM (no context-tree or
  escape-symbol model; the incumbent coder is unchanged), not
  companding/fractal/rotation (no transform), not h64 (failed
  guarded gate; unrelated mechanism).

- **Eligibility / coverage:** every file is eligible;
  eligibility needs no signalling. Coverage reported three
  ways on every population scored — admitted files / all
  files, admitted-file frames / all frames, admitted incumbent
  bytes / total incumbent bytes. No per-admitted-file rate may
  be extrapolated to the held-out total without the measured
  coverage fraction; the decision quantity is exact whole-file
  bytes only, so coverage is already priced in.
- **Selector / side-info, fully charged:** one binary selector
  per file over {incumbent, regime-path variant},
  arithmetic-coded at frozen uniform p = 1/2, charged for
  every file whether admitted or not. For admitted files the
  transmitted path is charged at its **actual coded byte
  cost** including initial state, any flush/restart, and
  byte-alignment padding — never free, never charged at a
  nominal transition-entropy estimate if the implementation
  codes it differently. Also charged: 1 byte/file lane-present
  flag and any header/version bytes the variant adds. The
  shipped frozen parameters (transition matrix, initial
  distribution, scales, offsets) are disclosed with exact size
  and hash in the run amendment; not charged per file
  (consistent with shipped incumbent model weights), but a
  secondary ledger adding those bytes once to the variant
  total must be reported, and an advance that survives only
  without that line must be flagged as such. Any extra
  side-info an implementation adds enters the ledger or the
  run is void. Admission is exact-size per file: the variant
  is admitted only if its exact total file bytes (payload +
  path + selector allocation + flags/headers + padding) is
  strictly smaller than the incumbent's exact total for the
  same file; ties keep the incumbent. Headline saving =
  incumbent exact total bytes - variant exact total bytes over
  the whole population, with an itemised ledger (payload,
  path, selector, flags/headers, flush/padding, shipped-
  parameter secondary line) reconciling to that difference
  exactly; the headline governs the verdict.
- **Model / training (frozen before scoring):** transition
  matrix, initial distribution, per-state Laplace scales, and
  population scale fitted on corpus-449 **train-244 only**,
  real licence-verified audio, no synthetic training data
  (synthetic signals solely for round-trip/unit tests, never
  for any gate number or fitting). The fitting procedure
  (EM over incumbent residuals on the same fixed 1024-frame
  subblocks, deterministic initialisation and iteration cap,
  state ordering by ascending scale to fix label switching)
  is frozen verbatim in the run amendment before validation
  scoring. **validation-87** is used only to select beta from
  {0.25, 0.5, 1.0} and for implementation sanity; K=4 and the
  1024-frame subblock are frozen here and are not menu items.
  Then **one** guarded held-out-33 shot. No held-out track,
  excerpt, or statistic may influence the parameters, beta, or
  any file's path (each file's path comes from that file's
  incumbent residuals only, which is the mechanism, and is
  charged).
- **Matched control (mandatory):** identical machinery,
  charging, parameters, beta, offset rule, and admission, but
  the transmitted path is cyclically time-shifted by half the
  file's subblocks (state at subblock t is the Viterbi state
  of subblock t + floor(T/2) mod T) before the offsets are
  applied. This preserves the exact state occupancy and, up to
  the single wrap transition, the transition multiset and
  coded path cost, while destroying the alignment between
  regime state and the audio it describes. H197 must beat the
  control by > 18,082 B on held-out-33 **in addition to**
  clearing the headline gate; beating the incumbent but not
  the control is a kill of the claimed mechanism (a generic
  offset-perturbation or occupancy effect would be the
  explanation). Secondary diagnostics only (no gate): saving
  by position within subblock and by distance from the nearest
  path transition (wins should concentrate near transitions
  if the mechanism is real), admitted-file fraction, state
  occupancy, switches per file, and an i.i.d.-coded-path
  ablation showing what transition coding itself contributes.

## Exact measurement protocol / thresholds (frozen)

- **Population / basis:** frozen held-out 33, incumbent exact
  total **90,411,667 B** (e8 pin `2c671d4`, repo HEAD
  `feda993`). Real licence-verified audio only. Heldout-118
  secondary must be same-sign for advance. Per-track savings,
  max single-track share, 16/24-bit and mono/stereo slices,
  admitted-file fraction: diagnostics only — no slice gates,
  no slice rescue.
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
  separately gated heavy run — before H197 runs, and must
  audit the named incumbent for any existing transmitted
  regime/state path, segmentation side-info, or equivalent
  stage, plus its exact adaptation/reset behaviour (where
  adaptation resets determines where a regime prior could
  help). No saving may be claimed against an unnamed
  incumbent.
- Changing K, subblock length, emission family, fitting
  procedure, beta menu, offset rule, charging, control, or
  thresholds after seeing held-out numbers creates a
  successor lane (H198+), never a rerun.
- **Decode determinism / cost:** path decoding, state lookup,
  and offsets are exact integer/fixed-point operations frozen
  in the amendment; encoder and decoder must agree on the
  state of every subblock, and a shipped decoder must reject
  a path whose decoded symbol count disagrees with the
  subblock count implied by the frame count (fuzz required
  before any landing, not part of the trial verdict).
  Round-trip must be bit-exact PCM on every scored file,
  verified before any byte total is accepted. Decode cost:
  one transition-coded symbol decoded per 1024 frames plus
  one table lookup per subblock, then one logit addition per
  significance bit — no added per-sample MACs. The whole path
  sits in the header and is retained in memory (at most one
  byte per subblock unpacked), so seeking needs no path
  re-decode; streaming decode order is the incumbent's.
  Encoder cost: emission sums over incumbent residuals
  (already computed for exact admission), Viterbi at
  K^2 = 16 transition evaluations per subblock, plus exact
  codings of incumbent, variant, and control in the trial
  only. MAC/decode cost is reported as a diagnostic and does
  not veto the byte verdict at this compression-first phase;
  it is stated here so a later landing decision sees it, not
  hidden.
- **Risks / confounds (stated pre-run):** (i) Online
  adaptation may track regime scale so fast, or contexts may
  already condition on magnitude structure so well, that a
  scalar state offset is redundant except for a negligible
  prefix after each transition — the distance-from-transition
  diagnostic exists to expose exactly this. (ii) EM fitting
  on train-244 can land in a local optimum or fit corpus
  idiosyncrasies (genre mix, mastering levels) that do not
  transfer; deterministic initialisation, scale-ordered
  states, validation-only beta, the one-shot held-out-33, and
  same-sign heldout-118 are the guards, and a lone advance
  among 197 lanes is weak evidence until independently
  reproduced. (iii) Laplace emission and a single scalar
  offset ignore per-plane shape, sign/refinement structure,
  and channel asymmetry; the true regime signal may live
  there and be invisible to this lane. (iv) Fixed 1024-frame
  subblocks misalign with musical events at any sample rate,
  and Viterbi smoothing can erase short regimes entirely.
  (v) The cyclic-shift control preserves occupancy but its
  offsets are actively wrong rather than neutral, so beating
  it is necessary but not sufficient evidence of the claimed
  mechanism; it is a mechanism discriminator, not an exact
  null, and is disclosed as such. (vi) If the named incumbent
  already transmits any segmentation/regime side-info or
  warm-starts from file-derived state, the headroom may
  already be taken and H197 reduces to a duplicate — the
  incumbent audit is the guard.
- **Modal outcome: kill.** The path tax is small but so, most
  likely, is the prize: a mature online stack's adaptation
  probably recovers regime scale within a small fraction of a
  subblock, its contexts already see magnitude structure a
  scalar offset cannot, and K=4 Laplace regimes fitted on
  train-244 will mismatch some held-out material; the most
  likely result is a small positive admitted-file effect that
  does not clear 18,082 B charged on held-out-33, or clears
  the incumbent but not the cyclic-shift control. The lane is
  still worth its one exact shot because a transition-coded
  latent regime path is absent from H1-H196 as worded, it is
  a direct, cheap form of Greg's component/pattern direction
  (explicit musical structure, no library, no copy, no trained
  network, no decode-order or seek regression), and the
  matched control makes the verdict attributable to regime
  alignment specifically.
- **Status / revisit:** PREREGISTERED NOT RUN. No gain
  claimed, no verdict. Revisit only via the gated exact
  protocol above, once form-2 / RAM gating clears and a heavy
  exact run is explicitly authorized, with the incumbent
  named and the fitting/offset specification frozen in a run
  amendment first. A kill closes H197 as worded; any revival
  (different K or subblock length, per-plane or per-channel
  offsets, exact-size path search, semi-Markov duration
  modelling, onset-aligned subblocks) is a successor lane
  (H198+), never a rerun. An undecided result may be
  revisited only with a pre-registered larger-population exact
  run on licence-verified data not used for the first shot, at
  the same frozen gates.

## Checker

`python3 check_track2.py` (this directory) — must exit 0. It
verifies threshold arithmetic, NOT RUN / no-gain wording, the
distinctness section, and the worked Viterbi example. It runs
no experiment and measures no audio.
