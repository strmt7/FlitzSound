# Wave346 track2 — H191 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY for this
lane: no repo file edited, nothing landed or committed, nothing
compiled, encoded, trained, or measured. **No compression gain
claimed or measured. The experiment was not run in this wave.**
Status: **PREREGISTERED NOT RUN**, gated behind form-2 / RAM and
explicit authorization for a heavy exact run.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total 90,411,667 B, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.

## Numbering / duplication check (done before writing)

Prior H titles H1–H190 form a continuous chain (registry
`wave328/track-b/registry_h1_h138.tsv` for H1–H138, then the
wave328–345 track2/hseries reports through H190 in
`wave345/track2/REPORT.md`). A grep for `H191` under
`wave34*/` found only generic successor wording "(H191+), never
a rerun" in the H190 report — no H191 heading, title, or
mechanism. **H191 is therefore the next free number and is used
as assigned; no renumbering was needed.** Keyword scan over the
190 prior titles (case-insensitive): `boustrophedon` 0 hits,
`subblock` 0 hits. Closest priors are differentiated below.

## H191 — Component-decomposition: per-leaf charged boustrophedon (alternate-subblock reversal) residual scan, fixed 128-sample subblocks, reordered sequence exact-coded

- **Mechanism:** For an eligible residual leaf (per coded stream,
  in the coded mid/side domain as coded) of length N, partition
  the residual samples r[0..N−1] into consecutive fixed subblocks
  of 128 samples (the last subblock may be shorter). The encoder
  may replace the coded sequence by its boustrophedon scan:
  even-indexed subblocks (0, 2, 4, …) are emitted in forward
  order, odd-indexed subblocks (1, 3, 5, …) are emitted in exact
  reverse sample order (a final partial odd subblock of length
  ≥ 2 is likewise reversed; a length-1 partial subblock is
  unchanged by reversal). No sample value changes — this is a
  pure permutation of the coded sequence. The reordered sequence
  is exact-coded with the incumbent entropy stack unchanged:
  same leaf boundaries, contexts, and menu; no predictor,
  coefficient, or value change. Rationale: residual structure is
  time-asymmetric (fast attacks, slower decays; onset transients
  followed by ringing tails), so the local trend direction the
  entropy contexts see in a decay-dominated stretch is the
  mirror of an attack-dominated one. Reversing alternate
  subblocks presents half the leaf to the contexts with trend
  direction flipped at a fixed, decoder-known cadence, which
  may price better where the incumbent contexts are effectively
  tuned to one trend polarity; where the residual is already
  white or trend-symmetric, the permutation only destroys
  genuine causal adjacency at subblock boundaries and inside
  reversed subblocks, which is exactly why admission is
  exact-size per leaf and the modal outcome is kill.
- **Why distinct:** H190 is a per-leaf charged second-difference
  (delta-of-delta) residual transform, fixed kernel [1,−2,1] —
  it changes every sample value arithmetically and is strictly
  causal; H191 changes no values, is a fixed permutation, and
  its only effect is the order (hence context history) in which
  unchanged samples are presented. H14 (time-reversed causal
  leaf) and H92 (mirrored reverse-sample-order bitplane scan)
  reverse the whole leaf/scan uniformly; H191 reverses only
  alternate 128-sample subblocks, leaving half the leaf forward,
  and must additionally beat a matched reverse-every-subblock
  control (below), so any advance is evidence for alternation
  specifically, not for reversal in general. H116 is bit-reversed
  (van der Corput) sample order — a global bit-reversal
  permutation, not contiguous-subblock reversal. H187 is a
  time-mirror palindromic pair decomposition (mirror-mean /
  mirror-difference components coded separately — values change,
  two components); H191 has one component and no arithmetic.
  H189 is a charged stride-class phase-major reordering (stride
  in {3, 5, 7, 11}) — a decimation-phase permutation that
  separates samples by index modulo stride; H191 preserves
  contiguity within each 128-sample subblock and only flips
  direction. Closed negatives are not reopened: this is not
  pooled/library compression (closed at scale, charged
  negative), not D1 non-causal FIR (rejected below kill gate;
  H191 has no predictor at all), not h64 (failed guarded gate;
  no trained model here), and not a per-sample transformer
  (binding MACs/sample constraint; decode is a buffer reversal,
  below).
- **Eligibility / coverage (H15 lesson applied):** eligible =
  leaf length N ≥ 512 samples (at least four subblocks, so at
  least two are reversed; below that the permutation is too
  small to price its selector). Ineligible leaves are coded by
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
  per eligible leaf over the menu {off, boustrophedon},
  arithmetic-coded at frozen uniform p = 1/2 per symbol, charged
  at its **actual coded byte cost** including flush/restart and
  byte-alignment padding — never assumed free, never charged
  only on leaves where the permutation wins. Also charged: 1
  byte/file lane-present flag, any header/version bytes the
  variant adds, and all arithmetic flush costs. The subblock
  size (128) and the alternation phase (odd subblocks reversed)
  are frozen constants of the lane, not signalled; if an
  implementation signals them or adds any other side-info, its
  bytes enter the ledger or the run is void. Admission is
  exact-size per eligible leaf: variant (permuted payload +
  selector share) admitted only if strictly smaller than the
  incumbent's exact size for the same span; ties keep the
  incumbent (off). The headline saving is incumbent exact total
  file bytes − variant exact total file bytes over the whole
  population, with an itemised ledger (payload, selector stream,
  flags/headers, flush/padding) that must reconcile to that
  difference exactly. There are no coefficients, no learned
  parameters, no library, and no range widening (values are
  unchanged, so the incumbent alphabet suffices by construction).
- **Matched control (mandatory):** identical machinery, charging,
  eligibility, menu size, and admission, but the permutation
  reverses **every** 128-sample subblock (even and odd alike),
  selector symbol drawn from the same binary menu at the same
  frozen probabilities. The control preserves subblock reversal,
  boundary-adjacency destruction, selector cost, and admission
  freedom, and removes only the alternation the claimed
  mechanism depends on. H191 must beat the control by
  > 18,082 B on held-out-33 **in addition to** clearing the
  headline gate; beating the incumbent but not the control is a
  kill of the claimed mechanism (generic reversal/admission
  effects, i.e. H14/H92 territory, would be the explanation).
  Secondary diagnostic only (no gate): admitted-leaf fraction
  and the share of admitted leaves whose odd subblocks carry
  decay-dominated (falling-envelope) residual energy, reported
  to show whether wins come from trend-asymmetric leaves as
  claimed.
- **Exact protocol / thresholds (absolute bytes, frozen):**
  incumbent basis 90,411,667 B (frozen held-out-33, e8 pin
  `2c671d4`). Kill ≤ **18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334));
  advance ≥ **45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335));
  strictly between is undecided. Thresholds are never recomputed
  as a percentage of a different total. Incumbent ambiguity
  carried from wave329–345: the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8 at
  `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately
  gated heavy run — before H191 runs, and must audit the named
  incumbent for any existing scan-order stage that can already
  realise an equivalent alternate-subblock reversal. No saving
  may be claimed against an unnamed incumbent.
- **Data / splits:** real licence-verified audio only; no
  synthetic-only data and no synthetic training data (synthetic
  signals permitted solely for round-trip unit tests, never for
  any gate number). H191 has no trained parameters, so
  corpus-449 train-244 is unused unless a successor adds some;
  implementation sanity and any frozen-choice confirmation on
  validation-87 only, then **one** guarded held-out-33 shot;
  heldout-118 secondary must be same-sign for advance. Per-track
  savings, max single-track share, 16/24-bit and mono/stereo
  slices, and the admitted-leaf fraction reported as diagnostics
  only — no slice gates, no slice rescue. Changing the subblock
  size, alternation phase, eligibility, charging, control, or
  thresholds after seeing held-out numbers creates a successor
  lane (H192+), never a rerun.
- **Decode determinism / cost:** the permutation is its own
  inverse: applying the same alternate-subblock reversal to the
  decoded sequence restores r[0..N−1] exactly, in integer sample
  space with no arithmetic on values, no floating point, no
  rounding. A shipped decoder must range-check the selector and
  leaf length against the frame header and reject crafted frames
  whose declared length disagrees with the decoded sample count
  (fuzz required before any landing, not part of the trial
  verdict). Decode cost: one 128-sample buffer reversal per odd
  subblock, i.e. **0 MACs/sample**, O(128) state, no lookahead
  beyond the current subblock (≤ 127 samples of added latency
  within a leaf, disclosed; leaves are already independently
  decodable frames). No per-sample transformer anywhere.
  Encoder cost is the exact codings needed for admission
  (incumbent vs permuted, plus control in the trial only);
  speed is not gating at this phase, cost is disclosed.
- **Risks / confounds (stated pre-run):** (i) The incumbent
  predictor already whitens the residual, so trend-polarity
  asymmetry may be too weak for scan order to matter; the
  incumbent audit above is mandatory. (ii) Reversal destroys
  true causal adjacency: inside reversed subblocks every
  context history is time-flipped, and at each subblock boundary
  the coded neighbours are up to 127 samples apart in true
  time — on near-white residual this is pure loss, most leaves
  should reject under exact admission, and the selector charge
  is then pure overhead. (iii) The entropy contexts were tuned
  for forward residual history and now see flipped history on
  half the leaf; context mismatch is part of the variant as
  worded and is priced by exact coding, but it can mask a real
  trend-polarity gain (a context-retuned or phase-shifted
  variant is a successor lane, not a rerun). (iv) Per-leaf
  admission overfits by design; charging + exact admission
  price this on the scored population itself, and the matched
  control prices the same freedom. (v) Multiple comparisons:
  H191 is one of 191 lanes, so a lone advance is weak evidence
  until independently reproduced. (vi) Coverage: short-leaf
  populations cap the attainable saving before any mechanism
  effect (H15 lesson). (vii) The fixed 128-sample cadence is
  arbitrary relative to musical event durations; a null result
  kills this cadence as worded, not every scan-order idea.
- **Modal outcome: kill.** The predictor stack already whitens
  the residual, whole-leaf reversal lanes (H14/H92) were the
  natural place for reversal gains to appear, and a charged
  selector per eligible leaf is a fixed price for a fixed
  permutation with no fitted parameters. The lane is still
  worth its one exact shot because the mechanism is absent from
  H1–H190 as worded, decode is near-free with exact determinism,
  and the reverse-every-subblock matched control makes the
  verdict attributable to alternation specifically.
- **Status / revisit conditions:** PREREGISTERED NOT RUN. No gain
  claimed, no verdict. Revisit only via the gated exact protocol
  above, once form-2 / RAM gating clears and a heavy exact run
  is explicitly authorized, with the incumbent named in a run
  amendment first. A kill closes H191 as worded; any revival
  (different subblock size, phase, context retuning, or
  value-changing variant) is a successor lane (H192+), never a
  rerun. An undecided result may be revisited only with a
  pre-registered larger-population exact run on licence-verified
  data not used for the first shot, at the same frozen gates.

## Checker

`python3 check.py` (this directory) — must exit 0. It verifies:
this file exists; the frozen baseline 90,411,667 B and gates
18,082 B / 45,206 B are present with correct arithmetic; the
NOT RUN status wording is present; and the H191 heading is
present. It runs no experiment and measures no audio.
