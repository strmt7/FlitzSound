# F7+F1 screen spec (prose-design only; nothing measured)

Status: standalone spec requested by WAVE15_AUDIT ("least ready: designed
in prose only, no standalone spec/probe"). Sources are the prior committed
`docs/WAVE11_AUDIT.md`, `WAVE13_AUDIT.md`, `WAVE14_AUDIT.md`,
`WAVE15_AUDIT.md`, gate thresholds in `docs/PLAN.md`, and corpus facts
in `docs/BENCHMARKS.md`. (Wave29: F7/F1 are now also discussed in
E2_DESIGN/D5_DESIGN/WAVE19/22/27; the ratified header above
governs over UNDEFINED/PROPOSED body text below until the
reconciled §2/§3 import lands.) **Nothing below invents a definition:**
items the audits do not define are marked **UNDEFINED** (blocking);
anything this spec suggests to fill a gap is marked **PROPOSED** and
needs coordinator approval before use. No build, probe, or measurement
is authorised by this document alone.

Update (2026-12-22): the freeze draft in `docs/WAVE19_AUDIT.md`
("F7/F1 freeze draft", items 1-15) was ratified in
`docs/WAVE22_AUDIT.md` ("F7+F1 item-15 RATIFIED"), which also
froze the remaining gaps: B14-class encoder-only refits,
integrate iff frozen-33 exact saving >= +0.02% with zero
format/decoder change; post-quantisation rejection on L1/width
bounds, exact evaluated post-quantisation; refit the final
incumbent leaf, exact-admit after mode-3/bundled/inherit finals,
inheritance sources excluded; screen v1 kinds 3+5 only (4/6/7
excluded, declared); pitch/synth/NLMS excluded; B is
selection-contaminated, frozen-33 only confirmatory; A/B counts
verified vs manifest and frozen in the probe header pre-dump.
Sequencing is likewise corrected by WAVE22: the screen runs
only after D7+D4, the D5 verdict (queue position 5,
before E2), plus a 3-track dump calibration (~637 MB raw
bound; expected ceiling <= 0.10%; must not displace D7/D4) —
not in an early light slot as earlier sequencing below states.
Where this spec and WAVE19/WAVE22 disagree, WAVE22 governs.
Wave-27 honesty note, corrected wave-28: ratified is not
parameterised into the body — §2 below still marks shrunk
object/menu/loss/IRLS/eligibility UNDEFINED and §3
contains PROPOSED mechanics (not wholly proposed: known
protocol and gates are also stated there), and the
parameters have not been reconciled into §2/§3 (header
summaries above exist but do not discharge §2/§3).
Provenance: the WAVE19 freeze draft was not-yet-ratified
as written; WAVE22 ratifies item 15 and freezes the
remaining gaps, amending WAVE19; the done-flag comes
from the E2 finals convention and is a new freeze, not a
WAVE19/22 parameter. The owed import is reconciled, with
provenance per parameter, WAVE19 as amended by WAVE22,
NOT verbatim — the superseded kinds 3-7 eligibility is
excluded (v1 kinds 3+5 only, per WAVE22). That import,
plus the dump calibration and the FTO check, is owed
before any build, and the import before E2 S7 can
instantiate the `run_f7f1_final` slot (E2_DESIGN §8 item
11(i); S7 is plumbing + pin/state + done-flag/DP
recording, S10 deferrals remain; sequencing item 11 ->
F7 import -> S7 -> S8 -> S9 -> S10); until then this spec
alone does not authorise implementation.
E2/control/D7/D5 candidates forgo an ADDITIONAL
candidate-level F7/F1 refit in v1 — the incumbent they
must beat may already include the F7/F1 refit (E2 §8
items 10-11; control forgoes to preserve the lag-set-only
arm difference, not from ineligibility).

## 1. What is actually known (audits)

- **F1**: entropy-loss (Huber/L1 IRLS) OLS refit. Hypothesised
  0.02–0.10% whole-file, encoder-only, zero decoder cost. Ranking is
  judgement, not computed EV; nothing measured (WAVE11). Existing
  dumps are insufficient — the screen needs stream samples and
  validation crops (WAVE13).
- **F7**: shrinkage menu. Hypothesised 0.00–0.03%, near-zero build
  cost (WAVE11). Nothing else about F7 is defined anywhere.
- Both are clean-room implementations of known generic methods
  (Huber/IRLS, ridge named in WAVE11); no originality claim;
  **prior-art/FTO check required before any build** (WAVE11/13).
- Screened **together in one probe** (WAVE13; its light-slot /
  minutes / <200 MB expectation is superseded — see the
  2026-12-22 update above). Sequencing per WAVE22 (superseding
  WAVE15): screen only after D7+D4, the D5 verdict, plus a
  3-track dump calibration (~637 MB raw bound; expected ceiling <= 0.10%;
  must not displace D7/D4); one heavy job at a time; never
  change a runner binary mid-run.
- Common F-track protocol (WAVE13): select/freeze on validation
  performer-disjoint A/B halves, headline = confirmation half;
  held-out-33 touched **once**, at exact trial only (no selection on
  the gate population, WAVE11); forced + exact-admitted both
  reported; whole-file kill if weaker than −0.02% (i.e. aggregate
  > −0.02%); screens use validation/D-series populations.

## 2. UNDEFINED items (blocking; must be frozen before any probe)

### F7 — almost entirely undefined
1. **Shrunk object**: which quantities are shrunk (OLS coefficients?
   NLMS/cascade taps? probability/correction tables? other) —
   UNDEFINED. (Shrinkage elsewhere in the repo, e.g. POOL/NEURAL
   table alphas, is *not* stated to be F7; do not assume it.)
2. **Shrinkage target**: toward zero, a prior, a parent/context mean,
   or the incumbent value — UNDEFINED.
3. **Menu**: the candidate shrinkage strengths/forms, their count,
   and granularity (per frame / segment / leaf / track / channel) —
   UNDEFINED.
4. **Selection & charging**: how the encoder picks a menu entry, what
   is signalled in-band, and the charged bits per selection —
   UNDEFINED. Whether F7 is encoder-only or changes decoder state /
   format — UNDEFINED (only F1 is stated encoder-only).
5. **Interaction with F1**: order of operations if both apply to the
   same coefficients, and whether the combined arm is even
   meaningful — UNDEFINED until (1) is fixed.

### F1 — named but not parameterised
6. **Eligibility**: which frames/leaves/orders/channels/efforts get
   the refit (all OLS stages? final incumbent only? stereo modes?)
   — UNDEFINED.
7. **Loss**: Huber vs L1 (both named), Huber delta / L1 smoothing,
   and how "entropy-loss" maps onto the robust loss (residual
   weighting only, or actual coded-bit objective) — UNDEFINED.
8. **IRLS procedure**: initialisation (presumably the OLS solution —
   not stated), weight update, iteration count/convergence rule,
   regularisation/ridge term, numerical safeguards (singular Gram,
   stability of resulting predictor) — UNDEFINED.
9. **Quantisation**: how refit coefficients are rounded onto the
   transmitted coefficient grid, and whether exact coded size is
   evaluated pre- or post-quantisation — UNDEFINED. (Post-quantisation
   exact evaluation is the only honest reading of "exact-admitted",
   but that is PROPOSED, not stated.)
10. **Admission**: exact-size admission against the final incumbent
    per leaf/frame, or forced replacement — WAVE13 says report both
    forced and exact-admitted, but the admission unit is UNDEFINED.

### Population, inputs, denominators
11. **Validation population**: BENCHMARKS defines corpus 449 =
    train 244 / validation 87 / heldout 118 (261 performers,
    `tools/corpus_splits.py`); validation is deliberately
    slice-selected, not random — material caveat for A/B split.
    Which population the screen freezes (64-era vs 87), which tracks,
    and performer mapping — UNDEFINED. "D-series populations" (WAVE11) is
    also not pinned to a track list for F7/F1.
12. **Validation crops**: crop length, offset, count per track,
    channels/bit-depth handling, and encoder effort for the screen
    — UNDEFINED. (20 s excerpts are the corpus convention elsewhere;
    not stated for this screen.)
13. **Stream samples**: exact fields the probe needs beyond existing
    dumps (per-sample signal/residual? per-frame design matrix?),
    their source (which binary/commit/effort produces them), and
    storage format — UNDEFINED beyond "dumps insufficient".
14. **Denominator**: percentages of what — whole-file bytes, crop
    bytes, leaf bits, or residual bits — and against which baseline
    (which incumbent binary/commit/effort) — UNDEFINED. The
    hypothesised ranges say "whole-file" for F1 only; F7's 0.00–0.03%
    denominator is unstated. Menu/signalling charges (item 4) must be
    in the numerator; whether header/container bytes are in the
    denominator is UNDEFINED.
15. **Integrate threshold vs PLAN gates**: PLAN.md discipline is
    0.1% continue / 0.25% integrate / 0.02% whole-file kill for
    additive lanes. F1's hypothesised ceiling (0.10%) only touches
    the continue gate and F7's (0.03%) is far below both; even
    combined (≤0.13% if additive, itself UNDEFINED) on hypothesised ranges they would not
    reach 0.25% (ranges are judgement, not bounds; whether an
    encoder-only refit counts as an additive lane is also open). Whether F7/F1 are exempt as near-zero-cost
    encoder-only lanes, judged only against the −0.02% kill, or held
    to PLAN gates (in which case the screen is near-certainly
    non-integrating) — UNDEFINED, coordinator decision required
    before spending the slot.

## 3. Screen design (known protocol; gaps flagged)

### Inputs
- Validation crops + stream samples (item 13) from a pinned
  incumbent binary/commit/effort — pin to be recorded at freeze
  (PROPOSED: record commit, effort, crop manifest hash, performer
  mapping in the probe output header).
- No held-out-33 data at screen stage, in any form.

### A/B split
- Split the validation population into performer-disjoint halves A
  (selection) and B (confirmation); no performer in both.
  **PROPOSED** mechanics (not in audits): freeze the split (track
  list + performer mapping + seed/rule) before running anything;
  all menu/hyperparameter choices (F7 menu entry rule, F1 loss/IRLS
  settings) are selected on A only, then frozen; headline number is
  B with frozen settings; A numbers reported as selection-biased
  diagnostics only. Split ratio and stratification (genre/bit-depth)
  — UNDEFINED.
- Arms (PROPOSED, implied by "screened together" + forced/exact):
  baseline, F1-only, F7-only, F1+F7; each reported forced and
  exact-admitted. If item 5 makes F1+F7 ill-defined, drop that arm
  and say so.

### Denominators and reporting
- **PROPOSED** primary metric, pending item 14: aggregate
  Δbytes / aggregate baseline bytes over the confirmation half,
  charged bytes included, with per-track Δ and win/loss counts
  alongside; crop-level percentages must never be quoted as
  whole-file (D1 lesson in PLAN.md: screening % are upper bounds).
- Report A and B separately; never pool them into a headline.
- Report runtime/memory of the probe against the minutes/<200 MB
  expectation; encoder cost of F1/F7 per frame if integrated
  (decoder cost: F1 zero per WAVE11; F7 UNDEFINED, item 4).

### Gates / kill
- Whole-file kill: aggregate weaker than −0.02% kills (WAVE13).
  **UNDEFINED**: whether this kill applies at crop-screen stage
  (where no whole-file number exists), at a validation whole-file
  stage, or only at the held-out-33 exact trial; and whether it
  applies per-lane (F1, F7 separately) or to the combined arm.
  PROPOSED: apply per-lane at the first whole-file measurement;
  a crop-screen result weaker than −0.02% on B does not auto-kill
  but requires a scaled/whole-file rerun before closure, per PLAN
  kill/continue discipline (screening negatives get a scaled rerun;
  closure only at full scale, exact admission, charged bytes).
- Continue/integrate: subject to item 15 decision. Until decided,
  the screen can only produce a measured number, not an integrate
  recommendation.
- Per-track regressions: UNDEFINED for F-track (D7+D4 uses
  diagnose-first); PROPOSED: diagnose, don't auto-kill, but report
  worst track explicitly.

### Sequencing
0. WAVE22 sequencing governs: no screen before D7+D4 completes
   and a 3-track dump calibration has run (expected ceiling
   <= 0.10%; must not displace D7/D4). Item-15 and the gaps
   listed in the 2026-12-22 update above are ratified/frozen
   by WAVE22 on the WAVE19 draft.
1. Items 1-15 and item-15 are ratified/frozen by WAVE22 on the
   WAVE19 draft (see update above); remaining pre-probe work is
   the reconciled parameter import into §2/§3 (provenance per
   parameter, WAVE19 as amended by WAVE22, not verbatim;
   superseded kinds 3-7 eligibility excluded), the dump
   calibration, the FTO check before any build, and the frozen
   probe header (A/B counts verified vs manifest). Queue
   position 5: after D5, before E2 S7-S10 (import before S7).
2. Prior-art/FTO check (generic Huber/IRLS, ridge/shrinkage;
   clean-room, no originality claim) — before any build (WAVE11/13).
3. Freeze: population, crops, A/B split, denominators, arms,
   F1/F7 parameterisations, baseline pin.
4. Screen probe only after D7+D4 and the D5 verdict complete
   and the 3-track dump
   calibration has run (~637 MB raw bound; expected ceiling
   <= 0.10%; must not displace D7/D4); select on A, headline
   on B, forced + exact-admitted.
5. Only if the frozen gate (step 1) is passed: whole-file exact
   trial; held-out-33 touched **once**, no re-selection afterwards.
   A failed held-out trial is reported as-is, not re-tuned against.
6. Integration (if ever) is a separate decision under PLAN gates /
   item-15 ruling; encoder-only status of F1 means no format change
   is expected, F7 format impact UNDEFINED (item 4).

## 4. Bottom line

F7/F1 items 1-15 and item-15 are ratified (WAVE22 on the WAVE19
draft); the screen is queued after D7+D4 + dump calibration (queue
position 5, after D5, before E2 S7-S10 - WAVE22 heavy-compute
queue). Next steps are the reconciled parameter import,
dump calibration, FTO check and probe-header freeze,
not a coordinator decision and not code.

Sequencing vs D5/E2 (frozen wave-25): screen/integration run
with D5 verdict recorded; baseline includes surviving D5 in
then-current state identically in all arms. F7/F1 v1 "kinds
3+5" = plain dense kind 3 (explicit order ≥1; not form-0
inheritance, D7 form-1, D5 form-3, E2 order-33) and kind 5;
form-1/form-3/hybrid incumbents skipped and counted, never
refitted v1. If integrated, `run_f7f1_final` after
`run_inherit()`, before phase-4/snapshot competitors D7/D5/E2;
competitors must beat the F7/F1-refitted snapshot (the
incumbent may include F7/F1); candidates forgo an
ADDITIONAL candidate-level F7/F1 refit in v1. Parity
frozen wave-26 (`docs/E2_DESIGN.md` §8 item 10): E2 and
control both forgo lag-aware candidate-level F7/F1 refit
in v1 if integrated, declared bias in S9 header; no S7
parity choice remains (S7 plumbing + pin/state +
done-flag/DP recording and the pre-S7 F7 import remain).
