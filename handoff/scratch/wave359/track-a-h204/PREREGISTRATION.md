# Wave359 track (a) — H204 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, head
`feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` (verified by
`git rev-parse HEAD` this lane), freeze F2: nothing lands, no
commits/pushes/branches/PRs/tags/releases from this lane, scratch
only under `~/workspace/flitzsound-work/wave359/track-a-h204/`.
Light compute only (title extraction and keyword grep; no encode,
no training, no compile). Real data only in any future run.
**No compression gain is claimed or measured. H204 is
PREREGISTERED NOT RUN.**

Standing proxy (context, carried, not re-measured): frozen
held-out 33/33 total **90,411,667 B**. H-series thresholds on
that proxy: **kill <= 18,082 B**, **advance >= 45,206 B**
(0.02% / 0.05% of 90,411,667 B, as established for the series).

## H204 — Frozen integer normalizing-flow (additive affine-coupling) residual-block transform trained offline on train-244, latent block exact-coded by the incumbent stack, exact-admitted per leaf

### Distinctness check (done before writing, with counts)

Full grep output: `evidence_distinctness.txt` in this directory.
Method and counts, exactly:

1. Prior H titles extracted as in waves 355–358: title registry
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138) plus
   `## H<n>` headings grepped from `wave3*/*.md` and
   `wave3*/*/*.md` (wave359 excluded, so H204 itself is not
   counted), deduplicated by H-number: **203 unique titles,
   H1–H203, none missing**. H204 is the next free number.
2. Cross-check: **67** `wave*/SUMMARY.md` files exist (wave359
   excluded); **111** distinct H1–H203 numbers are mentioned
   across them (SUMMARYs do not mention every lane, hence the
   registry+headings extraction above is the title source of
   record, with track files supplying the H139–H203 headings).
   Wave358 reported 66 files / 110 numbers for H1–H202; its own
   SUMMARY added H203.
3. Candidate key terms grepped (case-insensitive) against those
   203 titles: `normalizing` **0 hits**, `normalising` **0**,
   `flow` **0**, `affine coupling` **0**, `invertible` **0**,
   `jacobian` **0**, `change of variables` **0**,
   `neural transform` **0**, `bijective` **0**, `parity` **0**,
   `additive` **0**, `non-causal` **0**. The nearest generic
   terms are `coupling` 2 hits (H96, H129), `latent` 1 (H194),
   `even/odd` 1 (H141), `transform` 7 (H37, H68, H104, H118,
   H165, H190, H192), `learned` 11 — none is a learned invertible
   coupling-layer transform of the residual.
4. Body grep over `wave3[0-9][0-9]` markdown (wave359 excluded):
   `affine coupling` **0 hits**, `invertible neural` **0**,
   `jacobian` **0**, `integer flow` **0**, `coupling layer`
   **0**; `normalizing flow` **1 hit**, at
   `wave355/track_a_h200.md` line 49, which is H200's own
   keyword-search list, not a mechanism, design, or result.

Closest priors and why H204 differs at title/keyword level:

- **H141** (polyphase even/odd split, charged interpolation-
  kernel menu for the odd subsequence) — nearest by split: H141
  predicts odd from even once, with a hand-designed kernel chosen
  per leaf and charged. H204 alternates which parity half is
  transformed over 4 learned nonlinear coupling layers, transmits
  no kernel/menu choice, and transforms both halves; the map is a
  frozen trained network, not an interpolation kernel.
- **H104/H118/H143/H155/H163/H187** (Walsh, cosine-like lifting,
  wavelet-packet, pair-rotation, MDCT-like, mirror-pair
  transforms): all fixed, hand-designed, (near-)linear transforms,
  some with charged tree/angle/selector parameters. H204's
  transform is learned, nonlinear, data-independent once frozen,
  and exactly invertible by construction (additive coupling), with
  no per-leaf transform parameters beyond the admission selector.
- **H94/H190/H192** (delta / second-difference / XOR-delta fixed
  kernels): one fixed linear/XOR kernel each; no learned
  conditioning function.
- **H194** (transmitted quantized latent hyperprior): H194's
  latent is per-leaf side information, charged, expanded into a
  probability-recalibration field; the residual itself is not
  transformed. In H204 nothing latent-like is transmitted as side
  information — the transformed latent block *is* the coded
  payload, and the decoder inverts it to the exact residual.
- **H96/H129** (`coupling` word hits): odds-ratio coupling of a
  two-bit symbol model, and a stereo coupling *coefficient*
  predictor; neither has coupling layers or an invertible map.
- **H200/H201/H202/H203** (kernel-LMS / boosted-tree / reservoir /
  symbolic-regression predictor corrections): all causal,
  per-sample, additive corrections to the prediction from past
  decoded samples. H204 acts after prediction, on the residual
  block, and is non-causal *within* its 32-sample block (each
  parity half is conditioned on the other, including later
  samples in the block); leaf independence is preserved because
  the decoder holds the whole latent block before inverting.
- **H13/H56** (nonlinear feature taps; delay-embedding
  nearest-neighbour predictor): predictor-side, causal, and (H13)
  per-segment fitted; no invertible residual transform.

**Body-audit caveat: this keyword check is not a full body audit.**
What was checked is exactly items 1–4 above: 203 titles, SUMMARY
mention counts, and keyword presence in the stated markdown. The
bodies of H1–H203 were not read in full for this lane,
non-markdown scratch was not searched, and the incumbent encoder
at `feda993` was not audited for an existing learned invertible
residual transform under other vocabulary. A body-level audit of
the closest priors (H94, H96, H104, H118, H129, H141, H143, H155,
H163, H187, H190, H194, H200–H203) and of the incumbent
residual/entropy path is required before any run; if any of them
already applies a learned integer coupling-layer (normalizing-flow)
residual transform, H204 is void as a duplicate, not
reinterpreted.

### Hypothesis / mechanism

The incumbent predictor is (near-)linear and causal, and the
entropy stack conditions bitplanes on causal contexts. The H204
hypothesis is that 32-sample residual blocks retain *nonlinear,
non-causal-within-block* conditional structure between their even
and odd samples — e.g. amplitude- and shape-dependent coupling
across a transient or a periodic cycle — that a learned invertible
transform can remove before entropy coding, making the latent
block closer to independent, centred, and light-tailed than the
residual, at a level the causal context stack does not already
price. This is a hypothesis to test, not a measured result.

Mechanism (frozen design; any change needs a run amendment
before scoring):

- Placement: after the incumbent predictor forms a leaf's
  residual sequence `r[0..N-1]` (single channel, as the incumbent
  leaf defines it), before entropy coding. Predictor coefficients,
  contexts, scan order, and all incumbent state evolution are
  otherwise untouched, except that the entropy stack codes the
  latent sequence in place of the residual on admitted leaves. If
  the pinned incumbent leaf does not expose a separable residual
  sequence at this interface, H204 as worded is void until
  amended.
- Blocking: consecutive non-overlapping blocks of **32** residual
  samples within the leaf. A final partial block (<32 samples) is
  passed through untransformed inside the H204 arm, in place;
  block boundaries are decoder-derivable from the leaf length
  alone. No padding values are invented or coded.
- Coupling layers (frozen): **4 layers**, alternating transformed
  parity. In each layer the block is split into even-index and
  odd-index halves (16+16); one half `u` is unchanged and the
  other half `v` is mapped elementwise as
  `v'_i = s_i * v_i + F_i(u)`, where `s_i in {+1, -1}` and the
  integer vector `F(u)` are both computed from `u` only by a
  frozen tiny integer network (input 16, one hidden layer of 16,
  outputs 16 shift values + 16 sign logits; per-layer weights,
  integer-only arithmetic with frozen scaling, clamping, and
  activation lookup, all pinned in the run amendment). Because
  `u` is unchanged in that layer, the decoder recomputes `s` and
  `F(u)` identically and inverts exactly:
  `v_i = s_i * (v'_i - F_i(u))`. The map is a bijection on integer
  blocks for *any* `F` and `s` (additive coupling; no Jacobian
  term arises because the latent is entropy-coded directly, not
  scored under a density). Layers are inverted in reverse order.
  `F` output is clamped to a frozen range so latent magnitude is
  bounded; no floating point on the decode path, so encoder and
  decoder agree bit-exactly on every platform.
- Training (offline, train-244 only): exactly **one** training
  run from the single frozen seed **20261231**, training the
  coupling networks on residual blocks harvested from train-244
  under the pinned incumbent configuration, with a frozen
  differentiable surrogate objective (latent-entropy proxy, e.g.
  a per-position Laplace/log-magnitude penalty on the latent,
  plus frozen weight decay), quantization-aware rounding to the
  frozen integer weight format, and compute/epoch caps — all
  pinned in the run amendment before training starts. **No seed
  search, no architecture search, no re-runs with tweaked
  objective**: trying other seeds, widths, layer counts, or
  objectives on train, validation, or held-out converts this into
  a successor lane. The trained weights are frozen and hashed
  before validation is read; validation is used only for the
  controls below, not for selecting among candidates (there is
  exactly one candidate).
- Admission and charged side information: exact-size admission
  per leaf. The encoder codes the leaf both ways (incumbent
  residual, H204 latent) and emits the smaller; a **1-bit selector
  per leaf is charged** in the exact total whether or not H204
  wins that leaf. That selector bit is the **only** per-file /
  per-leaf side information: no weights, block parameters, or
  seed are transmitted. The frozen weights are a format-constant
  asset, like the incumbent trained stack: not charged per file,
  but their exact serialized size (cap **<= 8192 B**) and SHA-256
  must be disclosed in the run amendment and report so any
  amortisation can be applied by the reader. Any leaf where a
  latent value would exceed the incumbent residual syntax range
  is forced to the incumbent arm (selector 0) and counted —
  never clipped or wrapped. If implementation needs any further
  syntax, or the asset exceeds the cap, H204 as worded is void
  until amended and re-registered with that syntax/asset charged
  or capped.
- Decoder-derivability summary: from the selector bit, the leaf
  length, the coded latent sequence, and the frozen asset, the
  decoder reconstructs the exact residual block-by-block by
  inverse coupling; nothing else is needed and nothing about
  future leaves, the other channel, or the original signal beyond
  the incumbent residual is used.

### Why it could plausibly clear advance — or why it is exploratory

Advance is 45,206 B over 90,411,667 B (0.05%). Exact per-leaf
admission floors the downside at the charged selector bits, so
H204 only needs the transform to win materially on a subset of
leaves. The case for it: it is the first H-lane to give the codec
a learned, nonlinear, *within-block non-causal* residual transform
— every prior transform lane is fixed/linear and every prior
learned lane is causal and predictor- or probability-side — so it
addresses a dependency class (even/odd shape coupling inside a
short block) the incumbent stack structurally cannot condition
on, since causal contexts never see the later samples of the
block. Against it: the incumbent cascade plus context/mixer/MLP
entropy stack already prices much conditional structure
(absorption — the main risk); additive coupling with a 16-wide
hidden layer is a weak function class and the sign/shift outputs
may mostly re-learn a linear interpolation akin to H141; training
optimises an entropy *proxy*, not exact coded size, and
quantization to integer weights can erase a small float-domain
gain; 32-sample blocks may be too short to capture the relevant
shape and too long to stay stationary; and a single training run
with no seed search may simply land in a poor optimum. This lane
is therefore **exploratory with a high prior probability of
kill**: **P(kill) ≈ 87%** (gain <= 18,082 B), P(undecided) ≈ 8%,
P(advance, gain >= 45,206 B) ≈ 5%, subjective, before the body
audit and any validation measurement. No gain is claimed.

### Exact preregistered run protocol (future run, post-freeze only; NOT RUN)

- Data: real, licence-verified audio only. Training on
  **train-244 only**; controls/ablations on **validation-87
  only**; exactly **one** scoring shot on the frozen held-out 33
  (proxy total 90,411,667 B) at the weights frozen in writing
  beforehand (asset SHA-256 recorded). No synthetic audio for
  any gain number (synthetic inputs only for decoder round-trip
  unit tests, never scored). Held-out audio is not read during
  design, training, or control checks; validation audio is not
  read during training.
- Order of operations, frozen: (1) body-level distinctness audit
  (caveat above) and incumbent residual-path audit, including
  confirming the separable-residual interface and residual syntax
  headroom for latent values; (2) identity control on
  validation-87 (below); (3) the single training run on train-244
  (seed 20261231, objective/caps/quantization pinned in the
  amendment beforehand), weights frozen and hashed; (4) placebo
  ablation on validation-87 (below) must pass; (5) one
  held-out-33 scoring run. No re-runs with tweaked settings,
  different seeds, or retrained weights against held-out; any
  revival is a successor lane (H205+), never a rerun.
- Exact charged accounting, all side information charged:

  ```
  total(file) = container_bytes
              + sum over leaves [ leaf_header_bytes
                                + 1 selector bit (charged always)
                                + entropy-coded payload bytes
                                + flush / byte-alignment padding
                                + per-leaf CRC / integrity bytes ]
  gain(file)  = total_incumbent(file) - total_H204(file)
  gain        = sum over the 33 held-out files of gain(file)
  ```

  All quantities are exact emitted bytes from the pinned
  encoder, not entropy estimates, proxy losses, or `-log2 p`
  sums. Forced-incumbent leaves (latent-range guard) are
  included with their selector bit charged and reported as a
  count. The frozen asset size and hash are reported alongside,
  uncharged per file per the mechanism above.
- Bit-exact decode requirement: every emitted file must decode
  to PCM bit-identical to the source (SHA-256 of canonical PCM,
  as in the incumbent verify-by-readback), checked on **every**
  file scored, not sampled. A single mismatch invalidates the
  run.
- Reporting: per-file gain table for all 33 files (including
  leaves where admission fell back or was forced), total gain
  in bytes and percent, selector-bit overhead total, admission
  win-rate per leaf, latent vs residual magnitude statistics,
  asset size/hash, training compute used, encode/decode time
  multiplier vs incumbent, and the validation control numbers.
  Negative and zero results reported as measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B.**
- **Advance: gain >= 45,206 B.**
- Between: undecided; revisit only via a successor lane with a
  new preregistration, not by re-running H204 on held-out.

### Falsification / kill conditions and controls

- **Duplicate kill:** body audit finds a learned integer
  coupling-layer / normalizing-flow residual transform already
  in a prior lane or the incumbent — H204 void on paper, no
  scoring.
- **Interface kill:** the pinned incumbent leaf exposes no
  separable residual sequence, or latent-range headroom cannot
  be guaranteed under the frozen `F` clamp — H204 void as
  worded, no scoring under a reinterpretation.
- **Identity control (must pass first):** H204 with `F`
  identically 0 and all `s_i = +1` (transform = identity) must
  reproduce the incumbent exactly per file on validation-87
  apart from the charged selector bits; otherwise the harness
  is wrong and no H204 number may be produced.
- **Placebo ablation:** the trained networks evaluated with the
  conditioning half taken from the block 8 blocks later in the
  same leaf (validation only; the shift/sign then carry no
  information about the current block beyond slow marginal
  statistics, and invertibility is preserved by construction in
  the placebo harness) must not gain on validation-87; a placebo
  gain proves an accounting or leakage bug.
- **Ablations (validation only, inference-time on the frozen
  weights, never scored on held-out):** sign flips disabled
  (`s_i = +1` forced), and only the first 2 of 4 layers applied
  (bounds the depth contribution). No ablation is retrained.

### Risks and cost / RAM notes

- **Absorption risk (main):** downstream context/mixer/MLP
  modelling may already price the conditional structure H204
  removes, so exact gain may be near zero even if latent
  magnitude falls; exact per-leaf admission is the guard, and
  the held-out shot is single.
- **Proxy-objective risk:** training optimises a latent-entropy
  surrogate, not exact bytes; a lower-proxy latent can code
  larger under the incumbent stack, whose contexts were shaped
  for residuals, not latents.
- **Quantization risk:** integer weight rounding and the frozen
  `F` clamp can degrade or saturate the trained map, especially
  across 16-bit vs 24-bit residual scales; input scaling per
  bit-depth class, if any, must be frozen in the amendment, not
  tuned on validation.
- **Determinism risk:** any platform-dependent rounding in `F`
  evaluation diverges encoder from decoder; arithmetic is
  integer-only with frozen clamps/lookup, and round-trip is
  checked on every scored file. Training itself need not be
  bit-reproducible, but the frozen asset hash is the scored
  object.
- **Leakage risk:** any training block, objective term, or
  control step derived from validation/held-out audio beyond
  the protocol above voids the run. Within-block non-causality
  is by design and is not leakage: the decoder inverts from the
  coded latent alone.
- **Cost:** decode adds 4 tiny network evaluations per 32-sample
  block on admitted leaves only (order 100 integer MACs/sample
  at the frozen widths — to be measured and reported, not
  charged to the bitstream); encoder-side exact admission
  roughly doubles leaf encode work in the affected path,
  likewise measured. Runtime state is the frozen asset
  (<= 8192 B) plus one 32-sample block — negligible RAM.
  Training is offline compute on train-244 (caps pinned in the
  amendment, disclosed in the report). A future run is a heavy
  training plus encode over train-244/validation-87/held-out-33
  and is **not** authorised by this preregistration.

### Revisit conditions

- If killed (gain <= 18,082 B): H204 is closed as worded. A
  successor lane may revisit learned invertible transforms only
  with a materially different mechanism (e.g. scale-and-shift
  integer coupling with transmitted parity, larger blocks, or a
  transform placed on the signal rather than the residual) under
  a new preregistration, and only if intervening evidence shows
  within-block nonlinear dependency the causal stack cannot
  price.
- If undecided (18,082 B < gain < 45,206 B): revisit only via a
  successor preregistration naming what changes (block size,
  width, depth, objective) and why; never by re-running H204
  with different settings or seeds.
- If the body audit voids H204 as a duplicate, or the interface
  kill triggers, the number is retired, not reinterpreted.

### What is needed post-freeze to run it

1. Freeze F2 lifted for this lane / separate authorisation for a
   heavy run, after form-2 and RAM gates clear.
2. Body-level distinctness audit (H94/H96/H104/H118/H129/H141/
   H143/H155/H163/H187/H190/H194/H200–H203 bodies + incumbent
   residual path at the then-pinned head) and a run amendment
   pinning the exact incumbent binary/configuration, the
   separable-residual interface, latent range guard, integer
   network arithmetic/scaling/clamps/activation, training
   objective/caps/quantization, selector syntax placement, and
   asset cap/hash procedure — before any training or scoring.
   The incumbent for the run must be re-pinned in that
   amendment; this preregistration does not silently substitute
   a different basis for 90,411,667 B.
3. Implementation in scratch, identity control + placebo passing
   on validation-87, weights frozen and hashed, then the single
   held-out-33 shot under the protocol above.

## Status

**PREREGISTERED NOT RUN.** No gain claimed, no gain measured, no
held-out audio read, nothing landed (freeze F2). Distinctness is
title/keyword-level with the body-audit caveat stated above.
