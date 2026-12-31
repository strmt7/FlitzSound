# Wave335 track2 — H171–H174 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only at HEAD `feda993`; no repo file edited, nothing landed,
nothing run or measured, **no compression gain claimed or measured**.
All four lanes are PREREGISTERED NOT RUN, gated behind form-2 / RAM and
explicit authorization for a heavy exact run. Greg's named tracks are
covered explicitly by name, one each: **small AI** (H171),
**component decomposition** (H172), **pattern library** (H173), and
**pooled / pool-revisit** (H174, gated revisit condition below).

Held-out standing (unchanged, context only): frozen held-out 33/33,
total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG, **NOT SOTA**; Mode3/h48 integrated
(Mode 3 and the h48 union are in the shipped stack; whole-file h48
total unmeasured, see incumbent ambiguity below).

## Duplicate-check section (done before writing)

Method, light text work only:

1. **Sources searched / compared against:**
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138 titles, all 138),
   `wave328/track-b/REPORT.md` (H139–H142),
   `wave329/hseries/REPORT.md` (H143–H150),
   `wave330/track2/REPORT.md` (H151–H154),
   `wave331/track2/REPORT.md` (H155–H158),
   `wave332/track2/REPORT.md` (H159–H162),
   `wave333/track2/REPORT.md` (H163–H166), and
   `wave334/track2/REPORT.md` (H167–H170), all under
   `~/workspace/flitzsound-work/`. Headings were also grep-extracted
   across `wave*/track*/REPORT.md` to confirm no other H batch exists
   outside that chain. H171 occurs in the prior sources only as
   successor numbering ("a successor lane (H171+)") in wave334, with
   no title or mechanism; H172, H173, and H174 occur zero times.
   So this batch legitimately starts at H171; no prior lane is
   renumbered or reused. All 170 prior titles checked against are
   listed verbatim in the appendix; `check.py` reloads them from the
   sources (138 + 4 + 8 + 4 + 4 + 4 + 4 + 4 = 170) and asserts none
   equals a new H171–H174 title.
2. **H167–H170 topics established (wave334):** H167 tiny trained
   decoder-derivable next-leaf length selector; H168 per-leaf
   modulo-M wrapped-residual decomposition; H169 within-file
   FIR-colouration segment-copy reference; H170 same-venue
   room-response parameter pool. None of H171–H174 reuses any of
   those four mechanisms (see per-lane closest-prior notes).
3. **Keyword scan** over the eight registry/report sources above
   (case-insensitive): `shortlist` 0, `pruning` 0, `spline` 0,
   `knot` 0, `channel-swap` 0, `channel swapped` 0, `sample-pack` 0,
   `sample pack` 0, `preset` 0. Closest prior H per lane is named
   under each lane with why it is distinct, including known
   negatives (pooled closure, B12 copy artefact).

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin `2c671d4`,
  frozen held-out-33 total **90,411,667 B**. Kill ≤ **18,082 B** charged
  exact saving (floor of 0.02% of that total: floor(90,411,667 ×
  0.0002) = 18,082); advance ≥ **45,206 B** (ceil of 0.05%:
  ceil(90,411,667 × 0.0005) = 45,206); strictly between is undecided.
  Thresholds are absolute bytes, never recomputed as a percentage of a
  different total.
- Ambiguity carried from wave329–334, stated explicitly: the shipped
  stack additionally includes Mode3/h48 integrated (h48 union −0.3203%
  leaf bits, 111/111, whole-file total unmeasured). Before any lane
  runs, its run amendment must name exactly one incumbent: (a) frozen
  e8 at `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately gated heavy
  run. No lane may claim a saving against an unnamed incumbent.

## Common falsifier protocol (applies to H171–H174 verbatim)

Exact-size admission per leaf (H173: per copied segment; H174: per pool
with per-file fallback): variant admitted only if its total coded size —
payload + all signalling charged below + any library/menu/pool bytes
charged in full + arithmetic flush/restart cost — is strictly smaller
than the named incumbent's exact size for the same audio span; ties keep
the incumbent. Data: real licence-verified audio only, no synthetic-only
or synthetic training data; any learned/frozen parameter derived from
frozen corpus-449 train-244 only, selected on validation-87, then
**one** guarded held-out-33 shot; heldout-118 secondary must be
same-sign for advance. The mechanism must also beat its matched control
(per lane) by >18,082 B on held-out-33 in addition to clearing the
headline gate; beating the incumbent but not the control is a kill of
the claimed mechanism. Changing any frozen parameter, menu, feature
list, or threshold after seeing held-out numbers creates a successor
lane (H175+), never a rerun. Decoder cost stated per lane in
MACs/sample; no per-sample transformer anywhere (binding constraint is
MACs/sample; speed is not gating at this phase, but cost is disclosed,
not hidden). Corpus-449 remains gated and untrained (train-244 /
validation-87 / heldout-118).

## H171 — Small-AI: tiny trained decoder-derivable candidate-configuration shortlist selector (frozen micro-MLP maps previous-leaf features to a 4-entry shortlist, charged shortlist index or escape to full menu)

- **Mechanism:** The incumbent chooses one candidate configuration per
  leaf from a frozen menu (≤32 configurations: predictor/entropy/lane
  combinations, exact list frozen in the run amendment) and signals
  that choice. A frozen micro-MLP (≤12 decoder-derivable features from
  the previous decoded leaf — energy, zero-crossing rate, residual
  kurtosis proxy, lag-1 correlation proxy, previous configuration
  index — integer-quantized weights) outputs a ranked 4-entry
  shortlist of configurations for the next leaf. Encoder and decoder
  compute the identical shortlist from decoded history, so the
  shortlist itself needs zero signalling. Per leaf the encoder either
  signals a shortlist index (which of the 4) or an escape followed by
  the full-menu index exactly as the incumbent signals it. Training
  target, frozen before any held-out contact: on train-244, the
  exact-size-optimal configuration per leaf under the named incumbent;
  the model is trained to rank that configuration into the shortlist,
  selected on validation-87 by charged index bits, then frozen.
- **Why it might help:** Adjacent leaves usually live in the same
  regime, so the optimal configuration is predictable one leaf ahead
  even when it is not predictable from a fixed prior. If the optimal
  configuration lands in a 4-entry shortlist most of the time, its
  index costs fewer bits than a full-menu index; escapes bound the
  downside to the escape signalling on misses. This is a signalling
  saving only — it cannot improve any leaf's payload, which caps the
  ceiling hard (see prior).
- **Exact-bit accounting/charging:** Per leaf: escape flag and
  shortlist/full index charged at exact coded size (arithmetic-coded
  with frozen contexts, flush cost included); payload charged at the
  exact size of the configuration actually chosen, which must be the
  same configuration the incumbent would choose for that leaf unless
  the amendment freezes a different rule — no silent payload change.
  Frozen model weights charged once per file in full if the format
  carries them per file (exact byte count in the amendment), else
  stated as shipped-format constants with the charged-per-file
  sensitivity also reported. Pre-run ceiling check, mandatory: the
  amendment must count held-out-33 leaves × maximum per-leaf index
  saving; if that ceiling is <45,206 B the lane is killed on paper
  without a run, and if it is ≤18,082 B it is killed outright.
  Admission per leaf only if charged total is strictly smaller than
  the incumbent's exact size for the same leaf.
- **Closest prior H / why distinct:** H1 (predictive coding of leaf
  side-information — predicts/codes the overhead values themselves,
  no learned shortlist and no escape structure); H18/H21/H22 (per-leaf
  transmitted menus for mixer weights / adaptation rate / context
  granularity — transmitted choices, not a decoder-derivable learned
  shortlist over the whole configuration menu); H157/H161/H165/H167
  (decoder-derivable selectors that *replace* signalling for one
  variable — predictor order / scan order / transform class / leaf
  length; H171 keeps exact signalling and only shortens the index,
  with an escape, so it can never force a suboptimal configuration);
  H126/H128/H130 (learned libraries addressed by charged indices —
  the index is the cost there, here shrinking the index is the whole
  mechanism). `shortlist`/`pruning` 0 hits in H1–H170.
- **Control:** Identical shortlist size, escape structure, accounting,
  and model byte charge, with the shortlist replaced by (a) the fixed
  4 most frequent optimal configurations on train-244, and (b) a
  shuffled-feature micro-MLP of identical size trained on permuted
  targets. Matching H171 within 18,082 B falsifies the learned
  one-leaf-ahead prediction mechanism (a fixed shortlist capturing the
  same saving means regime persistence adds nothing).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on held-out-33 vs the named incumbent (90,411,667 B basis).
  Prior: P(advance) ≈ 1% / P(undecided) ≈ 9% / P(kill) ≈ 90% — the
  per-leaf index saving is at most a few bits, the incumbent index is
  already entropy-coded, and escape flags tax every miss; the ceiling
  check may kill it before any run. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: train on
  corpus-449 train-244 only, select on validation-87, freeze weights/
  features/menu/shortlist size, ceiling check, then one guarded
  held-out-33 shot with exact-size admission per leaf; advance
  requires ≥45,206 B vs incumbent AND >18,082 B vs both controls,
  heldout-118 same-sign. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer-quantized
  micro-MLP evaluated once per leaf from decoded history only;
  bit-identical at both ends, no signalling for the shortlist itself.
  Decodability: escape path is exactly the incumbent syntax, so every
  leaf remains decodable even if the shortlist is useless. Decoder
  cost: one small MLP per leaf, ≪1 MACs/sample amortized over a leaf
  (exact MACs/sample stated in the amendment from frozen leaf size
  and weight count).

## H172 — Component-decomposition: per-leaf cubic-spline trend component with charged knot values, detrended remainder exact-coded

- **Mechanism:** Per leaf, the residual (or, if the amendment freezes
  it so, the pre-prediction signal — one choice only, frozen) is
  decomposed into a smooth trend component plus a remainder. The
  trend is a cubic Hermite spline through knot values placed every
  256 samples (frozen spacing; leaf-edge knots shared with the
  neighbouring leaf's trend by a frozen rule so no sample is
  double-charged), with knot slopes derived decoder-side from
  neighbouring knot values by a frozen finite-difference rule — only
  knot values are transmitted. The trend is evaluated in exact
  integer arithmetic with frozen rounding, subtracted sample-wise,
  and the remainder is exact-coded by the incumbent stack. Encoder
  searches knot values (quantized to a frozen grid) to minimize
  charged total; a charged per-leaf admission flag includes trend-off
  (= incumbent).
- **Why it might help:** Slow swells, fades, vibrato-rate level drift,
  and low-frequency wander that a fixed-order predictor tracks only
  with lag leave a smooth, low-curvature component in the residual.
  A spline captures that component with one charged value per 256
  samples and C1 continuity, where a step component pays a jump at
  every change-point and a single quadratic cannot bend more than
  once per leaf.
- **Exact-bit accounting/charging:** Knot values charged at exact
  coded size (delta-from-previous-knot coding with frozen contexts,
  including leaf-edge knots and any flush); admission flag charged
  per leaf; remainder charged at exact coded size; no charge for
  slopes (decoder-derived) but the derivation rule is frozen and any
  deviation is a successor lane. Admission only if knots + flag +
  remainder is strictly smaller than the incumbent's exact size for
  the same leaf. Knot spacing, quantization grid, and rounding frozen
  in the amendment before any held-out contact; searching spacings
  on held-out numbers is prohibited (successor lane instead).
- **Closest prior H / why distinct:** H135 (per-leaf quadratic
  polynomial trend — one parabola per leaf, charged coefficients;
  H172 is piecewise cubic with many charged knots and decoder-derived
  slopes, a different bias/variance point); H159 (piecewise-constant
  step component — discontinuous, charged change-points; a spline is
  the smooth opposite); H34 (morphological opening/closing envelope
  centre pull — nonlinear envelope, not an additive transmitted
  trend); H63 (leaf-local linear prediction-gain ramp — scales
  prediction, does not subtract a transmitted component); H78
  (LPC coefficient interpolation — predictor trajectory, not signal
  trend); H132 (gain-envelope shape library — multiplicative frozen
  shapes, not additive free knots). `spline`/`knot` 0 hits in
  H1–H170.
- **Control:** Identical knot positions, knot values, charging, and
  admission, with (a) piecewise-linear interpolation between the same
  knots (isolates the cubic term), and (b) the H135 quadratic trend
  with matched charged bytes. Matching H172 within 18,082 B falsifies
  the cubic-spline mechanism specifically (any saving then belongs to
  generic detrending, already covered by H135/H159-class lanes).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on held-out-33 vs the named incumbent (90,411,667 B basis).
  Prior: P(advance) ≈ 4% / P(undecided) ≈ 16% / P(kill) ≈ 80% — the
  incumbent predictor already absorbs most smooth structure, and
  knot charges recur every 256 samples whether or not the trend
  earns them back. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: spacing,
  grid, slope rule, and rounding frozen from train-244/validation-87
  work only, then one guarded held-out-33 shot with exact-size
  admission per leaf; advance requires ≥45,206 B vs incumbent AND
  >18,082 B vs both controls, heldout-118 same-sign.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer Hermite
  evaluation with frozen rounding from transmitted knots and
  decoder-derived slopes; bit-identical, causal within the leaf once
  its knots are read (knots precede the leaf payload in the frozen
  syntax). Decoder ≈4 MACs/sample worst case on admitted leaves
  (cubic evaluation), ~0 on trend-off leaves; exact count in the
  amendment.

## H173 — Pattern-library: within-file channel-swapped segment-copy reference (repeated section copied with left/right exchanged, charged source offset, length and integer gain, remainder exact-coded)

- **Mechanism:** For stereo files, a segment of the current signal may
  be coded by reference to an earlier segment of the same file with
  the channels exchanged: left is predicted from the earlier right
  and right from the earlier left, scaled by a charged integer gain
  (frozen gain menu including 1.0 and sign), and the sample-wise
  remainder is exact-coded by the incumbent stack. Source must lie
  strictly before the target segment (causal, already decoded at
  both ends); source offset, length, and gain are charged per copied
  segment; a charged admission flag per segment includes copy-off
  (= incumbent). Encoder search (candidate offsets, minimum length,
  matching criterion) is encoder-only and frozen in the amendment;
  mono files are ineligible and coded as incumbent.
- **Why it might help:** Stereo production repeats material with the
  image mirrored — call-and-response panning, ping-pong delay returns,
  doubled parts panned opposite, reversed reverb throws. An unswapped
  copy reference cannot use those repeats at all; a swapped reference
  turns the mirror image into a predictor and leaves only the
  difference (new layering, decay, mastering drift) to code.
- **Exact-bit accounting/charging:** Per copied segment: admission
  flag, source offset, length, and gain charged at exact coded size;
  remainder charged at exact coded size; arithmetic flush/restart at
  segment boundaries charged. Admission only if flag + reference +
  remainder is strictly smaller than the incumbent's exact size for
  the same samples. No library bytes (source is within-file decoded
  audio). Search must not use future samples or the other channel's
  future; any candidate violating causality is excluded by
  construction, not by post-hoc filtering.
- **Closest prior H / why distinct:** H156 (within-file refrain
  segment-copy — same-channel copy; H173's source is channel-exchanged,
  disjoint candidate set); H160 (pitch-transposed copy) / H164
  (tempo-stretched copy) / H169 (FIR-colouration copy) — all transform
  the copied segment in time/frequency/colour, none exchanges
  channels; H8 (inter-channel long/fractional delay alignment —
  aligns channels within a leaf, no segment reference); H31 (Hilbert
  quadrature cross-channel predictor — per-sample cross prediction,
  no repeated-segment reference); H124 (onset-aligned repeated-
  transient template — short templates, same channel). Known
  negative carried: B12 full-track copy evidence was 1/699 frames,
  −100 B, a search asymmetry, not a copy win; H173 must overcome that
  prior with exact charged accounting. `channel-swap`/
  `channel swapped` 0 hits in H1–H170.
- **Control:** Identical search budget, candidate count, charging, and
  admission, with (a) unswapped same-channel copy (H156-style) as the
  reference, and (b) channel-swapped copy from a uniformly random
  earlier offset of the same length distribution. Matching H173
  within 18,082 B falsifies the mirrored-repeat mechanism.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on held-out-33 vs the named incumbent (90,411,667 B basis).
  Prior: P(advance) ≈ 2% / P(undecided) ≈ 8% / P(kill) ≈ 90% —
  exact mirrored repeats long enough to amortize offset/length/gain
  charging are probably rare in 20 s excerpts, and the B12 result
  says within-file copy wins are near-absent at this scale.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: search
  parameters and gain menu frozen from train-244/validation-87 only,
  then one guarded held-out-33 shot with exact-size admission per
  copied segment; advance requires ≥45,206 B vs incumbent AND
  >18,082 B vs both controls, heldout-118 same-sign.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer gain multiply
  and subtract of already-decoded swapped-channel samples; bit-
  identical. Decodability: source strictly precedes target, offset/
  length/gain precede the remainder in the frozen syntax, copy-off
  is exactly incumbent syntax. Decoder ≤1 MACs/sample on copied
  segments (gain multiply), ~0 elsewhere; memory = decoded history
  back to the maximum charged offset (frozen bound in amendment).

## H174 — Pooled/library: same-documented-sample-pack asset pool (shared loop/one-shot component assets derived jointly across full tracks using one documented sample pack, charged once, per-file standalone fallback)

- **Explicit revisit condition (pooled was closed negative at scale):**
  Pooled compression was closed negative at scale: leave-one-out
  ≤0.009% charged negative, and N=50–141 charged negative with
  specificity ≤0.01pp and no hierarchy gain. The recorded revisit
  conditions were a passing carrier asset or same-album/full-track
  evidence. H174 may only ever run under a full-track variant of the
  second condition, narrowed to isolate shared source material: pools
  consisting solely of full tracks documented (licence-verified
  metadata) as built from one named sample pack / loop library,
  spanning at least two different performers and at least two
  different albums/sessions, so pack identity is not confounded with
  performer, album, session, venue, or composition. Same-album pools
  (H158), same-composition pools (H162), same-performer
  same-instrument pools (H166), same-venue pools (H170),
  undocumented-provenance pools, excerpt pools, and the frozen
  held-out-33 excerpt set as a pool are explicitly out of scope; if
  no eligible same-pack full-track pool exists in licence-verified
  data, H174 stays NOT RUN / undecidable rather than being re-scoped.
- **Mechanism:** For an eligible pool, a small shared asset block —
  quantized loop/one-shot component waveforms (frozen maximum count
  and total asset bytes) derived jointly from train-side pool tracks
  only, never from the track being coded (leave-one-out derivation
  for any target track) — is transmitted once in a pool header. Each
  track may subtract gain-scaled instances of a shared asset at
  charged positions (charged asset index, offset, length, integer
  gain per instance, including off = incumbent) with the remainder
  exact-coded. Each track keeps a standalone fallback: a track is
  coded standalone whenever its exact size including its charged
  share of the pool header is not smaller.
- **Why it might help:** Tracks built from the same sample pack
  literally contain the same recorded loops and one-shots, sample-
  identical before mixing/mastering. That is the strongest form of
  shared structure a pool can have — stronger than shared priors
  (H158), shared room (H170), or shared instrument body (H166) — and
  jointly deriving the asset waveforms from full tracks and charging
  them once is the one pooled signal the closed mixed-pool tests did
  not isolate.
- **Exact-bit accounting/charging:** Pool header bytes (asset
  waveforms, asset table, pool signalling) charged in full exactly
  once against the pool total; per-instance index/offset/length/gain
  signalling charged per instance; per-file fallback signalling
  charged per track; headline saving = sum of standalone exact sizes
  − (pool header + sum of pooled/fallback exact sizes). No per-file
  double-counting or free amortization; the run amendment must freeze,
  before any coding, how the pool total maps onto the 90,411,667 B
  held-out-33 basis for the absolute thresholds below, and may not
  recompute thresholds as a percentage of a different total. Asset
  derivation must exclude the target track (leave-one-out) so no
  track codes itself from its own audio via the header.
- **Closest prior H / why distinct:** H147 (cross-file learned
  percussion one-shot waveform library — a shipped/learned library
  charged per file, percussion only, no documented shared provenance
  and no pool amortization; H174's assets are derived jointly from an
  eligible pool, charged once, loops included, provenance-gated);
  H149 (pool as carrier for a shared shipped library asset — any
  pool, asset shipped not derived, no pack identity); H158 (same-
  album session priors — no shared waveforms); H162 (same-composition
  alternate-take reference — whole-track reference, not shared
  component assets); H166/H170 (instrument-body / venue parameter
  pools — parametric components, not literal shared recordings);
  H124/H156 (within-file transient template / refrain copy — single
  file, no pool). `sample-pack`/`sample pack`/`preset` 0 hits in
  H1–H170.
- **Control:** Identical header size, asset count/bytes, derivation
  procedure, accounting, and fallback, with pools formed from
  mismatched-pack combinations of the same track count and total
  duration (destroying pack identity, keeping pool size and
  amortization). Matching H174 within 18,082 B falsifies the
  same-pack mechanism and re-confirms pooled closure.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on the pool total against the 90,411,667 B basis mapping
  frozen in the run amendment (absolute thresholds, never recomputed
  as percentages). Prior: P(advance) ≈ 3% / P(undecided) ≈ 12% /
  P(kill) ≈ 85% — eligible documented pools may not exist in
  licence-verified data at all, and mixing/mastering differences may
  destroy sample-identity even where provenance matches.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted only
  as stated: eligible pools pre-registered from licence-verified
  same-pack full tracks before any coding; asset derivation from
  train-side pools only with leave-one-out for targets, pool
  construction selected on validation-side pools, one guarded
  held-out pool shot; advance requires ≥45,206 B vs standalone
  incumbent sum AND >18,082 B vs mismatched-pack control.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer gain multiply
  and subtract of transmitted asset waveforms at charged positions;
  bit-identical. Decodability: pool header precedes every track that
  uses it, instances reference only header assets and already-decoded
  samples, standalone fallback tracks need no pool data. Decoder
  ≤1 MACs/sample on admitted instances (gain multiply), ~0
  elsewhere; memory = asset block size (frozen bound in amendment;
  a pool whose assets cannot state a bounded size stays NOT RUN).

## Tracked by name (unchanged this wave)

- **AI:** Mode 3 and h48 union integrated, unchanged; H171 is a new
  preregistration only. Corpus-449 gated, untrained.
- **Pooled:** closed negative at scale; H174 is gated on the explicit
  revisit condition above.
- **Component-decomposition / pattern-library:** H172/H173 extend them
  with mechanisms absent from the H1–H170 registry.
- Standing: held-out 33/33, 90,411,667 B, NOT SOTA; no lane above is
  run, measured, or claimed.

## Verification

`python3 check.py` (stdlib only, light) verifies: 4 lane headings
H171–H174 in order with named-track coverage, threshold arithmetic vs
90,411,667 B (kill 18,082 B / advance 45,206 B), required per-lane
fields, PREREGISTERED NOT RUN wording, no-gain-claim wording, title
non-duplication vs all 170 prior titles H1–H170 reloaded from the
registry/report sources, appendix verbatim match, successor numbering
H175+, and keyword absence for the new mechanisms in prior sources.
It runs nothing and measures nothing.

## Appendix — prior titles checked against (H1–H170, verbatim)

- H1: Predictive coding of leaf side-information across segments
- H2: Causal mixture-of-experts prediction (per-sample gating)
- H3: Time-varying predictor: backward-adaptive refinement of transmitted LPC
- H4: Sparse long-lag tap predictor (early-reflection / delay taps)
- H5: Entropy-state inheritance + flush carry across segments
- H6: Decoder-known residual conditioning: range truncation + predicted-value context
- H7: Monotone warp predictor (limiter/saturation-aware)
- H8: Inter-channel long/fractional delay alignment leaf
- H9: Exact-pattern segment modes
- H10: duplicates queued F1 (estimator+spectral; title in wave211 registry, not light-feasible)
- H11: Arithmetic-payload tail truncation (encoder-only, current syntax)
- H12: lag-windowed (bandwidth-expanded) autocorrelation LPC candidate
- H13: nonlinear feature taps appended to the OLS leaf
- H14: time-reversed causal leaf: preregistered, NOT run
- H15: fused sign pass conditioned on predictor trajectory
- H16: frozen population priors for cold-start entropy contexts
- H17: nibble-symbol arithmetic residual lane
- H18: per-leaf transmitted mixer-weight menu
- H19: per-leaf transmitted residual intercept (recentering menu)
- H20: per-leaf transmitted cascade stage-order permutation
- H21: per-leaf transmitted bitplane adaptation-rate menu
- H22: per-leaf transmitted context-granularity menu
- H23: per-group max-plane elision in enhanced bitplane leaves
- H24: cross-band nonlinear (harmonic-generation) correction lane
- H25: two-phase significance/refinement bitplane scan
- H26: continuous decorrelation-coefficient trajectory k(t)
- H27: zero-run token entropy lane
- H28: frequency-warped LPC predictor lane
- H29: median-clamped LPC predictor lane
- H30: pole-zero (ARMA) predictor lane
- H31: Hilbert quadrature cross-channel predictor lane
- H32: triangular-LFO modulated-delay predictor lane
- H33: fractional-difference hyperbolic-tap predictor lane
- H34: causal morphological opening/closing envelope-centre pull lane
- H35: Burrows–Wheeler suffix-sort residual permutation entropy lane
- H36: decoder-derivable log-domain GARCH conditional-variance context lane
- H37: plane-start significance distance-transform context lane
- H38: dyadic interval set-partitioning significance-tree entropy lane
- H39: MAP changepoint segment-age significance-density context lane
- H40: block top-share magnitude-dominance context lane
- H41: plane-start left/right mass-asymmetry context lane
- H42: plane-start own-magnitude-tier refinement-bit context lane
- H43: leaf-position quartile significance-bit context lane
- H44: same-plane previous-bit context lane
- H45: next-sample higher-bit magnitude mirror second-model lane
- H46: previous-bit signed model-surprise context lane
- H47: primary-context visit-gap (recency) context lane
- H48: own parent-bit refinement context lane
- H49: own-excess-over-neighbourhood-max refinement context lane
- H50: Gray-coded zigzag residual bitplane lane
- H51: per-leaf temperature (logit-scaling) recalibration of the final bit probability
- H52: same-plane current-bit streak-length (semi-Markov duration) context lane
- H53: per-context online prediction-bias cancellation (error-feedback correction of the predictor output)
- H54: mid-leaf entropy-context-state reset lane
- H55: cross-channel magnitude-first sign-pair deferral lane
- H56: causal delay-embedding nearest-neighbour predictor lane
- H57: coset-syndrome sign-plane binning with magnitude-conditioned MAP recovery lane
- H58: encoder-optimised signed-digit redundant residual representation lane
- H59: sorted-residual gap + permutation-rank (sampling-without-replacement) entropy lane
- H60: modular wrap-around (circular-domain) residual remapping lane
- H61: leaf-local parent-marginal partial pooling of ICM count states
- H62: low-plane raw-bit bypass lane
- H63: leaf-local linear prediction-gain ramp lane
- H64: adjacent-pair two-coordinate quantized-coefficient exact-descent lane
- H65: greedy damped-sinusoid transient-atom residual subtraction lane
- H66: leaf-local move-to-front residual-value recoding lane
- H67: previous-residual 2-adic valuation (trailing-zero) context lane
- H68: integer Haar lifting (sum-difference) transform on adjacent residual pairs
- H69: diagonal previous-sample higher-plane bit context lane
- H70: own higher-part popcount-threshold context lane
- H71: residual sign-concordance gated sign-bit context lane
- H72: online running-median (quantile-tracker) magnitude context lane
- H73: decoder-derivable trailing residual excess-kurtosis (fourth-moment tail-heaviness) context lane
- H74: decoder-derivable trailing residual lag-1 serial-correlation context lane
- H75: decoder-derivable trailing half-window energy-slope (rising-energy) context lane
- H76: decoder-derivable trailing residual cubic-asymmetry (third-moment skewness) context lane
- H77: decoder-derivable trailing residual turning-point (local-extrema count) context lane
- H78: per-leaf LPC coefficient-vector linear interpolation (previous-to-current endpoint) predictor lane
- H79: decoder-derivable trailing residual distinct-value count (alphabet richness) context lane
- H80: decoder-derivable trailing residual mode share (modal concentration) context lane
- H81: decoder-derivable trailing residual ordinal-pattern Simpson concentration context lane
- H82: decoder-derivable trailing residual sign-sequence Lempel–Ziv phrase-count complexity context lane
- H83: decoder-derivable trailing residual exceedance-count dispersion (Fano) context lane
- H84: decoder-derivable prediction term-cancellation-conditioned shrinkage predictor lane
- H85: decoder-derivable signal slope-streak-conditioned prediction-increment damping lane
- H86: decoder-derivable local quantization-grid snapping predictor lane
- H87: decoder-derivable trailing slew-rate (maximum-slope) prediction-increment clamp lane
- H88: decoder-derivable trailing observed-range prediction clamp lane
- H89: decoder-derivable alternating-difference (period-2 phase) prediction pull lane
- H90: decoder-derivable exact-repeat plateau (held-level) prediction pull lane
- H91: decoder-derivable geometric difference-ratio (exponential-approach) prediction pull lane
- H92: mirrored (reverse-sample-order) bitplane entropy scan, exact-admitted per leaf
- H93: decoder-derivable backward-adaptive Rice parameter (per-sample EMA scale tracking), exact-admitted per leaf
- H94: per-leaf exact-admitted residual first-difference (delta-of-residual) entropy lane
- H95: decoder-derivable lag-2 neighbour partial-magnitude context split, exact-admitted per leaf
- H96: adjacent-pair joint two-bit symbol coding with online odds-ratio coupling over the enhanced bitplane stack, exact-admitted per leaf
- H97: decoder-derivable cross-plane adaptation-state seeding (vertical ICM count inheritance) over the enhanced bitplane stack, exact-admitted per leaf
- H98: dual-timescale ICM count-state mixing (fast shadow counts, geometric-mean blend) over the enhanced bitplane stack, exact-admitted per leaf
- H99: online per-bucket affine logit recalibration after correction/local-max, exact-admitted per leaf
- H100: per-state hypergradient (IDBD) adaptive learning rate for the incumbent online affine logit stage, exact-admitted per leaf
- H101: Laplace posterior-variance predictive logit shrinkage for the incumbent online affine logit stage, exact-admitted per leaf
- H102: per-bucket discounted-log-loss Hedge (multiplicative-weights) reweighting of the fixed enhanced-bitplane component mix, exact-admitted per leaf
- H103: significance-gated adaptation freeze for top-plane (transient) samples in the enhanced bitplane stack, exact-admitted per leaf
- H104: reversible integer Walsh–sequency transform of 8-residual blocks before the incumbent bitplane stack, exact-admitted per leaf
- H105: rail-distance bounded-support forced-sign elision in a fused sign/reconstruction pass, exact-admitted per leaf
- H106: final-cascade-stage rounding-residue bucket logit offset for low bitplanes in a fused pass, exact-admitted per leaf
- H107: final-cascade-stage weight-update-norm volatility bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf
- H108: successive final-cascade-stage weight-update direction-alignment bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf
- H109: final-cascade-stage tap-weight participation ratio (effective tap count) bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf
- H110: final-cascade-stage tap-weight lag-centroid bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf
- H111: final-cascade-stage even-lag vs odd-lag tap-weight mass imbalance bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf
- H112: final-cascade tap-weight signed-mass coherence bucket logit offset for sign and low bitplanes
- H113: final-cascade tap-weight alternating-lag signed mass (Nyquist-response ratio) bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf
- H114: final-cascade tap-weight total-variation roughness bucket logit offset for sign and low bitplanes in a fused pass, exact-admitted per leaf
- H115: Per-leaf transmitted probability-quantization dither seed for arithmetic-coder probability rounding, exact-admitted per leaf
- H116: Bit-reversed (van der Corput) sample-order bitplane entropy scan, exact-admitted per leaf
- H117: Decoder-derivable trailing residual leading-digit (mantissa) context bucket for sign and low bitplanes, exact-admitted per leaf
- H118: Reversible integer 4-point cosine-like lifting transform of residual blocks before the incumbent bitplane stack, exact-admitted per leaf
- H119: Decoder-derivable prediction-addition carry-chain-length bucket logit offset for low bitplanes, exact-admitted per leaf
- H120: Trailing zero-crossing-interval regularity (coefficient of variation) bucket logit offset for sign and low bitplanes, exact-admitted per leaf
- H121: Trailing plane-0 bit agreement-rate (source LSB-structure) regime bucket logit offset for plane 0 and plane 1, exact-admitted per leaf
- H122: Trailing residual Bowley quantile-skewness bucket logit offset for sign and low bitplanes, exact-admitted per leaf
- H123: Component-decomposition: reversible integer median-filter harmonic/percussive split of the residual, both components exact-coded separately
- H124: Pattern-library: within-file onset-aligned repeated-transient template subtraction with charged offset and integer gain
- H125: Small-AI: tiny trained two-scale Laplace-mixture weight predictor from decoder-derivable spectral-flux features
- H126: Pattern-library + small-AI: learned prototype predictor-coefficient library, leaf assigned to one of 16 frozen prototypes by 4 charged bits
- H127: Component-decomposition: pitch-synchronous periodic/aperiodic split of the residual, both components exact-coded separately
- H128: Pattern-library: learned library of entropy-adaptation warm-start states, leaf initialized from one of 8 frozen snapshots by 3 charged bits
- H129: Small-AI: tiny trained stereo cross-channel coupling-coefficient predictor, quantized menu exact-admitted per leaf
- H130: Pattern-library + small-AI: learned context-remapping table library, leaf coded under one of 8 frozen context permutations by 3 charged bits
- H131: Component-decomposition: sparse-outlier plus clipped dense-core split of the residual, both components exact-coded separately
- H132: Pattern-library: learned gain-envelope shape library, leaf residual factored by one of 16 frozen envelope shapes with charged scale
- H133: Small-AI: tiny trained entropy-adaptation-rate predictor, quantized rate menu exact-admitted per leaf
- H134: Pooled-carrier: shared pool-header carrier (one frozen context-state snapshot + shared leaf-menu table), fully charged, per-file standalone fallback
- H135: Component-decomposition: per-leaf quadratic polynomial trend component with charged coefficients, detrended remainder exact-coded
- H136: Pattern-library: learned chirp/glissando frequency-trajectory template library, tonal component subtracted with charged phase and gain
- H137: Small-AI: tiny trained arithmetic-coder restart-interval selector, frozen restart menu exact-admitted per leaf
- H138: Pattern-library: learned periodic amplitude-modulation prototype library, periodic-divisor exact factorisation of the residual
- H139: Component-decomposition: per-leaf greatest-common-divisor factorisation of the residual, quotient exact-coded
- H140: Pattern-library: grammar (Re-Pair-style) dictionary over quantized residual symbols, dictionary fully charged
- H141: Component-decomposition: polyphase even/odd split with charged interpolation-kernel menu for the odd subsequence
- H142: Entropy context: hashed exact trailing-tuple context bucket for sign and low bitplanes, exact-admitted per leaf
- H143: Component-decomposition: reversible integer wavelet-packet lifting tree per leaf, tree charged, subbands exact-coded
- H144: Pattern-library: learned harmonic-stack (chord partial) template library, stack subtracted with charged root, gain and decay
- H145: Small-AI: tiny trained generalized-Gaussian shape-parameter predictor, quantized shape menu exact-admitted per leaf
- H146: Component-decomposition + pattern-library: sparse learned atom dictionary, matching-pursuit subtraction with charged atom indices and gains
- H147: Pattern-library: cross-file learned percussion one-shot waveform library, instance subtracted with charged index, offset and gain
- H148: Small-AI: tiny trained decoder-derivable warm-start snapshot selector, no signalling
- H149: Pooled-carrier only: pool as carrier for a shared shipped library asset, fully charged, per-file standalone fallback
- H150: Component-decomposition: sign-run plus magnitude-stream split of the residual, both components exact-coded separately
- H151: Component-decomposition: recursive feedback comb/allpass reverberation-tail generation from decoded excitation, remainder exact-coded
- H152: Entropy context: decoder-derivable pitch-class (chroma) bucket logit offset for sign and low bitplanes, exact-admitted per leaf
- H153: Component-decomposition: per-file mains-hum harmonic interference subtraction with charged frequency, phase and gains, remainder exact-coded
- H154: Segmentation: onset-anchored leaf-boundary placement with charged boundary offsets, exact-admitted against the fixed grid
- H155: Component-decomposition: per-leaf reversible integer pair-rotation (principal/orthogonal components) of the residual, angle class charged, both components exact-coded
- H156: Pattern-library: within-file refrain segment-copy reference (repeated section copied with charged source offset, length and integer gain, remainder exact-coded)
- H157: Small-AI: tiny trained decoder-derivable predictor-order selector (frozen micro-MLP maps previous-leaf features to next-leaf LPC order class, no signalling)
- H158: Pooled/library: same-album session-parameter pool (shared predictor-prior and residual scale/shape priors estimated jointly across full tracks of one album/session, charged once, per-file standalone fallback)
- H159: Component-decomposition: per-leaf piecewise-constant step component with charged change-points, detrended remainder exact-coded
- H160: Pattern-library: within-file pitch-transposed segment-copy reference (repeated section copied at a charged transposition ratio, remainder exact-coded)
- H161: Small-AI: tiny trained decoder-derivable bitplane scan-order selector (frozen micro-MLP maps previous-leaf features to next-leaf scan class, no signalling)
- H162: Pooled/library: same-composition alternate-take pool (cross-file segment reference between full tracks of one composition, charged once, per-file standalone fallback)
- H163: Component-decomposition: reversible integer lapped MDCT-like spectral decomposition per leaf group, coefficients exact-coded, overlap-add exact reconstruction
- H164: Pattern-library: within-file tempo-stretched segment-copy reference (repeated section copied at a charged pitch-preserved tempo ratio, remainder exact-coded)
- H165: Small-AI: tiny trained decoder-derivable transform-class selector (frozen micro-MLP maps previous-leaf features to next-leaf transform class, no signalling)
- H166: Pooled/library: same-performer same-instrument physical-model parameter pool (shared body-resonance component parameters estimated jointly across full tracks, charged once, per-file standalone fallback)
- H167: Small-AI: tiny trained decoder-derivable next-leaf length selector (frozen micro-MLP maps previous-leaf features to next leaf-length class, no signalling)
- H168: Component-decomposition: per-leaf modulo-M wrapped-residual decomposition (charged modulus class, quotient and centred wrapped components exact-coded separately)
- H169: Pattern-library: within-file FIR-colouration segment-copy reference (repeated section copied through a charged short FIR equalisation filter, remainder exact-coded)
- H170: Pooled/library: same-venue room-response parameter pool (shared early-reflection component parameters estimated jointly across full tracks recorded in one documented venue, charged once, per-file standalone fallback)
