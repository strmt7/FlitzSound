# Wave348 track2 — H193 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY for this
lane: no repo file edited, nothing landed/committed/released/tagged,
nothing compiled, encoded, trained, or measured.
**No compression gain claimed or measured. The experiment was not
run in this wave.** Status: **PREREGISTERED NOT RUN**, gated behind
form-2 / RAM and explicit authorization for a heavy exact run.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total **90,411,667 B**, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.
Compression only; real licence-verified data only.

## Numbering / duplication check (done before writing)

Checked, in scratch under `~/workspace/flitzsound-work/`:

- `wave328/track-b/registry_h1_h138.tsv` — full H1–H138 titles.
- H139–H150 headings in wave328/wave329 (`track-b`/`hseries`).
- H151–H186 headings in wave330–wave338 `track2/REPORT.md` files.
- H187 (wave342), H188 (wave343), H189 (wave344), H190 (wave345)
  `track2/REPORT.md` headings.
- `wave346/track2/H191_PREREG.md` (boustrophedon scan) and
  `wave347/track2_H192_prereg.md` (zigzag XOR-delta), read in full
  for mechanism/protocol wording; `wave347/SUMMARY.md`.
- A grep for `H192` over `~/workspace/flitzsound-work/` Markdown
  returned exactly those wave346/wave347 files; a grep for `H193`
  over wave346–wave347 returned only generic successor wording
  ("H193+", never a rerun) in the H192 prereg — no H193 heading,
  title, or mechanism. **H193 is the next free number.**
- Keyword scan for this lane over the H1–H138 registry and
  H139–H192 headings: `exponent` 0 hits as a decomposition
  (H91 is an exponential-approach predictor pull), `mantissa`
  only H117 (a leading-digit *context bucket*, see below),
  `floating` 0, `chinese`/CRT 0, `continued fraction` 0.
  Closest priors are differentiated in the distinctness section.

## H193 — Component-decomposition: per-leaf charged exponent/mantissa (floating-point-style) split of the residual, scale stream and within-octave detail stream exact-coded separately

- **Hypothesis / mechanism:** For an eligible residual leaf (per
  coded stream, in the coded mid/side domain as coded) of length
  N, with signed residuals r[0..N−1], decompose each sample
  exactly as a binary floating-point pair:
  - r = 0 → scale a = 0, detail b = 0.
  - r ≠ 0 → e = floor(log2|r|) (so 2^e ≤ |r| < 2^(e+1)),
    a = sign(r)·(e+1), b = |r| − 2^e, with 0 ≤ b < 2^e.
  The encoder may replace the single coded sequence by the two
  component sequences a[0..N−1] (signed, tiny alphabet: |a| ≤ 25
  for 24-bit residuals, |a| ≤ 17 for 16-bit) and b[0..N−1]
  (non-negative, coded as a signed sequence with values ≥ 0),
  each exact-coded separately by the incumbent entropy stack
  unchanged: same leaf boundaries, contexts, and menu applied
  per component stream; no predictor, coefficient, sample-order,
  or value change beyond this split. Reconstruction is exact:
  r = 0 if a = 0, else r = sign(a)·(2^(|a|−1) + b).
  Rationale: a residual leaf mixes two statistically different
  objects — a slowly varying scale/envelope trajectory (which
  octave the magnitude sits in, plus sign), strongly serially
  correlated and drawn from a tiny alphabet, and within-octave
  detail b, which is close to uniform on [0, 2^e) and nearly
  memoryless once e is known. Interleaved in one stream, the
  incumbent's adaptation and contexts must price both regimes
  with one state trajectory; split, the scale stream can adapt
  as the smooth small-alphabet sequence it is, and the detail
  stream is priced without significance-plane events from
  neighbouring samples perturbing its state. Conversely, the
  split pays a second stream's flush/alignment, forfeits any
  cross-information the incumbent extracts between a sample's
  scale and its own/neighbours' detail, and b's range depends
  on e, which the separate b-stream contexts cannot see — so
  the modal outcome is kill, and admission is exact-size.
  Worked example (definition check only, no audio, no gate
  number): r = [0, 1, −1, 3, −5, 1024, −1025] gives
  a = [0, 1, −1, 2, −3, 11, −11], b = [0, 0, 0, 1, 1, 0, 1],
  and the inverse above returns r exactly.

## Why distinct (distinctness)

- **H150** (sign-run plus magnitude-stream split) splits sign
  from full magnitude; H193 keeps sign fused with the octave
  exponent in a small-alphabet scale stream and splits the
  magnitude itself into octave vs within-octave detail. No
  run-length coding is involved.
- **H117** (leading-digit/mantissa context bucket) and **H42**
  (own-magnitude-tier refinement context) only *condition*
  contexts on magnitude information inside the single incumbent
  stream; H193 physically separates two component streams,
  each with its own adaptation state, and charges both.
- **H25** (two-phase significance/refinement scan) and **H38**
  (dyadic set-partitioning significance tree) reorder/group
  bits within one stream; H193 changes neither bit order nor
  tree structure — it is a per-sample value decomposition into
  two sequences before the unchanged stack.
- **H131** (sparse-outlier plus clipped dense-core split)
  splits by a magnitude threshold into sparse/dense components;
  H193 splits every sample, threshold-free, by octave.
- **H68/H104/H118/H143/H163** (Haar/Walsh/cosine/wavelet/MDCT
  block transforms) mix neighbouring samples; H193 is a
  pointwise, memoryless decomposition — no sample influences
  another's components. **H187** (mirror pair mean/difference)
  and **H155** (pair rotation) likewise pair samples; H193
  does not. **H189/H191/H116/H92/H35** are permutations;
  H193 preserves order and changes representation.
  **H190/H94** (arithmetic differences) and **H192** (zigzag
  XOR-delta) are inter-sample transforms; H193 has no
  inter-sample operation. **H50** Gray-codes each value in one
  stream; **H58** signed-digit redundancy and **H60/H168**
  modular wrapping recode values in one stream; none splits
  scale from detail into separately adapted streams.
  **H139** GCD factorisation factors a whole leaf by one
  scalar; H193 factors each sample by its own power of two.
- Closed negatives are not reopened: not pooled/library
  compression (closed at scale, charged negative), not D1
  non-causal FIR (rejected below kill gate; H193 has no
  predictor and is strictly causal/pointwise), not h64
  (failed guarded gate; no trained model, no learned
  parameters), not a per-sample transformer (decode is a
  shift and an add per sample, below).

- **Eligibility / coverage:** eligible = leaf length N ≥ 512
  samples, decided solely from decoder-known quantities (leaf
  length, coded-stream type) before any selector is read, so
  eligibility needs no signalling. Ineligible leaves are coded
  by the incumbent unchanged, carry no selector, and can
  contribute no saving. Range rule: a- and b-values are by
  construction within the incumbent alphabet for the leaf
  (|a| ≤ 25, 0 ≤ b < |r|), so no range widening is permitted
  or needed; if an implementation cannot code a component
  value in the declared alphabet it must choose off for that
  leaf, selector still charged. Coverage reported three ways
  on every population scored — eligible leaves / all leaves,
  eligible samples / all samples, eligible incumbent bytes /
  total incumbent bytes. No per-eligible-leaf or per-sample
  rate may be extrapolated to the held-out total without the
  measured coverage fraction; the decision quantity is exact
  whole-file bytes only, so coverage is already priced in.

- **Selector / side-info, fully charged:** one binary selector
  per eligible leaf over {off, exponent/mantissa split},
  arithmetic-coded at frozen uniform p = 1/2, charged at its
  **actual coded byte cost** including flush/restart and
  byte-alignment padding — never free, never charged only on
  winning leaves. Also charged: both component payloads with
  their own flush/alignment costs, 1 byte/file lane-present
  flag, and any header/version bytes the variant adds. The
  decomposition, eligibility threshold (512), and stream
  order (a then b) are frozen constants, not signalled; any
  extra side-info an implementation adds enters the ledger
  or the run is void. Admission is exact-size per eligible
  leaf: variant (a-payload + b-payload + selector share at
  p = 1/2 + added flush) admitted only if strictly smaller
  than the incumbent's exact size for the same span; ties
  keep the incumbent (off). Headline saving = incumbent
  exact total file bytes − variant exact total file bytes
  over the whole population, with an itemised ledger
  (a-payload, b-payload, selector stream, flags/headers,
  flush/padding) reconciling to that difference exactly.

- **Matched control (mandatory):** identical machinery,
  charging, eligibility, menu size, and admission, but the
  split is fixed-point instead of floating-point:
  a_c = sign(r)·(floor(|r|/256) + 1) for r ≠ 0 (a_c = 0 for
  r = 0), b_c = |r| mod 256. The control preserves the
  two-stream split, second flush, selector cost, sign fusion,
  and admission freedom, and removes only the per-sample
  octave normalisation the claimed mechanism depends on.
  (Disclosed imperfection: component alphabets differ —
  a_c is larger, b_c is bounded by 255 — so the control is
  a mechanism discriminator, not an exact null.) H193 must
  beat the control by > 18,082 B on held-out-33 **in
  addition to** clearing the headline gate; beating the
  incumbent but not the control is a kill of the claimed
  mechanism (generic two-stream/admission effects would be
  the explanation). Secondary diagnostics only (no gate):
  admitted-leaf fraction, a-stream share of variant bytes,
  and mean |Δe| between consecutive samples on admitted vs
  rejected leaves, to show whether wins come from
  smooth-scale leaves as claimed.

## Exact measurement protocol / thresholds (frozen)

- **Population / basis:** frozen held-out 33, incumbent exact
  total **90,411,667 B** (e8 pin `2c671d4`). Real
  licence-verified audio only; no synthetic-only data and no
  synthetic training data (synthetic signals solely for
  round-trip unit tests, never for any gate number). H193
  has no trained parameters, so corpus-449 train-244 is
  unused; implementation sanity and any frozen-choice
  confirmation on validation-87 only, then **one** guarded
  held-out-33 shot; heldout-118 secondary must be same-sign
  for advance. Per-track savings, max single-track share,
  16/24-bit and mono/stereo slices, admitted-leaf fraction:
  diagnostics only — no slice gates, no slice rescue.
- **Kill ≤ 18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334), i.e.
  0.02%); **advance ≥ 45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335), i.e.
  0.05%); strictly between is undecided. Thresholds are
  absolute bytes, never recomputed as a percentage of a
  different total.
- **Incumbent naming:** the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8
  at `2c671d4` (90,411,667 B), or (b) the then-current stack
  whose exact held-out-33 total is measured first in a
  separately gated heavy run — before H193 runs, and must
  audit the named incumbent for any existing stage that
  already separates scale and detail streams equivalently.
  No saving may be claimed against an unnamed incumbent.
- Changing the decomposition, eligibility, charging, control,
  stream order, or thresholds after seeing held-out numbers
  creates a successor lane (H194+), never a rerun.

- **Decode determinism / cost:** exact integer inverse, no
  floating point: r = 0 if a = 0, else
  r = sign(a)·(2^(|a|−1) + b). A shipped decoder must
  range-check the selector, |a| against the declared
  bit depth, and b < 2^(|a|−1) (and b = 0 when a = 0),
  rejecting crafted frames violating these or whose declared
  length disagrees with the decoded sample count (fuzz
  required before any landing, not part of the trial
  verdict). Decode cost: one shift, one add, one sign apply
  per sample — **0 MACs/sample**, O(1) state, no lookahead,
  no added latency; the two streams decode independently.
  Speed is not a veto at this phase (compression only);
  cost is disclosed, not gating. Encoder cost is the exact
  codings needed for admission (incumbent vs split, plus
  control in the trial only).

- **Risks / confounds (stated pre-run):** (i) The incumbent
  bitplane stack already prices significance (scale) and
  refinement (detail) semi-separately, so the split may
  duplicate structure it already exploits — the incumbent
  audit above is mandatory. (ii) The b-stream loses
  conditioning on e: b uniform on [0, 2^e) is priced by
  contexts blind to e, which can cost more than the
  a-stream's smoothness saves. (iii) Second-stream flush/
  alignment plus charged selector is fixed overhead on every
  eligible leaf, winning or not. (iv) Contexts tuned for
  true residual history now see a- or b-history; mismatch
  is part of the variant as worded and priced by exact
  coding, but can mask a real separation gain (a
  context-retuned variant is a successor lane). (v) Per-leaf
  admission overfits by design; charging + exact admission
  price this on the scored population, and the matched
  control prices the same freedom. (vi) Multiple
  comparisons: H193 is one of 193 lanes, so a lone advance
  is weak evidence until independently reproduced.
  (vii) Coverage: short-leaf populations cap attainable
  saving before any mechanism effect (H15 lesson).

- **Modal outcome: kill.** The bitplane incumbent already
  separates scale from detail implicitly, the b-stream's
  blindness to e is a real information loss in pricing, and
  the second flush plus selector is a fixed price for a
  parameter-free split. The lane is still worth its one
  exact shot because the mechanism is absent from H1–H192
  as worded, decode is near-free with exact determinism,
  and the fixed-point matched control makes the verdict
  attributable to octave normalisation specifically.

- **Status / revisit:** PREREGISTERED NOT RUN. No gain
  claimed, no verdict. Revisit only via the gated exact
  protocol above, once form-2 / RAM gating clears and a
  heavy exact run is explicitly authorized, with the
  incumbent named in a run amendment first. A kill closes
  H193 as worded; any revival (half-octave exponents,
  e-conditioned b contexts, three-way sign/exponent/detail
  split, different eligibility) is a successor lane
  (H194+), never a rerun. An undecided result may be
  revisited only with a pre-registered larger-population
  exact run on licence-verified data not used for the first
  shot, at the same frozen gates.

## Checker

`python3 check_track2.py` (this directory) — must exit 0. It
verifies: this file exists; baseline 90,411,667 B and gates
18,082 B (0.02%) / 45,206 B (0.05%) present with correct
arithmetic; NOT RUN status and no-gain-claimed wording
present; H193 heading and distinctness section present; and
the worked-example decomposition round-trips exactly. It
runs no experiment and measures no audio.
