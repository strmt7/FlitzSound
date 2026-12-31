# Wave326 Track-B — H135–H138 preregistrations (scratch only, NOT RUN)

Scratch only (`~/workspace/flitzsound-work/wave326/track-b/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only, nothing lands, no
build/download/encode/training run.
**Status of every hypothesis below: NOT RUN (gated). No compression gain
is claimed.**

## Numbering / distinctness verification (done before writing)

- Prior wave read directly: `wave325/track_b/REPORT.md` (the wave325
  track_b `SUMMARY.md` named in the task does not exist; `REPORT.md` is
  the H131–H134 document). Heading grep `^## H[0-9]+` over
  `wave*/track_b/*.md` and `wave*/track-b/*.md`: maximum ID is **H134**,
  top of range contiguous H115–H134 (…H131 sparse-outlier split, H132
  gain-envelope library, H133 adaptation-rate predictor, H134 pooled
  pool-header carrier). `H135` occurs in wave325 only as a successor-lane
  reference ("H135+"), never as a heading. **H134 is therefore last; next
  free IDs are H135, H136, H137, H138.**
- Novelty keyword greps over `wave32*/track_b/*.md` (total hits):
  "reverberation" 0, "feedback" 0, "chirp" 0, "glissando" 0,
  "restart" 0, "polynomial" 0, "detrend" 0, "amplitude modulation" 0,
  "tremolo" 0, "vibrato" 0. Near neighbours are disclosed per
  hypothesis (H3/H7 vs H135; H124 transient templates vs H136; H5
  entropy-state inheritance, H128 warm-start and H133 adaptation rate
  vs H137; H132 gain-envelope factorisation vs H138). No mechanism
  below restates an H131–H134 lane. A full-archive heading scan after
  drafting additionally caught early lanes H4 (sparse long-lag delay
  taps) and H8 (inter-channel delay alignment); draft H135/H138 lanes
  that were subsets of H4/H8 were withdrawn and replaced before any
  run (disclosed in H135/H138).
- Direction note: Greg's named directions are named explicitly —
  **component-decomposition** (H135), **pattern-library** (H136, H138),
  **small-AI** (H137).

## Common protocol (applies to H135–H138 verbatim)

- **Exact-size admission:** variant admitted per leaf only if its complete
  coded size in bytes (payload + all signalling/menu/index/coefficient/
  header bits + arithmetic flush/alignment) is strictly smaller than the
  incumbent's complete coded size for identical PCM. Ties keep incumbent.
  No entropy proxy or leaf-bits-only accounting counts.
- **Thresholds (aggregate exact saving vs incumbent, charged, frozen
  held-out 33 basis, incumbent total 90,411,667 B):** kill ≤ 18,082 B
  (0.02% of 90,411,667 = 18,082.33 B, floor as given); advance ≥ 45,206 B
  (0.05% = 45,205.83 B, ceil as given); between = undecided, no re-tuning
  on the evaluation set, revisit only under a new preregistration. Each
  hypothesis repeats its thresholds.
- **Real data only / frozen splits:** real, licence-verified audio only.
  Training (H136 library construction, H137 model) on corpus-449
  train-244 only; any parameter choice not frozen here made on
  validation-87 only; then one guarded shot on frozen held-out 33
  (threshold basis), corpus-449 heldout-118 reported as secondary
  confirmation, never for tuning. No purely synthetic data for any claim;
  synthetic vectors are unit-test fixtures only. Parameters frozen below;
  changing any after seeing held-out numbers is a successor lane (H139+),
  not a re-roll.
- **Controls:** (i) incumbent unchanged; (ii) the mechanism-ablated control
  named per hypothesis, matched in signalling cost, exact-coded and
  reported as its own total, not an admission candidate. If a control
  matches/beats its variant, the named mechanism is falsified as the cause
  even if the byte gate passes.
- **Decodability/cost budget:** every lane is exactly reversible integer
  arithmetic, bit-exact round-trip checked on every leaf before any size
  counts. Frozen budget ≤ 16 MACs/sample worst case encoder-side for the
  small-AI lane (H137; decoder table lookup only), ≤ 4 amortized
  MACs/sample decoder-side for H135/H136/H138; no per-sample transformer;
  decoder cost reported alongside bytes.
- **NOT RUN:** nothing was encoded, built, or trained for this document.
  Execution of any lane is gated on its own later authorization and must
  respect the form-2 freeze sequencing then in force.

---

## H135 — Component-decomposition: per-leaf quadratic polynomial trend component with charged coefficients, detrended remainder exact-coded

- **Direction:** component-decomposition (explicit). **Status: NOT RUN.**
- **Mechanism:** Per leaf and channel, the residual is decomposed into a
  smooth trend component plus a detrended remainder, only the remainder
  being entropy-coded (through the incumbent bitplane stack). Trend is a
  frozen integer quadratic basis over leaf position:
  `B1[t] = round(256*(2t-(N-1))/(N-1))`,
  `B2[t] = round(256*(((2t-(N-1))/(N-1))**2 - 1/3))`,
  `trend[t] = a + floor_div(b*B1[t], 256) + floor_div(c*B2[t], 256)`,
  with charged quantized coefficients: `a` 8-bit signed step 4, `b` and
  `c` 8-bit signed step 16 (frozen ranges; encoder fits by frozen integer
  least squares then quantizes/clamps by frozen rule). Remainder
  `r[t] - trend[t]` is coded as incumbent. One selector bit per leaf;
  exact-admitted per leaf.
- **Why it could help:** Slow level drift inside a leaf (fades, swells,
  DC wander, low-frequency residue the predictor leaves behind) shifts
  the whole residual distribution; removing a 3-parameter trend centres
  the remainder for the contexts at 25 signalling bits/leaf.
- **Exact measurement protocol:** Common protocol. Basis, coefficient
  quantization/ranges, fitting and clamp rules frozen before any run;
  training none, any variant choice on validation-87 only, one guarded
  held-out 33 shot, heldout-118 secondary. Report offered-leaf inventory
  (vacuous = kill by construction), coefficient saturation rate, per-leaf
  exact sizes (variant/incumbent/control), aggregate exact saving.
  Bit-exact round-trip on every leaf before sizes count.
- **Charged overhead:** 1 selector + 24 coefficient bits per offered leaf
  inside exact size; remainder stream, flush/alignment counted in full.
- **Decodability/cost:** Exactly reversible (`r = trend + remainder`,
  trend regenerated from charged coefficients and leaf position only);
  decoder does two multiply-adds per sample, ≤ 4 amortized MACs/sample,
  reported.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged.
- **Control:** identical basis, signalling and admission, but coefficients
  are copied from the previous leaf of the same channel (zero for the
  first leaf) instead of fitted to this leaf — if it matches H135, trend
  continuity or a generic offset, not leaf-local trend decomposition, is
  the cause.
- **Prior / modal outcome:** P(advance) ≈ 3%; P(undecided) ≈ 12%;
  P(kill) ≈ 85%. **Modal outcome: kill.** Against: 25 bits/leaf is steep,
  incumbent prediction/contexts may already absorb slow drift, and
  quadratic trends fit real swells poorly. For: fades and DC wander are
  common, and admission guarantees no per-leaf loss.
- **Risks/duplication:** Not H131 (magnitude split), not H132 (gain
  factorisation; here additive trend), not H3 (backward-adaptive LPC
  refinement; here 3 charged polynomial coefficients, predictor
  untouched), not H7 (monotone warp). Keyword greps
  "polynomial"/"detrend" = 0 in wave32x track_b and in the wave211
  early-lane report. **Correction disclosure:** an earlier draft of H135
  (feedback-delay tail) was withdrawn before any run after a full-archive
  heading scan showed it is a subset of early lane H4 (sparse long-lag
  delay taps); this polynomial-trend lane replaces it.
- **Revisit condition:** Successor lane (H139+) only if undecided
  (18,083–45,205 B) with control clearly worse; kill or matching control
  closes per-leaf polynomial detrending.

## H136 — Pattern-library: learned chirp/glissando frequency-trajectory template library, tonal component subtracted with charged phase and gain

- **Direction:** pattern-library (explicit). **Status: NOT RUN.**
- **Mechanism:** Offline, on corpus-449 train-244 only, cluster observed
  tonal frequency trajectories (frozen extraction rule: per-leaf dominant
  period track, quantized) into 16 frozen trajectory templates, each a
  (start-period, end-period) pair on a frozen quantization grid. A
  template generates an exact integer tonal component via a frozen phase
  recurrence and a frozen 256-entry Q15 sine table held in the decoder:
  phase advances by a frozen linear interpolation of instantaneous
  period from start to end across the leaf. At encode time a leaf may
  pick one template (4 charged bits) plus charged phase (8 bits) and
  charged signed gain (8 bits, frozen quantization); tonal component
  `s[t] = floor_div(gain * table[phase[t]], 32768)` is subtracted,
  remainder `r[t] - s[t]` is coded through the incumbent stack. One
  selector bit per leaf; exact-admitted per leaf. Library bytes (16
  templates + sine table) frozen in decoder and charged once against
  aggregate saving.
- **Why it could help:** Slides, sirens, synth sweeps, string glissandi
  and pitch-bent notes are single tones whose frequency moves smoothly —
  a constant-period model misses them, but a matched trajectory template
  removes the tone in one component, leaving a quieter remainder, for
  21 signalling bits/leaf.
- **Exact measurement protocol:** Common protocol. Extraction rule,
  clustering, library size (16), period grid, phase recurrence, sine
  table, phase/gain quantization and the encoder fitting rule (frozen
  integer least-squares over the 16 templates with frozen phase/gain
  search) frozen before any run; training on train-244 only, variant
  choice on validation-87 only, one guarded held-out 33 shot,
  heldout-118 secondary. Report offered-leaf inventory, per-leaf exact
  sizes (variant/incumbent/control), aggregate exact saving net of
  charged library bytes. Bit-exact round-trip on every leaf before sizes
  count.
- **Charged overhead:** 1 selector + 4 template + 8 phase + 8 gain bits
  per offered leaf inside exact size; remainder stream counted in full;
  full frozen library byte size (templates + sine table) charged once
  against aggregate saving; flush/alignment counted.
- **Decodability/cost:** Exactly reversible integer subtraction
  (`r = s + remainder`, `s` regenerated from signalled template/phase/
  gain only); decoder does one table lookup and multiply-add per sample,
  ≤ 4 amortized MACs/sample, reported.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (net of library bytes).
- **Control:** identical menu/signalling/subtraction with 16 *random*
  trajectory templates (frozen seed, same start/end-period distribution)
  instead of clustered templates — if it matches H136, generic tonal
  subtraction (or exact-admission selection noise), not the learned
  trajectory library, is the cause.
- **Prior / modal outcome:** P(advance) ≈ 3%; P(undecided) ≈ 11%;
  P(kill) ≈ 86%. **Modal outcome: kill.** Against: pure single-tone
  glissandi are rare in real mixes, harmonics are unmodelled, and 21
  bits/leaf plus charged library bytes is a steep tax. For: where a sweep
  does occur it is large-amplitude and long, so one matched template can
  repay the tax many times over on those leaves.
- **Risks/duplication:** Not H124 (onset-aligned repeated-transient
  templates copied within-file; here learned frequency trajectories,
  generated, not copied), not H127 (constant pitch lag), not H132
  (gain-envelope shapes; here the tonal waveform itself). Keyword greps
  "chirp"/"glissando" = 0 in wave32x track_b. Risk: library overfits
  train-244 trajectories; heldout-118 secondary guards the claim.
- **Revisit condition:** Successor lane (H139+) only if undecided with
  control clearly worse; kill or matching control closes learned
  trajectory-template subtraction.

## H137 — Small-AI: tiny trained arithmetic-coder restart-interval selector, frozen restart menu exact-admitted per leaf

- **Direction:** small-AI (explicit). **Status: NOT RUN.**
- **Mechanism:** A tiny trained model (single hidden layer, ≤ 16
  MACs/sample amortized encoder-side, frozen architecture: 8
  decoder-derivable features from already-decoded samples — e.g.
  trailing residual energy ratio between halves, zero-crossing rate,
  sign-flip rate, trailing plane-occupancy, energy trend slope — to a
  distribution over a frozen menu of 4 entropy-coder restart intervals:
  {no restart, restart at leaf midpoint, restart at quarters, restart at
  eighths}) proposes an interval; encoder exact-codes the leaf under the
  model's top-2 menu intervals plus incumbent (no restart), signals the
  choice with 2 charged bits, and the leaf is coded by the otherwise
  unmodified incumbent stack with entropy contexts reset to the incumbent
  initial state and the arithmetic coder flushed at each frozen restart
  boundary. Decoder needs only the signalled interval, not the model.
  Exact-admitted per leaf.
- **Why it could help:** Context adaptation carries stale statistics
  across regime changes inside a leaf (attack after silence, instrument
  entry). A hard restart bounds that contamination at a known flush cost;
  a learned feature-to-interval mapping can spend restarts only on leaves
  whose trailing statistics predict a regime change, at 2 bits/leaf.
- **Exact measurement protocol:** Common protocol. Feature list, restart
  menu, reset state, flush/alignment rule, architecture and training
  recipe frozen before any run; training on train-244 only, model
  selection on validation-87 only, one guarded held-out 33 shot,
  heldout-118 secondary. Report offered-leaf inventory, chosen-interval
  histogram, per-leaf exact sizes (variant/incumbent/control), aggregate
  exact saving. Bit-exact round-trip on every leaf before sizes count;
  decoder cost (interval lookup + resets) reported.
- **Charged overhead:** 2 choice bits/leaf inside exact size; every
  restart's arithmetic flush/alignment bytes counted in full inside the
  leaf's exact size; model itself encoder-only, 0 transmitted bytes
  (decoder does not run it — stated explicitly so no hidden decoder
  cost).
- **Decodability/cost:** Residual/predictor unchanged; only context state
  resets at signalled boundaries, so decoding is exact by the incumbent's
  own arithmetic; decoder ≤ 4 amortized MACs/sample (lookup), encoder
  model ≤ 16 MACs/sample, both reported.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged.
- **Control:** identical menu, signalling and exact-admission, but
  interval chosen by a frozen hand rule (trailing energy-ratio buckets,
  no training) — if it matches H137, the restart menu helps and the
  trained model is not the cause. (Exhaustive menu search is not the
  control: it changes encoder cost class; if run for reference it is
  reported separately, never as H137.)
- **Prior / modal outcome:** P(advance) ≈ 5%; P(undecided) ≈ 15%;
  P(kill) ≈ 80%. **Modal outcome: kill.** Against: flush bytes plus
  re-adaptation transient after each restart may exceed the contamination
  saved, and incumbent adaptation may already recover fast enough. For:
  regime changes are real and repeated, the tax is 2 bits plus only the
  flushes actually chosen, and admission guarantees no per-leaf loss.
- **Risks/duplication:** Not H133 (continuous adaptation *rate*; here
  hard state reset + flush at frozen boundaries, rate unchanged), not
  H128 (initial warm-start *state* from a library; here reset to the
  incumbent initial state, no library), not H125 (mixture weights),
  not H5 (entropy-state *inheritance* across segments — the opposite
  direction: H137 resets within a leaf, learned, at frozen boundaries).
  Keyword grep "restart" = 0 in wave32x track_b. Risk: feature leakage
  from current leaf — features restricted to already-decoded samples,
  verified by construction in protocol.
- **Revisit condition:** Successor lane (H139+) only if undecided with
  control clearly worse; kill or matching control closes learned
  restart-interval selection (menu-only successor would need its own
  preregistration).

## H138 — Pattern-library: learned periodic amplitude-modulation prototype library, periodic-divisor exact factorisation of the residual

- **Direction:** pattern-library (explicit). **Status: NOT RUN.**
- **Mechanism:** Offline, on corpus-449 train-244 only, cluster observed
  periodic amplitude-modulation tracks (frozen extraction rule: per-leaf
  dominant modulation period/depth of the residual envelope, quantized)
  into 16 frozen prototypes, each a (period `P`, depth) pair on a frozen
  grid. A prototype generates a strictly periodic integer divisor pattern
  over the leaf: `h[t] ∈ {2,3,4,5,6}` from a frozen Q8 gain curve
  `g[t] = 256 + floor_div(depth_num * table[phase[t]], 128)` with
  `h[t] = clamp(round(g[t]/64), 2, 6)`, phase advancing by the frozen
  period rule, `table` the frozen 256-entry Q15 sine table held in the
  decoder. At encode time a leaf may pick one prototype (4 charged bits)
  plus charged phase (8 bits); residual is factored exactly per sample:
  `r[t] = h[t]*q[t] + m[t]`, `0 ≤ m[t] < h[t]` (frozen division
  convention); `q` is coded through the incumbent stack, `m` as a bounded
  remainder stream. One selector bit per leaf; exact-admitted per leaf.
  Library bytes (16 prototypes + sine table) frozen in decoder and
  charged once against aggregate saving.
- **Why it could help:** Tremolo, vibrato-driven level wobble, Leslie/
  chorus gain cycling and synth LFOs modulate residual scale strictly
  periodically; factoring out a matched periodic divisor flattens the `q`
  distribution for contexts at 13 signalling bits/leaf instead of
  per-block gain signalling.
- **Exact measurement protocol:** Common protocol. Extraction rule,
  clustering, library size (16), period/depth grid, gain-curve/divisor
  rule, sine table and encoder fitting rule (frozen search over the 16
  prototypes with frozen phase search) frozen before any run; training on
  train-244 only, variant choice on validation-87 only, one guarded
  held-out 33 shot, heldout-118 secondary. Report offered-leaf inventory,
  per-leaf exact sizes (variant/incumbent/control), aggregate exact
  saving net of charged library bytes. Bit-exact round-trip on every leaf
  before sizes count.
- **Charged overhead:** 1 selector + 4 prototype + 8 phase bits per
  offered leaf inside exact size; remainder stream counted in full; full
  frozen library byte size (prototypes + sine table) charged once against
  aggregate saving; flush/alignment counted.
- **Decodability/cost:** Exactly reversible integer factorisation
  (`r = h*q + m`); decoder does one multiply-add per sample plus table
  lookup, ≤ 4 amortized MACs/sample, reported. No division at decoder.
- **Thresholds:** kill ≤ 18,082 B / advance ≥ 45,206 B aggregate exact
  saving, charged (net of library bytes).
- **Control:** identical menu/signalling/factorisation with 16 *random*
  modulation prototypes (frozen seed, same period/depth distribution)
  instead of clustered prototypes — if it matches H138, periodic
  factorisation per se (or exact-admission selection noise), not the
  learned library, is the cause.
- **Prior / modal outcome:** P(advance) ≈ 3%; P(undecided) ≈ 11%;
  P(kill) ≈ 86%. **Modal outcome: kill.** Against: remainder stream
  re-spends much of what flatter `q` saves, strictly periodic AM at leaf
  scale is uncommon in real mixes, and library bytes are charged. For:
  where LFO modulation occurs it is exact, long-lived structure that
  block envelopes only approximate.
- **Risks/duplication:** Not H132 (aperiodic 16-block gain-envelope
  shapes; here strictly periodic divisor pattern from a modulation
  prototype — factorisation arithmetic is shared and disclosed), not
  H136 (tonal frequency trajectory subtracted; here amplitude modulation
  factored), not H124 (transient templates). Keyword greps
  "amplitude modulation"/"tremolo"/"vibrato" = 0 in wave32x track_b.
  **Correction disclosure:** an earlier draft of H138 (stereo
  interchannel lag alignment) was withdrawn before any run after a
  full-archive heading scan showed it is a subset of early lane H8
  (inter-channel long/fractional delay alignment); this
  modulation-prototype lane replaces it.
- **Revisit condition:** Successor lane (H139+) only if undecided with
  control clearly worse; kill or matching control closes learned
  periodic-modulation factorisation.

---

## Summary

| ID | Direction | Mechanism | P(advance) | Modal |
|---|---|---|---|---|
| H135 | component-decomposition | quadratic polynomial trend component, detrended remainder coded | 3% | kill |
| H136 | pattern-library | 16 learned chirp/glissando trajectory templates, tonal subtraction | 3% | kill |
| H137 | small-AI | tiny trained arithmetic-coder restart-interval selector, 4-interval menu | 5% | kill |
| H138 | pattern-library | 16 learned periodic amplitude-modulation prototypes, periodic-divisor factorisation | 3% | kill |

All four: **NOT RUN (gated), no gain claimed**, kill ≤ 18,082 B /
advance ≥ 45,206 B on the frozen held-out 33 basis (90,411,667 B), fully
charged, exact-admitted, controls named, revisit conditions stated.
Execution of any lane requires its own later authorization and must
respect the form-2 freeze sequencing then in force.
