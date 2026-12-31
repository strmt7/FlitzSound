# Wave358 track (a) — H203 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, head
`feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` (verified by
`git rev-parse HEAD` this lane), freeze F2: nothing lands, no
commits/pushes/branches/PRs/tags/releases from this lane, scratch
only under `~/workspace/flitzsound-work/wave358/track-a-h203/`.
Light compute only (title extraction and keyword grep; no encode,
no training/evolution, no compile). Real data only in any future
run. **No compression gain is claimed or measured. H203 is
PREREGISTERED NOT RUN.**

Standing proxy (context, carried, not re-measured): frozen
held-out 33/33 total **90,411,667 B**. H-series thresholds on
that proxy: **kill <= 18,082 B**, **advance >= 45,206 B**
(0.02% / 0.05% of 90,411,667 B, as established for the series).

## H203 — Frozen symbolic-regression expression-tree predictor correction evolved offline on train-244 from decoder-derivable lagged-difference terminals, exact-admitted per leaf

### Distinctness check (done before writing, with counts)

Full grep output: `evidence_distinctness.txt` in this directory.
Method and counts, exactly:

1. Prior H titles extracted as in waves 355–357: title registry
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138) plus
   `## H<n>` headings grepped from `wave3*/*.md` and
   `wave3*/*/*.md` (wave358 excluded), deduplicated by H-number:
   **202 unique titles, H1–H202, none missing**. H203 is the next
   free number.
2. Cross-check against the task-specified sources: **66**
   `wave*/SUMMARY.md` files exist; **110** distinct H1–H202
   numbers are mentioned across them (SUMMARYs do not mention
   every lane, hence the registry+headings extraction above is
   the title source of record, with track files supplying the
   H139–H202 headings). Wave357 reported 65 files / 109 numbers
   for H1–H201; its own SUMMARY added H202.
3. Candidate key terms grepped (case-insensitive) against those
   202 titles: `symbolic` **0 hits**, `genetic` **0**,
   `expression-tree` **0**, `expression tree` **0**,
   `program synthesis` **0**, `evolutionary` **0**. The nearest
   generic terms are `tree` 3 hits (H38, H143, H201),
   `nonlinear` 2 (H13, H24), `frozen` 21, `trained` 15,
   `predictor correction` 3 (H200, H201, H202) — none is a
   symbolic-regression / evolved arithmetic expression.
4. Body grep `symbolic regression|genetic programming|
   expression[- ]tree|program synthesis` over `wave3[0-9][0-9]`
   markdown (wave358 excluded): **0 hits**.

Closest priors and why H203 differs at title/keyword level:

- **H201** (frozen gradient-boosted regression trees): H201's
  trees are threshold partitions fitted by gradient boosting,
  summed as leaf constants. H203's single expression tree is an
  arithmetic composition (add/sub/min/max/abs/shift/saturating
  multiply over terminals) found by genetic-programming search;
  it has no thresholds, no partition, no boosting, and its
  output is a formula in the terminals, not a leaf lookup. Same
  placement (additive predictor correction), different
  hypothesis class and different search procedure.
- **H202** (online echo-state reservoir, frozen random recurrent
  state, NLMS readout): H203 has no recurrence, no state, no
  online adaptation, and nothing random at decode time; the
  whole correction is one frozen closed-form expression of the
  last few decoded differences, identical for every file.
- **H200** (online kernel-LMS, novelty-admitted RBF dictionary):
  no dictionary, no kernels, no online update in H203.
- **H13** (nonlinear feature taps appended to the OLS leaf,
  batch-fitted per segment): H203 transmits no taps/coefficients
  and fits nothing per segment or per file; the expression is
  evolved once offline on train-244 and frozen as a format
  asset. Whether H13's body already contains an evolved
  expression is exactly what the body audit below must check.
- **H7/H29/H34/H84–H91** (hand-designed warp/clamp/morphology/
  shrinkage/pull rules): H203 is the learned counterpart —
  search over compositions of such primitives rather than one
  hand-chosen rule — which is also its overfitting risk.
- **H38** (significance-tree entropy lane) and **H143**
  (wavelet-packet lifting tree): entropy/transform trees, not
  predictor expressions.
- **H24** (cross-band harmonic-generation correction): H203 uses
  no bands and no other channel; terminals are same-channel
  lagged differences only.
- **H126** (learned prototype coefficient library, charged
  index): H203 charges no per-leaf index into a library; one
  expression, only the admission selector bit is charged.

**Body-audit caveat: this keyword check is not a full body audit.**
What was checked is exactly items 1–4 above: 202 titles, SUMMARY
mention counts, and keyword presence in the stated markdown. The
bodies of H1–H202 were not read in full for this lane,
non-markdown scratch was not searched, and the incumbent encoder
at `feda993` was not audited for an existing evolved-expression
correction under other vocabulary. A body-level audit of the
closest priors (H7, H13, H24, H29, H34, H84, H200, H201, H202)
and of the incumbent predictor/cascade path is required before
any run; if any of them already applies a symbolic-regression /
genetic-programming expression-tree predictor correction, H203
is void as a duplicate, not reinterpreted.

### Hypothesis / mechanism

H200/H201/H202 test nonlinear corrections via kernel dictionary,
threshold trees, and random recurrent features respectively. The
distinct H203 hypothesis is that part of the residual's
conditional mean is a *simple compositional arithmetic rule* of
recent decoded differences — e.g. a clamped, sign-aware,
ratio-like or min/max-gated combination of a few lags, of the
kind hand-designed lanes H7/H29/H34/H84–H91 each guessed one
instance of — and that genetic-programming symbolic regression
over a small integer grammar can find a better instance than
hand design, at trivial deterministic decode cost (≤15 integer
nodes/sample). This is a hypothesis to test, not a measured
result.

Mechanism (frozen design; any change needs a run amendment
before scoring):

- Placement: additive integer correction to the incumbent
  per-sample prediction, before residual formation:
  `r[t] = x[t] - (pred_inc[t] + corr[t])`, where `corr[t]` is
  computed only from samples decoded before `t`. Predictor
  coefficients, contexts, scan order, and all incumbent state
  evolution are otherwise untouched. If the pinned incumbent
  leaf does not expose a separable per-sample prediction at
  this interface, H203 as worded is void until amended.
- Terminals (decoder-derivable, frozen): eight lagged
  differences `u_i = x[t-i] - x[t-i-1]` for `i = 1..8`, each
  scaled by a frozen per-bit-depth shift (16-bit and 24-bit
  classes only, pinned in the amendment) and clamped to a
  frozen range; plus constants from a frozen set
  {0, ±1, ±2, ±4, ±8, ±16} in scaled units. No terminal uses
  `x[t]`, any future sample, the other channel, `pred_inc[t]`,
  or any transmitted quantity. Zero padding at file start,
  frozen; history may cross leaf boundaries.
- Grammar (frozen): binary ops {add, sub, min, max,
  saturating-multiply}, unary ops {neg, abs, arithmetic
  shift-right by frozen 1..4}, every node output saturated to
  a frozen integer range (pinned in the amendment) so overflow
  is impossible and evaluation is platform-identical. No
  division, no transcendental functions, no floating point on
  the decode path. Expression size cap: **≤15 nodes, depth
  ≤5**. Final `corr[t]` is the root value unscaled by the
  frozen inverse shift, clamped so `pred_inc + corr` stays
  inside the sample range.
- Search (offline, train-244 only): exactly **one**
  genetic-programming run from the single frozen seed
  **20261230**, single-threaded deterministic implementation,
  population/generation/compute caps and fitness function
  (train residual MSE of `x - (pred_inc + corr)` plus a frozen
  per-node complexity penalty) pinned in the run amendment
  before the run starts. **No seed search and no re-runs with
  tweaked grammar/fitness**: trying other seeds or grammars on
  train, validation, or held-out converts this into a successor
  lane. The run emits a Pareto set of **at most 16 candidate
  expressions** (by train fitness vs node count, selection rule
  pinned in the amendment), frozen and hashed before validation
  is read.
- Selection: the single scored expression is chosen from those
  ≤16 frozen candidates on **validation-87 only**, by exact
  admitted size (not MSE), then frozen in writing. No other
  hyperparameter is tuned anywhere; grammar, caps, shifts, and
  clamps above are design constants, not validation-tuned.
- Admission and charged side information: exact-size admission
  per leaf. The encoder codes the leaf both ways (incumbent,
  H203-corrected) and emits the smaller; a **1-bit selector per
  leaf is charged** in the exact total whether or not H203 wins
  that leaf. That selector bit is the **only** per-file/per-leaf
  side information: no expression, coefficients, or seed are
  transmitted. The frozen expression is a format-constant asset,
  like the incumbent trained stack: not charged per file, but
  its exact serialized size (cap **≤512 B**) and SHA-256 must be
  disclosed in the run amendment and report so any amortisation
  can be applied by the reader. Any leaf where an H203 residual
  would exceed the incumbent residual syntax range is forced to
  the incumbent arm (selector 0) and counted — never clipped.
  If implementation needs any further syntax, or the asset
  exceeds the cap, H203 as worded is void until amended and
  re-registered with that syntax/asset charged or capped.

### Why it could plausibly clear advance — or why it is exploratory

Advance is 45,206 B over 90,411,667 B (0.05%). A correction with
RMS `delta` against residual RMS `sigma` saves roughly
`delta^2/(2*sigma^2)` of residual entropy rate if the entropy
stage prices the residual as centred, so `delta/sigma` of about
3.2% sustained is of advance order, and exact per-leaf admission
floors the downside at the charged selector bits. The case for
H203 is that a 15-node compositional rule can express
interactions (gating, clamping, sign-aware scaling) that the
linear cascade cannot and that H201's axis-aligned partitions
approximate only coarsely, while generalising better than a
large model if the true structure is simple. Against it: the
incumbent cascade plus context/mixer/MLP entropy stack already
prices much shape-conditional structure (absorption); GP search
over a huge expression space on train-244 will overfit train
idiosyncrasies, and fitness is residual MSE, not exact coded
size, so search optimises a proxy; selecting 1 of 16 candidates
on validation-87 adds a further selection bias the single
held-out shot must survive; eight lagged differences is a narrow
window; saturating multiply and clamped terminals discard
amplitude information across 16/24-bit level differences; and
the hand-designed rule lanes H84–H91 suggest simple rules in
this space have historically been marginal. This lane is
therefore **exploratory with a high prior probability of kill**:
**P(kill) ≈ 89%** (gain <= 18,082 B), P(undecided) ≈ 7%,
P(advance, gain >= 45,206 B) ≈ 4%, subjective, before the body
audit and any validation measurement. No gain is claimed.

### Exact preregistered run protocol (future run, post-freeze only; NOT RUN)

- Data: real, licence-verified audio only. Evolution/fitting on
  **train-244 only**; candidate selection on **validation-87
  only**; exactly **one** scoring shot on the frozen held-out 33
  (proxy total 90,411,667 B) at the expression frozen in writing
  beforehand (asset SHA-256 recorded). No synthetic audio for
  any gain number (synthetic inputs only for decoder round-trip
  unit tests, never scored). Held-out audio is not read during
  design, evolution, or selection; validation audio is not read
  during evolution.
- Order of operations, frozen: (1) body-level distinctness audit
  (caveat above) and incumbent predictor-path audit, including
  confirming the separable-prediction interface and residual
  syntax headroom; (2) identity control on validation-87 (below);
  (3) the single GP run on train-244 (seed 20261230, caps/fitness
  pinned in the amendment beforehand), emitting ≤16 frozen,
  hashed candidates; (4) select one candidate on validation-87
  by exact admitted size, freeze in writing; (5) placebo
  ablation on validation-87 (below) must pass; (6) one
  held-out-33 scoring run. No re-runs with tweaked settings,
  different seeds, or re-evolved expressions against held-out;
  any revival is a successor lane (H204+), never a rerun.
- Exact charged accounting, all side information charged:

  ```
  total(file) = container_bytes
              + sum over leaves [ leaf_header_bytes
                                + 1 selector bit (charged always)
                                + entropy-coded payload bytes
                                + flush / byte-alignment padding
                                + per-leaf CRC / integrity bytes ]
  gain(file)  = total_incumbent(file) - total_H203(file)
  gain        = sum over the 33 held-out files of gain(file)
  ```

  All quantities are exact emitted bytes from the pinned
  encoder, not entropy estimates, Rice proxies, MSE reductions,
  or `-log2 p` sums. Forced-incumbent leaves (residual-range
  guard) are included with their selector bit charged and
  reported as a count. The frozen asset size and hash are
  reported alongside, uncharged per file per the mechanism
  above.
- Bit-exact decode requirement: every emitted file must decode
  to PCM bit-identical to the source (SHA-256 of canonical PCM,
  as in the incumbent verify-by-readback), checked on **every**
  file scored, not sampled. A single mismatch invalidates the
  run.
- Reporting: per-file gain table for all 33 files (including
  leaves where admission fell back or was forced), total gain
  in bytes and percent, selector-bit overhead total, admission
  win-rate per leaf, correction RMS relative to residual RMS,
  the scored expression in full, asset size/hash, GP compute
  used, encode/decode time multiplier vs incumbent, and the
  validation numbers that selected the candidate. Negative and
  zero results reported as measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B.**
- **Advance: gain >= 45,206 B.**
- Between: undecided; revisit only via a successor lane with a
  new preregistration, not by re-running H203 on held-out.

### Falsification / kill conditions and controls

- **Duplicate kill:** body audit finds a symbolic-regression /
  genetic-programming expression-tree predictor correction
  already in a prior lane or the incumbent — H203 void on
  paper, no scoring.
- **Interface kill:** the pinned incumbent leaf exposes no
  separable per-sample prediction, or residual syntax headroom
  cannot be guaranteed under the correction clamp — H203 void
  as worded, no scoring under a reinterpretation.
- **Identity control (must pass first):** H203 with the
  expression replaced by constant 0 (correction identically 0)
  must reproduce the incumbent exactly per file on
  validation-87 apart from the charged selector bits; otherwise
  the harness is wrong and no H203 number may be produced.
- **Placebo ablation:** the selected expression evaluated on
  terminals delayed by 64 samples (validation only; the
  correction then carries no information about the current
  residual beyond slow marginal statistics) must not gain on
  validation-87; a placebo gain proves an accounting or leakage
  bug.
- **Ablations (validation only):** linear-only grammar
  (add/sub/shift/constants; bounds how much is nonlinearity vs
  a re-found linear tap set), no-multiply grammar, and node
  caps {7, 15} (15 is the preregistered cap for scoring; the
  others bound the complexity cost). Ablation expressions are
  evolved on train-244 under the same single-seed rule and are
  never scored on held-out.

### Risks and cost / RAM notes

- **Absorption risk (main):** downstream context/mixer/MLP
  modelling may already price the conditional mean H203 removes,
  so exact gain may be near zero even if residual MSE falls;
  selection by exact admitted size on validation, not MSE, is
  the guard.
- **Search-overfit risk:** one GP run, no seed search; the
  evolved expression may fit train-244 noise and the 1-of-16
  validation selection may compound it. That is accepted by
  design — seed/grammar shopping would invalidate the held-out
  shot.
- **Proxy-fitness risk:** evolution optimises MSE + complexity,
  not exact bytes; a lower-MSE expression can code larger.
- **Determinism risk:** any platform-dependent rounding in
  expression evaluation diverges encoder from decoder; the
  grammar is integer-only with frozen saturation, and
  round-trip is checked on every scored file. GP search itself
  must be single-threaded deterministic so the candidate set is
  reproducible from seed 20261230.
- **Leakage risk:** any terminal, fitness term, or selection
  step derived from `x[t]` itself, future samples, the other
  channel, or validation/held-out audio beyond the protocol
  above voids the run.
- **Cost:** decode adds ≤15 integer node evaluations per sample
  on admitted leaves only — negligible CPU, measured and
  reported, not charged to the bitstream; encoder-side exact
  admission roughly doubles leaf encode work in the affected
  path, likewise measured. The GP run is offline compute on
  train-244 (caps pinned in the amendment, disclosed in the
  report); runtime state is the frozen asset (≤512 B) plus 8
  terminal values — negligible RAM. A future run is a heavy
  search plus encode over train-244/validation-87/held-out-33
  and is **not** authorised by this preregistration.

### Revisit conditions

- If killed (gain <= 18,082 B): H203 is closed as worded. A
  successor lane may revisit symbolic regression only with a
  materially different mechanism (e.g. exact-size fitness, a
  wider terminal set, or per-class expressions) under a new
  preregistration, and only if intervening evidence (e.g.
  H200/H201/H202 results) shows a nonlinear conditional mean
  exists that dictionary/tree/reservoir corrections cannot
  capture.
- If undecided (18,082 B < gain < 45,206 B): revisit only via a
  successor preregistration naming what changes (grammar,
  fitness, terminal set, candidate count) and why; never by
  re-running H203 with different settings or seeds.
- If the body audit voids H203 as a duplicate, or the interface
  kill triggers, the number is retired, not reinterpreted.

### What is needed post-freeze to run it

1. Freeze F2 lifted for this lane / separate authorisation for a
   heavy run, after form-2 and RAM gates clear.
2. Body-level distinctness audit (H7/H13/H24/H29/H34/H84/H200/
   H201/H202 bodies + incumbent predictor path at the
   then-pinned head) and a run amendment pinning the exact
   incumbent binary/configuration, the separable-prediction
   interface, residual range guard, terminal scaling/clamps,
   grammar saturation ranges, GP implementation/caps/fitness/
   candidate-selection rule, selector syntax placement, and
   asset cap/hash procedure — before any evolution or scoring.
   The incumbent for the run must be re-pinned in that
   amendment; this preregistration does not silently substitute
   a different basis for 90,411,667 B.
3. Implementation in scratch, identity control + placebo passing
   on validation-87, candidate selected and frozen, then the
   single held-out-33 shot under the protocol above.

## Status

**PREREGISTERED NOT RUN.** No gain claimed, no gain measured, no
held-out audio read, nothing landed (freeze F2). Distinctness is
title/keyword-level with the body-audit caveat stated above.
