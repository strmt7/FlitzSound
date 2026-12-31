# Wave355 track (a) — H200 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, head `feda993`
(full `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` per wave354
SUMMARY), freeze F2: nothing lands, no commits/pushes/branches/
PRs/tags/releases from this lane, scratch only under
`~/workspace/flitzsound-work/wave355/`. Light compute only (title
extraction and keyword grep; no encode, no training, no compile).
Real data only in any future run. **No compression gain is claimed
or measured. H200 is PREREGISTERED NOT RUN.**

Standing proxy (context, not re-measured): frozen held-out 33/33
total **90,411,667 B**. H-series thresholds on that proxy:
**kill <= 18,082 B**, **advance >= 45,206 B** (0.02% / 0.05% of
90,411,667 B, as established for the series).

## H200 — Online decoder-derivable kernel-LMS (KLMS) predictor correction with novelty-admitted dictionary, exact-admitted per leaf

### Distinctness check (done before writing, with counts)

Sources checked, exactly:

1. `~/workspace/flitzsound-work/wave354/SUMMARY.md` read in full
   (H199 preregistered there; calib3-a1 withheld, GAP-3 F not met;
   freeze F2; thresholds above) and `wave354/track_a_h199.md` read
   in full for format/conventions.
2. Prior H titles extracted: title registry
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138) plus
   `## H<n>` headings grepped from `wave32*/ wave33*/ wave34*/
   wave35*/` `*.md` files (wave355 excluded), deduplicated by
   H-number: **199 unique titles, H1–H199, none missing, none
   >= H200**. H200 is the next free number. `track_a_check.py`
   re-derives this set and re-checks the keyword absence below.
3. Candidate key terms grepped (case-insensitive) against those
   199 titles: `kernel-lms` **0 hits**, `KLMS` **0**,
   `novelty-admitted` **0**, `novelty` **0**, `rbf` **0**,
   `lms` **0**, `kernel` 2 (H141 interpolation-kernel menu for a
   polyphase split; H190 fixed `[1,-2,1]` second-difference
   kernel — neither is a reproducing/RBF kernel or an adaptive
   filter), `dictionary` 2 (H140 Re-Pair grammar dictionary,
   charged; H146 sparse learned atom dictionary, charged indices
   — H200's dictionary is online, decoder-derived, untransmitted),
   `gaussian` 1 (H145 generalized-Gaussian shape-parameter
   predictor — a residual-distribution shape, not a Gaussian RBF
   kernel), `nonlinear` 2 (H13, H24), `nearest-neighbour` 1 (H56).
4. `KLMS|kernel-lms|novelty criterion` grepped over `*.md` bodies
   in `wave3*`, `wave21*`, `wave22*`: **0 files**. A wider body
   grep for `kernel-(lms|ridge|adaptive)|KLMS|reproducing kernel|
   random fourier|volterra|copula|normalizing flow` over `wave3*`
   markdown also returned 0 files (this is also why a Volterra
   lane was *not* chosen: see H13 below).
5. H13's preregistration body (`wave218/track5/PREREG.md`) read:
   its mechanism is transmitted sign/abs feature taps fitted by
   OLS per segment, and it explicitly distinguishes itself from a
   prior "D3 Volterra: products `x_i·x_j` of past samples" screen.
   H200 is neither: no transmitted coefficients, no polynomial
   product features, no per-segment batch fit — it is a causal
   online kernel adaptive filter whose entire state is derived
   from already-decoded samples.

Closest priors and why H200 differs at title/keyword level: H13
(transmitted sign/abs taps, batch OLS; H200 untransmitted, online,
RBF-kernel regression over recent difference patterns), H56
(delay-embedding nearest-neighbour predictor — a single-neighbour
lookup by title; H200 is a weighted sum over a novelty-admitted
dictionary of centres with LMS-updated weights, not a neighbour
copy), H2 (mixture-of-experts gating among predictors), H3
(backward-adaptive refinement of transmitted *linear* LPC), H24
(cross-band harmonic-generation correction), H53 (per-context
online prediction-bias cancellation — a scalar bias per context,
not a function of an 8-dimensional input pattern), H84
(cancellation-conditioned shrinkage of the linear predictor),
H141/H190 (`kernel` in unrelated senses, above), H199 (final bit
*probability* recalibration in the entropy domain; H200 changes
the *prediction* in the sample domain, before residual formation).

**Body-audit caveat: this keyword check is not a full body audit.**
What was checked is exactly items 1–5 above: 199 titles, the
wave354 summary and H199 body in full, the H13 preregistration
body, and keyword presence in the stated markdown bodies. The
bodies of H1–H198 (other than H13/H199) were **not** read in
full, non-markdown scratch was not searched, and the incumbent
encoder at `feda993` was not audited for an existing kernel /
RBF / adaptive-nonlinear predictor-correction stage under other
vocabulary (e.g. any echo/reservoir or cascade stage that already
expresses a local pattern-conditional mean correction). A
body-level audit of the closest priors (H2, H3, H13, H24, H53,
H56, H84) and of the incumbent predictor path is required before
any run; if any of them already applies an online kernel/RBF
dictionary predictor correction, H200 is void as a duplicate,
not reinterpreted.

### Hypothesis / mechanism

The incumbent predictor is (per prior-wave records) predominantly
linear/cascade-based, with nonlinear *entropy* modelling
downstream. The hypothesis is that the conditional mean of the
residual given the recent waveform *shape* — not just its sign
pattern (H13), level, or a scalar context bias (H53) — is
systematically non-zero for recurring local shapes (attack
transients, asymmetric saturation, periodic waveform segments),
and that a small online kernel regression can capture part of
that mean causally, per leaf, with no transmitted parameters.

Mechanism (frozen design; any change needs a run amendment
before scoring):

- Placement: additive integer correction to the incumbent
  per-sample prediction, before residual formation:
  `r[t] = x[t] - (pred_inc[t] + corr[t])`, where `corr[t]` is
  computed only from samples decoded before `t`. Predictor
  coefficients, contexts, scan order, and all incumbent state
  evolution are otherwise untouched. If the pinned incumbent
  leaf does not expose a separable per-sample prediction at this
  interface, H200 as worded is void until amended — the
  correction must not be smuggled into a different stage.
- Input: per stream, `u[t]` is the 8-dimensional vector of
  lagged first differences
  `(x[t-1]-x[t-2], ..., x[t-8]-x[t-9])` from decoded history
  (history may cross the leaf boundary; at file start, zero
  padding, frozen). Streams in a leaf (e.g. mid/side as the
  incumbent defines them) keep separate dictionaries; admission
  is joint per leaf (below).
- Dictionary and correction: per leaf and stream, state resets
  at leaf start (empty dictionary ⇒ `corr = 0`, identity cold
  start). Correction is a Gaussian RBF expansion over at most
  **64 centres** `c_j` (past input vectors):
  `f(u) = Σ_j alpha_j · exp(-||u-c_j||² / (2·sigma²))`,
  `corr[t] = clamp(round(f(u[t])))` with the clamp keeping
  `pred_inc + corr` inside the sample range, all in exact
  fixed-point arithmetic (below). `sigma²` is a decoder-derivable
  trailing scale: a frozen integer EMA of `||u||²/8` within the
  leaf, reset per leaf to a frozen bit-depth-derived initial
  value, floored above zero, updated causally after each sample;
  a dimensionless bandwidth multiplier is selected on validation
  only (protocol below).
- Online update (after `x[t]` is decoded, so encoder and decoder
  perform it identically): let `e[t] = (x[t]-pred_inc[t]) - f(u[t])`
  (unrounded `f`). If the dictionary is not full and the novelty
  criterion `max_j k(u[t],c_j) < tau` holds (vacuously true when
  empty), `u[t]` is appended as a new centre with `alpha = 0`.
  Then all weights take one normalized-LMS step in kernel space:
  `alpha_j += eta · e[t] · k(u[t],c_j) / (Σ_i k(u[t],c_i)² + eps)`.
  No eviction once the 64-centre cap is reached (frozen; early
  centres going stale is a known risk, counted in P(kill), and
  an eviction variant would be a successor lane, not a rerun).
  `tau`, `eta`, `eps`, the EMA rate, and the bandwidth
  multiplier are frozen constants of the format/amendment,
  selected on validation only from the small grids below — never
  transmitted per file or per leaf.
- Decoder-derivability / exactness: centres, weights, `sigma`,
  and every `corr[t]` are functions of already-decoded samples
  and frozen constants only, so the decoder reconstructs
  `x[t] = pred_inc[t] + corr[t] + r[t]` exactly, with `r[t]`
  entropy-decoded exactly as in the incumbent. All arithmetic
  on the decode path is integer/fixed-point specified in the
  amendment: squared distances in 64-bit (with a frozen preshift
  or 128-bit intermediate if the amendment's bounds require it),
  `exp(-z)` via a frozen fixed-point lookup table with frozen
  interpolation/rounding, weights in a frozen fixed-point format
  with frozen saturation. No floating point on the decode path,
  so encoder and decoder derive bit-identical corrections on
  every platform. Any leaf where an H200 residual would exceed
  the incumbent residual syntax range is forced to the incumbent
  arm (selector 0) and counted as such — never clipped, since
  clipping would break losslessness.
- Admission: exact-size admission per leaf. The encoder codes
  the leaf both ways (incumbent, H200-corrected) and emits the
  smaller; a **1-bit selector per leaf is charged** in the exact
  total whether or not H200 wins that leaf (new syntax bit,
  charged, not hidden). Per leaf, H200 therefore loses at most
  the selector bit plus any header/alignment delta, all charged
  below.
- Nothing is transmitted besides that selector bit: no centres,
  weights, hyperparameters, seeds, or trained assets; no training
  occurs at all, so there is no training-data leakage channel and
  no shipped asset to charge. If implementation turns out to need
  any further syntax, H200 as worded is void until amended and
  re-registered with that syntax charged.

### Why it could plausibly clear advance — or why it is exploratory

Advance is 45,206 B over 90,411,667 B (0.05%). In residual terms,
a correction with RMS `δ` against residual RMS `σ` saves roughly
`δ²/(2σ²)` of residual entropy rate if the entropy stage prices
the residual as centred — so `δ/σ ≈ 3.2%` sustained would be of
advance order, and exact per-leaf admission floors the downside
at the charged selector bits. Against that: the incumbent cascade
plus downstream context/mixer modelling already prices much
shape-conditional structure (a non-zero conditional mean is
partly absorbed by context-dependent residual modelling even
when the prediction itself is uncorrected, which is exactly the
absorption H13's protocol warned about); the dictionary is capped
at 64 centres, resets every leaf, and adapts online from a cold
start, so early-leaf samples gain nothing and centres may be
stale by leaf end; integer rounding of `corr` wastes sub-LSB
correction at 16-bit; and LMS noise can make `f` a net harm on
leaves admission then rejects, wasting the selector bit. This
lane is therefore **exploratory with a high prior probability of
kill**: P(kill, gain <= 18,082 B) ≈ 85%, P(undecided) ≈ 10%,
P(advance, gain >= 45,206 B) ≈ 5%, subjective, before the body
audit and any validation measurement. No gain is claimed.

### Exact measurement protocol (future run, post-freeze only)

- Data: real, licence-verified audio only. Development and all
  parameter selection on validation-87 (from the frozen
  corpus-449 splits train 244 / validation 87 / held-out 118);
  exactly **one** scoring shot on the frozen held-out 33 (proxy
  total 90,411,667 B) at settings frozen in writing beforehand.
  No synthetic audio for any gain number (synthetic inputs only
  for decoder round-trip unit tests, never scored). Held-out
  audio is not read during design or tuning.
- Order of operations, frozen: (1) body-level distinctness audit
  (caveat above) and incumbent predictor-path audit, including
  confirming the separable-prediction interface and residual
  syntax headroom; (2) identity control on validation-87 (below);
  (3) select bandwidth multiplier from {0.5, 1, 2}, `eta` from
  {0.25, 0.5, 1.0}, and `tau` from {0.85, 0.92, 0.97} on
  validation-87 only (dictionary cap fixed at 64, input fixed at
  8 lagged differences — these are not tuning knobs), defaulting
  to multiplier 1 / `eta` 0.5 / `tau` 0.92 if ambiguous; freeze
  in writing; (4) one held-out-33 scoring run. No re-runs with
  tweaked settings against held-out; any revival is a successor
  lane (H201+), never a rerun.
- Exact charged accounting, all side information charged:

  ```
  total(file) = container_bytes
              + sum over leaves [ leaf_header_bytes
                                + 1 selector bit (charged always)
                                + entropy-coded payload bytes
                                + flush / byte-alignment padding
                                + per-leaf CRC / integrity bytes ]
  gain(file)  = total_incumbent(file) - total_H200(file)
  gain        = sum over the 33 held-out files of gain(file)
  ```

  All quantities are exact emitted bytes from the pinned encoder,
  not entropy estimates, Rice proxies, or `-log2 p` sums. Forced-
  incumbent leaves (residual-range guard) are included with their
  selector bit charged and reported as a count.
- Bit-exact decode requirement: every emitted file must decode
  to PCM bit-identical to the source (SHA-256 of canonical PCM,
  as in the incumbent verify-by-readback), checked on **every**
  file scored, not sampled. A single mismatch invalidates the run.
- Reporting: per-file gain table for all 33 files (including
  leaves where admission fell back or was forced), total gain in
  bytes and percent, selector-bit overhead total, dictionary
  occupancy / admission win-rate per leaf, encode/decode time
  multiplier vs incumbent, and the validation numbers that
  selected the settings. Negative and zero results reported as
  measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B.**
- **Advance: gain >= 45,206 B.**
- Between: undecided; revisit only via a successor lane with a
  new preregistration, not by re-running H200 on held-out.

### Falsification / kill conditions and controls

- **Duplicate kill:** body audit finds an online kernel/RBF
  dictionary predictor correction already in a prior lane or the
  incumbent — H200 void on paper, no scoring.
- **Interface kill:** the pinned incumbent leaf exposes no
  separable per-sample prediction, or residual syntax headroom
  cannot be guaranteed under the correction clamp — H200 void as
  worded, no scoring under a reinterpretation.
- **Identity control (must pass first):** H200 with `eta = 0`
  (dictionary may fill, weights stay zero, `corr` identically 0)
  must reproduce the incumbent exactly per file on validation-87
  apart from the charged selector bits; otherwise the harness is
  wrong and no H200 number may be produced.
- **Placebo ablation:** centres admitted from a deterministically
  time-shifted input stream (validation only; correction then
  carries no causal information about the current sample beyond
  marginal statistics) must not gain; a placebo gain proves an
  accounting or leakage bug.
- **Ablations (validation only):** dictionary cap {16, 64, 256}
  (64 is the preregistered value; the others bound the cap's
  cost), correction applied to sign of residual only vs full
  correction (bounds how much is mean-shift vs shape), and
  per-stream vs pooled-across-streams dictionary (per-stream is
  the preregistered default).

### Cost / RAM notes

Runtime state per stream is at most 64 centres × 8 integer inputs
plus 64 fixed-point weights and the scale EMA — a few KiB,
negligible RAM. Decode cost is up to 64 kernel evaluations
(8-dimensional distance + table `exp`) per sample on admitted
leaves, which is real CPU and must be measured and reported, not
charged to the bitstream; encoder-side exact admission roughly
doubles leaf encode work in the affected path, likewise measured.
No training, no corpus dumps, no large tables (the `exp` table is
a frozen format constant, disclosed in the amendment). A future
run is nevertheless a heavy encode over validation-87 +
held-out-33 and must wait for form-2 completion and RAM/host
gates; it is **not** authorised by this preregistration.

### What is needed post-freeze to run it

1. Freeze F2 lifted for this lane / separate authorisation for a
   heavy run, after form-2 and RAM gates clear.
2. Body-level distinctness audit (H2/H3/H13/H24/H53/H56/H84
   bodies + incumbent predictor path at the then-pinned head) and
   a run amendment pinning the exact incumbent binary/
   configuration, the separable-prediction interface, residual
   range guard, fixed-point formats, `exp` table, EMA and clamp
   rules, and selector syntax placement — before any scoring.
   The incumbent for the run must be re-pinned in that amendment;
   this preregistration does not silently substitute a different
   basis for 90,411,667 B.
3. Implementation in scratch, identity control + placebo passing
   on validation-87, settings frozen, then the single held-out-33
   shot under the protocol above.

## Status

**PREREGISTERED NOT RUN.** No gain claimed, no gain measured, no
held-out audio read, nothing landed (freeze F2). Distinctness is
title/keyword-level with the body-audit caveat stated above.
