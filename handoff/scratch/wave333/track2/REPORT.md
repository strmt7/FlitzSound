# Wave333 track2 — H163–H166 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only at HEAD `feda993` (freeze F2; verified by `git rev-parse
--short HEAD` before writing; no repo file edited); nothing landed,
nothing run or measured, **no compression gain claimed or measured**. All
four lanes are PREREGISTERED NOT RUN, gated behind form-2 / RAM and
explicit authorization for a heavy exact run. Greg's named tracks are
covered one each: component decomposition (H163), pattern library /
repeated sounds (H164), small trained AI (H165), and pooled/library
(H166, with explicit revisit condition because pooled compression was
closed negative at scale).

## Duplicate-check section (done before writing)

Method, in two layers, light text work only:

1. **Registry sources read / compared against:**
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138 titles, all 138 read),
   `wave328/track-b/REPORT.md` (H139–H142), `wave329/hseries/REPORT.md`
   (H143–H150), `wave330/track2/REPORT.md` (H151–H154),
   `wave331/track2/REPORT.md` (H155–H158), and
   `wave332/track2/REPORT.md` (H159–H162). Heading extraction over the
   five reports plus the registry establishes the highest preregistered
   number as H162; H163 occurs in wave332 only as successor numbering
   ("a successor lane (H163+)") with no title or mechanism, and
   H164–H166 occur zero times in those sources, so this batch
   legitimately starts at H163 and no prior lane is renumbered or reused.
2. **H159–H162 topics established (wave332, read in full):** H159
   per-leaf piecewise-constant step component with charged change-points;
   H160 within-file pitch-transposed segment-copy reference; H161 tiny
   trained decoder-derivable bitplane scan-order selector; H162
   same-composition alternate-take pool. None of H163–H166 below reuses
   any of those four mechanisms (see per-lane closest-prior notes).
3. **Keyword scan** over the six registry sources above
   (case-insensitive, mechanism keywords for the four new lanes):
   `mdct` 0, `lapped` 0, `overlap-add` 0, `time-stretch` 0,
   `time stretch` 0, `tempo ratio` 0, `wsola` 0, `transform selector` 0,
   `transform-select` 0, `physical-model` 0, `physical model` 0,
   `body resonance` 0, `performer` 0; `granular` 1 (only H22's
   "context-granularity menu", not granular synthesis/stretching);
   `instrument` 2 (only "instrumentation" prose in H158/H162, not an
   instrument-identity pool); `mastering` 2 (prose in H158/H162, not a
   mechanism). Closest prior H per lane is named under each lane with
   why it is distinct, including known negatives (pooled closure, B12
   copy artefact). `check.py` re-verifies numbering, thresholds,
   coverage, required fields, NOT RUN / no-gain wording, and title
   non-duplication against the H159–H162 titles read from the wave332
   report (plus H1–H138 registry titles and H139–H158 heading titles).

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin `2c671d4`,
  frozen held-out-33 total **90,411,667 B**. Kill ≤ **18,082 B** charged
  exact saving (floor of 0.02% of that total); advance ≥ **45,206 B**
  (ceil of 0.05%); strictly between is undecided. Thresholds are absolute
  bytes, never recomputed as a percentage of a different total.
- Ambiguity carried from wave329–332, stated explicitly: the shipped
  stack additionally includes the h48 union (−0.3203% leaf bits, 111/111,
  whole-file total unmeasured). Before any lane runs, its run amendment
  must name exactly one incumbent: (a) frozen e8 at `2c671d4`
  (90,411,667 B), or (b) the then-current stack whose exact held-out-33
  total is measured first in a separately gated heavy run. No lane may
  claim a gain against an unnamed incumbent.

## Common falsifier protocol (applies to H163–H166 verbatim)

Exact-size admission per leaf (H163: per leaf group, boundary/overlap
costs charged to the group; H164: per copied segment; H166: per pool
with per-file fallback): variant admitted only if its total coded size —
payload + all signalling charged below + any library/menu/pool bytes
charged in full + arithmetic flush/restart cost — is strictly smaller
than the named incumbent's exact size for the same audio span; ties keep
the incumbent. Data: real licence-verified audio only, no synthetic-only
or synthetic training data; any learned/frozen parameter derived from
frozen corpus-449 train-244 only, selected on validation-87, then **one**
guarded held-out-33 shot; heldout-118 secondary must be same-sign for
advance. The mechanism must also beat its matched control (per lane) by
>18,082 B on held-out-33 in addition to clearing the headline gate;
beating the incumbent but not the control is a kill of the claimed
mechanism. Changing any frozen parameter, menu, feature list, or
threshold after seeing held-out numbers creates a successor lane
(H167+), never a rerun. Decoder cost stated per lane in MACs/sample; no
per-sample transformer anywhere (binding constraint is MACs/sample;
speed is not gating at this phase, but cost is disclosed, not hidden).
Corpus-449 remains gated and untrained (train-244 / validation-87 /
heldout-118).

## H163 — Component-decomposition: reversible integer lapped MDCT-like spectral decomposition per leaf group, coefficients exact-coded, overlap-add exact reconstruction

- **Mechanism:** Consecutive leaves are grouped (frozen group size) and
  the residual is decomposed by a reversible integer lapped transform: a
  frozen integer lifting factorisation of a windowed MDCT-like transform
  with 50% overlap between adjacent groups, so each group yields one
  spectral component vector per leaf (critically sampled: coefficient
  count equals sample count), exact-coded by the incumbent bitplane
  stack in frozen low-to-high frequency order. The decoder inverse-lifts
  and overlap-adds exactly; an off class per group (incumbent coding, no
  transform) is one charged menu entry. Window, lifting steps and
  rounding are frozen format constants stated in the run amendment; if
  no exact integer lifting factorisation with bounded coefficient growth
  is exhibited and verified bit-exact in the amendment, H163 stays
  NOT RUN / undecidable rather than being approximated.
- **Why it might help:** The incumbent codes a time-domain residual;
  tonal content that survives prediction is concentrated in a few
  spectral components, and lapping removes the block-boundary penalty
  that non-overlapped block transforms pay. Energy compaction into few
  large coefficients plus many near-zero high-frequency coefficients is
  exactly the distribution the bitplane stack codes cheapest — if the
  concentration outweighs the transform's coefficient-growth and
  boundary costs under exact accounting.
- **Charged side-information:** Per group: transform on/off class,
  admission signalling, arithmetic flush/restart at group boundaries,
  and the first/last-group overlap boundary cost, all inside exact-size
  admission. No library bytes; window/lifting constants are frozen
  format constants whose byte size is stated in the amendment.
- **Closest prior H / why distinct:** H104 (reversible integer Walsh–
  sequency transform of 8-residual blocks — non-overlapped, sequency
  basis, no window, no lapping); H118 (reversible integer 4-point
  cosine-like lifting of residual blocks — short non-overlapped blocks,
  no critical-sampled overlap-add); H143 (wavelet-packet lifting tree —
  dyadic time-frequency tree, not a lapped spectral decomposition);
  H68 (Haar sum-difference pairs); H155 (pair-rotation principal/
  orthogonal components — 2-sample rotation, no spectral basis, no
  overlap); H141 (polyphase even/odd split with interpolation kernels —
  prediction split, not a transform decomposition). `mdct`/`lapped`/
  `overlap-add` 0 hits in H1–H162.
- **Control:** Identical group size, signalling, coefficient count,
  coding order and admission, with the lapped window replaced by a
  rectangular (non-overlapped) window of the same transform length
  (same lifting structure class, destroyed lapping/boundary benefit).
  Matching H163 within 18,082 B falsifies the lapping mechanism
  (generic spectral compaction, already covered in spirit by H104/H118,
  would explain it).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 14% / P(kill) ≈ 82%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus: group
  size, window, lifting factorisation, coefficient-growth bound and
  coding order frozen and bit-exactness verified in the run amendment
  before any held-out look; one held-out-33 shot; advance requires
  ≥45,206 B vs incumbent AND >18,082 B vs rectangular-window control
  AND same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Pure integer lifting with frozen
  rounding, int64 intermediate products; bit-identical across platforms.
  Decoder ≈ 8–16 MACs/sample worst case on admitted groups (exact count
  frozen in amendment once the factorisation is fixed), ~0 on off
  groups; memory = one group of overlap state. No learned parameters;
  no training data.

## H164 — Pattern-library: within-file tempo-stretched segment-copy reference (repeated section copied at a charged pitch-preserved tempo ratio, remainder exact-coded)

- **Mechanism:** The encoder may declare a segment (frozen length menu,
  e.g. 0.25–4 s) as a tempo-stretched copy of an earlier already-decoded
  segment of the same file (a repeated section played slower/faster —
  ritardando reprise, tempo-change chorus, double-time riff): the source
  is time-stretched by a charged rational tempo ratio from a frozen menu
  (e.g. 0.75×–1.5× in frozen steps) using a frozen integer granular
  overlap-add stretch kernel that preserves pitch, scaled by a charged
  integer gain class; only the sample-wise remainder (target −
  gain·stretched source) is entropy-coded. Source must lie entirely
  before the target (causal, decoder-available); overlapping copies
  forbidden; tempo ratio 1.0 is excluded (that is H156, not this lane),
  and pitch-changing resampling is excluded (that is H160).
- **Why it might help:** Greg's repeated-sounds direction at musical
  scale, third axis: sections repeat at a different tempo with pitch
  preserved far more often in performed music than sample-identically.
  H156 (identical duration/pitch) and H160 (pitch-transposed, duration
  coupled to pitch by resampling) both fail to reference a
  pitch-preserved tempo change; a stretched copy removes the repeated
  waveform for a handful of charged bits plus a small remainder.
- **Charged side-information:** Per copied segment: source offset
  (variable-length code, charged at exact coded size), length class,
  tempo-ratio class, gain class, admission signalling; flush/restart at
  segment boundaries charged. No shipped library bytes (source is the
  file itself; stretch kernel/grain parameters are frozen format
  constants, their byte size stated in the amendment).
- **Closest prior H / why distinct:** H156 (within-file refrain
  segment-copy at identical tempo and pitch with gain — ratio fixed at
  1.0, no stretching); H160 (pitch-transposed copy by resampling —
  pitch and duration change together, pitch is not preserved); H124
  (onset-aligned repeated-transient template — short transient, no
  tempo ratio); H9 (exact-pattern segment modes — exact identity);
  H56 (causal delay-embedding nearest-neighbour per-sample predictor —
  no segment reference). `time-stretch`/`tempo ratio`/`wsola` 0 hits in
  H1–H162 (`granular` occurs only as H22's context-granularity menu).
  Note B12 full-track copy evidence was a search-asymmetry artefact
  (−100 B, 1 frame), not a copy win; H164 must overcome that prior with
  exact charged accounting.
- **Control:** Identical signalling, lengths, ratios, gains, stretch
  kernel and remainder coding with the tempo ratio replaced by a frozen
  random ratio from the same menu (destroying tempo correspondence,
  keeping cost and stretch artefacts). Matching H164 within 18,082 B
  falsifies the tempo-repetition mechanism.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 12% / P(kill) ≈ 84%.
  **Modal outcome: kill** (20 s held-out excerpts may contain few true
  tempo-changed section repeats; full-track evidence would be a
  successor question, not a rerun).
- **Exact falsifier protocol:** Common protocol verbatim, plus: length
  menu, tempo-ratio menu, grain size/hop, gain grid, offset code and
  search limits frozen in the run amendment; search uses the file's own
  decoded audio only (no external data); one held-out-33 shot; advance
  requires ≥45,206 B vs incumbent AND >18,082 B vs random-ratio control
  AND same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Frozen integer granular overlap-add
  (fixed grain window, frozen rounding) + integer gain multiply/add per
  copied sample; bit-identical. Decoder ≤4 MACs/sample on copied
  segments (window multiply-add amortized, exact count frozen in
  amendment), ~0 elsewhere; memory = decoded history already held for
  the frame/file (frozen bound stated in amendment).

## H165 — Small-AI: tiny trained decoder-derivable transform-class selector (frozen micro-MLP maps previous-leaf features to next-leaf transform class, no signalling)

- **Mechanism:** A frozen micro-MLP (≤12 decoder-derivable features from
  the previous decoded leaf — energy, zero-crossing rate, residual
  kurtosis proxy, lag-1 correlation proxy, previous transform class —
  integer-quantized weights) outputs a transform class (frozen menu of
  ≤6 reversible integer transforms, including identity = incumbent;
  e.g. Haar pairs, Walsh-8, cosine-like-4, pair-rotation grid point —
  the H163 lapped transform is explicitly excluded to keep the lanes
  independent) applied to the next leaf's residual before exact coding.
  Encoder and decoder compute the identical class from decoded history:
  zero per-leaf signalling for the choice itself; per-leaf exact
  admission (1 signalling bit, charged) still allows fallback to
  identity when the selected transform codes larger.
- **Why it might help:** Which fixed transform compacts best depends on
  local regime (tonal vs transient vs noise-like), and that regime
  persists across adjacent leaves; a learned selector tracks it one leaf
  ahead, where any single fixed transform (H68/H104/H118/H155 each alone)
  is a compromise and a charged per-leaf transform menu would spend bits
  the decoder-derivable selector saves.
- **Charged side-information:** Zero bits for the transform choice; 1
  admission bit/leaf charged; frozen model weights charged once per file
  in full if the format carries them per file (exact byte count in the
  run amendment), else stated as shipped-format constants with the
  charged-per-file sensitivity also reported. Transform constants are
  frozen format constants.
- **Closest prior H / why distinct:** H157 (decoder-derivable
  predictor-*order* selector — predictor structure, not residual
  transform); H161 (decoder-derivable bitplane *scan-order* selector —
  entropy scan order, not transform); H148 (warm-start snapshot
  selector — entropy state); H137 (restart-interval selector); H68/
  H104/H118/H155 (each one fixed transform, no selection, no learned
  component); H20 (per-leaf transmitted cascade stage-order permutation
  — charged signalling, cascade stages not transforms). `transform
  selector`/`transform-select` 0 hits in H1–H162.
- **Control:** Two controls, both must be beaten by >18,082 B: (a) best
  single fixed transform class selected on validation-87 with identical
  admission signalling; (b) identical micro-MLP with feature inputs
  permuted by a frozen permutation (same capacity/cost, destroyed
  feature meaning).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 13% / P(kill) ≈ 83%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus: feature
  list, architecture (≤12→16→6), quantization and transform menu frozen
  in the run amendment; training on corpus-449 train-244
  licence-verified audio only (labels = exact-coded best transform class
  per leaf on train audio; no synthetic data), selected on
  validation-87; one held-out-33 shot; advance requires ≥45,206 B vs
  incumbent AND >18,082 B vs both controls AND same-sign heldout-118.
  PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Integer-quantized MLP, frozen rounding,
  evaluated once per leaf: ≤288 MACs/leaf, i.e. ≪0.1 MACs/sample at any
  plausible leaf size; feature extraction ≤1 MAC/sample amortized;
  selected transform itself ≤2 MACs/sample worst case over the frozen
  menu (per-class counts stated in amendment), 0 for identity.
  Bit-identical across platforms (no floating point in decoder path).

## H166 — Pooled/library: same-performer same-instrument physical-model parameter pool (shared body-resonance component parameters estimated jointly across full tracks, charged once, per-file standalone fallback)

- **Explicit revisit condition (pooled was closed negative at scale):**
  Pooled compression closed charged-negative at N=50–141 with
  specificity ≤0.01pp and no hierarchy gain; the recorded revisit
  conditions were a passing carrier asset or same-album/full-track
  evidence. H166 may only ever run under a full-track variant of the
  second condition: pools consisting solely of full tracks by a single
  documented performer on a single documented instrument (same physical
  instrument, not merely same instrument type), with same-performer /
  same-instrument provenance in licence-verified metadata; tracks may
  span different albums/sessions (that spanning is the point — it is
  what H158's same-album pool cannot test). Mixed-performer pools,
  same-album pools (that is H158), same-composition pools (that is
  H162), excerpt pools, and the frozen held-out-33 excerpt set as a pool
  are explicitly out of scope; if no eligible same-performer
  same-instrument full-track pool exists in licence-verified data, H166
  stays NOT RUN / undecidable rather than being re-scoped.
- **Mechanism:** For an eligible pool, a small shared physical-model
  parameter block — quantized body-resonance tap coefficients and delays
  (≤16 taps) defining a causal resonance component
  c[n] = Σ_k a_k · x_decoded[n−d_k] from already-decoded samples — is
  estimated jointly from the pool's tracks and transmitted once in a
  pool header. Each track may subtract gain-scaled c[n] per leaf
  (charged integer gain class per leaf, including off = incumbent) with
  the remainder exact-coded. Each track keeps a standalone fallback: a
  track is coded standalone whenever its exact size including its
  charged share of the pool header is not smaller.
- **Why it might help:** One physical instrument body (piano soundboard,
  guitar body, cello) imposes the same resonance signature on every
  track recorded on it, across sessions and repertoire; jointly
  estimating that signature over full tracks and charging it once is
  the one pooled signal neither mixed-pool tests, H158's session priors,
  nor H162's alternate-take reference isolate.
- **Charged side-information / accounting:** Pool header bytes (tap
  coefficients, delays, pool signalling) charged in full exactly once
  against the pool total; per-leaf gain-class signalling charged per
  leaf; per-file fallback signalling charged per track; headline saving
  = sum of standalone exact sizes − (pool header + sum of
  pooled/fallback exact sizes). No per-file double-counting or free
  amortization.
- **Closest prior H / why distinct:** H158 (same-album session-parameter
  pool — shared predictor/scale/shape *priors* across one album's
  different compositions, no physical-model component, no cross-session
  spanning); H162 (same-composition alternate-take pool — cross-file
  segment reference, no shared parameters); H134 (pooled-carrier
  context-state snapshot + leaf-menu table — entropy-state carrier, any
  pool); H149 (pool only as carrier for a shared shipped library asset);
  H126 (learned prototype predictor-coefficient library shipped frozen —
  population prototypes with charged per-leaf identity, not
  pool-estimated instrument parameters); H4 (sparse long-lag tap
  predictor within one file — taps fitted per file, not shared/charged
  once across a pool). `physical-model`/`body resonance`/`performer`
  0 hits in H1–H162 (`instrument` only as "instrumentation" prose).
- **Control:** Identical header size, tap count, estimation procedure,
  accounting and fallback, with pools formed from mismatched
  performer/instrument combinations of the same track count and total
  duration (destroying instrument identity, keeping pool size and
  amortization). Matching H166 within 18,082 B falsifies the
  same-instrument mechanism and re-confirms pooled closure.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on the pool total, scaled to the 90,411,667 B held-out-33 basis
  by the frozen rule in the run amendment (absolute thresholds, never
  recomputed as percentages). Prior: P(advance) ≈ 3% /
  P(undecided) ≈ 10% / P(kill) ≈ 87%. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted only
  as stated: eligible pools pre-registered from licence-verified
  same-performer same-instrument full tracks before any coding;
  parameter estimation from train-side pools only, pool construction
  selected on validation-side pools, one guarded held-out pool shot;
  advance requires ≥45,206 B vs standalone incumbent sum AND >18,082 B
  vs mismatched-instrument control. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Quantized integer taps applied to
  decoded history with frozen rounding plus integer gain multiply/add;
  bit-identical. Decoder ≤17 MACs/sample worst case on admitted leaves
  (≤16 taps + gain), ~0 on off/standalone leaves; memory = max tap
  delay of decoded history (frozen bound stated in amendment; a pool
  whose taps cannot state a bounded delay stays NOT RUN).

## Tracked by name (unchanged this wave)

- **AI:** Mode 3 and h48 union integrated, unchanged; H165 is a new
  preregistered selector lane only, nothing trained. Corpus-449 remains
  gated and untrained.
- **Pooled:** closed negative at scale; H166 is gated on the explicit
  same-performer same-instrument full-track revisit condition above and
  revives nothing without it.
- **Component-decomposition / pattern-library:** H163/H164 extend them
  with mechanisms absent from the H1–H162 registry.
- No lane run, no gain claimed, nothing landed.

## Verification

`python3 check.py` — ALL PASS, rc=0 (ids H163–H166, thresholds
18,082/45,206 vs 90,411,667 B, four-track coverage, required fields,
NOT RUN / no-gain wording, title non-duplication vs H159–H162 read from
wave332 and vs H1–H158).
