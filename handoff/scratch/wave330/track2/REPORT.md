# Wave330 track2 — H151–H154 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only, nothing landed, nothing run or measured, **no compression
gain claimed or measured**. All four lanes are PREREGISTERED NOT RUN, gated
behind form-2 / RAM and explicit authorization for a heavy exact run.

## Duplicate-check method (done before writing)

1. Read the full prior registry `wave328/track-b/registry_h1_h138.tsv`
   (H1–H138 titles), `wave328/track-b/REPORT.md` (H139–H142 headings), and
   `wave329/hseries/REPORT.md` (H143–H150 in full). Highest preregistered
   number is H150; `H151` occurs in wave329 only as successor numbering
   ("a successor lane (H151+)", "continues at H151"), with no title or
   mechanism, so this batch legitimately starts at H151.
2. Keyword scan over the concatenated registry + H139–H150 reports, both
   substring and whole-word (`grep -ciw`): `reverb` 0, `reverberation` 0,
   `comb` 0, `allpass` 0, `schroeder` 0, `givens` 0, `rotation` 0,
   `hum` 0, `mains` 0 (whole-word; substring hits were "remains"),
   `metrical` 0, `chroma` 0, `pitch-class` 0, `segmentation` 0,
   `boundary` 0, `onset` — present only inside H124's
   "onset-aligned repeated-transient template" (template subtraction, not
   boundary placement; distinguished under H154). `beat` whole-word hits
   (2) are the verb in "must beat its matched control", not musical beat.
3. Near neighbours are named per lane and distinguished by mechanism, not
   restated. `check.py` re-verifies sequential numbering, per-lane required
   fields, and title non-duplication against the H1–H138 registry titles
   plus the H139–H150 heading titles extracted from the wave328/wave329
   reports.

## Incumbent pin and thresholds

- **Named incumbent (threshold basis, frozen):** e8 pre-h48, pin `2c671d4`,
  frozen held-out-33 total **90,411,667 B**. Kill ≤ **18,082 B** charged
  exact saving (floor of 0.02% of that total); advance ≥ **45,206 B**
  (ceil of 0.05%); strictly between is undecided. Thresholds are absolute
  bytes and are never recomputed as a percentage of a different total.
- **Ambiguity carried from wave329, stated explicitly:** the current
  shipped stack additionally includes the h48 union (−0.3203% leaf bits,
  111/111, whole-file total unmeasured). Before any lane below runs, its
  run amendment must name exactly one incumbent: (a) frozen e8 at
  `2c671d4` (90,411,667 B), or (b) the then-current stack whose exact
  held-out-33 total is measured first in a separately gated heavy run.
  No lane may claim a gain against an unnamed incumbent.

## Common falsifier protocol (applies to H151–H154 verbatim)

Exact-size admission per leaf (H154: per boundary-delimited segment):
variant admitted only if its total coded size — payload + all signalling
charged below + any library/menu bytes charged in full to the file +
arithmetic flush/restart cost — is strictly smaller than the named
incumbent's exact size for the same audio span; ties keep incumbent.
Data: real licence-verified audio only, no synthetic training data; any
learned/frozen parameter derived from corpus-449 train-244 only, selected
on validation-87, then **one** guarded held-out-33 shot; heldout-118
secondary must be same-sign for advance. The mechanism must also beat its
matched control (per lane) by >18,082 B on held-out-33 in addition to
clearing the headline gate; beating the incumbent but not the control is
a kill of the claimed mechanism. Changing any frozen parameter, menu,
feature list, or threshold after seeing held-out numbers creates a
successor lane (H155+), never a rerun of the same lane. Decoder cost is
stated per lane in MACs/sample; no per-sample transformer anywhere
(binding constraint is MACs/sample). Pooled compression stays closed negative at scale and is not revived by any lane below; no lane below is
a pooled carrier. AI / component-decomposition / pattern-library tracks
are otherwise unchanged; corpus-449 remains gated and untrained.

## H151 — Component-decomposition: recursive feedback comb/allpass reverberation-tail generation from decoded excitation, remainder exact-coded

- **Mechanism:** Per file (parameters) and per leaf (wet-gain class), the
  decoder generates a reverberation tail by running previously decoded
  residual excitation through a frozen Schroeder-style network of parallel
  feedback comb filters followed by series allpass sections, in integer
  fixed point. The generated tail is added to the incumbent prediction;
  only the remainder is entropy-coded by the incumbent stack. Network
  state carries across leaves within a frame and resets at frame start
  (frozen rule), so tails ring across leaf boundaries exactly as room
  reverberation rings across analysis windows.
- **Why it might help:** Recorded music contains literal reverberation —
  a recursive, exponentially decaying, diffuse echo field. A causal FIR
  predictor or sparse tap set must spend many coefficients to approximate
  a long recursive tail; a feedback network generates an arbitrarily long
  tail from a handful of parameters (delay set, feedback gain, wet gain).
  If the incumbent residual still contains structured tail energy, this
  removes it for a few charged bits per leaf.
- **Charged side-information:** Per file, if the lane is used at all:
  delay-set menu index (frozen menu of ≤16 delay sets, 4 bits), quantized
  feedback-gain class (≤4 bits), allpass coefficient class (≤3 bits).
  Per leaf: admission/wet-gain class (≤3 bits, including "off", which
  must be in the menu so non-reverberant leaves pay at most the admission
  signalling already counted in exact-size admission). No library bytes;
  delay sets are frozen constants shipped in-format and charged once per
  file under the common protocol if the format carries them per file.
  All of the above plus flush costs enter the exact-size comparison.
- **Why new vs registry:** `reverb`/`comb`/`allpass`/`schroeder` 0 hits.
  Not H4 (sparse long-lag FIR taps — finite impulse response, transmitted
  tap positions/gains; H151 is recursive IIR generation with state), not
  H30 (pole-zero ARMA predictor lane — a per-leaf predictor structure,
  not a cross-leaf ringing tail generator fed by decoded excitation),
  not H124/H146/H147 (subtracted templates/atoms/one-shots — stored
  waveforms; H151 stores no waveform, it synthesizes the tail), not H32
  (modulated-delay predictor).
- **Control:** Identical network, signalling, state handling and coding,
  with the delay-set menu replaced by random inharmonic delay sets of the
  same sizes and the same gain classes (destroying room-like delay
  structure while keeping recursive-tail energy and cost). If the control
  matches H151 within 18,082 B, generic recursive smearing explains the
  result and the reverberation mechanism is falsified.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (e8 pre-h48, 90,411,667 B, or the
  amendment-named successor incumbent). Prior: P(advance) ≈ 4% /
  P(undecided) ≈ 11% / P(kill) ≈ 85%. **Modal outcome: kill** (the
  incumbent predictor plus long-lag structure may already absorb most
  tail energy, and exact remainder coding punishes phase mismatch in a
  synthesized tail).
- **Exact falsifier protocol:** Common protocol verbatim, plus: delay-set
  menu, gain grids, state-reset rule and fixed-point rounding frozen in
  the run amendment before any held-out look; menu derived from
  train-244 licence-verified audio only; one held-out-33 shot; advance
  requires ≥45,206 B vs incumbent AND >18,082 B vs the random-delay
  control AND same-sign heldout-118. Any retuning after the shot is
  H155+.
- **Decode determinism:** Pure integer fixed point: state in int32,
  coefficients Q15, products accumulated in int64, rounding is
  round-half-to-even on the final shift, saturation to int32 range with
  the saturation rule frozen in the amendment; no floating point anywhere
  in the decoder path, so output is bit-identical across platforms.
  Encoder must simulate the identical integer recursion (verify-by-
  readback already required by the format catches any divergence).
- **Data licence / MACs:** Delay menu from train-244 licence-verified
  audio only; no per-file learning beyond the charged classes. Decoder:
  ≤8 comb sections + ≤4 allpass sections ≈ ≤12 MACs/sample worst case on
  admitted leaves, ~0 on "off" leaves. PREREGISTERED NOT RUN.

## H152 — Entropy context: decoder-derivable pitch-class (chroma) bucket logit offset for sign and low bitplanes, exact-admitted per leaf

- **Mechanism:** The decoder maintains a chroma estimate from already
  decoded audio (frozen Goertzel-style filter bank over the 12 pitch
  classes, integer arithmetic, frozen window and hop). The dominant
  pitch class and its margin over the runner-up form a small bucket
  (≤16 buckets, frozen boundaries) that selects a logit offset applied
  to sign and low-bitplane bit probabilities in the incumbent stack.
  Zero per-leaf signalling: the decoder recomputes the bucket from
  decoded history exactly as the encoder does.
- **Why it might help:** Tonal music is harmonically organised: which
  pitch classes are active constrains the residual's fine structure
  (partial phases, beating, vibrato sidebands) in ways local magnitude
  contexts do not capture. A chroma-conditioned offset is a
  musical-structure context, complementary to the registry's many
  statistical trailing-residual contexts.
- **Charged side-information:** Zero per-leaf bits (decoder-derivable).
  Charged once per file if used: the frozen offset table (≤16 buckets ×
  frozen offset quantization, exact byte count stated in the run
  amendment and charged in full to every file that enables the lane),
  plus the per-leaf exact-admission signalling common to all lanes.
  Filter-bank constants are frozen format constants, not per-file data.
- **Why new vs registry:** `chroma`/`pitch-class` 0 hits. Not H125
  (spectral-flux features feeding a Laplace-mixture weight predictor —
  broadband flux, no pitch-class identity), not H144 (harmonic-stack
  template subtraction — waveform removal, not an entropy context), not
  H136 (chirp trajectory template), and not the H36–H122 trailing-
  residual statistic contexts (all functions of residual samples/bits;
  H152's bucket is a function of decoded signal harmony). Not H142
  (hashed trailing-tuple context — exact sample tuples, no musical
  abstraction).
- **Control:** Identical filter bank, buckets, offset table size and
  coding, with pitch-class labels permuted by a frozen random permutation
  before bucketing (same bucket occupancy distribution, destroyed
  harmonic identity). If the control matches H152 within 18,082 B,
  bucket diversity alone explains the result and the chroma mechanism is
  falsified.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (e8 pre-h48, 90,411,667 B, or the
  amendment-named successor incumbent), offset-table bytes charged.
  Prior: P(advance) ≈ 3% / P(undecided) ≈ 10% / P(kill) ≈ 87%.
  **Modal outcome: kill** (context lanes in this registry have
  consistently faced a strong incumbent mixer; chroma is a coarse,
  slow-varying signal relative to per-sample residual structure).
- **Exact falsifier protocol:** Common protocol verbatim, plus: filter
  bank, window/hop, bucket boundaries and offset table frozen in the run
  amendment before any held-out look; offset table fitted on train-244
  licence-verified audio only, selected on validation-87; one
  held-out-33 shot; advance requires ≥45,206 B vs incumbent AND
  >18,082 B vs the label-permuted control AND same-sign heldout-118.
  Any refit after the shot is H155+.
- **Decode determinism:** Chroma filter bank in integer fixed point
  (Q15 coefficients, int64 accumulation, frozen rounding); bucket
  selection is integer comparison with frozen tie-breaking (lowest pitch
  class wins); logit offset applied through the incumbent stack's
  existing deterministic probability path. No floating point, no
  platform-dependent math library calls; encoder and decoder derive
  identical buckets from identical decoded history, including at frame
  starts (frozen zero-history rule).
- **Data licence / MACs:** Offset table from train-244 licence-verified
  audio only. Decoder: filter bank amortized over the hop ≤2 MACs/sample,
  offset lookup negligible. PREREGISTERED NOT RUN.

## H153 — Component-decomposition: per-file mains-hum harmonic interference subtraction with charged frequency, phase and gains, remainder exact-coded

- **Mechanism:** Per file, the encoder may declare a mains-hum component:
  a fundamental at a charged quantized frequency near 50 Hz or 60 Hz
  (frozen grid), with charged initial phase and charged integer gains for
  a frozen set of harmonics (≤8). The decoder synthesizes the hum
  waveform sample-by-sample in integer fixed point (phase accumulator +
  frozen sine table) and subtracts it before incumbent prediction;
  the remainder is exact-coded by the incumbent stack. A per-leaf
  on/off-plus-gain-scale class (frozen menu) allows hum level to vary
  or vanish across the file.
- **Why it might help:** Mains hum is a real, structured contaminant in
  licence-verified recordings (especially live, archival and
  field recordings): a near-pure periodic interference that a general
  predictor models inefficiently because it is unrelated to the musical
  signal and persists through silence. Removing it with ~tens of charged
  bits per file could shrink residuals exactly where the signal is
  quietest and hum dominates.
- **Charged side-information:** Per file, if used: frequency-grid index
  (≤8 bits), initial phase (≤10 bits), harmonic gain vector (≤8 gains ×
  ≤6 bits = ≤48 bits) — ≤66 bits/file total, charged in full. Per leaf:
  on/off/gain-scale class ≤2 bits, counted in exact-size admission.
  No library bytes. Files without hum pay nothing beyond admission
  signalling, and exact admission rejects the lane wherever it does not
  pay for itself.
- **Why new vs registry:** `hum`/`mains` whole-word 0 hits. Not H136
  (chirp/glissando musical tonal template with moving frequency), not
  H144 (harmonic-stack musical template, root frequency free and
  per-leaf), not H65 (damped-sinusoid transient atoms), not H127
  (pitch-synchronous periodic/aperiodic split). H153 is a per-file,
  fixed-frequency, non-musical interference component with phase
  continuity across the whole file — the phase-coherent long-duration
  structure is the mechanism.
- **Control:** Identical signalling, synthesis and coding, with the
  frequency grid shifted to a frozen non-mains band (e.g. centred at
  75 Hz / 90 Hz, same grid resolution and harmonic count). If the control
  matches H153 within 18,082 B, generic fixed-sinusoid subtraction
  explains the result and the mains-hum mechanism is falsified. The
  control also guards against the lane merely acting as a generic
  tonal-component remover already covered by H136/H144-class ideas.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (e8 pre-h48, 90,411,667 B, or the
  amendment-named successor incumbent). Prior: P(advance) ≈ 2% /
  P(undecided) ≈ 6% / P(kill) ≈ 92%. **Modal outcome: kill** (hum
  prevalence and level in the frozen held-out-33 are unknown and may be
  negligible; this lane is cheap to falsify and honest about its narrow
  applicability — it is preregistered because the mechanism is absent
  from the registry and the falsifier is exact, not because advance is
  likely).
- **Exact falsifier protocol:** Common protocol verbatim, plus:
  frequency grid, harmonic count, gain quantization and phase resolution
  frozen in the run amendment before any held-out look; no parameter
  fitted on validation or held-out audio (encoder search over the frozen
  grid per file is part of the lane and its signalling is charged as
  above); one held-out-33 shot; advance requires ≥45,206 B vs incumbent
  AND >18,082 B vs the shifted-band control AND same-sign heldout-118.
  Widening the grid after the shot is H155+.
- **Decode determinism:** Integer phase accumulator (frozen width,
  e.g. 32-bit) incremented by a frozen integer step per sample; sine
  values from a frozen integer table with frozen interpolation (or
  none); harmonic gains Q15 integer multiplies with frozen rounding.
  No floating point, no libm sine; bit-identical on every platform and
  across seeks that restart at a frame boundary (phase at frame start
  derived from the charged initial phase plus frozen sample-count
  arithmetic, stated in the amendment).
- **Data licence / MACs:** No training data and no learned parameters;
  grid design uses only the physical 50/60 Hz mains standards, not
  corpus audio. Decoder: ≤8 harmonics × 1 MACs/sample on enabled leaves,
  ~0 amortized file-wide. PREREGISTERED NOT RUN.

## H154 — Segmentation: onset-anchored leaf-boundary placement with charged boundary offsets, exact-admitted against the fixed grid

- **Mechanism:** Instead of the incumbent fixed leaf grid, the encoder
  may shift leaf boundaries so that strong onsets (transients) fall at
  leaf starts, where predictor cold-start and entropy-context reset are
  cheapest, rather than mid-leaf where a transient contaminates an
  otherwise stationary leaf's model. Boundary offsets are transmitted
  (charged); each resulting segment is coded by the unmodified incumbent
  stack. The onset detector is encoder-only and frozen; the decoder
  merely parses the charged segment lengths.
- **Why it might help:** Leaf-based codecs pay for non-stationarity inside
  a leaf: one transient forces larger residuals, wider magnitude planes
  and context pollution for the whole leaf. Aligning boundaries to the
  signal's own event structure is information the fixed grid discards;
  if onset placement is right, several leaves per file become more
  homogeneous for a few charged offset bits each.
- **Charged side-information:** Per shifted boundary: offset from the
  fixed grid position, coded with a frozen offset code (exact bit cost
  per boundary stated in the run amendment; design bound ≤8 bits per
  boundary), plus any change in leaf count and its header/flush costs.
  Unshifted files pay only the admission signalling. All boundary bits
  enter the exact-size comparison against the fixed-grid incumbent
  encoding of the identical audio span; admission is per segment-group
  (frozen grouping rule) so a bad shift cannot hide inside a good file
  total.
- **Why new vs registry:** `segmentation`/`boundary` 0 hits; `onset`
  appears only in H124 (onset-aligned transient *template subtraction* —
  waveform removal at onsets, boundaries unchanged). Not H39 (MAP
  changepoint segment-age as an entropy *context* — nothing is
  re-segmented), not H54 (mid-leaf context reset — boundary fixed,
  state reset inside it), and explicitly not the queued G3
  variable-length frame DP (optimal dynamic-programming choice of frame
  lengths; H154 is a frozen onset-detector heuristic with charged
  offsets, a different mechanism with a different falsifier — if G3 ever
  runs, H154 must additionally be compared against it and may not claim
  G3's effect).
- **Control:** Identical offset signalling, segment coding and admission,
  with boundary shifts placed at frozen pseudo-random offsets of the same
  magnitude distribution (matched shift statistics, destroyed onset
  alignment). If the control matches H154 within 18,082 B, variable
  boundaries alone explain the result and the onset-alignment mechanism
  is falsified.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (e8 pre-h48, 90,411,667 B, or the
  amendment-named successor incumbent), boundary bits charged. Prior:
  P(advance) ≈ 5% / P(undecided) ≈ 14% / P(kill) ≈ 81%. **Modal outcome: kill** (incumbent leaves are already short enough that
  transient contamination may be a small fraction of total size, and
  offset signalling plus extra flush costs eat the gain).
- **Exact falsifier protocol:** Common protocol verbatim, plus: onset
  detector, shift bounds, offset code and segment-grouping rule frozen
  in the run amendment before any held-out look; detector parameters, if
  tuned at all, tuned on train-244 licence-verified audio only and
  selected on validation-87; one held-out-33 shot; advance requires
  ≥45,206 B vs incumbent AND >18,082 B vs the random-shift control AND
  same-sign heldout-118. Retuning the detector after the shot is H155+.
- **Decode determinism:** The decoder performs no onset detection and no
  signal analysis: it reads charged segment lengths and decodes each
  segment with the incumbent deterministic stack. Segment lengths are
  exact integers in the bitstream; malformed lengths are rejected by the
  existing frame/CRC validation. Bit-identical output follows from
  incumbent determinism plus exact length parsing — no new arithmetic,
  no floating point.
- **Data licence / MACs:** Detector tuning, if any, on train-244
  licence-verified audio only. Decoder: 0 additional MACs/sample (length
  parsing only); encoder-side detector cost is unbounded by this
  preregistration but must be reported in the run amendment.
  PREREGISTERED NOT RUN.

## Summary

| ID | Direction | Mechanism | P(advance) | Modal |
|---|---|---|---|---|
| H151 | component-decomposition | recursive comb/allpass reverberation-tail generation | 4% | kill |
| H152 | entropy context | decoder-derivable chroma pitch-class bucket offset | 3% | kill |
| H153 | component-decomposition | per-file mains-hum harmonic subtraction | 2% | kill |
| H154 | segmentation | onset-anchored leaf-boundary placement, charged offsets | 5% | kill |

All four PREREGISTERED NOT RUN. No gain claimed. Next step is not running
these: it is naming the incumbent (basis (a) vs (b) above) and the
form-2/RAM gate clearing before any heavy exact run. Successor numbering
continues at H155.
