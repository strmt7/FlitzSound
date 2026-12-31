# Wave343 track2 — H188 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` untouched by this lane:
no repo file edited, nothing compiled, encoded, or measured, nothing
landed or committed. **No compression gain claimed or measured.**
This lane is PREREGISTERED NOT RUN, gated behind form-2 / RAM and
explicit authorization for a heavy exact run. The experiment was not
run in this wave.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total 90,411,667 B, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.

## Numbering / continuity check (done before writing)

1. Prior-title chain, 187 titles: `wave328/track-b/
   registry_h1_h138.tsv` (H1–H138), `wave328/track-b/REPORT.md`
   (H139–H142), `wave329/hseries/REPORT.md` (H143–H150),
   `wave330`–`wave338/track2/REPORT.md` (H151–H186, 4 each), and
   `wave342/track2/REPORT.md` (H187). Count
   138 + 4 + 8 + 4×9 + 1 = **187**, numbering exactly H1–H187,
   no gaps or repeats (re-verified by `check.py`).
2. **H187 exists and is preregistered not run:** wave342 track2,
   "per-leaf time-mirror (palindromic) pair decomposition of the
   residual", status PREREGISTERED NOT RUN, no gain claimed
   (also recorded in `wave342/SUMMARY.md` track 2). Waves 339–341
   added no new H lane (wave340 amended H14, wave341 amended H15,
   per the H187 report). Continuity is therefore intact and
   **H188 is the next unused number**: no `## H188` heading exists
   in any scratch `wave*/track*/REPORT.md` outside this report
   (asserted by `check.py`).
3. Keyword scan over the 187 prior titles (case-insensitive,
   re-verified by `check.py`): `whiten` 0, `second-stage` 0,
   `residual-domain` 0. Closest priors, and why H188 is distinct:
   H3 refines the transmitted **signal-domain** LPC
   backward-adaptively (decoder-derived, no transmitted residual
   taps); H12 is a signal-domain autocorrelation LPC candidate;
   H94 is a single fixed first-difference of the residual
   (tap fixed at lag 1, nothing transmitted); H74 uses trailing
   lag-1 residual correlation as an entropy **context** only and
   predicts nothing; H20 permutes the order of existing cascade
   stages and H106–H114 read final-cascade-stage statistics as
   contexts — none adds a transmitted-coefficient predictor
   operating on the residual sequence itself. H187 pairs samples
   with their time-mirror; it predicts nothing. No prior lane
   codes a second-stage residual-domain autoregressive innovation
   with per-leaf transmitted quantized taps.

## H188 — Component-decomposition: per-leaf second-stage residual-domain autoregressive whitening with transmitted quantized integer taps, selector and coefficients charged, innovation exact-coded

- **Mechanism:** For an eligible residual leaf (per coded stream,
  in the coded mid/side domain as coded), replace the residual
  sequence `r[t]` by its innovation under a fixed order-4
  autoregressive model **of the residual itself**:
  `e[t] = r[t] − rhat[t]`, where
  `rhat[t] = floor_div(C1·r[t−1] + C2·r[t−2] + C3·r[t−3] +
  C4·r[t−4] + 64, 128)`, `Ck` are transmitted signed integers in
  [−128, 127] (Q7 taps, step 1/128), `floor_div` is mathematical
  floor division (not C++ truncating division) for possibly
  negative numerators, and `r[t] = 0` for `t < 0` within the leaf
  (zero initial state, no cross-leaf state; the first four
  samples are coded by the same formula). The `e` stream is
  exact-coded with the incumbent entropy stack unchanged — same
  leaf boundaries, contexts, and menu; no other change.
  Rationale: the incumbent signal predictor is menu/quantization
  constrained per leaf, so its residual need not be white;
  residual autocorrelation left by that constraint is structure
  the entropy stack can only price as context, whereas a
  4-tap residual-domain predictor removes it from the coded
  sequence itself. The encoder may choose any `C` in
  [−128, 127]^4 per eligible leaf (search procedure and budget
  frozen in the run amendment before any held-out data is seen,
  sanity-checked on validation-87 only); per-leaf choice is
  priced by the charged coefficients and exact-size admission
  below, so search freedom cannot inflate the verdict.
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
- **Selector / side-info, fully charged:** one selector bit per
  eligible leaf (whitening on/off), arithmetic-coded at frozen
  p = 1/2, charged at its **actual coded byte cost** including
  flush/restart and byte-alignment padding — never assumed free,
  never charged only on leaves where it wins. If on: exactly
  4 coefficient bytes (one raw byte per `Ck`, in lag order),
  charged at actual byte cost in the same ledger. Also charged:
  1 byte/file lane-present flag, any header/version bytes the
  variant adds, and all arithmetic flush costs. There are no
  learned parameters, no library, and no other side-info; if an
  implementation adds any, its bytes enter the ledger or the run
  is void. Admission is exact-size per eligible leaf: variant
  (innovation payload + selector share + coefficient bytes)
  admitted only if strictly smaller than the incumbent's exact
  size for the same span; ties keep the incumbent. The headline
  saving is incumbent exact total file bytes − variant exact
  total file bytes over the whole population, with an itemised
  ledger (payload, selector stream, coefficient bytes,
  flags/headers, flush/padding) that must reconcile to that
  difference exactly.
- **Matched control (mandatory):** identical machinery, charging,
  eligibility, and admission, but each leaf uses the variant's
  chosen coefficients **lag-reversed** (C4, C3, C2, C1) with no
  re-optimization. The control preserves coefficient magnitudes,
  coefficient/selector cost, and innovation coding, and destroys
  only the lag assignment that the claimed mechanism depends on.
  H188 must beat the control by > 18,082 B on held-out-33 **in
  addition to** clearing the headline gate; beating the incumbent
  but not the control is a kill of the claimed mechanism (generic
  coefficient overhead/admission effects, not residual-domain
  autoregressive structure, would be the explanation). Secondary
  diagnostic only (no gate): previous-eligible-leaf coefficients
  applied stale, reported to show whether per-leaf transmission
  itself earns its 4 bytes/leaf or a backward-adaptive successor
  would suffice.
- **Thresholds (absolute bytes, frozen):** incumbent basis
  90,411,667 B (frozen held-out-33, e8 pin `2c671d4`).
  Kill ≤ **18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334));
  advance ≥ **45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335));
  strictly between is undecided. Thresholds are never recomputed
  as a percentage of a different total. Incumbent ambiguity
  carried from wave329–342: the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8 at
  `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately
  gated heavy run — before H188 runs, and must audit the named
  incumbent's predictor cascade for any existing stage that can
  already realise equivalent residual-domain taps. No saving may
  be claimed against an unnamed incumbent.
- **Data / splits:** real licence-verified audio only; no
  synthetic-only data and no synthetic training data (synthetic
  signals permitted solely for round-trip unit tests, never for
  any gate number). H188 has no trained parameters, so
  corpus-449 train-244 is unused unless a successor adds some;
  implementation sanity, encoder-search freeze, and any
  frozen-choice confirmation on validation-87 only, then **one**
  guarded held-out-33 shot; heldout-118 secondary must be
  same-sign for advance. Per-track savings, max single-track
  share, 16/24-bit and mono/stereo slices reported as
  diagnostics only — no slice gates, no slice rescue. Changing
  order, tap quantization, rounding, eligibility, charging,
  control, or thresholds after seeing held-out numbers creates
  a successor lane (H189+), never a rerun.
- **Decode determinism / cost:** integer arithmetic only, no
  floating point anywhere in encode or decode of this lane.
  Reconstruction is exact by construction: the decoder computes
  the identical `rhat[t]` from already-decoded `r[t−1..t−4]`
  (same transmitted `Ck`, same `floor_div`, same zero initial
  state) and recovers `r[t] = e[t] + rhat[t]`, regardless of
  rounding. Overflow: |Ck| ≤ 128 and four taps bound the
  numerator by 512·max|r| + 64, exact in int64 for any 32-bit
  residual; a shipped decoder must additionally range-check
  reconstructed `r[t]` against the format's residual bounds and
  reject crafted frames that exceed them (fuzz required before
  any landing, not part of the trial verdict). Decode cost:
  **4 integer MACs/sample** plus one shift-equivalent floor
  division by 128, O(1) state (4 previous residuals), no
  lookahead, no added latency. No per-sample transformer
  anywhere. Encoder search cost is the exact codings needed for
  admission (incumbent vs variant, plus control in the trial
  only) on top of the frozen coefficient search; speed is not
  gating at this phase, cost is disclosed.
- **Confounds (stated pre-run):** (i) Equivalence — signal LPC
  followed by residual-domain AR is a longer signal predictor
  with constrained coefficients, so any gain may only price the
  incumbent menu/quantization constraint, and a future incumbent
  menu change could absorb it; the cascade audit above is
  mandatory. (ii) The incumbent residual may already be near
  white, in which case 4 coefficient bytes + selector per
  eligible leaf is pure overhead and admission rejects almost
  everywhere. (iii) The entropy contexts were tuned for `r`
  history and now see `e` history; context mismatch is part of
  the variant as worded and is priced by exact coding, but it
  can mask a real whitening gain (a context-retuned variant is
  a successor lane, not a rerun). (iv) Encoder coefficient
  search overfits per leaf by design; charging + exact
  admission price this on the scored population itself, but
  search-budget differences between validation-87 and held-out
  would confound comparability, hence the frozen search.
  (v) Multiple comparisons: H188 is one of 188 lanes, so a lone
  advance is weak evidence until independently reproduced.
  (vi) Coverage: short-leaf populations cap the attainable
  saving before any mechanism effect (H15 lesson).
- **Modal outcome: kill.** The incumbent cascade already spends
  predictor complexity where residual autocorrelation is largest,
  the equivalence confound caps the headroom at the menu/
  quantization slack, and 4 charged coefficient bytes plus a
  selector bit per eligible leaf is a high fixed price for a
  second-order effect. The lane is still worth its one exact
  shot because the mechanism is absent from H1–H187, decode is
  4 integer MACs/sample with exact determinism, and the
  lag-reversed control makes the verdict attributable.
- **Status:** PREREGISTERED NOT RUN. No gain claimed, no verdict.
  Revisit only via the gated exact protocol above; a kill closes
  H188 as worded, and any revival is a successor lane.

## Checker

`python3 check.py` (this directory) — must exit 0. It verifies:
threshold arithmetic from 90,411,667 B; the 187-title prior chain
(H1–H187, no gaps/repeats, H187 present as preregistered not run,
H188 title not among them); H188 uniqueness (no `## H188` heading
in scratch reports outside this one); keyword hits in prior titles
exactly as stated above (`whiten`/`second-stage`/
`residual-domain` all 0); required preregistration wording
(NOT RUN, no gain, coverage, charged selector and coefficients,
matched control, data splits, decode determinism/cost, confounds,
modal kill); and that REPORT.md and check.py exist in this
directory. It runs no experiment and measures no audio.
