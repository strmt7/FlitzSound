# D5 pitch-neighbour taps: light design freeze (wave 23)

> Status (2026-12-24, wave100): design only, not implemented.
> The binding amendments are §12 (wave-25/26/27) below; the
> wave-23 queue wording in the next paragraph is historical.
> Current queue (docs/PLAN.md, docs/WAVE104_AUDIT.md): held-out
> e8 re-measure to 33/33 (26/33 verified at wave-104 audit,
> pin `2c671d4` pre-h48, partial) -> form-2 inheritance ->
> AI corpus-449 -> D7+D4 -> D5, gated on RAM/heavy-work slot.

Status: design only, written 2026-12-22 against FlitzSound `main`
`ac9e812`. Nothing below is implemented, no exact-admission win has
been measured for D5, and no number below is a codec claim. This doc
is the "light design doc first" required by the WAVE22 D5 DECISION
(`docs/WAVE22_AUDIT.md`): pitch-neighbour (-0.134% screening) is
scheduled fourth, after D7+D4 S6, before F7/F1 and E2 S7
(queue wave-26/27: held-out -> inheritance -> AI-449 ->
D4/D7 -> D5 -> F7/F1 -> E2), reusing the G3
flag plumbing, with gate stage-1 >= 0.02%, zero unexplained
regressions, stage-2 (20 tracks) aggregate >= 0, else revert
unshipped. Every item below is either **FROZEN** or explicitly
**DEFERRED** with a reason; deferred items may not be decided
silently during implementation.

Sources: `docs/WAVE22_AUDIT.md` (D5 decision, G3/G4/G2 freezes,
regression rule), `docs/WAVE21_AUDIT.md`, `docs/WAVE20_AUDIT.md`
(stage arithmetic), `docs/EXTREME.md` "D5 multi-pitch / D6 comb:
pitch-neighbour form passes" and "D-series deeper prototype results"
screening setup, `tools/brainstorm3_dseries_probe.py` (the screening
probe itself), `docs/D7D4_EXACT_TRIAL_DESIGN.md` +
`docs/D7D4_CHECKLIST.md` (finals placement, trial protocol, syntax
inventory), `docs/CODEC.md` "Multi-tap pitch / pitch-in-cascade
probe (2026-12-16, negative)", `docs/FORMAT.md` leaf syntax, and
`core/src/codec.cpp` / `core/include/flitzsound/codec.hpp` at
`ac9e812` (pitch implementation, finals order, flag precedents).

## 0. What D5 is, precisely (screening form)

The screened variant is **not** multi-pitch proper and not
neighbour taps alone. In the probe (`d5_pitch2wide`,
`tools/brainstorm3_dseries_probe.py`), per 4096-sample stream-block
(mid and side streams, 6 s crops at 2 s offset, 12 held-out tracks,
1,768 stream-blocks), with pitch peaks `p0, p1` from
autocorrelation local maxima at lags 20..1024 with normalized
autocorrelation > 0.25, harmonics suppressed (a peak within
`max(2, 2% of lag)` of `m*p` for m = 1..4 of an earlier peak, or
within 4 of an earlier peak, is rejected):

- pitch-1: joint float OLS, dense lags 1..16 plus tap `p0`;
- pitch-neighbour ("2-pitch with +-1 neighbours on p1" in probe
  naming, where probe `p1` is the first peak): joint float OLS,
  dense lags 1..16 plus taps `p0-1, p0, p0+1, p1` (second peak);
- only computed when at least two peaks exist (1,372 of 1,768
  stream-blocks); every coefficient charged 12 bits, lags charged
  10 bits each (pitch-1 side 10, pitch-neighbour side 20), optimal
  Rice residuals, pairwise exact admission
  `min(pitch1, variant) + 1` flag bit per stream-block.

Result (`docs/EXTREME.md`): pitch-neighbour admits **-0.134% over
pitch-1** (662/1,372 wins; Andy -0.611%, Czech -0.200%, Cullah
-0.099%, Jesse -0.062%, Komiku -0.056%, Kimiko -0.020%; every
performer negative). Second pitch lag alone over pitch-1 was
-0.014%, third over second -0.011%, comb teeth below gate: the
neighbour taps, not polyphony, carry the number. Section 9 states
what this number does and does not mean. EXTREME's exact-trial form
is one sentence: "neighbour taps in the shipped pitch stage,
admitted against the final incumbent; kill below 0.02% whole-file."

Shipped pitch today, for grounding (`core/src/codec.cpp`):
kind 4 is sequential — `e[n] = x[n] - floor((gain*x[n-lag]+512)/1024)`
with lag 16..4096 (`ue(lag-16)`), gain Q10 -2048..2048 (`se`), then
LPC (order 8/16, shift 13) on `e`; warm-up need = `lag + order`.
Encoder candidates (`candidate_specs`) fire at effort >= 6
(`try_pitch`) and gate depth <= 1 (segment length >= 8192 in
absolute terms after the gate-depth correction), with lag/gain from
`find_pitch`: lag 20..min(2048, len/2), segment correlation
> 0.5 required, gain clamped to +-1.5 in Q10. Kind 7 reuses the
same fields for bar/section template lags. The screening form
(joint OLS dense + taps in one sum) is therefore **not** the shipped
pitch stage's shape; see the contradiction note in Section 10.

## 1. Tap set — FROZEN

- Exactly **4 taps**: lags `p-1, p, p+1, p2`, where `p` is the
  primary pitch lag and `p2` a second, distinct pitch lag. No
  `+-2` neighbours, no neighbours on `p2`, no comb teeth
  (`2p, 3p, ...`), no optional tap count in v1. Rationale: this is
  the screened set; the neighbour-only 3-tap set (`p-1, p, p+1`
  without `p2`) was not screened by the D5 probe and was
  exact-trialled negative in a different form (Section 9), and
  comb/multi-pitch variants screened below gate.
- **Per stream leaf, not per channel**: each decorrelated stream's
  leaf carries its own `p`, `p2` and coefficients, exactly as
  kind-4 pitch does today and as screening scored mid and side
  independently. Cross-channel neighbour taps (taps on the
  reference stream, kind-5 style) are excluded in v1 — unscreened.
- Prediction is a **single joint shifted sum** (screening-faithful,
  and the kind-5 cross-FIR precedent of extra taps inside the same
  shifted sum under a combined L1 bound):

  ```
  pred = floor((sum_{i=0}^{order-1} q_i * x[n-1-i]
              + g_{-1}*x[n-p+1] + g_0*x[n-p] + g_{+1}*x[n-p-1]
              + g_2*x[n-p2] + 2^(shift-1)) / 2^shift)
  ```

  where `x` is the stream's already-decoded wasted-bit-shifted
  values in this frame. The sequential alternative (4-gain pitch
  stage producing `e`, then LPC on `e`, generalizing kind 4) is
  **DEFERRED**: it is a different predictor from the one screened
  (dense taps would see pitch residuals, not the stream), and
  EXTREME's "in the shipped pitch stage" phrase does not specify
  it. If the joint form fails the gate, the sequential form is a
  revisit candidate requiring its own screening/gate, not a
  post-hoc substitution.
- Dense order **16**, shift **14**, one candidate per eligible
  leaf. Rationale: screening dense base is OLS-16; shift 14 is the
  kind-5 / CODEC multi-tap-probe shift. Order/shift variants
  (8/24/32, incumbent's order/shift) are **DEFERRED** — each extra
  candidate multiplies finals cost (Section 5) and none was
  screened.
- Warm-up need = `max(order, p+1, p2)` (joint sum reads `x`
  directly; there is no `e`-history, so kind 4's `lag + order`
  rule does not apply). Frame-relative only: taps never reference
  PCM before the frame, including in section-history files and
  sparse-PCM inner frames (frame-local coordinates there), so
  frames stay independently decodable and no must-understand flag
  is involved. Screening blocks always had >= 16384 samples of
  real history; the frame-start warm-up cost is a real deviation,
  priced honestly by exact admission.

## 2. Coefficient quantisation and charging — FROZEN

- Encoder construction: joint OLS over dense lags 1..16 plus the
  4 tap lags, rows = coded positions `[offset+warm, offset+len)`,
  features exactly as the decoder computes them (warm-up rule
  above), ridge/solver as the existing joint-OLS code
  (`lambda = trace/p * 1e-7 + 1`, `solve_linear`; a sparse-lag
  variant of `joint_ols_coefficients` is needed — the existing
  helper is own+reference-cross only).
- All 20 coefficients (16 dense + 4 taps) quantize at shift 14 via
  `quantize_coefficients` semantics: round-to-nearest, candidate
  dropped if any `|scaled| > 2^20` or the **combined** L1 bound
  `sum |q| <= min(64 * 2^shift, 2^22)` fails (dense + taps
  together, the kind-5 lesson: validating parts separately is not
  sufficient). No separate Q10 pitch gains exist in this form.
- Charging is **actual syntax bits, exact-admission only**: the
  candidate is admitted iff its complete charged leaf bits
  (`write_leaf` output: kind/escape/lag/coefficient fields, NLMS
  cascade fields, warm-up samples, entropy-coded residuals with
  mode-3/bundled/phase-4 offered per Section 5) are strictly
  smaller than the final incumbent's complete bits, via the
  existing `try_exact` strict comparison. There is no flat
  12-bit/coefficient or 10-bit/lag charge in the exact trial;
  those were screening charges. For scale only: screening charged
  the variant 20 (lags) + 20*12 (coefficients) = 260 bits/block
  vs pitch-1's 10 + 17*12 = 214, a 46-bit delta plus 1 admission
  bit per 4096-block; exact `se`/`ue` field lengths will differ
  per leaf and are whatever `write_leaf` emits.
- `estimate_leaf_bits`, the measure-cache `header_bits`/`base_key`,
  `same_spec`, and the residual-dump record must all become
  neighbour-aware (header bits exact for the new fields; dump
  fields for `p`, `p2` and tap coefficients so gate runs prove
  lane emission from dumps, as bundled/swap-inherit tests do).
  An estimate screen may only skip the exact trial, never replace
  the incumbent (D7D4 checklist frozen rule). If a screen is used,
  its threshold is recorded in the results file before the gate
  run; the default is no screen beyond eligibility (Section 4),
  since construction is one OLS + one exact leaf encode.

## 3. Signalling and flag plumbing — FROZEN

Syntax placement: **kind 3, order-0 escape, form 3**. Inventory:
form 0 = coefficient inheritance (shipped), form 1 = D7 echo
(frozen, `docs/D7D4_CHECKLIST.md`), form 2 = inheritance codebook
(reserved only, decoder keeps refusing; WAVE10/WAVE13 syntax
freeze), form 3 = unclaimed in every doc searched. Allocating
form 3 to D5 exhausts the `u2` form space; that is accepted and
recorded here so no later lane assumes a free form. The allocation
does not change if D7 is killed at S6 and reverted under G4 —
form 1 then stays reserved/refused and D5 keeps form 3 (no
renumbering of a syntax that may have experimental decoder
support in the tree during the trial).

Leaf syntax after `u3` kind = 3, `u6` order = 0, `u2` form = 3:

- `ue(p - 16)`, `ue(p2 - 16)` — decoder accepts `p` in 17..4095
  (so `p-1 >= 16` and `p+1 <= 4096`, the shipped pitch lag range)
  and `p2` in 16..4096; anything else refused, range-checked on
  the 64-bit Exp-Golomb value before narrowing (kind-4 precedent).
  Duplicate/overlapping lags (`p2` within `p-1..p+1`) are
  decoder-legal (gains simply add, D7 duplicate-tap precedent);
  the encoder never emits them (Section 4).
- `u6` dense order (1..32; 0 and 33..63 refused — encoder emits
  16 only in v1, decoder accepts the kind-3 range), `u5` shift
  (8..20, else refused; encoder emits 14), then `order + 4`
  signed Exp-Golomb coefficients (dense first, then taps in fixed
  syntax order `g_-1,g_0,g_+1,g_2` for lags `p-1, p, p+1, p2` —
  NOT numeric lag order, §12.4; `p2<p-1` possible), each
  `|q| <= 2^22` refused before
  narrowing, combined L1 bound as Section 2.
- Then exactly as kinds 2-7 today: `u1` NLMS flag and cascade
  fields if set, warm-up samples (need per Section 1), entropy
  header + `len - warm` residuals (header present even if warm-up
  covers the leaf).

Decoders predating D5 refuse form 3 today (`decode_segment`
refuses every non-zero form; FORMAT.md: forms 1-3 reserved, must
be refused), so older decoders fail closed. No must-understand
bit, no frame-header change.

Flag plumbing reuses G3 exactly (WAVE22 freeze, superseding the
D7D4 design's mutable-global probe override):

- `EncodeOptions` gains `bool try_pitch_neighbour = false;`
  (precedent `section_history`); CLI `--try-pitch-neighbour`.
  Naming is distinct from the existing `EffortParams.try_pitch`
  (shipped kind-4 portfolio gate) — the two must not be conflated
  in code or docs.
- `EffortParams.try_pitch_neighbour = options.try_pitch_neighbour
  && effort >= 6`; no mutable global. **Default OFF pre-gate**:
  the shipped encoder never emits form 3 until the gate passes
  and integration hardwires it.
- Propagation identical in plain frames, sparse-PCM inner frames,
  and both section-measure A/B variants (a lane omitted from one
  A/B variant breaks the measured delta — the 2026-12-20
  section_measure failure). Forced `false` in `dp_params`
  (DP-segmented frames), like echo/phase-4/gain-trend/inherit.
- **Flag-off byte-identity**: with the flag off, output is
  byte-identical to the D5 baseline (main as captured at D5 start,
  after D7+D4 S6 verdicts and any S10 hardwiring of survivors —
  re-captured then, not assumed equal to `ac9e812`), re-proved
  every slice. Flag-on material where dumps prove no form-3 leaf
  was emitted is likewise byte-identical to flag-off.
- At integration (post-gate, the S10 analogue): surviving lane is
  hardwired at effort >= 6 and the `EncodeOptions` field + CLI
  flag are removed. Killed lane: field, flag, encoder, decoder,
  syntax and tests are all removed in one revert commit (G4,
  Section 8).

Commit policy is G4 verbatim: slices incremental on `main`, one
slice per commit, exact-head CI success before the next slice;
pre-gate decoder acceptance of form 3 is experimental, encoder
emits it only under the opt-in flag, and FORMAT.md / pydecoder /
conformance stay silent until the gate passes.

## 4. Eligibility — FROZEN, with one deferred encoder detail

The candidate is constructed only when **all** of these hold:

- `try_pitch_neighbour` effective (flag on, effort >= 6);
- terminal leaf (Section 5 placement), `len >= 8192`. Screening
  blocks were 4096; the 8192 floor matches the shipped pitch gate
  (gate depth <= 1) and the D7/gain-trend leaf floor, and
  amortizes the escape + lag + 4-coefficient syntax. Deviation
  recorded: longer leaves amortize syntax better but fit
  stationarity worse than 4096-blocks; the gate measures the net.
  No length cap in v1 (kind-5 joint OLS is likewise uncapped at
  gate depth <= 1); construction cost is measured and reported
  (Section 7). A cap is a post-gate tuning decision only if cost
  data demands it, never a gate change.
- final incumbent kind >= 2 (constant/verbatim leaves excluded).
  The candidate replaces the incumbent's base predictor wholesale
  (dense 16 + taps, cascade fields copied unchanged); if the
  incumbent is kind 5, cross taps are dropped; if kind 6/7, the
  synth/template base is dropped and `uses_section_history` is
  false for the candidate. Exact admission against the final
  incumbent prices all of that; no incumbent-kind restriction
  beyond >= 2 is frozen, because screening's base was OLS-16
  (kind-3-like) and restricting to kind-4 incumbents would test a
  narrower lane than screened. Admission counts by incumbent kind
  are reported in the gate results so a kind-concentrated result
  is visible.
- a pitch pair `(p, p2)` is found with `p` in 20..1024 and `p2`
  in 20..1024 (screening lag range; the format range in Section 3
  is wider headroom, not an encoder search widening), `p2` not
  within 4 of `p` and not a harmonic `m*p` (m = 1..4) within
  `max(2, 2% of p2)` (probe suppression rules), and both peaks
  above the probe's normalized-autocorrelation threshold 0.25.
  Leaves with fewer than two qualifying peaks get no candidate —
  screening computed the variant only there, and the
  neighbour-only form is excluded (Section 1).

**DEFERRED (encoder-only, bounded):** the exact peak-picker —
probe window (8192 samples centred on block start, FFT
autocorrelation normalized by `ac[0]`) vs shipped `find_pitch`
(segment correlation > 0.5, lag to 2048, single peak) vs a leaf
adaptation. These disagree in window, normalization, threshold
and lag range, and no doc reconciles them. Encoder search quality
affects gate power, never decodability or gate validity, so the
picker is frozen in the implementation slice's commit message /
results header **before** any gate encode, must respect the
bounds above (lags 20..1024, suppression, threshold >= 0.25 in
its own normalization, recorded), and may not be retuned after
seeing stage-1 numbers. Default if no better argument is recorded
then: replicate the probe picker on the leaf stream (window =
leaf, or the 8192 window centred on the leaf where history
allows), since the trial should measure the screened idea.

Sibling-visible state: a winning form-3 leaf is LPC-bearing for
coefficient inheritance with predecessor state = its dense
order/shift/coefficients only (taps are not inherited; the
inherit variant construction and the decoder's `prev_lpc` update
must both strip tap fields). Warm-start / DDS / fine-mu /
coefficient-descent / gain-trend derivations from a form-3 spec
must clear the neighbour fields explicitly (they run before the
D5 final, but a winning form-3 spec reaches sibling segments as
warm start and effort-9 starts); silently dropping taps while
keeping dense coefficients is safe under exact admission but must
be deliberate and commented. Residual cache is reset on every
derived spec, and `same_spec` includes `p`/`p2`/tap coefficients,
or a plain spec could reuse form-3 residuals. `EntropyMeta` for
the leaf is `pred_kind` 3, `order` = dense order (mode-3 feature
parity with a plain LPC leaf, D7 precedent; any retraining
implication is out of scope for v1 and noted as a transfer risk
if the incumbent was kind 4).

## 5. Finals placement — FROZEN

Terminal-leaf finals order becomes (existing order at `ac9e812`
plus the D7D4-frozen insertions plus D5 last):

```
... DDS / fine-mu / coefficient descent
run_gain_trend(); run_mode3_final(); run_bundled(); run_inherit();
run_phase4_final();        // if D4 survives / flag on
run_echo_final();          // if D7 survives / flag on
run_pitch_neighbour_final();
return best_leaf;
```

- `run_pitch_neighbour_final` is once-only per node (done-flag,
  as gain-trend/bundled/inherit), constructs at most one
  candidate (Section 4), and admits it only via
  `try_exact(candidate, with_mode3=true, bundled=true,
  phase4=true)` — one complete `write_leaf` whose entropy section
  itself exact-trials every method/mode including mode-3 union,
  bundled C4/C5 and (if present) phase-4, admitted only if
  strictly smaller than the final incumbent's complete bits.
  This is the D1 lesson (D7D4 design Section 1.4): admission
  against the pre-final incumbent does not imply file-level
  monotonicity. No other finals run on a winning D5 candidate in
  v1 (it forgoes gain-trend/fine-mu/coefficient-descent/echo
  upside; that is the honest price of last placement).
- D5 runs **after** echo, not before: the incumbent is then priced
  with every other lane's finals, and D5 must beat that; the
  reverse order would let an echo candidate be constructed from a
  D5 incumbent (unscreened interaction) or forgo echo pricing of
  the pre-D5 incumbent. If D7/D4 were killed and reverted, the
  order collapses to `... run_inherit(); run_pitch_neighbour_final();`
  with no other change.
- Split path: children recurse and get their own finals; the
  parent leaf keeps mode-3-only pricing before the split
  comparison (no D5 at internal nodes in v1 — cost bound and D1
  precedent). The effort-9 close-split path, which already runs
  the full finals before comparing, gets
  `run_pitch_neighbour_final()` after `run_echo_final()` there
  too, so a split never wins against a parent denied the new
  final in the one path that prices parents fully.
- Monotonicity, scoped exactly as D7D4 design Section 5: with the
  flag on, every node's result is <= the same node's flag-off
  result, provided candidate construction does not mutate
  incumbent state, screens only skip, and sibling-visible state
  (Section 4) equals what the decoder derives. Any per-track
  regression in the gate is therefore a bug (or a split-flip to
  diagnose), not a result to average away — WAVE22 regression
  rule, Section 7.
- Cost note: finals are paid in every frame-mode trial encode
  (decorrelation modes + swapped order), not only the winner.
  Added cost per eligible terminal leaf is one peak search + one
  joint OLS (20 taps) + at most one extra exact leaf encode with
  mode-3/bundled(/phase-4) entropy. On/off encode-time ratio per
  track is reported in the gate results; no cost claim is made
  here.

## 6. D7-overlap re-check — FROZEN

D7's 4 sparse echo taps (lags 64..4410, encoder-searched) can in
principle land on or near `p-1, p, p+1, p2` whenever those lags
are >= 64, so part of D5's screened gain may already be harvested
if D7 passes. The WAVE22 decision requires a D7-overlap re-check
if D7 passes; it is frozen as follows, with no extra heavy stage:

- **Baseline definition (binding):** D5 stage-1's flag-off arm is
  the post-D7+D4 stack exactly as it stands when D5 starts —
  surviving lanes hardwired if S10 has run, otherwise their G3
  flags explicitly ON in both arms and recorded in the results
  header. D5 is judged **only** on its marginal saving over that
  baseline. A D5 saving measured over a D7-off baseline can never
  rescue a marginal-over-D7 failure.
- **Diagnostic arm (informational, only if D7 passed):** the same
  primary-12 crops additionally encoded D7-off/D5-on and
  D7-off/D5-off, reporting D5's marginal with and without D7 and
  the overlap (difference). This arm is reported plainly and is
  not pooled into the gate; its purpose is attribution (how much
  of the screening gain D7 absorbed), not a second chance.
- **Kill/defer condition:** if D7 passed and D5's marginal over
  the D7-on baseline fails the Section 7 gate (stage-1 < 0.02%,
  or stage-2 negative), D5 is reverted unshipped as
  D7-subsumed/below-gate — the diagnostic arm showing a larger
  D7-off marginal is recorded as the revisit condition (e.g.
  revisit only if D7 is later removed or its tap syntax gains a
  pitch-restricted form), not as grounds to defer the verdict or
  re-run with a different baseline. If D7 failed and was
  reverted, no overlap check applies and the baseline is simply
  the then-current stack. D4 has no tap overlap; its interaction
  is only through entropy pricing, already handled by offering
  phase-4 to both incumbent and candidate (Section 5).

## 7. Gate — FROZEN exactly as WAVE22, denominators per checklist/WAVE20

Protocol inherited from the D7D4 trial design (WAVE22 froze the
gate values; the crop protocol is the standing one and changing
it requires re-freezing before any gate encode): effort 6,
single frame, `frame_samples = 32768`, tagless, crop starting at
`floor(2.0 * sample_rate)`, whole-file bytes including header,
decode SHA-256 of canonical PCM verified per file, one pinned
binary for the whole stage with commit recorded, resumable
one-worker runs with per-track off/on bytes, delta, form-3 leaf
counts (dump-proven), win/loss/identical classification and
on/off encode-time ratio reported. No pooling across efforts,
frame sizes or stacks. An effort-8 spot check after a pass is a
follow-up measurement, not part of the gate.

- **Stage 1 (primary, binding):** primary-12 screening tracks
  (100/98 Andy, 101/104 Czech, 44/75 Komiku, 53/57 Kimiko, 81/86
  Cullah, 88/92 Jesse). Saving = sum(flag-off bytes) -
  sum(flag-on bytes) over the 12, denominator = sum of flag-off
  whole-file bytes (baseline per Section 6). **Pass iff saving
  >= ceil(0.0002 * denominator)** (0.02%, judged on bytes, not
  rounded percent). Primary-13 (primary-12 +
  `76_komiku_we_need_a_plan`) is reported only, for D1
  comparability; a pass only because of 76 does not pass.
- **Zero unexplained regressions:** any per-track regression
  (flag-on bytes > flag-off bytes on any stage-1 or stage-2
  track) halts gate reading; diagnose (bug vs split-flip), do
  not average it away and do not treat it as an automatic kill
  before diagnosis (WAVE22 regression rule). Integration requires
  zero unexplained regressions on the final pinned binary; any
  fix re-runs the full stage. A regression still unexplained at
  verdict time fails the gate.
- **Stage 2 (confirmation, only if stage 1 passes):** the 20
  tracks of the frozen held-out 33 excluding the primary-12 and
  76 (33 - 12 - 1 = 20, minus track 76; WAVE20/WAVE22 arithmetic, correcting the
  checklist/design "21"). Same paired protocol and baseline.
  **Pass iff aggregate saving >= 0 bytes** (not negative). A
  stage-1 pass with negative stage 2 is a selection artefact:
  revert.
- **Verdict:** integrate iff stage-1 >= 0.02% AND zero unexplained
  regressions AND stage-2 aggregate >= 0; otherwise revert the
  lane unshipped (Section 8) and record the negative plus revisit
  conditions in `docs/EXTREME.md`, as D1 was handled at -0.0132%.
- Secondary criteria from D7D4 design Section 6.4 (>= 4 of 12
  primary tracks win; no single track > 50% of total saving) are
  **advisory/report-only** (WAVE22: "G1 advisory resolved"):
  reported plainly, never binding, never a post-hoc gate change.
  Given Andy's -0.611% screening concentration, the concentration
  figure is expected to be informative and must be printed.

Sequencing is WAVE22's: D5 implementation/gate starts only after
D7+D4 S6 verdicts, before E2 S7, one heavy job at a time behind
live runners/RAM. Slice plan mirrors D7D4 S1-S6 shape (plumbing,
decoder-first, encoder, gate) under G3/G4; slice-level detail is
implementation work, not frozen here beyond Sections 3-5 and 8.

## 8. Decoder impact — FROZEN

- Integer-only, deterministic, no floating point in the decode
  path (repo rule). One shifted sum per coded sample: dense order
  + 4 MACs/sample on form-3 leaves (16 + 4 at encoder settings,
  vs 16 for the screening base; decode-cost statement required in
  FORMAT.md/CODEC.md at integration, no speed claim without
  named-hardware measurement).
- Bounded accumulation: combined L1 `sum |q| <= 2^22` and stream
  values bounded by effective stream width (at most bps+2 = 34
  bits before wasted-bits removal, `|x| < 2^33`) bound the
  accumulator below `2^55`, exact in int64 on every platform —
  the existing LPC bound argument. Reconstructed values are
  checked against effective stream width per sample as today;
  coded residuals keep existing magnitude caps. No allocation is
  sized by any form-3 field (coefficient count is order + 4,
  order <= 32).
- Refusals (crafted CRC-valid frame tests required, pre-S10 style
  per G4 — i.e. tested while the syntax is still experimental and
  FORMAT.md/pydecoder/conformance are silent): `p` outside
  17..4095, `p2` outside 16..4096 (including Exp-Golomb values
  that would wrap if narrowed first), dense order 0 or 33..63,
  shift outside 8..20, any coefficient `|q| > 2^22`, combined L1
  bound violated, truncated coefficient/cascade/residual fields.
  Frame-start form-3 leaf (warm-up covering `p+1`/`p2`) decodes;
  duplicate-lag form-3 leaf decodes; inheritance after a form-3
  leaf uses dense coefficients only; form-3 leaf in a
  section-history file uses frame-local history; swapped-order
  frame with form-3 leaves in either stream decodes. Fuzz smoke
  must cover the new parse path.
- If the lane fails the gate: one revert commit removes encoder +
  decoder + syntax + tests + flag, restoring form-3 refusal, and
  the crafted-frame refusal test is re-proved after the revert
  (G4: no decoder support remains; it must not silently become
  format surface).
- If the lane passes: integration adds FORMAT.md normative syntax
  + reconstruction (sufficient alone to write the pydecoder
  branch), pydecoder parity (bit-exact PCM on conformance
  vectors + invalid-form rejection), one new valid conformance
  vector with dump-proven form-3 emission (existing vectors
  asserted byte-identical, not regenerated), the test group in
  every CI shard matrix that enumerates groups, and the
  decode-cost statement. None of that ships pre-gate.

## 9. Screening provenance and scope caveat

The -0.134% is a **screening** number, not an exact result, and
must never be quoted as an expected codec gain:

- Denominator is pitch-1 bits summed over the 1,372 stream-blocks
  (of 1,768) where at least two pitch peaks existed — not base
  bits, not whole-file bytes, not all material. Win rate is
  662/1,372 (48%): admission, not forced application, produces
  the number, at +1 flag bit per block.
- Baseline is weak by construction: float OLS-16 + optimal Rice,
  no NLMS/sign-sign cascade, no bitplane/mode-3/bundled entropy,
  no gain-trend/inherit/DDS finals, fixed mid/side streams (no
  decorrelation choice, no wasted-bits shift), unquantized
  coefficients charged flat 12 bits, lags flat 10 bits, real
  pre-block history always available, 4096-sample blocks. The
  shipped stack is far stronger and may already absorb part or
  all of the gain (cascade orders to 256 cover lag structure
  adaptively; kind-4 pitch plus cascade is exactly the incumbent
  family D5 must beat at final-incumbent admission).
- Concentration: Andy -0.611% of the -0.134% aggregate (delay/
  reverb-rich material per EXTREME); Kimiko -0.020%. Selection
  bias applies: D5 was chosen because it won on these 12 tracks,
  which is why stage 2 on the other 20 is part of the gate.
- D1 shrink calibration (documented): D1 screened -0.177%
  admitted side bits and measured -0.0132% whole-file exact
  (rejected below the 0.02% kill gate). Naive application of
  D1's shrink factors to -0.134% brackets roughly -0.01% to
  -0.02% whole-file — at or below the gate — before accounting
  for D5's narrower denominator (pitch-1 subset). The gate is
  therefore genuinely decisive, not ceremonial; a below-gate
  result is a plausible outcome, not a surprise.
- Prior exact evidence is negative for a near-relative: the
  CODEC.md multi-tap pitch probe (2026-12-16, scratch worktree,
  not merged) exact-trialled 3 joint taps at `lag-1/lag/lag+1`
  with LPC 8/16 in one shifted sum (shift 14, combined L1),
  offered where pitch search fires (autocorrelation > 0.5,
  effort >= 6), and measured +127 B on Schubert piano, 0 on pop
  and Haydn (4 s crops, effort 6, total +0.02%), verdict do not
  implement. D5 differs — it adds the second peak `p2` (the
  screened set), uses final-incumbent admission after
  mode-3/bundled/inherit finals instead of portfolio candidacy
  (the probe's only movement was a candidate-crowding regression,
  which final placement removes by construction), and its
  screening population is Andy-led rather than
  piano/pop/Haydn — but the probe is the only exact measurement
  of neighbour taps in this codebase and it found nothing. That
  tension is unresolved by docs; the Section 7 gate decides it.
- Unknowns not in any source, not to be invented: per-track
  screening bytes for D5, `p`/`p2` distributions, quantisation
  loss at shift 14, cascade/mode-3 absorption share, D7 overlap
  magnitude, encode-cost multiplier. The gate results file must
  report what it measures on these axes (admission counts by
  incumbent kind, leaf counts, encode-time ratio, diagnostic arm
  per Section 6) rather than back-fill them from screening.

## 10. Contradictions found in sources (and resolutions used)

1. EXTREME exact-trial form "neighbour taps in the shipped pitch
   stage" vs the screened joint-OLS form vs shipped kind 4's
   sequential pitch-then-LPC shape. Resolution: freeze the
   screened joint form (Section 1); sequential form deferred as
   a separate revisit, not silently substituted.
2. CODEC.md exact multi-tap neighbour probe negative (+0.02%
   total) vs D5 screening pass (-0.134% over pitch-1).
   Resolution: both recorded (Section 9); differences named;
   neither overrides the other — gate decides.
3. D7D4 design "forms 2-3 remain reserved/refused" vs WAVE10/
   WAVE13/checklist earmarking form 2 for inheritance codebook.
   Resolution: form 2 stays inheritance-reserved, D5 takes the
   unclaimed form 3, form space then exhausted (Section 3).
4. Checklist/design stage-2 = 21 tracks vs WAVE20/WAVE22
   stage-2 = 20 (33 - 12 - 1, minus track 76). Resolution: 20,
   per WAVE22 gate freeze (Section 7); checklist fixed,
   design §7 item 12 fixed wave 32.
5. Checklist gaps G3 (flag mechanism/default) and G4 (commit/
   revert policy) unresolved vs WAVE22 G3/G4 FROZEN; D7D4 design
   Section 5 mutable-global override vs EncodeOptions+CLI.
   Resolution: WAVE22 freezes win (Section 3); D5 reuses them.
6. Screening pitch definition (lags 20..1024, autocorr > 0.25,
   harmonic suppression, >= 2 peaks, 4096-blocks, mid/side) vs
   shipped `find_pitch` (lags 20..2048, correlation > 0.5, single
   peak, gate depth <= 1) vs format lag range 16..4096.
   Resolution: format bounds frozen wide (Section 3), encoder
   search bounds frozen to screening range (Section 4), exact
   picker deferred-with-bounds and pre-registered before the
   gate.
7. WAVE21 "D5 still unscheduled — schedule or record deferral"
   vs WAVE22 D5 DECISION scheduling it fourth. Resolution:
   WAVE22 supersedes; this doc is its required light design.
8. Checklist regression wording "not an automatic kill" vs
   WAVE20 summary "zero per-track regressions" vs WAVE22
   regression rule. Resolution: WAVE22 rule verbatim — halt,
   diagnose, zero *unexplained* at verdict, fix implies full
   stage re-run (Section 7).

## 11. Frozen vs deferred summary

FROZEN: tap set (4 taps `p-1,p,p+1,p2`, per stream leaf, joint
single shifted sum, dense 16/shift 14, warm-up
`max(order,p+1,p2)`, frame-local history); quantisation (joint
OLS, shift-14 round-to-nearest, combined L1, drop on failure) and
charging (actual syntax bits, strict exact admission only);
signalling (kind-3 order-0 form 3, field layout and decoder
ranges) and flag (`try_pitch_neighbour` / `--try-pitch-neighbour`,
G3 plumbing, default OFF, flag-off byte-identity, hardwire-or-
remove at verdict); eligibility (effort >= 6 via flag, terminal
leaf, len >= 8192, incumbent kind >= 2, two qualifying peaks in
20..1024 with probe suppression, DP off, section-measure
identical); finals placement (last, after inherit/phase-4/echo,
mode-3+bundled+phase-4 offered to candidate, e9 close-split
included, internal nodes excluded); D7-overlap re-check (marginal
over post-D7 baseline is the gate, diagnostic arm informational,
fail = revert as subsumed/below-gate); gate (stage-1 primary-12
>= ceil(0.0002 * flag-off bytes), primary-13 reported only, zero
unexplained regressions with halt/diagnose/re-run rule, stage-2
20-track aggregate >= 0, else revert unshipped; secondary
criteria advisory); decoder impact (integer-only, bounded,
crafted-frame refusals, G4 revert/integration surface).

DEFERRED with reason: exact peak-picker window/normalization
(encoder-only; bounds frozen, pre-register before gate — sources
disagree, Section 4); sequential 4-gain pitch-stage form
(unscreened predictor shape, revisit only); `+-2` neighbours,
`p2` neighbours, comb teeth, cross-channel taps, neighbour-only
3-tap form (screened below gate or unscreened/exact-negative);
dense order/shift variants and per-frame shared `(p,p2)` (cost/
stationarity variants, post-gate only if v1 passes); leaf length
cap (only if measured cost demands it, never a gate change);
effort-8 spot check (post-pass follow-up, not gate); FORMAT.md /
pydecoder / conformance / test-group integration surface
(post-gate per G4, specified in Section 8).

## 12. Wave-25 amendments (binding; supersede §§0/3/4/6/7/9/11 where they conflict)

1. **Sequencing vs S10 (resolves diagnostic-arm contradiction).**
   If D7 passes S6, S10 hardwiring of D7 (removing
   `try_echo`/`--try-echo`, unconditional e≥6 echo) must not
   land until the D5 verdict incl. diagnostic arm (stage 1,
   plus stage 2 if passed) is recorded; until then `try_echo`
   stays default-off opt-in (G3). Retaining an opt-out through
   S10 was rejected: G3 never froze default-on semantics, it
   would add a second temporary API state/removal with ambiguous
   byte-identity baselines. Non-byte-changing S10 pieces
   (FORMAT/pydecoder/conformance) may proceed. D4 hardwiring
   unblocked, but no stack-default change between D5 baseline
   capture and verdict. Formal recorded deferral/kill of D5
   without gate waives diagnostic arm in that record; silent
   lapse does not. D7 killed at S6: vacuous. Baseline = post-
   D7+D4 stack as it stands at D5 start, D7 `try_echo` ON in
   both gate arms, D4 hardwired or `try_phase4` ON in both,
   flag states in results header; judged only on marginal over
   that baseline. Diagnostic arm (only if D7 passed): primary-12
   full 2x2 on same pinned binary regardless of stage-1 outcome,
   before verdict/revert; report byte marginals
   `marginal_on/off`, `overlap=marginal_off-marginal_on`;
   percentages name own denominator, never subtracted; not
   pooled into gate.
2. **Gate-depth scoping.** Depth ≤1 is not a length floor in
   general: `segment_gate_depth(nominal)` uses nominal size;
   nominal ≤16384 depth-1 segments can be <8192, partial final
   frames likewise. Only full frames nominal ≥32768 (and
   exactly 16384) imply len ≥8192. D5 eligibility is explicit
   `len>=8192`, never via gate depth; strictly tighter than
   shipped pitch in small-nominal/partial frames.
3. **Peak picker: window choice only deferred, rest frozen.**
   Pre-register before any gate encode, no retune after stage-1.
   Input: leaf's own decorrelated wasted-bit-shifted stream,
   frame coordinates; never probe mid/side (screening
   `side=L-mid` vs shipped mode-1 `side=L-R`, modes 0/2/3/4 also
   trialled — screened population not reproduced exactly),
   PCM, reference, or residuals. Window contiguous in-frame,
   not past leaf end, no pre-frame PCM; pre-registration states
   start/end/length/insufficient-history rule (screening always
   had 4096 pre-history). Score: window mean subtracted, biased
   `ac[l]/ac[0]`; other normalizations (e.g. `find_pitch`
   overlap-normalized >0.5) ineligible without design amendment
   — 0.25 does not transfer. Candidates lags 21..1023 only
   (20/1024 endpoints never maxima in probe; format range is
   headroom, not encoder widening), local maxima (plateaus
   eligible), score strictly >0.25. Ordering descending score,
   ties smaller lag; greedy; reject `l` if earlier `q` has
   `|l-m*q|<=max(2,0.02*l)` m=1..4 (2% of candidate lag) or
   `|l-q|<=4`; `p`=strongest, `p2`=second, never re-sorted.
   Default: probe-faithful 8192 window centred on leaf start.
4. **Field order** is fixed syntax order dense `q_0..`, then
   taps `g_-1,g_0,g_+1,g_2` for lags `p-1,p,p+1,p2` — not
   numeric lag order (`p2<p-1` possible; suppression keeps `p2`
   outside `p+-4`). Never sort taps or swap `p`/`p2`.
5. **Andy share:** per-performer screening rates (Andy -0.611%
   etc.) are over own pitch-1 bits in two-peak blocks; share of
   total saving is not derivable (denominators absent) and must
   not be quoted as "-0.611% of -0.134%".
6. **Internal representation/touch-points frozen.**
   `PredictorSpec` gains `bool pitch_neighbour=false; int
   neighbour_p=0, neighbour_p2=0; array<int32,4>
   neighbour_coeffs{}` (syntax order); invariant kind 3,
   no inherit/cross/synth/section, kind-4 pitch fields unused,
   `coeffs` dense only. `clear_pitch_neighbour()` resets fields
   + `cached_residuals`; every derivation calls it.
   `warmup_count` need=`max(order,p+1,p2)`; `write_leaf`
   neighbour branch first, `EntropyMeta pred_kind=3`, dense
   order; decoder `prev_lpc` and encoder `last_lpc_spec` store
   dense-only stripped copies; `validate_spec` invariant +
   ranges + combined L1; `estimate_leaf_bits` exact header
   (escape 6+2, ue bits, 6+5, exact se bits, warm-up), no flat
   allowance, screen may only skip; `same_spec` includes all
   four fields; dump additive fields, version stays 1.
   DDS-internal `header_bits`/`base_key`/`spec_key` are NOT
   made neighbour-aware: neighbour specs stripped before DDS
   (warm-start at `encode_segment_search` entry, gain-trend/
   fine-mu/descent/DDS derivations strip incumbent copy, debug
   assert none enters `dds_refine_cascade`); retaining taps in
   DDS needs design amendment. `SegmentMeasureCache` key
   unchanged conditional on identical flag state both A/B,
   frame-local picker, stripped `prev_lpc`; exactness comment
   updated. GPU: candidate CPU-only. C API: no exposure ever
   needed (default-off pre-gate, unconditional at integration).
7. **Flag propagation frozen.** `encode_frame`/`_plain` gain
   explicit `bool try_pitch_neighbour`; `EffortParams` = flag
   && e≥6, no global. Forwarded identically: whole-file incl.
   every e10 epoch partition (never compare across flag states;
   never-larger bound within state), sparse-PCM inner;
   `dp_params` forced false; `StreamEncoder` honours it (no
   silent ignore; streaming byte-identity tests);
   `SectionHistoryMeasureOptions` gains the bool, identical
   both A/B (same owed to `try_echo`/`try_phase4` in S1);
   CLI `--try-pitch-neighbour`. Integration removes
   EncodeOptions+CLI+section-measure fields together; kill
   removes all + syntax/tests in one revert (G4).
8. E2 interaction: at E2 S7, D5 sequential placement is read
   as snapshot-parallel competitor set {D7,D5,E2/control}
   (`docs/E2_DESIGN.md` §8); D5 gate placement unchanged.
   §11 DEFERRED "window/normalization" now window only.
9. **Wave-26 corrections (binding).** §12 supersession also
   covers §§1/2/5/8/10 where they conflict: esp. §2
   measure-cache `header_bits`/`base_key` neighbour-aware
   instruction is superseded by item 6 strip-on-entry
   (those lambdas are DDS-internal, NOT neighbour-aware);
   §10 picker-deferred and checklist-stage-2 items
   superseded by items 3/1; §5 sequential finals read via
   item 8 snapshot at E2 S7 only. Touch-points additionally
   named: `compute_residuals` encoder branch,
   `decode_segment` reconstruction branch, sparse-lag OLS
   helper (§2); `estimate_leaf_bits` exact header retains
   existing base header (kind `u3`, NLMS flag/cascade
   fields as `write_leaf` emits) plus neighbour fields.
   Picker window deferral scoped honestly: window choice
   plus insufficient-history rule (offset <4096:
   shift/clamp/shrink/skip) and `ac[l]` summation/FFT
   padding for non-8192 windows are all pre-registered
   before any gate encode, never chosen from gate data.
   S1 plumbing owed identically to `try_echo`/`try_phase4`
   is frozen in `docs/D7D4_CHECKLIST.md` S1 (wave-26).
10. **Wave-27: picker pre-registration + E2 construction
    ruling (binding).** Picker window is frozen now, not
    at gate time. Definitions: `stream` is the segment's
    decorrelated wasted-bit-shifted stream for the frame,
    `frame_len = stream.size()`, `offset` is the segment
    offset in frame coordinates, and `len` is the segment
    length. "Segment" here means an eligible terminal leaf
    or the effort-9 close-split parent segment of Section 5;
    the close-split parent is not a leaf, and the same
    `len>=8192` eligibility applies to it. The window is
    `[start, start+8192)` with
    `start = max(0, offset-4096)`. There is no upper clamp
    in the formula and no near-end shift: eligibility gives
    `offset+len<=frame_len` and `len>=8192`, hence
    `offset<=frame_len-8192` and
    `offset-4096<=frame_len-12288`, so an upper clamp at
    `frame_len-8192` could never trigger; it may appear
    only as a defensive assertion
    (`start<=frame_len-8192`), never as a shift rule.
    Likewise `frame_len>=8192`, so no shrink/skip case
    exists and the window is always exactly 8192 samples,
    in-frame and not past the segment end. Insufficient
    history is therefore shift-right only: `offset<4096`
    gives `start=0`; `offset>=4096` gives the desired
    `[offset-4096, offset+4096)`. The window may include
    the segment's own samples after its start (non-causal
    picker; `p`/`p2` are transmitted and the decoder never
    runs the picker — declared).
    Frame-start deviation, declared: the window always
    includes at least 4096 segment samples (exactly the
    first 4096 when `offset>=4096`; `8192-offset>4096`
    when `offset<4096`), but pre-history is only `offset`
    samples when `offset<4096` and zero at `offset=0`,
    whereas the probe always had 4096 samples of
    pre-history. Exact admission protects the emitted
    bytes (Section 5 monotonicity) but does not make this
    picker population probe-identical; the gate measures
    this declared population, frame-start segments
    included.
    Score, bit-frozen: let `w[0..8192)` be the window
    samples. The mean is
    `mean = (sum_{i=0}^{8191} (double)w[i]) / 8192.0`,
    summed in ascending `i` in double precision, and
    `x[i] = (double)w[i] - mean` explicitly for every `i`.
    Compute `ac[0] = sum_{i=0}^{8191} x[i]*x[i]` and
    `ac[l] = sum_{i=0}^{8191-l} x[i]*x[i+l]` (8192-l
    terms) for every lag `l` in 20..1024, each sum in
    ascending `i`, double precision, direct summation.
    No FFT in gate runs, period — no bit-identity
    exception. Score is `ac[l]/ac[0]` in double.
    Candidate lags remain 21..1023 only (item 3); lags 20
    and 1024 are computed solely as endpoint neighbours
    for the local-maximum test and are never candidates.
    Local maximum is the probe plateau rule:
    `score[l] >= score[l-1]` and `score[l] >= score[l+1]`
    (plateaus eligible). Threshold, ordering, and
    suppression as item 3 unchanged. The autocorrelation
    multiplication count is exactly
    `8192 + sum_{l=20}^{1024} (8192-l) = 7,716,542`
    multiplications per picker invocation (mean,
    subtractions, additions, and divisions excluded);
    its cost relative to encode is unmeasured — no
    "negligible" claim is made, and the on/off
    encode-time ratio is reported per Sections 5/7.
    Floating-point contraction must be off in the gate
    binary (`-ffp-contract=off`, or `/fp:strict` on MSVC),
    and the compiler and that flag are recorded in the
    gate results header; without contraction off, picker
    scores are not reproducible and the run does not
    satisfy this bit-freeze. `ac[0]==0` => no candidate,
    counted in the named counter `picker_skip_ac0`
    reported in the gate results header. This closes the
    item-9 deferral; retuning window/normalization after
    stage-1 requires a design amendment and a fresh gate,
    never silent retune.
    E2 interaction superseded by E2_DESIGN Section 8
    item 11(a), read conditionally: snapshot-parallel D5
    is rejected, and D5 keeps sequential construction in
    every E2 arm, but "after echo" applies only when D7
    and D5 are both live and effective in that arm
    (hardwired or flag-ON, at effort>=6). If D7 is killed,
    absent, or flag-OFF there is no echo step to follow:
    D5 placement collapses per Section 5 to after
    `run_inherit()`
    (with `run_phase4_final()` intervening iff D4
    survives / is flag-ON). If D5 itself is killed or
    flag-OFF, no D5 candidate is constructed in any arm.
    D5 gate placement unchanged.
    S1 scope: the wave-27 S1 additions in
    D7D4_CHECKLIST S1 govern the D7/D4 flags
    (`try_echo`/`try_phase4`) only; they do not govern
    `try_pitch_neighbour` by reference. D5 adopts the
    following analogous rules explicitly for
    `try_pitch_neighbour`: (i) requested at effort<6 is
    silent-0 (not an error; effective value false), with
    both requested and effective values recorded in the
    gate results header; (ii) cache: the
    `SegmentMeasureCache` is per-frame and its key is
    unchanged within an identical flag state (item 6);
    if that cache's lifetime ever extends beyond a single
    flag state, its key must be partitioned by the
    `try_pitch_neighbour` flag state before such reuse —
    entries are never shared across flag states;
    (iii) neighbour dump fields always present, default 0
    when the lane is off (dump version stays 1; old-reader
    compatibility test required, as in checklist S1). No
    "both-flags" rule applies to D5; that term is not
    used for `try_pitch_neighbour`.
