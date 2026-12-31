# Wave336 track2 — H175–H178 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only at HEAD `feda993`; no repo file edited, nothing landed,
nothing run or measured, **no compression gain claimed or measured**.
All four lanes are PREREGISTERED NOT RUN, gated behind form-2 / RAM and
explicit authorization for a heavy exact run. Greg's named tracks are
covered explicitly by name, one each: **small AI** (H175),
**component decomposition** (H176), **pattern library** (H177), and
**pooled / pool-revisit** (H178, gated revisit condition below).

Held-out standing (unchanged, context only): frozen held-out 33/33,
total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG, **NOT SOTA**; Mode3/h48 integrated
(Mode 3 and the h48 union are in the shipped stack; whole-file h48
total unmeasured, see incumbent ambiguity below).

## Duplicate-check section (done before writing)

Method, light text work only:

1. **Broad search:** glob `wave*/track*/REPORT.md` under
   `~/workspace/flitzsound-work/` matched **312 files**; extracting
   `## H<n> —` headings across them found **34 headings**
   (H5, H9, H131–H134, H139–H142, H151–H174), confirming no H batch
   outside the registry chain below carries lane headings. The
   `wave335/SUMMARY.md` was also read: it names H171–H174 only, with
   no H175–H178 lane.
2. **Authoritative prior-title chain (174 titles):**
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138, all 138),
   `wave328/track-b/REPORT.md` (H139–H142),
   `wave329/hseries/REPORT.md` (H143–H150), and
   `wave330`–`wave335/track2/REPORT.md` (H151–H174, 4 each).
   Count: 138 + 4 + 8 + 4×6 = **174**. All 174 titles are listed
   verbatim in the appendix; `check.py` reloads them from these
   sources and asserts none equals a new H175–H178 title.
3. **Numbering check:** in the prior sources plus wave335 SUMMARY,
   `H175` occurs **2 times**, both as successor numbering
   ("a successor lane (H175+)") in wave335 track2, with no title or
   mechanism; `H176`, `H177`, `H178` occur **0 times**. So this batch
   legitimately starts at H175; no prior lane is renumbered or reused.
4. **H171–H174 topics established (wave335):** H171 candidate-
   configuration shortlist selector; H172 cubic-spline trend; H173
   channel-swapped segment-copy; H174 same-documented-sample-pack
   asset pool. None of H175–H178 reuses those mechanisms (see
   per-lane closest-prior notes).
5. **Keyword scan** over the prior-title chain sources plus wave335
   SUMMARY (case-insensitive, exact counts): `tap-subset` 0,
   `tap subset` 0, `state-space` 0, `trend-plus-cycle` 0,
   `reverse-order` 0, `sample-reversed` 0, `gapless` 0,
   `crossfade` 0, `boundary-overlap` 0, `adjacent-track` 0.
   Closest prior H per lane is named under each lane with why it is
   distinct, including known negatives (pooled closure, B12 copy
   artefact).

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin `2c671d4`,
  frozen held-out-33 total **90,411,667 B**. Kill ≤ **18,082 B** charged
  exact saving (floor of 0.02% of that total: floor(90,411,667 ×
  0.0002) = 18,082); advance ≥ **45,206 B** (ceil of 0.05%:
  ceil(90,411,667 × 0.0005) = 45,206); strictly between is undecided.
  Thresholds are absolute bytes, never recomputed as a percentage of a
  different total.
- Ambiguity carried from wave329–335, stated explicitly: the shipped
  stack additionally includes Mode3/h48 integrated (h48 union −0.3203%
  leaf bits, 111/111, whole-file total unmeasured). Before any lane
  runs, its run amendment must name exactly one incumbent: (a) frozen
  e8 at `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately gated heavy
  run. No lane may claim a saving against an unnamed incumbent.

## Common falsifier protocol (applies to H175–H178 verbatim)

Exact-size admission per leaf (H177: per copied segment; H178: per pool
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
lane (H179+), never a rerun. Decoder cost stated per lane in
MACs/sample; no per-sample transformer anywhere (binding constraint is
MACs/sample; speed is not gating at this phase, but cost is disclosed,
not hidden). Corpus-449 remains gated and untrained (train-244 /
validation-87 / heldout-118).

## H175 — Small-AI: tiny trained decoder-derivable predictor tap-subset mask selector (frozen micro-MLP maps previous-leaf features to next-leaf active-lag mask class, no signalling)

- **Mechanism:** The incumbent predictor uses a fixed contiguous lag set
  per leaf. A frozen menu of ≤16 active-lag masks over a frozen lag
  window (e.g. lags 1–32, exact masks frozen in the run amendment) is
  defined; a frozen micro-MLP (≤12 decoder-derivable features from the
  previous decoded leaf — energy, zero-crossing rate, residual kurtosis
  proxy, lag-1/lag-2 correlation proxies, previous mask class —
  integer-quantized weights) selects the mask class for the next leaf
  with **no signalling**, since encoder and decoder compute it from
  decoded history. Coefficients for active lags are coded exactly as
  the incumbent codes its coefficients; inactive lags are exactly zero
  and cost nothing. Training target, frozen before any held-out
  contact: on train-244, the exact-size-optimal mask class per leaf
  under the named incumbent; selected on validation-87 by charged
  total, then frozen. A charged per-leaf admission flag includes
  mask-off (= incumbent lag set).
- **Why it might help:** Periodic and echoic material wants sparse
  long lags (pitch period, delay repeats) while noisy material wants
  dense short lags; a contiguous order pays coefficient bits for every
  intermediate lag whether or not it earns them. If the right sparsity
  pattern is predictable one leaf ahead, the leaf saves coefficient
  bits and residual bits at once, with zero mask signalling.
- **Exact-bit accounting/charging:** Per leaf: admission flag charged;
  active-lag coefficients charged at exact coded size (inactive lags
  charged zero, and no credit taken for them beyond that); residual
  charged at exact coded size; arithmetic flush charged. Frozen model
  weights and mask menu charged once per file in full if the format
  carries them per file (exact byte count in the amendment), else
  stated as shipped-format constants with the charged-per-file
  sensitivity also reported. Admission only if flag + coefficients +
  residual is strictly smaller than the incumbent's exact size for the
  same leaf. Mask menu, lag window, feature list, and quantization
  frozen in the amendment before any held-out contact.
- **Closest prior H / why distinct:** H4 (sparse long-lag tap predictor
  — encoder-chosen early-reflection/delay taps, not a learned
  decoder-derivable mask-class selector over a frozen menu); H157
  (predictor-order selector — chooses contiguous order only, cannot
  express a sparse non-contiguous lag set); H13 (nonlinear feature taps
  appended to the OLS leaf — adds taps, never removes/prunes by mask);
  H171 (configuration shortlist — shortens a charged index, keeps
  signalling; H175 has no index and changes the predictor itself);
  H165/H167/H161 (transform-class / leaf-length / scan-order selectors
  — different variable). `tap-subset`/`tap subset` 0 hits in H1–H174.
- **Control:** Identical mask menu, admission, accounting, and model
  byte charge, with (a) the single fixed mask class most frequent as
  optimal on train-244, and (b) a shuffled-feature micro-MLP of
  identical size trained on permuted targets. Matching H175 within
  18,082 B falsifies the learned one-leaf-ahead mask prediction (a
  fixed sparse mask capturing the same saving means regime prediction
  adds nothing beyond H4-style sparsity).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on held-out-33 vs the named incumbent (90,411,667 B basis).
  Prior: P(advance) ≈ 3% / P(undecided) ≈ 12% / P(kill) ≈ 85% — the
  incumbent order choice already captures most lag-structure value,
  coefficient bits are a small share, and a wrong mask is paid for in
  residual bits on every mispredicted leaf. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: train on
  corpus-449 train-244 only, select on validation-87, freeze weights/
  features/menu, then one guarded held-out-33 shot with exact-size
  admission per leaf; advance requires ≥45,206 B vs incumbent AND
  >18,082 B vs both controls, heldout-118 same-sign.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer-quantized
  micro-MLP once per leaf from decoded history only; bit-identical at
  both ends, no mask signalling. Decodability: mask-off flag is exactly
  incumbent syntax; active-lag coefficients precede the residual in the
  frozen syntax. Decoder cost: one small MLP per leaf plus ≤32 active
  taps worst case; exact MACs/sample stated in the amendment from
  frozen leaf size, weight count, and mask sizes (≪1 MACs/sample for
  the MLP itself, tap cost as incumbent predictor).
- **Costs/risks:** Training-target generation needs exact-size mask
  search per train leaf (heavy, gated); mask menu design can overfit
  train-244 regimes; coefficient-coding interaction with the incumbent
  syntax must be specified exactly or the accounting is not comparable;
  decoder tap count varies by leaf, complicating worst-case budgeting.
- **Revisit conditions:** If killed, revisit only with a materially
  larger frozen mask menu justified on validation-87, or after a
  passing H4-class sparse-tap result shows coefficient bits are worth
  more than assumed; a mere retrain on more data is a successor lane,
  not a rerun.

## H176 — Component-decomposition: per-leaf integer state-space trend-plus-cycle decomposition with charged initial state, remainder exact-coded

- **Mechanism:** Per leaf, the residual (one frozen choice of input,
  as in H172) is decomposed into a latent component generated by a
  frozen integer state-space recursion — a level/trend state plus a
  two-state cycle (rotation) state at a frozen cycle period class —
  plus a remainder. Only the charged initial state vector (level,
  trend slope, cycle phase/amplitude pair, quantized to a frozen grid)
  and a charged cycle-period class are transmitted; the component is
  then generated sample-by-sample by the frozen integer recursion
  (frozen rounding, frozen damping factor <1 so the component cannot
  diverge), subtracted, and the remainder exact-coded by the incumbent
  stack. Encoder searches the initial state to minimize charged total;
  a charged per-leaf admission flag includes component-off
  (= incumbent).
- **Why it might help:** Sustained notes with vibrato, tremolo-rate
  level oscillation, and slow swell-plus-oscillation structure are a
  trend *and* a cycle at once. A spline (H172) must spend a knot every
  256 samples to follow an oscillation; a state-space cycle follows it
  for the price of one initial state, and the trend state absorbs
  drift the cycle cannot.
- **Exact-bit accounting/charging:** Initial state values and period
  class charged at exact coded size (delta-from-previous-leaf state
  coding with frozen contexts if the amendment freezes it, else
  absolute — one choice only); admission flag charged per leaf;
  remainder charged at exact coded size; no charge for the recursion
  itself (frozen constants), but any change to damping, rounding, or
  period menu is a successor lane. Admission only if state + class +
  flag + remainder is strictly smaller than the incumbent's exact size
  for the same leaf. Period menu, quantization grid, damping, and
  rounding frozen in the amendment before any held-out contact.
- **Closest prior H / why distinct:** H172 (cubic-spline trend —
  transmitted knots, no cycle state, no recursion); H135 (quadratic
  trend) / H159 (step component) — static shapes, no latent dynamics;
  H65 (damped-sinusoid transient atoms — sparse charged atoms subtracted
  at charged positions, not a whole-leaf trend-plus-cycle state); H138
  (periodic AM prototype library — frozen shapes divided out, not a
  generated component with charged initial state); H32 (triangular-LFO
  modulated-delay predictor — modulates a delay, decomposes nothing);
  H151 (comb/allpass reverberation generation — recursive, but
  reverberation tail from excitation, no trend/cycle state).
  `state-space`/`trend-plus-cycle` 0 hits in H1–H174.
- **Control:** Identical state charging, period menu, admission, and
  accounting, with (a) cycle state forced to zero (trend-only
  state-space, isolating the cycle term), and (b) the H172 spline with
  matched charged bytes. Matching H176 within 18,082 B falsifies the
  trend-plus-cycle mechanism specifically.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on held-out-33 vs the named incumbent (90,411,667 B basis).
  Prior: P(advance) ≈ 3% / P(undecided) ≈ 12% / P(kill) ≈ 85% — the
  incumbent predictor already tracks sustained oscillation well, exact
  integer recursion rounding eats small amplitudes, and the initial
  state is charged on every admitted leaf. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: period menu,
  grid, damping, and rounding frozen from train-244/validation-87 work
  only, then one guarded held-out-33 shot with exact-size admission per
  leaf; advance requires ≥45,206 B vs incumbent AND >18,082 B vs both
  controls, heldout-118 same-sign. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Frozen integer recursion
  from transmitted initial state; bit-identical, causal within the leaf
  once its state is read (state precedes the leaf payload in the frozen
  syntax); damping <1 bounds the component by construction.
  Decoder ≈6 MACs/sample worst case on admitted leaves (trend update +
  2×2 cycle rotation), ~0 on component-off leaves; exact count in the
  amendment.
- **Costs/risks:** Encoder initial-state search is a small nonlinear
  optimization per leaf (heavy at archival effort, gated); integer
  rounding can make the cycle decay or limit-cycle in ways the encoder
  must simulate exactly; period-class menu may miss real vibrato rates;
  state delta-coding across leaves couples leaf syntax.
- **Revisit conditions:** If killed, revisit only if validation-87
  evidence shows a period class or damping regime outside the frozen
  menu dominates, or after a passing H172/H65 result proves transmitted
  smooth components earn their charge; widening the menu post-hoc on
  held-out numbers is prohibited (successor lane).

## H177 — Pattern-library: within-file reverse-order segment-copy reference (repeated section copied sample-reversed with charged source offset, length and integer gain, remainder exact-coded)

- **Mechanism:** A segment of the current signal may be coded by
  reference to an earlier segment of the same file read in reverse
  sample order: the predictor for target sample i is the already-decoded
  source sample at the mirrored position within the source segment,
  scaled by a charged integer gain (frozen gain menu including 1.0 and
  sign), and the sample-wise remainder is exact-coded by the incumbent
  stack. Source segment must lie strictly before the target segment
  (fully decoded at both ends, so reversal needs no future samples);
  source offset, length, and gain are charged per copied segment; a
  charged admission flag per segment includes copy-off (= incumbent).
  Encoder search (candidate offsets, minimum length, matching
  criterion) is encoder-only and frozen in the amendment.
- **Why it might help:** Reverse effects are a production staple —
  reversed cymbals and piano, reverse reverb swells, tape-stop/reverse
  transitions, palindromic edits — and a reversed repeat is invisible
  to a forward copy reference: the waveform is present earlier in the
  file but time-flipped. A reverse-order reference turns that material
  into a predictor and leaves only the difference (layering, decay,
  mastering drift) to code.
- **Exact-bit accounting/charging:** Per copied segment: admission flag,
  source offset, length, and gain charged at exact coded size;
  remainder charged at exact coded size; arithmetic flush/restart at
  segment boundaries charged. Admission only if flag + reference +
  remainder is strictly smaller than the incumbent's exact size for the
  same samples. No library bytes (source is within-file decoded audio).
  Search must not use future samples; any candidate whose source is not
  fully decoded before the target starts is excluded by construction.
- **Closest prior H / why distinct:** H156 (forward refrain copy) /
  H160 (pitch-transposed copy) / H164 (tempo-stretched copy) / H169
  (FIR-colouration copy) / H173 (channel-swapped copy) — every prior
  copy reads the source forward; H177 reads it sample-reversed, a
  disjoint candidate set. H14 (time-reversed causal leaf — reverses the
  coding order of a leaf itself, no segment reference to earlier audio);
  H124 (onset-aligned repeated-transient template — short forward
  templates). Known negative carried: B12 full-track copy evidence was
  1/699 frames, −100 B, a search asymmetry, not a copy win; H177 must
  overcome that prior with exact charged accounting.
  `reverse-order`/`sample-reversed` 0 hits in H1–H174.
- **Control:** Identical search budget, candidate count, charging, and
  admission, with (a) forward same-channel copy (H156-style) as the
  reference, and (b) reverse-order copy from a uniformly random earlier
  offset of the same length distribution. Matching H177 within
  18,082 B falsifies the reversed-repeat mechanism.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on held-out-33 vs the named incumbent (90,411,667 B basis).
  Prior: P(advance) ≈ 2% / P(undecided) ≈ 8% / P(kill) ≈ 90% — exact
  reversed repeats long enough to amortize offset/length/gain charging
  are probably rare in 20 s excerpts, and the B12 result says
  within-file copy wins are near-absent at this scale.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: search
  parameters and gain menu frozen from train-244/validation-87 only,
  then one guarded held-out-33 shot with exact-size admission per
  copied segment; advance requires ≥45,206 B vs incumbent AND
  >18,082 B vs both controls, heldout-118 same-sign.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer gain multiply
  and subtract of already-decoded source samples read in reverse order;
  bit-identical. Decodability: source strictly precedes target,
  offset/length/gain precede the remainder in the frozen syntax,
  copy-off is exactly incumbent syntax. Decoder ≤1 MACs/sample on
  copied segments (gain multiply), ~0 elsewhere; memory = decoded
  history back to the maximum charged offset (frozen bound in
  amendment).
- **Costs/risks:** Encoder search over reversed candidates doubles the
  copy-search space (heavy, gated); reversed material is usually
  processed (faded, reverberated) so sample-exact mirroring may not
  survive; short reversed transients may match spuriously and waste
  signalling, bounded by exact admission.
- **Revisit conditions:** If killed, revisit only on full-track (not
  excerpt) evidence or a documented reverse-effect-heavy licence-
  verified subset pre-registered before coding; relaxing minimum
  length after seeing held-out numbers is a successor lane.

## H178 — Pooled/library: gapless adjacent-track boundary-overlap pool (shared crossfade overlap waveform across documented consecutive full tracks, charged once, per-file standalone fallback)

- **Explicit revisit condition (pooled was closed negative at scale):**
  Pooled compression was closed negative at scale: leave-one-out
  ≤0.009% charged negative, and N=50–141 charged negative with
  specificity ≤0.01pp and no hierarchy gain. The recorded revisit
  conditions were a passing carrier asset or same-album/full-track
  evidence. H178 may only ever run under a full-track variant of the
  second condition, narrowed to literal shared audio at a documented
  boundary: pools consisting solely of consecutive full tracks from one
  documented gapless/continuous album sequence (licence-verified
  metadata establishing track order and gapless intent), where the end
  of one track and the start of the next share a crossfade/overlap
  region. Same-album prior pools (H158), same-composition pools
  (H162), same-performer pools (H166), same-venue pools (H170),
  same-sample-pack pools (H174), undocumented-order pools, excerpt
  pools, and the frozen held-out-33 excerpt set as a pool are
  explicitly out of scope; if no eligible documented gapless full-track
  sequence exists in licence-verified data, H178 stays NOT RUN /
  undecidable rather than being re-scoped.
- **Mechanism:** For an eligible consecutive pair, the shared boundary
  overlap waveform (frozen maximum overlap length) is transmitted once
  in a pool header; each of the two tracks may then code its boundary
  region by reference to the header waveform (charged offset, length,
  integer gain per track, including off = incumbent) with the remainder
  exact-coded. Derivation of the header waveform must exclude neither
  track's claim to it — it is charged once against the pool total, so
  no track codes itself for free — and the amendment must freeze the
  exact derivation (e.g. the earlier track's tail segment, or a jointly
  quantized overlap) before any coding. Each track keeps a standalone
  fallback: a track is coded standalone whenever its exact size
  including its charged share of the pool header is not smaller.
- **Why it might help:** A gapless crossfade literally contains the same
  audio twice across the boundary — the tail of track N and the head of
  track N+1 overlap sample-for-sample before the fade weights differ.
  That is literal duplication no prior pool isolated: H158 shares
  priors, H174 shares pack assets, neither charges one boundary
  waveform once for two tracks.
- **Exact-bit accounting/charging:** Pool header bytes (overlap
  waveform, boundary table, pool signalling) charged in full exactly
  once against the pool total; per-track reference signalling charged
  per track; per-file fallback signalling charged per track; headline
  saving = sum of standalone exact sizes − (pool header + sum of
  pooled/fallback exact sizes). No per-file double-counting or free
  amortization; the run amendment must freeze, before any coding, how
  the pool total maps onto the 90,411,667 B held-out-33 basis for the
  absolute thresholds below, and may not recompute thresholds as a
  percentage of a different total.
- **Closest prior H / why distinct:** H158 (same-album session priors —
  shared parameters, no shared waveform, no boundary); H162
  (same-composition alternate-take reference — whole-track reference
  between takes, not a consecutive-boundary overlap); H174 (same-pack
  component assets derived jointly — shared source material anywhere in
  the tracks, not the documented consecutive boundary); H156/H173/H177
  (within-file copy — single file, no pool, no cross-track header);
  H134/H149 (pool as carrier for a shipped asset — asset not derived
  from the pooled tracks' boundary). `gapless`/`crossfade`/
  `boundary-overlap`/`adjacent-track` 0 hits in H1–H174.
- **Control:** Identical header size, overlap length cap, derivation,
  accounting, and fallback, with pairs formed from non-consecutive
  tracks of the same albums (destroying boundary adjacency, keeping
  album identity, pool size, and amortization). Matching H178 within
  18,082 B falsifies the boundary-overlap mechanism and re-confirms
  pooled closure.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on the pool total against the 90,411,667 B basis mapping
  frozen in the run amendment (absolute thresholds, never recomputed
  as percentages). Prior: P(advance) ≈ 2% / P(undecided) ≈ 10% /
  P(kill) ≈ 88% — eligible documented gapless sequences may not exist
  in licence-verified data at all, overlaps are short relative to two
  full tracks, and fade-weight differences may destroy sample-identity.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted only
  as stated: eligible consecutive pairs pre-registered from licence-
  verified gapless full-track sequences before any coding; derivation
  and overlap cap selected on validation-side sequences, one guarded
  held-out pool shot; advance requires ≥45,206 B vs standalone
  incumbent sum AND >18,082 B vs non-consecutive-pair control.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer gain multiply
  and subtract of the transmitted header waveform at charged positions;
  bit-identical. Decodability: pool header precedes every track that
  uses it, references touch only header samples and already-decoded
  samples, standalone fallback tracks need no pool data. Decoder
  ≤1 MACs/sample on admitted boundary regions (gain multiply), ~0
  elsewhere; memory = header waveform size (frozen bound in amendment;
  a pool whose header cannot state a bounded size stays NOT RUN).
- **Costs/risks:** Requires documented gapless metadata that licence-
  verified corpora may not carry; boundary alignment search per pair
  (encoder-only, gated); per-track standalone fallback means a pool can
  silently degenerate to standalone coding, which must be reported, not
  hidden; album-order metadata errors would invalidate eligibility.
- **Revisit conditions:** If killed or undecidable for lack of eligible
  sequences, revisit only when licence-verified documented gapless
  full-track sequences exist, or after a passing carrier asset (the
  other recorded pooled revisit condition) changes the pool economics;
  substituting same-album pairs without documented adjacency is H158
  territory, not H178.

## Tracked by name (unchanged this wave)

- **AI:** Mode 3 and h48 union integrated, unchanged; H175 is a new
  preregistration only. Corpus-449 gated, untrained.
- **Pooled:** closed negative at scale; H178 is gated on the explicit
  revisit condition above.
- **Component-decomposition / pattern-library:** H176/H177 extend them
  with mechanisms absent from the H1–H174 registry.
- Standing: held-out 33/33, 90,411,667 B, NOT SOTA; no lane above is
  run, measured, or claimed.

## Verification

`python3 check.py` (stdlib only, light) verifies: 4 lane headings
H175–H178 in order with named-track coverage, threshold arithmetic vs
90,411,667 B (kill 18,082 B / advance 45,206 B), required per-lane
fields including costs/risks and revisit conditions, PREREGISTERED NOT
RUN wording, no-gain-claim wording, title non-duplication vs all 174
prior titles H1–H174 reloaded from the registry/report sources,
appendix verbatim match, successor numbering H179+, duplicate-check
counts (312 files, 34 headings), and keyword absence for the new
mechanisms in prior sources. It runs nothing and measures nothing.

## Appendix — prior titles checked against (H1–H174, verbatim)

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
- H171: Small-AI: tiny trained decoder-derivable candidate-configuration shortlist selector (frozen micro-MLP maps previous-leaf features to a 4-entry shortlist, charged shortlist index or escape to full menu)
- H172: Component-decomposition: per-leaf cubic-spline trend component with charged knot values, detrended remainder exact-coded
- H173: Pattern-library: within-file channel-swapped segment-copy reference (repeated section copied with left/right exchanged, charged source offset, length and integer gain, remainder exact-coded)
- H174: Pooled/library: same-documented-sample-pack asset pool (shared loop/one-shot component assets derived jointly across full tracks using one documented sample pack, charged once, per-file standalone fallback)
