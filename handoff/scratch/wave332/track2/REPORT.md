# Wave332 track2 — H159–H162 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only at HEAD `feda993`; nothing landed, nothing run or measured,
**no compression gain claimed or measured**. All four lanes are
PREREGISTERED NOT RUN, gated behind form-2 / RAM and explicit authorization
for a heavy exact run. Greg's named tracks are covered one each:
component decomposition (H159), pattern library / repeated sounds (H160),
small trained AI (H161), and pooled/library (H162, with explicit revisit
condition because pooled compression was closed negative at scale).

## Duplicate-check section (done before writing)

Method, in two layers:

1. **ID scan over scratch/docs:** `rg -o` over `~/workspace/flitzsound-work`
   restricted to `*.md` / `*.txt`, `--max-filesize 2M`, excluding `.git`,
   `*dump*/`, `corpus/`, and `mlenv/`, matching `\bH(\d+)\b`. Result: every
   ID H1–H158 occurs at least once (H1–H79 and H80–H158 all present);
   H159 occurs exactly once, in `wave331/track2/REPORT.md` line 60 as
   successor numbering ("a successor lane (H159+)") with no title or
   mechanism; H160, H161, and H162 occur zero times. So this batch
   legitimately starts at H159 and no prior lane is renumbered or reused.
2. **Title/mechanism scan:** registry sources read in full:
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138 titles),
   `wave328/track-b/REPORT.md` (H139–H142), `wave329/hseries/REPORT.md`
   (H143–H150), `wave330/track2/REPORT.md` (H151–H154),
   `wave331/track2/REPORT.md` (H155–H158). Keyword scan over those five
   sources (case-insensitive): `piecewise` 0, `step component` 0,
   `change-point` 0, `transpos` 0, `pitch-shift` 0, `resampl` 0,
   `scan-order` 0, `scan order` 0, `alternate take` 0, `same-composition`
   0; `changepoint` 2 (H39's MAP changepoint segment-age *context* lane
   and one wave330 prose mention — a context statistic, not a step
   component); `mastering` 1 (wave331 prose about session priors, not a
   mechanism). Closest prior H per lane is named under each lane with why
   it is distinct. `check.py` re-verifies numbering, thresholds, coverage,
   required fields, and title non-duplication against the H1–H138 registry
   titles plus the H139–H158 heading titles.

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin `2c671d4`,
  frozen held-out-33 total **90,411,667 B**. Kill ≤ **18,082 B** charged
  exact saving (floor of 0.02% of that total); advance ≥ **45,206 B**
  (ceil of 0.05%); strictly between is undecided. Thresholds are absolute
  bytes, never recomputed as a percentage of a different total.
- Ambiguity carried from wave329/330/331, stated explicitly: the shipped
  stack additionally includes the h48 union (−0.3203% leaf bits, 111/111,
  whole-file total unmeasured). Before any lane runs, its run amendment
  must name exactly one incumbent: (a) frozen e8 at `2c671d4`
  (90,411,667 B), or (b) the then-current stack whose exact held-out-33
  total is measured first in a separately gated heavy run. No lane may
  claim a gain against an unnamed incumbent.

## Common falsifier protocol (applies to H159–H162 verbatim)

Exact-size admission per leaf (H160: per copied segment; H162: per pool
with per-file fallback): variant admitted only if its total coded size —
payload + all signalling charged below + any library/menu/pool bytes
charged in full + arithmetic flush/restart cost — is strictly smaller than
the named incumbent's exact size for the same audio span; ties keep the
incumbent. Data: real licence-verified audio only, no synthetic-only or
synthetic training data; any learned/frozen parameter derived from frozen
corpus-449 train-244 only, selected on validation-87, then **one** guarded
held-out-33 shot; heldout-118 secondary must be same-sign for advance. The
mechanism must also beat its matched control (per lane) by >18,082 B on
held-out-33 in addition to clearing the headline gate; beating the
incumbent but not the control is a kill of the claimed mechanism. Changing
any frozen parameter, menu, feature list, or threshold after seeing
held-out numbers creates a successor lane (H163+), never a rerun.
Decoder cost stated per lane in MACs/sample; no per-sample transformer
anywhere (binding constraint is MACs/sample). Corpus-449 remains gated
and untrained (train-244 / validation-87 / heldout-118).

## H159 — Component-decomposition: per-leaf piecewise-constant step component with charged change-points, detrended remainder exact-coded

- **Mechanism:** The leaf residual is decomposed into a piecewise-constant
  step component (≤8 segments per leaf; segment levels and change-point
  offsets chosen by the encoder from frozen menus) plus a remainder
  (residual − step), exact-coded by the incumbent bitplane stack. The
  step component is reconstructed exactly from the charged levels/offsets;
  an all-zero step (off) is one menu entry, i.e. the incumbent.
- **Why it might help:** Sustained notes, pedal tones, and slowly drifting
  predictor bias leave a residual whose local mean jumps between plateaus
  rather than following a smooth curve; removing the plateau level per
  segment centres the remainder and shrinks its magnitude distribution in
  a way a single leaf intercept or a smooth trend cannot.
- **Charged side-information:** Per leaf: segment-count class, each
  change-point offset, each segment level (exact coded size), admission
  signalling, flush costs — all inside exact-size admission. No library
  bytes; menus are frozen format constants.
- **Closest prior H / why distinct:** H135 (quadratic polynomial trend
  component — smooth curve, no plateaus or change-points); H19 (single
  per-leaf intercept — one level, no segmentation); H39 (MAP changepoint
  segment-age *context* statistic for entropy coding — no component is
  subtracted or transmitted); H123/H127/H131 (median harmonic/percussive,
  pitch-synchronous periodic/aperiodic, sparse-outlier splits — none is a
  transmitted piecewise-constant level component); H154 (onset-anchored
  leaf-boundary placement — moves leaf boundaries, subtracts nothing).
  `piecewise`/`step component`/`change-point` 0 mechanism hits in
  H1–H158.
- **Control:** Identical menus, signalling and remainder coding with
  change-point offsets replaced by frozen random offsets of the same
  segment count (levels re-fit at those offsets, same charged size
  class). Matching H159 within 18,082 B falsifies the plateau-alignment
  mechanism (generic level removal would explain it).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 14% / P(kill) ≈ 82%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus: segment
  cap, offset/level menus and level-fitting rule frozen in the run
  amendment before any held-out look; one held-out-33 shot; advance
  requires ≥45,206 B vs incumbent AND >18,082 B vs random-offset control
  AND same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Integer levels added back per segment;
  bit-identical across platforms. Decoder ≈ 0 MACs/sample (one integer
  add per sample on admitted leaves, ~0 on off leaves). No learned
  parameters; no training data.

## H160 — Pattern-library: within-file pitch-transposed segment-copy reference (repeated section copied at a charged transposition ratio, remainder exact-coded)

- **Mechanism:** The encoder may declare a segment (frozen length menu,
  e.g. 0.25–4 s) as a pitch-transposed copy of an earlier already-decoded
  segment of the same file (a riff, bassline, or melodic figure repeated
  at a different pitch): the source is resampled by a charged rational
  transposition ratio from a frozen menu (e.g. semitone steps ±1…±12 as
  frozen integer resampling kernels) and scaled by a charged integer gain
  class; only the sample-wise remainder (target − gain·transposed source)
  is entropy-coded. Source must lie entirely before the target (causal,
  decoder-available); overlapping copies forbidden; ratio 1.0 is excluded
  (that is H156, not this lane).
- **Why it might help:** Greg's repeated-sounds direction at musical
  scale: figures repeat transposed far more often than at identical pitch
  (verse/chorus key changes, sequenced riffs, walking basslines). An
  exact-pitch copy (H156) cannot reference them; a transposed copy
  removes the repeated waveform for a handful of charged bits plus a
  small remainder.
- **Charged side-information:** Per copied segment: source offset
  (variable-length code, charged at exact coded size), length class,
  transposition-ratio class, gain class, admission signalling;
  flush/restart at segment boundaries charged. No shipped library bytes
  (source is the file itself; resampling kernels are frozen format
  constants, their byte size stated in the amendment).
- **Closest prior H / why distinct:** H156 (within-file refrain
  segment-copy at identical pitch with gain — ratio fixed at 1.0, no
  resampling); H124 (onset-aligned repeated-transient template — short
  transient, no transposition); H136 (learned chirp/glissando template
  library — shipped templates, not in-file transposed reference); H144
  (harmonic-stack template library — shipped chord partials); H9
  (exact-pattern segment modes — exact identity). `transpos`/
  `pitch-shift`/`resampl` 0 hits in H1–H158. Note B12 full-track copy
  evidence was a search-asymmetry artefact (−100 B, 1 frame), not a copy
  win; H160 must overcome that prior with exact charged accounting.
- **Control:** Identical signalling, lengths, ratios, gains and remainder
  coding with the transposition ratio replaced by a frozen random ratio
  from the same menu (destroying pitch correspondence, keeping cost and
  resampling artefacts). Matching H160 within 18,082 B falsifies the
  transposed-repetition mechanism.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 5% / P(undecided) ≈ 13% / P(kill) ≈ 82%.
  **Modal outcome: kill** (20 s held-out excerpts may contain few true
  transposed section repeats; full-track evidence would be a successor
  question, not a rerun).
- **Exact falsifier protocol:** Common protocol verbatim, plus: length
  menu, ratio menu/kernels, gain grid, offset code and search limits
  frozen in the run amendment; search uses the file's own decoded audio
  only (no external data); one held-out-33 shot; advance requires
  ≥45,206 B vs incumbent AND >18,082 B vs random-ratio control AND
  same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Frozen integer resampling kernel +
  integer gain multiply/add per copied sample, frozen rounding;
  bit-identical. Decoder ≤8 MACs/sample on copied segments (kernel
  length frozen in amendment), ~0 elsewhere; memory = decoded history
  already held for the frame/file (frozen bound stated in amendment).

## H161 — Small-AI: tiny trained decoder-derivable bitplane scan-order selector (frozen micro-MLP maps previous-leaf features to next-leaf scan class, no signalling)

- **Mechanism:** A frozen micro-MLP (≤12 decoder-derivable features from
  the previous decoded leaf — energy, zero-crossing rate, residual
  kurtosis proxy, significance-density proxy, previous scan class —
  integer-quantized weights) outputs a bitplane scan-order class (frozen
  menu of ≤8 orders, including the incumbent order) for the next leaf.
  Encoder and decoder compute the identical class from decoded history:
  zero per-leaf signalling for the choice itself; per-leaf exact
  admission (1 signalling bit, charged) still allows fallback to the
  incumbent order when the selected order codes larger.
- **Why it might help:** Which scan order compresses best depends on how
  significance clusters in the leaf (tonal ridges vs transient bursts vs
  noise-like spread), and that regime persists across adjacent leaves; a
  learned selector can track it one leaf ahead, where a single fixed
  order is a compromise and a charged per-leaf order menu would spend
  bits the decoder-derivable selector saves.
- **Charged side-information:** Zero bits for the scan-order choice; 1
  admission bit/leaf charged; frozen model weights charged once per file
  in full if the format carries them per file (exact byte count in the
  run amendment), else stated as shipped-format constants with the
  charged-per-file sensitivity also reported.
- **Closest prior H / why distinct:** H92 (mirrored scan — one fixed
  alternative order, no selection); H116 (bit-reversed scan — one fixed
  order); H25 (two-phase significance/refinement scan — fixed scan
  structure); H157 (decoder-derivable predictor-*order* selector —
  predictor structure, not entropy scan order); H148 (warm-start snapshot
  selector — entropy state); H137 (restart-interval selector);
  H130 (charged context-permutation library — transmitted permutation
  identity, contexts not scan order). `scan-order`/`scan order` 0 hits in
  H1–H158.
- **Control:** Two controls, both must be beaten by >18,082 B: (a) best
  single fixed scan order selected on validation-87 with identical
  admission signalling; (b) identical micro-MLP with feature inputs
  permuted by a frozen permutation (same capacity/cost, destroyed feature
  meaning).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 12% / P(kill) ≈ 84%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus: feature
  list, architecture (≤12→16→8), quantization and scan menu frozen in the
  run amendment; training on corpus-449 train-244 licence-verified audio
  only (labels = exact-coded best scan order per leaf on train audio; no
  synthetic data), selected on validation-87; one held-out-33 shot;
  advance requires ≥45,206 B vs incumbent AND >18,082 B vs both controls
  AND same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Integer-quantized MLP, frozen rounding,
  evaluated once per leaf: ≤320 MACs/leaf, i.e. ≪0.1 MACs/sample at any
  plausible leaf size; feature extraction ≤1 MAC/sample amortized;
  scan permutation itself is addressing only. Bit-identical across
  platforms (no floating point in decoder path).

## H162 — Pooled/library: same-composition alternate-take pool (cross-file segment reference between full tracks of one composition, charged once, per-file standalone fallback)

- **Explicit revisit condition (pooled was closed negative at scale):**
  Pooled compression closed charged-negative at N=50–141 with
  specificity ≤0.01pp and no hierarchy gain; the recorded revisit
  conditions were a passing carrier asset or same-album/full-track
  evidence. H162 may only ever run under a full-track variant of the
  second condition: pools consisting solely of full tracks that are
  alternate takes / versions of a single composition, with documented
  same-composition provenance in licence-verified metadata. Mixed pools,
  excerpt pools, same-album-but-different-composition pools (that is
  H158), and the frozen held-out-33 excerpt set as a pool are explicitly
  out of scope; if no eligible same-composition full-track pool exists in
  licence-verified data, H162 stays NOT RUN / undecidable rather than
  being re-scoped.
- **Mechanism:** Within an eligible pool, one track is coded standalone
  as the pool reference; each other track may reference already-decoded
  segments of the reference track (charged source offset, length class,
  integer gain class, remainder exact-coded, as in H156 but cross-file),
  with the reference track's identity and all pool signalling transmitted
  once in a pool header. Each track keeps a standalone fallback: a track
  is coded standalone whenever its exact size including its charged
  share of the pool header is not smaller.
- **Why it might help:** Alternate takes share arrangement, tempo map,
  instrumentation and often near-identical passages; cross-file segment
  reference is the one pooled signal neither mixed-pool tests nor H158's
  session priors isolate, and full tracks amortize the header far better
  than excerpts.
- **Charged side-information / accounting:** Pool header bytes charged in
  full exactly once against the pool total; per-segment reference
  signalling charged per copied segment; per-file fallback signalling
  charged per track; headline saving = sum of standalone exact sizes −
  (pool header + sum of pooled/fallback exact sizes). No per-file
  double-counting or free amortization. The reference track is charged at
  its standalone exact size (no free reference).
- **Closest prior H / why distinct:** H158 (same-album session-parameter
  pool — shared priors across different compositions, no cross-file
  segment reference); H156 (within-file refrain copy — source in the same
  file, no pool, no header); H134 (pooled-carrier context-state snapshot
  + leaf-menu table — entropy-state carrier, any pool); H149 (pool only
  as carrier for a shared shipped library asset); H147 (cross-file
  learned percussion one-shot library — shipped frozen waveforms, not a
  pool member's decoded audio). `alternate take`/`same-composition` 0
  hits in H1–H158.
- **Control:** Identical header size, reference accounting, segment
  signalling and fallback, with pools formed from different compositions
  of the same track count and total duration (destroying composition
  identity, keeping pool size and amortization). Matching H162 within
  18,082 B falsifies the same-composition mechanism and re-confirms
  pooled closure.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on the pool total, scaled to the 90,411,667 B held-out-33 basis
  by the frozen rule in the run amendment (absolute thresholds, never
  recomputed as percentages). Prior: P(advance) ≈ 3% /
  P(undecided) ≈ 10% / P(kill) ≈ 87%. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted only
  as stated: eligible pools pre-registered from licence-verified
  same-composition full tracks before any coding; reference choice and
  segment menus frozen from train-side pools only, selected on
  validation-side pools, one guarded held-out pool shot; advance
  requires ≥45,206 B vs standalone incumbent sum AND >18,082 B vs
  mismatched-composition control. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Integer gain multiply + add per copied
  sample, frozen rounding; bit-identical. Decoder ≈ 1 MAC/sample on
  copied segments, ~0 elsewhere; decoder must hold the reference track's
  decoded audio (memory bound stated in amendment; a pool that cannot
  state a bounded reference window stays NOT RUN).

## Tracked by name (unchanged this wave)

- **AI:** Mode 3 and h48 union integrated, unchanged; H161 is a new
  preregistered selector lane only, nothing trained. Corpus-449 remains
  gated and untrained.
- **Pooled:** closed negative at scale; H162 is gated on the explicit
  same-composition full-track revisit condition above and revives nothing
  without it.
- **Component-decomposition / pattern-library:** H159/H160 extend them
  with mechanisms absent from the H1–H158 registry.
- No lane run, no gain claimed, nothing landed.

## Verification

`python3 check.py` — ALL PASS, rc=0 (ids H159–H162, thresholds
18,082/45,206 vs 90,411,667 B, four-track coverage, required fields,
title non-duplication vs H1–H158).
