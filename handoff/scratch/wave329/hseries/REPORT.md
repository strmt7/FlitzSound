# Wave329 track (b) — H143–H150 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only, nothing landed, no encode/build/training run, **no compression
gain claimed or measured**. All eight lanes below are PREREGISTERED NOT RUN,
gated behind form-2 / RAM and explicit authorization for a heavy exact run.

## Registry verification (done before writing)

- Prior registry: `wave328/track-b/registry_h1_h138.tsv` (H1–H138) plus
  `wave328/track-b/REPORT.md` preregistering H139–H142. Heading scan of
  `wave310`–`wave328` `*.md`/`*.txt` confirms H142 is the highest
  preregistered H number; repo docs (`FlitzSound/docs/`) carry no H number
  above that (no H-registry in repo docs).
- **Discrepancy noted:** the string `H143` already occurs once, in
  `wave328/track-b/REPORT.md` line 75, only as a successor-lane reference
  ("a successor lane (H143+)") — it is not a preregistered item and has no
  title/mechanism. No H144+ string exists in wave310–wave328 md/txt.
  Therefore this batch legitimately starts at H143, continuing after H142
  as tasked, and H143 below is the first actual H143 preregistration.
- Keyword scan of the H1–H138 registry titles (plus H139–H142 titles):
  `wavelet` 0, `packet` 0, `chord` 0, `pursuit` 0, `percussion` 0,
  `generalized` 0, `sign-run` 0, `run-length` 0 hits. Near neighbours are
  named per lane below and distinguished by mechanism, not restated.
  `check.py` re-verifies sequential numbering and title non-duplication
  against the prior registry.

## Incumbent pin — both bases, ambiguity stated explicitly

- **Basis A (threshold basis, frozen):** held-out 33 total **90,411,667 B**,
  e8 pin `2c671d4`, pre-h48. Thresholds: kill ≤ 18,082 B (floor of 0.02%)
  / advance ≥ 45,206 B (ceil of 0.05%), charged exact saving vs the named
  incumbent. Undecided strictly between.
- **Basis B (current shipped stack):** includes the h48 union integrated
  after that pin (−0.3203% leaf bits, 111/111; whole-file total
  unmeasured). Before any lane below runs, its run amendment must name
  exactly one incumbent: (a) frozen e8 at `2c671d4`, or (b) the
  then-current stack whose exact held-out-33 total is measured first in a
  separately gated heavy run. Thresholds stay absolute (18,082 / 45,206 B),
  never recomputed as % of a new total. No lane may claim a gain against
  an unnamed incumbent.

## Tracked by name (unchanged this wave)

- **AI:** Mode 3 and h48 union integrated, unchanged; no lane below
  retrains or alters them. Corpus-449 remains gated and untrained
  (train-244 / validation-87 / heldout-118; real licence-verified audio
  only, no synthetic training data).
- **Pooled:** closed negative at scale (charged negative, N=50–141,
  specificity ≤0.01pp, no hierarchy gain). Pooled compression is NOT
  revived below; H149 uses a pool only as a carrier for a shared library
  asset, with per-file standalone fallback, exactly the revisit condition
  recorded when pooled was closed.
- **Component-decomposition / pattern-library / small-AI:** active
  preregistered directions; H143–H150 extend them with mechanisms absent
  from the registry.

## Common protocol (applies to H143–H150 verbatim)

Exact-size admission per leaf: variant admitted only if its total coded
size — payload + all signalling + library/dictionary bytes charged in full
to the file (amortization across files only if the format ships the
library, charged once per file regardless; H149's pool accounting is the
single preregistered exception and must also report the per-file-charged
figure) + arithmetic flush/restart cost — is strictly smaller than the
named incumbent's exact size for that leaf; ties keep incumbent. Data:
real licence-verified audio only; any learned component trained/built on
corpus-449 train-244 only, selected on validation-87, one guarded
held-out-33 shot, heldout-118 secondary must be same-sign for advance;
mechanism must beat its matched control by >18,082 B (advance) in addition
to the headline gate. Changing any frozen parameter after seeing held-out
numbers is a successor lane (H151+). Decoder cost stated per lane in
MACs/sample; no per-sample transformer anywhere (binding constraint is
MACs/sample).

## H143 — Component-decomposition: reversible integer wavelet-packet lifting tree per leaf, tree charged, subbands exact-coded

- **Hypothesis:** A per-leaf choice of wavelet-packet decomposition tree
  (which subbands are further split) decorrelates tonal/transient mixtures
  better than any single fixed transform, because different leaves want
  different time/frequency tilings.
- **Method:** Reversible integer 5/3-style lifting on residual blocks,
  frozen max depth 4, frozen candidate tree set (≤64 trees, enumerated
  from train-244 statistics and frozen). Tree index charged ≤6 bits/leaf;
  subband coefficients exact-coded by the incumbent stack in frozen
  subband order. Exact-admitted per leaf; candidate set and lifting
  coefficients frozen before any held-out look.
- **Why new vs registry:** `wavelet`/`packet` 0 hits. Not H68 (fixed Haar
  pair transform), not H104 (fixed Walsh–sequency blocks), not H118
  (fixed 4-point cosine-like lifting), not H141 (polyphase even/odd
  interpolation) — all fixed single transforms; H143's object is the
  charged per-leaf tree choice over a packet decomposition.
- **Control:** same lifting, signalling and coding, tree menu replaced by
  the single full-depth tree replicated across all menu entries
  (menu-matched); if control matches H143, lifting alone explains it.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs named incumbent. Prior: P(advance) ≈ 6% / P(undecided) ≈ 14%
  / P(kill) ≈ 80%. **Modal outcome: kill** (incumbent predictor already
  whitens much of what a packet tree would separate).
- **Data licence / MACs:** candidate trees from train-244 licence-verified
  audio only, frozen; no per-file learning. Decoder: lifting ≤8
  MACs/sample worst case (depth 4, both lifting steps), tree table ≤64
  entries resident. PREREGISTERED NOT RUN.

## H144 — Pattern-library: learned harmonic-stack (chord partial) template library, stack subtracted with charged root, gain and decay

- **Hypothesis:** Sustained pitched content is a stack of harmonics with a
  characteristic relative-amplitude profile; subtracting a learned
  multi-partial template (one root frequency, one gain, one decay)
  removes many correlated partials for a few charged parameters.
- **Method:** Frozen library of ≤32 harmonic-stack profiles (relative
  partial amplitudes/phases for partials 1–16, learned from train-244,
  shipped in-format, charged once per file if used). Per leaf, encoder may
  subtract one template instance: profile index (5 bits), quantized root
  frequency, integer gain and decay class charged; remainder exact-coded
  by incumbent stack. Exact-admitted per leaf; library frozen pre-held-out.
- **Why new vs registry:** `chord` 0 hits. Not H136 (single chirp/glissando
  frequency-trajectory template — one moving partial, not a simultaneous
  harmonic stack), not H24 (harmonic-generation correction lane — a
  predictor correction, no subtracted template), not H65 (damped-sinusoid
  transient atoms), not H127 (pitch-synchronous periodic/aperiodic split —
  decomposition by periodicity, no learned partial profile).
- **Control:** same library size, signalling and subtraction, profiles
  replaced by flat-amplitude harmonic stacks (all partials equal);
  if control matches H144, generic harmonic subtraction explains it, not
  the learned profiles.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B, library bytes
  charged. Prior: P(advance) ≈ 5% / P(undecided) ≈ 13% / P(kill) ≈ 82%.
  **Modal outcome: kill** (phase incoherence across partials and vibrato
  likely leave a large exact remainder).
- **Data licence / MACs:** profiles learned from train-244 licence-verified
  audio only. Decoder: template synthesis ≤16 partials × 1 MAC/sample
  worst case on admitted leaves only, ≤16 MACs/sample; library ≤32
  profiles resident. PREREGISTERED NOT RUN.

## H145 — Small-AI: tiny trained generalized-Gaussian shape-parameter predictor, quantized shape menu exact-admitted per leaf

- **Hypothesis:** Residual tail shape (generalized-Gaussian shape β)
  varies predictably with decoder-derivable leaf statistics; coding under
  the right shape beats a fixed-shape entropy model even at matched scale.
- **Method:** Tiny trained model (frozen architecture ≤2k parameters,
  e.g. 16→32→8 MLP) maps decoder-derivable features (trailing residual
  moments, plane occupancy, predictor gain — frozen feature list) to a
  choice among 8 frozen shape values β ∈ menu; no signalling (decoder
  recomputes the choice), scale handled by incumbent stack. Exact-admitted
  per leaf; model, features and menu frozen before held-out.
- **Why new vs registry:** `generalized` 0 hits. Not H125 (two-scale
  Laplace-mixture *weight* predictor — mixture proportion at fixed Laplace
  shape; H145 varies the shape exponent itself, single component), not
  H51 (per-leaf temperature/logit scaling of bit probabilities), not H133
  (adaptation-rate predictor), not H36 (GARCH variance context — scale,
  not shape).
- **Control:** same model size, features and menu, trained on
  label-shuffled train-244 shape targets (destroys feature→shape mapping,
  keeps menu usage distribution); if control matches H145, menu diversity
  alone explains it.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B. Prior:
  P(advance) ≈ 5% / P(undecided) ≈ 15% / P(kill) ≈ 80%. **Modal outcome:
  kill** (incumbent bitplane mixer implicitly adapts to tail shape).
- **Data licence / MACs:** trained on train-244 licence-verified audio
  only, selected on validation-87. Decoder: one MLP evaluation per leaf,
  amortized ≤0.1 MACs/sample; ≤2k parameters resident.
  PREREGISTERED NOT RUN.

## H146 — Component-decomposition + pattern-library: sparse learned atom dictionary, matching-pursuit subtraction with charged atom indices and gains

- **Hypothesis:** A small learned dictionary of generic residual atoms
  (not restricted to sinusoids) sparsely represents repeated local
  structures; subtracting ≤K atoms per leaf shrinks the exact remainder
  by more than the charged indices/gains.
- **Method:** Frozen dictionary of ≤256 atoms × 64 samples, learned from
  train-244 residuals (frozen learning procedure in run amendment),
  shipped in-format and charged once per file if used. Per leaf, greedy
  matching pursuit selects ≤8 atoms; each selection charged (atom index
  8 bits + position + quantized integer gain), remainder exact-coded by
  incumbent stack. Exact-admitted per leaf; dictionary, K cap and gain
  quantization frozen pre-held-out.
- **Why new vs registry:** `pursuit` 0 hits; `atom` 1 hit = H65. Not H65
  (greedy *damped-sinusoid* transient atoms — parametric sinusoids fitted
  per instance; H146 atoms are learned free waveforms from a shipped
  dictionary, selected by index), not H124 (within-file transient
  templates), not H140 (grammar dictionary over quantized symbols — symbol
  substitution, no waveform subtraction).
- **Control:** same dictionary size, K cap, signalling and pursuit,
  dictionary replaced by random-phase atoms with matched spectra;
  if control matches H146, generic sparse subtraction explains it.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B, dictionary bytes
  charged. Prior: P(advance) ≈ 5% / P(undecided) ≈ 12% / P(kill) ≈ 83%.
  **Modal outcome: kill** (index/position/gain signalling per atom is
  expensive against an already-strong predictor).
- **Data licence / MACs:** dictionary learned from train-244
  licence-verified audio only. Decoder: ≤8 atoms × 64 samples per leaf,
  amortized ≤2 MACs/sample; dictionary 256×64 coefficients resident.
  PREREGISTERED NOT RUN.

## H147 — Pattern-library: cross-file learned percussion one-shot waveform library, instance subtracted with charged index, offset and gain

- **Hypothesis:** Percussion hits recur across recordings as near-identical
  waveforms (same drum machines/samples); a shipped library of learned
  one-shot waveforms can subtract whole hits that no causal predictor
  anticipates.
- **Method:** Frozen library of ≤128 one-shot waveforms (≤4,096 samples
  each, learned/clustered from train-244 only, shipped in-format, charged
  once per file if used). Per occurrence, encoder charges library index,
  sample offset and quantized integer gain (frozen gain grid); remainder
  exact-coded by incumbent stack. Exact-admitted per leaf; library and
  gain grid frozen pre-held-out. No audio from validation/held-out may
  enter the library.
- **Why new vs registry:** `percussion`/`drum` 0 hits. Not H124
  (within-file onset-aligned transient templates — templates mined from
  the same file, charged per file; H147 is a cross-file shipped library),
  not H9 (exact-pattern segment modes), not H146 (short generic atoms,
  many per leaf; H147 is long whole-hit waveforms, sparse occurrences).
- **Control:** same library size, signalling and subtraction, waveforms
  replaced by time-reversed versions of themselves (matched spectrum and
  envelope magnitude, destroyed waveform identity); if control matches
  H147, envelope subtraction explains it, not waveform identity.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B, library bytes
  charged per file. Prior: P(advance) ≈ 4% / P(undecided) ≈ 10% /
  P(kill) ≈ 86%. **Modal outcome: kill** (per-file library charge is
  large; exact waveform recurrence across licence-verified sources may be
  rare). This is the asset H149 carries if it ever advances.
- **Data licence / MACs:** library built from train-244 licence-verified
  audio only; licence of every library waveform traceable to its source
  track. Decoder: one scaled waveform addition per occurrence,
  ≤1 MACs/sample on covered samples, ~0 amortized; library ≤128×4,096
  coefficients resident. PREREGISTERED NOT RUN.

## H148 — Small-AI: tiny trained decoder-derivable warm-start snapshot selector, no signalling

- **Hypothesis:** The right entropy-adaptation warm-start state for a leaf
  is predictable from decoder-derivable context (previous leaf statistics,
  position, predictor state), so a tiny selector can pick the snapshot
  without spending the charged index bits H128 spends.
- **Method:** Frozen snapshot library of 8 adaptation states (as H128,
  learned from train-244, shipped, charged once per file if used) plus a
  tiny trained selector (≤2k parameters) mapping frozen decoder-derivable
  features to a snapshot choice; zero per-leaf signalling. Exact-admitted
  per leaf (admission compares against incumbent, selector choice fixed
  before admission test). Selector, features and snapshots frozen
  pre-held-out.
- **Why new vs registry:** Not H128 (leaf *assigned* to a snapshot by
  3 charged bits — encoder choice, paid per leaf; H148's choice is
  model-predicted and decoder-derivable, unpaid), not H16 (frozen
  population priors — one prior, no per-leaf selection), not H5
  (entropy-state inheritance across segments), not H133 (adaptation-rate
  predictor — rate, not initial state).
- **Control:** same snapshots and selector size, selector trained on
  label-shuffled snapshot targets; if control matches H148, snapshot
  diversity alone explains it. Secondary comparison vs H128's charged
  assignment must be reported if both ever run.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B, snapshot library
  charged. Prior: P(advance) ≈ 5% / P(undecided) ≈ 14% / P(kill) ≈ 81%.
  **Modal outcome: kill** (cold-start cost per leaf is already small;
  selector errors pick wrong snapshots).
- **Data licence / MACs:** snapshots and selector from train-244
  licence-verified audio only, selected on validation-87. Decoder: one
  selector evaluation per leaf, amortized ≤0.1 MACs/sample; 8 snapshots
  resident. PREREGISTERED NOT RUN.

## H149 — Pooled-carrier only: pool as carrier for a shared shipped library asset, fully charged, per-file standalone fallback

- **Hypothesis:** Pooled compression per se is closed negative at scale;
  the only pooled question left open is whether a pool can carry a shared
  library asset (e.g. an H147-class waveform library, or H146 dictionary)
  whose per-file charge kills it standalone, amortizing that one charge
  across the pool while every file remains standalone-decodable via
  fallback.
- **Method:** Pool container holds one shared library asset, charged once
  to the pool total; each file exact-admitted against its standalone
  incumbent encoding (fallback emitted whenever the carrier version is
  not strictly smaller for that file, library share allocated by frozen
  rule in run amendment). Delete-one-file = uncompress pool and
  recompress remainder, per Greg's pooled direction. Both accountings
  reported: pool-charged total AND per-file-charged total; advance
  requires the pool-charged figure to clear the gate AND the
  per-file-charged figure to be reported alongside (no hiding the charge).
  Frozen pool composition (licence-verified tracks only) in run amendment
  before any held-out look; held-out-33 files are never pool members in a
  way that leaks their content into the library (library from train-244
  only, as H147).
- **Why new vs registry:** Not H134 (shared pool-header carrier: one
  context-state snapshot + shared leaf-menu table; H149 carries a
  waveform/atom *library asset* and is explicitly conditioned on that
  asset class), and not a pooled-compression revival — pooled at scale
  (N=50–141) was charged negative and stays closed; carrier-only is the
  recorded revisit condition.
- **Control:** same pool, container and accounting, library asset replaced
  by a same-size random-phase library; if control matches H149, container
  accounting explains it. Also compared against H147 standalone accounting.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving (pool-charged accounting, per-file figure disclosed). Prior:
  P(advance) ≈ 3% / P(undecided) ≈ 9% / P(kill) ≈ 88%. **Modal outcome:
  kill** (pooled evidence to date is uniformly negative; carrier must
  overcome both library charge and container overhead).
- **Data licence / MACs:** pool members and library from real
  licence-verified audio only (train-244 library; evaluation pool frozen
  in amendment). Decoder: as the carried asset (≤1 MACs/sample covered),
  plus container parse; standalone fallback needs no pool.
  PREREGISTERED NOT RUN.

## H150 — Component-decomposition: sign-run plus magnitude-stream split of the residual, both components exact-coded separately

- **Hypothesis:** Residual sign sequences have run structure (oscillation
  period) that a joint sign/magnitude coder underuses; coding sign runs
  (run lengths) as a separate stream from magnitudes exposes that
  structure to a dedicated model.
- **Method:** Per leaf, residual decomposed into (a) sign-run stream:
  alternating run lengths of constant sign (zero handling frozen in run
  amendment), exact-coded with a frozen run-length model; (b) magnitude
  stream: absolute values in original order, exact-coded by incumbent
  stack with sign removed. Both streams plus flush costs charged;
  exact-admitted per leaf. Run model frozen pre-held-out.
- **Why new vs registry:** `sign-run`/`run-length` 0 hits. Not H27
  (zero-run tokens — runs of zero residuals, not sign runs), not H52
  (same-plane bit streak as a context — bitplane streaks, no stream
  split), not H55 (cross-channel sign-pair deferral), not H71 (sign
  concordance context), not H82 (sign-sequence LZ count as context only —
  nothing is separately coded).
- **Control:** same split and coding, sign-run stream replaced by
  run lengths of a sign-shuffled version of the same leaf (matched sign
  count, destroyed run structure); if control matches H150, stream
  separation alone explains it.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B. Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 12% / P(kill) ≈ 84%. **Modal outcome:
  kill** (incumbent sign coding already conditions on local structure;
  extra stream flush costs).
- **Data licence / MACs:** no training, no learned parameters (frozen
  run model from train-244 statistics, licence-verified audio only).
  Decoder: run expansion is table/loop work, ≤1 amortized MACs/sample.
  PREREGISTERED NOT RUN.

## Summary

| ID | Direction | Mechanism | P(advance) | Modal |
|---|---|---|---|---|
| H143 | component-decomposition | wavelet-packet lifting tree per leaf, charged | 6% | kill |
| H144 | pattern-library | harmonic-stack template library subtraction | 5% | kill |
| H145 | small-AI | generalized-Gaussian shape predictor menu | 5% | kill |
| H146 | component + pattern-library | sparse learned atom dictionary, matching pursuit | 5% | kill |
| H147 | pattern-library | cross-file percussion one-shot library | 4% | kill |
| H148 | small-AI | decoder-derivable warm-start snapshot selector | 5% | kill |
| H149 | pooled-carrier only | pool carries shared library asset, standalone fallback | 3% | kill |
| H150 | component-decomposition | sign-run + magnitude stream split | 4% | kill |

All eight PREREGISTERED NOT RUN. No gain claimed. Next step is not running
these: it is naming the incumbent (basis A vs B) and the form-2/RAM gate
clearing before any heavy exact run. Successor numbering continues at
H151.
