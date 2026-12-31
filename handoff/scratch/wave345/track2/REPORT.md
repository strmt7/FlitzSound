# Wave345 track2 — H190 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` untouched by this lane:
HEAD feda993, freeze F2 respected, no repo file edited, nothing
compiled, encoded, or measured, nothing
landed or committed. **No compression gain
claimed or measured.** This lane is PREREGISTERED NOT RUN, gated
behind form-2 / RAM and explicit authorization for a heavy exact
run. The experiment was not run in this wave.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total 90,411,667 B, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.

## Numbering / continuity check (done before writing)

1. Prior-title chain, 189 titles: `wave328/track-b/
   registry_h1_h138.tsv` (H1–H138), `wave328/track-b/REPORT.md`
   (H139–H142), `wave329/hseries/REPORT.md` (H143–H150),
   `wave330`–`wave338/track2/REPORT.md` (H151–H186, 4 each),
   `wave342/track2/REPORT.md` (H187), `wave343/track2/REPORT.md`
   (H188), and `wave344/track2/REPORT.md` (H189, confirmed in
   wave344 SUMMARY.md track 2). Count
   138 + 4 + 8 + 4×9 + 1 + 1 + 1 = **189**, numbering exactly
   H1–H189, no gaps or repeats (re-verified by `check.py`).
   Light grep of wave340–344 SUMMARY.md files likewise shows no
   H-number above H189.
2. **H189 exists and is preregistered not run:** wave344 track2,
   "per-leaf charged stride-class phase-major reordering of the
   residual (stride in {3, 5, 7, 11})", status PREREGISTERED
   NOT RUN, no gain claimed. Continuity is therefore intact and
   **H190 is the next unused number**: no `## H190` heading,
   title, or mechanism exists in scratch reports outside this
   report (asserted by `check.py`); generic successor wording
   "(H190+), never a rerun" in wave344 is not a lane.
3. Keyword scan over the 189 prior titles (case-insensitive,
   re-verified by `check.py`): `delta-of-delta` 0,
   `second-difference` 0, `second difference` 0. Closest priors,
   and why H190 is distinct: H94 is a per-leaf residual
   *first*-difference (delta-of-residual) lane — one differencing
   stage, kernel [1,−1]; H190 applies the fixed second-difference
   kernel [1,−2,1] and must additionally beat a matched
   first-difference control (below), so any advance is evidence
   for the second stage specifically, not a rerun of H94. H188
   is second-stage residual-domain autoregressive whitening with
   *transmitted quantized integer taps* — a learned/fitted
   coefficient set, charged per leaf; H190 has no coefficients,
   no fitting, and a single fixed kernel. H33 (fractional-
   difference hyperbolic-tap predictor), H89 (period-2 phase
   prediction pull), and H91 (geometric difference-ratio pull)
   are predictor-side pulls, not a residual-domain transform of
   the coded sequence. Closed negatives are not reopened: this
   is not pooled/library/component decomposition (closed at
   scale, charged negative), not D1 non-causal FIR (rejected
   below kill gate; H190 is strictly causal, past samples only),
   not h64 (failed guarded gate; no trained model here at all),
   and not a per-sample transformer (binding MACs/sample
   constraint; decode is 2 adds/sample, below).

## H190 — Component-decomposition: per-leaf charged second-difference (delta-of-delta) residual transform, fixed kernel [1,-2,1], transformed sequence exact-coded

- **Mechanism:** For an eligible residual leaf (per coded stream,
  in the coded mid/side domain as coded) of length N with
  residual samples r[0..N−1], the encoder may replace the coded
  sequence by its exact integer second difference:
  d[0] = r[0]; d[1] = r[1] − r[0];
  d[i] = r[i] − 2·r[i−1] + r[i−2] for i ≥ 2.
  The transformed sequence d[0..N−1] is exact-coded with the
  incumbent entropy stack unchanged — same leaf boundaries,
  contexts, and menu; no predictor, coefficient, or other value
  change. Rationale: where the residual retains a locally linear
  trend (persistent slope the predictor under-tracks, e.g.
  slow swells, sustained tones with amplitude drift, tape wow),
  first-differencing leaves a near-constant offset sequence that
  contexts price poorly, while second-differencing centres it
  near zero; where the residual is already white, the kernel
  instead amplifies high-frequency noise (variance multiplier up
  to 6 for uncorrelated input), which is exactly why admission
  is exact-size per leaf and the modal outcome is kill.
- **Eligibility / coverage (H15 lesson applied):** eligible =
  leaf length N ≥ 256 samples. Ineligible leaves are coded by
  the incumbent unchanged, carry no selector, and can contribute
  no saving. Coverage must be reported three ways — eligible
  leaves / all leaves, eligible samples / all samples, eligible
  incumbent bytes / total incumbent bytes — on every population
  scored. No per-eligible-leaf or per-sample rate may be
  extrapolated to the held-out total without multiplying by the
  measured coverage fraction; the decision quantity is exact
  whole-file bytes only (below), so coverage is already priced
  in and can never inflate the verdict.
- **Selector / side-info, fully charged:** one binary selector
  per eligible leaf over the menu {off, second-difference},
  arithmetic-coded at frozen uniform p = 1/2 per symbol, charged
  at its **actual coded byte cost** including flush/restart and
  byte-alignment padding — never assumed free, never charged
  only on leaves where the transform wins. Also charged: 1
  byte/file lane-present flag, any header/version bytes the
  variant adds, and all arithmetic flush costs. d[0] and d[1]
  are part of the exact-coded payload (not side-info) and are
  priced by exact coding. There are no coefficients, no learned
  parameters, no library, and no other side-info; if an
  implementation adds any, its bytes enter the ledger or the
  run is void. Admission is exact-size per eligible leaf:
  variant (transformed payload + selector share) admitted only
  if strictly smaller than the incumbent's exact size for the
  same span; ties keep the incumbent (off). The headline saving
  is incumbent exact total file bytes − variant exact total
  file bytes over the whole population, with an itemised ledger
  (payload, selector stream, flags/headers, flush/padding) that
  must reconcile to that difference exactly. Range precondition:
  |d[i]| ≤ 4·max|r|; the run amendment must confirm the
  incumbent entropy stack exact-codes the widened range (escape
  or wider alphabet) with its cost inside the exact size — if
  it cannot, the run is void, not approximated.
- **Matched control (mandatory):** identical machinery, charging,
  eligibility, menu size, and admission, but the transform is
  the first difference only (H94's kernel [1,−1]:
  e[0] = r[0], e[i] = r[i] − r[i−1]), selector symbol drawn from
  the same binary menu at the same frozen probabilities. The
  control preserves differencing, selector cost, and admission,
  and removes only the second differencing stage the claimed
  mechanism depends on. H190 must beat the control by
  > 18,082 B on held-out-33 **in addition to** clearing the
  headline gate; beating the incumbent but not the control is a
  kill of the claimed mechanism (generic differencing/admission
  effects, i.e. H94 territory, would be the explanation).
  Secondary diagnostic only (no gate): admitted-leaf fraction
  and mean |d| vs mean |r| on admitted leaves, reported to show
  whether wins come from slope-persistent leaves as claimed.
- **Thresholds (absolute bytes, frozen):** incumbent basis
  90,411,667 B (frozen held-out-33, e8 pin `2c671d4`).
  Kill ≤ **18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334));
  advance ≥ **45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335));
  strictly between is undecided. Thresholds are never recomputed
  as a percentage of a different total. Incumbent ambiguity
  carried from wave329–344: the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8 at
  `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately
  gated heavy run — before H190 runs, and must audit the named
  incumbent for any existing differencing stage that can already
  realise an equivalent second-difference coding. No saving may
  be claimed against an unnamed incumbent.
- **Data / splits:** real licence-verified audio only; no
  synthetic-only data and no synthetic training data (synthetic
  signals permitted solely for round-trip unit tests, never for
  any gate number). H190 has no trained parameters, so
  corpus-449 train-244 is unused unless a successor adds some;
  implementation sanity and any frozen-choice confirmation on
  validation-87 only, then **one** guarded held-out-33 shot;
  heldout-118 secondary must be same-sign for advance. Per-track
  savings, max single-track share, 16/24-bit and mono/stereo
  slices, and the admitted-leaf fraction reported as diagnostics
  only — no slice gates, no slice rescue. Changing the kernel,
  eligibility, charging, control, or thresholds after seeing
  held-out numbers creates a successor lane (H191+), never a
  rerun.
- **Decode determinism / cost:** reconstruction is exact integer
  recurrence r[0] = d[0], r[1] = r[0] + d[1],
  r[i] = d[i] + 2·r[i−1] − r[i−2], all in int64 intermediate
  arithmetic, no floating point, no rounding. Overflow surface:
  a shipped decoder must range-check reconstructed r[i] against
  the leaf's coded residual range and reject crafted frames that
  exceed it (fuzz required before any landing, not part of the
  trial verdict); the encoder-side |d| ≤ 4·max|r| bound above
  is the corresponding precondition. Decode cost: 2 integer
  adds and 1 shift (×2) per sample, i.e. **0 MACs/sample** in
  multiply terms, O(1) state (two previous samples), strictly
  causal, no lookahead, no added latency. No per-sample
  transformer anywhere. Encoder cost is the exact codings
  needed for admission (incumbent vs transform, plus control in
  the trial only); speed is not gating at this phase, cost is
  disclosed.
- **Confounds (stated pre-run):** (i) The incumbent predictor
  already removes most locally-linear structure, so the residual
  may carry little persistent slope for the second stage to
  centre; the incumbent audit above is mandatory. (ii) Noise
  amplification: on near-white residual the kernel multiplies
  variance (up to 6× uncorrelated) and widens the coded range
  4×, so most leaves should reject under exact admission and
  the selector charge is then pure overhead. (iii) The entropy
  contexts were tuned for natural residual history and now see
  second-difference history; context mismatch is part of the
  variant as worded and is priced by exact coding, but it can
  mask a real slope-centring gain (a context-retuned variant is
  a successor lane, not a rerun). (iv) Per-leaf admission
  overfits by design; charging + exact admission price this on
  the scored population itself, and the matched control prices
  the same freedom. (v) Multiple comparisons: H190 is one of
  190 lanes, so a lone advance is weak evidence until
  independently reproduced. (vi) Coverage: short-leaf
  populations cap the attainable saving before any mechanism
  effect (H15 lesson).
- **Modal outcome: kill.** The predictor stack already whitens
  the residual, H94's first-difference lane was the natural
  place for differencing gains to appear, and a charged selector
  per eligible leaf plus 4× range widening is a fixed price for
  a fixed kernel with no fitted parameters. The lane is still
  worth its one exact shot because the mechanism is absent from
  H1–H189 as worded, decode is causal and near-free with exact
  determinism, and the first-difference matched control makes
  the verdict attributable to the second stage specifically.
- **Status:** PREREGISTERED NOT RUN. No gain claimed, no verdict.
  Revisit only via the gated exact protocol above; a kill closes
  H190 as worded, and any revival is a successor lane.

## Checker

`python3 check.py` (this directory) — must exit 0. It verifies:
threshold arithmetic from 90,411,667 B; the 189-title prior chain
(H1–H189, no gaps/repeats, H189 present as preregistered not run,
H190 title not among them); H190 uniqueness (no `## H190` heading
in scratch reports outside this one); keyword hits in prior titles
exactly as stated above (`delta-of-delta`/`second-difference`/
`second difference` all 0); required preregistration wording
(NOT RUN, no gain, coverage, charged selector, matched control,
data splits, decode determinism/cost, confounds, modal kill);
and that REPORT.md and check.py exist in this directory. It runs
no experiment and measures no audio.
