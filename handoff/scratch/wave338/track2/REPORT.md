# Wave338 track2 — H183–H186 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` read-only at HEAD `feda993`;
no repo file edited, nothing landed, nothing run or measured,
**no compression gain claimed or measured**. All four lanes are
PREREGISTERED NOT RUN, gated behind form-2 / RAM and explicit
authorization for a heavy exact run. Greg's named tracks are covered
explicitly by name, one each: **small AI** (H183),
**component decomposition** (H184), **pattern library** (H185), and
**pooled / pool-revisit** (H186, gated revisit condition below).

Held-out standing (unchanged, context only): frozen held-out 33/33,
total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG, **NOT SOTA**.

## Duplicate-check section (done before writing)

Method, light text work only:

1. **Authoritative prior-title chain (182 titles):**
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138, all 138),
   `wave328/track-b/REPORT.md` (H139–H142),
   `wave329/hseries/REPORT.md` (H143–H150), and
   `wave330`–`wave337/track2/REPORT.md` (H151–H182, 4 each).
   Count: 138 + 4 + 8 + 4×8 = **182**. `check.py` reloads all 182
   titles from these sources, asserts the numbering is exactly
   H1–H182 with no gaps or repeats, and asserts no new H183–H186
   title equals a prior title. This is the exact count checked;
   no broader registry is claimed.
2. **Broad search:** keyword scans over the 182 prior titles
   (case-insensitive, exact counts, re-verified by `check.py`):
   `note-off` 0, `release` 0, `heterodyne` 0, `sideband` 0,
   `pedal` 0, `damper` 0, `tape` 0, `wow` 0, `flutter` 0.
   Closest prior H per lane is named under each lane with why it is
   distinct, including known negatives (pooled closure).
3. **Numbering check:** H182 is the last prior lane (wave337);
   this batch continues at H183. No prior lane is renumbered/reused.
4. **H179–H182 topics established (wave337):** H179 vibrato tracker;
   H180 seeded stochastic breath/bow-noise; H181 room-tone texture
   library; H182 microphone/preamp colouration pool. None of
   H183–H186 reuses those mechanisms.

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin
  `2c671d4`, frozen held-out-33 total **90,411,667 B**. Kill ≤
  **18,082 B** charged exact saving (floor of 0.02% of that total:
  floor(90,411,667 × 0.0002) = 18,082); advance ≥ **45,206 B**
  (ceil of 0.05%: ceil(90,411,667 × 0.0005) = 45,206); strictly
  between is undecided. Thresholds are absolute bytes, never
  recomputed as a percentage of a different total.
- Ambiguity carried from wave329–337, stated explicitly: the shipped
  stack additionally includes Mode3/h48 integrated (h48 union
  −0.3203% leaf bits, 111/111, whole-file total unmeasured). Before
  any lane runs, its run amendment must name exactly one incumbent:
  (a) frozen e8 at `2c671d4` (90,411,667 B), or (b) the then-current
  stack whose exact held-out-33 total is measured first in a
  separately gated heavy run. No lane may claim a saving against an
  unnamed incumbent.

## Common falsifier protocol (applies to H183–H186 verbatim)

Exact-size admission per leaf (H186: per pool with per-file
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
held-out numbers creates a successor lane (H187+), never a rerun.
Decoder cost stated per lane in MACs/sample; no per-sample
transformer anywhere (binding constraint is MACs/sample; speed is
not gating at this phase, but cost is disclosed, not hidden).
Corpus-449 remains gated and untrained (train-244 / validation-87 /
heldout-118).

## H183 — Small-AI: tiny trained decoder-derivable note-off release decay-rate class selector (frozen micro-MLP maps previous-leaf features to next-leaf release class, no signalling)

- **Mechanism:** After a note-off, many instruments (piano, plucked
  strings, voice) decay at a roughly exponential rate that persists
  across several leaves; a fixed predictor either over- or
  under-damps that tail. A frozen micro-MLP (≤12 decoder-derivable
  features from previous decoded leaves — log-energy slope over the
  last leaves, zero-crossing rate, pitch-period proxy, previous
  release class — integer-quantized weights) selects one of ≤16
  frozen release classes (per-sample decay multiplier + damping
  blend toward the incumbent predictor, frozen in the run
  amendment) for the next leaf with **no signalling**, since encoder
  and decoder compute it from decoded history. Training target,
  frozen before any held-out contact: on train-244, the
  exact-size-optimal release class per leaf under the named
  incumbent; selected on validation-87 by charged total, then
  frozen. A charged per-leaf admission flag includes release-off
  (= incumbent predictor).
- **Why it might help:** If the decay rate is predictable one leaf
  ahead from the observed tail slope, the predictor follows the
  true envelope instead of fighting it, cutting residual bits on
  every release-tail leaf at zero signalling beyond the flag.
- **Exact-bit accounting/charging:** Per leaf: admission flag
  charged; coefficients charged at exact coded size; residual
  charged at exact coded size; arithmetic flush charged. Frozen
  model weights and release-class menu charged once per file in
  full if the format carries them per file (exact byte count in the
  amendment), else stated as shipped-format constants with the
  charged-per-file sensitivity also reported. Admission only if
  flag + coefficients + residual is strictly smaller than the
  incumbent's exact size for the same leaf. Class menu, feature
  list, and quantization frozen in the amendment before any
  held-out contact.
- **Closest prior H / why distinct:** H179 (vibrato tracker —
  periodic pitch modulation of sustained notes, not post-note-off
  envelope decay); H132 (gain-envelope shape library — charged
  library shape factoring the residual, not a decoder-derivable
  learned class with no signalling); H157/H161/H165/H167/H175
  (order / scan-order / transform-class / leaf-length / tap-subset
  selectors — different variable, none touches release decay);
  H75 (trailing energy-slope context bucket — entropy context only,
  predictor unchanged). `note-off` 0 and `release` 0 hits in
  H1–H182 titles.
- **Control:** Identical class menu, admission, accounting, and
  model byte charge, with (a) the single fixed release class most
  frequent as optimal on train-244, and (b) a shuffled-feature
  micro-MLP of identical size trained on permuted targets.
  Matching H183 within 18,082 B falsifies the learned one-leaf-ahead
  release tracking.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis). Prior: P(advance) ≈ 2% / P(undecided) ≈ 8% / P(kill) ≈
  90% — release-tail leaves are a minority of held-out bytes and
  the incumbent predictor already captures much of the decay.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: train on
  corpus-449 train-244 only, select on validation-87, freeze
  weights/features/menu, then one guarded held-out-33 shot with
  exact-size admission per leaf; advance requires ≥45,206 B vs
  incumbent AND >18,082 B vs both controls, heldout-118 same-sign.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer-quantized
  micro-MLP once per leaf from decoded history only; bit-identical
  at both ends, no class signalling. Decodability: release-off flag
  is exactly incumbent syntax. Decoder cost: one small MLP per leaf
  plus one multiply per sample for the decay blend; exact
  MACs/sample stated in the amendment (≪1 MACs/sample for the MLP).
- **Costs/risks:** Training-target generation needs exact-size class
  search per train leaf (heavy, gated); features must be exactly
  decoder-derivable or the lane is void; class menu can overfit
  train-244 instruments' release habits; polyphonic material has no
  single release rate.
- **Revisit conditions:** If killed, revisit only with a materially
  larger frozen class menu justified on validation-87, or after a
  passing envelope-decay result elsewhere; a mere retrain on more
  data is a successor lane, not a rerun.

## H184 — Component-decomposition: per-leaf heterodyne sideband decomposition around a charged carrier, in-phase/quadrature baseband components exact-coded separately

- **Mechanism:** A leaf dominated by one strong carrier partial with
  amplitude/frequency modulation (tremolo, vibrato sidebands,
  chorus) concentrates energy in sidebands around that carrier.
  Per leaf, the encoder may charge a carrier frequency class and
  phase, heterodyne (mix down) the leaf by that carrier in exact
  integer arithmetic, and exact-code the resulting in-phase and
  quadrature baseband components separately with the incumbent
  residual machinery; reconstruction mixes back up deterministically.
  A charged per-leaf admission flag includes heterodyne-off
  (= incumbent). Carrier menu, mixing arithmetic, and any
  decimation (none by default — sample count is preserved unless
  the amendment freezes an exact reversible decimation) are frozen
  in the amendment. Exactness comes from the coded baseband pair,
  never from the carrier model matching the original.
- **Why it might help:** After mixing down, a modulated carrier
  becomes a slowly varying baseband pair that prediction and
  entropy coding handle far better than a fast carrier with
  sidebands; the carrier cost is a few charged bits per leaf.
- **Exact-bit accounting/charging:** Per leaf: admission flag,
  carrier class, and phase charged at exact coded size; both
  baseband components charged at exact coded size; arithmetic
  flush charged. No learned parameters and no library bytes; if a
  carrier menu table is carried per file it is charged in full,
  else shipped-format constant with charged sensitivity reported.
  Admission only if flag + carrier + phase + both components is
  strictly smaller than the incumbent's exact size for the same
  leaf. Carrier menu and integer mixing frozen before any
  held-out contact; no synthetic data involved.
- **Closest prior H / why distinct:** H31 (Hilbert quadrature
  cross-channel predictor — quadrature of the other channel as a
  predictor tap, no carrier mix-down or baseband split); H138
  (periodic amplitude-modulation prototype library — periodic
  divisor factorisation, no carrier); H136 (chirp template
  subtraction — subtracts a tonal template, remainder coded, no
  reversible decomposition of the whole leaf); H163 (MDCT-like
  spectral decomposition — fixed transform basis, not a
  signal-chosen carrier); H155 (pair-rotation principal components
  — sample-pair rotation, no frequency translation).
  `heterodyne` 0 and `sideband` 0 hits in H1–H182 titles.
- **Control:** Identical admission, accounting, and carrier menu,
  with (a) carrier fixed at the menu median for all leaves, and
  (b) carrier classes permuted across leaves (right menu, wrong
  assignment). Matching H184 within 18,082 B falsifies the
  signal-chosen-carrier claim.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis). Prior: P(advance) ≈ 3% / P(undecided) ≈ 10% / P(kill) ≈
  87% — single-carrier-dominated leaves are a subset of held-out
  material and coding two baseband streams can cost more than one
  residual unless the baseband is genuinely slow. **Modal outcome:
  kill.**
- **Exact falsifier protocol:** Common protocol verbatim: carrier
  menu selected on validation-87, frozen, then one guarded
  held-out-33 shot with exact-size admission per leaf; advance
  requires ≥45,206 B vs incumbent AND >18,082 B vs both controls,
  heldout-118 same-sign. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer mixing with
  a frozen carrier table, bit-identical at both ends from the
  charged carrier/phase. Decodability: heterodyne-off flag is
  exactly incumbent syntax. Decoder cost: two multiplies per
  sample for mix-up plus incumbent residual decoding; exact
  MACs/sample stated in the amendment.
- **Costs/risks:** Integer mix-down/up must be exactly reversible
  (rounding design is the main engineering risk and must be proven
  bit-exact on validation-87 before any held-out contact);
  broadband/polyphonic leaves gain nothing and must fall back;
  carrier search per leaf is encoder cost, budget frozen.
- **Revisit conditions:** If killed, revisit only if validation-87
  shows carrier-dominated leaves carrying a larger byte share than
  assumed, or with a frozen reversible decimation justified there;
  otherwise closed.

## H185 — Pattern-library: learned piano damper-pedal mechanical-noise library, instance subtracted with charged index, offset and gain, remainder exact-coded

- **Mechanism:** Piano recordings contain repeated mechanical noises
  — damper-pedal thumps, pedal-release whooshes, key-bottoming —
  that are not musical partials and that prediction handles badly.
  A frozen library of ≤64 pedal/damper mechanical-noise prototypes
  is learned from train-244 real audio only (extraction rule —
  e.g. low-pitch-energy transient segments in documented piano
  tracks — frozen in the amendment); per leaf, the encoder may
  subtract one prototype instance with charged index, offset
  within the prototype, and integer gain, remainder exact-coded.
  A charged per-leaf admission flag includes library-off
  (= incumbent), and a frozen eligibility gate (threshold frozen
  on validation-87) restricts offers to leaves where a mechanical
  transient can plausibly dominate the non-tonal energy;
  ineligible leaves pay nothing.
- **Why it might help:** Mechanical noises repeat with similar
  waveform shape across a recording and across pianos; subtracting
  a recorded prototype removes energy the residual coder would
  otherwise pay for sample by sample.
- **Exact-bit accounting/charging:** Per leaf: admission flag,
  prototype index, offset, and gain charged at exact coded size;
  remainder charged at exact coded size; arithmetic flush charged.
  The full frozen library is charged once per file in full if
  carried per file (exact byte count in the amendment), else stated
  as a shipped-format constant with the charged-per-file
  sensitivity also reported — the headline number must state which.
  Admission only if flag + index + offset + gain + remainder is
  strictly smaller than the incumbent's exact size for the same
  leaf. Library, extraction rule, and eligibility gate frozen
  before any held-out contact.
- **Closest prior H / why distinct:** H147 (cross-file learned
  percussion one-shot library — musical percussion events, not
  instrument mechanical noise); H124 (within-file onset-aligned
  repeated-transient template subtraction — within-file source,
  musical transients); H181 (room-tone noise-floor texture library
  — stationary floor, not discrete mechanical transients); H180
  (seeded stochastic noise — generated, not recorded prototypes).
  `pedal` 0 and `damper` 0 hits in H1–H182 titles.
- **Control:** Identical library size, admission, accounting, and
  eligibility gate, with (a) prototypes replaced by phase-scrambled
  versions of themselves (same spectrum, destroyed waveform), and
  (b) prototype indices permuted across leaves. Matching H185
  within 18,082 B falsifies the recorded-prototype claim.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis). Prior: P(advance) ≈ 2% / P(undecided) ≈ 8% / P(kill) ≈
  90% — eligible mechanical-noise leaves are a small share of
  held-out bytes and prototype transfer across pianos/rooms is
  uncertain. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim: library
  learned from corpus-449 train-244 only, eligibility gate and
  library size selected on validation-87, frozen, then one guarded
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
  which; extraction can leak musical content if the gate is loose;
  documented piano material in train-244 may be too sparse — if no
  eligible library can be built, the lane is unexecutable as
  preregistered and reported as such, not quietly redefined.
- **Revisit conditions:** If killed, revisit only as a pooled
  carrier asset (H149-style) where library bytes are amortized
  across a documented pool, or if validation-87 shows eligible
  leaves carrying a larger byte share than assumed.

## H186 — Pooled/library: same-documented-analog-tape-machine wow-and-flutter transport-modulation parameter pool (shared transport modulation parameters estimated jointly across full tracks from one documented tape machine, charged once, per-file standalone fallback)

- **Mechanism:** Tracks transferred from the same documented analog
  tape machine share its transport signature: quasi-periodic
  wow/flutter speed modulation (capstan/motor periodicities) imposed
  on every track from that machine. For a pool of full tracks with
  documented identical tape machine, shared transport-modulation
  parameters (a frozen-length set of modulation rates/depths/phases,
  exact parameterization frozen in the amendment) are estimated
  jointly across the pool's full tracks, charged once per pool;
  each file codes its remainder after compensating the shared
  modulation component, with per-file standalone fallback
  (incumbent syntax, no pool reference) exact-admitted per file.
  Pool membership is by documented tape machine only, declared
  before any held-out contact; deleting a track from the pool
  means uncompressing and recompressing the remainder of the pool,
  per Greg's pooled direction.
- **Why it might help:** A shared transport modulation is a real,
  physical, repeated component: estimating it jointly across full
  tracks gives a better estimate than any single file can afford
  to signal, and charging it once amortizes its cost.
- **Exact-bit accounting/charging:** Pool parameters charged once
  in full; per file: pool-reference flag or standalone fallback,
  remainder at exact coded size, arithmetic flush charged. The
  pool total (parameters + all files) must beat the sum of named-
  incumbent exact sizes for the same full tracks; per-file fallback
  guarantees no file is worse than incumbent by more than its flag.
  No credit for undocumented or inferred machine sharing. Parameter
  count, estimation procedure, and pool membership frozen before
  any held-out contact; estimation uses the pool's own full tracks
  only (no held-out leakage into other pools).
- **Closest prior H / why distinct:** H182 (microphone/preamp
  colouration pool — static capture-chain colouration, not
  time-varying transport speed modulation); H170 (same-venue
  room-response pool — acoustic space); H158 (same-album session
  pool — shared priors); H166 (same-performer same-instrument
  physical-model pool — source instrument); H174 (same sample-pack
  asset pool); H178 (gapless boundary overlap); H32 (triangular-LFO
  modulated-delay predictor — per-leaf predictor, no pool, no
  documented machine). Known negative carried explicitly: pooled
  archive v1 and N=50–141 scaling were charged negative
  (leave-one-out ≤0.009%, specificity ≤0.01pp); H186 is admissible
  only under the revisit condition that the shared asset is a
  documented physical component, fully charged, with standalone
  fallback — not generic pooling. `tape` 0, `wow` 0, and
  `flutter` 0 hits in H1–H182 titles.
- **Control:** Identical pool sizes, parameter count, accounting,
  and fallback, with pools formed from tracks from *different*
  documented tape machines (matched pool-size distribution).
  Matching H186 within 18,082 B falsifies the transport-signature
  claim (generic joint estimation capturing the saving means the
  documented machine adds nothing, consistent with the pooled
  closure).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged
  exact saving on held-out-33 vs the named incumbent (90,411,667 B
  basis), pool totals compared on the same full tracks. Prior:
  P(advance) ≈ 1% / P(undecided) ≈ 7% / P(kill) ≈ 92% — the pooled
  closure is strong evidence, documented tape-machine metadata is
  likely sparse, and wow/flutter depth in modern transfers is
  small. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted
  per pool: parameters estimated jointly on the pool's full tracks
  only, pool membership and parameterization frozen before
  held-out contact, one guarded held-out-33 shot; advance requires
  ≥45,206 B vs incumbent AND >18,082 B vs the mismatched-machine
  control, heldout-118 same-sign. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Shared modulation
  compensation with fixed-point arithmetic, bit-identical at both
  ends; standalone fallback is exactly incumbent syntax and
  decodable without the pool. Decoder cost: modulated-delay
  interpolation per sample on pool-referencing files; exact
  MACs/sample stated in the amendment.
- **Costs/risks:** Documented tape-machine metadata may be too
  sparse in corpus-449 to form pools — if no eligible pool exists
  on validation-87, the lane is unexecutable as preregistered and
  is reported as such, not quietly redefined; pool deletion
  requires recompression of the remainder (disclosed, per Greg's
  pooled direction); estimation must not leak across pools.
- **Revisit conditions:** If killed, generic pooling stays closed;
  revisit only with a passing shared physical-component asset from
  another lane for the pool to carry, or documented same-machine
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

H183–H186 PREREGISTERED NOT RUN. No gain claimed, nothing measured,
nothing landed. Scratch only: this report and `check.py`.
