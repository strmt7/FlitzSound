# Wave350 track2 — H195 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY for this
lane: no repo file edited, nothing landed/committed/released/tagged,
nothing compiled, encoded, trained, or measured.
**No compression gain claimed or measured. The experiment was not
run in this wave.** Status: **PREREGISTERED NOT RUN**, gated behind
form-2 / RAM and explicit authorization for a heavy exact run.
Freeze F2 stands; nothing landed.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total **90,411,667 B**, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.
Compression only; real licence-verified data only.

## Numbering / duplication check (done before writing)

Method: (1) read `wave349/SUMMARY.md` (H194 = small-AI hyperprior,
per-leaf transmitted latent) and
`wave349/track2_h194_preregistration.md` in full for mechanism and
protocol wording; (2) read the full H1–H138 title registry
`wave328/track-b/registry_h1_h138.tsv`; (3) extracted every
`## H139`–`## H194` heading from wave328–wave349 Markdown
(`grep -rhoE '^#+ H1[3-9][0-9]…'` over `wave3*/`), giving one
title per number H139–H194 with no gaps and no H195 heading;
(4) keyword-scanned wave328–wave349 Markdown/TSV for the proposed
mechanism's vocabulary: `frame-order` 0 hits, `frame order` 0,
`decode order` 0, `reassembl` 0, `grouped storage` 0,
`stable within` 0, `cluster` 3 hits, all unrelated (significance
clusters inside a leaf, wave332; values clustering near a step,
wave334). `H195` occurs only as generic successor wording
("H195+", never a rerun) in the H194 preregistration.
**H195 is the next free number.**

Limits of the check (stated honestly): it is title/heading-level
plus keyword scan, not a full-text semantic read of every H1–H194
body; a prior lane could in principle contain a frame-reordering
aside under different vocabulary that titles and these keywords
miss. The run amendment must therefore re-audit the named
incumbent and the closest priors below at body level before any
scoring, and if a prior lane is found to already reorder
independently decodable units for entropy-state inheritance,
H195 is void as a duplicate, not reinterpreted. Closest priors
are differentiated in the distinctness section below.

## H195 — Charged frame-cluster decode order: encoder assigns each independently decodable frame to one of K frozen feature clusters (label per frame fully charged), frames are stored grouped by cluster (stable within cluster) and decoded cluster-by-cluster with the incumbent entropy state carried within each cluster, then reassembled to original positions, exact-admitted per file

- **Hypothesis / mechanism:** The incumbent codes frames in
  original (time) order, and its entropy state (context counts,
  mixer/SSE adaptation — exact state inventory frozen in the run
  amendment) either resets per frame or is carried from the
  temporally previous frame, whose character may differ sharply
  (verse→chorus, silence→onset, speech→music). Adaptation then
  spends the early part of each frame re-learning a regime it has
  already seen many times earlier in the same file. H195 buys
  regime-homogeneous adaptation order with a few charged bits
  per frame:
  - Unit of reordering is the **independently decodable frame**
    exactly as the named incumbent defines it (both channels
    together for stereo; no leaf, sample, or channel is ever
    reordered, split, or transformed). Predictor, residuals,
    leaf structure, contexts, and adaptation rules inside a
    frame are bit-for-bit the incumbent's; the only change is
    (a) the order in which whole frames are entropy-decoded and
    (b) which predecessor's entropy state each frame starts
    from.
  - The encoder computes a frozen feature vector per frame
    (feature list, normalisation statistics, and arithmetic
    frozen in the run amendment; candidate features: log
    residual energy, LPC spectral-centroid proxy, zero-crossing
    rate, stereo correlation where applicable — final list
    frozen before validation scoring) and assigns the frame to
    the nearest of **K = 8** frozen cluster centroids
    (centroids fitted on corpus-449 **train-244 only**, real
    licence-verified audio; K may be selected from the frozen
    short list {4, 8, 16} on validation-87 only, then frozen).
    Assignment is by this frozen rule only — the encoder may
    not search label assignments against exact coded size,
    which would be a different, successor lane.
  - The file header carries the label sequence in original
    frame order (one label per frame, entropy-coded with a
    frozen model; actual coded bytes charged, below). Frames
    are stored grouped by cluster label, stable (original
    relative order) within each cluster. The decoder decodes
    cluster 0's frames in stored order, then cluster 1's, etc.;
    entropy state starts cold at the first frame of each
    cluster and is carried frame-to-frame within the cluster
    exactly as the incumbent carries/resets it across a frame
    boundary in sequential coding (state inventory and the
    carry rule frozen in the amendment; if the incumbent
    resets all state per frame, the amendment must specify the
    carried subset explicitly, and that specification is part
    of the lane). Reassembly is by stable matching: the j-th
    stored frame of cluster c is the j-th original frame
    labelled c, so no per-frame index is transmitted.
  - Worked example (definition check only, no audio, no gate
    number): labels in original order [A, B, A] for frames
    F0, F1, F2. Stored order is F0, F2, F1. Decoding cluster A
    yields F0→position 0 and F2→position 2 with state carried
    F0→F2; cluster B yields F1→position 1 from cold state.
    Output F0, F1, F2 is the original sequence exactly.
  - Rationale, strongest form: repeated regimes are the norm
    in real music (choruses, loops, recurring instrumentation,
    silence), and online entropy adaptation is precisely a
    regime memory that time order keeps evicting. Grouping
    similar frames converts that memory from a recency cache
    into a per-regime cache at a label tax of at most
    log2(K) = 3 bits/frame before entropy coding — orders of
    magnitude cheaper per frame than any transmitted model —
    with zero change to residuals or predictor and no sample
    prediction. Conversely, adaptation may already converge
    within a small fraction of a frame, feature clusters may
    not track entropy-state similarity, K cold starts replace
    one (or zero) and the first frame of each cluster pays
    full cold cost, and if the incumbent already carries state
    in time order the temporally previous frame is often the
    most similar one anyway — so the modal outcome is kill
    (below), and admission is exact-size.

## Why distinct (distinctness)

- **H5** (entropy-state inheritance + flush carry across
  segments) inherits state in original time order; it never
  reorders anything and pays no labels. H195's mechanism is
  the charged reordering itself: state predecessors are chosen
  by cluster similarity across the whole file, not by temporal
  adjacency. The matched control below separates the two.
- **H128 / H148** (warm-start snapshot library / decoder-
  derivable snapshot selector) initialise a leaf from one of a
  few *frozen, shipped* snapshots; no frame moves and the state
  does not evolve through actual similar frames of this file.
  H195 ships no snapshot: the carried state is the live state
  after decoding this file's own earlier same-cluster frames,
  and frames physically decode out of time order. **H16**
  (population cold-start priors) is one shared prior for all
  leaves; H195's state is per-cluster and file-local. **H54**
  (mid-leaf context reset) and **H61/H98** (count pooling /
  dual-timescale mixing) change state dynamics inside a leaf in
  time order; none reorders units.
- **H92 / H116 / H161 / H189 / H191** (mirrored, bit-reversed,
  scan-class, stride, boustrophedon scans) reorder *samples
  within a leaf*; **H35** (Burrows–Wheeler) and **H59**
  (sorted-residual + permutation rank) reorder residual values;
  **H20** permutes cascade stage order and **H130** permutes
  context mapping. H195 reorders no sample, residual, stage, or
  context: whole independently decodable frames keep their
  internal coding untouched and only their decode sequence and
  state predecessor change, with reassembly to exact original
  positions. **H154 / H167** (onset-anchored boundaries /
  leaf-length selector) change where units begin and how long
  they are, in time order; H195 keeps every boundary and
  length and changes only unit order.
- **H194** (transmitted latent hyperprior) buys whole-leaf
  knowledge as charged side information conditioning
  probabilities; H195 transmits no latent, no field, and no
  probability adjustment — only a cluster label per frame —
  and gains, if at all, from adaptation-state reuse, not from
  summarising the current unit. **H126** (prototype predictor
  library) assigns a leaf to a frozen predictor prototype;
  H195 assigns a frame to a decode-order group and changes no
  predictor. **H132** (gain-envelope shape library) factors
  the residual; H195 factors nothing.
- Closed negatives are not reopened: not pooled/library
  compression (closed at scale, charged negative; nothing is
  shared across files, clusters are formed and charged within
  one file, and the per-file standalone incumbent is the
  fallback), not component decomposition (no component is
  split, subtracted, or separately coded), not segment copy /
  pattern library (no waveform is copied or referenced; every
  frame is coded in full by the incumbent), not a standalone
  MLP/GRU/transformer predictor (no sample prediction, no
  trained network in the decode path; centroids are fitted
  offline on train-244 and shipped, size disclosed below), not
  CTW/companding/fractal/rotation (no such transform), not h64
  (failed guarded gate; unrelated mechanism).

- **Eligibility / coverage:** eligible = file has at least
  4K frames (32 frames at K = 8), decided from decoder-known
  quantities (frame count in the header) before any label is
  read, so eligibility needs no signalling. Ineligible files
  are coded by the incumbent unchanged and carry no labels.
  Coverage reported three ways on every population scored —
  eligible files / all files, eligible frames / all frames,
  eligible incumbent bytes / total incumbent bytes. No
  per-eligible-file rate may be extrapolated to the held-out
  total without the measured coverage fraction; the decision
  quantity is exact whole-file bytes only, so coverage is
  already priced in.

- **Selector / side-info, fully charged:** one binary selector
  per eligible file over {incumbent order, clustered order},
  arithmetic-coded at frozen uniform p = 1/2, charged for
  every eligible file whether admitted or not. For admitted
  files, the header label stream is charged at its **actual
  coded byte cost** including flush/restart and byte-alignment
  padding — never free, never charged at the log2(K) estimate.
  Also charged: 1 byte/file lane-present flag, the K value if
  signalled per file (it is frozen per run, so normally not
  signalled; if an implementation signals it, those bits enter
  the ledger), and any header/version bytes the variant adds.
  The shipped centroids (K × feature dimension, fixed-point)
  are capped at 4 KiB, exact size and hash disclosed in the run
  amendment; not charged per file (consistent with shipped
  incumbent model weights), but a secondary ledger adding the
  centroid bytes once to the variant total must be reported,
  and an advance that survives only without that line must be
  flagged as such. Any extra side-info an implementation adds
  enters the ledger or the run is void. Admission is
  exact-size per eligible file: clustered variant admitted
  only if its exact total file bytes (payload in clustered
  order + label stream + selector allocation + flags/headers
  + padding) is strictly smaller than the incumbent's exact
  total for the same file; ties keep the incumbent. Headline
  saving = incumbent exact total bytes − variant exact total
  bytes over the whole population, with an itemised ledger
  (payload, label stream, selector, flags/headers,
  flush/padding, centroid secondary line) reconciling to that
  difference exactly; the headline governs the verdict.

- **Model / training (frozen before scoring):** centroids
  fitted on corpus-449 **train-244 only**, real
  licence-verified audio, no synthetic training data (synthetic
  signals solely for round-trip/unit tests, never for any gate
  number or centroid fitting). Feature list, normalisation,
  distance metric, fitting algorithm (e.g. k-means with frozen
  seed and iteration cap), and fixed-point centroid
  representation are frozen in the run amendment before
  validation scoring. Validation-87 is used only to select K
  from {4, 8, 16} and for implementation sanity; then **one**
  guarded held-out-33 shot. No held-out track, excerpt, or
  statistic may influence features, centroids, K, or labels.
- **Matched control (mandatory):** identical machinery,
  charging, eligibility, K, label-stream coding, grouped
  storage, state carry, and admission, but the label sequence
  is deterministically permuted (frozen permutation rule in
  the amendment, e.g. labels rotated by half the frame count)
  before grouping, preserving the exact label multiset, group
  sizes, label tax, and number of cold starts while destroying
  the similarity grouping. H195 must beat the control by
  > 18,082 B on held-out-33 **in addition to** clearing the
  headline gate; beating the incumbent but not the control is
  a kill of the claimed mechanism (mere state inheritance /
  reordering side effects, i.e. H5 territory, would be the
  explanation). Secondary diagnostics only (no gate): saving
  by frame position within cluster (first vs later frames, to
  show whether wins concentrate where warm state is expected),
  cluster size distribution, label-stream bytes per admitted
  file, and admitted-file fraction.

## Exact measurement protocol / thresholds (frozen)

- **Population / basis:** frozen held-out 33, incumbent exact
  total **90,411,667 B** (e8 pin `2c671d4`). Real
  licence-verified audio only. Heldout-118 secondary must be
  same-sign for advance. Per-track savings, max single-track
  share, 16/24-bit and mono/stereo slices, admitted-file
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
  separately gated heavy run — before H195 runs, must audit
  the named incumbent for any existing frame-reordering,
  clustering, or equivalent state-inheritance stage (including
  whether state already carries across frames in time order,
  and the exact carried-state inventory), and must confirm
  frames are independently decodable given a specified initial
  entropy state, so clustered decoding is well-defined. No
  saving may be claimed against an unnamed incumbent.
- Changing K, the feature list, centroids, assignment rule,
  eligibility, state inventory/carry rule, charging, control,
  or thresholds after seeing held-out numbers creates a
  successor lane (H196+), never a rerun.

- **Decode determinism / cost:** labels, grouping, and stable
  reassembly are exact integer operations; encoder and decoder
  must agree on frame count, label count, and group sizes, and
  a shipped decoder must reject label streams whose length
  disagrees with the header frame count, labels ≥ K, or grouped
  payload whose decoded sample count disagrees with the header
  (fuzz required before any landing, not part of the trial
  verdict). Round-trip must be bit-exact PCM on every scored
  file, verified before any byte total is accepted. Decode
  cost: identical per-sample work to the incumbent plus O(1)
  label handling per frame and one entropy-state snapshot
  retained per cluster boundary actually crossed (state size
  disclosed in the amendment); no added per-sample MACs.
  Disclosed non-gating costs, stated plainly because they are
  real: **seeking** to a frame requires decoding its
  same-cluster predecessors (or checkpointing state), and
  streaming playback must buffer/reassemble out-of-order frames
  (whole-file buffering in the worst case) — compression is
  the only gate at this phase, but an advance does not by
  itself authorise landing a seek-regressing format change;
  that is Greg's decision, flagged here in advance. Encoder
  cost: feature extraction and nearest-centroid assignment per
  frame plus exact codings of incumbent, variant, and control
  in the trial only.

- **Risks / confounds (stated pre-run):** (i) Online
  adaptation may converge so fast within a frame that warm
  state is worth less than the label tax plus K cold starts.
  (ii) Feature-space clusters may not coincide with
  entropy-state similarity; the permuted-label control is the
  guard, and a win over incumbent only is scored as kill of
  the mechanism. (iii) If the incumbent already carries state
  in time order, temporal neighbours are often already the
  most similar frames, and clustering can actively hurt —
  exact per-file admission bounds the loss to the charged
  selector. (iv) Centroids fitted on train-244 with K selected
  on validation-87 can overfit corpus idiosyncrasies; the
  one-shot held-out-33 and same-sign heldout-118 requirements
  are the guard, and a lone advance among 195 lanes is weak
  evidence until independently reproduced. (v) Coverage: if
  eligible (≥ 4K frames) files carry a small share of
  incumbent bytes, attainable saving is capped before any
  mechanism effect (H15 lesson). (vi) The permuted-label
  control preserves group sizes but its groups mix regimes in
  a way that also destroys temporal locality within groups;
  it is a mechanism discriminator, not an exact null, and is
  disclosed as such. (vii) Seek/streaming regression (above)
  may make even a genuine advance unlandable in the player
  format without a further Greg decision.

- **Modal outcome: kill.** The label tax is tiny, but so,
  most likely, is the prize: a mature online stack's
  adaptation probably recovers regime information within a
  small fraction of each frame, feature clusters are a crude
  proxy for entropy-state similarity, and K cold starts plus
  loss of temporal-neighbour state eat the remainder; the
  most likely result is a small positive admitted-file effect
  that does not clear 18,082 B charged on held-out-33, or
  clears the incumbent but not the permuted-label control.
  The lane is still worth its one exact shot because decode-
  order grouping for state reuse is absent from H1–H194 as
  worded, it directly develops Greg's repeated-regime /
  pattern direction in its cheapest charged form (no library,
  no copy, no trained network in the decode path), decode
  per-sample cost is unchanged with exact determinism, and
  the matched control makes the verdict attributable to
  similarity grouping specifically.

- **Status / revisit:** PREREGISTERED NOT RUN. No gain
  claimed, no verdict. Revisit only via the gated exact
  protocol above, once form-2 / RAM gating clears and a heavy
  exact run is explicitly authorized, with the incumbent named
  and the feature/centroid/state specification frozen in a
  run amendment first. A kill closes H195 as worded; any
  revival (different K outside the frozen short list,
  exact-search label assignment, leaf-level instead of
  frame-level grouping, hierarchical/two-level clustering,
  per-cluster shipped snapshot initialisation) is a successor
  lane (H196+), never a rerun. An undecided result may be
  revisited only with a pre-registered larger-population exact
  run on licence-verified data not used for the first shot, at
  the same frozen gates.

## Checker

`python3 check_track2.py` (this directory) — must exit 0. It
verifies: this file exists; baseline 90,411,667 B and gates
18,082 B (0.02%) / 45,206 B (0.05%) present with correct
arithmetic; NOT RUN status and no-gain-claimed wording
present; H195 heading and distinctness section present; and
the worked-example stable-reassembly mapping holds. It runs no
experiment, trains nothing, and measures no audio.
