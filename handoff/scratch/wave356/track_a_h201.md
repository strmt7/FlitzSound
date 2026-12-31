# Wave356 track (a) — H201 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, head `feda993`,
freeze F2: nothing lands, no commits/pushes/branches/PRs/tags/
releases from this lane, scratch only under
`~/workspace/flitzsound-work/wave356/`. Light compute only (title
extraction and keyword grep; no encode, no training, no compile).
Real data only in any future run. **No compression gain is claimed
or measured. H201 is PREREGISTERED NOT RUN.**

Standing proxy (context, not re-measured): frozen held-out 33/33
total **90,411,667 B**. H-series thresholds on that proxy:
**kill <= 18,082 B**, **advance >= 45,206 B** (0.02% / 0.05% of
90,411,667 B, as established for the series).

## H201 — Frozen gradient-boosted regression-tree predictor correction from decoder-derivable lagged-difference features, exact-admitted per leaf

### Distinctness check (done before writing, with counts)

Sources checked, exactly:

1. Prior H titles extracted the same way as wave355: title
   registry `wave328/track-b/registry_h1_h138.tsv` (H1–H138) plus
   `## H<n>` headings grepped from `wave3*/*.md` and
   `wave3*/*/*.md` (wave356 excluded), deduplicated by H-number:
   **200 unique titles, H1–H200, none missing**. H201 is the next
   free number. `track_a_check.py` re-derives this set (embedded
   collected count: 200) and re-checks the keyword absence below.
2. Candidate key terms grepped (case-insensitive) against those
   200 titles: `gradient-boosted` **0 hits**,
   `gradient-boost` **0**, `regression-tree` **0**,
   `decision-stump` **0**, `decision-tree` **0**, `boosted` **0**,
   `random-forest` **0**. The generic word `tree` occurs in 3
   titles (H38 significance-tree entropy lane, H143 wavelet-packet
   lifting tree, H197 hidden-Markov regime path — none is a
   learned regression-tree ensemble correcting the prediction),
   and `quantile`/`median` neighbours are context/tracker lanes,
   not this mechanism (below).
3. `gradient[- ]boost|xgboost|lightgbm|regression[- ]tree|`
   `decision[- ]stump|random[- ]forest` grepped over `*.md`
   bodies under `wave3*`: **0 files listed**. This is a keyword
   check, not a full body audit (caveat below).

Closest priors and why H201 differs at title/keyword level:

- **H13** (nonlinear feature taps appended to the OLS leaf;
  transmitted sign/abs feature taps fitted per segment): H201
  transmits no taps and fits nothing per segment or per leaf. It
  is a single frozen, offline-trained ensemble of axis-aligned
  threshold splits (piecewise-constant leaf values), applied
  identically by encoder and decoder. H13's recorded status
  (undecided, validation proxy only) is motivation for testing a
  nonlinear conditional-mean correction, not evidence for H201.
- **H200** (online decoder-derivable kernel-LMS correction with
  novelty-admitted dictionary): H200 adapts online per leaf from
  a cold start with RBF kernels over lagged differences and
  transmits nothing; H201 does not adapt at encode/decode time
  at all — its structure is learned offline on train-244 only
  and frozen as a disclosed format asset. Same input family,
  opposite adaptation locus; a body audit must still confirm the
  two are not collapsed into one lane by amendment.
- **H2** (causal mixture-of-experts per-sample gating among
  predictors): H201 does not gate or blend incumbent predictors;
  it adds one learned correction term.
- **H53** (per-context online prediction-bias cancellation): a
  scalar online bias per context, not a frozen multivariate
  threshold function of the lagged-difference pattern.
- **H56** (delay-embedding nearest-neighbour predictor): a
  neighbour lookup/copy, not an additive ensemble of regression
  trees.
- **H84–H91** (decoder-derivable shrinkage/clamp/pull rules on
  the incumbent prediction): hand-designed scalar rules with no
  learned component; H201's correction is learned and
  multivariate.
- **H123** (median-filter harmonic/percussive residual split),
  **H72** (running-median magnitude context), **H122** (Bowley
  quantile-skewness bucket): median/quantile statistics used as
  a split or context, not a learned predictor correction.
- **H157/H161/H165/H167/H171/H175** (tiny trained selectors of
  order/scan/transform/length/shortlist/tap-mask classes): those
  select a configuration; H201 directly corrects the predicted
  sample value. **H194** (transmitted quantized latent expanded
  by a frozen tiny decoder into a probability-recalibration
  field): H201 transmits no latent and acts in the sample
  domain before residual formation, not on bit probabilities.
- **H199** (online isotonic recalibration of the final bit
  probability): entropy-domain probability calibration; H201 is
  a sample-domain prediction correction.
- Incumbent Mode-3/h48 MLP stack (integrated, per prior-wave
  records): entropy-domain bitplane modelling. H201's claim to
  test is precisely whether a threshold-tree conditional-mean
  correction in the sample domain captures structure the
  incumbent predictor plus entropy stack leaves unpriced; if the
  body/incumbent audit shows it does not, H201 is killed on
  paper, not reinterpreted.

**Body-audit caveat: this keyword check is not a full body audit.**
What was checked is exactly items 1–3 above: 200 titles and
keyword presence in the stated markdown bodies. The bodies of
H1–H200 were not read in full for this lane, non-markdown scratch
was not searched, and the incumbent encoder at `feda993` was not
audited for an existing tree-ensemble or threshold-rule predictor
correction under other vocabulary. A body-level audit of the
closest priors (H2, H13, H53, H56, H84–H91, H194, H199, H200) and
of the incumbent predictor path is required before any run; if
any of them already applies a learned regression-tree predictor
correction, H201 is void as a duplicate, not reinterpreted.

### Hypothesis / mechanism

The incumbent predictor is (per prior-wave records) predominantly
linear/cascade-based, with nonlinear entropy modelling downstream.
The hypothesis is that the conditional mean of the residual given
the recent waveform shape is systematically non-zero in
threshold-defined regimes (e.g. large lagged difference of one
sign combined with a small prediction increment — asymmetric
attack/decay and saturation shapes), and that axis-aligned
regression trees, which partition feature space by thresholds
rather than by smooth basis functions, can capture part of that
mean where linear taps (H13's OLS features) and smooth kernels
(H200) are comparatively inefficient per parameter. This is a
hypothesis to test, not a measured result.

Mechanism (frozen design; any change needs a run amendment
before scoring):

- Placement: additive integer correction to the incumbent
  per-sample prediction, before residual formation:
  `r[t] = x[t] - (pred_inc[t] + corr[t])`, where `corr[t]` is
  computed only from samples decoded before `t` and from
  `pred_inc[t]` itself. Predictor coefficients, contexts, scan
  order, and all incumbent state evolution are otherwise
  untouched. If the pinned incumbent leaf does not expose a
  separable per-sample prediction at this interface, H201 as
  worded is void until amended — the correction must not be
  smuggled into a different stage.
- Features (frozen list, per stream, all decoder-derivable):
  the 8 lagged first differences
  `(x[t-1]-x[t-2], ..., x[t-8]-x[t-9])`, the prediction
  increment `pred_inc[t]-x[t-1]`, and the trailing range
  `max(x[t-1..t-8]) - min(x[t-1..t-8])`. History may cross the
  leaf boundary; at file start, zero padding, frozen. No
  feature uses `x[t]`, any future sample, the other channel, or
  any transmitted quantity.
- Model: one gradient-boosted regression-tree ensemble per bit
  depth class (16-bit and 24-bit; no other classes in this
  preregistration), trained offline on train-244 only (protocol
  below), then frozen. Caps, frozen: depth <= 4, <= 256 trees
  per ensemble, minimum leaf size and learning rate selected on
  validation-87 only from the small grids below. Split
  thresholds are integers in sample units; leaf values are
  fixed-point with a frozen format and frozen rounding, so
  `corr[t] = clamp(round(shrinkage * ensemble(features)))` is
  bit-identical at encoder and decoder on every platform, with
  the clamp keeping `pred_inc + corr` inside the sample range.
  No floating point on the decode path. `shrinkage` is a frozen
  constant selected on validation only, never transmitted.
- Decoder-derivability / exactness: features, thresholds, and
  leaf values are functions of already-decoded samples,
  `pred_inc[t]`, and the frozen asset only, so the decoder
  reconstructs `x[t] = pred_inc[t] + corr[t] + r[t]` exactly,
  with `r[t]` entropy-decoded exactly as in the incumbent. Any
  leaf where an H201 residual would exceed the incumbent
  residual syntax range is forced to the incumbent arm
  (selector 0) and counted as such — never clipped, since
  clipping would break losslessness.
- Admission and charged side information: exact-size admission
  per leaf. The encoder codes the leaf both ways (incumbent,
  H201-corrected) and emits the smaller; a **1-bit selector per
  leaf is charged** in the exact total whether or not H201 wins
  that leaf. That selector bit is the only per-file/per-leaf
  side information: no thresholds, leaf values, hyperparameters,
  seeds, or per-file adaptation are transmitted. The frozen
  ensemble itself is a format-constant asset, like the incumbent
  trained stack: it is not charged per file, but its exact byte
  size (cap: <= 128 KiB total for both ensembles, frozen) and
  SHA-256 must be disclosed in the run amendment and report. If
  implementation needs any further syntax, or the asset exceeds
  the cap, H201 as worded is void until amended and
  re-registered with that syntax/asset charged or capped.

### Why it could plausibly clear advance — or why it is exploratory

Advance is 45,206 B over 90,411,667 B (0.05%). A correction with
RMS `delta` against residual RMS `sigma` saves roughly
`delta^2/(2*sigma^2)` of residual entropy rate if the entropy
stage prices the residual as centred, so `delta/sigma` of about
3.2% sustained is of advance order, and exact per-leaf admission
floors the downside at the charged selector bits. H13's recorded
validation proxy for a nonlinear correction is a reason this
direction is not fanciful, but it is not H201 evidence: different
model class, transmitted per-segment taps, proxy not exact size,
and its advance-threshold status was never ratified. Against
H201: the incumbent cascade plus context/mixer/MLP entropy stack
already prices much shape-conditional structure (a non-zero
conditional mean is partly absorbed downstream even when the
prediction is uncorrected); piecewise-constant trees extrapolate
poorly to amplitudes unseen in train-244 and waste correction
below integer rounding at 16-bit; training on train-244 with
selection on validation-87 risks distribution shift to held-out;
and per-sample tree traversal is real decode cost that must be
measured. This lane is therefore **exploratory with a high prior
probability of kill**: **P(kill) ≈ 82%** (gain <= 18,082 B),
P(undecided) ≈ 11%, P(advance, gain >= 45,206 B) ≈ 7%,
subjective, before the body audit and any validation
measurement. No gain is claimed.

### Exact preregistered run protocol (future run, post-freeze only; NOT RUN)

- Data: real, licence-verified audio only. Training on
  train-244 only (frozen corpus-449 splits train 244 /
  validation 87 / held-out 118); all hyperparameter and
  shrinkage selection on validation-87 only; exactly **one**
  scoring shot on the frozen held-out 33 (proxy total
  90,411,667 B) at settings and asset frozen in writing
  beforehand (asset SHA-256 recorded). No synthetic audio for
  any gain number (synthetic inputs only for decoder round-trip
  unit tests, never scored). Held-out audio is not read during
  design, training, or tuning; validation audio is not trained
  on.
- Order of operations, frozen: (1) body-level distinctness audit
  (caveat above) and incumbent predictor-path audit, including
  confirming the separable-prediction interface and residual
  syntax headroom; (2) identity control on validation-87
  (below); (3) train both ensembles on train-244 with the frozen
  feature list, target `x[t]-pred_inc[t]`, deterministic row
  subsampling with a recorded seed, and a recorded training
  configuration (exact-double arithmetic, flags pinned in the
  amendment, consistent with the corpus-449 trainer-flag
  decision of record); (4) select depth from {3, 4}, tree count
  from {64, 128, 256}, learning rate from {0.03, 0.06, 0.12},
  minimum leaf size from {256, 1024}, and shrinkage from
  {0.5, 0.75, 1.0} on validation-87 only, by exact admitted size
  (not by residual MSE alone), defaulting to depth 4 / 128
  trees / 0.06 / 1024 / 0.75 if ambiguous; freeze in writing;
  (5) placebo ablation on validation-87 (below) must pass;
  (6) one held-out-33 scoring run. No re-runs with tweaked
  settings, retrained assets, or different seeds against
  held-out; any revival is a successor lane (H202+), never a
  rerun.
- Exact charged accounting, all side information charged:

  ```
  total(file) = container_bytes
              + sum over leaves [ leaf_header_bytes
                                + 1 selector bit (charged always)
                                + entropy-coded payload bytes
                                + flush / byte-alignment padding
                                + per-leaf CRC / integrity bytes ]
  gain(file)  = total_incumbent(file) - total_H201(file)
  gain        = sum over the 33 held-out files of gain(file)
  ```

  All quantities are exact emitted bytes from the pinned
  encoder, not entropy estimates, Rice proxies, MSE reductions,
  or `-log2 p` sums. Forced-incumbent leaves (residual-range
  guard) are included with their selector bit charged and
  reported as a count. The frozen asset size and hash are
  reported alongside, uncharged per file per the mechanism
  above, so a reader can apply any amortisation they judge
  appropriate.
- Bit-exact decode requirement: every emitted file must decode
  to PCM bit-identical to the source (SHA-256 of canonical PCM,
  as in the incumbent verify-by-readback), checked on **every**
  file scored, not sampled. A single mismatch invalidates the
  run.
- Reporting: per-file gain table for all 33 files (including
  leaves where admission fell back or was forced), total gain
  in bytes and percent, selector-bit overhead total, admission
  win-rate per leaf, correction RMS relative to residual RMS,
  asset size/hash, encode/decode time multiplier vs incumbent,
  and the validation numbers that selected the settings.
  Negative and zero results reported as measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B.**
- **Advance: gain >= 45,206 B.**
- Between: undecided; revisit only via a successor lane with a
  new preregistration, not by re-running H201 on held-out.

### Falsification / kill conditions and controls

- **Duplicate kill:** body audit finds a learned regression-tree
  predictor correction already in a prior lane or the incumbent
  — H201 void on paper, no scoring.
- **Interface kill:** the pinned incumbent leaf exposes no
  separable per-sample prediction, or residual syntax headroom
  cannot be guaranteed under the correction clamp — H201 void
  as worded, no scoring under a reinterpretation.
- **Identity control (must pass first):** H201 with shrinkage 0
  (correction identically 0) must reproduce the incumbent
  exactly per file on validation-87 apart from the charged
  selector bits; otherwise the harness is wrong and no H201
  number may be produced.
- **Placebo ablation:** an ensemble trained identically but on
  deterministically shuffled targets (validation only; correction
  then carries no information about the current residual beyond
  marginal statistics) must not gain on validation-87; a placebo
  gain proves an accounting or leakage bug. A time-shifted-feature
  variant (features from a fixed lag offset, validation only)
  is the secondary placebo.
- **Ablations (validation only):** depth {2, 4, 6} (4 is the
  preregistered cap; the others bound the depth cost), feature
  subsets (lagged differences only vs full list; bounds the
  prediction-increment/range contribution), per-bit-depth vs
  single pooled ensemble (per-bit-depth is the preregistered
  default), and correction sign-only vs full correction (bounds
  how much is mean-shift vs shape).

### Risks and cost / RAM notes

- **Absorption risk (main):** downstream context/mixer/MLP
  modelling may already price the conditional mean H201 removes,
  so exact gain may be near zero even if residual MSE falls;
  selection by exact admitted size on validation, not MSE, is
  the guard.
- **Generalisation risk:** train-244 → validation-87 → held-out
  shift (performers, genres, levels, bit depths); trees cannot
  extrapolate beyond trained thresholds/leaf values, and a
  validation-selected configuration may be a selection artefact.
  One held-out shot, no retuning, is the guard.
- **Leakage risk:** any feature, dump, or training row derived
  from validation/held-out audio, or from `x[t]` itself, voids
  the run; training dumps must be provenance-checked against
  the frozen splits before training.
- **Asset risk:** ensemble size creep, undisclosed training
  data, or non-deterministic training (seed/flags/library
  version) undermining reproducibility; caps, hash, seed, and
  pinned flags in the amendment are the guard.
- **Cost:** decode adds up to 256 tree traversals of depth <= 4
  per sample on admitted leaves — real CPU, measured and
  reported, not charged to the bitstream; encoder-side exact
  admission roughly doubles leaf encode work in the affected
  path, likewise measured. Runtime state is the frozen asset
  (<= 128 KiB) plus 9 integer features — negligible RAM.
  Training is offline and gated (corpus-449 dumps/training
  blockers and RAM/host gates of record); a future run is a
  heavy train + encode over train-244/validation-87/held-out-33
  and is **not** authorised by this preregistration.

### What is needed post-freeze to run it

1. Freeze F2 lifted for this lane / separate authorisation for a
   heavy run, after form-2 and RAM gates clear, and after the
   corpus-449 training blockers of record clear.
2. Body-level distinctness audit (H2/H13/H53/H56/H84–H91/H194/
   H199/H200 bodies + incumbent predictor path at the
   then-pinned head) and a run amendment pinning the exact
   incumbent binary/configuration, the separable-prediction
   interface, residual range guard, fixed-point formats and
   clamp rules, selector syntax placement, training
   configuration/seed/flags, and asset cap/hash procedure —
   before any training or scoring. The incumbent for the run
   must be re-pinned in that amendment; this preregistration
   does not silently substitute a different basis for
   90,411,667 B.
3. Implementation in scratch, identity control + placebos
   passing on validation-87, settings and asset frozen, then
   the single held-out-33 shot under the protocol above.

## Status

**PREREGISTERED NOT RUN.** No gain claimed, no gain measured, no
held-out audio read, nothing landed (freeze F2). Distinctness is
title/keyword-level with the body-audit caveat stated above.
