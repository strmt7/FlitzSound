# Wave347 track2 — H192 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY for this
lane: no repo file edited, nothing landed or committed, nothing
compiled, encoded, trained, or measured. **No compression gain
claimed or measured. The experiment was not run in this wave.**
Status: **PREREGISTERED NOT RUN**, gated behind form-2 / RAM and
explicit authorization for a heavy exact run.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total 90,411,667 B, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.
No gain claimed waves 199–346.

## Numbering / duplication check (done before writing)

Prior H titles form a continuous chain through H191
(`wave346/track2/H191_PREREG.md`: per-leaf charged boustrophedon
alternate-128-subblock reversal scan, NOT RUN; registry
`wave328/track-b/registry_h1_h138.tsv` for H1–H138, then
wave328–346 track2/hseries reports through H191). A grep for
`H192` under `~/workspace/flitzsound-work/` (Markdown) found only
generic successor wording "(H192+), never a rerun" in the H191
prereg — no H192 heading, title, or mechanism. **H192 is
therefore the next free number and is used as assigned; no
renumbering was needed.** Keyword scan over prior titles:
`xor` 0 hits, `bitwise` 0 hits; a full-text grep for `\bxor\b`
over wave328–346 reports found only "multiply-xor" describing
the H142 hash, not a transform lane. Closest priors are
differentiated below.

## H192 — Component-decomposition: per-leaf charged previous-residual XOR-delta transform in zigzag domain, transformed sequence exact-coded

- **Hypothesis / mechanism:** For an eligible residual leaf (per
  coded stream, in the coded mid/side domain as coded) of length
  N, with signed residual samples r[0..N−1], define the zigzag
  map z(r) = 2r for r ≥ 0 and z(r) = −2r−1 for r < 0. The
  encoder may replace the coded sequence by s[0..N−1] where
  c[0] = z(r[0]), c[i] = z(r[i]) XOR z(r[i−1]) for i ≥ 1
  (bitwise exclusive-or, lag exactly 1), and s[i] is the inverse
  zigzag of c[i] (s = c/2 for even c, s = −(c+1)/2 for odd c),
  so s is a signed sequence coded by the incumbent entropy stack
  unchanged: same leaf boundaries, contexts, and menu; no
  predictor, coefficient, or sample-order change. Rationale:
  the incumbent bitplane stack prices significance plane by
  plane; where consecutive residuals persist in sign and dyadic
  magnitude tier, their zigzag codes share identical high bits,
  so the XOR cancels those high planes exactly to zero and
  concentrates significance in low planes — a borrow-free,
  plane-aligned cancellation that arithmetic differencing does
  not perform (a borrow chain can flip many planes for a unit
  arithmetic step). Conversely, crossing a dyadic boundary
  (e.g. r = 1023 → 1024) makes the XOR large where the
  arithmetic difference is 1, and sign flips at large magnitude
  likewise blow up; where the residual is already white the
  transform only re-randomises values. That asymmetry is
  exactly why admission is exact-size per leaf and the modal
  outcome is kill. Worked example (definition check only, no
  audio, no gate number): r = [0, 1, −1, 1023, 1024, −1024]
  gives z = [0, 2, 1, 2046, 2048, 2047],
  c = [0, 2, 3, 2047, 4094, 4095],
  s = [0, 1, −2, −1024, 2047, −2048] — note the last three
  values exhibit the dyadic-boundary blow-up.
- **Why distinct:** H94 is arithmetic first-difference
  (delta-of-residual) and H190 is arithmetic second-difference,
  fixed kernel [1,−2,1] — both subtract with borrow propagation;
  H192 XORs zigzag codes, which is not arithmetic subtraction in
  any representation and has opposite behaviour at dyadic
  boundaries. H50 Gray-codes each zigzag residual independently
  (a per-sample value recoding, no inter-sample operation);
  H192 is an inter-sample lag-1 operation with no Gray code.
  H189 (stride-class phase-major reordering) and H191
  (boustrophedon alternate-subblock reversal) are pure
  permutations that change no values; H192 preserves sample
  order and changes every value after the first. H66 is
  move-to-front value recoding, H35 is Burrows–Wheeler suffix
  permutation, H168 is modulo-M wrapping, H60 is modular
  wrap-around remapping, H58 is signed-digit redundancy — none
  XORs consecutive codes. Closed negatives are not reopened:
  this is not pooled/library compression (closed at scale,
  charged negative), not D1 non-causal FIR (rejected below kill
  gate; H192 has no predictor and is strictly causal), not h64
  (failed guarded gate; no trained model here), and not a
  per-sample transformer (binding MACs/sample constraint; decode
  is one XOR and one zigzag decode per sample, below).
- **Eligibility / coverage (H15 lesson applied):** eligible =
  leaf length N ≥ 512 samples, decided solely from decoder-known
  quantities (leaf length and coded-stream type) before any
  selector is read, so eligibility itself needs no signalling.
  Ineligible leaves are coded by the incumbent unchanged, carry
  no selector, and can contribute no saving. Range rule: if any
  transformed s[i] falls outside the incumbent coded alphabet /
  declared range for that leaf, the variant may not be admitted
  for that leaf (encoder must choose off) — but the leaf remains
  eligible and its selector is still charged, since eligibility
  was fixed decoder-side; no range widening is permitted in
  this lane (a widened-alphabet variant is a successor lane).
  Coverage must be reported three ways — eligible leaves / all
  leaves, eligible samples / all samples, eligible incumbent
  bytes / total incumbent bytes — on every population scored,
  plus the fraction of eligible leaves barred by the range rule.
  No per-eligible-leaf or per-sample rate may be extrapolated to
  the held-out total without multiplying by the measured
  coverage fraction; the decision quantity is exact whole-file
  bytes only (below), so coverage is already priced in and can
  never inflate the verdict.
- **Selector / side-info, fully charged:** one binary selector
  per eligible leaf over the menu {off, xor-delta},
  arithmetic-coded at frozen uniform p = 1/2 per symbol, charged
  at its **actual coded byte cost** including flush/restart and
  byte-alignment padding — never assumed free, never charged
  only on leaves where the transform wins, and charged also on
  range-barred eligible leaves. Also charged: 1 byte/file
  lane-present flag, any header/version bytes the variant adds,
  and all arithmetic flush costs. The lag (1), zigzag convention,
  and eligibility threshold (512) are frozen constants of the
  lane, not signalled; if an implementation signals them or adds
  any other side-info, its bytes enter the ledger or the run is
  void. Admission is exact-size per eligible leaf: variant
  (transformed payload + selector share at the frozen p = 1/2)
  admitted only if strictly smaller than the incumbent's exact
  size for the same span; ties keep the incumbent (off). The
  headline saving is incumbent exact total file bytes − variant
  exact total file bytes over the whole population, with an
  itemised ledger (payload, selector stream, flags/headers,
  flush/padding) that must reconcile to that difference exactly.
  There are no coefficients, no learned parameters, and no
  library.
- **Matched control (mandatory):** identical machinery, charging,
  eligibility, range rule, menu size, and admission, but the
  transform XORs at lag 2: c[0] = z(r[0]), c[1] = z(r[1]),
  c[i] = z(r[i]) XOR z(r[i−2]) for i ≥ 2. The control preserves
  the XOR operation, zigzag mapping, dyadic-boundary blow-up,
  range barring, selector cost, and admission freedom, and
  removes only the lag-1 adjacency the claimed mechanism depends
  on. H192 must beat the control by > 18,082 B on held-out-33
  **in addition to** clearing the headline gate; beating the
  incumbent but not the control is a kill of the claimed
  mechanism (generic XOR/admission effects would be the
  explanation). Secondary diagnostics only (no gate):
  admitted-leaf fraction, range-barred fraction, and the share
  of admitted leaves whose consecutive zigzag codes share their
  top significant plane, reported to show whether wins come from
  sign/tier-persistent leaves as claimed.
- **Exact protocol / thresholds (absolute bytes, frozen):**
  incumbent basis 90,411,667 B (frozen held-out-33, e8 pin
  `2c671d4`). Kill ≤ **18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334));
  advance ≥ **45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335));
  strictly between is undecided. Thresholds are never recomputed
  as a percentage of a different total. Incumbent ambiguity
  carried from wave329–346: the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8 at
  `2c671d4` (90,411,667 B), or (b) the then-current stack whose
  exact held-out-33 total is measured first in a separately
  gated heavy run — before H192 runs, and must audit the named
  incumbent for any existing stage that can already realise an
  equivalent consecutive-code XOR. No saving may be claimed
  against an unnamed incumbent.
- **Data / splits:** real licence-verified audio only; no
  synthetic-only data and no synthetic training data (synthetic
  signals permitted solely for round-trip unit tests, never for
  any gate number). H192 has no trained parameters, so
  corpus-449 train-244 is unused unless a successor adds some;
  implementation sanity and any frozen-choice confirmation on
  validation-87 only, then **one** guarded held-out-33 shot;
  heldout-118 secondary must be same-sign for advance. Per-track
  savings, max single-track share, 16/24-bit and mono/stereo
  slices, and the admitted-leaf fraction reported as diagnostics
  only — no slice gates, no slice rescue. Changing the lag,
  zigzag convention, eligibility, range rule, charging, control,
  or thresholds after seeing held-out numbers creates a
  successor lane (H193+), never a rerun.
- **Decode determinism / cost:** exact integer inverse with no
  floating point and no rounding: zigzag-encode each decoded
  s[i] to c[i], recover z(r[0]) = c[0] and
  z(r[i]) = c[i] XOR z(r[i−1]), then zigzag-decode to r[i].
  A shipped decoder must range-check the selector and leaf
  length against the frame header and reject crafted frames
  whose recovered r[i] falls outside the declared residual/PCM
  range or whose declared length disagrees with the decoded
  sample count (fuzz required before any landing, not part of
  the trial verdict) — cumulative XOR makes such rejection
  mandatory, since a crafted c sequence can walk z anywhere in
  its bit width. Decode cost: one XOR, one zigzag encode and
  one zigzag decode per sample, i.e. **0 MACs/sample**, O(1)
  state (previous z only), no lookahead and no added latency.
  No per-sample transformer anywhere. Encoder cost is the exact
  codings needed for admission (incumbent vs transformed, plus
  control in the trial only); speed is not gating at this phase,
  cost is disclosed.
- **Risks / confounds (stated pre-run):** (i) The incumbent
  predictor already whitens the residual, so sign/tier
  persistence between consecutive residuals may be too weak for
  plane cancellation to matter; the incumbent audit above is
  mandatory. (ii) Dyadic-boundary and large-magnitude sign-flip
  blow-ups inflate s beyond the incumbent range, barring leaves
  under the range rule while their selectors are still charged —
  pure overhead that could dominate. (iii) The entropy contexts
  were tuned for true residual history and now see transformed
  history; context mismatch is part of the variant as worded and
  is priced by exact coding, but it can mask a real
  plane-cancellation gain (a context-retuned variant is a
  successor lane, not a rerun). (iv) Arithmetic delta lanes
  (H94/H190) already capture most lag-1 redundancy in the form
  the stack prices best; XOR may simply be a worse-shaped
  version of the same redundancy. (v) Per-leaf admission
  overfits by design; charging + exact admission price this on
  the scored population itself, and the matched control prices
  the same freedom. (vi) Multiple comparisons: H192 is one of
  192 lanes, so a lone advance is weak evidence until
  independently reproduced. (vii) Coverage: short-leaf
  populations cap the attainable saving before any mechanism
  effect (H15 lesson).
- **Modal outcome: kill.** The predictor stack already whitens
  the residual, arithmetic-delta lanes were the natural place
  for lag-1 gains to appear, the range rule plus charged
  selector is a fixed price for a fixed transform with no fitted
  parameters, and dyadic blow-ups work against the bitplane
  stack's range. The lane is still worth its one exact shot
  because the mechanism is absent from H1–H191 as worded, decode
  is near-free with exact determinism, and the lag-2 matched
  control makes the verdict attributable to lag-1 plane
  cancellation specifically.
- **Status / revisit conditions:** PREREGISTERED NOT RUN. No gain
  claimed, no verdict. Revisit only via the gated exact protocol
  above, once form-2 / RAM gating clears and a heavy exact run
  is explicitly authorized, with the incumbent named in a run
  amendment first. A kill closes H192 as worded; any revival
  (different lag, sign-magnitude instead of zigzag domain,
  widened alphabet, or context retuning) is a successor lane
  (H193+), never a rerun. An undecided result may be revisited
  only with a pre-registered larger-population exact run on
  licence-verified data not used for the first shot, at the same
  frozen gates.

## Checker

`python3 track2_check.py` (this directory) — must exit 0. It
verifies: this file exists; the frozen baseline 90,411,667 B and
gates 18,082 B / 45,206 B are present with correct arithmetic;
the NOT RUN status wording is present; the H192 heading is
present; and the worked-example transform vectors round-trip
exactly under the definition above. It runs no experiment and
measures no audio.
