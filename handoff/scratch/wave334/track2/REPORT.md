# Wave334 track2 — H167–H170 preregistrations (scratch only, PREREGISTERED NOT RUN)

Repo read-only at HEAD `feda993`; no repo file edited, nothing landed,
nothing run or measured, **no compression gain claimed or measured**.
All four lanes are PREREGISTERED NOT RUN, gated behind form-2 / RAM and
explicit authorization for a heavy exact run. Greg's named tracks are
covered explicitly by name, one each: **small AI** (H167),
**component decomposition** (H168), **pattern library** (H169), and
**pooled / pool-revisit** (H170, gated revisit condition below).

Held-out standing (unchanged, context only): frozen held-out 33/33,
total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG, **NOT SOTA**; Mode3/h48 integrated
(Mode 3 and the h48 union are in the shipped stack; whole-file h48
total unmeasured, see incumbent ambiguity below).

## Duplicate-check section (done before writing)

Method, light text work only:

1. **Sources searched / compared against:**
   `~/workspace/flitzsound-work/wave*/track2/REPORT.md` (grep `H16x`),
   plus the H-index / registry sources those reports chain from:
   `wave328/track-b/registry_h1_h138.tsv` (H1–H138 titles, all 138 read),
   `wave328/track-b/REPORT.md` (H139–H142),
   `wave329/hseries/REPORT.md` (H143–H150),
   `wave330/track2/REPORT.md` (H151–H154),
   `wave331/track2/REPORT.md` (H155–H158),
   `wave332/track2/REPORT.md` (H159–H162), and
   `wave333/track2/REPORT.md` (H163–H166). No other H-index file was
   found besides the wave328 registry. `H16x` hits in track2 reports are
   only H160–H167, with H167 occurring exactly once, in wave333 as
   successor numbering ("a successor lane (H167+)") with no title or
   mechanism; H168, H169, and H170 occur zero times in the sources
   above. So this batch legitimately starts at H167; no prior lane is
   renumbered or reused. All 166 prior titles checked against are
   listed verbatim in the appendix; `check.py` reloads them from the
   sources (138 + 4 + 8 + 4 + 4 + 4 + 4 = 166) and asserts none equals
   a new H167–H170 title.
2. **H163–H166 topics established (wave333, read in full):** H163
   reversible integer lapped MDCT-like spectral decomposition; H164
   within-file tempo-stretched segment-copy; H165 tiny trained
   decoder-derivable transform-class selector; H166 same-performer
   same-instrument physical-model parameter pool. None of H167–H170
   reuses any of those four mechanisms (see per-lane closest-prior
   notes).
3. **Keyword scan** over the seven registry/report sources above
   (case-insensitive): `modulo` 0, `modulus` 0, `wrapped residual` 0,
   `venue` 0, `room impulse` 0, `equalisation`/`equalization` 0,
   `colouration`/`coloration` 0, `leaf-length` 0, `next-leaf length` 0,
   `palindrom` 0; `leaf size` 3 (only "any plausible leaf size" prose
   in H161/H165-class MACs notes, not a length selector); word-boundary
   `FIR` 2 (H151 prose and H4's sparse long-lag FIR predictor — neither
   is a segment-copy colouration filter); `room` 3 (H151 reverberation
   prose, H158 session prose — no venue pool). Closest prior H per lane
   is named under each lane with why it is distinct, including known
   negatives (pooled closure, B12 copy artefact).

## Incumbent pin and thresholds

- Named incumbent (threshold basis, frozen): e8 pre-h48, pin `2c671d4`,
  frozen held-out-33 total **90,411,667 B**. Kill ≤ **18,082 B** charged
  exact saving (floor of 0.02% of that total: floor(90,411,667 ×
  0.0002) = 18,082); advance ≥ **45,206 B** (ceil of 0.05%:
  ceil(90,411,667 × 0.0005) = 45,206); strictly between is undecided.
  Thresholds are absolute bytes, never recomputed as a percentage of a
  different total.
- Ambiguity carried from wave329–333, stated explicitly: the shipped
  stack additionally includes Mode3/h48 integrated (h48 union −0.3203%
  leaf bits, 111/111, whole-file total unmeasured). Before any lane
  runs, its run amendment must name exactly one incumbent: (a) frozen
  e8 at `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately gated heavy
  run. No lane may claim a gain against an unnamed incumbent.

## Common falsifier protocol (applies to H167–H170 verbatim)

Exact-size admission per leaf (H167: per fixed super-span; H169: per
copied segment; H170: per pool with per-file fallback): variant
admitted only if its total coded size — payload + all signalling
charged below + any library/menu/pool bytes charged in full +
arithmetic flush/restart cost — is strictly smaller than the named
incumbent's exact size for the same audio span; ties keep the
incumbent. Data: real licence-verified audio only, no synthetic-only
or synthetic training data; any learned/frozen parameter derived from
frozen corpus-449 train-244 only, selected on validation-87, then
**one** guarded held-out-33 shot; heldout-118 secondary must be
same-sign for advance. The mechanism must also beat its matched
control (per lane) by >18,082 B on held-out-33 in addition to clearing
the headline gate; beating the incumbent but not the control is a kill
of the claimed mechanism. Changing any frozen parameter, menu, feature
list, or threshold after seeing held-out numbers creates a successor
lane (H171+), never a rerun. Decoder cost stated per lane in
MACs/sample; no per-sample transformer anywhere (binding constraint is
MACs/sample; speed is not gating at this phase, but cost is disclosed,
not hidden). Corpus-449 remains gated and untrained (train-244 /
validation-87 / heldout-118).

## H167 — Small-AI: tiny trained decoder-derivable next-leaf length selector (frozen micro-MLP maps previous-leaf features to next leaf-length class, no signalling)

- **Mechanism:** A frozen micro-MLP (≤12 decoder-derivable features
  from the previous decoded leaf — energy, zero-crossing rate, residual
  kurtosis proxy, lag-1 correlation proxy, previous leaf-length class —
  integer-quantized weights) outputs a leaf-length class (frozen menu
  of ≤6 lengths, including the incumbent fixed length) for the next
  leaf. Encoder and decoder compute the identical length from decoded
  history, so the length sequence inside an admitted super-span needs
  zero per-leaf signalling. Admission is per fixed super-span (frozen
  sample count, e.g. 8,192 samples): 1 charged admission bit selects
  selector-partitioned coding of that super-span vs incumbent
  fixed-length coding; lengths are clipped by a frozen rule so the
  partition exactly fills the super-span (final leaf truncated to the
  remainder by the same rule at both ends).
- **Why it might help:** Optimal leaf length trades adaptation speed
  (short leaves track transients/regime changes) against per-leaf
  overhead and entropy-context warm-up (long leaves amortize). That
  trade-off is regime-dependent and regime persists across adjacent
  leaves, so a learned one-leaf-ahead selector can in principle pick
  lengths a single fixed length cannot, without spending the per-leaf
  signalling bits a transmitted length menu would cost.
- **Exact-bit accounting/charging:** Zero bits for each length choice;
  1 admission bit per super-span charged; all per-leaf side-information
  of the chosen partition charged at exact coded size inside the
  super-span total (shorter leaves pay their extra overheads — no free
  adaptation); arithmetic flush/restart at leaf and super-span
  boundaries charged; frozen model weights charged once per file in
  full if the format carries them per file (exact byte count in the run
  amendment), else stated as shipped-format constants with the
  charged-per-file sensitivity also reported. Admission only if the
  charged super-span total is strictly smaller than the incumbent's
  exact size for the same samples.
- **Closest prior H / why distinct:** H154 (onset-anchored leaf-boundary
  placement with charged boundary offsets — transmitted offsets anchored
  to onsets, not a learned decoder-derivable length class, and it pays
  signalling this lane avoids); H137 (restart-interval selector —
  arithmetic-coder restart cadence, not leaf length); H157/H161/H165
  (decoder-derivable selectors for predictor order / bitplane scan
  order / transform class — same selector family, different output
  variable; none changes segmentation); H1 (predictive coding of leaf
  side-information — codes overhead, does not choose lengths).
  `leaf-length`/`next-leaf length` 0 hits in H1–H166. Note the queued
  non-H G3 variable-length frame DP is an encoder-side search, not a
  trained decoder-derivable selector; if G3 ever lands first, H167's
  run amendment must restate the incumbent and why a no-signalling
  selector is still a distinct question, or H167 stays NOT RUN.
- **Control:** Two controls, both must be beaten by >18,082 B: (a) best
  single fixed leaf length selected on validation-87 with identical
  super-span admission signalling; (b) identical micro-MLP with feature
  inputs permuted by a frozen permutation (same capacity, menu, and
  cost, destroyed feature meaning).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 14% / P(kill) ≈ 82%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus:
  feature list, architecture (≤12→16→6), quantization, length menu,
  super-span size, and clipping rule frozen in the run amendment;
  training on corpus-449 train-244 licence-verified audio only (labels
  = exact-coded best next-leaf length class per position on train
  audio under the frozen sequential rule; no synthetic data), selected
  on validation-87; one held-out-33 shot; advance requires ≥45,206 B
  vs incumbent AND >18,082 B vs both controls AND same-sign
  heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Integer-quantized MLP,
  frozen rounding, evaluated once per leaf: ≤288 MACs/leaf, i.e.
  ≪0.1 MACs/sample at any plausible leaf size; feature extraction
  ≤1 MAC/sample amortized. Decodability: the decoder derives each next
  length from already-decoded samples only, the super-span admission
  bit precedes the span it governs, and the clipping rule bounds every
  length, so parsing never depends on undecoded data. Bit-identical
  across platforms (no floating point in the decoder path).

## H168 — Component-decomposition: per-leaf modulo-M wrapped-residual decomposition (charged modulus class, quotient and centred wrapped components exact-coded separately)

- **Mechanism:** For an admitted leaf, the encoder picks a modulus M
  from a frozen menu of odd, non-power-of-two values (e.g. 3, 5, 7, 9,
  15, 17, 31) and decomposes each residual sample exactly as
  r = M·q + w, where w is the centred wrapped component in
  [−(M−1)/2, +(M−1)/2] and q is the integer quotient component. The q
  stream and the w stream are exact-coded separately by the incumbent
  bitplane stack (frozen stream order); the decoder reconstructs
  r = M·q + w exactly. An off class (incumbent coding, no
  decomposition) is one charged menu entry. Power-of-two moduli are
  excluded by construction: they would merely re-split low/high bits,
  which the bitplane stack already does.
- **Why it might help:** Residuals from gain-staged, dithered,
  sample-rate-converted, or otherwise requantized sources can carry
  periodic structure at a non-power-of-two step: values cluster near
  multiples of M, making q small/sparse and w concentrated near 0 in a
  way a magnitude-only code cannot exploit. If that periodicity is
  real in licence-verified audio, the two-component split codes
  cheaper than the joint residual under exact accounting.
- **Exact-bit accounting/charging:** Per leaf: modulus-class signalling
  (including off), admission signalling, exact coded size of both q
  and w streams, and arithmetic flush/restart for the second stream,
  all inside exact-size admission vs the incumbent leaf size. No
  library bytes; the modulus menu is a frozen format constant whose
  byte size is stated in the amendment. No sample is coded twice and
  no component is dropped: q and w together determine r exactly, and
  both payloads are charged in full.
- **Closest prior H / why distinct:** H139 (per-leaf GCD factorisation
  — a single common divisor factored out of all magnitudes, quotient
  coded; no per-sample wrapped remainder, no modulus menu); H150
  (sign-run plus magnitude-stream split — sign/magnitude, no modular
  arithmetic); H62-class low-plane bypass (bit-plane split, i.e. the
  power-of-two case explicitly excluded here); H141 (polyphase even/odd
  split — sample-position split, not value decomposition).
  `modulo`/`modulus`/`wrapped residual` 0 hits in H1–H166.
- **Control:** Identical menu size, signalling, stream structure, and
  admission, with the modulus class replaced by a frozen random class
  from the same menu per leaf (same charged size class, destroyed
  periodicity alignment). Matching H168 within 18,082 B falsifies the
  periodicity mechanism (a generic two-stream split would explain it).
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 3% / P(undecided) ≈ 12% / P(kill) ≈ 85%.
  **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, plus:
  modulus menu, centred-range convention, stream order, and q/w coding
  contexts frozen in the run amendment before any held-out look; one
  held-out-33 shot; advance requires ≥45,206 B vs incumbent AND
  >18,082 B vs random-modulus control AND same-sign heldout-118.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Pure integer
  multiply-add reconstruction r = M·q + w with M from the charged
  class; exact for every integer r, no rounding anywhere in the
  decoder. Decoder = 1 MACs/sample worst case on admitted leaves
  (one multiply-add), ~0 on off leaves; memory = O(1) beyond the leaf
  buffer. Bit-identical across platforms. No learned parameters; no
  training data.

## H169 — Pattern-library: within-file FIR-colouration segment-copy reference (repeated section copied through a charged short FIR equalisation filter, remainder exact-coded)

- **Mechanism:** The encoder may declare a segment (frozen length menu,
  e.g. 0.25–4 s) as a colouration-filtered copy of an earlier
  already-decoded segment of the same file (a repeated section
  produced with different equalisation — filtered intro then full-band
  chorus, telephone-band verse, muffled reprise): the source is
  convolved with a charged short FIR filter (≤8 quantized integer taps,
  frozen tap quantization and rounding; overall gain is absorbed in
  the taps) and only the sample-wise remainder (target − FIR(source))
  is entropy-coded. Source must lie entirely before the target (causal,
  decoder-available); overlapping copies forbidden; the identity filter
  (single unit tap) is excluded (that is H156, not this lane), as are
  pitch transposition (H160) and tempo stretching (H164).
- **Why it might help:** Greg's repeated-sounds direction at musical
  scale, fourth axis: sections repeat with changed spectral colour far
  more often than sample-identically, and a short FIR captures a
  smooth EQ difference in ≤8 charged coefficients where an
  identical-pitch/tempo copy leaves the whole EQ difference in the
  remainder. A handful of charged tap bits plus a small remainder
  could remove a repeated waveform the incumbent must code in full.
- **Exact-bit accounting/charging:** Per copied segment: source offset
  (variable-length code, charged at exact coded size), length class,
  tap count class, each tap coefficient at its exact coded size,
  admission signalling; flush/restart at segment boundaries charged;
  remainder payload charged in full. No shipped library bytes (source
  is the file itself; tap quantization/rounding are frozen format
  constants, their byte size stated in the amendment). Admission only
  if the charged segment total is strictly smaller than the incumbent's
  exact size for the same span.
- **Closest prior H / why distinct:** H156 (within-file refrain
  segment-copy at identical colour with constant gain — identity
  filter, excluded here); H160 (pitch-transposed copy by resampling —
  pitch/duration change, no EQ filter); H164 (tempo-stretched copy —
  duration change, pitch preserved, no EQ filter); H4 (sparse long-lag
  FIR predictor taps on decoded history — a per-sample predictor over
  sparse long lags, no declared segment copy and no contiguous short
  colouration kernel); H124 (onset-aligned repeated-transient template
  — short transient, no segment reference). `equalisation`/
  `colouration` 0 hits in H1–H166 (word-boundary `FIR` only in H4/H151
  contexts above). Note B12 full-track copy evidence was a
  search-asymmetry artefact (−100 B, 1 frame), not a copy win; H169
  must overcome that prior with exact charged accounting.
- **Control:** Identical signalling, lengths, tap counts, quantization,
  and remainder coding with the tap coefficients permuted by a frozen
  permutation (same coefficient multiset and charged size class,
  destroyed EQ shape/phase). Matching H169 within 18,082 B falsifies
  the colouration mechanism.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving vs the named incumbent (90,411,667 B basis). Prior:
  P(advance) ≈ 4% / P(undecided) ≈ 12% / P(kill) ≈ 84%.
  **Modal outcome: kill** (20 s held-out excerpts may contain few true
  EQ-changed section repeats; full-track evidence would be a successor
  question, not a rerun).
- **Exact falsifier protocol:** Common protocol verbatim, plus: length
  menu, tap-count cap, tap quantization grid, offset code, and search
  limits frozen in the run amendment; search uses the file's own
  decoded audio only (no external data); one held-out-33 shot; advance
  requires ≥45,206 B vs incumbent AND >18,082 B vs permuted-tap control
  AND same-sign heldout-118. PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Frozen integer FIR
  convolution over already-decoded source samples plus integer
  remainder add, frozen rounding; bit-identical. Decodability: source
  lies entirely before the target and the filter is causal over the
  source segment (frozen boundary rule stated in the amendment), so
  every needed sample is decoded before use. Decoder ≤8 MACs/sample on
  copied segments (≤8 taps), ~0 elsewhere; memory = decoded history
  already held for the frame/file (frozen bound stated in amendment).

## H170 — Pooled/library: same-venue room-response parameter pool (shared early-reflection component parameters estimated jointly across full tracks recorded in one documented venue, charged once, per-file standalone fallback)

- **Explicit revisit condition (pooled was closed negative at scale):**
  Pooled compression was closed negative at scale: leave-one-out
  ≤0.009% charged negative, and N=50–141 charged negative with
  specificity ≤0.01pp and no hierarchy gain. The recorded revisit
  conditions were a passing carrier asset or same-album/full-track
  evidence. H170 may only ever run under a full-track variant of the
  second condition, narrowed to isolate venue: pools consisting solely
  of full tracks documented as recorded in a single venue (same room /
  hall, with same-venue provenance in licence-verified metadata),
  spanning at least two different performers and at least two different
  albums/sessions, so venue is not confounded with performer,
  instrument, composition, or session. Same-album pools (H158),
  same-composition pools (H162), same-performer same-instrument pools
  (H166), mixed-venue pools, excerpt pools, and the frozen held-out-33
  excerpt set as a pool are explicitly out of scope; if no eligible
  same-venue full-track pool exists in licence-verified data, H170
  stays NOT RUN / undecidable rather than being re-scoped.
- **Mechanism:** For an eligible pool, a small shared room-response
  parameter block — quantized sparse early-reflection taps (≤24 taps:
  delays and gains, frozen maximum delay) defining a causal component
  c[n] = Σ_k a_k · x_decoded[n−d_k] from already-decoded samples — is
  estimated jointly from the pool's tracks and transmitted once in a
  pool header. Each track may subtract gain-scaled c[n] per leaf
  (charged integer gain class per leaf, including off = incumbent)
  with the remainder exact-coded. Each track keeps a standalone
  fallback: a track is coded standalone whenever its exact size
  including its charged share of the pool header is not smaller.
- **Why it might help:** One physical room imposes the same
  early-reflection geometry on every track recorded in it, whoever is
  playing; jointly estimating that signature over full tracks and
  charging it once is the one pooled signal that mixed-pool tests,
  H158's session priors, H162's alternate-take reference, and H166's
  instrument body do not isolate.
- **Exact-bit accounting/charging:** Pool header bytes (tap delays,
  gains, pool signalling) charged in full exactly once against the
  pool total; per-leaf gain-class signalling charged per leaf;
  per-file fallback signalling charged per track; headline saving =
  sum of standalone exact sizes − (pool header + sum of
  pooled/fallback exact sizes). No per-file double-counting or free
  amortization; the run amendment must freeze, before any coding, how
  the pool total maps onto the 90,411,667 B held-out-33 basis for the
  absolute thresholds below, and may not recompute thresholds as a
  percentage of a different total.
- **Closest prior H / why distinct:** H166 (same-performer
  same-instrument physical-model pool — instrument body resonance, one
  performer; H170 requires multiple performers and isolates the room);
  H158 (same-album session-parameter pool — predictor/scale/shape
  priors within one album/session, no room-response component, no
  cross-session spanning); H162 (same-composition alternate-take pool —
  cross-file segment reference, no shared parameters); H151 (within-file
  recursive comb/allpass reverberation-tail generation — per-file
  generated tail, no pool, no shared estimated taps); H4 (sparse
  long-lag taps fitted within one file, not shared/charged once across
  a pool); H134/H149 (pool as carrier for entropy state / shipped
  library asset, any pool). `venue`/`room impulse` 0 hits in H1–H166
  (`room` only as H151/H158 prose).
- **Control:** Identical header size, tap count, estimation procedure,
  accounting, and fallback, with pools formed from mismatched-venue
  combinations of the same track count and total duration (destroying
  venue identity, keeping pool size and amortization). Matching H170
  within 18,082 B falsifies the same-venue mechanism and re-confirms
  pooled closure.
- **Kill/advance:** kill ≤ 18,082 B / advance ≥ 45,206 B charged exact
  saving on the pool total against the 90,411,667 B basis mapping
  frozen in the run amendment (absolute thresholds, never recomputed
  as percentages). Prior: P(advance) ≈ 3% / P(undecided) ≈ 10% /
  P(kill) ≈ 87%. **Modal outcome: kill.**
- **Exact falsifier protocol:** Common protocol verbatim, adapted only
  as stated: eligible pools pre-registered from licence-verified
  same-venue full tracks before any coding; parameter estimation from
  train-side pools only, pool construction selected on validation-side
  pools, one guarded held-out pool shot; advance requires ≥45,206 B vs
  standalone incumbent sum AND >18,082 B vs mismatched-venue control.
  PREREGISTERED NOT RUN.
- **Decode determinism / decodability / MACs:** Quantized integer taps
  applied to decoded history with frozen rounding plus integer gain
  multiply/add; bit-identical. Decodability: taps are causal (delays
  ≥1, frozen maximum delay), the pool header precedes every track that
  uses it, and standalone fallback tracks need no pool data. Decoder
  ≤25 MACs/sample worst case on admitted leaves (≤24 taps + gain), ~0
  on off/standalone leaves; memory = max tap delay of decoded history
  (frozen bound stated in amendment; a pool whose taps cannot state a
  bounded delay stays NOT RUN).

## Tracked by name (unchanged this wave)

- **Small AI:** Mode3/h48 integrated, unchanged; H167 is a new
  preregistered selector lane only, nothing trained. Corpus-449 remains
  gated and untrained.
- **Component decomposition / pattern library:** H168/H169 extend them
  with mechanisms absent from the H1–H166 registry.
- **Pooled / pool-revisit:** closed negative at scale (leave-one-out
  ≤0.009% charged negative; N=50–141 charged negative); H170 is gated
  on the explicit same-venue full-track revisit condition above and
  revives nothing without it.
- No lane run, no gain claimed, nothing landed.

## Verification

`python3 check.py` — ALL PASS, rc=0 (ids H167–H170, thresholds
18,082/45,206 vs 90,411,667 B, four-track coverage, required fields,
NOT RUN / no-gain wording, title non-duplication vs all 166 prior
titles H1–H166).

## Appendix — prior titles checked against (H1–H166, verbatim)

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

