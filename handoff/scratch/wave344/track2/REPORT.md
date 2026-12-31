# Wave344 track2 — H189 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` untouched by this lane:
no repo file edited, nothing compiled, encoded, or measured, nothing
landed or committed (freeze F2 respected). **No compression gain
claimed or measured.** This lane is PREREGISTERED NOT RUN, gated
behind form-2 / RAM and explicit authorization for a heavy exact
run. The experiment was not run in this wave.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total 90,411,667 B, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.

## Numbering / continuity check (done before writing)

1. Prior-title chain, 188 titles: `wave328/track-b/
   registry_h1_h138.tsv` (H1–H138), `wave328/track-b/REPORT.md`
   (H139–H142), `wave329/hseries/REPORT.md` (H143–H150),
   `wave330`–`wave338/track2/REPORT.md` (H151–H186, 4 each),
   `wave342/track2/REPORT.md` (H187), and
   `wave343/track2/REPORT.md` (H188). Count
   138 + 4 + 8 + 4×9 + 1 + 1 = **188**, numbering exactly
   H1–H188, no gaps or repeats (re-verified by `check.py`).
2. **H188 exists and is preregistered not run:** wave343 track2,
   "per-leaf second-stage residual-domain autoregressive whitening
   with transmitted quantized integer taps", status PREREGISTERED
   NOT RUN, no gain claimed. Continuity is therefore intact and
   **H189 is the next unused number**: the only prior occurrence
   of the string `H189` in scratch `wave3*/**/REPORT.md` is
   wave343's generic successor-lane wording "(H189+), never a
   rerun" — no `## H189` heading, title, or mechanism exists
   outside this report (asserted by `check.py`).
3. Keyword scan over the 188 prior titles (case-insensitive,
   re-verified by `check.py`): `stride` 0, `interleav` 0,
   `phase-major` 0, `decimation` 0. Closest priors, and why H189
   is distinct: H141 splits a leaf into even/odd polyphase
   subsequences (stride 2 only) and codes the odd subsequence
   through a charged interpolation kernel — it predicts values,
   it does not reorder the coded sequence; H116 is a fixed
   bit-reversed (van der Corput) scan order with no transmitted
   stride class; H92 mirrors sample order and H187 pairs samples
   with their time-mirror; H35 permutes by suffix sort
   (Burrows–Wheeler) and H59 codes sorted gaps plus a permutation
   rank; H130 permutes entropy *contexts*, not sample order;
   H127 splits periodic/aperiodic components by pitch. No prior
   lane reorders a leaf's residual samples phase-major under a
   charged per-leaf stride class from {3, 5, 7, 11} and
   exact-codes the reordered sequence with the incumbent stack
   unchanged.

## H189 — Component-decomposition: per-leaf charged stride-class phase-major reordering of the residual (stride in {3, 5, 7, 11}), reordered sequence exact-coded

- **Mechanism:** For an eligible residual leaf (per coded stream,
  in the coded mid/side domain as coded) of length N, the encoder
  may replace the natural sample order by a **phase-major order**
  for a stride s ∈ {3, 5, 7, 11}: the coded sequence is
  `r[0], r[s], r[2s], …` (phase 0), then `r[1], r[s+1], …`
  (phase 1), and so on through phase s−1, each phase in increasing
  index order, truncated at N (phase lengths differ by at most
  one; no padding samples are invented or coded). The reordered
  sequence is exact-coded with the incumbent entropy stack
  unchanged — same leaf boundaries, contexts, and menu; no
  predictor, coefficient, or value change of any kind; the
  multiset of coded values is identical, only their order (and
  hence which already-coded samples form each sample's trailing
  context history) changes. Rationale: where residual structure
  is quasi-periodic with period near s (or a divisor/multiple
  relation to it), phase-major order makes each sample's trailing
  context history phase-aligned predecessors — samples one period
  apart — instead of the interleaved phases natural order
  presents, so the incumbent contexts price same-phase continuity
  they otherwise cannot see. Stride 2 is deliberately excluded
  (that is H141's polyphase territory, as worded there).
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
- **Selector / side-info, fully charged:** one selector per
  eligible leaf over the 5-symbol menu {off, 3, 5, 7, 11},
  arithmetic-coded at frozen uniform p = 1/5 per symbol, charged
  at its **actual coded byte cost** including flush/restart and
  byte-alignment padding — never assumed free, never charged
  only on leaves where a stride wins. Also charged: 1 byte/file
  lane-present flag, any header/version bytes the variant adds,
  and all arithmetic flush costs. There are no coefficients, no
  learned parameters, no library, and no other side-info; if an
  implementation adds any, its bytes enter the ledger or the run
  is void. Admission is exact-size per eligible leaf: variant
  (reordered payload + selector share) admitted only if strictly
  smaller than the incumbent's exact size for the same span;
  ties keep the incumbent (off). The headline saving is
  incumbent exact total file bytes − variant exact total file
  bytes over the whole population, with an itemised ledger
  (payload, selector stream, flags/headers, flush/padding) that
  must reconcile to that difference exactly.
- **Matched control (mandatory):** identical machinery, charging,
  eligibility, menu size, and admission, but each leaf uses a
  fixed pseudo-random permutation of its N positions (seeded
  deterministically from N only, frozen in the run amendment,
  same seed rule for every leaf of that length) in place of the
  phase-major order, with the selector symbol still drawn from
  the same 5-symbol menu at the same frozen probabilities. The
  control preserves permutation, selector cost, value multiset,
  and admission, and destroys only the phase alignment the
  claimed mechanism depends on. H189 must beat the control by
  > 18,082 B on held-out-33 **in addition to** clearing the
  headline gate; beating the incumbent but not the control is a
  kill of the claimed mechanism (generic reordering/admission
  effects, not phase-major structure, would be the explanation).
  Secondary diagnostic only (no gate): the same phase-major
  order with phases emitted in reverse phase order, reported to
  show whether phase adjacency direction matters.
- **Thresholds (absolute bytes, frozen):** incumbent basis
  90,411,667 B (frozen held-out-33, e8 pin `2c671d4`).
  Kill ≤ **18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334));
  advance ≥ **45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335));
  strictly between is undecided. Thresholds are never recomputed
  as a percentage of a different total. Incumbent ambiguity
  carried from wave329–343: the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8 at
  `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately
  gated heavy run — before H189 runs, and must audit the named
  incumbent for any existing scan-order or polyphase stage that
  can already realise equivalent phase-major adjacency. No saving
  may be claimed against an unnamed incumbent.
- **Data / splits:** real licence-verified audio only; no
  synthetic-only data and no synthetic training data (synthetic
  signals permitted solely for round-trip unit tests, never for
  any gate number). H189 has no trained parameters, so
  corpus-449 train-244 is unused unless a successor adds some;
  implementation sanity and any frozen-choice confirmation on
  validation-87 only, then **one** guarded held-out-33 shot;
  heldout-118 secondary must be same-sign for advance. Per-track
  savings, max single-track share, 16/24-bit and mono/stereo
  slices, and the chosen-stride histogram reported as
  diagnostics only — no slice gates, no slice rescue. Changing
  the stride menu, eligibility, charging, control, or thresholds
  after seeing held-out numbers creates a successor lane
  (H190+), never a rerun.
- **Decode determinism / cost:** the permutation is a pure
  function of (N, s), both known to the decoder (N from the leaf
  header as coded, s from the charged selector); reconstruction
  is exact by inverse permutation — decoded values are scattered
  back to their natural indices, no arithmetic on values at all,
  no floating point, no rounding, no overflow surface beyond
  index bounds, which a shipped decoder must range-check against
  N and reject crafted frames that exceed them (fuzz required
  before any landing, not part of the trial verdict). Decode
  cost: **0 MACs/sample**, O(N) index arithmetic and one leaf
  buffer (the leaf is already buffered for exact coding), no
  lookahead beyond the leaf, no added latency beyond the leaf.
  No per-sample transformer anywhere. Encoder cost is the exact
  codings needed for admission (incumbent vs each menu stride,
  plus control in the trial only); speed is not gating at this
  phase, cost is disclosed.
- **Confounds (stated pre-run):** (i) Phase-major order destroys
  natural lag-1 adjacency: short-lag residual correlation the
  incumbent contexts exploit is exactly what reordering removes,
  and it may outweigh any phase-aligned gain. (ii) Quasi-periodic
  structure is already targeted by the incumbent predictor and
  by prior lanes (H4 long-lag taps, H127 pitch-synchronous split,
  H151 comb generation), so the residual may carry little
  period-s structure left to expose; the incumbent audit above
  is mandatory. (iii) The entropy contexts were tuned for
  natural-order history and now see phase-major history; context
  mismatch is part of the variant as worded and is priced by
  exact coding, but it can mask a real phase-alignment gain (a
  context-retuned variant is a successor lane, not a rerun).
  (iv) Per-leaf stride choice overfits by design; charging +
  exact admission price this on the scored population itself,
  but the 5-symbol menu is small, so selection bias is bounded
  and the matched control prices the same freedom. (v) Multiple
  comparisons: H189 is one of 189 lanes, so a lone advance is
  weak evidence until independently reproduced. (vi) Coverage:
  short-leaf populations cap the attainable saving before any
  mechanism effect (H15 lesson).
- **Modal outcome: kill.** Natural-order lag-1 context adjacency
  is load-bearing for the incumbent entropy stack, the predictor
  already removes most period-s structure before the residual is
  coded, and a charged selector per eligible leaf is a fixed
  price for reordering alone. The lane is still worth its one
  exact shot because the mechanism is absent from H1–H188,
  decode is 0 MACs/sample with exact determinism, and the
  pseudo-random-permutation control makes the verdict
  attributable.
- **Status:** PREREGISTERED NOT RUN. No gain claimed, no verdict.
  Revisit only via the gated exact protocol above; a kill closes
  H189 as worded, and any revival is a successor lane.

## Checker

`python3 check.py` (this directory) — must exit 0. It verifies:
threshold arithmetic from 90,411,667 B; the 188-title prior chain
(H1–H188, no gaps/repeats, H188 present as preregistered not run,
H189 title not among them); H189 uniqueness (no `## H189` heading
in scratch reports outside this one); keyword hits in prior titles
exactly as stated above (`stride`/`interleav`/`phase-major`/
`decimation` all 0); required preregistration wording
(NOT RUN, no gain, coverage, charged selector, matched control,
data splits, decode determinism/cost, confounds, modal kill);
and that REPORT.md and check.py exist in this directory. It runs
no experiment and measures no audio.
