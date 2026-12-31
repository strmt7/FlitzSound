# Wave357 track (a) — H202 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, head `feda993`
(verified by `git rev-parse --short HEAD` this lane), freeze F2:
nothing lands, no commits/pushes/branches/PRs/tags/releases from
this lane, scratch only under
`~/workspace/flitzsound-work/wave357/track-a-h202/`. Light compute
only (title extraction and keyword grep; no encode, no training,
no compile). Real data only in any future run. **No compression
gain is claimed or measured. H202 is PREREGISTERED NOT RUN.**

Standing proxy (context, not re-measured): frozen held-out 33/33
total **90,411,667 B**. H-series thresholds on that proxy:
**kill <= 18,082 B**, **advance >= 45,206 B** (0.02% / 0.05% of
90,411,667 B, as established for the series).

## H202 — Online decoder-derivable echo-state reservoir predictor correction with frozen random recurrent state and NLMS-trained linear readout, exact-admitted per leaf

### Distinctness check (done before writing, with counts)

Full grep output: `evidence_distinctness.txt` in this directory.
Method and counts, exactly:

1. Prior H titles extracted as in waves 355/356: title registry
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138) plus
   `## H<n>` headings grepped from `wave3*/*.md` and
   `wave3*/*/*.md` (wave357 excluded), deduplicated by H-number:
   **201 unique titles, H1–H201, none missing**. H202 is the next
   free number.
2. Cross-check against the task-specified sources: **65**
   `wave*/SUMMARY.md` files exist; **109** distinct H1–H201
   numbers are mentioned across them (SUMMARYs do not mention
   every lane, hence the registry+headings extraction above is
   the title source of record, with track files supplying the
   H139–H201 headings).
3. Candidate key terms grepped (case-insensitive) against those
   201 titles: `reservoir` **0 hits**, `echo-state` **0**,
   `echo state` **0**, `esn` **0**, `recurrent` **0**, `leaky`
   **0**, `spiking` **0**, `liquid` **0**, `readout` **0**. The
   nearest generic terms are `state-space` 1 hit (H176),
   `nonlinear` 2 (H13, H24), `kernel` 3 (H141, H190, H200),
   `tree` 3 (H38, H143, H201) — none is a recurrent reservoir.
4. Body grep `reservoir|echo[- ]state|liquid state|spiking
   neural` over `wave3[0-9][0-9]` markdown (scratch repo-doc
   copies excluded): exactly **1 hit**,
   `wave355/track_a_h200.md:85`, the phrase "any echo/reservoir
   or cascade stage" inside H200's body-audit caveat — a warning
   to check the incumbent, not a reservoir lane. A wider grep
   also found "small convolutional/recurrent residual" in a
   predictor-models idea list in a scratch copy of the repo's
   `docs/EXTREME.md` (`wave3/wt/docs/EXTREME.md:351`): an
   unpreregistered idea-list mention, disclosed here, not an
   H-lane and not evidence of an implemented reservoir.

Closest priors and why H202 differs at title/keyword level:

- **H200** (online kernel-LMS correction, novelty-admitted RBF
  dictionary over a static lagged-difference window): H202 has
  no dictionary and no kernels; its features are the state of a
  *recurrent* dynamical system with fading memory extending
  beyond any fixed lag window, and only a linear readout over
  that state adapts online. Same placement (additive predictor
  correction), different feature-generating mechanism.
- **H201** (frozen offline-trained gradient-boosted regression
  trees): H202 trains nothing offline and has no trees or
  thresholds; the recurrent matrix is random and frozen, the
  readout adapts online per file from decoded samples only.
- **H13** (transmitted sign/abs feature taps, batch OLS per
  segment): H202 transmits no taps/coefficients and fits nothing
  per segment; adaptation is causal, per-sample, decoder-side.
- **H176** (per-leaf integer state-space trend-plus-cycle
  decomposition, charged initial state): a structured
  trend/cycle decomposition of the residual with transmitted
  state; H202's state is a high-dimensional random nonlinear
  reservoir, never transmitted, acting on the prediction.
- **H151** (recursive comb/allpass reverberation-tail
  generation): a physical reverberation model generating a
  component; H202 generates no audio component, only a
  correction term from a learned readout.
- **H56** (delay-embedding nearest-neighbour predictor), **H53**
  (scalar per-context online bias), **H2** (mixture-of-experts
  gating), **H84–H91** (hand-designed shrinkage/clamp/pull
  rules): none has a recurrent learned feature state.
- **H194/H199** (probability-recalibration field / isotonic
  bit-probability recalibration): entropy-domain; H202 is a
  sample-domain prediction correction before residual formation.
- Recorded incumbent/negative context (prior-wave records, not
  H titles): a tiny GRU was among the recorded AI negatives, and
  the integrated Mode-3/h48 MLP stack is entropy-domain. H202
  is deliberately *not* a trained recurrent network: recurrence
  weights are random and frozen, so there is no backpropagation
  through time, no trained gating, and decode cost is bounded
  sparse fixed-point arithmetic. The GRU negative is a reason
  for the high P(kill) below, not a duplicate.

**Body-audit caveat: this keyword check is not a full body audit.**
What was checked is exactly items 1–4 above: 201 titles, SUMMARY
mention counts, and keyword presence in the stated markdown. The
bodies of H1–H201 were not read in full for this lane,
non-markdown scratch was not searched, and the incumbent encoder
at `feda993` was not audited for an existing reservoir/recurrent
correction under other vocabulary (H200's caveat, item 4 above,
flags exactly this). A body-level audit of the closest priors
(H2, H13, H53, H56, H151, H176, H200, H201) and of the incumbent
predictor/cascade path is required before any run; if any of
them already applies a random-recurrent-reservoir predictor
correction, H202 is void as a duplicate, not reinterpreted.

### Hypothesis / mechanism

The incumbent predictor is (per prior-wave records) predominantly
linear/cascade-based, with nonlinear entropy modelling downstream.
H200/H201 test nonlinear corrections from a *static* recent-shape
window (kernel dictionary / threshold trees). The distinct H202
hypothesis is that part of the residual's conditional mean depends
on longer, fading-memory temporal context (recent phrase-level
dynamics: attack/decay envelopes, vibrato phase, reverberant
build-up) that a fixed 8-lag window cannot represent, and that a
random recurrent reservoir — the echo-state construction, where
only a linear readout is trained — can expose that dependence at
bounded, deterministic decode cost. This is a hypothesis to test,
not a measured result.

Mechanism (frozen design; any change needs a run amendment
before scoring):

- Placement: additive integer correction to the incumbent
  per-sample prediction, before residual formation:
  `r[t] = x[t] - (pred_inc[t] + corr[t])`, where `corr[t]` is
  computed only from samples decoded before `t` and from
  `pred_inc[t]` itself. Predictor coefficients, contexts, scan
  order, and all incumbent state evolution are otherwise
  untouched. If the pinned incumbent leaf does not expose a
  separable per-sample prediction at this interface, H202 as
  worded is void until amended.
- Reservoir (frozen asset): `N` leaky integrator units
  (`N` in {32, 64}, selected on validation only),
  `s[t] = (1-alpha)*s[t-1] + alpha*tanh(W s[t-1] + W_in u[t] + b)`,
  `alpha` in {0.25, 0.5}. `W` is sparse (density 1/8, frozen),
  random, generated once at design-freeze from the single frozen
  seed **20261229** by a generation procedure pinned in the run
  amendment (distribution, scaling to spectral radius approx.
  0.9, quantization), then frozen as a disclosed table asset
  (cap: **<= 4 KiB** total including `W_in` and `b`, SHA-256
  disclosed). **No seed search**: the seed above is the only
  seed; trying other seeds on validation or held-out converts
  this into a successor lane. Input `u[t]` is 4-dimensional,
  decoder-derivable: lagged differences
  `(x[t-1]-x[t-2], x[t-2]-x[t-4], x[t-4]-x[t-8], x[t-8]-x[t-16])`
  scaled by a frozen per-bit-depth shift (16-bit and 24-bit
  classes only) and clamped to [-1, 1]. No feature uses `x[t]`,
  any future sample, the other channel, or any transmitted
  quantity. History may cross leaf boundaries; zero padding at
  file start, frozen.
- Readout (online, decoder-derivable): `corr[t] =
  clamp(round(shrinkage * (w . s[t])))`, `w` initialised to 0 at
  file start and updated after each sample is decoded by NLMS,
  `w += mu * e[t] * s[t] / (eps + ||s[t]||^2)`, with
  `e[t] = x[t] - (pred_inc[t] + corr[t])`, `mu` in
  {2^-6, 2^-8, 2^-10}, `shrinkage` in {0.5, 1.0}, `eps` frozen
  in the amendment. **State and readout evolution are
  selector-independent**: they update identically whether or not
  the leaf's selector admits H202, using the decoded `x[t]` and
  the (always computable) incumbent prediction, so encoder and
  decoder cannot diverge on rejected leaves. Warm-up: first
  2048 samples of each file emit `corr = 0` while state/readout
  evolve (frozen). State/readout reset per file (per channel
  stream), carry across leaves within a file.
- Exactness/determinism: all decode-path arithmetic is integer
  fixed-point with frozen formats, frozen rounding, a frozen
  tanh lookup table (formula pinned in the amendment), weight
  clamping, and correction clamping keeping `pred_inc + corr`
  inside the sample range. No floating point on the decode
  path; encoder and decoder bit-identical on every platform.
  Any leaf where an H202 residual would exceed the incumbent
  residual syntax range is forced to the incumbent arm
  (selector 0) and counted — never clipped.
- Admission and charged side information: exact-size admission
  per leaf. The encoder codes the leaf both ways (incumbent,
  H202-corrected) and emits the smaller; a **1-bit selector per
  leaf is charged** in the exact total whether or not H202 wins
  that leaf. That selector bit is the **only** per-file/per-leaf
  side information: no reservoir state, readout weights,
  hyperparameters, or seed are transmitted. The frozen reservoir
  table is a format-constant asset, like the incumbent trained
  stack: not charged per file, but its exact byte size (cap
  4 KiB above) and SHA-256 must be disclosed in the run
  amendment and report so any amortisation can be applied by
  the reader. If implementation needs any further syntax, or
  the asset exceeds the cap, H202 as worded is void until
  amended and re-registered with that syntax/asset charged or
  capped.

### Why it could plausibly clear advance — or why it is exploratory

Advance is 45,206 B over 90,411,667 B (0.05%). A correction with
RMS `delta` against residual RMS `sigma` saves roughly
`delta^2/(2*sigma^2)` of residual entropy rate if the entropy
stage prices the residual as centred, so `delta/sigma` of about
3.2% sustained is of advance order, and exact per-leaf admission
floors the downside at the charged selector bits. The reservoir's
fading memory is the one representational axis H13/H200/H201 do
not cover, which is the entire case for H202. Against it: the
incumbent cascade plus context/mixer/MLP entropy stack already
prices much shape-conditional structure; random features are
inefficient per unit (only the readout learns, so most of the
64-dimensional state may be irrelevant to any given file); the
recorded tiny-GRU negative suggests recurrent structure has not
paid in this codec so far; online NLMS readout estimates are
noisy early in a file and after regime changes; fixed-point tanh
and input clamping discard amplitude information, especially
across 16/24-bit level differences; and a single frozen seed may
simply be a mediocre reservoir, with seed search forbidden by
this preregistration. This lane is therefore **exploratory with
a high prior probability of kill**: **P(kill) ≈ 86%** (gain
<= 18,082 B), P(undecided) ≈ 9%, P(advance, gain >= 45,206 B)
≈ 5%, subjective, before the body audit and any validation
measurement. No gain is claimed.

### Exact preregistered run protocol (future run, post-freeze only; NOT RUN)

- Data: real, licence-verified audio only. Nothing is trained
  offline, so **train-244 is not used for fitting or selection**
  and must not be read for tuning this lane. All hyperparameter
  selection on **validation-87** only; exactly **one** scoring
  shot on the frozen held-out 33 (proxy total 90,411,667 B) at
  settings and asset frozen in writing beforehand (asset
  SHA-256 recorded). No synthetic audio for any gain number
  (synthetic inputs only for decoder round-trip unit tests,
  never scored). Held-out audio is not read during design,
  generation, or tuning.
- Order of operations, frozen: (1) body-level distinctness audit
  (caveat above) and incumbent predictor-path audit, including
  confirming the separable-prediction interface, residual syntax
  headroom, and absence of an existing reservoir/recurrent
  correction; (2) identity control on validation-87 (below);
  (3) generate the reservoir table once from seed 20261229 by
  the amendment-pinned procedure, freeze and hash it;
  (4) select `N` from {32, 64}, `alpha` from {0.25, 0.5}, `mu`
  from {2^-6, 2^-8, 2^-10}, `shrinkage` from {0.5, 1.0} on
  validation-87 only, by exact admitted size (not residual MSE
  alone), defaulting to N=64 / alpha=0.25 / mu=2^-8 /
  shrinkage=1.0 if ambiguous; freeze in writing; (5) placebo
  ablation on validation-87 (below) must pass; (6) one
  held-out-33 scoring run. No re-runs with tweaked settings,
  different seeds, or regenerated assets against held-out; any
  revival is a successor lane (H203+), never a rerun.
- Exact charged accounting, all side information charged:

  ```
  total(file) = container_bytes
              + sum over leaves [ leaf_header_bytes
                                + 1 selector bit (charged always)
                                + entropy-coded payload bytes
                                + flush / byte-alignment padding
                                + per-leaf CRC / integrity bytes ]
  gain(file)  = total_incumbent(file) - total_H202(file)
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
  asset size/hash, encode/decode time multiplier vs incumbent,
  and the validation numbers that selected the settings.
  Negative and zero results reported as measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B.**
- **Advance: gain >= 45,206 B.**
- Between: undecided; revisit only via a successor lane with a
  new preregistration, not by re-running H202 on held-out.

### Falsification / kill conditions and controls

- **Duplicate kill:** body audit finds a random-recurrent-
  reservoir predictor correction already in a prior lane or the
  incumbent — H202 void on paper, no scoring.
- **Interface kill:** the pinned incumbent leaf exposes no
  separable per-sample prediction, or residual syntax headroom
  cannot be guaranteed under the correction clamp — H202 void
  as worded, no scoring under a reinterpretation.
- **Identity control (must pass first):** H202 with `mu = 0` and
  `w` initialised to 0 (correction identically 0) must reproduce
  the incumbent exactly per file on validation-87 apart from the
  charged selector bits; otherwise the harness is wrong and no
  H202 number may be produced.
- **Placebo ablation:** a readout updated identically but toward
  the residual delayed by 64 samples (validation only; the
  correction then carries no information about the current
  residual beyond slow marginal statistics) must not gain on
  validation-87; a placebo gain proves an accounting or leakage
  bug.
- **Ablations (validation only):** `W = 0` (no recurrence;
  bounds how much is fading memory vs static random features of
  the input), `N` in {16, 32, 64, 128} (64 is the preregistered
  cap for scoring; the others bound the size cost), and
  readout frozen after warm-up vs continually adapting (bounds
  the value of online adaptation vs a fixed readout).

### Risks and cost / RAM notes

- **Absorption risk (main):** downstream context/mixer/MLP
  modelling may already price the conditional mean H202 removes,
  so exact gain may be near zero even if residual MSE falls;
  selection by exact admitted size on validation, not MSE, is
  the guard.
- **Random-feature risk:** one frozen seed, no seed search; a
  poor reservoir kills the lane even if the mechanism class has
  merit. That is accepted by design — seed shopping would
  invalidate the held-out shot.
- **Adaptation risk:** NLMS readout noise, slow warm-up, and
  tracking lag after onsets/regime changes; per-leaf exact
  admission bounds the damage to selector bits, but state/readout
  evolution is selector-independent, so a bad readout state
  persists across rejected leaves until it re-adapts.
- **Determinism risk:** any platform-dependent rounding in the
  reservoir/readout update diverges encoder from decoder
  permanently within a file; fixed-point formats, LUT, and
  rounding are pinned in the amendment and round-trip checked
  on every scored file.
- **Leakage risk:** any input, state, or update derived from
  `x[t]` itself, future samples, the other channel, or
  validation/held-out audio beyond the protocol above voids
  the run.
- **Cost:** decode adds, per sample on every leaf (evolution is
  selector-independent), up to `N * N/8` sparse recurrent MACs
  (512 at N=64) plus `N` readout MACs and `N` tanh LUT lookups
  in fixed point — real CPU, measured and reported, not charged
  to the bitstream; encoder-side exact admission roughly doubles
  leaf encode work in the affected path, likewise measured.
  Runtime state is the frozen asset (<= 4 KiB) plus `N` state and
  `N` readout values — negligible RAM. A future run is a heavy
  encode over validation-87/held-out-33 and is **not** authorised
  by this preregistration.

### Revisit conditions

- If killed (gain <= 18,082 B): H202 is closed as worded. A
  successor lane may revisit the reservoir idea only with a
  materially different mechanism (e.g. offline-trained readout
  on train-244, or a structured/trained recurrence) under a new
  preregistration, and only if intervening evidence (e.g.
  H13/H200/H201 results) shows a nonlinear conditional mean
  exists that static-window corrections cannot capture.
- If undecided (18,082 B < gain < 45,206 B): revisit only via a
  successor preregistration naming what changes (asset size,
  readout training locus, input representation) and why; never
  by re-running H202 with different settings or seeds.
- If the body audit voids H202 as a duplicate, or the interface
  kill triggers, the number is retired, not reinterpreted.

### What is needed post-freeze to run it

1. Freeze F2 lifted for this lane / separate authorisation for a
   heavy run, after form-2 and RAM gates clear.
2. Body-level distinctness audit (H2/H13/H53/H56/H151/H176/
   H200/H201 bodies + incumbent predictor path at the
   then-pinned head) and a run amendment pinning the exact
   incumbent binary/configuration, the separable-prediction
   interface, residual range guard, reservoir generation
   procedure, fixed-point formats/LUT/clamps, selector syntax
   placement, and asset cap/hash procedure — before any
   generation or scoring. The incumbent for the run must be
   re-pinned in that amendment; this preregistration does not
   silently substitute a different basis for 90,411,667 B.
3. Implementation in scratch, identity control + placebo passing
   on validation-87, settings and asset frozen, then the single
   held-out-33 shot under the protocol above.

## Status

**PREREGISTERED NOT RUN.** No gain claimed, no gain measured, no
held-out audio read, nothing landed (freeze F2). Distinctness is
title/keyword-level with the body-audit caveat stated above.
