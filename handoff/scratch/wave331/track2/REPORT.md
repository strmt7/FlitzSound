# Wave331 track2 — H155–H158 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only at HEAD `feda993`; nothing landed, nothing run or measured,
**no compression gain claimed or measured**. All four lanes are
PREREGISTERED NOT RUN, gated behind form-2 / RAM and explicit authorization
for a heavy exact run. Greg's direction is covered by name across the set:
component decomposition (H155), pattern library / repeated sounds (H156),
small trained AI (H157), and pooled/library (H158, with explicit revisit
condition because pooled compression was closed negative at scale).

## Duplicate-check section (done before writing)

Registry sources read: `wave328/track-b/registry_h1_h138.tsv` (H1–H138
titles), `wave328/track-b/REPORT.md` (H139–H142), `wave329/hseries/REPORT.md`
(H143–H150), `wave330/track2/REPORT.md` (H151–H154). Highest preregistered
number is H154; H155 occurs in wave330 only as successor numbering
("a successor lane (H155+)"), with no title/mechanism, so this batch
legitimately starts at H155.

Keyword scan over registry titles + H139–H154 reports (case-insensitive):
`refrain` 0, `copy` 0, `session` 0, `album` 0, `principal` 0,
`orthogonal` 0, `angle` 0, `order-select` 0; `rotation`/`givens` occur only
in wave330's own zero-hit scan line, not as a mechanism; `decorrelat` occurs
only in H26's title (cross-channel coefficient trajectory k(t)) and one
H143 prose mention. Closest prior H per lane is named under each lane with
why it is distinct. `check.py` re-verifies numbering, required fields, and
title non-duplication against the H1–H138 registry titles plus the
H139–H154 heading titles.

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin `2c671d4`,
  frozen held-out-33 total **90,411,667 B**. Kill ≤ **18,082 B** charged
  exact saving (floor of 0.02% of that total); advance ≥ **45,206 B**
  (ceil of 0.05%); strictly between is undecided. Thresholds are absolute
  bytes, never recomputed as a percentage of a different total.
- Ambiguity carried from wave329/330, stated explicitly: the shipped stack
  additionally includes the h48 union (−0.3203% leaf bits, 111/111,
  whole-file total unmeasured). Before any lane runs, its run amendment
  must name exactly one incumbent: (a) frozen e8 at `2c671d4`
  (90,411,667 B), or (b) the then-current stack whose exact held-out-33
  total is measured first in a separately gated heavy run. No lane may
  claim a gain against an unnamed incumbent.

## Common falsifier protocol (applies to H155–H158 verbatim)

Exact-size admission per leaf (H156: per copied segment; H158: per pool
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
held-out numbers creates a successor lane (H159+), never a rerun.
Decoder cost stated per lane in MACs/sample; no per-sample transformer
anywhere (binding constraint is MACs/sample). Corpus-449 remains gated
and untrained (train-244 / validation-87 / heldout-118).

## H155 — Component-decomposition: per-leaf reversible integer pair-rotation (principal/orthogonal components) of the residual, angle class charged, both components exact-coded

- **Mechanism:** Adjacent residual pairs (r[2i], r[2i+1]) in a leaf are
  mapped by a reversible integer lifting rotation (three shear steps,
  frozen rounding) whose angle class (≤16 classes, 4 charged bits/leaf,
  including 0° = incumbent) is chosen by the encoder to align the pair
  cloud's principal axis with one component. The two rotated components
  (principal + orthogonal) are exact-coded by the incumbent bitplane
  stack; decoder applies the inverse lifting exactly.
- **Why it might help:** Adjacent residuals of tonal/oversampled content
  are strongly correlated; a data-aligned rotation concentrates energy
  into the principal component and shrinks the orthogonal component's
  magnitude distribution beyond what a fixed 45° sum/difference achieves.
- **Charged side-information:** 4 bits/leaf angle class (incl. off) +
  admission signalling + flush costs, all inside exact-size admission.
  No library bytes; shear coefficients are frozen format constants.
- **Closest prior H / why distinct:** H68 (integer Haar sum-difference on
  pairs — one fixed 45° transform, no charged angle, no principal-axis
  alignment); H104/H118 (fixed Walsh / cosine-like block transforms);
  H141 (polyphase even/odd split with interpolation kernels — prediction,
  not rotation); H143 (wavelet-packet tree); H26 (cross-channel
  decorrelation trajectory k(t) — stereo coefficient, not within-channel
  residual-pair rotation). `rotation`/`givens`/`principal`/`orthogonal`/
  `angle` have no mechanism hits in H1–H154.
- **Control:** Identical lifting, signalling and coding with angle class
  replaced by a frozen random class per leaf (same class distribution,
  destroyed alignment). Matching H155 within 18,082 B falsifies the
  principal-axis mechanism (generic rotation diversity would explain it).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 5% / P(undecided) ≈ 15% / P(kill) ≈ 80%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus: angle
  grid, shear rounding and pair alignment frozen in the run amendment
  before any held-out look; one held-out-33 shot; advance requires
  ≥45,206 B vs incumbent AND >18,082 B vs random-angle control AND
  same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Pure integer lifting (int32 state, int64
  products, frozen round-half-to-even); bit-identical across platforms.
  Decoder ≈ 1.5 MACs/sample worst case on admitted leaves (3 shears per
  pair), ~0 on off leaves. No learned parameters; no training data.

## H156 — Pattern-library: within-file refrain segment-copy reference (repeated section copied with charged source offset, length and integer gain, remainder exact-coded)

- **Mechanism:** The encoder may declare a segment (frozen length menu,
  e.g. 0.25–4 s) as a copy of an earlier already-decoded segment of the
  same file (repeated chorus/refrain/riff), scaled by a charged integer
  gain class; only the sample-wise remainder (target − gain·source) is
  entropy-coded by the incumbent stack. Source must lie entirely before
  the target (causal, decoder-available); overlapping copies forbidden.
- **Why it might help:** Greg's repeated-sounds direction at musical
  scale: choruses, refrains and looped riffs repeat near-identically for
  seconds. Per-sample predictors and short templates cannot reference a
  section seconds earlier; a segment copy removes the repeated waveform
  for a handful of charged bits plus a small remainder.
- **Charged side-information:** Per copied segment: source offset
  (variable-length code, charged at exact coded size), length class,
  gain class, admission signalling; flush/restart at segment boundaries
  charged. No shipped library bytes (source is the file itself).
- **Closest prior H / why distinct:** H9 (exact-pattern segment modes —
  exact pattern identity, no gain-scaled copy with coded remainder);
  H124 (within-file onset-aligned repeated-transient template — short
  transient, not multi-second section copy); H146/H147 (learned atom /
  percussion one-shot libraries shipped frozen — external stored
  waveforms, not in-file section reference); H140 (grammar dictionary
  over quantized symbols); H56 (causal delay-embedding nearest-neighbour
  per-sample predictor — no segment reference, no length/gain signalling).
  `refrain`/`copy` 0 hits in H1–H154. Note B12 full-track copy evidence
  was a search-asymmetry artefact (−100 B, 1 frame), not a copy win;
  H156 must overcome that prior with exact charged accounting.
- **Control:** Identical signalling, lengths, gains and remainder coding
  with source offset replaced by a frozen random earlier offset of the
  same length class (destroying repetition identity, keeping cost and
  remainder statistics scale). Matching H156 within 18,082 B falsifies
  the repeated-section mechanism.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 6% / P(undecided) ≈ 14% / P(kill) ≈ 80%.
  **Modal outcome: kill** (20 s held-out excerpts may contain few true
  section repeats; full-track evidence would be a successor question,
  not a rerun).
- **Exact falsifier protocol:** Common protocol verbatim, plus: length
  menu, gain grid, offset code and search limits frozen in the run
  amendment; search uses the file's own decoded audio only (no external
  data); one held-out-33 shot; advance requires ≥45,206 B vs incumbent
  AND >18,082 B vs random-offset control AND same-sign heldout-118.
  PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Integer gain multiply + add per copied
  sample, frozen rounding; bit-identical. Decoder ≈ 1 MAC/sample on
  copied segments, ~0 elsewhere; memory = decoded history already held
  for the frame/file (frozen bound stated in amendment).

## H157 — Small-AI: tiny trained decoder-derivable predictor-order selector (frozen micro-MLP maps previous-leaf features to next-leaf LPC order class, no signalling)

- **Mechanism:** A frozen micro-MLP (≤12 decoder-derivable features from
  the previous decoded leaf — energy, zero-crossing rate, residual
  kurtosis proxy, spectral-flux proxy, previous order — integer-quantized
  weights) outputs an LPC/predictor order class (frozen menu of ≤8
  orders) for the next leaf. Encoder and decoder compute the identical
  class from decoded history: zero per-leaf signalling for the choice
  itself; per-leaf exact admission (1 signalling bit, charged) still
  allows fallback to the incumbent order when the selected order codes
  larger.
- **Why it might help:** Optimal predictor order varies with local
  content (tonal vs transient vs noise-like); a learned selector can
  track regime changes one leaf ahead, where a single fixed order is a
  compromise and a charged per-leaf order menu would spend bits the
  decoder-derivable selector saves.
- **Charged side-information:** Zero bits for the order choice; 1
  admission bit/leaf charged; frozen model weights charged once per file
  in full if the format carries them per file (exact byte count in the
  run amendment), else stated as shipped-format constants with the
  charged-per-file sensitivity also reported.
- **Closest prior H / why distinct:** H126 (learned prototype
  predictor-coefficient library, 4 charged bits/leaf — transmitted
  prototype identity, coefficients not order, not decoder-derived);
  H148 (tiny trained warm-start snapshot selector — entropy state, not
  predictor order); H137 (restart-interval selector); H133 (adaptation-
  rate predictor); H125/H129/H145 (mixture-weight / coupling / shape
  predictors — entropy parameters, not predictor structure); H2
  (per-sample mixture-of-experts gating). `order-select` 0 hits.
- **Control:** Two controls, both must be beaten by >18,082 B: (a) best
  single fixed order selected on validation-87 with identical admission
  signalling; (b) identical micro-MLP with feature inputs permuted by a
  frozen permutation (same capacity/cost, destroyed feature meaning).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 12% / P(kill) ≈ 84%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus: feature
  list, architecture (≤12→16→8), quantization and order menu frozen in
  the run amendment; training on corpus-449 train-244 licence-verified
  audio only (labels = exact-coded best order per leaf on train audio;
  no synthetic data), selected on validation-87; one held-out-33 shot;
  advance requires ≥45,206 B vs incumbent AND >18,082 B vs both controls
  AND same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Integer-quantized MLP, frozen rounding,
  evaluated once per leaf: ≤320 MACs/leaf, i.e. ≪0.1 MACs/sample at any
  plausible leaf size; feature extraction ≤1 MAC/sample amortized.
  Bit-identical across platforms (no floating point in decoder path).

## H158 — Pooled/library: same-album session-parameter pool (shared predictor-prior and residual scale/shape priors estimated jointly across full tracks of one album/session, charged once, per-file standalone fallback)

- **Explicit revisit condition (pooled was closed negative at scale):**
  Pooled compression closed charged-negative at N=50–141 with
  specificity ≤0.01pp and no hierarchy gain; the recorded revisit
  conditions were a passing carrier asset or same-album/full-track
  evidence. H158 may only ever run under the second condition: pools
  consisting solely of full tracks from a single album/recording
  session, with documented same-session provenance in licence-verified
  metadata. Mixed-artist pools, excerpt pools, and the frozen held-out-33
  excerpt set as a pool are explicitly out of scope; if no eligible
  same-album full-track pool exists in licence-verified data, H158 stays
  NOT RUN / undecidable rather than being re-scoped.
- **Mechanism:** For an eligible pool, a small shared parameter block —
  predictor-coefficient prior mean, residual scale/shape prior classes,
  and shared leaf-menu prior counts — is estimated jointly from the
  pool's tracks, transmitted once in a pool header, and used to
  initialize/warm-start each track's coding. Each track keeps a
  standalone fallback: a track is coded standalone whenever its exact
  size including its charged share of the pool header is not smaller.
- **Why it might help:** Tracks from one session share room, microphones,
  tuning, mastering chain and instrumentation; session-level priors are
  the one pooled signal the closed-at-scale tests (mixed pools) did not
  isolate, and full tracks amortize the header far better than excerpts.
- **Charged side-information / accounting:** Pool header bytes charged in
  full exactly once against the pool total; per-file fallback signalling
  charged per track; headline saving = sum of standalone exact sizes −
  (pool header + sum of pooled/fallback exact sizes). No per-file
  double-counting or free amortization.
- **Closest prior H / why distinct:** H134 (pooled-carrier: one frozen
  context-state snapshot + shared leaf-menu table — entropy-state
  carrier, any pool); H149 (pool only as carrier for a shared shipped
  library asset); H16 (frozen population priors for cold start — shipped
  population constants, not pool-estimated session parameters); H61
  (leaf-local partial pooling of ICM counts — within-file statistics,
  not cross-track). `session`/`album` 0 hits in H1–H154.
- **Control:** Identical header size, estimation procedure, accounting
  and fallback, with pools formed from mismatched albums/sessions of the
  same track count and total duration (destroying session identity,
  keeping pool size and amortization). Matching H158 within 18,082 B
  falsifies the session mechanism and re-confirms pooled closure.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on the pool total, scaled to the 90,411,667 B held-out-33 basis
  by the frozen rule in the run amendment (absolute thresholds, never
  recomputed as percentages). Prior: P(advance) ≈ 3% /
  P(undecided) ≈ 10% / P(kill) ≈ 87%. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted only
  as stated: eligible pools pre-registered from licence-verified
  same-album full tracks before any coding; parameters estimated from
  train-side pools only, pool construction selected on validation-side
  pools, one guarded held-out pool shot; advance requires ≥45,206 B vs
  standalone incumbent sum AND >18,082 B vs mismatched-pool control.
  PREREGISTERED NOT RUN.
- **Decode determinism / MACs:** Header parameters are quantized integers
  applied through existing deterministic predictor/entropy paths;
  decoder ≈ 0 extra MACs/sample beyond incumbent (prior application is
  per-leaf table initialization). No floating point in decoder path.

## Tracked by name (unchanged this wave)

- **AI:** Mode 3 and h48 union integrated, unchanged; H157 is a new
  preregistered selector lane only, nothing trained. Corpus-449 remains
  gated and untrained.
- **Pooled:** closed negative at scale; H158 is gated on the explicit
  same-album/full-track revisit condition above and revives nothing
  without it.
- **Component-decomposition / pattern-library:** H155/H156 extend them
  with mechanisms absent from the H1–H154 registry.
- No lane run, no gain claimed, nothing landed.
