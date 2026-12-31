# Wave342 track2 — H187 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` read-only at HEAD
`feda993`; no repo file edited, nothing compiled, encoded, or
measured. **No compression gain claimed or measured.** This lane is
PREREGISTERED NOT RUN, gated behind form-2 / RAM and explicit
authorization for a heavy exact run.

Held-out standing (unchanged, context only): frozen held-out 33/33,
total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG, **NOT SOTA**.

## Numbering / duplicate check (done before writing)

1. Prior-title chain, 186 titles: `wave328/track-b/
   registry_h1_h138.tsv` (H1–H138), `wave328/track-b/REPORT.md`
   (H139–H142), `wave329/hseries/REPORT.md` (H143–H150), and
   `wave330`–`wave338/track2/REPORT.md` (H151–H186, 4 each).
   Count 138 + 4 + 8 + 4×9 = **186**, numbering exactly H1–H186,
   no gaps or repeats (re-verified by `check.py`).
2. **H187 is the next unused number.** The only prior occurrence of
   the string `H187` in `wave*/track*/REPORT.md` is wave338's
   generic successor-lane wording "(H187+), never a rerun" — no
   H187 heading, title, or mechanism exists. Waves 339–341 added
   no new H lane (wave340 amended H14, wave341 amended H15).
   `check.py` asserts no `## H187` heading exists in any scratch
   `wave*/track*/REPORT.md` outside this report.
3. Keyword scan over the 186 prior titles (case-insensitive,
   re-verified by `check.py`): `palindrom` 0, `time-mirror` 0;
   `mirror` hits only H45 (next-sample higher-bit magnitude
   mirror second model) and H92 (mirrored reverse-sample-order
   bitplane entropy **scan order**); `symmetry` hits only H41/H76
   (mass/cubic-**asymmetry context** buckets). Closest priors,
   and why H187 is distinct: H68 integer Haar lifting pairs
   **adjacent** residuals (i, i+1); H92 reverses scan order but
   pairs nothing; H155 pair-rotation rotates residual pairs by a
   charged angle class; H173 copies an earlier segment with
   channels swapped; H177 copies an earlier segment in reverse
   order. None pairs sample i with its **within-leaf time-mirror**
   N−1−i and codes the reversible sum/difference components.

## H187 — Component-decomposition: per-leaf time-mirror (palindromic) pair decomposition of the residual, selector charged, mirror-mean and mirror-difference components exact-coded separately

- **Mechanism:** For an eligible residual leaf of even length N
  (per channel, in the coded mid/side domain as coded), pair
  sample a = r[i] with its time-mirror b = r[N−1−i] for
  i = 0..N/2−1. Reversible integer lifting, exact for all
  integers: d = a − b; m = b + floor(d/2). Inverse:
  b = m − floor(d/2); a = b + d. The m stream (all pairs, in pair
  order) then the d stream are exact-coded with the incumbent
  entropy stack unchanged; no other predictor, context, or menu
  change. Rationale: a linear residual trend maps to a constant
  m component (trend absorbed with no charged coefficients,
  unlike H135/H172), and any envelope/periodicity component
  symmetric about the leaf centre concentrates in m while d
  stays small; asymmetric content pays full price in d, which
  the exact-size admission below rejects leaf by leaf.
- **Eligibility / coverage (H15 lesson, wave341, applied):**
  eligible = even N ≥ 256. Ineligible leaves (odd or short) are
  coded by the incumbent unchanged, carry no selector, and can
  contribute no saving. Coverage must be reported three ways —
  eligible leaves / all leaves, eligible samples / all samples,
  eligible incumbent bytes / total incumbent bytes — on every
  population scored. No per-eligible-leaf or per-sample rate may
  be extrapolated to the held-out total without multiplying by
  the measured coverage fraction; the decision quantity is exact
  whole-file bytes only (below), so coverage is already priced
  in and can never inflate the verdict.
- **Selector / side-info, fully charged:** one selector bit per
  eligible leaf (mirror decomposition on/off), arithmetic-coded
  at frozen p = 1/2, charged at its **actual coded byte cost**
  including flush/restart and byte-alignment padding — never
  assumed free, never charged only on leaves where it wins.
  Also charged: 1 byte/file lane-present flag, any header/version
  bytes the variant adds, and all arithmetic flush costs. There
  are no learned parameters, no library, and no other side-info;
  if an implementation adds any, its bytes enter the ledger or
  the run is void. Admission is exact-size per eligible leaf:
  variant (payload + its selector share) admitted only if
  strictly smaller than the incumbent's exact size for the same
  span; ties keep the incumbent. The headline saving is
  incumbent exact total file bytes − variant exact total file
  bytes over the whole population, with an itemised ledger
  (payload, selector stream, flags/headers, flush/padding) that
  must reconcile to that difference exactly.
- **Matched control (mandatory):** identical machinery, charging,
  eligibility, and admission, but pairing r[i] with r[π(i)] for a
  single frozen pseudo-random permutation π of the leaf (seed
  fixed in the run amendment before any data is seen). The
  control destroys time-mirror structure while preserving pair
  count, component count, and selector cost. H187 must beat the
  control by > 18,082 B on held-out-33 **in addition to**
  clearing the headline gate; beating the incumbent but not the
  control is a kill of the claimed mechanism (generic pairing,
  not mirror symmetry, would be the explanation).
- **Thresholds (absolute bytes, frozen):** incumbent basis
  90,411,667 B (frozen held-out-33, e8 pin `2c671d4`).
  Kill ≤ **18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334));
  advance ≥ **45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335));
  strictly between is undecided. Thresholds are never recomputed
  as a percentage of a different total. Incumbent ambiguity
  carried from wave329–338: the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8 at
  `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately
  gated heavy run — before H187 runs. No saving may be claimed
  against an unnamed incumbent.
- **Data / splits:** real licence-verified audio only; no
  synthetic-only data and no synthetic training data (synthetic
  signals permitted solely for round-trip unit tests, never for
  any gate number). H187 has no trained parameters, so
  corpus-449 train-244 is unused unless a successor adds some;
  implementation sanity and any frozen-choice confirmation on
  validation-87 only, then **one** guarded held-out-33 shot;
  heldout-118 secondary must be same-sign for advance. Per-track
  savings, max single-track share, 16/24-bit and mono/stereo
  slices reported as diagnostics only — no slice gates, no slice
  rescue. Changing eligibility, pairing, stream order, selector
  coding, control, or thresholds after seeing held-out numbers
  creates a successor lane (H188+), never a rerun.
- **Decode cost:** ~1.5 integer ops/sample (one subtract, one
  shift, one add per pair), **0 MACs/sample**, no lookahead
  beyond the leaf (the whole leaf is already buffered; mirror
  pairing adds no latency beyond existing leaf buffering) and
  O(N) leaf buffer already present. No per-sample transformer
  anywhere. Encoder search cost is two exact codings per
  eligible leaf (incumbent vs variant, plus control in the trial
  only); speed is not gating at this phase, cost is disclosed.
- **Modal outcome: kill.** Sample-exact mirror symmetry in real
  residuals is rare; the trend-absorption effect is largely
  already priced by the incumbent predictor/trend handling, and
  the selector bit per eligible leaf plus d-stream cost on
  asymmetric leaves likely eats the symmetric-leaf wins. The
  lane is still worth its one exact shot because the mechanism
  is absent from H1–H186, decode is nearly free, and the
  shuffled-pairing control makes the verdict attributable.
- **Status:** PREREGISTERED NOT RUN. No gain claimed, no verdict.
  Revisit only via the gated exact protocol above; a kill closes
  H187 as worded, and any revival is a successor lane.

## Checker

`python3 check.py` (this directory) — must exit 0. It verifies:
threshold arithmetic from 90,411,667 B; the 186-title prior chain
(H1–H186, no gaps/repeats, H187 title not among them); H187
uniqueness (no `## H187` heading in scratch reports outside this
one); keyword hits in prior titles exactly as stated above
(`palindrom`/`time-mirror` 0, `mirror` = H45/H92 only,
`symmetry` = H41/H76 only); and required preregistration wording
(NOT RUN, no gain, coverage, charged selector, matched control,
data splits, decode cost, modal kill).
