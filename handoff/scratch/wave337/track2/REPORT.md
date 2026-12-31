# Wave337 track2 — H179–H182 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` read-only at HEAD `feda993`;
no repo file edited, nothing landed, nothing run or measured,
**no compression gain claimed or measured**. All four lanes are
PREREGISTERED NOT RUN, gated behind form-2 / RAM and explicit
authorization for a heavy exact run. Greg's named tracks are covered
explicitly by name, one each: **small AI** (H179),
**component decomposition** (H180), **pattern library** (H181), and
**pooled / pool-revisit** (H182, gated revisit condition below).

Held-out standing (unchanged, context only): frozen held-out 33/33,
total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG, **NOT SOTA**.

## Duplicate-check section (done before writing)

Method, light text work only:

1. **Authoritative prior-title chain (178 titles):**
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138, all 138),
   `wave328/track-b/REPORT.md` (H139–H142),
   `wave329/hseries/REPORT.md` (H143–H150), and
   `wave330`–`wave336/track2/REPORT.md` (H151–H178, 4 each).
   Count: 138 + 4 + 8 + 4×7 = **178**. `check.py` reloads all 178
   titles from these sources, asserts the numbering is exactly
   H1–H178 with no gaps or repeats, and asserts no new H179–H182
   title equals a prior title.
2. **Broad search:** keyword scans over the 178 prior titles
   (case-insensitive, exact counts, re-verified by `check.py`):
   `vibrato` 0, `room-tone` 0, `microphone` 0, `preamp` 0,
   `stochastic` 0, `breath` 0. Closest prior H per lane is named
   under each lane with why it is distinct, including known
   negatives (pooled closure, B12 copy artefact).
3. **Numbering check:** in the prior chain, `H179` occurs only as
   successor numbering ("a successor lane (H179+)") in wave336
   track2, with no title or mechanism; `H180`–`H182` do not occur
   as lanes. This batch legitimately starts at H179; no prior lane
   is renumbered or reused.
4. **H175–H178 topics established (wave336):** H175 predictor
   tap-subset mask selector; H176 state-space trend-plus-cycle;
   H177 reverse-order segment-copy; H178 gapless adjacent-track
   boundary-overlap pool. None of H179–H182 reuses those mechanisms.

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin
  `2c671d4`, frozen held-out-33 total **90,411,667 B**. Kill ≤
  **18,082 B** charged exact saving (floor of 0.02% of that total:
  floor(90,411,667 × 0.0002) = 18,082); advance ≥ **45,206 B**
  (ceil of 0.05%: ceil(90,411,667 × 0.0005) = 45,206); strictly
  between is undecided. Thresholds are absolute bytes, never
  recomputed as a percentage of a different total.
- Ambiguity carried from wave329–336, stated explicitly: the shipped
  stack additionally includes Mode3/h48 integrated (h48 union
  −0.3203% leaf bits, 111/111, whole-file total unmeasured). Before
  any lane runs, its run amendment must name exactly one incumbent:
  (a) frozen e8 at `2c671d4` (90,411,667 B), or (b) the then-current
  stack whose exact held-out-33 total is measured first in a
  separately gated heavy run. No lane may claim a saving against an
  unnamed incumbent.

## Common falsifier protocol (applies to H179–H182 verbatim)

Exact-size admission per leaf (H182: per pool with per-file
fallback): variant admitted only if its total coded size — payload +
all signalling charged below + any model/library/pool bytes charged
in full + arithmetic flush/restart cost — is strictly smaller than
the named incumbent's exact size for the same audio span; ties keep
the incumbent. Data: real licence-verified audio only, no
synthetic-only or synthetic training data; any learned/frozen
parameter derived from frozen corpus-449 train-244 only, selected on
validation-87, then **one** guarded held-out-33 shot; heldout-118
secondary must be same-sign for advance. The mechanism must also beat
its matched control (per lane) by >18,082 B on held-out-33 in
addition to clearing the headline gate; beating the incumbent but
not the control is a kill of the claimed mechanism. Changing any
frozen parameter, menu, feature list, or threshold after seeing
held-out numbers creates a successor lane (H183+), never a rerun.
Decoder cost stated per lane in MACs/sample; no per-sample
transformer anywhere (binding constraint is MACs/sample; speed is
not gating at this phase, but cost is disclosed, not hidden).
Corpus-449 remains gated and untrained (train-244 / validation-87 /
heldout-118).

## H179 — Small-AI: tiny trained decoder-derivable vibrato tracker (frozen micro-MLP maps previous-leaf pitch-trajectory features to next-leaf vibrato rate/depth/phase class, no signalling)

- **Mechanism:** Sustained pitched material (voice, strings) often
  carries quasi-periodic pitch modulation (vibrato) that a fixed
  pitch-delay predictor tracks only with residual cost. A frozen
  micro-MLP (≤12 decoder-derivable features from previous decoded
  leaves — pitch-period trajectory slope/curvature proxies,
  zero-crossing rate, energy, previous vibrato class —
  integer-quantized weights) selects one of ≤16 frozen vibrato
  classes (rate/depth/phase-step triples, frozen in the run
  amendment) for the next leaf with **no signalling**, since encoder
  and decoder compute it from decoded history. The class modulates
  the pitch-delay tap position deterministically across the leaf;
  coefficients and residual are coded exactly as the incumbent codes
  them. Training target, frozen before any held-out contact: on
  train-244, the exact-size-optimal vibrato class per leaf under the
  named incumbent; selected on validation-87 by charged total, then
  frozen. A charged per-leaf admission flag includes vibrato-off
  (= incumbent predictor).
- **Why it might help:** If vibrato phase is predictable one leaf
  ahead, the modulated delay tap follows the true period instead of
  lagging it, cutting residual bits on every sustained pitched leaf
  at zero signalling cost beyond the admission flag.
- **Exact-bit accounting/charging:** Per leaf: admission flag
  charged; coefficients charged at exact coded size; residual
  charged at exact coded size; arithmetic flush charged. Frozen
  model weights and vibrato-class menu charged once per file in
  full if the format carries them per file (exact byte count in the
  amendment), else stated as shipped-format constants with the
  charged-per-file sensitivity also reported. Admission only if
  flag + coefficients + residual is strictly smaller than the
  incumbent's exact size for the same leaf. Class menu, feature
  list, and quantization frozen in the amendment before any
  held-out contact.
- **Closest prior H / why distinct:** H127 (pitch-synchronous
  periodic/aperiodic split — decomposes the residual, does not
  modulate a pitch-delay tap by a learned vibrato class); H136
  (chirp/glissando frequency-trajectory template library — charged
  template subtraction of a monotonic sweep, not decoder-derivable
  periodic modulation with no signalling); H152 (chroma bucket
  logit offset — entropy context only, predictor unchanged);
  H157/H161/H165/H167/H175 (order / scan-order / transform-class /
  leaf-length / tap-subset selectors — different variable, none
  touches pitch modulation). `vibrato` 0 hits in H1–H178 titles.
- **Control:** Identical class menu, admission, accounting, and
  model byte charge, with (a) the single fixed vibrato class most
  frequent as optimal on train-244, and (b) a shuffled-feature
  micro-MLP of identical size trained on permuted targets.
  Matching H179 within 18,082 B falsifies the learned one-leaf-ahead
  vibrato tracking.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis). Prior: P(advance) ≈ 2% / P(undecided) ≈ 8% / P(kill) ≈
  90% — vibrato-bearing leaves are a minority of held-out material
  and the incumbent pitch handling already captures much of the
  period structure. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: train on
  corpus-449 train-244 only, select on validation-87, freeze
  weights/features/menu, then one guarded held-out-33 shot with
  exact-size admission per leaf; advance requires ≥45,206 B vs
  incumbent AND >18,082 B vs both controls, heldout-118 same-sign.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer-quantized
  micro-MLP once per leaf from decoded history only; bit-identical
  at both ends, no class signalling. Decodability: vibrato-off flag
  is exactly incumbent syntax. Decoder cost: one small MLP per leaf
  plus per-sample delay-tap interpolation as incumbent pitch
  handling; exact MACs/sample stated in the amendment (≪1
  MACs/sample for the MLP itself).
- **Costs/risks:** Training-target generation needs exact-size class
  search per train leaf (heavy, gated); pitch-trajectory features
  must be exactly decoder-derivable or the lane is void; class menu
  can overfit train-244 performers' vibrato habits.
- **Revisit conditions:** If killed, revisit only with a materially
  larger frozen class menu justified on validation-87, or after a
  passing pitch-modulation result elsewhere; a mere retrain on more
  data is a successor lane, not a rerun.

## H180 — Component-decomposition: per-leaf seeded stochastic breath/bow-noise component with charged seed and spectral-envelope class, remainder exact-coded

- **Mechanism:** Many leaves contain a stochastic noise component
  (breath, bow hair, room hiss under a note) that prediction cannot
  remove and entropy coding pays for sample by sample. Per leaf,
  the encoder may subtract a deterministically generated noise
  component: a frozen integer PRNG seeded by a charged seed,
  shaped by one of ≤16 frozen spectral-envelope classes (envelope
  classes derived from train-244 real audio only, frozen in the
  amendment) and a charged integer gain; the remainder is
  exact-coded as incumbent residual. The generated component is a
  coding device only — exactness comes from the coded remainder,
  never from the noise matching the original. A charged per-leaf
  admission flag includes noise-off (= incumbent). Seed search
  budget per leaf (number of candidate seeds tried) is frozen in
  the amendment and reported; the charged seed is the only
  per-leaf noise signalling besides envelope class and gain.
- **Why it might help:** If a leaf's noise floor has a stable
  spectral envelope, a shaped seeded component can absorb part of
  its energy so the remainder's distribution tightens, at a cost of
  seed + class + gain bits instead of coding that energy in the
  residual.
- **Exact-bit accounting/charging:** Per leaf: admission flag,
  seed, envelope-class index, and gain all charged at exact coded
  size; remainder charged at exact coded size; arithmetic flush
  charged. Frozen envelope-class table charged once per file in
  full if carried per file, else shipped-format constant with
  charged-per-file sensitivity reported. Admission only if flag +
  seed + class + gain + remainder is strictly smaller than the
  incumbent's exact size for the same leaf. PRNG algorithm, seed
  width, class table, and search budget frozen before any held-out
  contact; no synthetic training data — envelope classes come from
  real train-244 audio only.
- **Closest prior H / why distinct:** H115 (transmitted
  probability-quantization dither seed — perturbs arithmetic-coder
  probabilities, generates no additive audio component); H181 in
  this batch (learned recorded room-tone prototypes — library
  lookup of real texture, not seeded generation; the two are
  matched controls for each other in spirit but separately gated);
  H146 (sparse learned atom dictionary — deterministic atoms,
  matching pursuit); H131 (sparse-outlier plus clipped dense-core
  split — partitions the residual, generates nothing).
  `stochastic` 0 and `breath` 0 hits in H1–H178 titles.
- **Control:** Identical admission, accounting, seed width, and
  search budget, with (a) a single fixed flat envelope class for
  all leaves, and (b) envelope classes permuted across leaves
  (right table, wrong assignment). Matching H180 within 18,082 B
  falsifies the learned-envelope claim (seed search alone capturing
  the saving means it is a search artefact, not decomposition).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis). Prior: P(advance) ≈ 2% / P(undecided) ≈ 8% / P(kill) ≈
  90% — subtracting independent noise usually raises remainder
  entropy unless envelope matching is very good, and seed search
  overfits the leaf it is measured on. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: envelope
  classes derived from corpus-449 train-244 only, selected on
  validation-87, frozen, then one guarded held-out-33 shot with
  exact-size admission per leaf; advance requires ≥45,206 B vs
  incumbent AND >18,082 B vs both controls, heldout-118 same-sign.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer PRNG and
  fixed-point envelope shaping, bit-identical at both ends from the
  charged seed/class/gain. Decodability: noise-off flag is exactly
  incumbent syntax; remainder precedes/follows in frozen syntax.
  Decoder cost: PRNG plus one short shaping filter per sample;
  exact MACs/sample stated in the amendment.
- **Costs/risks:** Seed search is encoder-heavy and its budget must
  be frozen or results are not comparable; apparent gains can be
  pure multiple-comparisons overfitting, hence the permuted-class
  control; envelope classes from train-244 may not transfer.
- **Revisit conditions:** If killed, revisit only if validation-87
  shows envelope-class assignment (not seed search) carrying the
  saving, or after H181 shows recorded-texture subtraction works
  and a seeded variant is the cheaper carrier; otherwise closed.

## H181 — Pattern-library: learned room-tone noise-floor texture library, instance subtracted with charged index, offset and gain, remainder exact-coded

- **Mechanism:** Low-level passages (intros, decays, pauses between
  phrases) are often dominated by a stationary room-tone / noise
  floor whose texture repeats within a recording environment. A
  frozen library of ≤64 room-tone texture prototypes is learned
  from train-244 real audio only (low-RMS segments, extraction rule
  frozen in the amendment); per leaf, the encoder may subtract one
  prototype instance with charged index, offset within the
  prototype, and integer gain, remainder exact-coded. A charged
  per-leaf admission flag includes library-off (= incumbent), and
  a frozen low-RMS eligibility gate (threshold frozen on
  validation-87) restricts offers to leaves where room tone can
  plausibly dominate; ineligible leaves pay nothing.
- **Why it might help:** Stationary texture is exactly what
  prediction and entropy coding handle worst per bit of energy; if
  a recorded prototype matches the leaf's floor, the remainder
  collapses toward the musical signal alone.
- **Exact-bit accounting/charging:** Per leaf: admission flag,
  prototype index, offset, and gain charged at exact coded size;
  remainder charged at exact coded size; arithmetic flush charged.
  The full frozen library is charged once per file in full if
  carried per file (exact byte count in the amendment), else stated
  as a shipped-format constant with the charged-per-file
  sensitivity also reported — the headline number must state which.
  Admission only if flag + index + offset + gain + remainder is
  strictly smaller than the incumbent's exact size for the same
  leaf. Library, extraction rule, and RMS gate frozen before any
  held-out contact.
- **Closest prior H / why distinct:** H147 (cross-file learned
  percussion one-shot library — transient events, not stationary
  floor texture); H124 (within-file onset-aligned repeated-
  transient template subtraction — transients, within-file source);
  H156/H160/H164/H169/H173/H177 (within-file segment-copy family —
  source is the same file's musical section, not a learned
  cross-file floor prototype); H180 in this batch (seeded
  generation vs recorded prototypes). `room-tone` 0 hits in
  H1–H178 titles.
- **Control:** Identical library size, admission, accounting, and
  RMS gate, with (a) prototypes replaced by phase-scrambled
  versions of themselves (same spectrum, destroyed texture), and
  (b) prototype indices permuted across leaves. Matching H181
  within 18,082 B falsifies the recorded-texture claim.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis). Prior: P(advance) ≈ 3% / P(undecided) ≈ 10% / P(kill) ≈
  87% — eligible low-RMS leaves are a small share of held-out
  bytes and cross-recording floor matching is uncertain.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: library
  learned from corpus-449 train-244 only, RMS gate and library
  size selected on validation-87, frozen, then one guarded
  held-out-33 shot with exact-size admission per leaf; advance
  requires ≥45,206 B vs incumbent AND >18,082 B vs both controls,
  heldout-118 same-sign. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Prototype lookup
  plus integer gain, bit-identical at both ends. Decodability:
  library-off flag is exactly incumbent syntax. Decoder cost:
  table read and one multiply-add per sample on admitted leaves
  only; exact MACs/sample stated in the amendment.
- **Costs/risks:** Library bytes can swamp per-leaf savings if
  charged per file — both accountings reported, headline states
  which; prototype extraction can leak musical content if the RMS
  gate is loose; floor texture may be recording-specific and not
  transfer from train-244.
- **Revisit conditions:** If killed, revisit only as a pooled
  carrier asset (H149-style) where library bytes are amortized
  across a documented pool, or if validation-87 shows eligible
  leaves carrying a larger byte share than assumed.

## H182 — Pooled/library: same-documented-microphone-and-preamp colouration parameter pool (shared colouration component parameters estimated jointly across full tracks sharing one documented capture chain, charged once, per-file standalone fallback)

- **Mechanism:** Tracks recorded through the same documented
  microphone + preamp chain share a fixed colouration (frequency
  response / saturation character) imposed before any musical
  content. For a pool of full tracks with documented identical
  capture chain, shared colouration component parameters (a short
  frozen-length FIR colouration filter plus per-pool gain staging,
  exact parameterization frozen in the amendment) are estimated
  jointly across the pool's full tracks, charged once per pool;
  each file codes its remainder after the shared colouration
  component, with per-file standalone fallback (incumbent syntax,
  no pool reference) exact-admitted per file. Pool membership is
  by documented capture chain only, declared before any held-out
  contact; deleting a track from the pool means uncompressing and
  recompressing the remainder of the pool, per Greg's pooled
  direction.
- **Why it might help:** A shared capture-chain colouration is a
  real, physical, repeated component: estimating it jointly across
  full tracks gives a better estimate than any single file can
  afford to signal, and charging it once amortizes its cost.
- **Exact-bit accounting/charging:** Pool parameters charged once
  in full; per file: pool-reference flag or standalone fallback,
  remainder at exact coded size, arithmetic flush charged. The
  pool total (parameters + all files) must beat the sum of named-
  incumbent exact sizes for the same full tracks; per-file fallback
  guarantees no file is worse than incumbent by more than its flag.
  No credit for undocumented or inferred chain sharing. Parameter
  count, estimation procedure, and pool membership frozen before
  any held-out contact; estimation uses the pool's own full tracks
  only (no held-out leakage into other pools).
- **Closest prior H / why distinct:** H158 (same-album session
  pool — shared predictor/residual priors, not a physical
  capture-chain colouration component); H170 (same-venue
  room-response pool — acoustic space, not microphone/preamp
  chain); H166 (same-performer same-instrument physical-model
  pool — source instrument, not capture chain); H174 (same sample
  pack asset pool); H178 (gapless boundary overlap). Known
  negative carried explicitly: pooled archive v1 and N=50–141
  scaling were charged negative (leave-one-out ≤0.009%, specificity
  ≤0.01pp); H182 is admissible only under the revisit condition
  that the shared asset is a documented physical component, fully
  charged, with standalone fallback — not generic pooling.
  `microphone` 0 and `preamp` 0 hits in H1–H178 titles.
- **Control:** Identical pool sizes, parameter count, accounting,
  and fallback, with pools formed from tracks with *different*
  documented capture chains (matched pool-size distribution).
  Matching H182 within 18,082 B falsifies the capture-chain claim
  (generic joint estimation capturing the saving means the
  documented chain adds nothing, consistent with the pooled
  closure).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis), pool totals compared on the same full tracks. Prior:
  P(advance) ≈ 2% / P(undecided) ≈ 8% / P(kill) ≈ 90% — the pooled
  closure is strong evidence and colouration is largely absorbed
  by per-file prediction already. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted
  per pool: parameters estimated jointly on the pool's full tracks
  only, pool membership and parameterization frozen before
  held-out contact, one guarded held-out-33 shot; advance requires
  ≥45,206 B vs incumbent AND >18,082 B vs the mismatched-chain
  control, heldout-118 same-sign. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Shared FIR
  colouration applied with fixed-point arithmetic, bit-identical
  at both ends; standalone fallback is exactly incumbent syntax and
  decodable without the pool. Decoder cost: one short FIR per
  sample on pool-referencing files; exact MACs/sample stated in
  the amendment.
- **Costs/risks:** Documented capture-chain metadata may be too
  sparse in corpus-449 to form pools — if no eligible pool exists
  on validation-87, the lane is unexecutable as preregistered and
  is reported as such, not quietly redefined; pool deletion
  requires recompression of the remainder (disclosed, per Greg's
  pooled direction); estimation must not leak across pools.
- **Revisit conditions:** If killed, generic pooling stays closed;
  revisit only with a passing shared physical-component asset from
  another lane for the pool to carry, or documented same-chain
  full-track evidence at larger pool size.

## Pending Greg decisions — not foreclosed

Nothing here forecloses or prejudges pending Greg decisions:
F7/F1, G3, H13, RAM/host sizing, and pin-mechanics confirmation
all remain Greg's, exactly as recorded. No lane assumes an outcome
of form-2, the RAM gate, or any pin; every lane is gated behind
form-2 / RAM and explicit authorization before any heavy run, and
the incumbent ambiguity above is resolved only in a future run
amendment, not here. No release, tag, or publication is proposed.

## Status

H179–H182 PREREGISTERED NOT RUN. No gain claimed, nothing measured,
nothing landed. Scratch only: this report and `check.py`.
