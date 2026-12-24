# F7+F1 screen spec (prose-design only; nothing measured)

> Status (2026-12-24, wave106, docs/WAVE106_AUDIT.md; not a
> protocol amendment): design/spec only, nothing measured,
> no probe exists, screen/gate cannot run. Latest amendment
> is §2.61 (wave-97), governing over pre-amendment §3/§4
> where they conflict; §2.7a baseline re-pin and owner
> §2.7b/d/e/h items remain open. Current queue
> (docs/PLAN.md item 5): held-out e8 re-measure to 33/33
> (26/33 verified at wave-106 audit, pin `2c671d4` pre-h48,
> partial, not a total, runner stopped, remaining 7
> blocked (BENCHMARKS)) -> form-2
> inheritance -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
> screen -> E2, gated on RAM/heavy-work slot. The wave-97
> 25/33 audit-point blocks below are scoped historical.

Status: standalone spec requested by WAVE15_AUDIT ("least ready: designed
in prose only, no standalone spec/probe"). Sources are the prior committed
`docs/WAVE11_AUDIT.md`, `WAVE13_AUDIT.md`, `WAVE14_AUDIT.md`,
`WAVE15_AUDIT.md`, gate thresholds in `docs/PLAN.md`, and corpus facts
in `docs/BENCHMARKS.md`. (Wave29/30: F7/F1 are now also
discussed in E2_DESIGN/D5_DESIGN/WAVE19/22/27/30; the
reconciled §2/§3 import landed wave 30 and governs over
UNDEFINED/PROPOSED body text below.) **Nothing below invents a definition:**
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
selection-contaminated, frozen-33 only confirmatory; A/B target
counts 43/44 derived once the §2.7g hash rule is chosen (rule
unchosen wave 35; searching rules to hit 43/44 is a re-roll).
Sequencing is likewise corrected by WAVE22: the screen runs
only after D7+D4, the D5 verdict (queue position 5,
before E2), plus a 3-track dump calibration (~637 MB raw
bound; unsigned ceiling expectation <= 0.10%, referent unnamed, not a pass/fail threshold (§2.7d); must not displace D7/D4) —
not in an early light slot as earlier sequencing below states.
Where this spec and WAVE19/WAVE22 disagree, WAVE22 governs.
Wave-30: the reconciled parameter import has landed in
§2/§3 below (WAVE19 as amended by WAVE22, provenance per
parameter, superseded kinds 3-7 eligibility excluded;
B selection-contaminated, frozen-33 only confirmatory;
saving_pct sign convention in §2.1). §2.7 lists the items
still OPEN after the import; those, plus dump
calibration, remain owed before any build or probe
(generic prior-art check + manifest verification done
wave 32, §2.8 — not a legal FTO opinion).
Provenance: the WAVE19 freeze draft was not-yet-ratified
as written; WAVE22 ratifies item 15 and freezes the
remaining gaps, amending WAVE19; the done-flag comes
from the E2 finals convention and is a new freeze, not a
WAVE19/22 parameter. The owed import is reconciled, with
provenance per parameter, WAVE19 as amended by WAVE22,
NOT verbatim — the superseded kinds 3-7 eligibility is
excluded (v1 kinds 3+5 only, per WAVE22). That import landed wave 30; generic prior-art check +
manifest verification done wave 32 (§2.8, not a legal
FTO opinion, no patent search); dump calibration and the §2.7 opens
remain owed before any build. E2 S7 waits for the F7/F1 screen
verdict, not the import alone (wave-30 queue decision;
E2_DESIGN §8 item 11(i); S7 is plumbing + pin/state +
done-flag/DP recording, S10 deferrals remain; sequencing
item 11 -> F7 import -> F7/F1 screen verdict -> S7 ->
S8 -> S9 -> S10); until then this spec alone does not
authorise implementation.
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
- Both are to be clean-room implementations of known generic
  methods (Huber/IRLS, ridge named in WAVE11); no originality
  claim. Generic prior-art check done wave 32 (§2.8); it is
  not a legal FTO opinion and no patent search was done.
  Whether a formal FTO opinion gates build or only release
  is an unrecorded coordinator/Greg decision (WAVE11/13
  required the check before any build).
- Screened **together in one probe** (WAVE13; its light-slot /
  minutes / <200 MB expectation is superseded — see the
  2026-12-22 update above). Sequencing per WAVE22 (superseding
  WAVE15): screen only after D7+D4, the D5 verdict, plus a
  3-track dump calibration (~637 MB raw bound; unsigned ceiling expectation <= 0.10%, referent unnamed, not a pass/fail threshold (§2.7d);
  must not displace D7/D4); one heavy job at a time; never
  change a runner binary mid-run.
- Common F-track protocol (WAVE13): select/freeze on validation
  performer-disjoint A/B halves, headline = confirmation half [superseded wave 30: B selection-contaminated, §2.5];
  held-out-33 touched **once**, at exact trial only (no selection on
  the gate population, WAVE11); forced + exact-admitted both
  reported; whole-file kill if saving_pct < +0.02% (§2.1 sign convention, wave 30); screens use validation/D-series populations.

## 2. Reconciled parameters (WAVE19 draft as amended by WAVE22)

Imported wave 30 per WAVE29_AUDIT item 2. Provenance tags:
[W19] = WAVE19_AUDIT freeze draft items 1-15 (L48-88), not
ratified as written; [W22] = WAVE22_AUDIT L108-118, ratifies
item 15 and freezes the gaps it lists, governs on conflict;
[W25]/[W26] = freezes already recorded in §4 below.
[OPEN] = no sourced value exists; do not invent one.
This import authorises no build, dump, or probe by itself:
dump calibration and the OPEN items in §2.7 remain owed
first (generic prior-art check + manifest verification:
§2.8, wave 32; not a legal FTO opinion).

### 2.1 Sign convention (binding)

- `saving_pct = 100 * (off - on) / off`; positive =
  improvement. `delta_bytes = on - off`; negative =
  improvement. Bare signed % is banned [W19:48-49].
- All thresholds in this section use saving_pct. The older
  delta-negative "-0.02% kill" wording elsewhere in this
  spec (§1, former §3) is superseded: the kill is
  `saving_pct < +0.02%` (see §2.6). Hypothesised ranges in
  §1 (F1 0.02-0.10%, F7 0.00-0.03%) are unsigned judgement
  magnitudes, not measurements and not parameters.

### 2.2 F7 shrinkage

1. Shrunk object: transmitted LPC `q_i`, plus cross-FIR
   `c_i` jointly on kind 5. Pitch, NLMS, and tables
   excluded [W19:50-51]; pitch/synth/NLMS exclusion
   re-frozen [W22:114].
2. Shrinkage target/form: ridge to zero,
   `(G + (alpha*tr(G)/p + lambda_shipped) * I) a = g`
   [W19:52 as amended wave 39], `lambda_shipped =
   tr(G)/p*1e-7 + 1.0`; total
   diagonal `+= alpha*tr(G)/p + tr(G)/p*1e-7 + 1.0`
   (add-lambda, §2.7f wave-38 freeze). `G`/`g`/`p`
   definitions were unstated in WAVE19/WAVE22 and were
   frozen wave 33 from shipped OLS/B14 paths (§2.7c).
3. Alpha menu, per leaf, exact-admitted:
   `{0, 1e-5, 3e-5, 1e-4, 3e-4, 1e-3, 3e-3, 1e-2, 3e-2,
   1e-1}` (10 values). Global-alpha is diagnostic only
   [W19:52-54]. Menu-to-arm relation frozen wave 38
   (§2.7f: add-lambda, per-arm alpha sets).
4. Selection/charging: encoder-only; no new syntax or
   index; decoder and format unchanged; ties keep the
   incumbent [W19:54-56]. Zero format/decoder change is
   also an integration condition [W22:108-110]. There is
   therefore no in-band menu charge; exact coded size of
   the transmitted coefficients is the charge.
5. Interaction with F1: F1+F7 is ridge-regularised IRLS,
   not sequential application [W19:56].

### 2.3 F1 robust refit

6. Loss: Huber only, `delta = 1.345 * sigma_hat` with
   `sigma_hat` from MAD (whether sigma/delta is fixed
   across iterations is OPEN §2.7c, wave-39 disambiguation);
   L1 dropped in v1
   [W19:59]. The MAD estimator details (residual
   population, consistency constant, zero-MAD handling)
   and the Huber IRLS weight update are not stated
   [OPEN, §2.7]. "Entropy-loss" is not defined beyond
   this robust loss in WAVE19/WAVE22.
7. IRLS: at most 10 iterations, fail-closed to the
   incumbent [W19:60]. Initialisation and convergence rule
   are not stated [OPEN, §2.7c]; singular-Gram safeguard
   (partial-pivot, pivot < 1e-18 fail-closed) and double
   precision frozen §2.7c (wave-40 stale fix).
8. Quantisation: incumbent order and shift retained;
   exact size evaluated post-quantisation only
   [W19:60-61; W22:110-111]. Post-quantisation rejection
   on L1/width bounds applies [W22:110-111], but the
   numeric bound values and the coefficient rounding rule
   were not stated in WAVE19/WAVE22; frozen wave 33
   §2.7c (llround, |scaled| <= 2^20, combined L1 bound).
9. Admission: per-leaf exact admission, strictly-less
   than the incumbent leaf; forced arm is diagnostic
   only; any exact-arm per-track regression is an
   accounting bug and halts the reading [W19:61-63].

### 2.4 Eligibility and placement

10. Eligible leaves, v1: final-incumbent leaves of kinds
    **3 and 5 only**, order >= 1, len >= 8192 samples
    (unit sourced wave 33: B14 lane, docs/CODEC.md
    "segments >= 8192 samples"; not stated in WAVE19),
    inheritance sources
    excluded [W19:57-58 as amended by W22:111-114].
    **Superseded and explicitly excluded:** the WAVE19
    draft eligibility "kinds 3/4/5/6/7" [W19:57] does not
    apply; kinds 4, 6, and 7 are excluded in v1, declared
    [W22:113-114]. Do not import the 3-7 set.
11. Kind 3 in v1 means plain dense kind 3 with explicit
    order >= 1 — not form-0 inheritance, D7 form-1, D5
    form-3, or E2 order-33; form-1/form-3/hybrid
    incumbents are skipped and counted, never refitted
    in v1 [W25, §4]. No further definition of kind 5 is
    given in WAVE19/WAVE22.
12. Placement: refit the final incumbent leaf;
    exact-admit after mode-3/bundled/inherit finals
    [W22:111-113]. If integrated, `run_f7f1_final` runs
    after `run_inherit()`, before phase-4/snapshot
    competitors D7/D5/E2, which must beat the
    F7/F1-refitted snapshot; E2/control/D7/D5 candidates
    forgo an additional candidate-level F7/F1 refit in v1
    [W25/W26, §4; header]. Channel/stereo-mode and
    bit-depth eligibility beyond kinds 3+5 are not
    stated [OPEN, §2.7; wave-40: no §2.7 letter owns
    bit-depth / kind-3 stereo-mode eligibility -- assign
    or close before probe, not assumed].
13. Efforts: screen at e6, gate at e8 [W19:58]. The
    e6-to-e8 transfer rule is not frozen [OPEN, §2.7].

### 2.5 Population, crops, dump

14. Screen population: validation 87, performer-disjoint
    A/B halves by a hash rule still to be chosen (§2.7g);
    A = 43 tracks / 33 performers, B = 44 tracks / 31
    performers are target counts derived once that rule is
    chosen, not frozen counts (wave-34 §3 correction,
    applied here wave 35; searching rules to hit 43/44
    would be a re-roll). Track list and hash freeze in the
    probe header pre-dump, no re-roll [W19:64-66]. The hash rule itself
    (algorithm, input string, seed) and the track lists
    are not in WAVE19/WAVE22 [OPEN §2.7g; manifest
    verification §2.8 did not freeze A/B].
15. **B is selection-contaminated; frozen-33 is the only
    confirmatory population** [W22:115]. This supersedes
    the WAVE19 draft "headline = B" [W19:66] and the
    former §3 "headline = confirmation half" mechanics:
    B is the screen/kill population, not a confirmation
    headline. No held-out-33 data at screen stage.
16. Frozen-33 subset of heldout-118: identity mapping
    verified (§2.8, closed per §2.7g; wave-35 stale fix). F7/F1 touches frozen-33
    once; heldout-118 is otherwise untouched (no
    double-count) [W19:67-69].
17. Crops: manifest excerpts as-is at native rate/bits/
    channels (wave-33 freeze; validation-87 as manifested:
    79x 20 s from 0:30, 4 full-track, 1 full-utterance,
    3 unspecified; 6 tracks <50 s cannot yield 0:30+20 s,
    so WAVE19's uniform crop does not describe the
    population). "Whole-file" means complete excerpt-file
    bytes including header [W19:70-71]; denominator
    heterogeneity declared. Kind 5 eligible only as
    second stream of a 2-channel frame; kind 3 any stream
    incl. mono.
18. Dump: per-leaf signal/history/config/exact bits, with
    a bit-for-bit recompute assert, and the encoder pin
    recorded in the header [W19:71-73]. The former
    "minutes, <200 MB" expectation is withdrawn: raw
    upper bound is approx. 159M channel-samples, approx.
    637 MB as int32; eligible coverage and the 3-track
    calibration are unmeasured [W19:74-76; W22:117-118].
    Dump storage format/field layout is not stated
    [OPEN, §2.7].

### 2.6 Denominator, kill, integrate gate

19. Denominator: aggregate excerpt-file bytes, same
    tracks/effort/pin in both arms [W19:77-78]. F1+F7
    saving is not additive; "0.10+0.03=0.13%" is banned
    as a claim; the interaction is measured in bytes on
    the combined arm [W19:78-80].
20. Classification: B14-class encoder-only refits; the
    PLAN +0.10%/+0.25% format-lane gates do not apply
    [W19:84-86, ratified W22:108].
21. Kill, per arm: `saving_pct < +0.02%` whole-file exact
    (equivalently saved bytes `< ceil(0.0002 * off)`)
    [W19:80-81]. Screen on B; one full-87 scaled rerun is
    permitted, selection-contaminated, anti-false-kill
    only [W19:81-83]. Applies only when no arm passes
    on B (§2.7f wave 38); trigger mechanism OPEN §2.7g.
22. Gate: the best passing arm touches frozen-33 once at
    e8; integrate iff frozen-33 exact
    `saving_pct >= +0.02%` with zero format/decoder
    change [W19:83-84; W22:108-110]. A failed frozen-33
    trial is reported as-is; no re-selection afterwards.
23. Sequencing: screen only after D7+D4 and the D5
    verdict (queue position 5, after D5, before E2),
    plus a 3-track dump calibration (approx. 637 MB raw
    bound; unsigned ceiling expectation <= 0.10%, referent unnamed, not a pass/fail threshold (§2.7d); must not displace
    D7/D4); one heavy job at a time [W22:117-118;
    header]. Baseline includes surviving D5 in its
    then-current state, identically in all arms [W25, §4].
    Generic prior-art check (generic Huber/IRLS,
    ridge/shrinkage; clean-room, no originality claim)
    done wave 32 (§2.8); formal-FTO gating decision open.

### 2.7 items (f closed waves 38-41; rest OPEN, blocking)

a. **Baseline re-pin post-D5.** Rule frozen, pin does not
   exist yet; WAVE19 "post-h64-verdict pin" superseded.
   Invalidation rule frozen wave 33: any encoder-affecting
   change (code, tables, effort/portfolio parameters)
   after dumps invalidates dump + screen; re-dump on the
   new pin. Docs-only changes do not. Pin itself closes
   only when D7+D4+D5 verdicts are recorded and the exact
   head/binary is named.
b. **Encoder-cost cap.** OPEN (wave-34 pre-registration;
   no value/metric/hardware sourced [W19:87-88], none
   invented — B14's ~2x e6 wall was an outcome, not a
   gate). Cost driver, per arm: F7-only <=10 solves,
   F1-only <=10 IRLS iterations at one alpha, combined
   <=10 alpha x <=10 iterations; exact evaluation per
   final quantised variant, not per iteration. No arm is
   killed, selected, or blocked from integration on
   encoder cost until a cap {metric, denominator,
   hardware/pin, threshold, consequence} is frozen in
   the probe header BEFORE any B saving_pct is read.
   Until then cost is reported only: exact evaluations
   and solves per eligible leaf, wall ratio vs the
   pinned baseline on identical hardware/tracks/effort,
   peak RSS. A cap set after seeing B savings is
   post-hoc and must be declared as such. Screen-budget
   (core-hours/RAM logistics) is a separate constraint,
   not this product cap.
c. **IRLS numerics.** Delta, <=10 iterations,
   fail-closed, post-quantisation exact frozen.
   Frozen wave 33 from shipped code: G/g/p/rows/signal/
   history per the OLS/B14 gain-trend paths; quantisation
   llround, |scaled| <= 2^20, combined L1 <=
   min(64<<shift, 2^22) (encoder bound, stricter than the
   decoder's); double precision, partial-pivot solve,
   pivot < 1e-18 fails closed; kind/order/shift/cascade
   retained, identical-coefficient variants dropped.
   Menu alpha vs shipped lambda decided wave 38
   (§2.7f: add; alpha=0 = shipped-lambda OLS solve, not
   necessarily the incumbent leaf fit). Still open:
   IRLS diagonal basis (tr(G)/p from original unweighted
   Gram vs each iteration's Huber-weighted Gram — part
   of the arm definition, must freeze before probe),
   MAD population/constant/zero handling, sigma fixed
   vs updated, Huber weight update, initialisation,
   convergence.
d. **Calibration decision rule.** PART-FROZEN wave 34:
   calibration is logistics-only — dump bytes/track,
   eligible-leaf coverage, bit-for-bit recompute assert,
   wall/RAM, extrapolated 87-track dump size; NO
   saving_pct is read (it is consistently a *dump*
   calibration, items 18/§3). OPEN: the 3 track IDs
   (named in the probe header before dumping, chosen by
   a stated rule, not by expected gain), the
   extrapolated-size/RAM budget, and the proceed/stop
   consequence. "Ceiling <= 0.10%" is an unsigned
   expectation with no named referent (F1-only?
   combined? — cf. banned 0.10+0.03 sum), not a
   pass/fail threshold, until its referent is named.
e. **e6->e8 transfer.** OPEN (wave-34 scoping): frozen
   negatives — e6 B saving is not evidence of e8 saving
   (eligible population/incumbent differ by effort); the
   +0.02% screen and gate thresholds are independent; a
   failed e8 frozen-33 trial ends the lane as-is, no
   e6-based appeal, no re-selection [W19:87-88]. OPEN,
   to freeze before the screen runs: whether an e8
   validation pre-gate precedes the one frozen-33 touch
   (protects the touch, but selects further on
   already-contaminated B), and which efforts an e8
   pass authorises (§2.7h). Integration claim scoped
   to exactly the effort(s) trialled.
f. **Arm vs alpha-menu definition. FROZEN wave 38**
   (coordinator methodological freeze, pre-dump, no
   saving read; to be reported to owner via
   WAVE38_AUDIT — coordinator freeze, not owner
   ratification; selection-bias posture: B selects,
   frozen-33 confirms, A decides nothing outside the
   full-87 branch below). Arm table, in order
   (order = arm-tie "simplest mechanism", §2.7h):
<!-- F7F1-ARM-TABLE-BEGIN -->
   0. **Off** — incumbent exactly as pinned; denominator
      only, not a selectable arm, saving 0 by
      construction.
   1. **F7-only** — OLS ridge, alpha menu item 3 (10
      values), one alpha per eligible leaf: kind 3 over
      `q_i` alone, kind 5 jointly over `q_i`+`c_i`
      (arms 2-3 same eligible kind-3/5 population); **add** relation: diagonal +=
      `alpha*tr(G)/p + lambda_shipped`,
      `lambda_shipped = tr(G)/p*1e-7 + 1.0` (§2.7c), so
      alpha=0 reproduces the shipped-lambda OLS solve —
      NOT necessarily the incumbent leaf fit (incumbent
      may come from autocorrelation/Levinson, B14, DDS,
      inherit/bundled finals; there alpha=0 is a fresh
      OLS refit whose wins must be reported separately
      as OLS-refit/no-shrinkage, not shrinkage gain).
      Identical-coefficient variants dropped post-
      quantisation; <=10 variants/leaf, <=9 only when
      the drop fires. Shrinkage is not confounded with
      lambda removal.
   2. **F1-only** — Huber IRLS, <=10 iterations,
      alpha set {0} meaning no menu shrinkage, shipped
      lambda retained in every iteration solve (alpha=0
      here does NOT remove lambda); exact evaluation of
      the final quantised variant only (<=1/leaf).
   3. **F1+F7** — Huber ridge IRLS (not sequential),
      <=10 iterations per alpha, menu item 3, add
      relation as arm 1 (<=10 variants/leaf).
<!-- F7F1-ARM-TABLE-END -->
   Every arm reported forced (diagnostic only: forced
   results cannot select, kill, gate, or trigger the
   full-87 rerun) and exact-admitted (the only
   decision surface, items 9/21-22). **Role of A:
   diagnostics-only** — A and B reported separately,
   never pooled, per-track exact-admitted delta_bytes
   and win/loss counts; A cannot select/kill/gate/
   trigger a rerun (arm-selection on A is rejected
   conservatively: it would contaminate A; item 15
   itself only makes B selection-contaminated and
   frozen-33 the sole confirmatory population).
   **Forced and global-alpha diagnostics FROZEN wave 39**
   (coordinator methodological freeze, decision-free,
   pre-dump, no saving read): for each eligible leaf and
   selectable arm, the forced variant is the surviving
   distinct post-quantisation variant with smallest exact
   leaf bits (equal-bit alpha tie -> smallest alpha;
   F1-only alpha=0 only), applied for diagnostic
   accounting even when >= incumbent; if every variant
   fails closed / is rejected post-quantisation / is
   dropped coefficient-identical to incumbent, forced
   leaf = incumbent, forced delta contribution 0, reason
   counted. Forced reported separately A/B, cannot
   select/kill/gate/trigger rerun; whole-file forced
   accounting remains subject to inheritance-source
   two-pass definition below. Global-alpha applies to
   F7-only only: each item-3 menu alpha incl. 0 applied
   to every eligible leaf, exact-admitted per leaf only
   when strictly smaller than incumbent (failed/rejected/
   identical retain incumbent), reported separately A/B,
   alpha=0 labelled OLS-refit/no-shrinkage, no decision
   reads it. Both reuse already exact-evaluated variants,
   add no exact evaluations. **Best passing arm:** passing =
   exact-admitted aggregate B `saving_pct >= +0.02%`
   (unrounded aggregate bytes, item 21); best = maximum
   aggregate saved bytes on B among passing arms
   (same denominator, so max saving_pct); exact
   saved-bytes tie -> lower table index. No passing
   arm = all killed on B, subject only to the §2.7g
   full-87 anti-false-kill rerun, which applies ONLY
   when no arm passes on B (if an arm passes on B,
   B-best stands; no later rerun recomputes it): if
   that rerun is triggered under a future §2.7g freeze,
   passing/best are recomputed by this same rule on the
   full-87 aggregate (selection-contaminated, disclosed;
   in that branch A bytes are pooled, so A tracks CAN
   flip passing/best — the diagnostics-only rule above
   does not hold there). Nested-arm multiplicity accounting FROZEN
   wave 40 (coordinator methodological freeze,
   decision-free, pre-dump, no saving read): accounting/
   reporting only -- arms, menu, admission, kill,
   best-arm, gate, rerun unchanged; NO multiplicity
   penalty/adjustment to any saving/threshold/selection
   (that would contradict the frozen best-arm rule and
   needs a new freeze before B is read); this diagnostic
   cannot select/kill/gate/trigger the full-87 rerun.
   Identity precondition: the future §2.7c freeze MUST
   use identical IRLS settings in arms 2 and 3 except
   alpha, else the arm difference is not attributable to
   shrinkage; until §2.7c freezes, nested identity is
   UNVERIFIED (gross counts only, no dedupe credit, no
   >= claim). Counts per eligible leaf, per population
   (A, B separately; full-87 only in its frozen branch):
   s2 in {0,1} / s3 <= 10 attempted variant-level IRLS
   runs (fail-closed attempts count, pre-solve
   convergence stop does not; iteration linear solves,
   <=10 arm-2 / <=100 arm-3, reported separately if at
   all), e2 in {0,1}, e3 <= 10 distinct surviving
   post-quantisation variants exact-evaluated; gross
   G_s (variant runs), G_e <= 11/leaf.
   Shared-solve credit = s2 iff identity holds and arm
   3 alpha=0 solve sequence equals arm 2's (asserted;
   mismatch halts reading as accounting bug); shared-eval
   credit = 1 iff e2=1 and arm 3 alpha=0 surviving
   variant has identical quantised coefficients, status
   and exact bits, else 0 (failed/rejected/identical in
   both earns none). Unique U = G - credits, defined
   only under verified identity (then U_e <= 10/leaf);
   until then gross counts only, U undefined. Report gross, credits, unique AND executed
   counts with cache on/off declared in probe header;
   wall/RSS (§2.7b) measured on executed work only, never
   derived from unique counts. No credit across arm 1
   (OLS) vs arms 2-3. Decomposition (diagnostic): per
   leaf exact-admitted B_inc/B2/B3 (incumbent on ties,
   alpha tie smallest); conditional on identity,
   B3 <= B2 <= B_inc per leaf, menu increment
   m = B2-B3 >= 0 bits, report sum(m), arm saved bits,
   leaf counts B3<B2 / B3=B2<B_inc / B3=B_inc, A/B
   separate, never pooled outside frozen full-87.
   Whole-file saved3-saved2 is an arithmetic difference
   only, NO >= claim (retained after the wave-41
   inheritance freeze: whole-file difference also
   carries the discrepancy term below). Violation of
   B3<=B2 under claimed identity or any count bound
   halts reading as accounting bug; leaves never
   dropped to repair it.
   Inheritance-source two-pass accounting FROZEN wave 41
   (coordinator methodological freeze, decision-free,
   pre-dump, no saving read): item 10 already excludes
   inheritance sources and item 11 already excludes
   form-0 leaves; this freeze only defines "source"
   operationally from shipped decoder semantics. Pass 1
   (Off/incumbent tree only, arm-independent): walk each
   frame/stream in decode order, prev_lpc reset per
   frame and stream, updated after every kind-3/4/5/7
   leaf exactly as the decoder does (form-0 leaves
   included, with their expanded spec); a leaf is an
   inheritance source iff a later form-0 leaf in the
   same frame/stream reads its order/shift/coefficients
   as prev_lpc. A mere potential predecessor that no
   form-0 leaf inherits from is not a source. Eligible
   set for every arm (exact-admitted, forced, and
   global-alpha alike) = items 10/11 eligibility minus
   marked sources; the same set in all arms. Pass 2:
   apply arm variants only to eligible leaves; the
   segment tree, leaf kinds/orders/shifts/cascades,
   decorrelation mode, and the form-0 set are frozen
   from Off -- no re-run of inherit/mode-3/bundled/DDS/
   split trials, no form-0 leaf created or deleted.
   Assert leaf-by-leaf tree identity vs Off except
   eligible-leaf coefficients (kind 5: q_i and c_i),
   and assert every form-0 leaf's inherited
   order/shift/coefficients are bit-identical to Off;
   assertion failure halts the reading as an accounting
   bug, leaves never dropped to repair it. Whole-file
   bytes from a complete recompute of the excerpt file
   are authoritative for items 19/21/22; the sum of
   eligible-leaf exact delta_bits is reported separately
   alongside the discrepancy D_bits = 8*delta_bytes -
   sum(eligible delta_bits), per arm and per population
   (A, B separately; full-87 only in its frozen branch),
   for exact-admitted and forced accounting alike.
   D_bits is not asserted zero (byte padding and
   unchanged-leaf entropy context, e.g. cross-residual
   context, can contribute); it is reported, never
   absorbed into leaf deltas. Item 9 disposition
   (wave-42 freeze, owner-visible): a per-track
   whole-file regression in an exact arm, with leaf
   deltas and D_bits separately reported and all
   tree/form-0/header asserts passing, is a valid
   negative result for that arm (saving computed
   as-is, kill rules apply normally), not an
   accounting bug -- D_bits context effects can
   legitimately outweigh leaf gains. Assert failure
   still halts the reading as an accounting bug. Report counts per
   population: form-0 leaves, marked source leaves by
   kind, otherwise-eligible leaves excluded as sources,
   and final eligible leaves. This freeze changes no
   arm, menu, admission, kill, best-arm, gate, or rerun
   rule, and grants no whole-file >= claim for
   saved3-saved2. §2.7f is then fully closed.
   Wave-42 accounting-scope pins (decision-free):
   delta_bits = variant minus incumbent complete
   leaf bits (kind/order/shift/coefficient syntax +
   NLMS syntax + warmup + entropy payload) under
   identical per-leaf entropy method/mode; pass 2
   additionally freezes wasted-bits, per-leaf
   entropy method/mode, frame count/sizes, and file
   header/metadata (asserted byte-identical), so
   D_bits cannot silently absorb re-chosen entropy
   modes. Kinds 0/1/2/6 never update `prev_lpc`
   (shipped decoder semantics); `prev_lpc` persists
   across DP intervals within a stream; streams are
   walked in decode order (swapped order recorded).
   Kind-5 source exclusion forgoes c_i-only refit
   in v1, declared conservative. Dump identity
   (§2.7g, partial freeze): each dump leaf record
   carries track id, frame index, stream index in
   decode order, leaf ordinal within frame/stream,
   kind, form-0 flag, and (for form-0) the source
   leaf ordinal from pass 1; the probe asserts the
   source links reproduce the decoder `prev_lpc`
   walk before any arm is scored. Dump
   format/coverage otherwise remain OPEN.
   Wave-43 reconciliation (decision-free): §2.3
   item 9 and §3 "any exact-arm per-track regression
   halts" are superseded by the wave-42 item-9
   disposition above -- regression with all asserts
   passing is a valid negative; only assert failure
   halts. "Frame count/sizes" means frame count and
   per-frame sample lengths, not byte sizes.
   "Header/metadata byte-identical" excepts
   seek-table byte-offset values and any total-size
   field (record lengths unchanged, values recomputed
   deterministically from arm frame byte sizes); any
   other header/metadata difference or record-length
   change is an assert failure. `delta_bits` excludes
   segment-tree/DP-interval and frame/header syntax;
   those appear only in `delta_bytes`/`D_bits`.
   Eligibility completion (wave 43): no bit-depth,
   channel-count, decorrelation-mode or swapped-order
   exclusion beyond items 10/11/17; kind 3 eligible
   in any stream incl. mono; kind 5 eligible only as
   second decoded stream of a 2-channel frame
   (reference = first decoded stream, swapped frames
   included; shipped decoder semantics). Counts and
   exact-admitted `delta_bytes` reported stratified
   by bits-per-sample, channels, decorrelation mode
   and swapped flag; no subgroup may select/kill/gate.
   Exact evaluation: variant leaf bits measured with
   every encoder parameter exactly as the pinned
   encoder used for the incumbent leaf at screen/gate
   effort, recorded per leaf, entropy method/mode
   forced to the incumbent's; only `q_i` (and kind-5
   `c_i`) change. If the shipped measure path cannot
   force method/mode, the probe must add a forcing
   path and assert bit-for-bit recompute of every
   incumbent leaf's exact bits before any arm is
   scored; assert failure halts the reading.
   The probe header must
   reproduce this arm table verbatim with the spec
   commit that froze it, before any dump. This freeze
   closes §2.7f (forced/global-alpha wave 39,
   nested-arm accounting wave 40, inheritance-source
   two-pass accounting wave 41):
   §2.7a baseline re-pin, §2.7c IRLS
   numerics remainder (incl. diagonal basis above),
   §2.7g, and owner items b/d/e/h (parts of b/d are
   coordinator-freezable mechanics; only threshold/
   consequence/budget are the owner's) remain open, so
   the screen still cannot run.
g. Also unstated: A/B hash rule + track lists (obvious
   performer-hash variants do not reproduce 43/33,
   wave-33 check; rule must be chosen and lists frozen
   pre-dump, counts then derived — searching rules to
   hit the counts would be a re-roll), dump
   format/coverage, full-87 rerun trigger.
   Closed: frozen-33⊂heldout-118 (wave 32, §2.8);
   `len` unit = samples, crop = manifest excerpt native,
   kind-5 channel eligibility (wave 33, items 10/17).
h. Missing opens (wave 33; part-frozen wave 34):
   - Integration effort gate OPEN: B14 precedent
     effort >= 6 and screen at e6 suggest e6+, but the
     only confirmatory trial is e8; decide e6+ vs e8+
     and record before the frozen-33 touch; efforts
     not trialled declared unconfirmed either way.
   - Done-flag FROZEN by shipped precedent (gain-trend/
     bundled/inherit set after eligibility, before the
     trial, once per node, never cleared; done != ran):
     f7f1_done set after eligibility (kind 3/5,
     order >= 1, len >= 8192, not inheritance
     source/form-1/form-3/hybrid) and before any trial,
     never cleared/reused, set even if all variants
     fail/drop; call sites terminal + e9 close-split
     parent (as shipped finals), after run_inherit(),
     before phase-4.
   - Tie-breaking FROZEN: incumbent ties keep incumbent
     (already frozen); alpha-vs-alpha equal-bits ties
     smallest alpha; arm-vs-arm ties simplest mechanism
     (arm order in the §2.7f table; format surface is
     identical across arms).
   - Exact-evaluation count FROZEN: all distinct
     post-quantisation variants exact-evaluated
     (<=10/arm/eligible leaf; identical variants
     dropped) — items 3/8 already imply this; a
     screened subset would be a new unsourced method
     and a new arm requiring re-freeze before B is
     read; cost control is §2.7b, not silent screening.
   - Formal-FTO gating OPEN, owner decision: gate
     probe/build vs integration vs release only;
     recorded, with decision owner, before that stage
     starts. Generic prior-art check (wave 32) is not
     a legal FTO opinion; shorthand must not read
     "FTO done/cleared".

**§2.7 decision options sharpened (wave 37; options only,
nothing decided or invented).** Anchors: kill/integrate
0.02% whole-file exact (§2.6 items 21-22); hypothesised
F1 0.02-0.10% / F7 0.00-0.03% unsigned judgement, not
measurements (§2.1, §1); alpha menu 10, IRLS <=10
iterations, exact eval <=10/arm/leaf; dump raw bound
~159M channel-samples / ~637 MB int32 (§2.5 item 18); B14
measured -0.218% total 9/9 crops e6 at ~2x e6 wall as
outcome not gate. (b) Cap options: report-only
indefinitely (interim report-only state; §2.7b requires a cap freeze or owner ratification of report-only before B is read), wall-ratio cap vs
pinned baseline, work cap (already bounded by menu/
iteration/eval caps), peak-RSS cap -- each needs a
consequence (kill arm / block integration / report-only);
owner decides threshold+consequence or ratifies
report-only; coordinator can freeze metric/reporting
mechanics light. A cap tighter than B14's outcome would
kill a lane whose hypothesised gain is smaller than B14's
measured gain. (d) Ceiling options: delete it, name the
referent (F1-only/F7-only/combined; combined is not the
banned 0.10+0.03 sum) as expectation only, or promote to
pass/fail (contradicts logistics-only part-freeze);
owner decides only resource budget + proceed/stop
consequence; selection rule/extrapolation mechanics are
coordinator-freezable light. (e) Pre-gate options: none
(best e6-B arm straight to the one frozen-33 e8 touch),
e8 validation-B pre-gate, e8 full-87 pre-gate; trade-off
is protecting the one-shot touch vs further selection on
contaminated B + e8 slot time -- owner's risk-posture
call; claim scoping/no-appeal recording freezable light,
threshold value is not (reusing +0.02% needs explicit
ratification). (f) Arm table/A role/best-arm rule are
coordinator-freezable light pre-dump (PROPOSED items are
coordinator-approval; owner informed of selection-bias
posture): plausible 4-arm set vs reduced set, alpha=0
lambda declaration (§2.7c), A diagnostics-only vs
arm-selection (rejected conservatively wave 38; not a literal item-15 contradiction) vs global-alpha
diagnostic, best-arm max-B-saving vs simplest-passing vs
a-priori combined. Not frozen wave 37; superseded by
the §2.7f wave-38 freeze above. (h) Owner decides
effort gate e6+ (B14 precedent; e6/e7 then unconfirmed)
vs e8+ (only confirmatory trial) and formal-FTO stage
(probe/build vs integration vs release); nothing else
freezable, record decisions with owner+date before the
relevant stage.

### 2.8 Manifest verification + generic prior-art check (wave 32)

Manifest verification (light, text manifests only; no audio
read, no dump): the 11 manifests in `docs/corpus/`
(`real-v1` + `extra`..`extra10`) contain 12+7+10+51+27+15+
72+64+67+62+62 = 449 tracks, no duplicate `file` values.
Applying the frozen `tools/corpus_splits.py` performer-hash
rule reproduces train 244 / validation 87 / heldout 118,
261 performer strings (137/64/60 by split), splits-JSON
SHA-256 `a7b500f796b4790f2824d9ae255fd626f1ba08ebab33ec4528d76046839335a1`
and concatenated-manifests SHA-256
`635c2a4e422067e6ebea5c04314a1b035fbe5f2c0f1aaff4915382acde943bb3`,
both exactly as frozen in `docs/AI_CORPUS449_FREEZE.md` §2.
Frozen-33 mapping: all 33 keys of
`docs/corpus/competitors-heldout-2026-12-15.json`
(SHA-256 `5f5b67ac6c93716910b08c76579b92e639a36627fc341a0f1aa4547d8231a407`)
match a manifest track by file stem, and every one falls in
the heldout split — frozen-33 subset-of-heldout-118 is
verified at manifest level. A/B: 43+44 = 87 tracks and
33+31 = 64 performers are arithmetically consistent with
validation-87/64, but the A/B hash rule and track lists are
still OPEN (§2.7g): no A/B list is frozen by this check, and
the probe header must still record rule + lists + hash
pre-dump. Licence state is as recorded per manifest; this
check re-verified counts/splits/hashes, not licences.

Generic prior-art check (generic methods only, as scoped in §1
and §2.6 item 23): Huber M-estimation dates to Huber
(1964), IRLS is its standard solver, ridge shrinkage to
Hoerl & Kennard (1970) / Tikhonov regularisation (1943),
and `delta = 1.345 * sigma_hat` is the textbook Huber
tuning constant — all decades-old generic statistics, no
originality claimed, clean-room implementation required
(no code copied from any existing implementation; record
provenance if a reference is consulted while coding).
Encoder-only refit with zero format/decoder change means
no decoder-side technique is introduced, but that does not
bound encoder-method claims. This discharges the spec's
prior-art check at the generic-method level only; it
is not a legal freedom-to-operate opinion and no
patent-database search was performed — application-specific
claims (e.g. robust LPC refit in a lossless codec) were
not searched, so residual legal risk is recorded, not
cleared. Shorthand references to this section must not
read "FTO done/cleared". Whether a formal FTO opinion
gates the build or only a release is an unrecorded
decision (§2.7h); nothing here authorises a build while
§2.7 items remain OPEN.

### 2.9 Wave-44 mechanics pins (coordinator methodological freeze, pre-dump, no saving read; owner items b/d/e/h unchanged)

Scope: closes the mechanics remainder of §2.7c
(IRLS), §2.7g (A/B rule, full-87 trigger, dump
format/coverage), and the reporting/selection
mechanics of §2.7b/§2.7d. It does NOT decide: any
encoder-cost cap or consequence (§2.7b), any
calibration size/RAM budget or proceed/stop
consequence (§2.7d), any e8 pre-gate (§2.7e), the
integration effort gate or formal-FTO stage
(§2.7h), or the §2.7a baseline pin (which still does
not exist). The screen still cannot run until §2.7a
and the owner items are recorded and sequencing
(D7+D4, D5 verdict, calibration) is satisfied.

#### 2.9.1 IRLS numerics (§2.7c remainder, closed by this pin)

Rows/features/target are exactly the shipped OLS/B14
domain: wasted-bit-shifted decorrelated stream
values; kind 3 has p = order features x[n-1-i];
kind 5 has p = order + 8, adding reference features
ref[n-j], j = 0..7, ref = first decoded stream in
its wasted-bit-shifted domain, ref[k] = 0 for k < 0
(decoder rule). Fit rows are n in [begin, offset+len),
begin = max(offset, order); target y[n] = x[n]. G0/g0
are the unweighted Gram/rhs over those rows,
accumulated in double, rows ascending, upper triangle
then mirrored, term association (w*f_i)*f_j and
(w*f_i)*y (w = 1 unweighted). The diagonal basis is
the ORIGINAL unweighted Gram for every arm and
iteration: diagonal += alpha*tr(G0)/p +
lambda_shipped, lambda_shipped = tr(G0)/p*1e-7 + 1.0
(§2.7f add relation; shipped lambda in codec.cpp
OLS/joint paths). Alpha therefore means the same
thing in arms 1/2/3 and does not drift as Huber
weights shrink. Arm 1 uses this same direct Gram
(alpha = 0 is the shipped-lambda OLS solve in exact
arithmetic; bitwise identity with the shipped
lag-prefix Gram is not claimed).

Initialisation is the incumbent itself: a_inc =
q_i/2^shift (kind 5: c_i/2^shift appended), no
initial solve. Initial float residuals r_n = y[n] -
f_n.a_inc over the fit rows (no integer rounding/
shift-floor). Scale is fixed for the whole variant:
med = median(r_n), MAD = median(|r_n - med|),
sigma_hat = 1.4826*MAD, delta = 1.345*sigma_hat.
Median of an even count is the mean of the two middle
values after ascending sort in double. If MAD == 0
or sigma_hat/delta is non-finite, the variant fails
closed to the incumbent and is counted; no epsilon
floor is substituted.

Exactly 10 Huber-weighted solves per variant (the
§2.7f iteration-solve bound counts these; there is
no eleventh initialisation solve): weights w_n = 1
if |r_n| <= delta, else delta/|r_n| (r_n = 0 gives
w_n = 1), recomputed from the current iterate's float
residuals before each solve, delta fixed; solve
(F^T W F + diag) a = F^T W y by the shipped
partial-pivot double solver, pivot < 1e-18 fails
closed. No convergence tolerance: the only early
stop is a bitwise-identical successive iterate (a
deterministic fixed point), with executed iterations
counted. Any non-finite residual, weight, Gram
entry, or coefficient fails the whole variant closed
(previous iterates are never substituted). Only the
final iterate is quantised (llround, incumbent shift,
|scaled| <= 2^20, combined L1 <= min(64<<shift,
2^22), identical-coefficient variants dropped) and
exact-evaluated. Arms 2 and 3 use identical settings
except alpha, so arm 3 at alpha = 0 is exactly arm 2
(the §2.7f nested-identity precondition); mismatch
halts the reading as an accounting bug.
Fail-closed/rejected/identical counts are reported
per arm and population (A/B separately). Efficacy is
unmeasured; fixed-10/no-tolerance and incumbent-init
are methodological choices, not evidence of gain.

#### 2.9.2 Exact-evaluation forcing completion (wave-43 pin, completed)

The forced identity is the triple (entropy method,
mode, submode): method 0 Rice / 1 arithmetic / 2
partitioned Rice / 3 bitplane; mode -1 unless method
3; submode -1 unless method 3 mode 3, where submode
0 = bundle, 1 = mlp48, and mode 4 = bundled C4/C5
escape. (Shipped `write_leaf` returns only method/
mode_out and the mode-3 submode is lost there, so the
dump must record the triple from the winning call.)
The dump records the triple plus the winning
write_leaf call's allow_arith, entropy_effort, and
try_bundled values and the full EntropyMeta. Forcing
supersedes candidate generation: within the forced
triple, sub-parameters are re-derived from the
variant residuals by the shipped rules (Rice k;
partitioned order and per-partition k; bitplane max
plane; bundled forms re-trialled with no comparative
admission bound). Comparative admission and
byte-limit abandonment are disabled in the forcing
path (unbounded limits): a forced variant larger
than the incumbent still returns its exact bits. An
empty payload from an unbounded trial is a probe bug
and halts the reading, except bundled mode 4
returning no applicable form, which counts as an
exact-evaluation failure for that variant (exact arm
retains the incumbent; forced accounting uses the
incumbent with reason counted). Cross residuals,
cross_offset, cascade, warmup, stream_bits, wasted,
decorrelation, depth, and meta are identical to the
incumbent leaf; only q_i (and kind-5 c_i) change;
residuals are recomputed by the shipped integer path.
Leaf bits exclude the segment-tree split bit
(delta_bits excludes tree syntax); the probe measures
write_leaf alone, not the try_exact writer. Before
any arm is scored the probe asserts bit-for-bit
recompute of every eligible incumbent leaf's exact
bits and (method, mode, submode) under forcing, and
byte-identical reconstruction of the whole Off
excerpt file from the dump; either failure halts the
reading. Recorded inconsistencies (arithmetic/
bitplane with allow_arith false; submode 1 with
entropy_effort < 8; mode 4 with try_bundled false)
halt the reading. The shipped path does not force;
the probe must add this forcing path (implementation
owed, unverified).

#### 2.9.3 A/B rule and full-87 trigger (§2.7g, closed by this pin)

A/B assignment reuses the frozen corpus split hash,
with no new seed and no rule search: bucket =
int(sha256(performer.strip().lower().encode()).
hexdigest()[:8], 16) % 100, performer exactly as
tools/corpus_splits.py resolves it (performer, else
artist, else file). Validation tracks (bucket
60..79) split as A = bucket 60..69, B = bucket
70..79. This is performer-disjoint by construction.
Track lists (file values, byte-sorted), derived
track/performer counts, and a SHA-256 of the
canonical lists are recorded in the probe header
pre-dump. The former 43/44-track and 33/31-performer
figures are retired as targets: derived counts stand
whatever they are, and comparing alternative rules
against them, or re-rolling on an inconvenient
split, is prohibited. Validity asserts only: A and B
non-empty, disjoint, union = validation-87,
performer-disjoint, no train/heldout track present;
failure halts and is escalated, never repaired by a
new rule. Lists/counts are deliberately not computed
in this wave (computing alternatives invites
rule-shopping); the coordinator applies this rule
once, pre-dump.

Full-87 trigger is automatic and unconditional: iff
no selectable arm passes on B (exact-admitted
aggregate saving_pct >= +0.02%, unrounded bytes,
item 21), exactly one full-87 rerun of ALL
selectable arms runs on the same pin, effort, and
dumps, with passing/best recomputed on the full-87
aggregate by the §2.7f rule (denominator = A_off +
B_off excerpt bytes; never an average of
percentages). If any arm passes on B there is no
rerun, whatever A shows. Forced and global-alpha
diagnostics cannot trigger it; an assert failure
halts and cannot be repaired by rerunning. There is
no second rerun and no discretionary near-miss
trigger.

#### 2.9.4 Dump format and coverage (§2.7g, closed by this pin)

One dump file per excerpt track, same format for
calibration and screen. Canonical binary, no
compression, no optional fields: magic "F7D1", u32
version = 1, u32 header length, header JSON (UTF-8,
sorted keys), then records of u8 type + u64 payload
length + payload + u32 CRC-32C of payload. Integers
are little-endian fixed width (u64 counts/offsets/
bits, i64 signal, u64 cross z, i32 coefficients, u8
flags/method); strings are u32 length + UTF-8;
arrays are u64 count + elements. Unknown version/
type, trailing bytes, CRC mismatch, or any count
exceeding remaining payload (checked before
allocation) refuses the dump.

Header: spec commit, encoder pin commit and binary
SHA-256, effort, track file id, A/B label,
manifest-set SHA-256, excerpt file SHA-256, sample
rate/channels/bits-per-sample, frame sample lengths,
Off excerpt bytes and SHA-256. Frame record (every
frame, decode order): index, sample offset/length,
decorrelation mode and generalized k, swapped flag,
decode order, per-stream wasted bits and stream_bits,
frame header bytes verbatim (covers DP/sparse/section
wrappers), and for 2-channel frames the first-decoded
stream's cross state (z array + known mask, by frame
position). Leaf record (every leaf of every stream,
decode order, all kinds): wave-42 identity fields
(track, frame, stream in decode order, ordinal, kind,
form-0 flag, form-0 source ordinal) plus stream
index, interval index (0 if not DP-segmented),
segment offset/length/depth, full PredictorSpec
(order, shift, coeffs, cross_coeffs, pitch lag/gain,
constant, cascade fields, inherit flag, section
flags, synth block program for kind 6), entropy
triple and winning-call parameters and EntropyMeta
(§2.9.2), warmup, exact leaf bits excluding the
split bit, the leaf's encoded bitstring with bit
length, and eligibility/source flags (derived; probe
asserts they reproduce the pass-1 walk). Eligible
leaves additionally carry the signal window [base,
offset+len) and, for kind 5, the reference window,
with base/begin recorded (base = begin - max(order,
7) for kind 5, begin - order otherwise, clamped at
0; zero-fill rules of §2.9.1 apply outside).
Unchanged leaves are reconstructed from their stored
bitstrings; arm files reuse frame header bytes and
recompute only seek-table offsets/total size (wave-43
exception). A sidecar manifest records per-dump
SHA-256, bytes, leaf and eligible-leaf counts. The
existing residual dump (JSONL v1) is not this format
and must not be reused as-is: it lacks pin/track
identity, signal history, reference, cross state,
exact bits, and submode. Scoring streams one track
at a time; only aggregates are retained. No probe
exists; dump size/RAM/coverage are unmeasured until
calibration.

#### 2.9.5 Cost reporting mechanics (§2.7b; report-only, no cap)

Three quantities are reported separately and never
conflated: (i) probe logistics wall/CPU time and peak
RSS per phase (dump/Off encode, scoring per arm,
reconstruction), monotonic clock, hardware, thread
count, GPU on/off, cache state, and repetition count
(fixed in the probe header before any B saving is
read; every run reported, summary = median and
range; a single screen pass is declared n = 1);
(ii) work counts per eligible leaf and population:
Gram multiply-adds (rows*p*(p+1)/2 + rows*p per Gram
build), solves, IRLS iterations executed, exact
evaluations, fail-closed/rejected/identical counts,
with incumbent recompute-assert evaluations and
dump/Off work counted separately from arm work, and
forced/global-alpha reuse counted as zero extra
evaluations; (iii) integrated-encoder cost, which
the dump probe does not measure and must not be
presented as measuring: it is measured only if/when
an integrated build exists, as wall ratio vs the
pinned baseline on identical hardware/tracks/effort.
Peak RSS is the process peak (method recorded) per
phase; if arms share a process, the cumulative peak
is declared as such. No arm is killed, selected, or
blocked on any of these numbers until the owner
freezes a cap or ratifies report-only before B is
read (§2.7b, unchanged).

#### 2.9.6 Calibration mechanics (§2.7d; logistics-only, no budget)

Calibration tracks are chosen by rule, not expected
gain: order validation-87 by
sha256("flitzsound-f7f1-calibration-v1" + NUL + file)
ascending (tie: file byte order), skip any track
whose performer (normalised as §2.9.3) matches an
already-selected track, take the first 3; IDs are
recorded in the probe header before dumping.
Replacement is allowed only for an unreadable track
or manifest mismatch (next in the same order,
disclosed); large, slow, or low-coverage tracks are
never replaced. Calibration dumps use §2.9.4, are
throwaway (never reused for the screen; the screen
re-dumps all 87 under its own header), and
calibration mode must not score arms or emit any
saving_pct field: it reports only dump bytes,
eligible-leaf/sample coverage, recompute and
Off-reconstruction assert results, wall/RAM per
phase. Extrapolated 87-track dump size is reported
three ways -- mean bytes/track x 87; bytes per
excerpt-second x total validation seconds; bytes per
channel-sample x total validation channel-samples --
with the maximum as the headline logistics figure.
Peak-RAM extrapolation assumes the §2.9.4
one-track-at-a-time streaming (calibration peak per
track reported; no linear-in-87 RAM claim). Whether
the extrapolated size/RAM proceeds or stops, and the
referent of the unsigned "<= 0.10%" ceiling
expectation, remain owner decisions (§2.7d,
unchanged); calibration itself evaluates no ceiling
because it reads no saving.

#### 2.9.7 Stale-text corrections (applied wave 44)

§2.3 item 9 and §3 "any exact-arm per-track
regression halts" are replaced by the wave-42 item-9
disposition (regression with all asserts passing is
a valid negative; assert failure halts). §3 Arms and
§4 references to open bit-depth/kind-3 stereo
eligibility are closed by the wave-43 eligibility
completion. Pointers to OPEN IRLS/A/B/dump/trigger
mechanics now point to §2.9.1/2.9.3/2.9.4. §2.7a/e/h
and the owner parts of §2.7b/d remain open exactly as
written.

### 2.10 Wave-45 mechanics pins (coordinator methodological
freeze, pre-dump, no saving read; owner items b/d/e/h
unchanged)

#### 2.10.1 Cross-context arm reconstruction (validity)

Leaf admission/selection is unchanged: exact bits are
measured under the incumbent cross state (§2.9.2).
Whole-file arm reconstruction is a separate, validity-
preserving step. In a 2-channel frame, a first-decoded-
stream eligible leaf admitted (exact arm) or applied
(forced arm) with changed coefficients changes that
leaf's coded (post-NLMS) residuals, hence the cross
state the decoder derives for the second stream.
Splicing second-stream bitstrings encoded under the
incumbent cross state can therefore produce an invalid
file, not merely a D_bits discrepancy. Reconstruction
therefore: (i) rebuilds the arm cross state from the
dump cross state by replacing, at offset+warmup, the
coded residuals of every changed first-stream eligible
leaf (known mask unchanged; constant/verbatim leaves
contribute nothing, as shipped); (ii) re-encodes, under
the arm cross state and their forced triple, every
second-decoded-stream leaf with method 3 mode 2, 3, or
4 -- eligible leaves with their selected variant spec,
all other such leaves with their incumbent spec and
coded residuals, which the dump therefore additionally
stores for exactly those leaves; (iii) records the
re-encoded bits separately from admission bits, the
difference falling in D_bits, never in leaf delta_bits.
Re-encode failure (incl. bundled no applicable form)
halts the reading; no silent fallback. Every arm file
is decoded with the pinned decoder and asserted to
reproduce the Off PCM SHA-256 before any saving is
read; failure halts. Forced/global-alpha accounting
follows the same reconstruction for forced; global-
alpha remains leaf-level diagnostic only, no arm file.

#### 2.10.2 Non-leaf syntax reconstruction

"Frame header bytes verbatim" (§2.9.4) is replaced by
ordered syntax chunks: per frame, the dump stores the
complete ordered sequence of non-leaf bitstrings and
leaf references covering frame mode/swapped/generalised
k, per-stream wasted bits, DP interval count/lengths,
segment-tree split bits, sparse wrapper and its byte
alignment, and final zero padding. The file header is
stored verbatim as a template whose only patch fields
are seek-table byte offsets. Arm reconstruction
concatenates chunks with substituted leaf bitstrings,
then recomputes each frame record's payload length and
CRC-32C and the seek offsets; frame sample lengths and
all other header bytes are asserted unchanged. Off
reconstruction by this route must be byte-identical to
the Off excerpt file (§2.9.2 assert, now well-defined).

#### 2.10.3 Dump encoding completion

Record types: 1 = frame, 2 = leaf; syntax chunks are
an array inside the frame record. Method/mode/submode
are i8 (the -1 sentinel is not a u8); generalised k,
pitch lag/gain, constant are i64; form is u8 (kind-3
order-0-escape form 0-3, 255 otherwise, so form-1/3
incumbents at a post-D7/D5 pin are identifiable and
excluded, never guessed from order); synth_block is
u32 and signsig_mode u8, completing the PredictorSpec
list. EntropyMeta is stored in shipped struct field
order. Bitstrings (leaf and chunk) are MSB-first,
zero-padded to a byte boundary, with explicit bit
length; nonzero padding bits refuse the dump. CRC-32C
is the shipped crc32c (reflected poly 0x82F63B78,
init/final XOR). Header length counts the header JSON
bytes only. The manifest-set SHA-256 is the §2.8
concatenated-manifests value, not a new definition.
The sidecar is JSONL, sorted keys, one line per dump.

#### 2.10.4 Variant identity, failure taxonomy, micro-numerics

Dedupe retains the smallest alpha; dropped alphas are
recorded and global-alpha maps a dropped alpha to the
retained variant's exact bits. Quantisation is the
shipped rule: scaled = c * 2^shift, reject
|scaled| > 2^20 before llround(scaled), combined
(q_i + c_i) L1 bound as §2.7c. Arm 1 fail-closed
(pivot/non-finite/quantisation) counts exactly as
arms 2-3. Failure reasons are mutually exclusive, in
precedence order: MAD-zero/non-finite scale; non-
finite iterate; pivot; quantisation reject;
identical-to-incumbent; identical-to-earlier-alpha;
exact-evaluation failure; evaluated-not-admitted;
admitted. Dot products and trace accumulate in
ascending index order; the diagonal is
(alpha*tr(G0)/p) + (tr(G0)/p*1e-7 + 1.0), added once
to a fresh copy of the Gram per variant/iteration.

#### 2.10.5 Forcing inconsistencies, completed

§2.9.2's halt list additionally includes: method 3
mode 3 (either submode) with winning-call
entropy_effort < 5; mode 4 with allow_arith false;
mode 2 without a cross state (incl. first-decoded
stream). "Unbounded" forcing limits must be provably
non-binding for the leaf's residual count; an
implementation limit that can bind (incl. by overflow
at SIZE_MAX) is a probe bug, not an exact-evaluation
failure.

#### 2.10.6 Probe header, derivation inputs, reading order

The probe header is one canonical JSON object (sorted
keys), SHA-256 recorded in the sidecar and results,
frozen before calibration dumping, containing: spec
commit and §2.7f arm table verbatim; encoder pin
commit/binary SHA-256 and probe source commit/binary
SHA-256, compiler and build flags; screen effort;
manifest file list (the 11 §2.8 manifests) and
manifest-set SHA-256; A/B rule, lists, counts, list
SHA-256; calibration rule, selected IDs, and
validation-87 totals (frames, channels, rate per track
from excerpt headers, file-sorted; channel-samples =
sum frames*channels, seconds = sum frames/rate in
that order) for §2.9.6 extrapolation; cost repetition
count, cache state, thread count; and the owner
§2.7b/d/e/h decisions verbatim, or explicit nulls --
any null blocks the stage it gates. Normalised
performer identity is strip+lower of the §2.9.3
resolved string. Calibration runs at screen effort on
the §2.7a pin; an encoder-affecting change after
calibration invalidates the calibration extrapolation
as it invalidates dumps (§2.7a), requiring
recalibration. Calibration wall/RAM uses §2.9.5
reporting (every run, median/range, n declared).
Owner decisions are recorded before any A or B
saving_pct is computed or read, not only B: A
diagnostics must not inform the §2.7b cap indirectly.
Aggregation is integer bytes in track-list order;
saving_pct is derived once from aggregates, decisions
on the unrounded value (item 21).

#### 2.10.7 Stale-text corrections (applied wave 45)

§3 A/B, Gates trigger, and Sequencing lines that still
called the A/B rule/trigger OPEN are corrected to
§2.9.3 (rule frozen, lists underived, automatic
trigger); §2.9.7's claim that pointers were corrected
was incomplete for those three lines. Screen still
cannot run (§2.7a pin + owner b/d/e/h + probe, which
does not exist, + sequencing).

### 2.11 Wave-46 mechanics pins (coordinator methodological
freeze, pre-dump, no saving read; owner items b/d/e/h
unchanged)

Scope: dump provenance and Off-encode identity, dump
schema completion, forcing/reconstruction completion,
numerics and derivation canonicalisation, results and
halt/touch accounting, cost/coverage completion. It
decides no cap, budget, pre-gate, effort gate, or FTO
stage, and coins no threshold. The screen still cannot
run (§2.7a pin + owner b/d/e/h + probe, which does not
exist, + sequencing).

#### 2.11.1 Dump provenance and Off-encode identity

The probe is a tools/ translation unit that includes
core/src/codec.cpp (shipped probe precedent) and
instruments the winning encode path internally;
winning-call parameters, submode, EntropyMeta, syntax
chunks, and cross state are captured at the winning
try_exact replacement, never inferred from the
bitstream. DP-frame records (re-encoded for record
collection) are asserted writer-bit-identical to the
cached interval writers that entered the payload;
sparse-lane records are the inner frame's records.
Off encode options are exactly: effort = screen (e6)
or gate (e8) effort, frame_samples = 0 (auto),
tags and picture empty, verify_after_encode = true,
section_history = true, accelerator = null,
residual_dump_path empty. Input is the excerpt WAV
parsed by shipped read_wav (channel_mask preserved
and recorded; no resampling, normalisation, dither,
or truncation; non-RIFF/integer-PCM excerpts halt).
Dump header additionally records canonical-PCM
SHA-256, samples per channel, channel mask, nominal
frame_samples, stage label (calibration/screen/gate),
and probe-header SHA-256; scoring refuses a dump
whose probe-header SHA-256 or stage does not match
the scoring header. Off header is asserted tagless
and pictureless, seek table present, total_samples =
samples per channel. Encoder and probe are the same
binary build: one compiler, recorded version, target
architecture, and flags including FP contraction off
and no fast-math (GCC/Clang -ffp-contract=off
-fno-fast-math; MSVC /fp:precise), round-to-nearest,
no x87 excess precision. EntropyMeta.depth is the
decoder segment-tree depth (root 0; DP interval root
0, docs/FORMAT.md); encoder-captured meta is asserted
field-equal to decoder-derived meta per leaf, and a
mismatch halts and is escalated as an encoder bug --
the dump never silently stores encoder-only meta.
Suspected instance queued for targeted verification
before any e8 gate work (code inspection only, not
executed wave 46): encoder DP meta.depth carries a
frame depth_offset while decoder DP interval root
depth is 0, so a mode-3 leaf winning inside a DP
frame may encode with different probabilities than
the decoder derives (verify-by-readback should then
throw); any fix is encoder-affecting (§2.7a
invalidation). Screen e6 is unaffected (DP is e>=8).
Variant spec construction always resets
cached_residuals/cached_offset/cached_len (the shipped
residual cache is keyed by offset/len only); the
probe asserts the cache is empty before every variant
write_leaf. Cascade state is fresh per leaf, as
shipped.

#### 2.11.2 Dump schema completion

Record order: for each frame in file order, its frame
record, then its leaf records in bitstream order
(stream decode order, then segment-tree left-to-right;
DP intervals left-to-right). Leaf ordinal is the
0-based rank within its stream in that order; chunk
leaf references use the 0-based frame-local leaf index
in bitstream order. Syntax chunks are maximal
non-leaf bit runs between leaf references (no empty
chunks); chunk = u8 tag (0 = bits: u64 bit length +
MSB-first bytes; 1 = leaf reference: u64 frame-local
index). Final zero padding is never stored: plain/DP/
swapped payload padding and sparse inner-payload
padding are recomputed as (-bits mod 8) zero bits at
reconstruction; sparse wrapper byte-alignment bits
are stored in their chunk and asserted zero with
length (-preceding bits mod 8). Frame record
additionally carries wrapper (u8: 0 plain, 1 DP,
2 swapped, 3 sparse), sparse lane/grid/decim
parameters and inner length when wrapper = 3, DP
interval lengths when wrapper = 1, section-history
flag, and per-stream stream_bits defined as
pre-wasted-bits width (write_leaf effective width =
stream_bits - wasted, asserted). Leaf DP interval
index is i64, -1 when not DP-segmented (superseding
§2.9.4 "0 if not DP"). PredictorSpec is stored in
this exact order/widths: kind u8; synth_block u32;
synth_blocks array (u64 count; per block admitted u8,
coef_shift i32, partials array of freq_code u32 +
coef[6] i32; non-admitted blocks store coef_shift 0
and zero partials); cross_coeffs i32 array; order
i32; shift i32; coeffs i32 array; pitch_lag i32;
pitch_gain_q10 i32; section_history u8; segment_abs
u64; uses_section_history u8; inherit_coeffs u8;
use_nlms u8; nlms_order i32; nlms_mu_q14 i32;
use_nlms2 u8; nlms2_order i32; nlms2_mu_q14 i32;
use_signsign u8; signsig_order i32; signsig_step
i32; signsig_mode u8; constant_value i64.
lpc_source, template_values, x_prefix, and the
residual cache are encoder-only and never stored.
Inactive fields are stored as captured, never
canonicalised; only fields write_leaf reads for the
leaf kind are range-asserted. EntropyMeta is stored
in shipped field order as i32 stream, stream_bits,
wasted, decorr, depth, pred_kind, order, u8 nlms,
i32 nlms_order, u8 stage2, u8 signsign (bools refuse
values other than 0/1), and asserted consistent with
frame/leaf/spec (meta.stream = original stream
index, not decode order). Every leaf additionally
stores warmup values (i64 array, count = warmup),
entropy-payload bit offset within the leaf bitstring
(header+warmup bits), cross-presence flag, and, for
method-3 mode-4 leaves, the bundled form descriptor
(has_c5 u8, alpha i32, has_c4 u8, threshold u64,
use_cross u8) captured at the winning call. Cross
state is z as u64 array plus known mask as u8 array,
length = frame sample length (sparse: inner length).
Dump filename is the track file value plus ".f7d1"
in the stage directory; sidecar lines are in
validation file-sorted track order (gate: frozen-33
file-sorted) with exact keys {bytes, dump_file,
eligible_leaves, leaves, probe_header_sha256, sha256,
stage, track}. Canonical JSON everywhere (probe
header, dump header, sidecar, results) is sorted
keys, separators (",", ":"), ensure_ascii = false,
allow_nan = false, UTF-8; header hashes are over the
object bytes with no trailing newline; JSONL lines
end with one LF. Dump header JSON has exactly the
keys {ab_label, bits_per_sample, channels,
channel_mask, effort, encoder_binary_sha256,
encoder_pin_commit, excerpt_sha256, frame_lengths,
manifest_set_sha256, nominal_frame_samples,
off_bytes, off_sha256, pcm_sha256,
probe_header_sha256, sample_rate,
samples_per_channel, spec_commit, stage, track}.

#### 2.11.3 Forcing and reconstruction completion

Cross presence is reproduced exactly per leaf: modes
0/1 force with cross = null even on the second
decoded stream; mode 2 requires cross; mode 3 passes
cross iff the captured cross-presence flag is set;
mode 4 use_cross is the descriptor value. Cross
contributors are exactly leaves with entropy method
>= 0 (kinds 2/3/4/5/6/7); constant/verbatim leaves
and warmup positions are unknown. Forced encoders
call the shipped internal encoders directly
(best_rice_bits/write_rice, encode_residuals_arith,
partitioned-Rice loop as in write_residuals with
strict-< order selection, encode_residuals_bitplane,
encode_residuals_mode3, build_bundled_trial); no
comparative admission, byte limits finite and
provably non-binding (<= SIZE_MAX/16, checked without
overflow). Bitplane/mode-3 max_plane =
bit_width(max zigzag z) - 1, or 0 when all residuals
are zero. Mode-4 reconstruction first re-encodes the
captured descriptor form under arm cross state
(C5 transform from arm partner residuals; excess
coding re-derived by shipped exact comparison); if
that form is inapplicable under arm cross (C4 excess
empty or > n/4), it falls back to re-trialled bundled
forms, then to mode-2 enhanced+cross, each fallback
counted and reported, bits falling in D_bits; it does
not halt for screening alone. Admission exact
evaluation of a mode-4-incumbent variant uses the
same descriptor-first rule. Unchanged second-stream
leaves are reconstructed by splicing the stored
leaf-bitstring prefix (first entropy-offset bits,
warmup included) with the forced entropy payload
from stored coded residuals. If arm cross state
equals incumbent cross state (z and mask) for a
frame, second-stream leaves splice verbatim and
re-encode is asserted unnecessary; the changed
trigger is coded-residual-sequence difference, not
coefficient difference. Reference-stream PCM,
section-template PCM, and warmup values are arm-
invariant and asserted so. Arm frame payload length
is asserted <= max_frame_payload before decode;
exceeding it halts the reading as a reconstruction
failure with no saving read for that arm. Seek-table
patch values are byte offsets relative to header
length (first entry 0, cumulative 12 + payload);
header length, PCM SHA-256, must-understand flag,
and all other header bytes are unchanged (no
total-size field exists).

#### 2.11.4 Numerics completion

Alpha menu values are binary64 nearest to the decimal
literals. Diagonal added once per fresh Gram copy as
(alpha*tr(G0))/p + ((tr(G0)/p)*1e-7 + 1.0), tr(G0)
summed in ascending index order. Gram entries each
accumulate in ascending row order; residual dot
products ascending index order; feature conversion
asserts |stream value| < 2^53 (exact in binary64).
Median sorts ascending in binary64; sigma_hat =
1.4826*MAD and delta = 1.345*sigma_hat in that
association. Fixed-point early stop is bitwise-
identical successive iterate; executed solves are
counted including the confirming solve. The solver is
the shipped solve_linear algorithm reused from the
included codec source (first-max partial pivot,
shipped elimination/back-substitution order), never
reimplemented. Quantisation is own coefficients then
cross coefficients, scaled = c * (double)(1 << shift),
reject non-finite or |scaled| > 2^20 before llround
(half away from zero), then combined L1 bound.
Arm-1 non-finite solve output counts under the
non-finite-iterate reason. Dedupe retains smallest
alpha; a variant identical to the incumbent counts
identical-to-incumbent even if also identical to an
earlier alpha, and global-alpha for such an alpha
reports incumbent bits. Exact-admitted alpha ties
(smallest exact bits) keep the smallest alpha;
equal-to-incumbent bits never admit.

#### 2.11.5 Derivation and canonicalisation

A/B and calibration performer normalisation is
CPython strip().lower() semantics; the derivation
Python version is recorded in the probe header, the
header lists (file + normalised performer, file-
sorted per population) are authoritative, and the
probe asserts partition of validation-87 and
performer-disjointness from the header alone, never
re-deriving buckets. Performer key present and
non-empty is asserted for every validation track
(file fallback halts). Canonical A/B list SHA-256 is
over UTF-8 bytes "A\n" + each A file + "\n" + "B\n" +
each B file + "\n". Manifest list order is real-v1,
extra, extra2, ..., extra10; manifest-set SHA-256 is
over the concatenated file bytes in that order and
asserted equal to the §2.8 value. Calibration hash
input is UTF-8 bytes of "flitzsound-f7f1-calibration-
v1" + 0x00 + file; digest compared as bytes; file
values asserted ASCII. The §2.7f arm table is
delimited in this spec by HTML comment markers
F7F1-ARM-TABLE-BEGIN/END (added in the same commit
as this section); the probe-header arm_table string
is the exact UTF-8 bytes between the marker lines,
excluding the marker lines. Validation totals use
samples_per_channel (not codec frames):
channel_samples = sum(samples_per_channel *
channels), seconds = sum(samples_per_channel /
sample_rate) as exact rationals in file-sorted
order. Calibration extrapolations are exact rational
arithmetic reported as ceiling bytes; headline is
the maximum of the three. Coverage reports
eligible leaf count, sum of eligible len, sum of
fit rows (offset+len-begin), sum of residual counts
(len-warmup), total leaves, and total stream samples
(sum over streams of frame length; sparse inner
length declared separately).

#### 2.11.6 Results, halt recovery, gate accounting

Results is one canonical JSON object with exact
top-level keys {arms, asserts, cost, diagnostics,
effort, encoder_pin_commit, halt, populations,
probe_header_sha256, spec_commit, stage, tracks}.
All byte/bit quantities are integers; saving_pct is
reported as a decimal string derived from the exact
rational 100*saved_bytes/off_bytes, rounded half-
even to 6 decimal places, and every kill/pass/gate
decision is integer arithmetic (pass iff
saved_bytes*5000 >= off_bytes). Per-track records
(file-sorted) carry off_bytes and per-arm
delta_bytes, leaf delta_bits sum, and D_bits;
stratification (bits, channels, inner decorrelation
mode, swapped, wrapper, kind, method/mode/submode,
cascade presence) reports counts and leaf delta_bits
only -- whole-file delta_bytes is never partitioned
across strata. Global-alpha is leaf-level diagnostic
only: no arm file, no D_bits, no whole-file saving.
Off-arm D_bits is asserted 0. Halt recovery: before
any saving for a stage has been computed, a probe
bug fix creates an amended probe header (parent
header SHA-256 and reason recorded), dumps are
regenerated if dump or scoring semantics changed,
and the rerun is disclosed; after any saving for
that stage has been computed or read, no repair or
rerun that changes dumps, arms, or scoring is
permitted for that stage -- the result stands, or an
assert failure discovered afterwards invalidates the
saving and is escalated, never silently repaired.
Probe headers form an amendment chain (calibration,
screen, gate are distinct headers linked by parent
SHA-256); a null owner decision blocks exactly the
stage it gates (§2.7b: any A/B saving computation;
§2.7d: screen dumping after calibration; §2.7e/h:
gate scoring). The frozen-33 touch occurs when gate
arm scoring computes a saving; gate dumping or
assert failure before scoring is disclosed but is
not the touch. Gate uses a separate header: effort
8, best passing arm only, frozen-33 list (file-
sorted, canonical SHA-256 over "FROZEN33\n" + each
file + "\n"), ab_label null in dumps, encoder pin
asserted identical to the screen pin, calibration
not repeated (e8 dump size reported, no budget
decision coined). Any encoder-affecting change
between screen verdict and gate voids transfer of
the verdict: re-screen on the new pin (disclosed
re-selection on B) or the lane ends; the gate is
never run on a different incumbent than the screen
selected under.

#### 2.11.7 Cost completion

Work counts define: G0 builds per eligible leaf (one,
shared across arms/alphas); weighted Gram builds per
IRLS iteration per alpha; residual evaluations
(initial plus per iteration); median sorts (two per
IRLS variant); exact evaluations split into incumbent
recompute-assert, arm admission, and reconstruction
re-encode; forced/global-alpha reuse zero. Weighted
Gram multiply-adds count (w*f_i)*f_j as 2 multiplies
+ 1 add per upper-triangle term. Per-arm wall is
incremental wall in fixed arm order 0,1,2,3 within
one scoring process, declared order-dependent, plus
total scoring wall; shared work is charged to the
first arm that executes it. Peak RSS is Linux VmHWM
in KiB per process (method and unit recorded).
Cost repetitions repeat scoring for wall/RSS only;
the reported saving is always from the first
repetition, and repetitions are asserted to produce
identical integer results. Thread count is recorded;
aggregation is integer addition in track-list order
regardless of parallelism.

#### 2.11.8 Stale-text corrections (applied wave 46)

§2.7c "(encoder bound, stricter than the decoder's)"
is corrected: combined L1 bound equals the decoder
validate_spec bound; only the per-coefficient
|scaled| <= 2^20 pre-rounding cap is stricter.
§2.9.4 interval index and §2.10.6 "frames" are
superseded by §2.11.2/§2.11.5. §2.4 item 11 "no
further definition of kind 5" is superseded by the
shipped definition (order LPC taps + 8 cross taps on
the first decoded stream at lags 0..7, shared shift).
Wave-43 stratified delta_bytes is superseded by
§2.11.6 leaf-delta_bits stratification. §3 cost line
points to §2.9.5/§2.11.7 with the cap still
owner-open. Screen still cannot run (§2.7a + owner
b/d/e/h + probe + sequencing).

### 2.12 Wave-47 mechanics pins (coordinator freeze, pre-dump,
no saving read; owner b/d/e/h unchanged, no thresholds coined)

2.12.1 Manifest-hash correction: §2.11.5's manifest-set
SHA-256 definition (concatenated file bytes in listing
order) is withdrawn -- it does not reproduce the §2.8
value. The manifest-set SHA-256 is SHA-256 over, for each
of the 11 manifests in sorted repo-relative path order,
path bytes + 0x00 + file bytes + 0x00, asserted equal to
`635c2a4e422067e6ebea5c04314a1b035fbe5f2c0f1aaff4915382acde943bb3`.
Listing order (real-v1, extra, ..., extra10) governs
listing only, never hashing.
2.12.2 DP meta.depth: targeted verification is owed before
the §2.7a baseline pin and any calibration/screen dump,
not only before e8 gate work. Code inspection (wave 47,
not executed): DP encoder meta.depth is inflated by >=1
vs decoder for admitted DP frames (frame depth_offset
inherited, interval search at interval gate depth); only
method-3 mode-3 leaves read it (feature 35). Pass requires
a recorded e8 encode with an admitted mode-6 DP frame
containing >=1 method-3 mode-3 leaf, encoder EntropyMeta
field-equal to decoder-derived meta for every leaf of
that frame, verify-by-readback passing; no such frame/leaf
is inconclusive, not a pass. Any fix is encoder-affecting;
the fix record must state whether portfolio gate depth
(depth+depth_offset gates) is preserved separately or
changed. A fix after screen dumps invalidates dump+screen.
2.12.3 Layout completion: before calibration dumping, the
spec (or a probe-header table whose SHA-256 is in every
dump header) freezes exact field order/width/null encoding
for frame/leaf records, chunk array, sparse parameters,
DP interval lengths, winning-call parameters, bundled
descriptor inactive values, entropy offset for method -1
leaves, section-history flag semantics, meta-consistency
formulas; and exact probe-header/results interior key sets
for calibration/screen/full-87/gate stages. No dump under
an unfrozen layout; layout change after dumping
invalidates dumps (§2.7a).
2.12.4 Mode-4 fallback scope: §2.11.3 descriptor-first
fallback applies identically to admission exact evaluation
and reconstruction, screen and gate; it supersedes the
wave-42 identical-method/mode condition and §2.10.1
halt-on-re-encode-failure for mode-4-incumbent leaves
only. Fallback bits are admission bits (in delta_bits),
each step counted per arm/population; re-trialled bundled
forcing uses a non-binding incumbent bound; mode-2
fallback replicates write_residuals method-3 mode-2 syntax.
2.12.5 Owner-null mapping (§2.11.6) is a default, not a
decision: an owner-recorded earlier FTO stage (§2.7h) or
e8 pre-gate (§2.7e) blocks that stage until recorded, with
pre-gate mechanics frozen in the probe header first.
2.12.6 §2.11.5 performer assertion supersedes artist/file
fallbacks for validation tracks (all 449 carry performer
at this pin). §2.11.1 "same binary build" = one
compiler/flags/architecture; encoder/probe binaries hashed
separately (§2.10.6). Screen still cannot run (§2.7a +
owner b/d/e/h + probe does not exist + sequencing).

### 2.13 Wave-48 mechanics pins (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined.
Screen still cannot run (§2.7a + owner b/d/e/h +
probe does not exist + sequencing + item 2 not run).

1. Correction to §2.12.2: feature 35 (meta.depth) is
   read only by method-3 mode-3 submode 1 (mlp48);
   submode 0 (bundle) never builds features (code
   inspection, core/src/codec.cpp submode branch).
   "Mode-3 leaf" in the §2.12.2 pass criterion means
   submode 1 for the qualifying leaf. A submode-0-only
   DP frame cannot exhibit probability divergence,
   though meta inequality still proves the defect.
2. DP meta.depth verification, executable spec
   (discharges spec gaps in §2.12.2; not yet run,
   expected to FAIL at current head by construction
   -- inspection, not measurement): candidate list
   predeclared before any encode (licence-verified
   real files only; no held-out/frozen-33 or
   validation-87 track; file SHA-256/rate/channels/
   bits/samples recorded; >=1 frame >=131072 samples
   at e8 auto frame size); encode in list order,
   stop after first qualifying frame (admitted
   mode-6 DP frame, >=1 method-3 mode-3 submode-1
   leaf) or list exhaustion; no selection/dropping
   after outcomes seen. Options exactly §2.11.1 at
   effort 8; commit/binary SHA-256/compiler/thread
   count recorded. Capture: encoder EntropyMeta as
   passed to write_residuals for winning payload
   leaves only (losing trials, DP proxy pricing,
   boundary losers, record-collection re-encodes
   excluded); decoder meta as passed to
   read_residuals; leaves aligned/asserted identical
   on (frame, stream, decode order, interval,
   segment offset/length, kind, method, mode,
   submode) before comparison; method -1 leaves
   identity-asserted and counted separately (no meta
   either side); all frames compared, not only the
   qualifying frame; verify-by-readback throw retains
   capture + exception text. Verdict: fail = any
   field mismatch in any frame, throw, or alignment
   failure; pass = no fail + readback passes + >=1
   qualifying frame fully field-equal; otherwise
   inconclusive (incl. submode-0-only DP, no DP
   frame), which is not a pass and leaves §2.7a pin
   and calibration dumping blocked. Record: one
   canonical JSON object (commit, binary/input/output
   hashes, options, per-frame compared/method-(-1)/
   submode counts, mismatch list with both metas,
   depth-delta histogram, verdict/reason); no saving
   computed/read. Any fix is encoder-affecting; fix
   record states separately whether raw-depth gates
   (pitch, NLMS-order, split depth) and
   depth+depth_offset gates (GPU dispatch, DDS)
   inside DP intervals are preserved or changed;
   re-verify on fixed head; only a pass on the exact
   head to be pinned discharges §2.12.2.
3. Layout freeze (§2.12.3) still OWED, not discharged
   here: verified missing items are frame/leaf record
   sequencing + most widths/nulls, chunk-array count/
   placement/asserts, sparse grid/decim nulls, DP
   per-stream interval count/order/tiling asserts,
   winning-call widths/non-canonicalisation, bundled
   inactive values, method -1 entropy offset/meta,
   section-history flag identity (encode option vs
   per-frame used vs file-header declared are three
   distinct booleans), meta-consistency formulas,
   probe-header/results interior key sets (owner
   values stay nullable; full-87 is a results stage
   reusing screen dumps/header; calibration results
   emit no saving_pct). No dump under unfrozen layout.
   Coining these widths is the next F7 lane; this
   wave records the verified inventory only rather
   than landing unverified widths.

### 2.14 Wave-49 mechanics pins (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined.
Screen still cannot run (§2.7a + owner b/d/e/h +
probe does not exist + sequencing + §2.13.2 not run
+ layout interior ordering still owed, item 6).

1. DP meta.depth delta is exact, not just >=1
   (code inspection): plain frames set depth_offset =
   -segment_gate_depth(nominal) so encoder meta =
   decoder tree depth; DP copies that offset but
   starts intervals at segment_gate_depth(interval_len)
   while decoder interval root is 0. Hence encoder-
   decoder delta = segment_gate_depth(interval_len)
   - segment_gate_depth(nominal_frame_samples),
   constant per interval (split +1 both sides); with
   DP len>=131072 and intervals <=65536+4096 shift,
   delta>=1. §2.13.2 histogram has a predicted value
   per interval. Feature 35 is submode-1 only (§2.13.1
   confirmed in code).
2. Capture points deeper than try_exact: submode,
   bundled descriptor and full EntropyMeta are not
   returned by write_residuals/try_exact (descriptor
   exists only as build_bundled_trial args inside
   trial_bundled; pred_kind/order/nlms fields filled
   on a copy in write_leaf). Instrument write_residuals
   entry (meta+triple) and winning consider() in
   trial_bundled (descriptor); §2.13.2 level stands.
3. Meta-consistency formulas pinned: encoder and
   decoder construct identically pred_kind=spec.kind,
   order=spec.order, nlms=use_nlms,
   nlms_order=use_nlms?nlms_order:0,
   stage2=use_nlms&&use_nlms2,
   signsign=use_nlms&&use_signsign. decorr = inner
   mode 0-4 (never wrapper 5/6/7); wasted<stream_bits;
   effective width stream_bits-wasted; depth = decoder
   tree depth (DP interval root 0) -- asserting this
   pre-fix will fail on DP frames by item 1 (intended).
4. Method -1 leaves: exactly kinds 0/1, early return
   before any entropy call; mode/submode -1; warmup 0;
   leaf bits 3+stream_bits (kind 0) or
   3+len*stream_bits (kind 1); no EntropyMeta is ever
   constructed -- storing/asserting meta for them is
   wrong; meta absent. Entropy-offset encoding
   (bit-length vs null) remains owed (item 6).
5. Sparse/DP/bundled/winning/section asserts pinned
   from code: sparse lane 0-6, grid_w iff lane 0/6
   (count ceil(len/block), 0-15, block derived),
   decim_mode 0-3 iff lane 3, lanes 1/2 16-bit only,
   4/5 >16-bit only, inner plain modes 0-4 only,
   sparse/DP never section history; DP per-stream in
   stream order, count>=1, lengths tile frame exactly,
   prev_lpc persists across intervals; bundled
   canonical inactive values C5-only threshold=-1,
   C4-only has_c5=false/alpha=0, has_c4 iff
   threshold>=0, alpha in [-128,127] excl. 0 when has_c5,
   descriptor present iff mode 4, stored threshold 0
   when has_c4=0 (u64 cannot hold -1); winning-call
   allow_arith assert-true, entropy_effort may
   legitimately be 0 for non-mode-3 winners, submode 0
   => effort>=5, submode 1 => effort>=8, mode 4 =>
   try_bundled; section-history frame flag = per-frame
   used (ii), header declared (iii) = OR over frames,
   encode option (i) in probe header. Chunk asserts:
   chunks+leaf bitstrings = payload minus <8-bit zero
   padding, leaf refs 0..n-1 each once, tag-0 chunks
   non-empty, sparse alignment chunk as §2.11.2.
6. Still owed (coordinator coinage, not verification):
   frame/leaf record interior field sequence and
   chunk-array placement; method -1 entropy-offset
   encoding; inactive PredictorSpec rule (stored-as-
   captured vs canonicalised); probe-header/results
   interior key sets (owner values nullable;
   calibration emits no saving_pct; full-87 stage
   value). No dump under unfrozen layout (§2.12.3).
   Stale §3/§4 blocker lines below are superseded by
   §2.13/§2.14 where they omit DP verification/layout.

### 2.15 Wave-50 mechanics pins (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined.
Screen still cannot run (§2.7a + owner b/d/e/h +
probe does not exist + sequencing + §2.13.2 not
run). Discharges §2.12.3 layout freeze; §2.14
item 6 closed by items 1-5. §2.14.1 delta>=1
premise stated: nominal>=131072 (DP len>=131072,
len<=nominal in shipped paths); formula verified.
Stale OPEN pointers §2.3 items 6-7, §2.4 item 12,
§2.5 items 14/18, §2.6 item 21, §2.7 heading/c/g
are superseded where §2.9.1/§2.9.3/§2.9.4 closed
mechanics; §3/§4 blocker lines superseded by
§2.13-§2.15 where they omit probe/DP-verification/
layout. No substance change in those pointers.

1. Record sequence: header, then exactly one type-0
   record, then per frame in file order type-1 frame
   record + its type-2 leaf records (§2.11.2 order;
   types amended 0/1/2). Type 0 carries §2.10.2
   file-header template (previously homeless):
   `u64 template_len + template bytes + u64
   seek_count + seek_count x u64 seek positions`
   (ascending, each +8<=template_len, seek_count=
   frame count, patched values §2.11.3). Other type,
   second type-0, or frame not followed by exactly
   its chunk-referenced leaf count refuses dump.
2. Frame interior order (widths §2.9.4/§2.10.3,
   arrays u64 count+elements): frame_index u64,
   sample_offset u64, sample_len u64, payload_bytes
   u64, wrapper u8, decorr_mode u8 (0-4),
   generalized_k i64 (0 unless decorr_mode=4),
   swapped u8, section_history_used u8, decode_order
   u8 array (permutation), stream_bits i32 array
   (original order), wasted i32 array (original),
   sparse_lane i8 (-1 iff wrapper!=3 else 0-6),
   grid_w u8 array (empty unless lane 0/6),
   decim_mode i8 (-1 unless lane 3 else 0-3),
   inner_len u64 (=sample_len unless wrapper=3),
   dp_intervals (per original stream u64 arrays;
   empty unless wrapper=1, then tiling asserts),
   cross_present u8 (=1 iff channels=2), cross z
   u64 array + known mask u8 array iff present
   (length inner_len), chunks last (u64 count +
   §2.11.2 chunks). Chunk bits + leaf bitstrings =
   8*payload_bytes-padding, 0<=padding<8, zero.
3. Leaf interior order: frame_index u64,
   stream_index u8 (original), decode_position u8,
   ordinal_in_stream u64, frame_local_index u64,
   interval_index i64, segment_offset u64,
   segment_len u64, depth i64 (decoder depth, DP
   root 0), form u8, source_ordinal i64 (-1 unless
   form-0), eligible u8, inheritance_source u8,
   PredictorSpec (§2.11.2), method i8, mode i8,
   submode i8, allow_arith u8, entropy_effort i32,
   try_bundled u8, meta_present u8 + EntropyMeta
   iff present, cross_present u8, bundled_present
   u8 + descriptor (has_c5 u8, alpha i32, has_c4
   u8, threshold u64, use_cross u8) iff present,
   warmup_count u64, warmup_values i64 array,
   entropy_offset u64, exact_leaf_bits u64, leaf
   bitstring (u64 bit length + MSB-first bytes),
   coded_residuals_present u8 + i64 array iff,
   signal_present u8 + base/begin u64 + i64 array
   iff, reference_present u8 + i64 array iff.
   Asserted: meta_present=(method>=0);
   bundled_present=(method=3 and mode=4);
   coded_residuals=(second stream, method=3,
   mode 2/3/4), count=segment_len-warmup_count;
   signal_present=eligible, span [base,
   segment_offset+segment_len); reference=
   (eligible and kind=5), same span;
   exact_leaf_bits=bitstring bit length.
4. Method -1: entropy_offset=UINT64_MAX iff
   method=-1 (no entropy payload, §2.11.3 splicing
   never applies); else entropy_offset<
   exact_leaf_bits. Warmup count 0, values empty.
5. Inactive PredictorSpec: §2.11.2 stored-as-
   captured stands; §2.14 item 6 reopening
   withdrawn (it contradicted §2.11.2). synth_blocks
   count 0 encodes null and empty (unread unless
   kind=6, where count=ceil(segment_len/
   synth_block)>0 asserted); coeffs/cross_coeffs as
   captured. Range asserts only fields write_leaf
   reads for kind/cascade state.
6. Probe-header keys (exact set, canonical JSON):
   {ab, arm_table, build_flags, calibration,
   compiler, cost, derivation_python_version,
   effort, encoder_binary_sha256, encoder_pin_commit,
   encode_options, frozen33, manifest_files,
   manifest_set_sha256, owner_decisions,
   parent_probe_header_sha256, probe_binary_sha256,
   probe_source_commit, spec_commit, stage,
   target_arch, amendment_reason}; stage calibration|screen|gate
   (full-87 reuses screen header); ab/frozen33/
   ab per §2.9.3/§2.11.5, calibration per
   §2.9.6/§2.11.5, cost per §2.9.5/§2.11.7,
   encode_options per §2.11.1 (seconds exact
   rational); owner_decisions {b,d,e,h} null or
   owner object with decided_by+date and b
   {metric,denominator,hardware_pin,threshold,
   consequence}|{report_only:true}, d
   {budget_bytes,budget_ram_kib,ceiling_referent,
   consequence}, e {pre_gate,pre_gate_threshold},
   h {effort_gate,fto_stage}. Values owner's; null
   blocks. Unknown/missing key refuses.
7. Results interiors: stage calibration|screen|
   full87|gate ("full87" frozen); arms array in
   arm-table order (calibration [], screen/full87
   0-3, gate [0,best passing]); populations,
   tracks (file-sorted; calibration coverage +
   dump_bytes, no saving_pct at any depth, no
   delta fields), asserts {failures,form0_identity,
   incumbent_recompute,off_reconstruction,
   tree_identity}, halt {halted,reason}, diagnostics
   per §2.7f/§2.10.4/§2.11.6 (alpha decimal strings,
   never JSON floats), cost phases+work_counts
   §2.11.7. Full87 reuses screen dumps/header hash.
8. Capture correction to §2.14.2: write_residuals
   entry captures meta + winning-call parameters
   only; (method,mode,submode) captured at winning
   return branch; bundled descriptor threaded from
   build_bundled_trial call sites (consider() sees
   only writer/bits, cannot recover it). Capture
   bound to try_exact replacement installing winning
   payload; losing/gain-trend trials must not
   overwrite captured state.

After §2.15, F7 blocked solely on §2.7a/sequencing/
probe implementation + owner b/d/e/h; DP defect
manifestation, A/B counts, calibration IDs, dump
size and any saving remain unmeasured/unverified.

### 2.16 Wave-51 mechanics pins (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined.
CORRECTION: §2.15 did NOT fully discharge §2.12.3
layout freeze (items 2-8 residual ambiguity);
discharge claimed only after §2.16 interiors below
are authored. Screen still cannot run (§2.7a +
owner b/d/e/h + probe absent + sequencing + §2.13.2
not run); DP manifestation/saving unmeasured.
1. Capture: per-frame (thread-local, keyed
   frame_index), committed only with candidate
   (SegmentResult/mode/DP/sparse) becoming final
   frame payload; other candidates' captures
   discarded. Leaf bitstring/entropy_offset exclude
   try_exact leading split bit (codec.cpp write_bit(0)).
2. Absent iff-fields occupy zero bytes (no count);
   decode_order/stream_bits/wasted exactly `channels`
   elements; dp_intervals exactly `channels` arrays,
   each empty unless wrapper=1; trailing payload
   bytes refuse dump.
3. Interiors frozen before probe authoring: exact
   key sets/types for ab/calibration/cost/
   encode_options/frozen33 and results populations/
   tracks/diagnostics/cost. Stage matrix: frozen33
   null except gate (no held-out-33 at screen, §3);
   parent_probe_header_sha256 null only calibration,
   else previous stage header hash; calibration
   ab_label = A/B bucket label.
4. channels!=2 => decorr_mode=0, swapped=0,
   wrapper!=2, leaf cross_present=0 (code 1-8ch,
   cross stereo-only). "Second stream" means
   decode_position=1 in a 2-channel frame.
5. wrapper=2 iff swapped=1 else swapped=0;
   wrapper=3 => section_history_used=0, inner decorr
   modes 0-4 only. inner_len=sample_len except lane
   3: sample_len/factor+(decim_mode=3); grid count
   ceil(sample_len/block).
6. Refuse-dump asserts: frame_index sequential;
   sample_offsets contiguous summing to
   samples_per_channel; header frame_lengths match
   frame records; leaf indices/decode_position agree
   with record order + decode_order; leaves tile
   [0,inner_len) per stream/interval;
   interval_index=-1 iff wrapper!=1, segment inside
   its interval.
7. Leaf asserts: method -1..3, mode -1 unless
   method 3, submode -1 unless mode 3; form 0/255
   at current head (decoder refuses form 1-3;
   1-3 only at future D7/D5 pin); form-0 iff
   inherit_coeffs; eligible/inheritance_source in
   {0,1} recomputed pass-1; warmup_count = shipped
   warmup_count(spec,offset,len) = values count;
   entropy_offset = header+warmup bits; method -1
   stores canonical winning-call parameters
   (§2.17.2, superseding "as captured" here).
8. Seek positions are exactly byte_offset fields
   (entry sample_offset u64+byte_offset u64+
   frame_len u32, spacing 20); neighbouring
   sample_offset/frame_len equal frame records;
   template_len = header-length field bytes 20-23.
9. Owner schema: decided_by+date required both b
   forms; pre_gate=false => threshold null;
   effort_gate in {6,8}, fto_stage in {probe,
   integration,release} [COINED domains, owner
   ratification]; null b/d block screen, null e/h
   block gate.
10. Blocker correction: blocked on §2.7a, §2.13.2
    verification, sequencing, probe implementation
    (incl. A/B + calibration derivation), owner
    b/d/e/h. §2.15 "solely" sentence superseded.

### 2.17 Wave-52 mechanics pins (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined.
CORRECTION: §2.16 item 3 is an obligation, not a
freeze; §2.12.3 layout freeze is NOT discharged
until item 7 interiors are authored and checked.
Screen still cannot run. Invented pins [COINED];
owner values remain owner's alone.
1. Capture candidate-scoped, not frame-keyed: each
   leaf/mode/DP-interval/sparse candidate own
   capture buffer [COINED mechanism], committed
   only when installed at every level to final
   frame payload. Gain-trend screening, losing
   mode/DP/sparse/split trials, DP pricing, equal-
   bit mode-3/bundled re-encodes never overwrite
   installed capture. Split commits child captures
   discarding parent, or vice versa. Thread-local
   state cleared per candidate, carries track/
   stage/frame identity.
2. Split bit belongs to syntax chunks: leaf
   bitstring/exact_leaf_bits exclude it; chunk
   sequence includes internal 1/leaf 0 bits.
   entropy_offset leaf-local excl. split bit:
   method>=0 bit position write_residuals starts;
   method=-1 UINT64_MAX (§2.15.4 stands). Method=-1
   canonical winning-call allow_arith=1,
   entropy_effort=0, try_bundled=0 [COINED] (kinds
   0/1 return before write_residuals, codec.cpp).
3. Zero-byte absent payloads after present flag:
   EntropyMeta, bundled descriptor, coded-residual
   array, signal base/begin+array, reference array,
   frame cross z+mask. Count-0 arrays: grid_w off
   lanes 0/6, dp_intervals arrays off wrapper=1,
   warmup_values, synth_blocks, coeffs/
   cross_coeffs when captured empty. Every record/
   type-0 payload consumed exactly; leaf bitstring
   bytes=ceil(bits/8), padding zero; no trailing
   dump bytes. u8 booleans {0,1}; wrapper 0..3;
   channels 1..8; bits {8,16,24,32};
   samples_per_channel>0 [COINED].
4. Frame asserts: decode_order identity except
   wrapper=2 [1,0], channels=2; decorr_mode 0
   unless channels=2; stream_bits original order
   by mode (0: bits all; 1: bits+1,bits+1; 2/3:
   bits,bits+1; 4: bits+1,bits+2);
   0<=wasted<stream_bits, wasted<=31;
   generalized_k=0 unless mode=4, then
   [-2048,2048]. Sparse factor=4 iff decim_mode=1
   else 2, sample_len%factor=0 lane 3; grid block
   512 lane 0, 256 lane 6, values 0..15; lane bit-
   depth §2.14.5 stands. section_history_used=0
   wrapper=1/3; else OR leaf uses_section_history;
   template must-understand section bit=OR frames.
   Frame cross_present=(channels=2); leaf
   cross_present=1 iff channels=2,
   decode_position=1, method>=0. Known mask {0,1};
   z=0 where mask=0.
5. Leaf asserts: kind 0..7; method -1..3; mode=-1
   unless method=3, then 0..4; submode=-1 unless
   mode=3, then 0..1. form=0 iff kind=3 and
   inherit_coeffs=1, expanded order/shift/coeffs,
   source_ordinal=ordinal_in_stream of the
   pass-1 prev_lpc source, same
   frame/stream; else form=255, source=-1. Eligible
   iff kind 3/5, order>=1, segment_len>=8192,
   form=255, not inheritance source, kind 5 only
   decode_position=1 in 2-channel frame. Active
   coeffs=order kinds 3/4/5/7, kind 6 order>0;
   cross_coeffs=8 iff kind 5 active. Signal/
   reference base<=begin<=segment_offset, count=
   segment_offset+segment_len-base, begin §2.9.1,
   base §2.9.4. Depth/tiling agree chunk dyadic tree per
   stream/DP interval. Warmup captured spec;
   decoder-normalized warmup must also match, else
   refuse dump and escalate (kind-7 section_history
   normalization divergence risk, unmeasured).
6. Template/seek: template exactly stream-info
   then seek-table block, no tags/picture/padding/
   unknown; seek count=frame count; positions seek
   payload offset+4+20*i+8; full entry inside
   template; sample_offset/frame_len=frame record;
   byte_offset=cumulative 12+payload_bytes, first
   0. template_len LE u32 bytes 20..23,
   len=98+20*frame_count. frame_index from 0; first
   sample_offset 0; 1<=sample_len<=2^20;
   payload_bytes>=1, <=max_frame_payload;
   off_bytes=template_len+sum(12+payload_bytes).
7. Interiors owed pre-probe: exact key sets/types/
   nullability probe ab/calibration/cost/
   encode_options/frozen33/owner_decisions, scalar
   fields; results arms/populations/tracks/
   diagnostics/cost/asserts/halt; dump-header/
   sidecar scalar types. Stage matrix [COINED]: ab
   non-null all stages same lists/hash; calibration
   non-null calibration/screen, null gate; frozen33
   null calibration/screen, non-null gate; cost/
   encode_options non-null all, effort 6/6/8. Dump
   ab_label "A"/"B" calibration/screen, null gate.
   amendment_reason null|string added [COINED];
   parent null only first calibration header;
   amended parent=prior same-stage; screen parent=
   final calibration; gate parent=final screen;
   full87 reuses screen header.
8. Owner schema: decided_by non-empty string, date
   YYYY-MM-DD inside every non-null b/d/e/h
   [COINED placement/formats]. b report-only keys
   {decided_by,date,report_only:true}; other b no
   report_only. pre_gate=false=>threshold null;
   true=>non-null decimal string [COINED].
   effort_gate 6/8=minimum authorised effort
   [COINED semantics, owner ratification];
   fto_stage §2.16.9 coined/undefined until owner
   ratifies stage meaning. Null mapping §2.11.6
   stands: b blocks A/B saving computation, d
   blocks screen dumping after calibration, e/h
   block gate scoring; §2.16.9 coarse wording does
   not supersede. Probe authoring pre-h not
   authorised here if fto_stage could gate probe/
   build; risk unresolved.
9. Blockers: §2.7a baseline pin, §2.13.2
   verification + any fix/re-verification, D7+D4/
   D5 sequencing, layout interiors item 7, A/B +
   calibration derivation, calibration execution,
   probe implementation, owner b/d/e/h incl. coined-
   domain ratification. §2.15/§2.16 discharge and
   blocker sentences superseded accordingly.


### 2.18 Wave-53 mechanics pins (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined.
CORRECTION: §2.17.7 interiors are authored in items
5-7 below; §2.12.3 layout freeze is discharged only
after an independent check of items 1-7 against
§2.9-§2.17 and code is recorded. Screen still
cannot run. Invented pins [COINED]; owner values
remain owner's alone. Type notation: S string,
I JSON integer, B bool, H64 [0-9a-f]{64},
C40 [0-9a-f]{40}, D decimal string
-?(0|[1-9][0-9]*)(\.[0-9]+)?, D6 D with exactly
6 fractional digits, R {denominator:I>0,
numerator:I>=0} in lowest terms.
1. Corrections/scope: bundled descriptor asserts
   has_c5||has_c4, use_cross=leaf cross_present,
   has_c5=1=>cross_present=1, threshold<=2^62 when
   has_c4=1 (§2.14.5 otherwise stands).
   source_ordinal is ordinal_in_stream of the
   pass-1 prev_lpc source in same frame/stream;
   form-0 expanded order/shift/coeffs equal that
   source leaf's; inheritance_source=1 iff some
   form-0 leaf names it. Chunk sequence strictly
   alternates tag-0/leaf-reference, starts tag-0,
   ends leaf-reference, tags only 0/1. Leaf
   cross_present is cross availability, not use;
   forcing use is §2.11.3. Winning call:
   allow_arith=1, entropy_effort in {0, stage
   effort}, try_bundled=1=>entropy_effort=stage
   effort; method -1 canonical §2.17.2. Effort
   scope: wrapper=1 only gate, sample_len>=131072,
   no kind-7/form-0 leaf; wrapper=2 sample_len
   >=8192; sparse lane 6 never at e6/e8; kind 7
   only e8, segment_len>=32768, wrapper!=1;
   form-0 segment_len>=1024, wrapper!=1. Signal/
   reference: begin=max(segment_offset,order),
   base=max(0,begin-(kind5?max(order,7):order)),
   arrays length segment_offset+segment_len-base,
   values wasted-shifted decorrelated stream /
   first-decoded reference; zero-fill in fit only
   outside [0,segment_offset+segment_len).
2. Active grammar (inactive fields stored-as-
   captured within stored width, bool fields {0,1},
   no inactive range/count assert; variant and
   reconstruction ignore inactive fields):
   kind 0 constant in signed effective width;
   kind 2 order 1..4; kinds 3/4/5/7 order 1..32,
   shift 8..20, coeffs count=order, kind 5
   cross_coeffs count=8, sum |coeffs|+|active
   cross| <= min(64<<shift,2^22), each |q|<=2^22;
   kind 4 pitch_lag 16..4096, kind 7 pitch_lag
   4097..2^20 (captured section_history=0) or
   ..2^23 (=1), pitch_gain_q10 -2048..2048;
   kind 6 synth_block 1024/2048/4096, blocks
   ceil(segment_len/block), admitted partials
   1..16, coef_shift -6..24, freq_code
   1..block*64-1, coef -2048..2047, non-admitted
   coef_shift 0/partials empty, order 0..32 and
   order>0 shift/coeffs as kinds 3/4/5/7.
   Cascade active kinds 2..7 only: use_nlms=1=>
   nlms_order in {8,16,32,64,128,256}, mu in
   {256,384,512,768,1024,1536,2048,3072,4096,
   5120,6144,7168,8192,10240,12288,14336,16384},
   same for stage 2 when use_nlms2=1; signsig
   order {8,16,32,64,128,256,512,1024}, mode 1
   only order 512/1024, step classic
   {2,4,8,16,32,64,128,256}, long mode 0
   {1,2,4,8}, long mode 1 {2,4,8}.
   uses_section_history=1=>kind 7 and captured
   section_history=1; segment_abs asserted only
   when section_history=1, then =frame
   sample_offset+segment_offset. EntropyMeta
   (method>=0): stream=stream_index, stream_bits/
   wasted/decorr from frame arrays/mode, depth=
   leaf depth 0..32, pred_kind=kind, order=
   spec.order, nlms/stage2/signsign §2.14.3.
3. Template exact: bytes 0..7 magic
   46 4C 53 4E 44 00 00 01, u16 major 0, u16
   minor 1, u32 must-understand bit0=OR frame
   section_history_used, other bits 0, u32
   may-ignore 0, u32 header_len at 20..23;
   StreamInfo block at 24 (type 0x80000001,
   length 54; sample_rate/channels/bits/
   channel_mask/total_samples=samples_per_channel/
   frame_samples=nominal_frame_samples/pcm_sha256
   equal dump header); SeekTable block at 86
   (type 3, length 4+20*frame_count, u32 count,
   entries sample_offset u64/byte_offset u64/
   frame_len u32 at 98+20*i, byte_offset field
   106+20*i); template_len=98+20*frame_count;
   only byte_offset fields patch in arm files.
   Frame record header: sample_len u32,
   payload_len u32, CRC-32C u32, payload.
   nominal_frame_samples=shipped
   auto_frame_samples(stage effort,sample_rate);
   frame sample_len=nominal except last
   1..nominal; frame_count=ceil(samples/nominal).
4. Capture timing/parity/warmup: dump and sidecar
   entry written only after Off encode
   verify-by-readback passes; off_sha256 is the
   pinned encoder binary's file under §2.11.1
   options, probe reconstruction byte-identical
   to it (off_reconstruction assert includes this
   parity); failed encode writes no dump/sidecar
   entry. Warmup divergence predicate: wrapper
   0/2, kind 7, captured section_history=0,
   template bit0=1, frame_index>0, pitch_lag>
   segment_offset-order; any such leaf refuses
   dump and escalates as encoder bug, unmeasured.
   Wrapper 3 normalized warmup=captured; wrapper
   1 has no kind-7 leaf (item 1).
5. Canonical JSON: sorted keys, separators
   (",",":"), ensure_ascii=false, allow_nan=false,
   UTF-8, no trailing newline in hashed objects,
   JSONL one LF/line; reader refuses duplicate
   keys, non-integer numbers, -0, leading zeros,
   lone surrogates, and any byte sequence whose
   re-serialisation differs. Probe header exact
   keys §2.15.6 plus amendment_reason; scalars:
   arm_table S exact bytes between §2.7f markers
   at spec_commit, build_flags/compiler/
   target_arch non-empty S, derivation_python_
   version S [0-9]+\.[0-9]+\.[0-9]+ [COINED],
   effort I stage matrix §2.17.7, encoder/probe
   binary H64, encoder_pin/probe_source/spec
   commit C40, manifest_files exactly
   [docs/corpus/real-v1-manifest.json,
   docs/corpus/extra-manifest.json, extra2..extra10
   same pattern] in §2.11.5 order,
   manifest_set_sha256 §2.12.1 value, stage S,
   parent H64|null and amendment_reason S|null
   per §2.17.7 (non-null iff same-stage amendment
   of parent). ab {a:[{file:S,performer:S}],
   a_performers:I,a_tracks:I,b:[same],
   b_performers:I,b_tracks:I,list_sha256:H64,
   rule:S} [COINED keys], rule exactly
   "bucket=int(sha256(performer.strip().lower()
   .encode()).hexdigest()[:8],16)%100;A=60..69;
   B=70..79" [COINED string]; counts=lengths/
   distinct performers, file-sorted unique,
   disjoint, performer-disjoint, union
   validation-87, hash §2.11.5. calibration
   {rule:S,selected:[{file:S,performer:S}] length
   3,validation_totals:{channel_samples:I,
   seconds:R,tracks:87},validation_tracks:
   [{bits_per_sample:I,channels:I,file:S,
   sample_rate:I,samples_per_channel:I}]}
   [COINED keys], rule exactly
   "sha256(flitzsound-f7f1-calibration-v1+0x00+
   file) ascending;skip performer match;first 3"
   [COINED string]; validation_tracks file-sorted
   87, totals recompute §2.11.5, selected subset,
   performer-disjoint. cost {cache_state:
   non-empty S,cpu_clock:"process_cpu_time",
   encoder_thread_count:I>=1,gpu:false,hardware:
   non-empty S,repetitions:I>=1,rss_method:
   "linux-vmhwm-kib",thread_count:I>=1} [COINED
   keys/values]. encode_options {accelerator:
   null,effort:I=probe effort,frame_samples:0,
   picture:null,residual_dump_path:"",
   section_history:true,tags:[],
   verify_after_encode:true}. frozen33 {count:33,
   list_sha256:H64,tracks:[S] file-sorted unique}
   [COINED keys], hash §2.11.6. owner_decisions
   {b,d,e,h}: b null|{consequence:S,decided_by:S,
   date:YYYY-MM-DD valid calendar,denominator:S,
   hardware_pin:S,metric:S,threshold:D}|
   {date,decided_by,report_only:true}; d null|
   {budget_bytes:I>=0,budget_ram_kib:I>=0,
   ceiling_referent:S,consequence:S,date,
   decided_by}; e null|{date,decided_by,pre_gate:
   B,pre_gate_threshold:D|null}; h null|{date,
   decided_by,effort_gate:6|8,fto_stage:S};
   S fields non-empty, §2.17.8 null mapping and
   coined-domain ratification stand.
6. Dump header exact keys §2.11.2, types:
   ab_label S|null (§2.17.7), bits_per_sample/
   channels/sample_rate I (format domains),
   channel_mask I 0..2^32-1, effort I, encoder_
   binary_sha256/excerpt_sha256/manifest_set_
   sha256/off_sha256/pcm_sha256/probe_header_
   sha256 H64, encoder_pin_commit/spec_commit
   C40, frame_lengths [I], nominal_frame_samples
   I 1..2^20, off_bytes I>0, samples_per_channel
   I>0, stage/track S, track no / or \ or NUL.
   Assert effort/stage/spec/encoder/manifest/
   probe-header hash match probe header,
   frame_lengths=frame sample_lens, template
   StreamInfo equality item 3, off_bytes §2.17.6,
   ab_label matches ab lists or null at gate.
   Envelope: magic F7D1, u32 version 1, u32
   header_len=JSON bytes <=remaining file bytes,
   records u8 type/u64 payload_len/payload/u32
   CRC-32C, payload_len<=remaining-13 checked
   before allocation, sequence type-0 then frame
   + its leaves, EOF exact, no trailing bytes.
   Sidecar exact keys §2.11.2, types bytes/
   eligible_leaves/leaves I>=0, dump_file=
   track+".f7d1", probe_header_sha256/sha256
   H64 (sha256=dump file bytes, bytes=file size),
   stage/track S matching dump header; lines
   track file-sorted, counts match dump.
7. Results exact top keys §2.11.6; effort/
   encoder_pin_commit/probe_header_sha256/
   spec_commit/stage match probe header (full87:
   screen header, effort 6). arms [{arm:I,name:S}]
   calibration [], screen/full87 arms 0..3 names
   Off/F7-only/F1-only/F1+F7, gate [0,best].
   populations [{arm_results:[{arm:I,d_bits:I,
   delta_bytes:I,exact_leaf_delta_bits:I,
   forced_d_bits:I,forced_delta_bytes:I,
   forced_leaf_delta_bits:I,pass:B|null,
   saved_bytes:I,saving_pct:D6}],name:S,
   off_bytes:I,tracks:I}] [COINED keys]:
   calibration [calibration/3, arm_results []],
   screen [A,B], full87 [A,B,full87], gate
   [frozen33/33]; arm_results in arms order,
   saved_bytes=-delta_bytes, d_bits=8*delta_bytes
   -exact_leaf_delta_bits, forced likewise,
   saving_pct §2.11.6, pass null for arm 0/A/
   calibration, else saved_bytes*5000>=off_bytes;
   arm 0 all-zero, saving_pct "0.000000".
   tracks file-sorted: calibration [{ab_label:S,
   coverage:{eligible_leaf_count:I,eligible_len:I,
   fit_rows:I,residual_count:I,sparse_inner_
   stream_samples:I,total_leaves:I,total_stream_
   samples:I},dump_bytes:I,file:S,off_bytes:I}]
   [COINED keys], no saving_pct/delta at any
   depth; screen/full87 [{ab_label:"A"|"B",
   arm_results:[{arm,d_bits,delta_bytes,exact_
   leaf_delta_bits,forced_d_bits,forced_delta_
   bytes,forced_leaf_delta_bits}],file,off_bytes}];
   gate ab_label null, arms [0,best]. diagnostics
   exact keys {decomposition,failure_counts,
   forced,global_alpha,inheritance,nested,
   stratification} [COINED]: failure_counts
   [{arm,counts:{admitted,exact_evaluation_
   failure,evaluated_not_admitted,identical_to_
   earlier_alpha,identical_to_incumbent,mad_zero_
   or_nonfinite_scale,nonfinite_iterate,pivot,
   quantisation_reject:I},population:S}] arms
   1..3 (gate best) x populations, calibration
   []; forced [{arm,counts:{applied,incumbent_
   all_failed,incumbent_all_identical,incumbent_
   no_surviving_variant:I},population}] same
   scope; global_alpha [{alpha:D in menu decimal
   strings 0,0.00001,0.00003,0.0001,0.0003,0.001,
   0.003,0.01,0.03,0.1,admitted_leaves:I,failed_
   or_rejected_or_identical:I,leaf_delta_bits:I,
   population:"A"|"B"}] screen/full87 only, else
   []; nested [{gross_e:I,gross_s:I,identity_
   verified:B,population:"A"|"B",shared_eval_
   credit:I|null,shared_solve_credit:I|null,
   unique_e:I|null,unique_s:I|null}] screen/
   full87 only, credits/unique null unless
   identity_verified; decomposition [{b3_eq_b2_
   lt_inc:I,b3_eq_inc:I,b3_lt_b2:I,eligible_
   leaves:I,population:"A"|"B",sum_m_bits:I}]
   screen/full87 only; inheritance [{eligible_
   leaves:I,form0_leaves:I,otherwise_eligible_
   excluded_sources:I,population:S,source_leaves_
   by_kind:{kind3:I,kind4:I,kind5:I,kind7:I}}]
   all stages/populations; stratification
   [{dimension:S in bits_per_sample|channels|
   decorr_mode|swapped|wrapper|kind|method_mode_
   submode|cascade,leaf_delta_bits:I,leaves:I,
   population:S,value:S}] screen/full87/gate,
   calibration []. cost {per_arm_wall_ns:
   [{arm:I,wall_ns:I>=0}],phases:[{median_wall_
   ns:I,name:S in dump_off|scoring|reconstruction,
   range_wall_ns:[I,I],repetitions:[{cpu_ns:I>=0,
   peak_rss_kib:I>=0,wall_ns:I>=0}]}],total_
   scoring_wall_ns:I>=0,work_counts:{exact_
   evaluations:{arm_admission:I,incumbent_
   recompute:I,reconstruction:I},g0_builds:I,
   gram_multiply_adds:I,irls_iterations:I,
   median_sorts:I,residual_evaluations:I,solves:
   I,weighted_gram_builds:I,weighted_gram_
   multiply_adds:I}} [COINED keys]; phases
   calibration [dump_off,reconstruction], screen/
   gate all three, full87 [scoring,reconstruction];
   repetitions length=probe cost repetitions,
   median=lower median of wall_ns [COINED],
   range=[min,max]; per_arm arms 1..3 screen/
   full87, best gate, [] calibration (total 0);
   work counts §2.9.5/§2.11.7, calibration arm
   work zero. asserts {failures:[S],form0_
   identity,incumbent_recompute,off_reconstruction,
   tree_identity: each "pass"|"fail"|"not_run"}
   [COINED values]; halt {halted:B,reason:S|null},
   halted iff reason non-null, reason prefixed
   "before_saving: " or "after_saving: " [COINED];
   before_saving halt: populations/tracks
   arm_results [], diagnostics arrays [], cost
   completed phases only; after_saving halt:
   values present but invalid, §2.11.6 stands.
8. Blockers: §2.7a baseline pin, §2.13.2
   verification + any fix/re-verification, D7+D4/
   D5 sequencing, item 5-7 interiors independent
   check, A/B + calibration derivation, calibration
   execution, probe implementation, owner b/d/e/h
   incl. coined-domain ratification. Saving, dump
   size, DP manifestation remain unmeasured.


### 2.19 Wave-54 independent interiors/layout check
(owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined.
Independent check of §2.18 items 1-7 against
§2.9-§2.17 and code at 69bec34 recorded:
items 1-4 re-derive from code (bundled/source/
chunk/winning-call/effort scope, active grammar,
exact template, capture timing/warmup refusal)
and items 5-7 key sets/types/nullability are
authored as stated, incl. manifest-set SHA-256
recomputed equal to §2.12.1 and A/B rule string
equal to tools/corpus_splits.py. Corrections:
EntropyMeta depth assert will fail on current
DP encoder meta by the §2.14.1 delta (intended;
§2.13.2 still owed); warmup predicate is a
conservative refusal, not exact divergence
(both counts capped at segment_len are equal);
kind-7/wrapper-1/sparse-lane-6 scope claims
hold within stage efforts 6/8 only.
CORRECTION: §2.12.3 layout freeze is NOT
discharged. Residual interiors owed pre-probe:
(1) calibration selected list order and
performer normalisation restated in item 5;
(2) owner e schema cannot encode pre-gate
population (validation-B vs full-87, §2.7e);
(3) forced-count partition semantics/sum and
stratification value encodings per dimension;
(4) sparse_inner_stream_samples and
total_stream_samples definitions for sparse
frames; (5) halt before_saving exact shape
(calibration tracks, diagnostics inheritance,
per_arm/work_counts/total) vs item 7 exact
keys; (6) cost repetitions scope per phase,
arm-0/total wall relation, calibration
work-count fields, shared-process RSS
declaration field; (7) cascade assert scope
when use_nlms=0 with use_nlms2/use_signsign=1,
and section_history=1 asserts for kind!=7 /
wrapper 3. Screen still cannot run. Blockers:
§2.7a baseline pin, §2.13.2 verification + any
fix/re-verification, D7+D4/D5 sequencing,
residual interiors above, A/B + calibration
derivation, calibration execution, probe
implementation, owner b/d/e/h incl. coined-
domain ratification. Saving, dump size, DP
manifestation remain unmeasured. §2.18 item 8
blocker list superseded accordingly.

### 2.20 Wave-55 residual interiors (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined, no
owner decision made. Closes §2.19 residuals (1)-(7)
as spec pins; invented pins [COINED], owner
ratification owed. No probe implements any of this
(no F7D1/f7f1/probe code in tree at 6bede85);
shipped-code citations ground semantics only.
§2.12.3 layout freeze is NOT discharged by this
section: discharge requires a recorded independent
check of items 1-7 against §2.9-§2.19 and code.
Screen still cannot run. Wave56 correction: §2.20
AMENDS §2.18 exact key sets where it adds keys --
item 1 calibration.replaced, item 2 e.pre_gate_
population, item 3 stratification.arm, item 5
halt shape, item 6 cost.rss_scope; a validator
must apply §2.18 exact keys as amended here, not
§2.18 alone.
1. Calibration/A-B order+normalisation (restates
   §2.9.3/§2.9.6/§2.11.5 in §2.18 item 5): every
   performer string in ab/calibration is the
   resolved performer normalised by CPython
   strip().lower() (tools/corpus_splits.py:18;
   performer present/non-empty asserted, no
   artist/file fallback), non-empty and equal to
   its own strip().lower(). ab a/b file byte-sorted.
   calibration.selected is in SELECTION order
   (digest bytes ascending, tie file byte order;
   §2.9.6), not file-sorted; validation_tracks
   file byte-sorted. calibration gains
   replaced:[{file:S,performer:S,reason:S in
   unreadable|manifest_mismatch}] [COINED keys/
   domain], in selection-hash order, [] normally;
   selected recomputes as first 3 skipping
   normalised-performer matches and replaced
   files (§2.9.6 replacement rule). Selected/
   replaced files ASCII, subset of validation-87,
   selected performer-disjoint.
2. Owner e population: e schema becomes
   e null|{date,decided_by,pre_gate:B,
   pre_gate_population:null|"validation_b"|
   "full87",pre_gate_threshold:D|null} [COINED
   key/domain]; pre_gate=false => population and
   threshold null; true => both non-null
   (threshold §2.17.8). Population choice and
   threshold remain owner's (§2.7e options:
   none/validation-B/full-87); this pin decides
   neither. Pre-gate stage/header/results
   mechanics remain OWED (§2.12.5: frozen in
   probe header before that stage); no existing
   stage value encodes an e8 validation pre-gate.
   Null e blocks gate scoring (§2.17.8).
3. Forced partition + stratification values.
   Forced counts are leaf-level, per arm (1..3,
   gate best) x population (name = results
   populations[].name: A|B|full87|frozen33
   [COINED]), restricted to stage-valid
   (arm,population) pairs only (screen arms 1..3
   x A|B, full87 arms 1..3 x A|B|full87, gate best
   x frozen33; wave56 correction -- impossible
   pairs such as screen/full87 or gate/A must not
   be emitted), mutually exclusive, summing to
   eligible leaves in that population
   (inheritance eligible_leaves): applied = >=1
   surviving distinct variant (admitted or
   evaluated_not_admitted, §2.10.4 taxonomy);
   else incumbent_all_identical = every attempted
   variant identical_to_incumbent; else
   incumbent_all_failed = no identical_to_
   incumbent variant and every variant in
   {mad_zero_or_nonfinite_scale,nonfinite_
   iterate,pivot,quantisation_reject,exact_
   evaluation_failure}; else incumbent_no_
   surviving_variant (residual, incl. mixed
   failed+identical and identical_to_earlier_
   alpha with failed retained variant) [COINED
   partition]. Sum of applied leaves' forced
   leaf delta_bits = population forced_leaf_
   delta_bits (non-applied contribute 0).
   Stratification gains arm:I [COINED key,
   §2.18 item 7 amended]: arms 1..3 screen/
   full87, best gate, populations as forced;
   eligible leaves only; per (arm,population,
   dimension) leaves sum to eligible leaves and
   leaf_delta_bits sums to exact_leaf_delta_bits.
   Value encodings [COINED], decimal no leading
   zeros: bits_per_sample "8"|"16"|"24"|"32";
   channels "1".."8"; decorr_mode "0".."4"
   (inner mode); swapped "0"|"1"; wrapper
   "0".."3"; kind "3"|"5"; method_mode_submode
   "<method>,<mode>,<submode>" e.g. "0,-1,-1",
   "3,3,1"; cascade "none" (use_nlms=0, inactive
   nlms2/signsign ignored, item 7) | "nlms" |
   "nlms+nlms2" | "signsign" | "nlms+nlms2+signsign"
   (wave56 rename: stage-1 nlms is also active in
   the latter two; bare "nlms2" was misreadable)
   (latter three only use_nlms=1). Entries sorted
   by (population,arm,dimension,value) [COINED];
   zero-leaf values omitted.
4. Sparse coverage: total_stream_samples =
   channels*samples_per_channel (= sum over
   frames channels*sample_len, OUTER length);
   sparse_inner_stream_samples = sum over
   wrapper=3 frames channels*inner_len, 0 if
   none [COINED definitions]. inner_len =
   sample_len except lane 3: sample_len/factor
   +(decim_mode=3), factor 4 iff decim_mode=1
   else 2 (codec.cpp:10244,10261-10266). Hence
   sum leaf segment_len = total_stream_samples
   - sum wrapper=3 channels*(sample_len-
   inner_len); eligible_len/fit_rows/residual_
   count are inner-coordinate sums (§2.11.5).
5. Halt before_saving exact shape (supersedes
   §2.18 item 7 halt sentence): top keys/arms as
   stage-normal (gate arms [0,best], best known
   from screen). populations: stage-normal names
   in order, arm_results [], tracks/off_bytes
   over COMPLETED dumps only (0/0 if none)
   [COINED]. tracks: completed dumps only,
   file-sorted, stage-normal keys; screen/
   full87/gate arm_results []; calibration
   tracks keep coverage/dump_bytes/off_bytes
   and gain NO arm_results key. diagnostics:
   all seven arrays [], including inheritance
   (supersedes all-stages inheritance for
   before_saving halts only). cost: phases =
   completed phases only (item 6 repetition
   lengths), per_arm_wall_ns [], total_scoring_
   wall_ns 0, work_counts all zero incl.
   exact_evaluations subkeys [COINED zeroing;
   partial work not reported]. asserts as
   actually run (pass|fail|not_run, failures
   list); halt does not force a fail. After_
   saving halt: §2.18 item 7 stands (values
   present, invalid).
6. Cost ambiguities: repetitions repeat SCORING
   only (§2.11.7): scoring phase repetitions
   length = probe cost repetitions; dump_off/
   reconstruction length 1 always (wave56: this
   SUPERSEDES §2.18 item 7 "repetitions length=
   probe cost repetitions" for dump_off/
   reconstruction phases; scoring keeps it;
   calibration
   has no scoring phase, both phases length 1);
   median/range over that phase's repetitions
   (§2.18 lower median stands). per_arm_wall_ns
   and work_counts are from scoring repetition 1
   (repetitions asserted identical integers);
   total_scoring_wall_ns = scoring repetition-1
   wall; sum(per_arm) <= total, difference =
   arm-0/shared/unattributed, equality NOT
   asserted (per_arm excludes arm 0, §2.18).
   Calibration work_counts: g0_builds/gram_
   multiply_adds/irls_iterations/median_sorts/
   residual_evaluations/solves/weighted_gram_*
   = 0, exact_evaluations.arm_admission = 0,
   incumbent_recompute/reconstruction = actual
   counts [COINED field split]. Probe cost gains
   rss_scope:"per_phase_process"|
   "shared_process_cumulative" [COINED key/
   domain]: peak_rss_kib is VmHWM at phase/
   repetition end; under shared scope values are
   cumulative non-decreasing within the process
   and must not be read as per-phase peaks
   (§2.9.5 declaration duty).
7. Cascade/section asserts: active cascade iff
   kind 2..7 AND use_nlms=1 (write_leaf
   codec.cpp:4215-4222; apply_nlms_* early-return
   :3893-3894,3912-3913; meta stage2/signsign
   gated :4260-4261): then §2.18 item 2 ranges
   for nlms, plus nlms2 iff use_nlms2=1, signsig
   iff use_signsign=1. If use_nlms=0 or kind 0/1:
   use_nlms2/use_signsign stored-as-captured
   {0,1}, order/mu/step/mode inactive stored-
   width only, NO range assert, ignored by
   reconstruction/meta/stratification; probe must
   not refuse via validate_spec signsig check
   (codec.cpp:8588, which fires regardless of
   use_nlms, unlike nlms2 :8575) on inactive
   fields [COINED assert scope]. Section:
   section_history=1 => kind 7, wrapper 0|2,
   segment_abs = frame sample_offset+
   segment_offset, pitch_lag 4097..2^23;
   kind!=7 => section_history=0 and
   uses_section_history=0; wrapper 1|3 => every
   leaf section_history=0, uses=0, frame
   section_history_used=0 (sparse codec.cpp:
   10215; encoder sets section only kind 7
   :8183,8228; decoder :8884-8887; warmup
   :2831-2838). uses=1 => kind 7, section=1,
   wrapper 0|2, frame used=1, template bit0=1;
   section=1 does not imply uses/frame/template.
   segment_abs unasserted when section=0.
8. Blockers: §2.7a baseline pin, §2.13.2
   verification + any fix/re-verification,
   D7+D4/D5 sequencing, independent check of
   items 1-7, pre-gate stage mechanics (item 2),
   A/B + calibration derivation, calibration
   execution, probe implementation, owner
   b/d/e/h incl. coined-domain ratification
   (items 1-3,5-7). Saving, dump size, DP
   manifestation remain unmeasured. §2.19
   blocker list superseded accordingly.

### 2.21 Wave-57 correction/pin round (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined, no
owner decision made. Corrects/pins §2.20 items 1-7
where audit found contradiction or unpinned
ambiguity; invented pins [COINED], owner
ratification owed incl. §2.20 item 4 coined
definitions. No F7 probe implements any of this
(generic tools/*probe* files exist and are not an
F7 probe). §2.12.3 layout freeze is NOT discharged:
discharge requires a recorded independent check of
§2.18 as amended by §2.20-§2.21 against
§2.9-§2.20 and code. Screen still cannot run.
1. Calibration (amends §2.20 item 1): selected
   selection-order supersedes §2.11.5 file-sorted
   header lists for calibration.selected only; ab
   a/b and validation_tracks remain file
   byte-sorted. Calibration rule string becomes
   "sha256(flitzsound-f7f1-calibration-v1+0x00+
   file) ascending;skip performer match;skip
   replaced files;first 3" [COINED string],
   superseding §2.18 item 5 rule. Replaced is
   determined by preflight (open/parse + manifest
   field check, no saving read) before the first
   calibration probe header is frozen [COINED
   sequencing]; unreadability discovered after
   header freeze halts before_saving and escalates,
   never silently replaces under a frozen header.
   Replaced entries are unique by file, disjoint
   from selected, performer equal to the ab-list
   performer for that file; reason is
   manifest_mismatch if manifest fields mismatch,
   else unreadable [COINED precedence]. No-fallback
   grounding is §2.12.6, not tools/corpus_splits.py
   (which has the fallback at :26; :18 grounds
   strip().lower() only).
2. Owner e (clarifies §2.20 item 2): schema alone
   does not authorise a pre-gate. Threshold unit,
   comparison rule/denominator, effort (e8 per
   §2.7e; "full87" population is not the e6 full87
   stage), stage/header/results values, and
   pass/fail consequence remain OWED pre-gate
   mechanics, frozen before that stage (§2.12.5);
   non-null pre_gate=true blocks gate scoring until
   those mechanics are recorded and the pre-gate
   stage has run. No unit/threshold is coined here.
3. Forced/stratification/diagnostics (amends
   §2.20 item 3): attempted variants are pre-dedupe
   alpha attempts (arm 1: 10, arm 2: 1, arm 3: 10
   per eligible leaf), each in exactly one §2.10.4
   category; attempted >=1 per eligible leaf/arm,
   else probe-bug halt [COINED]. failure_counts
   counts sum to eligible_leaves x alphas for that
   (arm,population). Stage-valid (arm,population)
   pairs of §2.20 item 3 apply also to
   failure_counts; inheritance populations are
   stage-normal names (calibration; screen A,B;
   full87 A,B,full87; gate frozen33) [COINED].
   Forced/failure_counts entries exist for every
   stage-valid pair even at eligible_leaves=0, and
   inheritance for every stage-normal population
   [COINED]; entry order is population stage order,
   then arm ascending [COINED]. Stratification
   sort is bytewise on population/dimension/value,
   numeric on arm [COINED]. method_mode_submode
   values obey §2.17.5 (method -1..3; mode -1
   unless method 3, then 0..4; submode -1 unless
   mode 3, then 0..1), decimal, no leading zeros,
   no "-0". Cascade value "signsign" is renamed
   "nlms+signsign" [COINED domain, supersedes
   §2.20 item 3]; mapping: none = use_nlms=0;
   nlms / nlms+nlms2 / nlms+signsign /
   nlms+nlms2+signsign = use_nlms=1 with
   (use_nlms2,use_signsign) = (0,0)/(1,0)/(0,1)/
   (1,1). All four non-none values require
   use_nlms=1.
4. Halt (amends §2.20 item 5): population
   tracks/off_bytes count completed dumps in that
   population (full87 = A_completed+B_completed,
   off_bytes summed likewise; calibration =
   completed calibration dumps) [COINED]. Halt
   before any probe header exists emits no results
   object (exact top keys require
   probe_header_sha256), escalation only [COINED].
   No passing screen arm => no gate results object
   is emitted (best undefined) [COINED]. asserts
   failures is non-empty iff at least one assert
   is "fail" [COINED].
5. Cost (amends §2.20 item 6): per_arm/work_counts/
   total-from-repetition-1 sentences scope to
   screen/full87/gate only; calibration per_arm [],
   total_scoring_wall_ns 0 (§2.18 stands), work
   counts per §2.20 item 6 field split.
   Repetitions asserted identical in result and
   work-count integers only, never wall/cpu/RSS.
   Lower median = sorted wall_ns[(n-1)//2]
   [COINED formula]. rss_scope must describe the
   actual topology uniformly: per_phase_process =
   every phase/repetition in its own process;
   shared_process_cumulative = all phases/
   repetitions in one process; mixed topology must
   not emit either label and halts/escalates until
   a scope value is coined and ratified [COINED].
6. Cascade/section (amends §2.20 item 7): probe
   must not refuse inactive fields via either
   validate_spec check -- signsig (codec.cpp:8588,
   any use_nlms) or nlms/nlms2 (codec.cpp:8575,
   8583-8586, kind 0/1 with captured use_nlms=1).
   Inactive sub-stages within an active cascade
   (use_nlms=1, use_nlms2=0 or use_signsign=0):
   that sub-stage order/mu/step/mode stored-width
   only, no range assert, ignored by
   reconstruction/meta/stratification. Citation
   corrections: write_leaf kind gate
   codec.cpp:4168-4175 + use_nlms bit :4215;
   decoder section codec.cpp:8883-8886; warmup
   codec.cpp:2831-2835.
7. Blockers: §2.7a baseline pin, §2.13.2
   verification + any fix/re-verification,
   D7+D4/D5 sequencing, §2.12.3 layout-freeze
   discharge via independent check above, pre-gate
   mechanics (item 2), A/B + calibration derivation,
   calibration execution, probe implementation,
   owner b/d/e/h incl. coined-domain ratification
   (§2.20 items 1-7, §2.21 items 1,3-6). Saving,
   dump size, DP manifestation remain unmeasured.
   §2.20 item 8 blocker list superseded accordingly.

### 2.22 Wave-58 correction/pin round (owner b/d/e/h unchanged)

Docs-only, no saving read, no threshold coined, no
owner decision made. Pins §2.21 ambiguities; invented
pins [COINED], owner ratification owed. §2.12.3 layout
freeze NOT discharged: discharge requires a recorded
independent check of §2.18 as amended by §2.20-§2.22
against §2.9-§2.21, §3, and code. Screen still cannot
run. §3 Arms/Sequencing and §4 blocker/next-step lists
are superseded by §2.21 item 7 as amended here.
1. Calibration (amends §2.21 item 1): rule string gains
   ";tie file byte order" after "ascending" [COINED
   string, restores §2.9.6/§2.20]. replaced order is
   selection-hash order (digest, then file) and, with
   selected, supersedes §2.11.5 file-sorted header
   lists; ab/validation_tracks remain file-sorted.
   Preflight walks selection order, skipping performer
   matches without preflighting them, preflights each
   candidate it would select, records replaced, and
   stops at 3 selected [COINED scope]. Manifest check
   is: file exists, excerpt SHA-256 equals manifest
   sha256, and bits/channels/sample_rate equal parsed
   header [COINED field set]; missing/unparseable/
   hash-mismatch is unreadable unless fields parse and
   mismatch, then manifest_mismatch. Post-freeze
   unreadability: halt before_saving, escalate; a new
   selection only under an amended calibration header
   disclosing parent+reason (§2.11.6), never in place
   [COINED]. Screen header calibration object equals
   final calibration header's exactly.
2. Pre-gate (amends §2.21 item 2): pre_gate=true blocks
   gate scoring until mechanics are recorded AND the
   pre-gate has run AND its recorded pass consequence
   permits the gate; a failed pre-gate never unblocks
   by having run. Owed mechanics additionally: arm
   selection, timing vs full87 rerun, dump/header
   parent chain, owner-d budget applicability, and
   results emission when blocked/failed. No unit/
   threshold coined here.
3. Diagnostics (amends §2.21 item 3): entry-existence
   sentences scope to non-halt results; before_saving
   halt diagnostics remain all [] (§2.20 item 5).
   Stratification sort tuple is (population stage
   order, arm numeric, dimension bytewise, value
   bytewise) [COINED]. Inheritance order is population
   stage order; global_alpha/nested/decomposition
   order is population A then B, global_alpha then
   alpha menu order [COINED]. Gate arm alpha count is
   that arm's screen count. full87 eligible_leaves and
   every full87 diagnostic sum equal A+B counterparts.
4. Halt (amends §2.21 item 4): completed-dump counting
   scopes to before_saving halts only; after_saving
   stands (§2.20 item 5). Completed dump = sidecar-
   listed with dump SHA-256 verified [COINED]. No
   results object for a stage whose own probe header
   is not frozen (earlier-stage headers do not
   substitute), escalation only [COINED]. Owner-null
   or pre-gate-blocked gate likewise emits no gate
   results object [COINED]. asserts.failures entries
   are the failing assert names, each once, in
   form0_identity/incumbent_recompute/
   off_reconstruction/tree_identity order [COINED].
5. Cost (amends §2.21 item 5): rss_scope is declared
   in the probe header from the planned topology
   before execution, per stage results object [COINED
   scope]; actual topology differing from the label,
   or mixed within a stage, halts before_saving and
   escalates; the frozen header is never relabelled.
   Repetition identity covers populations/tracks/
   diagnostics integers and work_counts, excluding all
   wall/cpu/RSS-derived cost integers [COINED scope].
6. Cascade (amends §2.21 item 6, code-grounded):
   signsig validate check (codec.cpp:8588) fires for
   any kind/use_nlms when use_signsign=1. Probe must
   sanitise inactive cascade fields to PredictorSpec
   defaults (codec.cpp:2531-2546) before any
   validate_spec call, or replicate its active-field
   checks; captured dump values unchanged [COINED
   mechanism]. Inactive nlms2 fields are order/mu;
   inactive signsig fields are order/step/mode.
7. Blockers: §2.21 item 7 stands, except pre-gate
   mechanics are owed only if owner e records
   pre_gate=true, and coined-domain ratification
   covers §2.17-§2.22 coined keys/domains/strings
   (incl. §2.20 item 4 definitions, unamended by
   §2.21). Saving, dump size, DP manifestation
   unmeasured.

### 2.23 Wave-59 corrections/pins (docs-only)

Supersedes §2.22 items 1, 3, 4, 5, 6 where they
conflict; §3 Inputs also superseded (item 8).
No probe run, no ratio claim.

1. Calibration manifest check corrected: §2.22
   item 1 required excerpt SHA-256 = manifest
   sha256, but manifest sha256/bytes/duration
   describe the full source file (e.g.
   `docs/corpus/extra10-manifest.json`: 336.92 s
   FLAC) while F7 input is the 20 s excerpt WAV
   (§2.11.1) — as written preflight could never
   select. Manifest check is: excerpt file
   exists and parses by shipped `read_wav`, and
   manifest bits/channels/sample_rate equal
   parsed bits_per_sample/channels/sample_rate.
   Manifest sha256 is source-file hash, NOT
   compared to excerpt; `excerpt_sha256` recorded
   in dump header, no manifest counterpart.
   Missing/unparseable excerpt = `unreadable`;
   parsed-field mismatch = `manifest_mismatch`.
   Calibration exhaustion pinned [COINED]: fewer
   than 3 selectable after exhausting
   validation-87 halts before_saving and
   escalates (no silent short calibration);
   excerpt path derivation from manifest
   `file`/`excerpt` must be recorded in header
   (84/87 validation tracks carry an `excerpt`
   string, 3 none — verified wave 59);
   performer-match is against selected-so-far
   only, replaced tracks' performers do not
   block later selection [COINED];
   `validation_tracks[].samples_per_channel`/
   totals for all 87 are parsed before the
   calibration header freezes, parse failure
   halts/escalates.
2. Sanitisation corrected: §2.22 item 6 field
   list could not make `validate_spec` pass
   (defaults all-zero/false, codec.cpp:2531-2546;
   leaving `use_signsign=1` with order/step 0
   still throws codec.cpp:8588-8601; NLMS
   order/mu sanitised to 0/0 fails
   codec.cpp:8575-8586 legal_stage). Before any
   `validate_spec` call on a captured spec, probe
   must, on a copy only, clear every cascade
   stage inactive for that leaf — kind 0/1 or
   use_nlms=0: use_nlms=use_nlms2=use_signsign=
   false and all nlms/nlms2/signsig order/mu/
   step/mode to PredictorSpec defaults; active
   cascade with use_nlms2=0/use_signsign=0: that
   sub-stage's order/mu resp. order/step/mode to
   defaults — or replicate validate_spec's
   active-field checks exactly. Captured dump
   values unchanged.
3. rss_scope/header governance: probe-header
   `cost` gains `rss_scope:"per_phase_process"|
   "shared_process_cumulative"` [COINED key,
   amending §2.18 item 5 exact keys, which had
   no rss_scope]; results `cost.rss_scope` must
   equal governing header's. Calibration/screen/
   gate governed by own frozen header; full87
   governed by frozen screen header (full87 has
   no own header, §2.18/§2.20) — §2.22 item 4
   read literally forbade any full87 results
   object. Full87 topology differing from screen
   declaration halts before_saving, escalates.
   No results object for a stage whose governing
   header is not frozen.
4. full87 diagnostic sums scoped: for
   diagnostics with a full87 population (forced,
   failure_counts, inheritance, stratification),
   every integer equals A+B sum, stratification
   missing entries counting as 0 (zero-leaf
   values omitted); global_alpha/nested/
   decomposition remain A/B-only, no full87
   entry (§2.22 item 3 unscoped was unsatisfiable
   for those).
5. Pre-gate sequencing [COINED]: threshold
   unit/comparison/denominator mechanics frozen
   before owner e may record `pre_gate=true`
   (§2.20 required non-null threshold while
   §2.21/§2.22 left unit owed — circular); also
   owed before recording: pre-gate stage value,
   effort, arm selection, results-object
   emission on blocked/failed pre-gate.
6. Screen owner-null + completed-dump equality
   [COINED]: screen with null b/d emits no screen
   results object (mirroring gate rule);
   completed dump requires sidecar bytes,
   probe_header_sha256, stage, track, counts all
   matching, duplicate sidecar lines for one
   track = invalid.
7. Repetition identity scope [COINED]: full
   results equality across repetitions except
   cost phase/per-arm/total wall/cpu/RSS fields,
   screen/full87/gate only; calibration exempt
   (no scoring phase). saving_pct/pass/asserts/
   halt/diagnostics identity fields are inside
   the equality, not exempt integers.
8. §3 Inputs superseded: "manifest verification
   result" in probe header (§3 Inputs) does not
   exist in exact header key set; §2.18 keys +
   item 3 above govern. FORMAT.md cross-residual
   wording flagged, not edited here: mode-7
   section says cross context from stream 1
   (first decoded) while normative entropy
   sections (FORMAT.md:747-751, 779-781, 809-811,
   995-998, 1150-1154, 1405-1406) still say
   stream 0/second stream; code follows
   first-decoded/second-decoded
   (codec.cpp:9382-9389, 9852-9856). FORMAT
   correction to first/second-decoded wording
   is owed as its own verified change; until
   then code + mode-7 section govern reading.

### 2.24 Wave-60 corrections/pins (docs-only)

Supersedes §2.23 items 1,3,5,6,7 and §2.22 item 2
where they conflict; §3 Inputs superseded only for
"manifest verification result". Coined-domain
ratification and §2.12.3 discharge check extend to
§2.23-§2.24. Screen still cannot run; owner
§2.7b/d/e/h unchanged. Item-9 disposition (wave-42)
is closed, not an open owner decision. No probe
run, no ratio claim.
1. Calibration: excerpt is not uniformly 20 s
   (79x20s, 4 full-track, 1 full-utterance,
   3 unspecified of 87 validation). Manifest excerpt
   string grammar is "<path>.wav" + one of the three
   manifested suffixes [COINED grammar]; derivation
   for the 3 tracks without excerpt, a header schema
   slot for excerpt path/derivation (exact keys §2.18
   have none), and totals-vs-replaced sequencing
   are OWED: an unreadable track has no
   samples_per_channel, so validation_totals
   cannot freeze while it is merely "replaced".
   Until pinned, calibration header cannot freeze
   on an unreadable/missing excerpt; halt/escalate.
   Format-field check stands; it does not verify
   excerpt identity/length.
2. Sanitisation stands; rationale corrected:
   inactive nlms2 0/0 does not fail legal_stage
   (codec.cpp:8583-8586 gates on use_nlms2).
   "Replicate checks" means §2.20 item 7 active
   cascade definition plus all non-cascade
   validate_spec checks.
3. rss_scope: probe-header key is §2.20 item 6,
   not new. Results cost exact keys (§2.18 item 7)
   gain rss_scope, equal to governing header's
   [COINED key]. Full87 governed by screen header
   for its scoring/reconstruction phases.
4. full87 sums keyed: forced/failure_counts by
   (arm,population), inheritance by population,
   stratification by (arm,population,dimension,
   value), missing stratification entry = 0;
   other diagnostics entries must exist.
5. Pre-gate: §2.23 sequencing is [COINED],
   ratification owed; recording location for
   unit/comparison/denominator/consequence,
   stage value, arm selection, timing vs full87,
   parent chain, owner-d applicability, and
   blocked/failed emission remain OWED. Effort
   is e8 (§2.21 item 2), not reopened. No
   threshold/unit coined; owner e undecided.
6. Null mapping §2.11.6 stands: null d => no
   screen dumping/results; null b with d non-null
   => dumps permitted, no A/B saving, halt
   before_saving shape §2.20 item 5. Completed
   dump = unique sidecar line with dump_file,
   bytes and sha256 verified against file,
   probe_header_sha256/stage/track matching dump
   header, eligible_leaves/leaves matching dump
   contents; duplicates invalid.
7. Repetition identity scopes to scoring
   repetitions within the single results object:
   non-cost result integers and work_counts
   identical, wall/cpu/RSS exempt, saving from
   repetition 1. Asserts/halt/pass are
   single-object fields. Calibration phases
   length 1; no exemption needed.
8. FORMAT correction owed additionally at
   FORMAT.md:761,1067; first-decoded wording at
   324-328,429-431,482 and code codec.cpp:
   9375,9382-9389,9896-9897 govern meanwhile.

### 2.25 Wave-61 excerpt-identity/totals pins (docs-only)

Supersedes §2.24 items 1, 4, 7, 8 where they
conflict; §3/§4 blocker lines and PLAN/ROADMAP
F7 pointers are superseded by item 6. Coined
pins [COINED], ratification owed with §2.23-
§2.24. Screen still cannot run; owner
§2.7b/d/e/h unchanged. No probe run, no ratio
claim; excerpt existence/lengths unmeasured
(text manifests only, wave 61).
1. Excerpt grammar/identity (verified wave 61):
   validation-87 manifested excerpts are exactly
   "<manifest>-excerpts/<file-stem>.wav" plus one
   suffix " 20s at ss30 native rate/bits/channels"
   (79), " full track native rate/bits/channels"
   (4), " full utterance native rate/bits/
   channels" (1); 3 tracks (real-v1/extra/extra2)
   have no excerpt key, and real-v1/extra/
   extra2/extra3/extra4 manifests carry no
   excerpt field on any track. Kind enum
   [COINED]: ss30_20s|full_track|full_utterance
   by suffix. A manifested excerpt whose path
   does not match the pattern for its own
   manifest/file stem is manifest_mismatch
   [COINED]; the pattern must not be extrapolated
   to unspecified tracks (early excerpts also
   live under "excerpts/", e.g.
   tools/reverb_sign_probe.py:89; one unspecified
   track is 32.15 s and cannot yield ss30+20s).
   Derivation for the 3 unspecified validation
   tracks remains OWED (coordinator/owner
   record, not coined here).
2. Header slots [COINED keys, amending §2.18
   item 5 exact keys]: calibration.
   validation_tracks[] gains manifest:S (the
   manifest_files entry containing the track),
   excerpt_path:S|null, excerpt_kind:S|null
   (null iff unspecified; both null or both
   non-null). frozen33 gains excerpts:
   [{excerpt_kind,excerpt_path,file,manifest}]
   parallel to tracks, same order/null rule;
   list_sha256 unchanged (over tracks strings,
   §2.11.6). All 33 frozen-33 tracks are
   extra3/extra4 with no manifested excerpt;
   their derivation is likewise OWED and the
   competitors-JSON "20s excerpts (one 15.2s)"
   string is not a derivation. No dump-header
   change: at dump time the probe asserts the
   file read is the governing header's
   excerpt_path for that track and records its
   sha256 as excerpt_sha256 (§2.11.2).
3. Sequencing (resolves §2.24.1 totals-vs-
   replaced): (i) derive excerpt_path/kind for
   all 87; any null blocks calibration AND
   screen header freeze (screen needs all 87,
   not only calibration 3) -- halt/escalate, no
   header. (ii) Parse all 87 excerpt headers
   (read_wav), compute validation_tracks/
   totals; unparseable/missing anywhere halts/
   escalates before any header freezes, so
   pre-freeze replaced reason unreadable is
   unreachable and must not be emitted;
   replaced pre-freeze is manifest_mismatch
   only (format fields or item-1 pattern),
   totals still computed from the parsed
   headers and disclosed as including replaced
   tracks. (iii) Selection preflight (§2.22.1)
   then freezes the calibration header.
   Post-freeze unreadability: §2.21.1 halt
   stands. Gate header likewise cannot freeze
   with any frozen33 excerpt_path null.
4. Length identity [COINED asserts, unmeasured
   until preflight runs]: ss30_20s =>
   samples_per_channel == 20*sample_rate;
   full_track/full_utterance => samples>0 only
   (manifest duration_s is rounded, no exact
   assert coined). Assert failure halts/
   escalates; the assert is never relaxed
   silently to make a header freeze.
5. Corrections: FORMAT correction owed
   additionally at FORMAT.md:740 (mode-2
   "second stream"; §2.24.8 list otherwise
   stands). §2.24.4 "other diagnostics entries
   must exist" scopes to forced/failure_counts/
   inheritance/stratification only;
   global_alpha/nested/decomposition remain
   A/B-only with no full87 entry. Full87
   populations arm_results delta_bytes/d_bits/
   exact/forced leaf sums equal A+B, pass
   recomputed by §2.11.6 integer rule, never
   summed [COINED]. Repetition-identity
   violation (§2.24.7) or assert failure in
   repetition >=2 is an after_saving halt:
   values present but invalid, §2.11.6 stands,
   never repaired by dropping the repetition
   [COINED]. Sidecar lines for tracks outside
   the stage population are invalid, as are
   duplicates (§2.24.6) [COINED].
6. Blockers: §2.22.7 stands, plus excerpt
   derivation for 3 validation + 33 frozen-33
   tracks (items 1-3), §2.24.5 pre-gate
   recording mechanics (only if owner e records
   pre_gate=true), and coined ratification
   covering §2.23-§2.25. PLAN.md/ROADMAP.md F7
   pointers (still §2.22/wave-59 at bf6effe)
   and §3/§4 blocker lines are stale and
   superseded by this item until corrected.
   Saving, dump size, DP manifestation, excerpt
   lengths remain unmeasured.

### 2.26 Wave-62 corrections/pins (docs-only)

Supersedes §2.25 items 1-6 and §2.24 items 1, 4,
6, 7, 8 and §2.22 item 1 / §2.23 item 1 replaced-
sequencing where they conflict (correcting
§2.25's incomplete supersession list). Coined
pins [COINED], ratification owed §2.23-§2.26.
Screen still cannot run; owner §2.7b/d/e/h open
undecided. No probe run, no ratio claim.
1. Retractions: §2.25.6 PLAN/ROADMAP staleness
   was true at bf6effe, false at b887fa5 (both
   cite wave-61 §2.25) -- retracted; only §3/§4
   blocker lines remain stale, superseded here.
   §2.25.3 "resolves totals-vs-replaced" and
   WAVE61 "thread completed" retracted: sequencing
   is pinned subject to items 2-4 below. §2.25.3
   "parse all 87 excerpt headers (read_wav)"
   retracted: read_wav (core/src/wav.cpp:31) is
   whole-file parse with planar allocation and no
   sample_rate>0 check; read each excerpt whole,
   one at a time, parse, discard before next;
   sample_rate>0 asserted [COINED]. §2.25 pins
   excerpt path/kind/length only; content identity
   is unverified (recorded hash, no expected hash)
   until derivation records one.
2. Frozen-33 kind/gate preflight [COINED]:
   frozen33 excerpt_kind is not assumed in
   {ss30_20s,full_track,full_utterance}: the
   15.2 s Komiku track (670320 frames/44100,
   competitors JSON) fits none as defined; its
   kind/length assert is OWED with its derivation
   and §2.25.4 does not apply to frozen-33 until
   pinned. Gate preflight: parse all 33 excerpts,
   format-vs-manifest, length per pinned kind,
   unreadable/mismatch halts/escalates; no
   replaced[] at gate. excerpt_path/excerpt_kind
   are non-null in every frozen header; null only
   in an unfrozen draft, and a header containing
   null is invalid, not merely unfreezable.
   manifest is the stem (real-v1|extra|...|
   extra10), not the manifest_files path;
   excerpt_path is relative to the corpus root,
   recorded once in the header, never a personal
   absolute path [COINED mechanism].
3. Replaced/screen scope [COINED]: replaced[]
   contains only selection-walk candidates
   (§2.22.1); manifest_mismatch found in the
   all-87 parse outside the walk is recorded in
   validation_tracks derivation only and does not
   enter replaced[] or selection. Length asserts
   (§2.25.4) apply to all 87 pre-calibration.
   Screen header cannot freeze while any
   validation track is manifest_mismatch.
   Dump-assert source: calibration/screen read
   calibration.validation_tracks[] (screen
   calibration = final calibration), gate reads
   frozen33.excerpts[]; excerpt_sha256 is SHA-256
   of the excerpt file bytes read.
4. Totals/diagnostics: for arms 1-3 delta_bytes,
   saved_bytes, d_bits, exact_leaf_delta_bits,
   forced_delta_bytes, forced_d_bits,
   forced_leaf_delta_bits each equal A+B;
   off_bytes/tracks equal A+B; saving_pct and
   pass recomputed (§2.11.6); arm 0 all-zero,
   pass null, saving_pct "0.000000" (§2.18.7)
   [COINED completion of §2.25.5]. global_alpha/
   nested/decomposition entries exist for A and B
   in the full87 results object, none for
   population full87. FORMAT correction owed
   additionally at FORMAT.md:561 ("first stream's",
   kind-5; correct form FORMAT.md:482 "first
   decoded stream's"), in no prior list; §2.25.5
   FORMAT.md:740 stands.
5. Blockers: §2.22.7 + §2.25.6 as corrected
   above; derivation records for 3 validation +
   33 frozen-33 tracks still OWED (not coined);
   layout-discharge independent check scope is
   §2.18 as amended by §2.20-§2.26; §3/§4 blocker
   lines superseded by this item. Owner §2.7b
   (cost cap), §2.7d (calibration budget/
   consequence), §2.7e (pre-gate), §2.7h (FTO/
   effort) open. Saving/dump/DP/excerpt lengths
   unmeasured; no f7f1/F7D1 code at HEAD.

### 2.27 Wave-63 amendment: §2.26 corrections,
null/halt/derivation scope, recording gaps

Docs-only; no code, no screen, no ratio claim.
[COINED] = coordinator pin, not sourced. This
section governs over §2.26 where they conflict;
ratification owed §2.23-§2.27.

1. Retractions/corrections: §2.26.2 null rule
   is overbroad and retracted as written: in
   every non-null calibration object each
   validation_tracks[] excerpt_path/excerpt_kind
   is non-null, and in the non-null gate
   frozen33 object each excerpts[]
   excerpt_path/excerpt_kind is non-null; a null
   in those fields invalidates that header.
   Stage-matrix nulls (calibration null at gate,
   frozen33 null at calibration/screen,
   §2.17.7) and parent/amendment_reason/
   owner_decisions nulls are unaffected; gate
   headers have no validation excerpt fields.
   §2.26.1 "only §3/§4 blocker lines remain
   stale" is retracted: §3 Inputs "manifest
   verification result" also remains stale,
   superseded by §2.23.8; §3/§4 are not
   normative where §2.9-§2.27 amend them.
   §2.26.4 totals/diagnostics apply in a
   non-halt full87 results object only;
   before_saving/after_saving halt shapes
   (§2.20.5: arm_results [], diagnostics all
   []) are unchanged. §2.26.2 kind/length
   asserts for ALL 33 frozen-33 tracks are OWED
   with their derivation (Komiku 15.2 s is the
   demonstrated non-fitting case); no frozen-33
   kind is assumed meanwhile, and the other 32
   are not assumed ss30_20s. §2.26.1 bf6effe
   parenthetical corrected: staleness true in
   substance at bf6effe (PLAN/ROADMAP pointers
   ended wave-58 §2.22, not wave-59); false at
   b887fa5.
2. Recording gaps OWED (not coined here):
   corpus-root key/type or external-unrecorded
   resolver status, excerpt_path grammar, stem
   derivation docs/corpus/<stem>-manifest.json
   -> <stem>, and an in-band draft-vs-frozen
   marker a validator can check (§2.26.2
   "recorded once"/"unfrozen draft" undefined;
   no corpus-root key in §2.18.5/§2.25.2).
   manifest_mismatch status field or derivation
   record schema/location (exact-key validation
   forbids adding one silently), repair path
   (fix + re-parse + amended header or not), and
   the explicit consequence that non-empty
   replaced[] blocks screen freeze until such a
   path exists (§2.26.3). Expected excerpt hash
   slot (e.g. expected_excerpt_sha256 per track
   in the derivation record) and comparison
   point, or an explicit statement that content
   identity is permanently unverified in v1
   (§2.26.1/§2.26.3: recorded hash of bytes read
   detects no change by itself).
3. Gate preflight pins [COINED]: order is
   preflight parse -> header freeze -> dump ->
   score; preflight halt emits no results object
   (cf. §2.22.4/§2.23.3); preflight parse is not
   the frozen-33 touch (touch = scoring computes
   a saving, §2.11.6); format-vs-manifest field
   set is bits/channels/sample_rate (§2.23.1);
   whole-file one-at-a-time read discipline
   (§2.26.1, stated for the 87) applies to the
   33 as well. Dump-assert predicate: excerpt_
   path equality plus bits/channels/sample_rate/
   samples_per_channel equality (validation);
   path equality at gate (format/length already
   preflighted). "Screen calibration = final
   calibration" (§2.26.3) means the screen
   header's calibration object equals the final
   calibration header's calibration object
   exactly, not whole-header equality.
4. Layout discharge: independent check scope is
   §2.18 as amended by §2.20-§2.27 against
   §2.9-§2.26, §3, and code (§2.26.5 dropped
   the comparator surface; restored).
   Derivation records for 3 validation + 33
   frozen-33 tracks still OWED; screen cannot
   run; owner §2.7b/d/e/h open; lengths
   unmeasured; no f7f1/F7D1 code at HEAD.

### 2.28 Wave-64 amendment: §2.27 corrections,
preflight/dump-assert scope, blocker carry-forward

Docs-only; no code, no screen, no ratio claim.
[COINED] = coordinator pin, not sourced. This
section governs over §2.17.7/§2.17.8/§2.20.5/
§2.22.1/§2.22.2/§2.25.2/§2.25.3/§2.25.5/§2.26/§2.27
where they conflict; coined ratification owed
§2.17-§2.28 plus earlier coined pins carried by
§2.21.7/§2.22.7 (range not exhaustive). Layout
NOT discharged.

1. Halt shape corrected: §2.26.4 totals/diagnostics
   apply in a non-halt full87 object only.
   Before_saving shape is §2.20.5 (arm_results [],
   diagnostics all []). After_saving values are
   present but invalid (§2.20.5/§2.25.5); whether
   §2.26.4 equalities are asserted there is OWED.
   §2.27.1 parenthetical is retracted.
2. Null rule scoped [COINED empty-string part]:
   in a FROZEN header (draft-vs-frozen marker OWED
   §2.27.2), in every non-null calibration object
   and the non-null gate frozen33 object (§2.17.7
   stage matrix preserved: calibration null at
   gate, frozen33 null at calibration/screen, gate
   headers have no validation excerpt fields),
   every validation_tracks[]/frozen33.excerpts[]
   excerpt_path/excerpt_kind present is non-null
   and non-empty; null/empty invalidates. Draft representation of unspecified
   excerpts is OWED and must not be emitted as a
   frozen header. excerpt_kind domain for
   frozen-33 remains OWED.
3. Gate excerpt preflight (not the §2.7e pre-gate;
   does not satisfy it) must not start until best
   passing arm is recorded, owner e/h are non-null,
   any recorded pre-gate has passed, and
   derivation/kind/length/expected-hash records
   are frozen [COINED preconditions]. Attempt
   count, halt reason, every repair/re-parse must
   be disclosed in a record OWED [COINED]; repeated
   undisclosed preflight is prohibited [COINED]. Preflight
   cost phase/RSS attribution OWED (§2.7b metric).
4. Dump-assert: gate path-equality alone does not
   establish excerpt identity (no preflight
   bits/channels/rate/samples/hash slot in
   frozen33.excerpts[]; same-path content swap
   undetectable; validation same-format/same-length
   swap likewise). Recording slot, expected-hash
   definition/comparison, path canonical equality
   (string vs canonicalised, symlink/../case/
   Unicode, corpus-root), and dump-assert failure
   consequence are OWED; until pinned gate cannot
   freeze [COINED]. Competitors JSON frozen-33
   info.{frames,rate,bits,channels} + pcm_sha256 is
   a candidate expected-identity source, not coined
   here; pcm_sha256 hashes canonical PCM, not
   excerpt file bytes, so it cannot fill a
   file-bytes expected-hash slot without a decode/
   canonicalisation definition.
5. Recording gaps extended OWED: manifest stem
   domain/lookup (§2.25.2 entry vs §2.26.2 stem,
   neither retracted until pinned);
   excerpts[i].file == tracks[i]; validation/ab
   set equality; duplicate excerpt_path; traversal/
   symlink/absolute-path validator predicate;
   parse and hash over same in-memory bytes; max
   excerpt bytes/allocation bound before whole-file
   read_wav; derivation-record provenance.
   manifest_mismatch: ANY validation mismatch (in
   or outside replaced[]) blocks screen freeze
   (core rule already §2.26.3; new [COINED] part is
   the condition) until repair path incl. dump/
   header invalidation scope exists; calibration dumps
   for a screen that cannot freeze are possible
   sequencing waste, owner-d consequence undecided.
6. Blockers carry forward §2.26.5/§2.22.7/§2.25.6
   as corrected, plus §2.27.2/§2.28 gaps and
   FORMAT corrections owed; §2.27.4 list alone
   overstates readiness. Layout check (NOT
   discharged): independent check OWED, scope
   §2.18 as amended §2.20-§2.28 against
   §2.9-§2.28, §3, code, corpus manifests/
   competitors JSON for excerpt fields; no
   consolidated exact-key schema exists yet.
   §3/§4 amended sentences not enumerated: OWED;
   §2.3 item-9 inline text superseded elsewhere
   (item-9 closed, not an owner decision).
   Derivation 3+33 OWED; screen cannot run; owner
   §2.7b/d/e/h open; excerpt-file verification/
   preflight unmeasured (frozen-33 frames recorded
   in competitors JSON); no f7f1/F7D1 code at
   5f3642e. [COINED restatement] Screen header's
   calibration object equals final calibration
   header's calibration object exactly (canonical
   JSON §2.18.5; §2.22.1/§2.27.3), not whole-header
   equality; which parent-chain amendment is
   "final" (§2.17.7) remains OWED.

### 2.29 Wave-65 amendment: §2.28 corrections,
preflight recordability, identity scope

Docs-only; no code, no screen, no ratio claim.
[COINED] = coordinator pin, not sourced. This
section governs over §2.27.3/§2.28 where they
conflict; coined ratification owed §2.17-§2.29
plus earlier coined pins (range not exhaustive).
Layout NOT discharged. Verified no correction:
validation excerpt arithmetic (79 ss30-20s + 4
full-track + 1 full-utterance + 3 unspecified = 87)
and frozen-33 competitors join (33 entries, 13
extra3 + 20 extra4; frames prove length only, not
ss30 offset) re-derived; no f7f1/F7D1 code at
b6acbd6 (§2.28.6 pin 5f3642e merely stale).

1. Gate preflight (§2.28.3) is unsatisfiable/
   unrecordable as written, not just OWED: it
   requires expected-hash records frozen before
   preflight and disclosure of attempt count/halt
   reason/repairs, but the only exact-key slots are
   frozen33 {count,list_sha256,tracks} plus
   excerpts:[{excerpt_kind,excerpt_path,file,
   manifest}] -- no hash, no attempt record; a
   preflight halt emits no results object and results
   exact keys have no preflight field. A successful
   preflight's attempts are undisclosed by
   construction and a halted one's disclosure has no
   home. Until the expected-hash slot and the
   attempt-disclosure record (location, schema, carry
   into gate header/results or halt escalation) are
   pinned, §2.28.3 preconditions are not executable.
   Also: "any recorded pre-gate has passed" is
   undefined for pre_gate=false vs true-but-mechanics-
   owed, and preconditions omit encoder-pin identity
   although any encoder change after screen voids
   transfer; preflight additionally requires the
   screen encoder pin unchanged and, if pre_gate=true,
   a recorded pass consequence permitting the gate.
2. Null/empty rule (§2.28.2) covers only two of
   the four identity strings: manifest and frozen33
   file/manifest can be "" in a frozen header and
   pass §2.28.2, since file-equality and manifest
   domain are still OWED (§2.28.5). Validation
   excerpt_kind is already enum-bound, so non-empty
   is redundant there and insufficient for frozen-33
   (any non-empty string passes). The preserved stage
   matrix also does not state full87's inherited
   nullability (it reuses the screen header:
   calibration non-null, frozen33 null) or the
   pre-gate header's (stage value/mechanics OWED).
   Extend the non-empty rule [COINED] to manifest/
   file in both objects or mark OWED; add full87
   inheritance and pre-gate nullability to the owed
   list.
3. Competitors candidate source (§2.28.4) omits
   its join key and canonicalisation hazards: the
   JSON is keyed files.<stem>.wav with .info/
   .pcm_sha256 while manifest/tracks[] names are
   .flac; the stem join is verified in §2.8 but not
   named in §2.28.4, and "stem" collides
   (manifest-stem vs file-stem). Candidate identity
   is files[<file-stem>.wav].{info,pcm_sha256} joined
   by file-stem. canonical_pcm_bytes hashes
   interleaved PCM bytes only -- no rate/channels/
   bits in the preimage -- so pcm_sha256 alone does
   not bind rate/channels/bits; info must be compared
   separately. If canonicalisation is via read_wav,
   its behaviours must be pinned or refused: u16
   channels/bits truncated to uint8_t before domain
   checks (257ch->1, 272bits->16 pass), duplicate
   fmt/data chunks last-wins, RIFF size ignored,
   trailing <8 bytes ignored, zero-frame data
   accepted, channel_mask default 0 unless
   extensible, and no sample-rate bound (validate_
   audio requires 1..768000; §2.26.1 asserts only
   >0). Canonicalisation definition must pin/refuse
   these and assert sample_rate<=768000: OWED.
4. Dump-assert predicate (§2.27.3) is not
   superseded by §2.28.4: §2.28.4 shows path
   equality (gate) / path+format+length (validation)
   cannot detect same-format/same-length content
   swap, but only marks failure consequence OWED;
   the §2.27.3 predicate still stands unscoped and
   §2.28's governs-list omits §2.27.3, §2.18.5
   exact keys, and §2.11.6 touch/halt-recovery.
   Those are added to the governs-list here; the
   §2.27.3 predicate is necessary-not-sufficient
   for excerpt identity until an expected-hash
   comparison is pinned.
5. Halt-shape owed list (§2.28.1) is narrower
   than the identities at stake: after_saving
   assertion is marked OWED only for §2.26.4
   population totals; track-level sums, diagnostics
   full87 sums, and pass recomputation in an
   after_saving full87 object are equally undecided.
   The before_saving parenthetical also omits
   completed-dump tracks/off_bytes, cost-phase, and
   work-count zeroing. Extend the OWED assertion
   question to all A+B identities (populations,
   tracks, diagnostics, pass) and restate
   before_saving shape by reference to §2.20.5 as
   amended, not the two-field parenthetical.
6. Recording gaps (§2.28.5) scoped tighter:
   duplicate excerpt_path among the 84 manifested
   validation tracks is already impossible if the
   §2.25.1 pattern is enforced (449 unique manifest
   file values); the risk is only the 3 unspecified
   + 33 frozen-33 derivations and canonicalisation
   aliases. The max-excerpt-bytes bound must be
   enforced by the caller before reading the file,
   since read_wav takes an already-read byte vector
   and then allocates planar channels x frames int32;
   a PCM-derived bound alone does not bound WAV extra
   chunks. The byte bound is a pre-read caller bound
   covering file bytes + planar allocation: OWED.
7. FORMAT correction list omits FORMAT.md:1151
   ("second stream" cross wording at 740, 761, 1151;
   the owed list accumulated 761/1067, 740, 561 --
   1151, mode-3 section, is in none). Add 1151 to
   the owed list. Layout scope (§2.28.6) omits §4
   and incorporated schemas: the same item marks
   §3/§4 sentences OWED, and "§2.18 as amended"
   incorporates §2.11.2 dump/sidecar and §2.11.6
   results top-keys by reference without naming them.
   Extend layout scope to §4 and to §2.11.2/§2.11.6
   as incorporated. Layout NOT discharged; derivation
   3+33 OWED; screen cannot run; owner §2.7b/d/e/h
   open; excerpt-file verification unmeasured.

### 2.30 Wave-66 amendment: §2.29 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.29 and named §2.7a/§2.11.6/§2.18.5/
§2.20.5/§2.22.2/§2.26.2/§2.26.4/§2.27.3/§2.28.
1. FORMAT list false/incomplete: §2.23.8 already owed
   747-751,779-781,809-811,995-998,1150-1154,
   1405-1406 (1151 was not in none); later lists omit
   747,780-781,809-810,995-998,1405,1282. One owed
   set: 561,740,747,761,780-781,809-810,995-998,
   1067,1151-1152,1282,1405 (check 779/997 starts),
   all to first/second-decoded wording.
2. "Unsatisfiable" overstates: unrecordable in current
   header/results exact keys only; derivation/attempt
   record location+schema OWED (§2.27.2/§2.28.3)
   before executable, not permanent by construction.
3. Encoder pin: field set (commit only vs binary
   SHA/build flags/compiler/spec commit), comparison
   source (screen/best-arm record) and timing vs
   gate-header freeze OWED; wording per §2.7a
   (encoder-affecting change invalidates, docs-only
   does not), not any-change-voids-transfer.
4. Identity strings: four per object (file, manifest,
   excerpt_path, excerpt_kind) in validation and
   frozen; uncovered slots are file+manifest in both
   (4, incl. validation file). Manifest "" conflicts
   §2.26.2 stem domain vs §2.28.5 neither-retracted;
   state conflict, do not merely mark OWED.
5. Competitors provenance: manifest names not
   universally .flac (14 .wav; frozen-33 all .flac).
   pcm_sha256 is SHA-256 of raw WAV data-chunk body
   (tools/benchmark.py), not canonical_pcm_bytes
   (read_wav); equivalence only single-data/
   frame-aligned 16/24-bit, fails 8-bit unsigned.
   info has no channel_mask: mask pin/refuse OWED;
   pin frames/rate <-> samples_per_channel/
   sample_rate mapping.
6. read_wav hazards extended: data-before-fmt,
   duplicate fmt after data reinterprets, byte_rate/
   block_align ignored, extensible GUID tail ignored,
   unknown chunks/trailing garbage ignored, missing
   pad at EOF accepted. canonical_pcm_bytes already
   validate_audio, so rate assert OWED only on
   non-canonical paths.
7. Governs-list completed above; dump-assert path
   equality is compliance-necessary only if string
   equality pinned (aliases/symlink/./case can fail
   for same file; canonical equality OWED §2.28.4),
   not necessary-not-sufficient for identity.
8. Halt identities scoped: full87 track is A or B,
   identity vs screen/population recomputation, not
   A+B sum; diagnostics full87 sums only forced/
   failure/inheritance/stratification (global_alpha/
   nested/decomposition A/B-only §2.26.4).
   before_saving amendments (§2.22.3/4,§2.24.6,
   §2.28.1) enumerated, not "as amended".
9. Duplicate proof: 449 unique file stems (per-
   manifest stem uniqueness), not file values alone,
   proves excerpt-path uniqueness. Byte bound: pre-
   read stat does not bound bytes read (growth/
   special files); bounded read <=bound+1 and peak
   formula incl. file+planar+canonical copy+overhead
   OWED.
10. Layout scope §2.18 as amended §2.20-§2.30 vs
    §2.9-§2.30, §3, §4, code, manifests, competitors
    JSON+hash provenance. §3/§4 stale lines owed
    enumeration: probe-header manifest-verification
    superseded/omits fields; "touched once" vs
    preflight parse of 33; blocker/next-step lists
    omit derivation 3+33/layout/preflight/coined;
    dump size vs 637MB conflates raw int32 bound
    with dump-file size.
Layout NOT discharged; derivation 3+33 OWED; owner
§2.7b/d/e/h open; excerpt verification unmeasured.

### 2.31 Wave-67 amendment: §2.30 corrections

Docs-only; screen cannot run, no ratio claim.
[COINED] = coordinator pin, not sourced; coined
ratification owed §2.17-§2.31 plus earlier pins
(range not exhaustive). Governs over §2.30,
WAVE66 F7/F1 summary, and §2.10.6/§2.11.2/
§2.11.6/§2.15.6/§2.18.5/§2.21.4/§2.23.3-4/
§2.23.8/§2.24.4/§2.24.8/§2.25.2/§2.25.5/
§2.26.1-2/§2.27.2-4/§2.28/§2.29, §3, §4 where
they conflict. Verified no correction: 449
manifest file stems globally unique (grep/sort);
435 .flac + 14 .wav file values; no f7f1/F7D1
code in core/cli/tests at 4a8df42.
1. FORMAT owed set: add 779 (phrase starts
   779-780; 997 already in 995-998); only 1282
   was new in §2.30.1, other lines narrow
   §2.23.8 ranges (748-751/811/1150/1153-1154/
   1406 dropped, retained/unknown semantics
   there still governed by corrected partner
   wording). WAVE66 "added" list corrected.
   Per-line form OWED (stream-0 vs second-stream
   vs pseudocode comment); literal identity at
   FORMAT 255-256/320-329/431 correctly excluded.
2. Preflight: pre_gate=false vs true-but-owed
   meaning and recorded pass consequence remain
   OWED with expected-hash/attempt records
   (§2.27.2/§2.28.3); adding slots amends
   exact-key schemas (layout).
3. Encoder pin fields already pinned
   (§2.10.6/§2.15.6/§2.18.5/§2.11.2); OWED only
   gate comparison subset/source (results carry
   commit only, §2.11.6) and timing. Docs-only
   spec_commit change is not encoder change.
4. Identity slots: frozen five (tracks[] file
   duplicated in excerpts[].file, equality
   OWED); §2.18.5 "S fields non-empty" scope
   vs §2.28.2 OWED; manifest conflict is
   §2.25.2 entry vs §2.26.2 stem, neither
   retracted; frozen excerpt_kind domain OWED.
5. Competitors: equivalence holds 16/24/32-bit
   single/last-data frame-aligned, fails 8-bit;
   benchmark.py duplicate fmt/data last-wins,
   truncated body short; JSON method line
   "canonical PCM" conflicts data-chunk hash
   provenance. Mask pin/refuse + frames/rate
   mapping OWED (§2.30.5 stands otherwise).
6. read_wav: add stale channel_mask (extensible
   then plain fmt overwrites channels/rate/bits,
   not mask), overrun-throws/trailing-<8-bytes
   qualification; validate_audio does not check
   channel_mask; pre-canonical header fields
   rate-unvalidated.
7. Halt: population tracks/off_bytes IS A+B
   completed sum (§2.21.4); track entries A-or-B.
   After_saving assertion of §2.26.4 equalities
   still OWED (§2.28.1). Before_saving amendments
   add §2.21.4/§2.23.3.
8. Duplicate proof scopes to pattern-conforming
   manifested excerpts, string equality; 3+33
   derivations/aliases unproven. Peak formula
   incl. hash/Off/dump allocations and bound+1
   actually read OWED.
9. Layout scope restores §2.11.2/§2.11.6
   incorporated schemas, §1/§2.1-§2.8, §2.19,
   WAVE audits, PLAN/ROADMAP pointers; 637MB
   is 87-track raw bound (§2.5 item 18), 3-track
   attachment (§1/§3) stale.
Layout NOT discharged; derivation 3+33 OWED;
owner §2.7b/d/e/h open; excerpt verification
unmeasured; screen cannot run.

### 2.32 Wave-68 amendment: §2.31 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.31 where they conflict. Owner
§2.7b/d/e/h open; layout NOT discharged.
1. Competitors pcm_sha256 provenance OWED, not
   proven: receipt schema (files.<stem>.wav.info,
   flitz5/flac8) is not benchmark.py output schema
   (results[], flitzsound-6/flac-8); no receipt
   generator in tree; JSON/BENCHMARKS say canonical
   PCM. Equivalence 16/24/32-bit holds only if
   data-chunk provenance established; not an
   expected-identity source until then.
2. benchmark.py hazards add: last fmt/data paired
   independently (info may describe other chunk),
   truncated fmt <16B throws struct.error unlike
   truncated data, RIFF size ignored.
3. Gate-header equality OWED wider than encoder
   pin: all non-stage fields (probe_source/binary,
   compiler/build_flags/target_arch, arm_table,
   manifest_*, ab, cost, encode_options,
   owner_decisions); arm_table is exact bytes at
   spec_commit, so spec_commit change can change
   arm definition -- not innocuous.
4. 637MB is inherited approx raw scale, neither
   verified bound nor dump bound: 159M ch-samples
   underived, heterogeneous 87-track population,
   MB/MiB unpinned; dump i64 arrays can exceed it
   several-fold. Derivation/recompute from
   validation_totals OWED; dump bound separate.
5. Identity: S-non-empty sentence predates §2.25.2
   slots, cannot cover them unamended -- explicit
   slot list OWED. Manifest conflict definite for
   validation manifest; frozen excerpts[].manifest
   domain separately OWED.
6. Halt population scoped: full87 before_saving
   completed dumps only vs full87 full A+B;
   calibration/gate not A+B. Before_saving
   amendment enumeration add §2.20.5/§2.23.6/
   §2.25.5.
7. Owner schema pre-decides options: ceiling
   delete unrecordable (ceiling_referent non-empty),
   zero budget/ram semantics absent, no cost-pass/
   kill or proceed/stop consequence slots, fto_stage
   domain undefined; cross-header owner equality and
   change-after-read prohibition OWED.
8. Preflight narrowed: pre_gate=false mostly pinned
   (population/threshold null = none option); OWED
   true-case pass consequence, false proceed wording,
   and timing after final best incl. full87 branch.
9. read_wav add: valid_bits/cbSize/plain-fmt extra
   ignored, channel_mask popcount unchecked;
   write_wav drops mask, u32 length truncation --
   pin or forbid write/read canonicalisation;
   rate-0 breaks seconds totals unless >0 assert
   precedes totals.
10. Layout scope is explicit union (incl. code/
    manifests/competitors JSON, E2/D5, FORMAT owed,
    BENCHMARKS/COMPETITORS, benchmark/corpus_splits);
    FORMAT 1153-1154 is refusal scope, not retained/
    unknown semantics. Duplicate proof narrowed:
    449 stems ASCII unique under lower/NFC; prefix
    still depends on unresolved manifest slot.

### 2.33 Wave-69 amendment: §2.32 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.32 and §2.7b/d/e/h/§2.17.7-8/
§2.18.5/§2.20.2/§2.20.5/§2.25.2/§2.26.1-2/
§2.28.3 where they conflict. Owner §2.7b/d/e/h
open; layout NOT discharged; derivation 3+33,
expected-hash/attempt records OWED. Verified no
correction: 449 stems ASCII, unique lower/NFC;
342 manifested excerpt paths unique, pattern-
conforming; no receipt generator, no f7f1/F7D1
code in core/cli/tests/tools at f50aa47.
1. Competitors: data-chunk provenance alone does
   not give equivalence -- also bits in {16,24,32},
   frame-aligned data (read_wav throws, benchmark
   hashes short), fmt bits describing that data.
   info.{frames,rate,bits,channels} remains a
   candidate format-identity source; only
   pcm_sha256 provenance is owed. COMPETITORS.md
   also says canonical PCM. benchmark.py add:
   fmt audio-format tag discarded (float/
   extensible hashed as PCM); docstring PCM-size
   formula contradicts pcm_bytes=len(pcm).
2. Gate-header equality is a partition, not all
   non-stage fields: stage-varying by design --
   stage, effort/encode_options.effort 6->8,
   calibration object->null, frozen33 null->
   object, parent hash, owner e/h null->filled.
   ab equality already pinned (same lists/hash).
   OWED partition for the rest (probe/encoder
   binary+commit, compiler/build_flags/
   target_arch, derivation_python_version,
   manifest_*, cost, arm_table, spec_commit,
   amendment_reason); arm_table string equality
   is checkable directly, spec_commit equality
   neither necessary nor sufficient.
3. 637MB derivation is not neutral: manifested 84
   approx 153.5M ch-samples (79 ss30 = 151.35M
   exact + 5 full approx 2.14M); inherited 159M
   matches the 3 unspecified as ~20s crops
   (approx 159.6M), not full tracks (approx
   205.9M, raw int32 approx 824MB). Derivation
   choice swings the scale +29%; recompute from
   validation_totals after derivation OWED.
   159M x 4B = 636MB = 606.5MiB (decimal MB).
4. Identity slot list OWED wider than §2.25.2:
   ab/calibration file+performer, dump track,
   results name/population S scope vs §2.18.5
   sentence (owner_decisions paragraph). Manifest
   entry-vs-stem conflict scope (validation only
   vs both objects) is itself OWED; §2.26.2 stem
   sentence sits in gate-preflight text.
5. Halt: full87 before_saving normally has
   A_completed+B_completed = 87 (screen dumps
   reused); OWED precondition -- no full87 object
   on incomplete screen dumps. Before_saving
   enumeration still omits §2.18.7/§2.22.5/
   §2.26.4/§2.27.1/§2.29.5; §2.23.6/§2.25.5 are
   completed-dump/after_saving rules. After_saving
   assertion of A+B identities remains OWED.
6. Owner schema narrowed: fto_stage coined domain
   {probe,integration,release} exists, semantics/
   ratification owed. b/d consequence S slots
   exist; missing is structured enforceable
   values (cost pass/kill, proceed/stop), and
   ceiling-delete semantics ("none" is recordable
   as non-empty S). Cross-header owner equality
   must exempt e/h null->filled; change-after-read
   partly pinned (§2.7b post-hoc, decisions
   before any A/B saving) -- remainder OWED.
   Zero budget/ram semantics still absent.
7. Pre-gate is not gate excerpt preflight.
   pre_gate=true owed list is wider than pass
   consequence/timing: unit/comparison/
   denominator, arm selection, stage/header/
   results, parent chain, owner-d applicability,
   blocked/failed emission. pre_gate=false =
   none option stands; proceed wording OWED.
8. read/write_wav add: write_wav no validate_audio
   (out-of-range samples truncated), RIFF-size/
   byte_rate u32 + block_align u16 overflow;
   read_wav accepts rate>768000 (validate_audio
   rejects) and zero-frame data. Rate>0 already
   coined §2.26.1; ordering before seconds totals
   OWED. Pin/forbid write/read canonicalisation
   stands (§2.32.9).
9. Layout: FORMAT 1153-1154 is retained/unknown
   semantics, not refusal scope (acceptance at
   1157-1158); §2.31.1 stands. Duplicate-path
   uniqueness is prefix-independent (stems have
   no slash/dot, unique); manifest slot affects
   path value/identity, not uniqueness. Union
   add PLAN/ROADMAP/WAVE audits, §1-§4 stale
   enumeration; ROADMAP F7 list skips §2.31
   (fixed wave-69 sweep). Coined ratification
   owed §2.17-§2.33.
Layout NOT discharged; derivation 3+33 OWED;
owner §2.7b/d/e/h open; excerpt verification
unmeasured; screen cannot run.

### 2.34 Wave-70 amendment: §2.33 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.33 and §2.7a/b/d/e/h/§2.10.6/
§2.11.6/§2.16.9/§2.17.7-8/§2.18.5/§2.20.2/
§2.20.5/§2.21-§2.24/§2.25.2/§2.26.1-2/§2.28.3/
§2.29-§2.31/§3/§4 where they conflict. Owner
§2.7b/d/e/h open; layout NOT discharged;
derivation 3+33, expected-hash/attempt records
OWED. Verified no correction: 449 stems ASCII
unique lower/NFC; 342 all-manifest manifested
excerpt paths unique (not validation-84 scope);
no f7f1/F7D1 code in core/cli/tests/tools at
f939b6b (wave69 docs-only, so §2.33 f50aa47
code claim still holds); no receipt generator
found (search-bounded, not proven absence).
1. Owner timing: §2.10.6 decisions before any
   A/B saving conflicts e/h null->filled after
   screen (§2.33.2/6) and b/d calibration-null
   (§2.17.8); reconcile per decision, blanket
   exemption wrong. Footer blockers also §2.7a
   pin, §2.7c remainder, D7+D4/D5, probe impl.
2. Competitors (§2.33.1): not only pcm_sha256
   owed -- receipt info.frames absent from
   benchmark.py output, rate vs sample_rate
   naming differs; whole receipt provenance
   OWED. Equivalence also format tag PCM/
   extensible-PCM, channels 1..8 without
   u16->u8 truncation (wav.cpp:48,67), valid-
   bits, rate 1..768000 (codec.cpp:10629-30).
   Docstring/formula divergence is conditional
   on inconsistent/truncated header only.
3. Gate partition (§2.33.2): add owner b/d
   equality/change rules; e/h filled at screen
   must then not change (value-conditional).
   amendment_reason is stage-varying, not an
   equality candidate; cost rss_scope per-stage,
   repetitions may differ; manifest_files
   exact-pinned, encode_options fixed except
   effort, screen calibration equality already
   pinned. Arm-table equality not sufficient:
   arm definition includes §2.7c/f text outside
   markers.
4. 637MB (§2.33.3): totals recomputed ss30
   151.35M, manifested approx 153.49M, +20s
   unspecified approx 159.57M, +full approx
   205.91M x4B approx 823.6MB (+29.0% vs
   159.6M). But "151.35M exact" assumes manifest
   rate/channels = unverified excerpt headers;
   full uses rounded duration_s; one unspecified
   track (32.15s mono 16kHz) cannot yield
   ss30+20s. Headline 637MB implies 159.25M,
   not 159M x4 = 636MB. Recompute from
   validation_totals after derivation OWED.
5. Identity (§2.33.4): performer already
   non-empty/normalised, ab/calibration rule
   strings exact-pinned (redundant). Omitted S
   slots: replaced file/performer/reason,
   validation_tracks file, sidecar track/
   dump_file/stage, diagnostics population/
   dimension/value, cost phase, asserts
   failures, halt reason, header stage/compiler/
   cache_state/hardware. Slot-by-slot OWED.
6. Halt (§2.33.5): "no full87 object on
   incomplete dumps" would forbid the
   before_saving halt object itself; scope to
   non-halt scoring/rerun, re-dump/invalidation
   exceptions. §2.26.4/§2.27.1 non-halt-total,
   §2.22.5/§2.29.5 trigger/owed -- not
   before_saving shape. §2.23.6 owner-null
   no-results, §2.25.5 full87 sums/sidecar
   population also omitted. After_saving A+B
   assertion OWED stands.
7. Owner schema (§2.33.6): fto_stage domain
   (§2.16.9) not carried into §2.18.5 schema
   (any non-empty S). Ceiling "none" does not
   record deletion: budget_bytes/ram still
   required I>=0. b report-only and e/h have
   no consequence slot. Cross-header equality
   value-conditional; zero budget/ram semantics
   absent stands.
8. Pre-gate (§2.33.7): owed also recording
   location, explicit fail consequence, owner
   threshold/population values, e-null vs
   pre_gate=false timing. Effort conflict: e8
   pinned vs effort owed -- reconcile.
9. read/write_wav (§2.33.8): block_align u16
   overflow impossible (uint8 channels/bits,
   max 7905 < 65536) -- retracted. Add planar/
   channel mismatch OOB (wav.cpp:112-114),
   invalid bits/channels truncation. Rate>0
   is excerpt-parse scope; <=768000 ordering
   also OWED. Zero-frame conflicts samples_
   per_channel>0. Pin/forbid canonicalisation
   stands.
10. Layout (§2.33.9): FORMAT retained :1152,
    unknown :1153, cross-absent :1154;
    acceptance :1157-58 is submode, not cross.
    PLAN also skipped §2.31 pre-wave69, not
    ROADMAP only; ROADMAP latest-audit WAVE68
    stale (fixed wave-70 sweep). Coined
    ratification not §2.17-§2.33 only (earlier
    pins carried, range not exhaustive).
    Duplicate proof scopes manifested paths;
    derived 3+33 paths could still collide.
Layout NOT discharged; derivation 3+33 OWED;
owner §2.7b/d/e/h open; excerpt verification
unmeasured; screen cannot run.

## 3. Screen protocol (reconciled)

### Inputs
- Validation-87 crops (§2.5 item 17) and per-leaf stream
  dumps (item 18) from the pinned baseline (§2.7a);
  probe header records pin, effort, A/B track lists and
  hash, and manifest verification result, frozen pre-dump
  [W19:64-66; W22:115-116].
- No held-out-33 data at screen stage, in any form.
  Frozen-33 is touched once, at the e8 gate, by the best
  passing arm only (§2.6 item 22).

### 2.35 Wave-71 amendment: §2.34 corrections

Docs-only; screen cannot run, no ratio claim.
Governs additionally over §2.7c/g, §2.25.5,
§2.26.4, §2.27.1, §2.32, §3, §4 where conflict.
Verified no correction: §2.34.10 FORMAT refs,
§2.34.4 arithmetic, §2.34.9 block_align
retraction, no f7f1/F7D1 code.
1. Blockers everywhere (§2.34 header, §3 Arms,
   §4): §2.7a pin, §2.7c remainder, owner
   §2.7b/d/e/h, D7+D4/D5, probe implementation,
   derivation 3+33. §3 "approx. 637 MB"
   superseded by §2.34.4 recomputation pending
   validation_totals.
2. Receipt (§2.34.2): info.frames absent as a
   field but derivable iff pcm_bytes frame-
   aligned under verified channels/bits;
   equivalence also requires no truncated/
   duplicate fmt/data chunks (benchmark.py
   :34-42 hashes silently), valid-bits =
   container bits or explicit left-justification
   rule, bits truncation check wav.cpp:50
   alongside channels :48.
3. read/write_wav (§2.34.9): add unequal
   channel lengths OOB (frames() is planar[0]
   only, codec.hpp:26); write_wav bits not in
   {8,16,24,32} silently truncates/empties
   (wav.cpp:96,115-121); data_len (:97) and
   byte_rate (:107) u32 wrap stand -- only
   block_align overflow is retracted.

### 2.36 Wave-72 amendment: §2.35 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.35 and §2.34 where they
conflict, in addition to §2.35's governs-list.
Verified no correction: §2.34.10 FORMAT refs,
§2.34.4 arithmetic, block_align retraction,
no f7f1/F7D1 code; owner §2.7b/d/e/h open,
§2.7a pin absent, D7+D4/D5 ahead in queue,
probe/derivation 3+33 owed.
1. Placement (§2.35): §2.35 (and this §2.36)
   sits inside §3 Inputs, out of sequence; it
   is an amendment, not an Inputs item.
   Relocation before §3 owed with layout
   discharge.
2. Blockers (§2.35.1): delete §2.7c remainder
   -- closed by §2.9.1 pin (diagonal basis,
   MAD/sigma, init, fixed-10 all pinned);
   §4/PLAN remaining lists agree. Add layout
   NOT discharged, excerpt verification
   unmeasured, expected-hash/attempt records
   OWED. Full set: §2.7a pin, owner
   §2.7b/d/e/h, D7+D4/D5, probe implementation,
   derivation 3+33, layout, excerpt
   verification, expected-hash/attempt records.
3. Receipt (§2.35.2): truncated data and
   duplicate fmt/data hash silently (last
   wins, benchmark.py:34-42); truncated fmt
   raises at unpack (:39), not silent.
   Trailing partial chunk header and RIFF
   size field ignored. Frames derivable only
   with channels >0, bits in {8,16,24,32},
   pcm_bytes frame-aligned. Valid-bits rule
   scopes to WAVE_FORMAT_EXTENSIBLE only
   (read_wav ignores valid-bits/cbSize,
   wav.cpp:51-55); justification direction
   is a pin choice, unverified in-repo.
4. write_wav (§2.35.3): bits not in
   {8,16,24,32} truncates/empties only for
   bits <40 (33-39 writes 4 bytes); bits >=40
   is shift UB (raw >> 32, wav.cpp:118-120),
   not silent truncation. RIFF size 36+data_len
   (:100) also u32-wraps. Unequal-length OOB
   scopes to planar[0] longest or
   planar.size() < channels; extra channels
   ignored, channels=0 silently empties.
5. Pointers: PLAN/ROADMAP F7 enumeration
   still ended §2.34 (independent check
   §2.20-§2.34); advanced to §2.36 wave-72.
Layout NOT discharged; derivation 3+33 OWED;
owner §2.7b/d/e/h open; excerpt verification
unmeasured; screen cannot run.

### 2.37 Wave-73 amendment: §2.36 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.36/§2.35/§2.22.7/§2.25.6/§2.26.5/
§3/§4 where they conflict, in addition to prior
governs-lists. Verified no correction: §2.7c
deletion, FORMAT refs, block_align retraction,
no f7f1/F7D1 code, bits>=40 shift UB, RIFF wrap.
1. Placement (§2.36.1): §2.35/§2.36 sit inside
   §3 after the Inputs subsection (sibling
   headings), out of sequence. Relocation before
   §3 is a document-layout debt only; it neither
   discharges nor is discharged by the §2.12.3
   layout freeze / independent check.
2. Blockers (§2.36.2): "Full set" retracted.
   Screen blockers are §2.22.7 as carried by
   §2.25.6/§2.26.5 (§2.7a pin; §2.13.2
   verification; D7+D4/D5; layout discharge via
   independent check; A/B+calibration derivation;
   calibration execution; probe implementation;
   owner §2.7b/d/e/h incl. coined ratification;
   pre-gate mechanics iff pre_gate=true), plus
   derivation 3+33, excerpt verification, and §3
   sequencing (held-out runner, inheritance
   verdict, AI gate, dump calibration).
   Expected-hash/attempt records block the gate
   preflight (§2.28.3-4), stage-scoped. §2.36
   footer is a subset, not the blocker list.
3. Receipt (§2.36.3): truncated fmt raises at
   benchmark.py:39 only if fewer than 16 body
   bytes are present; truncation beyond 16 bytes
   (incl. extensible tail) is silent. Duplicate-
   chunk last-wins requires the later chunk
   header fully present; a trailing partial
   duplicate header is ignored, earlier stands.
4. Receipt frames (§2.36.3): equivalence with
   read_wav additionally requires format tag
   PCM/extensible-PCM, channels 1..8 with no
   u16->u8 truncation (wav.cpp:48,67), bits in
   {8,16,24,32} with no truncation (wav.cpp:50,
   68-70), pcm_bytes frame-aligned; channels>0
   alone is insufficient.
5. Valid-bits (§2.36.3): read_wav ignores valid-
   bits, cbSize, GUID tail, plain-fmt extra bytes
   (absence across wav.cpp:31-93; :51-55 reads
   mask/sub-format only), sign-extends from
   container bits (:86-87). Any valid-bits rule
   must also pin valid-bits <= container bits.
6. write_wav OOB (§2.36.4): OOB iff frames()>0
   and some accessed channel c<channels has
   c>=planar.size() or planar[c].size()<
   planar[0].size() (codec.hpp:26, wav.cpp:
   112-114). Empty planar / empty planar[0]
   empties silently at any channels; extra
   channels beyond channels are ignored.
7. write_wav (§2.36.4): bits 33-39 emits a
   header read_wav rejects (wav.cpp:68-70,109);
   u32 truncation of data_len (:97)/RIFF size
   (:100) makes header disagree with unbounded
   payload actually written (:112-122);
   channels=0 emits a 44-byte header
   (channels=0), rejected by read_wav (:67),
   not an empty file.
8. Pointers (§2.36.5): PLAN/ROADMAP enumeration
   advanced to §2.37 wave-73; independent check
   of §2.18 as amended by §2.20-§2.37 remains
   OWED and layout is NOT discharged.
Layout NOT discharged; derivation 3+33 OWED;
owner §2.7b/d/e/h open; excerpt verification
unmeasured; screen cannot run.

### 2.38 Wave-74 amendment: §2.37 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.37/§2.36/§2.22.7/§2.25.6/§2.26.5/
§2.28.6/§3/§4 where they conflict, in addition to
prior governs-lists (now incl. §2.27-§2.37).
Verified no correction: §2.7c deletion, FORMAT
refs, block_align retraction; "no f7f1/F7D1 code"
means no hits outside docs/manifest hashes at
7de9f0e. Owner §2.7a/b/d/e/h, layout, derivation
3+33 OPEN; nothing below decides them.
1. Placement (§2.37.1): §2.35/§2.36/§2.37 (and
   this §2.38) sit inside §3 after the Inputs
   subsection (sibling headings), out of sequence;
   WAVE73 "after Inputs (not inside)" meant not
   inside Inputs, still inside §3. Relocation
   before §3 remains OWED document-layout debt
   [COINED separation, ratification owed; layout
   OPEN]: relocation alone neither discharges
   §2.12.3 nor substitutes for the independent
   check, whose scope must be restated after any
   relocation. Amendments accreting inside §3
   compound the debt; timing OWED.
2. Blockers (§2.37.2): "full set" retracted, and
   §2.37.2's list is likewise non-exhaustive --
   its "are" repeats the §2.36.2 error. Screen
   blockers include §2.22.7 as carried by
   §2.25.6/§2.26.5/§2.28.6 (§2.7a pin; §2.13.2
   verification + any fix/re-verification, not
   verification only; D7+D4/D5; layout discharge
   via independent check; A/B+calibration
   derivation; calibration execution; probe
   implementation; owner §2.7b/d/e/h incl. coined
   ratification §2.17-§2.38 plus earlier pins,
   range not exhaustive; pre-gate mechanics iff
   pre_gate=true; §2.27.2/§2.28 gaps; FORMAT
   corrections owed; §2.29-§2.34 owed gaps),
   plus excerpt derivation/verification stage-
   scoped (3 calibration/screen, 33 gate -- not
   "derivation 3+33" as one screen blocker), and
   §3 queue predecessors (held-out runner,
   inheritance verdict, AI gate, D7+D4, D5
   verdict, dump calibration) distinguished from
   screen blockers; calibration execution vs
   dump calibration not double-counted. No
   consolidated exhaustive blocker table exists;
   producing one by stage (calibration/screen/
   full87/gate/integration) is OWED.
   Expected-hash/attempt records block gate
   preflight (§2.28.3) and gate freeze (§2.28.4);
   the validation expected-hash/identity slot
   (§2.26.1/§2.28.4) and exact-key schema
   amendments (§2.29.1/§2.31.2, layout) remain
   OWED, not discharged by gate stage-scoping.
   Owner e/h timing (§2.34.1) OPEN, undecided.
3. Receipt (§2.37.3): truncated fmt raises at
   benchmark.py:39 iff the sliced body
   data[pos+8:pos+8+length] has <16 bytes
   (declared length <16 raises even if file bytes
   follow; "present" = in sliced body);
   truncation beyond 16 sliced bytes (incl.
   extensible tail, format tag discarded :45) is
   silent. Duplicate data last-wins on a fully-
   present later header, overwriting with a
   possibly truncated/empty body (:40-41);
   duplicate fmt last-wins only if its sliced
   body is >=16 bytes, else raises. Trailing
   partial duplicate header ignored, earlier
   chunk stands, provided fmt+data already found
   (:43-44). Header presence necessary, not
   sufficient.
4. Receipt frames (§2.37.4): listed conditions
   are necessary, not sufficient, for benchmark
   <->read_wav frames equivalence. Also required:
   >=44 bytes/RIFF/WAVE (wav.cpp:32-34), no chunk
   overrun (:43-44 vs benchmark.py:37 truncating
   bodies to file), fmt chunk_len>=16 (:46),
   extensible >=40 (:52), fmt+data present (:66),
   same last fmt/data chunk selected, pcm_bytes
   == data_len (same chunk, untruncated) and
   frame-aligned (:73). A frame-aligned truncated
   data chunk satisfies §2.37.4 as written yet
   gives different frames. Equivalence not
   established until all pinned/checked in
   derivation (OPEN).
5. Valid-bits (§2.37.5): WAVE_FORMAT_EXTENSIBLE
   only (plain fmt has no valid-bits field);
   read_wav ignores valid-bits, cbSize, GUID tail
   (wav.cpp:51-55 mask/sub-format only; absence
   :31-93) and plain-fmt extra bytes; >8-bit
   samples sign-extend from container bits
   (:86-87), 8-bit is unsigned (:80-81) --
   §2.37.5 sign-extension claim false for 8-bit.
   Any valid-bits rule [COINED, ratification
   owed, derivation/layout OPEN] must pin range
   (incl. <= container bits and >0/=0 semantics),
   justification, padding bits, cbSize, GUID
   tail, mask popcount; none decided here.
6. write_wav empty (§2.37.6): OOB iff condition
   exact, but empty planar / empty planar[0]
   emits a 44-byte header with zero payload at
   any channels (wav.cpp:99-111), not an empty
   file / "empties silently" (contradicted
   §2.37.7); channels=0 likewise 44 bytes and
   ignores planar[0] length (:97,112-113); extra
   channels beyond `channels` ignored in payload.
7. write_wav header (§2.37.7): bits 33-39 header
   rejection (:68-70,109) and channels=0 44-byte
   header/rejection (:67) hold conditional on
   write completing without OOB/UB and read
   reaching :66-70. Header/payload disagreement
   from u32 truncation of data_len (:97), RIFF
   size (:100), data chunk size (:111) or
   byte_rate (:107, omitted wave73) occurs only
   above respective u32 thresholds; small files
   agree -- unconditional "makes header disagree"
   retracted. Payload is frames*channels*
   (bits/8) bytes (:112-122), not "unbounded",
   zero for bits<8 (:96). bits>=40 shift UB
   (:118-120) requires an accessed sample
   (frames>0 and channels>0); §2.37 header
   unconditional form retracted likewise.
8. Pointers (§2.37.8): PLAN/ROADMAP enumeration
   advanced to §2.38 wave-74; independent check
   OWED, scope §2.18 as amended by §2.20-§2.38
   against §2.9-§2.38, §3, §4, code, corpus
   manifests/competitors JSON, incl. incorporated
   §2.11.2/§2.11.6 schemas (§2.28.6/§2.29.7) --
   shorthand dropped comparators wave73, and
   §2.35-§2.38 inside §3 makes "amended by" vs
   comparator §3 circular until relocation.
   Layout NOT discharged.
Layout NOT discharged; derivation 3+33 OWED;
owner §2.7b/d/e/h open; excerpt verification
unmeasured; screen cannot run.

### 2.39 Wave-75 amendment: §2.38 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.38/§2.37/§2.25.3/§2.34.1/§3/§4
where they conflict, in addition to prior
governs-lists. Verified no correction: §2.38.3
sliced-body/duplicate mechanics, §2.38.6 OOB
iff and 44-byte header, no f7f1/F7D1 code in
core/cli/tests/tools/apps at 4c86f7c (docs-only
since 7de9f0e). Owner §2.7a/b/d/e/h, layout,
derivation OPEN; nothing below decides them;
no new pin is coined here, so coined
ratification remains owed §2.17-§2.38 plus
earlier pins, range not exhaustive.
1. Pointers/comparators (§2.38.8): PLAN/ROADMAP
   carried dropped-comparator shorthand
   ("§2.18 as amended by §2.20-§2.38 owed"), as
   did WAVE74_AUDIT ("full comparators
   §2.20-§2.38"); that range is the amended-by
   range, not the comparators. Full scope
   stands as §2.38.8: against §2.9-§2.39, §3,
   §4, code, corpus manifests/competitors JSON,
   incl. §2.11.2/§2.11.6 schemas. PLAN/ROADMAP
   shorthand fixed wave75. This §2.39 also
   sits inside §3; relocation before §3 and its
   timing remain OWED, and scope must be
   restated after any relocation.
2. Blockers (§2.38.2): excerpt scope corrected
   -- derivation of the 3 unspecified validation
   tracks plus derivation/parse of all 87
   excerpts block calibration AND screen header
   freeze (§2.25.3), not "3 calibration/screen";
   33 derivation blocks gate. D7+D4/D5 are both
   queue predecessors and screen blockers, not
   distinguished; held-out runner, inheritance
   verdict, AI gate are queue-only. Owed gaps
   extend to §2.35-§2.39 (relocation, indepen-
   dent check, valid-bits pin list, consolidated
   stage table). Owner timing covers b/d
   calibration-null as well as e/h (§2.34.1),
   plus §2.34.3/7/8 equality/schema/pre-gate-
   timing gaps. List remains non-exhaustive;
   consolidated exhaustive table by stage
   (calibration/screen/full87/gate/integration)
   still OWED. Footers are subsets, not lists.
3. Receipt (§2.38.3-4): raise/duplicate claims
   scope to chunks actually encountered in
   iteration order; an earlier overrunning or
   misaligning chunk can prevent a later fmt
   from being seen at all. Equivalence condi-
   tions scope to every chunk, not only the
   selected last fmt/data: read_wav validates
   every fmt tag/extensible length and every
   chunk overrun incl. unknown chunks
   (wav.cpp:43-44,51-58); benchmark.py validates
   none. Same-chunk selection and >=44 bytes
   are identity/provenance conditions, not
   necessary for numeric frames equality (>=44
   is implied by fmt-16 + data headers). The
   truncated-data counterexample makes read_wav
   throw on overrun; it does not yield a
   different frames value. Equivalence still
   not established; derivation OPEN.
4. Valid-bits (§2.38.5): no valid-bits rule is
   coined; the [COINED] label is retracted --
   only the pin list is owed. Add to it:
   channel_mask zero/unset semantics, extensible
   chunk_len >40 extra bytes, duplicate-fmt
   last-wins interaction. Sign-extension scopes
   to accepted 16/24/32-bit (wav.cpp:68-70 gate
   before :86-87); 8-bit unsigned stands.
5. write_wav (§2.38.7): byte_rate u32 wrap
   (wav.cpp:107) depends on sample_rate*
   channels*bytes_per_sample >= 2^32,
   independent of file size -- "small files
   agree" retracted for byte_rate. RIFF size
   (:100) wraps at data_len > 2^32-37, distinct
   from data_len truncation (:97). read_wav
   ignores RIFF size/byte_rate/block_align; a
   truncated declared data_len makes it parse
   excess payload bytes as further chunks
   (:59-64), so acceptance is data-dependent.
   bits<8: zero payload bytes, but the access
   loop still runs frames*channels iterations
   and OOB remains possible (:112-114).
   bits>=40 shift UB requires an in-bounds
   accessed sample reaching :118-120; short
   planar is OOB UB first. bits 33-39
   rejection: channels check (:67) precedes
   bits check (:68-70).
Layout NOT discharged; derivation 87+33 OWED
(stage-scoped per item 2); owner §2.7a/b/d/e/h
open; excerpt verification unmeasured; screen
cannot run; no ratio claim.

### 2.40 Wave-76 amendment: §2.39 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.39/§2.25/§2.38 where conflict.
1. Derivation != parse: §2.39.2/footer "deriva-
   tion/parse all 87, derivation 87+33" false.
   84 validation manifested, derivation owed
   3 validation + 33 frozen-33 (§2.25/§2.26);
   parse/length-assert all 87 blocks calibration
   AND screen freeze; parse/kind/length-assert
   all 33 blocks gate freeze. Footer corrected:
   derivation 3+33, excerpt parse 87+33.
2. Blockers: dump calibration is a queue
   predecessor (not double-counted with calibra-
   tion execution); owed-gap parenthetical is
   non-exhaustive examples incl. receipt-
   equivalence derivation, coined ratification,
   expected-hash/attempt records. Independent
   check origin §2.19/§2.38.8, not §2.35-39.
3. Comparator shorthand NOT fully fixed wave75:
   full scope incl. corpus manifests/competitors
   JSON, §2.11.2/§2.11.6 schemas; PLAN/ROADMAP
   expanded wave76 to say so. Range now §2.18
   as amended §2.20-§2.40 against §2.9-§2.40.
4. Receipt: "every chunk" = chunks encountered
   with full headers (trailing partial headers
   ignored, wav.cpp:40, benchmark.py:34);
   fmt-length check wav.cpp:46. benchmark.py
   validates RIFF/WAVE, fmt>=16, fmt/data
   presence -- none only of tag/extensible/
   overrun. Channels/bits/frame-alignment check
   last fmt/data only, unlike per-chunk tag/
   overrun. >=44 = RIFF 12 + fmt hdr/body 24 +
   data hdr 8, sequential non-overlapping,
   fmt body >=16 present (not "fmt-16+data=44").
5. Valid-bits pin list add by name: stale
   channel_mask retention/reset (extensible sets
   wav.cpp:53, later plain fmt does not reset)
   and zero-mask = unset indistinguishable from
   extensible mask 0 (codec.hpp:22-23).
6. write_wav: data_len (wav.cpp:97) is u32-
   truncated payload; truncation at payload
   >=2^32 (:97,:111 data chunk size too); RIFF
   (:100) wraps iff truncated data_len >
   2^32-37; payload exactly 2^32 gives data_len
   0, RIFF 36, no wrap yet header disagrees.
   Excess parse loop :40-64 incl. pad skip :64;
   excess <8 ignored; excess may replace fmt/
   data or throw overrun/bad-tag. bits>=40:
   whichever first in iteration order, shift UB
   at first in-bounds sample or OOB at first
   short access (counterexample channels=2
   planar sizes 2/1 reaches shift first) --
   "short planar OOB first" retracted. bits
   33-39 rejection conditional on §2.38.7 scope
   (no OOB/UB, chunk loop completes, have_fmt/
   data, channels 1..8 before bits check).
Layout, derivation 3+33, owner §2.7a/b/d/e/h,
independent check, stage table OWED; no claim.

### 2.41 Wave-77 amendment: §2.40 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.40 in addition to prior
governs-lists (§2.38/§2.39 form), incl. §3/§4
where conflict; §2.35-§2.41 sit inside §3,
relocation/scope-restatement still OWED.
1. Footer: §2.40.1 "footer corrected" is not
   the actual footer (layout, derivation 3+33,
   owner §2.7a/b/d/e/h, independent check,
   stage table OWED) -- excerpt parse 87+33
   omitted there, derivation stage-unscoped;
   footers are subsets (§2.39.2). Gate timing
   split: kind/length/expected-hash frozen
   before gate preflight (§2.28.3), parse/
   length-assert in preflight (§2.26.2), gate
   freeze blocked on identity slot (§2.28.4),
   gate-header timing OWED (§2.30.3) -- not
   all "block gate freeze" alike. Dump
   calibration is BOTH screen blocker (§2.38.2)
   and queue predecessor (§3), not queue-only.
   Independent-check origin §2.18 (discharged
   only after independent check), §2.19 check
   finding, §2.20 restatement; §2.38.8 later
   scope, not origin.
3. Comparator range §2.40.3 drops §3/§4/code/
   corpus manifests/competitors JSON/schemas
   (§2.38.8/§2.39.1, PLAN/ROADMAP wave76);
   §2.41 in both amended-by and comparator
   repeats circularity -- restate scope owed.
4. Receipt: benchmark.py fmt>=16 is sliced-
   body unpack (benchmark.py:37-39), every
   encountered fmt must unpack, not declared
   length/last only. Channels/bits/frame-
   alignment checked by read_wav last fmt/
   data only; benchmark checks none, returns
   channels/bits. Tag/extensible fmt-chunks
   only (wav.cpp:45-58), overrun every chunk.
   Benchmark over-long declared length jumps
   pos past EOF ignoring later material;
   read_wav throws overrun instead.
5. Valid-bits list: zero-mask already added
   §2.39.4, stale mask already hazard §2.31.6;
   only new is attaching stale-mask to list.
6. Excess: unknown tags ignored not bad-tag;
   excess fmt may throw fmt-too-small/
   extensible-too-small/bad-subformat; <8
   ignored only if reached after data+pad.
   bits>=40 no-access case frames=0 or
   channels=0: neither shift UB nor OOB.
   bits33-39 scope incl. pre-loop >=44/RIFF/
   WAVE check and uint8 truncation of declared
   channels/bits (stored, not declared u16).
Layout, derivation 3+33, owner §2.7a/b/d/e/h,
independent check, stage table OWED; no claim.

### 2.42 Wave-78 amendment: §2.41 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.41 in addition to prior
governs-lists, incl. §3/§4 where conflict;
§2.35-§2.42 sit inside §3, relocation/scope-
restatement OWED; owner §2.7a/b/d/e/h, layout,
derivation undecided here.
1. Numbering/footer/pointers: §2.41 items run
   1,3,4,5,6 -- no item 2, §2.41.2 citations
   void, item 1 bundles four topics. Its footer
   repeats §2.40's verbatim, again omitting
   excerpt parse 87+33/stage-scoping (§2.41.1).
   PLAN.md:338/ROADMAP.md:46 jump wave-74
   §2.38 to wave-76 §2.40, omitting wave-75
   §2.39, ranges now §2.20-§2.41/§2.9-§2.41.
   Comparators (§2.38.8/§2.39.1/§2.41.3) omit
   §2.31.9 additions (§1/§2.1-§2.8, §2.19, WAVE
   audits, PLAN/ROADMAP); circularity is
   amendments inside comparator §3 (§2.38.8),
   not merely §2.41 in both ranges.
2. Gate/blockers/origin (§2.41.1): §2.28.3 also
   requires derivation frozen, best arm recorded,
   owner e/h non-null, pre-gate passed. §2.26.2
   adds format-vs-manifest, halt on unreadable/
   mismatch, no replaced[]; kind/length assert
   OWED there. §2.28.4 blockers plural: slot,
   expected-hash definition/comparison, path
   canonical equality, failure consequence.
   §2.30.3 is encoder-pin vs gate-header timing,
   narrowed §2.31.3 (subset/source+timing, fields
   pinned), not gate-header timing generally.
   Dump-calibration screen-blocker unproven:
   §2.38.2 names calibration execution (§2.21.7),
   distinguishes §3 queue dump calibration;
   identity unpinned, not double-counted
   (§2.40.2). Layout origin §2.12.3; §2.18 adds
   independent-check discharge, §2.19/§2.20 restate.
3. Benchmark receipt (§2.41.4): "every fmt" =
   encountered fmt; earlier over-long chunk
   jumps past later fmt/data (benchmark.py:37-42),
   over-long fmt sliced <16 raises :39 pre-jump,
   jump past EOF raises missing fmt/data :43-44
   unless both found/supplied by that chunk.
   Returns also sample_rate/pcm_bytes/pcm_sha256
   (:45-47), checks RIFF/WAVE+presence (:29-30,
   43-44); sample_rate>0 checked by neither
   (wav.cpp:49 stored, :66-73 other checks only).
4. read_wav excess (§2.41.4/6): checks scope to
   encountered full-header chunks (wav.cpp:40-44);
   trailing <8 ignored whenever reached, not
   only after data+pad (:40,64, missing pad
   accepted). Excess unknown ignored only if
   in-bounds, overrun throws (:43-44); excess fmt
   also plain bad-format (:56-57), overwrites
   channels/rate/bits (:48-50), stale mask (:53).
5. Valid-bits (§2.41.5): list still incomplete --
   write_wav drops mask/valid-bits (plain fmt
   wav.cpp:102-109; codec.hpp:22-23 unread there),
   valid-bits bytes unread (wav.cpp:53-54 mask/
   sub-format only), benchmark/competitors carry
   no mask (§2.30.5; benchmark.py:45-47).
6. Truncation (§2.41.6): stored uint8 aliases
   declared u16 (wav.cpp:48,50): bits 288 stores
   32 passes :68-70, channels 257 stores 1
   passes :67 -- rejection is stored-value, not
   declared >255. No-access bits>=40 (frames=0
   codec.hpp:26 or channels=0) still emits
   44-byte header, data_len wav.cpp:97,111.
Layout, derivation 3+33, excerpt parse 87+33,
owner §2.7a/b/d/e/h, independent check, stage
table OWED; screen cannot run; no claim.

### 2.43 Wave-79 amendment: §2.42 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.42 in addition to prior
governs-lists, incl. §3/§4 where conflict;
§2.35-§2.43 sit inside §3, relocation/scope-
restatement OWED; owner §2.7a/b/d/e/h, layout,
derivation undecided here. Layout NOT
discharged; independent check OWED.
1. Pointers/comparators (§2.42.1): ranges at
   fa82975 are §2.20-§2.42/§2.9-§2.42
   (PLAN.md:338/ROADMAP.md:46), not §2.41;
   wave-75 §2.39 omission there stands.
   Comparator omission list also incomplete
   vs §2.32.10 union (E2/D5, FORMAT owed,
   BENCHMARKS/COMPETITORS, benchmark/
   corpus_splits) atop §2.31.9 additions;
   full scope restatement still OWED.
   Circularity is threefold: amendments
   inside comparator §3, amended-by range
   subset of comparator range, §2.18 itself
   inside comparator range.
2. Gate/origin (§2.42.2): §2.28.3 requires
   best PASSING arm recorded and ANY
   RECORDED pre-gate passed (conditional),
   not pre-gate passed unconditionally.
   §2.38.2 does not cite §2.21.7 for
   calibration execution (earlier, e.g.
   §2.17/§2.19 lists); not-double-counted
   is accounting, identity still unpinned.
   Layout: §2.12.3 completion requirement;
   §2.18 adds discharge CONDITION only
   (recorded check vs §2.9-§2.17+code);
   §2.19 check found NOT discharged +
   residuals; §2.20 pins residuals, still
   NOT discharged (check vs §2.9-§2.19).
   No discharge has occurred; OWED.
3. Receipt/rate (§2.42.3): sample_rate>0
   unchecked by benchmark.py/read_wav only;
   validate_audio checks 0/>768000
   (codec.cpp:10629-10630), assert OWED
   on non-canonical paths (§2.30.6).
   Over-long data return hashes truncated
   body (benchmark.py:37,41,47), not
   declared length; fmt unpack raises
   struct.error, not ValueError (:39).
4. Excess (§2.42.4): trailing <8 ignored
   as chunk, missing fmt/data still throws
   (wav.cpp:66). Excess fmt overwrites
   precede format validation (:47-50 vs
   :56-57), unobservable on throw; stale
   mask only after successful plain fmt
   (mask set :53 extensible branch).
   Excess data replaces data_ptr/len
   (:60-62), last-wins.
5. Valid-bits (§2.42.5): write_wav drops
   mask only -- AudioBuffer has no
   valid-bits field (codec.hpp:18-27).
   All elements previously recorded
   (§2.32.9, §2.38.5, §2.30.5/§2.31.5);
   only pin-list attachment is new.
6. Truncation (§2.42.6): bits 288/channels
   257 pass only :68-70/:67, conditional
   on >=44/RIFF/WAVE, loop completion,
   valid format, fmt+data present, frame
   alignment on stored values (:32-34,
   43-44,66,73). Benchmark returns
   declared u16 channels/bits
   (benchmark.py:45): aliasing divergence
   receipt-vs-read_wav pin OWED.
Layout NOT discharged; derivation 3+33,
excerpt parse 87+33 (stage-scoped §2.40.1),
owner §2.7a/b/d/e/h, independent check,
stage table OWED; screen cannot run;
no claim. Footers are subsets (§2.39.2).

### 2.44 Wave-80 amendment: §2.43 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.43 in addition to prior
governs-lists, incl. §3/§4 where conflict;
§2.35-§2.44 sit inside §3, relocation/scope-
restatement OWED; §2.7a baseline re-pin,
§2.7c remainder, §2.7g, owner §2.7b/d/e/h,
layout, derivation undecided here (§2.43
"owner §2.7a/b/d/e/h" mislabel retracted:
§2.7a is not an owner item, §2.7c/g stand).
Layout NOT discharged; independent check OWED.
1. Pointers/comparators (§2.43.1): ranges at
   302fce8 are §2.20-§2.43/§2.9-§2.43
   (PLAN.md:338/ROADMAP.md:46); wave-75
   §2.39 omission persists there. Comparator
   union additionally incl. §2.33.9 (PLAN/
   ROADMAP/WAVE audits, §1-§4 stale
   enumeration); full restatement OWED.
   Circularity: amendments inside comparator
   §3, amended-by range subset of comparator;
   §2.18-in-range is subject inclusion by
   design (§2.20), not circularity.
2. Gate/origin (§2.43.2): §2.28.3 best
   passing arm recorded, owner e/h non-null,
   derivation/kind/length/expected-hash
   frozen, "any recorded pre-gate has passed"
   undefined for pre_gate=false vs true-but-
   mechanics-owed (§2.29.1), encoder-pin
   identity omitted; not executable until
   expected-hash/attempt records pinned.
   Calibration execution listed §2.17.9/
   §2.19/§2.20.8/§2.21.7 and §2.38.2 (cites
   none); identity vs §3 dump calibration
   unpinned, not double-counted.
   Layout history: §2.15 claimed discharge
   of §2.12.3; §2.16/§2.17 retracted it;
   §2.18 set discharge condition; §2.19
   check NOT discharged + residuals; §2.20
   pinned residuals, still NOT discharged.
   No valid discharge stands (§2.43.2 "no
   discharge has occurred" false as history);
   independent check OWED.
3. Receipt/rate (§2.43.3): sample_rate
   unchecked by benchmark.py wav_pcm_info/
   read_wav; validate_audio (codec.cpp:
   10629-10630) rejects 0/>768000 canonical/
   encode paths; >0 assert §2.26.1,
   <=768000 + ordering before seconds totals
   OWED (§2.29.3/§2.33.8). Over-long data:
   fmt already found => return hashes/counts
   EOF-truncated body (benchmark.py:37,41,
   46-47); fmt not yet found => missing-fmt
   ValueError (:43-44). fmt struct.error
   already §2.32.2, not new.
4. Excess (§2.43.4): chunk_len<16 throws
   before overwrites (wav.cpp:46); channels/
   rate/bits overwrites (:48-50) precede
   extensible-length/sub-format/plain-format
   validation (:52,55-57), unobservable on
   throw (have_fmt only :59). Stale mask:
   extensible fmt sets mask (:53), later
   successful plain fmt leaves it. Excess
   data: in-bounds full-header data replaces
   data_ptr/len (:60-62) last-wins (§2.38.3);
   overrun throws (:43-44).
5. Valid-bits (§2.43.5): write_wav drops
   channel_mask, only mask/valid-bits-
   adjacent AudioBuffer field (codec.hpp:
   18-27, no valid-bits field); vs source WAV
   also drops extensible form/sub-format/
   cbSize/valid-bits (wav.cpp:102-109).
   Previously recorded: mask drop + valid-
   bits unread (§2.32.9/§2.38.5), competitors
   info no mask (§2.30.5); benchmark return
   no-mask, codec.hpp:22-23-unread-in-
   write_wav not in cited sections.
6. Truncation (§2.43.6): bits 288->32 (valid
   channels) / channels 257->1 (valid bits)
   separate cases, aliased fmt must be last
   fmt (later overwrites wav.cpp:48-50),
   plus fmt chunk_len>=16 (:46), extensible
   >=40/sub-format (:52-55) conditions.
   Benchmark unpack :39, assign :45, return
   :46 (declared u16). Pin already OWED
   §2.29.3/§2.34.2, not newly owed.
Layout NOT discharged; derivation 3 validation
+ 33 frozen-33; excerpt parse/length-assert
87 (calibration/screen freeze) + 33 (gate
freeze) §2.40.1; §2.7a/c/g + owner
§2.7b/d/e/h, independent check, stage table
OWED; screen cannot run; no claim. Footers
are subsets (§2.39.2).

### 2.45 Wave-81 amendment: §2.44 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.44 in addition to prior
governs-lists, incl. §3/§4 where conflict;
§2.35-§2.45 sit inside §3, relocation/scope-
restatement OWED; §2.7a baseline re-pin,
§2.7c remainder, §2.7g, owner §2.7b/d/e/h,
layout, derivation undecided here. Layout NOT
discharged; independent check OWED.
1. Pointers/comparators (§2.44.1): ranges at
   61c9bdc are §2.20-§2.44/§2.9-§2.44 (PLAN.md:
   338/ROADMAP.md:46); wave-75 §2.39 omission
   persists. §2.44 itself is inside comparator
   §3 and both ranges -- self-inclusion is not
   discharged by §2.18 subject inclusion.
   PLAN/ROADMAP "remaining §2.7a + owner b/d/e/h"
   omits §2.7c remainder/§2.7g; comparator union
   incl. §2.33.9, full restatement OWED.
2. Gate/calibration/layout (§2.44.2): encoder-
   pin omission is §2.28.3-only; §2.29.1 adds
   pin-unchanged + pre_gate=true consequence,
   §2.30.3 field-set/source/timing OWED, §2.32.3
   gate-header equality. Pre-gate undefined
   narrowed §2.32.8/§2.33.8 (false mostly pinned;
   true consequence/false-proceed/timing OWED).
   Calibration list non-exhaustive: add §2.37.2
   and carry-forwards §2.22.7/§2.25.6/§2.26.5/
   §2.28.6 to §2.17.9/§2.19/§2.20.8/§2.21.7/
   §2.38.2. Layout: §2.16 only partly retracted
   §2.15 and re-claimed discharge; §2.17
   retracted that; §2.19 did record an indepen-
   dent check (§2.18.1-7 vs §2.9-§2.17+code) NOT
   discharged + residuals -- OWED check is the
   expanded-scope re-check, not a first check.
   No valid discharge stands.
3. Receipt/rate (§2.44.3): validate_audio scope
   wider than canonical/encode: also measure_
   section_history (codec.cpp:10930-10932) and
   streaming-encoder ctor (:11420-11426); rate
   check :10629-10630 correct. <=768000 +
   ordering citation add §2.34.9 (§2.29.3 pins
   <=768000 only). Over-long data return
   benchmark.py:45-47; missing-fmt is combined
   missing fmt/data ValueError (:43-44).
4. Excess (§2.44.4): precedence chunk-overrun
   throw (wav.cpp:43-44) before fmt-too-small
   (:46) before overwrites (:48-50) before
   extensible/plain validation (:52,55-57).
   Unobservability is throw propagation/local
   destruction, not have_fmt timing. Stale mask
   set :53 before sub-format validation :54-55.
   Excess-data last-wins authority §2.29.3/
   §2.40.6, not §2.38.3 (benchmark duplicate).
   In-bounds: header pos+8<=size (:40), chunk_
   data+chunk_len<=size (:43-44), pad may miss.
5. Valid-bits (§2.44.5): write_wav (wav.cpp:
   95-125) also drops GUID tail, fmt extra bytes,
   non-fmt/data chunks, recomputes byte_rate/
   block_align/RIFF size; container bits_per_
   sample (codec.hpp:21) valid-bits-adjacent,
   written :109. Benchmark no-mask / mask-unread
   are in §2.42.5, not uncited; unread evidence
   is absence in wav.cpp:95-125.
6. Truncation (§2.44.6): also >=44/RIFF/WAVE
   (wav.cpp:32-34), every chunk in-bounds, loop
   completion, fmt+data present (:66), frame
   alignment (:71-73), other stored fields
   valid (:67-70), plain format==1 (:56-57) or
   extensible branch. Aliased fmt must be last
   successful fmt. Benchmark declared-u16 return
   :39,45-47, last fmt >=16 wins, earlier over-
   long chunk can jump past it. Pin citations
   add §2.35.2/§2.37.4/§2.38.4.
7. Trailing §3/§4 stale, governed but
   uncorrected: blocker lines omit §2.7c/§2.7g/
   layout/derivation/probe/stage-table; §4
   next-steps superseded. 637MB raw bound
   superseded §2.32.4/§2.34.4/§2.35.1 (inherited
   approx. 87-track scale, neither verified nor
   dump bound, recompute OWED). Inheritance
   two-pass wave-41, accounting scope wave-42.
   Kinds-3+5 omits len>=8192 + inheritance-
   source exclusion. D7 form-1/D5 form-3 are
   F7-ineligible, not parity (E2_DESIGN.md:
   671-681); S7 deferral omits DP phase-4/F7-in-
   DP open-at-S7 and pre-S8 deferrals.
   run_f7f1_final does not exist in code;
   conditional placement only.
8. Footer: excerpt scope parse/length-assert 87
   (calibration/screen freeze) + parse/kind/
   length-assert 33 (gate freeze) §2.40.1;
   derivation 3+33, stage table OWED, footers
   subsets stand. Screen cannot run; no claim.

### 2.46 Wave-82 amendment: §2.45 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.45 in addition to prior
governs-lists, incl. §3/§4 where conflict;
§2.35-§2.46 sit inside §3, relocation/scope-
restatement OWED. Layout NOT discharged;
independent check OWED (expanded re-check,
§2.19 recorded check found NOT discharged).
1. §2.7c/g RETRACTION: §2.44 header and
   §2.45 (header, items 1/7) reintroduced
   "§2.7c remainder, §2.7g" as undecided/
   omitted -- WRONG, own correction. Both
   closed §2.9 (mechanics remainder §2.7c
   IRLS, §2.7g A/B/full-87/dump); deletion
   ordered §2.36.2, verified §2.37/§2.38.
   PLAN/ROADMAP "remaining §2.7a + owner
   §2.7b/d/e/h" is correct, not an omission;
   §3/§4 blocker lines omit layout/
   derivation/probe/stage-table only.
   WAVE81_AUDIT F7 "§2.7c/g omissions"
   superseded on this point. Ranges at
   f86c578 are §2.20-§2.45/§2.9-§2.45
   (PLAN.md:338/ROADMAP.md:46), wave-75
   §2.39 omission persists (fixed wave82
   sweep); §2.45/§2.46 self-inclusion inside
   §3 and both ranges recurses structurally
   until relocation/restatement, not
   discharged per-amendment. Comparator
   union incl. §2.31.9/§2.32.10/§2.33.9,
   full restatement OWED.
2. Gate/calibration: encoder-pin omission
   §2.28.3-only stands; §2.30.3 as narrowed
   §2.31.3: field set pinned, subset/source/
   timing OWED (§2.45 overstated field-set
   OWED). Pre-gate undefined narrowed
   §2.32.8/§2.33.7/§2.34.8 -- §2.45 cited
   §2.33.8 (read/write_wav) wrongly and
   omitted §2.34.8. Calibration list still
   non-exhaustive (§2.42.2/§2.43.2 also name
   execution); consolidated stage table is
   the only fix, OWED. Layout §2.16 claim
   was conditional, retracted §2.17.
3. Receipt/rate: validate_audio call sites
   codec.cpp:10647/10662/10932/11426 stand;
   StreamEncoder ctor is :11417-11426.
   Benchmark over-long-data return only if
   fmt already found; over-long data before
   fmt jumps past it to missing-fmt/data
   ValueError (§2.45 unconditional shorthand
   corrected, §2.44.3 condition restored).
4. Excess: §2.45 stands (precedence,
   throw-propagation unobservability, stale
   mask :53, last-wins §2.29.3/§2.40.6).
5. Valid-bits: drop attribution corrected
   -- GUID tail/fmt-extra/non-fmt-data
   chunks are dropped at READ (read_wav
   stores only mask; AudioBuffer has no
   field), not by write_wav; write_wav
   recomputes RIFF size/byte_rate/
   block_align, emits plain fmt-16 only.
6. Truncation: benchmark condition is
   SLICED body >=16 bytes, not declared
   length >=16 (§2.45 ambiguous, corrected);
   rest of §2.45.6 stands.
7. Trailing §3/§4: 637MB superseded,
   two-pass wave-41, kinds exclusions,
   ineligible-not-parity, run_f7f1_final
   absent stand. "Pre-S8 deferrals"
   overstated: E2_DESIGN §8 item 11
   discharged item-10 deferrals except S7
   pin/state, done-flag, F7/F1 verdict, S10;
   genuinely omitted from §4: phase-4/
   F7-in-DP open-at-S7 and done-flag detail.
8. Footer kind-assert 33 / length-assert
   87+33 stand; stage table OWED. Screen
   cannot run; owner §2.7b/d/e/h open.

### 2.47 Wave-83 amendment: §2.46 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.46 plus prior governs-lists;
"governs over §3" means pre-amendment §3 text
excluding §2.35-§2.47 inside it, relocation/
scope-restatement OWED. Screen cannot run;
§2.7a pin, derivation, layout/independent
check, stage table, owner §2.7b/d/e/h open.
1. §2.44 header/footer + §2.45 header/items
   1/7 wrongly reintroduced §2.7c remainder/
   §2.7g open/omitted. §2.9 closed mechanics;
   §2.36.2 ordered and §2.37/§2.38 verified
   deletion of §2.7c remainder ONLY -- no
   §2.7g deletion order/verification recorded
   (§2.46/WAVE82 overstated both). A/B lists/
   counts/hash derivation still owed (§2.9.3,
   §3 lists/hash underived); PLAN/ROADMAP
   "§2.7g partially frozen wave42" = superseded
   mechanics + owed derivation, remaining
   lists correct.
2. §3/§4 blocker lines non-exhaustive subsets,
   not "layout/derivation/probe/stage-table
   only": also omit independent check, excerpt
   asserts, expected-hash/attempt records,
   coined ratification; §4 mentions probe-
   header freeze, omission is implementation.
   At 0aacb1e PLAN/ROADMAP ranges §2.20-§2.46/
   §2.9-§2.46 self-include §2.46 (wave83:
   §2.47). Comparator union accumulated
   §2.28.6/§2.29.7/§2.30.10/§2.31.9/§2.32.10/
   §2.33.9/§2.38.8/§2.39.1+later; §2.46 three-
   item list illustrative, restatement OWED.
3. Pre-gate undefinedness originates §2.29.1,
   narrowed §2.31.2/§2.32.8/§2.33.7/§2.34.8
   (not §2.33.8); encoder-pin field set pinned,
   subset/source/timing + §2.32.3/§2.33.2 gate-
   header partition OWED. Calibration refs
   non-exhaustive discussion mentions §2.39.2/
   §2.40.2/§2.41.1/§2.42.2/§2.43.2, not stage
   listings; stage table OWED (not "only fix").
4. Layout: §2.15 claimed discharge, §2.16
   partly retracted + conditional, §2.17
   narrowed, §2.18 independent-check condition,
   §2.19 NOT discharged; no valid discharge.
   validate_audio sites codec.cpp:10647/10662/
   10932/11426; StreamEncoder ctor 11417-11451
   (§2.46 range wrong).
5. cbSize/valid-bits/GUID tail/fmt-extra/non-
   fmt/data not stored by read_wav; channel_
   mask stored wav.cpp:53 but dropped by
   write_wav plain fmt-16 (WAVE82 "not write"
   overbroad). write_wav recomputes lengths/
   byte_rate/block_align u32/u16 truncation
   wav.cpp:97,100,107,108,111.
6. Benchmark fmt unpack iff sliced body >=16,
   i.e. declared >=16 AND >=16 bytes remain
   (benchmark.py:37-39); last unpacked fmt
   wins only if no later fmt raises. Zero-frame
   read_wav vs samples_per_channel>0 OWED.
7. 637MB superseded, recompute OWED; two-pass
   wave-41, wave-42 accounting; eligibility
   exclusions len/source/form/order/kind-5
   second-stream-2ch; D7/D5 ineligible not
   parity; run_f7f1_final absent. E2 item 11
   excepted S7 pin/state, done-flag, F7/F1
   verdict, S10; phase-4/F7-in-DP, done-flag
   detail, S8 tooling owed; §4 generic only
   (WAVE82 "except S7" absorbed verdict/S10).
8. Footer: derivation 3+33; parse/length 87
   calibration/screen; parse/kind/length 33
   gate + §2.41.1 timing; stage table OWED;
   footers subsets not blocker lists. WAVE82
   F7 summary abbreviated/superseded here.

### 2.48 Wave-84 amendment: §2.47 corrections

Docs-only; screen cannot run, no ratio claim.
Governs over §2.47 plus prior governs-lists.
Header open list in §2.47 was an unlabelled
subset; full set §2.37.2 (probe, D7+D4/D5,
calibration, excerpt asserts, expected-hash,
coined) + §2.7a/derivation/layout/check/
stage-table/owner §2.7b/d/e/h. WAVE83 "full
list"/"eligibility full" overstated below.
1. PLAN/ROADMAP quote is "§2.7g dump identity
   partially frozen wave 42"; identity fields
   stand via §2.9.4, NOT superseded; owed
   derivation is A/B lists/counts/hash only.
   No EXPLICIT §2.7g deletion order/verify;
   implicit omission §2.35.1/§2.36.2/§2.37.2.
2. Comparator chain partial: add §2.21/
   §2.22/§2.27.4 origins; "+later" undefined,
   contents of §2.31.9/§2.32.10 not restated;
   restatement OWED. Blocker additions
   stage-scope: expected-hash/attempt = gate
   preflight, excerpt asserts per stage; also
   §2.13.2 verification, D7+D4/D5, calibration
   execution, sequencing omitted -- list
   illustrative, not exhaustive.
3. Pre-gate phrase originates §2.28.3,
   flagged §2.29.1; mechanics §2.21.2/
   §2.22.2/§2.24.5 stand. Gate-header
   partition also §2.34.3 additions OWED.
4. Layout: §2.12.3 origin, §2.15 claim,
   §2.16/§2.17 retractions, §2.18 condition,
   §2.19 NOT discharged, §2.20 residuals --
   still no valid discharge.
5. Non-fmt/non-data chunks not stored; data
   stored planar (wav.cpp:60-89). channel_
   mask stored :53, dropped write_wav fmt-16.
   Truncation :97/:100/:107 only; :108 cast
   range-safe (retracted §2.34.9), :111
   re-emits truncated data_len.
6. Benchmark: later fmt raising = no return;
   over-long chunk skips later fmt -- "last"
   = last encountered. Zero-frame: schema
   >0 already pinned; canonicalisation pin/
   forbid for read_wav zero-frame OWED.
7. Eligibility full: kinds 3+5 only (4/6/7
   excluded), final-incumbent only, hybrid
   skipped, kind-5 second DECODED stream
   2ch incl. swapped, plus len/source/form/
   order. E2: phase-4/F7-in-DP at S7, S8
   tooling before S9 -- not screen blockers;
   §4 does name S7 pin/state/done-flag/DP.
8. Derivation 3 calibration/screen + 33
   gate, stage-scoped; expected-hash frozen
   before preflight (§2.41.1) restored.
   Footers subsets, not blocker lists.

### 2.49 Wave-85 amendment: §2.48 corrections

Docs-only; screen and gate preflight/touch
cannot run, no ratio claim. Governs over
§2.48 where they conflict, in addition to
prior governs-lists, incl. pre-amendment
§3/§4 where they conflict; §2.35-§2.49 sit
inside §3, relocation/scope-restatement OWED
(§2.48 header omitted conflict scope, §3/§4,
placement, footer). §2.47 items not corrected
below stand unamended. No exhaustive blocker
list exists; consolidated stage table OWED;
§2.48 header "full set" was itself partial
(§2.37.2 also names §2.13.2 verification,
A/B+calibration derivation, calibration
execution, probe implementation, conditional
pre-gate, derivation 3+33, excerpt
verification, §3 sequencing, expected-hash/
attempt; stage-table is later debt; §2.38.2
retracts exhaustiveness again). Calibration
derivation/execution/dump identity unpinned,
not double-counted. WAVE84 "full"/"eligibility
full" overstated below.
1. Within §2.7g/A/B, owed derivation is
   byte-sorted lists, track/performer counts,
   canonical-list hash, validity asserts
   (§2.9.3); wave-42 identity fields stand as
   incorporated by §2.9.4. Derivation 3+33
   separately owed. No explicit §2.7g
   deletion; implicit omission stands.
2. Comparator chain partial/non-exhaustive:
   origin §2.18-§2.20, later amendments incl.
   §2.21/§2.22/§2.27.4 and §2.28-§2.46
   comparator items; "+later" undefined;
   §2.31.9/§2.32.10 partly restated later;
   PLAN/ROADMAP ranges self-include current
   section; full union restatement OWED.
   Antecedent named: §2.47.2/header lists are
   illustrative. §2.13.2 verification plus
   any fix/re-verification; D7+D4/D5 queue
   predecessor and screen blocker; held-out/
   inheritance/AI queue-only.
3. Phrase is "any recorded pre-gate has
   passed" (§2.28.3, flagged §2.29.1).
   Mechanics §2.21.2/§2.22.2/§2.23.5/§2.24.5
   stand only as narrowed/widened by
   §2.31.2/§2.32.8/§2.33.7/§2.34.8; recording
   location/consequence/owner values OWED.
   Gate-header partition OWED for unresolved
   fields §2.32.3/§2.33.2/§2.34.3; §2.34.3
   pinned classifications stand; encoder-pin
   field set pinned, subset/source/timing OWED.
4. Layout: §2.12.3 origin; §2.13.3 missing
   inventory; §2.15 claim; §2.16 conditional/
   narrowed (not plain retraction); §2.17 not
   discharged; §2.18 check condition; §2.19
   recorded check NOT discharged, residuals;
   §2.20 residuals pinned, expanded re-check
   OWED; no valid discharge stands.
5. On successful return last data chunk is
   converted planar (wav.cpp:60-91 after
   checks :66-75); non-fmt/non-data chunks and
   fmt cbSize/valid-bits/GUID-tail/extra not
   stored. Extensible channel_mask stored :53
   (chunk_len>=40), may be stale after later
   plain fmt, dropped write_wav fmt-16.
   Truncation :97/:100/:107 for write_wav
   header length/rate fields only, under
   stated thresholds; :108 range-safe, :111
   re-emits data_len; read-side u16->u8 and
   sample truncation separate; OOB/UB
   completion conditions stand.
6. Benchmark "last" = last successfully
   unpacked fmt before loop exit; later fmt
   body <16 raises, no return; over-long
   chunk skips later material, missing
   fmt/data then raises unless already found;
   trailing partial headers not encountered.
   Dump-header samples_per_channel>0 pinned;
   validation-tracks domain to name/check;
   broader write/read canonicalisation
   pin-or-forbid incl. zero-frame/mask/
   truncation OWED.
7. Eligibility shorthand, not exhaustive:
   len>=8192, order>=1, kinds 3+5 only,
   final-incumbent, inheritance sources
   excluded, plain dense kind 3 excl. form-0/
   D7 form-1/D5 form-3/E2 order-33, form-1/
   form-3/hybrid skipped and counted, kind 3
   any stream incl. mono, kind-5 reference
   first decoded stream, second decoded
   stream 2ch incl. swapped, len/source/form/
   order. E2 post-screen/S7-S9 blockers as
   scoped E2_DESIGN §8.10-11, not screen
   blockers; §4 names pin/state/done-flag/DP/
   verdict-wait only, omits phase-4/F7-in-DP,
   S8 tooling, S10. §3/§4 blocker/queue/
   eligibility/next-step lines are non-
   exhaustive subsets; §2.7f closure incl.
   wave-42 accounting scope.
8. Derivation 3 calibration/screen + 33 gate;
   parse/length-assert 87, parse/kind/length-
   assert 33 gate preflight; kind/length/
   expected-hash frozen before preflight,
   attempt disclosure and slots/schema OWED
   (presently unrecordable); stage table
   OWED; footers subsets. Subset footer:
   §2.7a/derivation/layout/check/stage-table/
   owner §2.7b/d/e/h open (non-exhaustive).

### 2.50 Wave-86 amendment: §2.49 corrections

Docs-only; screen and gate preflight/touch
cannot run, no ratio claim. Governs over
§2.49 where they conflict, in addition to
prior governs-lists, incl. pre-amendment
§3/§4 where they conflict; §2.35-§2.50 sit
inside §3, relocation/scope-restatement OWED.
§2.48 as amended by §2.49, except where
corrected below, stands (§2.49 header
"§2.47 items not corrected stand unamended"
false: §2.48 amended several, §2.49 restated
corrected form; do not resurrect §2.47).
No exhaustive blocker list; stage table OWED;
§2.49 "full set" partial stands. Calibration
derivation/execution and dump-calibration
IDENTITY unpinned (§2.42.2); dump format/
header/identity fields pinned §2.9.4/
§2.15-§2.20, layout discharge owed -- not
"dump identity unpinned" generally.
1. A/B derivation also: lists/counts/hash in
   probe header pre-dump, performer resolution
   tools/corpus_splits.py, halt/escalate on
   validity-assert failure (§2.9.3); canonical
   serialization for hash undefined OWED;
   implicit-omission citations §2.35.1/
   §2.36.2/§2.37.2 stand; §2.7g remainder
   incl. §2.9.4 layout discharge.
2. Comparator: layout origin §2.12.3, §2.18
   check vs §2.9-§2.17+code predates §2.18;
   chain omits §2.23-§2.26/§2.47.2/§2.48.2/
   §2.49/§2.50 (PLAN/ROADMAP ranges self-
   include latest); §2.31.9/§2.32.10 restating
   sections unnamed OWED; union restatement
   OWED. Queue/blocker: dump calibration
   both-or-unpinned-identity (§2.41.1/
   §2.42.2) added, double-count risk stands.
3. Gate-header: partition owed only §2.33.2
   remainder as narrowed §2.34.3; §2.32.3
   "all non-stage fields" equality replaced,
   do not resurrect. Pre-gate phrase/mechanics
   citations §2.49.3 verified stand.
4. wav.cpp: conversion :75-91 after checks
   :66-73 (:60-65 chunk scan); last-fmt/last-
   data selected independently :45-64 (fmt
   after data reinterprets). Thresholds: :97
   payload>=2^32 truncates, :100 wraps only
   truncated data_len>2^32-37, :107 u32
   byte_rate overflow, :111 re-emits truncated
   data_len. Sample truncation read u16->u8
   :48/:50 AND write :112-122 (bits>=40 shift
   UB, planar OOB). Mask-stale/cbSize/GUID/
   :108 range-safe verified stand.
5. Benchmark: missing fmt/data raises unless
   found before OR supplied by over-long chunk
   itself (tools/benchmark.py:37-41; §2.42.3).
   Validation domain partly pinned §2.25.4
   length identity, dump samples_per_channel
   I>0 §2.18.6 [COINED] ratification owed.
6. §4 mentions "before E2 S7-S10" and phase-4
   placement; omits them AS blockers/deferrals
   (phase-4/F7-in-DP, S8 tooling, S10).
   Eligibility restatement must name wave-43
   no-exclusion+stratification, kind-5 c_i-
   only source exclusion; "len/source/form/
   order" undefined duplication dropped.
7. Timing: kind/length/expected-hash frozen
   BEFORE preflight, parse/length-assert IN
   preflight, kind/length assert OWED
   §2.26.2; derivation frozen, best arm,
   owner e/h non-null, pre-gate passed
   §2.28.3. Parse/assert 87 blocks calibration
   AND screen freeze §2.40.1. Footer: this
   section carries subset footer below
   (§2.49 faulted §2.48, had none itself).
8. §3/§4 tail named: Denominators ~637MB
   superseded §2.32.4/§2.34.4 recompute OWED;
   Arms parenthetical omits layout/probe/
   derivation/D7+D5/calibration; Sequencing
   "freeze §2.7 OPEN" partial; §4 next-steps
   omit probe/derivation/layout/queue/coined.
   Subset footer: §2.7a/derivation/layout/
   check/stage-table/owner §2.7b/d/e/h open
   (non-exhaustive). No saving/screen/layout
   discharge claimed; negations stand.

### 2.51 Wave-87 amendment: §2.50 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.50 where named, prior
governs-lists stand; §2.35-§2.51 inside §3,
relocation OWED. No exhaustive blocker list;
stage table OWED. §2.47 items neither amended
by §2.48 nor restated stand; only amended form
must not be resurrected. Calibration RULE
pinned (§2.11.5/§2.18.5); derivation execution/
selected list, calibration execution, dump-
calibration identity owed/unpinned (§2.42.2);
dump fields pinned as spec, layout NOT
discharged, coined ratification owed.
1. A/B hash serialization DEFINED §2.11.5
   (SHA-256 UTF-8 "A\n"+A files+"\n"+"B\n"+
   B files+"\n"), §2.18.5 incorporates;
   §2.50.1 "undefined OWED" retracted. Only
   lists/counts derivation execution owed.
   Performer: §2.11.5 present/non-empty, file
   fallback halts; §2.12.6 supersedes artist/
   file fallbacks (corpus_splits.py fallback
   must not resurrect); normalised lists/
   distinct counts stand. Layout discharge
   §2.12.3/§2.18 header, NOT §2.9.4 (dump pin),
   NOT discharged §2.19.
2. Comparator gap list §2.50.2 incomplete:
   union also §2.31.9/§2.32.10 non-section
   comparators (§1/§2.1-§2.8, §2.19, WAVE,
   PLAN/ROADMAP, E2/D5, FORMAT-owed,
   BENCHMARKS/COMPETITORS, tools, manifests,
   §2.11.2/§2.11.6; §2.42.1/§2.43.1); PLAN/
   ROADMAP ranges exclude §2.19 amended-by,
   include §2.18 comparator (circularity
   §2.43.1). Dump-calibration both-vs-unpinned
   unresolved disjunction, not settled queue+
   blocker. Union restatement OWED.
3. Gate-header debts stand beyond §2.33.2
   remainder: encoder-pin subset/source/timing
   (§2.47.3/§2.49.3), owner b/d rules + e/h
   must-not-change (§2.34.3), pre-gate
   recording/consequence/owner values
   (§2.49.3). §2.32.3 equality replaced stands.
4. wav.cpp: chunk scan :40-65 (not :60-65),
   frames :74, conversion :75-91 after :66-73;
   last-fmt/data = last successfully processed
   (later throwing fmt prevents return, overrun
   :43-44). Write shift-UB/OOB conditional
   (accessed sample, §2.37.6/§2.38.7/§2.41.6);
   truncation starts :96 bits/8. Thresholds
   §2.50.4 otherwise stand.
5. Benchmark citation :37-44 (missing raise
   :43-44); over-long fmt supplies only if
   >=16 sliced bytes else struct.error :39;
   over-long data may supply pcm=b""; other
   chunk must pre-exist. §2.49.6 canonicalisation
   pin-or-forbid stands (not dropped).
6. Timing §2.50.7 corrected: best PASSING arm,
   ANY RECORDED pre-gate passed (conditional
   §2.28.3/§2.43.2), encoder-pin unchanged
   §2.29.1, attempt slots unrecordable §2.49.8;
   general parse/assert in preflight, frozen-33
   kind/length assert owed §2.26.2. Footer:
   §2.49.8 did carry subset footer; §2.50.7
   parenthetical false, retracted.
7. §3/§4: §4 omits probe IMPLEMENTATION (mentions
   probe-header freeze); Arms omission list
   illustrative (also independent check, excerpt
   asserts, expected-hash/attempt, coined,
   queue predecessors); ~637MB recompute OWED,
   "raw bound" neither verified nor dump bound
   §2.32.4. Subset footer (non-exhaustive):
   §2.7a/derivation/layout/check/table/probe/
   calibration/coined + owner §2.7b/d/e/h open.
   Screen cannot run; no discharge claimed.

### 2.52 Wave-88 amendment: §2.51 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.51 where they conflict,
prior governs-lists stand, incl. pre-amendment
§3/§4; §2.35-§2.52 inside §3, relocation/
scope-restatement OWED. §2.47 items neither
amended by §2.48 nor restated in §2.49 stand;
for amended items only the amended form stands
-- the original must not be resurrected (§2.51
header inverted). Calibration rule §2.9.6/
§2.11.5/§2.18 item 5/§2.20.1; selected+replaced
derivation, calibration execution, dump-
calibration identity owed/unpinned, queue-vs-
blocker status unresolved (§2.42.2); dump fields
pinned §2.9.4/§2.11.2/§2.15-§2.20 as amended,
layout NOT discharged, coined ratification owed.
1. A/B hash §2.11.5 verbatim: SHA-256 UTF-8
   "A\n" + each A file + "\n" + "B\n" + each B
   file + "\n" (per-file newline; §2.51 shorthand
   retracted). Lists/counts/hash value + partition/
   disjointness asserts execution owed; calibration/
   frozen-33 derivation separately owed. Performer
   present/non-empty + normalised-non-empty,
   validation-track scope (§2.11.5/§2.12.6/
   §2.20.1); tools/corpus_splits.py fallback :27
   and bucket rule :18-19 must not resurrect.
   Layout discharge §2.12.3/§2.18 header as
   expanded §2.19/§2.20 + PLAN/ROADMAP amended-by
   range; NOT discharged.
2. Comparator union adds code, §3/§4, competitors
   JSON, benchmark/corpus_splits by name
   (§2.32.10); §2.19/§2.11.2/§2.11.6 are sections,
   not non-section comparators. PLAN/ROADMAP at
   bc5ceda §2.20-§2.51/§2.9-§2.51 self-include
   §2.51 both ranges; §2.19/§2.18 excluded from
   amended-by only; circularity threefold §2.43.1.
   Union restatement OWED.
3. Gate-header: b/d equality/change rules, e/h
   filled-at-screen must-not-change (value-
   conditional), pinned classifications incl. arm
   definition outside markers (§2.34.3); pre-gate
   recording/consequence/owner values + e-null
   timing + effort conflict (§2.34.8/§2.49.3);
   encoder-pin subset/source/timing (§2.30.3/
   §2.31.3/§2.47.3). §2.32.3 equality replaced
   stands.
4. wav.cpp §2.51.4 stands plus: data branch
   cannot throw; overrunning unknown chunk
   prevents return; trailing <8-byte header
   ignored; throwing fmt partially mutates before
   throw (unobservable); bits<8 => 0 bytes/sample
   with planar access still running; bits>=40
   shift UB only after in-bounds accessed sample,
   else OOB first.
5. benchmark.py §2.51.5 stands plus: over-long
   unknown chunk => both fmt/data must pre-exist;
   pcm=b"" also from declared-0 data; supplied
   fmt fields unchecked (:45-47). §2.49.6 remainder
   (trailing partial, samples>0, validation
   domain) stands as narrowed §2.50.5.
6. Timing restores §2.28.3 in full: best PASSING
   arm, owner e/h non-null, derivation/kind/
   length/expected-hash frozen, ANY RECORDED
   pre-gate passed (conditional), encoder-pin
   unchanged (§2.29.1), attempt/halt/repair
   disclosure + expected-hash slot unrecordable,
   preflight cost owed; §2.26.2 format-vs-manifest/
   halt/no-replaced[]; kind/length assert owed.
7. §2.50.6 eligibility + §2.50.8 Sequencing/§4
   omissions stand uncorrected by §2.51; Arms
   omissions also derivation/layout/probe/
   calibration/table/§2.13.2. ~637MB also §3
   Denominators raw bound, stale 3-track
   attachment (§2.31.9). Subset footer
   (non-exhaustive): §2.7a/derivation/layout/
   check/table/probe/calibration/coined/excerpt-
   asserts/expected-hash/queue + owner
   §2.7b/d/e/h open. Screen cannot run; no
   discharge claimed.

### 2.53 Wave-89 amendment: §2.52 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.52 where they conflict,
prior governs-lists stand, incl. pre-amendment
§3/§4; §2.35-§2.53 inside §3, relocation/
scope-restatement OWED. Calibration rule
§2.9.6/§2.11.5/§2.18 item 5/§2.20.1 as amended
§2.21.1/§2.22.1; §2.18 rule string not current.
Selected+replaced derivation, calibration
execution, dump-calibration identity owed/
unpinned, queue-vs-blocker unresolved
(§2.42.2); dump fields pinned §2.9.4/§2.11.2/
§2.15-§2.20 as amended, layout NOT discharged,
coined ratification owed.
1. Bucket: only artist/file fallback
   (tools/corpus_splits.py:27) and train/
   validation/heldout label mapping (:19)
   must not replace A/B assignment; hash
   bucket formula + normalisation :18 stand
   (§2.9.3/§2.20.1/§2.21.1; §2.52 bucket
   prohibition overbroad, retracted).
   Layout discharge = §2.12.3/§2.18 condition
   as expanded §2.19/§2.20/§2.21/§2.22/
   §2.26.5/§2.27.4/§2.28.6/§2.38.8/§2.39.1/
   §2.40.3/§2.41.3 + later comparator
   restatements; PLAN/ROADMAP amended-by
   range is pointer, not expansion; union
   restatement OWED, NOT discharged.
2. Comparator citations: §2.32.10 for code/
   manifests/competitors JSON/E2/D5/FORMAT/
   BENCHMARKS/COMPETITORS/benchmark/
   corpus_splits; §2.38.8/§2.39.1 for §3/§4.
   §1/§2.1-§2.8/§2.11.2/§2.11.6/§2.19 are
   spec sections, not non-section
   comparators. Union restatement OWED.
3. Gate-header §2.52.3 non-exhaustive: owed
   partition also probe/encoder binary+
   commit, compiler/build_flags/target_arch,
   derivation_python_version, manifest_*,
   cost, arm_table, spec_commit,
   amendment_reason (§2.33.2, narrowed
   §2.34.3); pre-gate owed also unit/
   comparison/denominator, arm selection,
   stage/header/results, parent chain,
   owner-d applicability, blocked/failed
   emission, pre_gate=false proceed wording
   (§2.33.7) + §2.34.8; encoder-pin also
   §2.42.2 narrowing/§2.49.3 restatement.
4. wav.cpp §2.52.4 conditioned: data-branch
   body does not throw, but overrunning
   data/unknown chunk throws core/src/
   wav.cpp:43-44 before dispatch; trailing
   <8 ignored as chunk only, missing fmt/
   data still throws :66; fmt partial
   mutation only for throws after :48-50
   assignments (chunk_len<16 :46 and overrun
   throw before mutation); bits<8 0 bytes/
   sample, planar access only if frames()>0
   && channels>0; bits>=40 shift UB only on
   accessed sample, no-access completes
   header-only (not OOB first).
5. benchmark.py remainder = trailing
   partial, samples>0/validation domain as
   narrowed §2.50.5, plus broader write/read
   canonicalisation pin-or-forbid (zero-
   frame/mask/truncation) still owed
   (§2.49.6/§2.51.5; §2.52.5 dropped it).
6. Timing §2.52.6 not §2.28.3 in full: add
   re-parse disclosure, repeated undisclosed
   preflight prohibited, cost phase/RSS
   attribution owed; attempt-disclosure
   record also unrecordable (§2.29.1) +
   pre_gate=false vs true-but-owed
   undefinedness, recorded pass consequence;
   §2.26.2 parse all 33, length per pinned
   kind, escalate, kind-domain/Komiku
   assert owed.
7. §2.50.6 + Sequencing/remaining §4
   omissions stand, except §4 probe-
   implementation point corrected §2.51.7.
   ~637MB in §3 Denominators as raw bound;
   stale 3-track attachment elsewhere
   (§1/§2.5/Sequencing), not Denominators.
   Subset footer (non-exhaustive): §2.7a/
   derivation/layout/check/table/probe/
   calibration/coined/excerpt-asserts/
   expected-hash/queue + owner §2.7b/d/e/h
   open. Screen cannot run; no discharge
   claimed.

### 2.54 Wave-90 amendment: §2.53 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.53 where they conflict,
prior governs-lists stand, incl. pre-amendment
§3/§4; §2.35-§2.54 inside §3, relocation/
scope-restatement OWED. Dump/header/results
fields pinned §2.9.4/§2.11.2/§2.11.6/§2.13-
§2.22 as amended §2.23-§2.53, layout NOT
discharged, coined ratification owed;
queue-vs-blocker unresolved (§2.41.1 both
vs §2.42.2 unproven). Calibration rule as
§2.53 header; derivation/execution/identity
owed/unpinned.
1. Bucket: fallback tools/corpus_splits.py:27,
   labels :19, docstring formula :6-7, and
   file-keyed duplicate overwrite :28 must
   not define A/B; hash/normalisation :18
   stand only with performer present/
   normalised-non-empty (§2.11.5/§2.20.1).
   Layout expansion also §2.29.7/§2.30.10/
   §2.31.9/§2.32.10/§2.33.9/§2.34.10;
   PLAN/ROADMAP ranges self-include §2.54,
   comparator omissions stand; union
   restatement OWED, NOT discharged.
2. Comparator: FORMAT owed only (§2.32.10);
   §1/§2.1-§2.8/§2.19/§2.11.2/§2.11.6 are
   section/schema comparators, in the union;
   WAVE/PLAN/ROADMAP/§2.18/circularity also
   in union. Restatement OWED.
3. Gate partition narrowed §2.34.3:
   amendment_reason stage-varying, cost
   rss_scope/repetitions may differ,
   manifest_files exact-pinned, encode_options
   fixed except effort. Pre-gate owed also
   §2.34.8 recording/fail-consequence/owner
   values/e-null timing/effort conflict +
   §2.21.2/§2.22.2/§2.23.5/§2.24.5 as narrowed
   §2.31.2/§2.32.8. Encoder-pin §2.30.3/
   §2.31.3/§2.49.3.
4. wav.cpp bits<8/bits>=40 are write_wav
   core/src/wav.cpp:95-122 only; read_wav
   rejects stored bits outside {8,16,24,32}
   :68-70. Fmt mutation unobservable on
   throw (local audio :35); earlier fmt may
   mutate before later chunk throws;
   have_fmt set :59 only. Trailing <8:
   :66-73 throws stand; overrun :43-44
   incl. fmt.
5. benchmark.py §2.51.5/§2.52.5 stand in
   full; remainder adds trailing partial,
   validation domain partly pinned §2.25.4/
   §2.18.6 ratification owed; write/read
   canonicalisation pin-or-forbid owed
   (wav.cpp, not benchmark.py).
6. Timing §2.52.6+§2.53.6 stand; add
   §2.28.4/§2.28.5 identity/recording gaps,
   §2.41.1 gate-freeze identity block and
   gate-header timing OWED.
7. §4 probe-implementation omission stands
   (§2.51.7 identified, not corrected; §4
   still "probe-header freeze" only); Arms
   omissions §2.51.7/§2.52.7 stand. ~637MB
   neither verified nor dump bound (§2.53.7
   "raw bound" retracted), recompute OWED;
   stale 3-track attachment intro/§1/
   §2.6.23, not §2.5.18/§3 Sequencing/
   Denominators. Subset footer (non-
   exhaustive): §2.7a/derivation/layout/check/
   table/probe/calibration/coined/excerpt-
   asserts/expected-hash/queue + owner
   §2.7b/d/e/h open. Screen cannot run; no
   discharge claimed.

### 2.55 Wave-91 amendment: §2.54 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.54 and WAVE90/PLAN/
ROADMAP F7 summaries where they conflict;
§2.35-§2.55 inside §3, relocation/scope-
restatement OWED. Dump/header/results fields
pinned across §2.9.4, §2.10.3/§2.10.6,
§2.11.1/§2.11.2/§2.11.6, §2.15-§2.22 as amended
thereafter (§2.13/§2.14 capture/assert/DP
separate); enumeration/restatement OWED,
WAVE90 "completed" retracted. Calibration
selected/replaced derivation, execution and
dump-calibration identity owed/unpinned;
queue-vs-blocker-vs-distinct-object unresolved
(§2.41.1/§2.42.2/§2.50.2 double-count risk).
1. Bucket also must not depend on argv/manifest
   order (tools/corpus_splits.py:24-28), missing
   tracks silently empty :26, performer type for
   strip :18, whitespace-only truthy :27 but
   normalises empty; docstring :6-7 omits strip/
   UTF-8/hexdigest()[:8]/%100; §2.12.6 fallback
   supersession, §2.9.3 A=60-69/B=70-79;
   §2.21.1 fallback citation :26 corrected :27.
   Layout list §2.29.7-§2.34.10 cumulative/
   non-exhaustive; PLAN/ROADMAP self-include
   §2.55; union restatement OWED.
2. Comparator union non-exhaustive: also code,
   manifests, competitors JSON, E2/D5,
   BENCHMARKS/COMPETITORS, benchmark/
   corpus_splits, §3/§4 (§2.32.10/§2.38.8/
   §2.39.1); PLAN:338/ROADMAP:46 omit §1/
   §2.1-§2.8, WAVE, themselves, E2/D5, FORMAT-
   owed, BENCHMARKS/COMPETITORS, named tools;
   "FORMAT owed only" misleading; circularity
   is a property (amended-by subset of
   comparator, amendments inside §3, self-
   inclusion), not a union item.
3. Gate partition also §2.34.3 owner b/d,
   value-conditional e/h, screen-calibration,
   arm-definition outside markers; pre-gate also
   §2.33.7 (unit/comparison/denominator, arm
   selection, stage/header/results, parent
   chain, owner-d, blocked/failed emission,
   pre_gate=false wording); encoder-pin field
   set pinned, subset/source/timing OWED
   (§2.30.3/§2.31.3/§2.42.2/§2.47.3/§2.49.3).
4. wav.cpp: trailing <8 ignored as chunk
   (core/src/wav.cpp:40 loop guard), post-loop
   throws :66-73 separate (:71-72 no throw);
   valid fmt+data+trailing<8 can return. Fmt
   mutation :48-53 before some throws, overrun
   :43-44/fmt-too-small :46 before mutation,
   all externally unobservable (local :35).
   Stored-bits :68-70 after uint8 truncation
   :50, declared 272/288 alias 16/32 and pass.
   write_wav :95-125; read rejects stored
   {8,16,24,32}; have_fmt :59 only.
5. benchmark.py remainder also samples>0,
   zero-frame/mask/truncation (§2.52.5/§2.53.5);
   trailing partial undefined (ignore <8 header
   tools/benchmark.py:34, slice partial :37,
   jump declared :42); data-chunk hash
   provenance/equivalence (benchmark/
   competitors) separate from wav.cpp write/
   read canonicalisation pin-or-forbid owed.
6. Timing: §2.28.4 blockers plural (slot,
   expected-hash, canonical path, consequence)
   as narrowed §2.42.2; §2.30.3/§2.31.3 subset/
   source+timing; also §2.34.1 owner timing,
   §2.34.8 e-null/pre_gate/effort; do not
   restate §2.41.1 un-narrowed.
7. 637MB neither verified nor dump bound,
   recompute OWED; 3-track attachment intro/
   §1/§2.6.23 separate from raw/upper-bound
   wording §2.5.18:247-248, §2.7:663-664,
   §3 Denominators:5602 (WAVE90 "only"
   overbroad). §4 probe omission + broader
   §3/§4 omissions §2.50.8/§2.51.7 stand.
   Subset footer non-exhaustive: §2.7a/
   derivation/layout/check/table/probe/
   calibration/coined/excerpt-asserts/
   expected-hash/queue/stage-table/§2.13.2
   verification/D7+D4/D5 predecessors/attempt
   record/gate+pre-gate partition/FORMAT
   corrections/relocation/union/canonicalisation
   + owner §2.7b/d/e/h open. Screen cannot run;
   no discharge claimed.

### 2.56 Wave-92 amendment: §2.55 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.55 and WAVE91/PLAN/
ROADMAP F7 summaries where they conflict;
§2.35-§2.56 inside §3, relocation/scope-
restatement OWED. Dump/header/results fields
pinned across §2.9.4, §2.10.3/§2.10.6,
§2.11.1/§2.11.2/§2.11.6, §2.12.3, §2.15-§2.22
as amended thereafter (§2.13/§2.14 capture/
assert/DP separate; list non-exhaustive, also
§2.25.2/§2.33.4/§2.34.5 identity slots;
§2.55 list silently skipped §2.12);
enumeration/restatement OWED. Calibration
selected/replaced derivation, execution and
dump-calibration identity owed/unpinned;
queue-vs-blocker-vs-distinct-object unresolved
(§2.41.1/§2.42.2/§2.50.2 double-count risk).
1. Bucket also: no argv silently {} and
   duplicate file last-wins (tools/
   corpus_splits.py:24,28-29), missing file
   KeyError :27-28, tracks null/non-dict
   manifest crash :25-26 (only missing tracks
   key silently empty), non-string performer/
   artist/file strip crash :18,27. §2.55.1
   remainder stands; PLAN/ROADMAP self-include
   §2.56 after wave-92 sweep; union
   restatement OWED.
2. Comparator union non-exhaustive: also
   schemas (§2.11.2/§2.11.6, §2.41.3), WAVE
   audits plural; PLAN:339 (not §2.55.2's
   :338)/ROADMAP:46 omission claims are
   line-scoped, not whole-document.
   Circularity also in governs-clause: §2.55
   governed PLAN/ROADMAP summaries whose
   ranges self-included §2.55. "FORMAT owed
   only" misleading stands.
3. Gate partition §2.55.3 stands; pre-gate
   also §2.34.8 recording location, explicit
   fail consequence, owner threshold/population
   values, e-null timing, effort conflict;
   origin/mechanics §2.28.3/§2.29.1/§2.21.2/
   §2.22.2/§2.23.5/§2.24.5 as narrowed
   §2.31.2/§2.32.8/§2.33.7/§2.34.8 (§2.49.3).
   Encoder-pin field sources §2.10.6/§2.15.6/
   §2.18.5/§2.11.2 (§2.31.3); subset/source/
   timing OWED (§2.30.3/§2.42.2/§2.47.3).
4. wav.cpp §2.55.4 stands plus: declared
   bits {264,272,280,288} alias stored
   {8,16,24,32} (core/src/wav.cpp:50,68-70),
   declared channels 257-264 alias 1-8
   (:48,67); fmt assignments :48-50,53
   non-contiguous, throws :52/55/57 after
   partial mutation, all unobservable (:35);
   trailing<8 return also needs >=44B header
   :32-34 and frame alignment :73.
5. benchmark.py §2.55.5 stands plus: partial
   fmt body <16B throws unpack
   (tools/benchmark.py:37-39), partial data
   accepted, hashed truncated (:37,40-41,47),
   duplicate fmt/data last-wins independently
   (:38-41), zero-frame pcm=b"" passes
   presence (:40-44), trailing <8 ignored
   only if reached (jump :42 may skip it).
6. Timing §2.55.6 stands; pre-gate timing
   also §2.34.8 recording/consequence/owner
   values, §2.49.3 origin chain; encoder-pin
   sources item 3; do not restate §2.41.1
   un-narrowed (§2.42.2 narrowing stands).
7. 637MB neither verified nor dump bound,
   recompute OWED; §3 Denominators wording
   was :5691-5692 pre-§2.56 (not §2.55.7's
   :5602, inside §2.55.2; line numbers shift
   on insertion, cite section); 3-track+637MB
   co-located intro:31, §1:87, §2.5.18:
   246-249, §2.6.23:276 (not separate sites,
   §2.55.7/WAVE91 wording corrected), §2.7:
   663-664 raw only, §3 Sequencing 3-track
   without 637MB. §4 probe omission + broader
   §3/§4 omissions §2.50.8/§2.51.7 stand.
   Subset footer non-exhaustive: §2.7a/
   derivation/layout/check/table/probe/
   calibration/coined/excerpt-asserts/parse-
   87+33/expected-hash/queue/stage-table/
   §2.13.2 verification/D7+D4/D5 predecessors/
   attempt record/gate+pre-gate partition/
   FORMAT corrections/relocation/union/
   canonicalisation + owner §2.7b/d/e/h open.
   Screen cannot run; no discharge claimed.

### 2.57 Wave-93 amendment: §2.56 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.56 and WAVE92/PLAN/
ROADMAP F7 summaries where they conflict;
§2.35-§2.57 inside §3, relocation/scope-
restatement OWED. Header list §2.56 corrected:
pinned vs owed split named (§2.12.3 freeze
requirement, §2.33.4/§2.34.5 identity slots
OWED, not pinned; §2.25.2 header slots, not
identity only; §2.31.4 frozen-five identity
slots omitted §2.56); §2.13/§2.14 separation
is by topic, not section (§2.13.3/§2.14.3/
§2.14.6 owed, capture inside §2.15-§2.22);
§2.12.1/2/4/5/6 relevance still unaddressed;
queue/blocker origins §2.38.2/§2.40.2 (via
§2.42.2 "not double-counted"; §2.50.2 re-adds
risk, both positions stand); enumeration/
restatement OWED. Calibration selected/
replaced derivation, execution and dump-
calibration identity owed/unpinned; queue-vs-
blocker-vs-distinct-object unresolved
(§2.41.1/§2.42.2/§2.50.2 double-count risk).
1. Bucket also: tracks dict/str iterates
   keys/chars, crash tools/corpus_splits.py:27
   track.get; track non-dict/null crash :27;
   tracks int crash :26; only truthy selected
   performer/artist/file strip-crashes :18,27
   (falsy non-string falls through; non-string
   file with performer present becomes JSON
   key :28, list file unhashable crash :28);
   unreadable/invalid-JSON manifest crash :25;
   lone-surrogate performer encode() crash
   :18; duplicate manifest argv reprocessed
   last-wins. §2.56.1 remainder stands;
   PLAN/ROADMAP self-include §2.57 after
   wave-93 sweep; union restatement OWED.
2. Comparator union non-exhaustive: schemas
   cite §2.41.3 itself cites §2.38.8/§2.39.1
   origins; PLAN:339/ROADMAP:46 already name
   schemas, union-addition is vs §2.56.2, not
   PLAN/ROADMAP omission. Omission claims are
   neither whole-document nor whole-summary
   (summaries PLAN:336-343/ROADMAP:46-50).
   Circularity present-tense: §2.56 governed
   PLAN/ROADMAP ranges self-including §2.56
   and sits inside §3 comparator; §2.57 same.
   WAVE audits plural non-exhaustive, unnamed
   set stands. "FORMAT owed only" misleading
   stands.
3. Gate partition §2.56.3 stands plus
   §2.32.3/§2.33.2 partition-owed fields
   (§2.49.3; §2.56.3 named §2.34.3 only);
   pre-gate also §2.34.8 recording location,
   explicit fail consequence, owner threshold/
   population values, e-null timing, effort
   conflict; gate excerpt preflight §2.28.3
   (explicitly not §2.7e pre-gate) split from
   pre-gate mechanics §2.21.2/§2.22.2/§2.23.5/
   §2.24.5 (§2.49.3); narrowed/widened
   §2.31.2/§2.32.8/§2.33.7/§2.34.8 ("widened"
   restored). Encoder-pin sources §2.10.6/
   §2.15.6/§2.18.5/§2.11.2 (§2.31.3); subset/
   source/timing OWED (§2.30.3/§2.31.3/
   §2.42.2/§2.47.3/§2.49.3).
4. wav.cpp §2.56.4 alias sets corrected to
   mod classes: uint8 truncation
   core/src/wav.cpp:48,50, declared bits
   congruent {8,16,24,32} mod 256 (to 65312),
   channels congruent 1-8 mod 256 (to 65288),
   pass :67-70 (wave92 {264,272,280,288}/
   257-264 was k=1 only; WAVE92_AUDIT same).
   Throws :52/55/57 and later-chunk overrun
   :43-44/fmt-too-small :46 after partial
   mutation; local audio unobservable (:35),
   exception message/timing observable.
   Trailing<8 return also needs RIFF/WAVE
   tags, have_fmt/data :66, channels/bits
   :67-70, no chunk overrun :43-44. Read
   rejects stored bits outside {8,16,24,32}
   :68-70. Duplicate fmt/data last-wins
   :45-62 (stale channel_mask §2.31.6).
5. benchmark.py §2.56.5 stands plus: partial
   fmt throw only if fmt reached, later
   partial fmt throws despite earlier valid
   fmt (§2.41.4); pcm_bytes also truncated
   :47; duplicate last-wins order-independent
   (data-before-fmt accepted); zero-frame
   downstream division-by-zero
   tools/benchmark.py:114; fmt tag/channels/
   bits unvalidated :38-47 (bits KeyError :62
   downstream), RIFF size ignored, <12B file
   raises :29-30.
6. Timing §2.56.6 stands; §2.34.8 recording/
   consequence/owner values are owed
   mechanics, not timing, separated. Timing
   specifics: §2.21.2 frozen-before-stage,
   §2.22.2 vs full87, §2.23.5/§2.24.5 before
   recording pre_gate=true, §2.32.8 after
   final best incl. full87 branch; §2.41.1
   un-narrowed warning stands.
7. 637MB neither verified nor dump bound,
   recompute OWED; cite section only (line
   numbers shift on insertion). Referents
   split: §2.5.18 637MB is 87-track raw upper
   bound, 3-track calibration separately
   unmeasured same sentence (co-location is
   not same referent, §2.56.7 overcorrection
   corrected); intro:31/§1:87/§2.6.23:276
   "(~637 MB raw bound)" attaches to 3-track;
   §2.7 raw only, §3 Sequencing 3-track
   without 637MB. §4 probe omission + broader
   §3/§4 omissions §2.50.8/§2.51.7 stand.
   PLAN/ROADMAP divergences stand: PLAN omits
   DP-delta-exact, §2.7f closed waves 38-42
   vs §4 38-41, §2.7g partially-frozen stale,
   ROADMAP omits kinds 3+5/queue sequencing.
   Subset footer non-exhaustive: §2.7a/
   derivation/layout/check/table/probe/
   calibration/coined/excerpt-asserts/parse-
   87+33/expected-hash/queue/stage-table/
   §2.13.2 verification/D7+D4/D5 predecessors/
   attempt record/gate+pre-gate partition/
   identity slots/encoder-pin subset-source-
   timing/pre-gate mechanics/comparator/
   FORMAT corrections/relocation/union/
   canonicalisation + owner §2.7b/d/e/h open.
   Screen cannot run; no discharge claimed.

### 2.58 Wave-94 amendment: §2.57 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.57 and WAVE93/PLAN/
ROADMAP F7 summaries where they conflict
(§2.57 governed WAVE92 only, WAVE93 explicit
now); §2.35-§2.58 inside §3, relocation/scope-
restatement OWED. Header corrections: §2.14.3
meta-consistency formulas are PINNED, not owed
(§2.57 header wrong); §2.13.3/§2.14.6 owed;
§2.13.1-2/§2.14.1-2/4-5 pinned capture/assert/
DP. Pinned-vs-owed binary oversimplified:
§2.33.4/§2.34.5 identity slots and §2.31.4
frozen-five are pinned-fields + owed-remainder
(equality/scope/domain/slot-by-slot), §2.25.2
header slots coined, derivation owed.
"§2.12.1/2/4/5/6 relevance unaddressed"
overbroad: §2.12.6 in §2.54.1, §2.12.2 via
§2.13.2, §2.12.5 in item 3/6 lineage; only
header-list classification unaddressed.
Queue/blocker origins also §2.41.1 ("both
blocker and queue"); calibration selection
rule pinned vs selected/replaced IDs underived,
dump fields pinned vs dump-calibration
identity unpinned (§2.50 header). Enumeration/
restatement OWED; queue-vs-blocker-vs-
distinct-object unresolved, double-count risk.
1. Bucket §2.57.1 falsy-file claim wrong: if
   performer/artist falsy/absent and file is
   0/None/False/[]/{} it IS selected and crashes
   strip tools/corpus_splits.py:18 (strip only
   :18, not :27); empty-string file hashes to
   key "" :28. Also: top-level manifest
   non-dict crashes .get :26; tracks float/bool
   crash :26; dict file unhashable :28;
   hashable non-string file coerced to JSON
   keys "null"/"true"/"1"/"1.5", mixed int/str
   keys crash json.dump(sort_keys=True) :29;
   json.load accepts NaN/Infinity and duplicate
   keys last-wins silently ("invalid-JSON
   crash" overbroad); output performer :28 raw
   case/whitespace vs bucket strip+lower :18;
   lone-surrogate crash also selected artist/
   file, surrogate file key with valid performer
   does not crash (ensure_ascii escapes).
   §2.57.1 remainder stands; PLAN/ROADMAP
   self-include §2.58 after wave-94 sweep;
   union restatement OWED.
2. Comparator union/scoping §2.57.2 stands and
   binds item 7 below (summary-scoped omission
   claims only; circularity present-tense,
   §2.58 same). WAVE audits plural
   non-exhaustive; "FORMAT owed only"
   misleading stands.
3. Gate partition §2.57.3 corrected: §2.32.3
   partition was REPLACED (§2.50.3: partition
   owed only §2.33.2 remainder as narrowed
   §2.34.3, "do not resurrect", reaffirmed
   §2.52.3); §2.57.3 resurrecting §2.32.3/
   §2.47.3/§2.49.3 listings superseded on this
   point. Pre-gate/preflight split, narrowed/
   widened, encoder-pin sources/subset-source-
   timing OWED §2.57.3 otherwise stand.
4. wav.cpp §2.57.4 alias mod classes stand
   (bits {8,16,24,32} mod 256 to 65312,
   channels 1-8 mod 256 to 65288). Trailing-<8
   return also needs >=44-byte header
   core/src/wav.cpp:32-34, frame alignment :73
   under truncated channels/bits :71-73 (alias
   pass :67-70 is not return), valid format/
   sub-format every fmt :51-57. Duplicate
   fmt/data last-wins qualified: later invalid
   fmt throws, only last data alignment
   checked, stale mask extensible-then-plain.
   Exception observability includes allocation
   failure planar.assign :75. Write-side:
   write_wav bits 9-15/17-23/25-31 :96,109,
   112-122 emits bits/8 payload bytes/sample
   under header declaring those bits; read_wav
   rejects stored bits outside {8,16,24,32}
   :68-70 (§2.57.4 was read-only).
5. benchmark.py §2.57.5 stands plus:
   sample_rate returned unvalidated, byte_rate/
   block_align discarded unvalidated :38-47;
   zero-frame division :114 and bits KeyError
   :62 are inside per-codec try, recorded
   {"error":...} :96,118-119, not fatal (bits
   KeyError ffmpeg path only, not flitz);
   wav_pcm_info :93 is OUTSIDE that try, its
   raises abort whole run; exactly-12B RIFF/
   WAVE raises missing fmt/data :43-44, not
   <12B raise; duplicate last-wins not fully
   order-independent (later partial fmt throws,
   over-long chunk jump :42 can skip later
   duplicates; partial-fmt throw covers
   declared length <16 even when bytes follow,
   sliced body :37-39).
6. Timing §2.57.6 corrected: §2.23.5 before
   recording pre_gate=true is pinned; §2.24.5
   only lists recording location/timing-vs-
   full87 OWED (effort e8), imposes no
   before-recording; §2.22.2 timing-vs-full87
   and §2.32.8 after-final-best are owed
   questions, not pins; §2.34.8 e-null timing
   omitted §2.57.6, restored. §2.34.8 recording/
   consequence/owner values owed mechanics,
   separated from timing. §2.41.1 un-narrowed
   warning stands.
7. 637MB neither verified nor dump bound,
   recompute OWED. Referents §2.57.7 incomplete:
   also §3 Denominators "dump size vs approx.
   637 MB raw bound" (neither 3-track nor
   87-track explicit) and §4 dump calibration
   without 637MB; §2.5.18 87-track attribution
   is contextual derivation, not explicit in
   that sentence; "cite section only" then
   citing intro/§1/§2.6.23 lines was self-
   contradictory, section cites govern.
   Omission claims summary-scoped per item 2:
   ROADMAP kinds 3+5/queue omission is F7
   summary only (queue sequencing ROADMAP
   ranked-queue lines exist), PLAN DP-delta-
   exact omission PLAN summary only; §2.7f
   closed 38-42 vs §4 38-41 is scope difference
   (wave-42 accounting), not plain divergence.
   Subset footer non-exhaustive: §2.7a/
   derivation/layout/check/table/probe/
   calibration/coined/excerpt-asserts/parse-
   87+33/expected-hash/queue/stage-table/
   §2.13.2 verification/D7+D4/D5 predecessors/
   attempt record/gate+pre-gate partition/
   identity slots/encoder-pin subset-source-
   timing/pre-gate mechanics/comparator/
   FORMAT corrections/relocation/union/
   canonicalisation + owner §2.7b/d/e/h open.
   Screen cannot run; no discharge claimed.

### 2.59 Wave-95 amendment: §2.58 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.58 and WAVE94/PLAN/
ROADMAP F7 summaries where they conflict;
§2.35-§2.59 inside §3, relocation/scope-
restatement OWED. Header corrections: §2.58
"§2.12.6 in §2.54.1" wrong (§2.54.1 cites
§2.11.5/§2.20.1; §2.12.6 in §2.55.1/§2.52.1/
§2.21.1); §2.12.1 addressed §2.18/§2.19,
§2.12.2 via §2.13.2, §2.12.5 via §2.21.2,
§2.12.4 relevance still unaddressed (only its
definition cites it), header-list
classification owed. Pinned/owed binary in
§2.58 header itself oversimplified: §2.14.4
leaves entropy-offset encoding owed, §2.13.2
pinned spec execution owed/not run, §2.13.3
inventory partly pinned §2.14.3/§2.14.5,
§2.14.6 claimed closed §2.15 with layout NOT
discharged — pinned-fields + owed-remainder.
Queue origin not §2.41.1 (restates §2.38.2+§3;
quote inexact); calibration selection-rule
pinning §2.52 header, not §2.50 header, which
also leaves calibration execution owed.
1. Bucket: unhashable/coerced-key cases need
   valid string performer/artist selected
   (RHS split_for evaluates before subscript;
   falsy performer strip-crashes :18 first);
   NaN/Infinity file keys coerce
   "NaN"/"Infinity" at dump; True/1/1.0 file
   keys collide/overwrite in out before dump.
2. Gate partition: §2.52.3 adds b/d equality/
   change rules, e/h filled-at-screen
   must-not-change, arm definition outside
   markers pinned; remainder wider than
   §2.58 item 3 stated.
3. wav write-side unreadable-output set wider:
   bits 0-7 (0 B/sample) and 33-39 (4 B) also
   under read-rejected headers, bits >=40
   shift-UB; channels 0/9-255 written, rejected
   on read. Duplicate-chunk: any later chunk
   overrun throws; later fmt chunk_len<16 /
   extensible <40 throw.
4. benchmark unvalidated list adds audio_format
   (discarded :45 with byte_rate/block_align;
   channels/bits returned unvalidated);
   zero-frame division / bits KeyError
   conditional on encode (KeyError: ffmpeg
   encode) succeeding; partial-fmt throw also
   declared >=16 truncated by EOF;
   wav_pcm_info(decoded) inside try (raises
   recorded), unlike wav_pcm_info(original).
5. Timing: §2.23.5 before-recording is
   [COINED], ratification owed (§2.24.5), not
   plain pinned; §2.24.5 owed list in full
   (recording location, stage value, arm
   selection, timing vs full87, parent chain,
   owner-d applicability, blocked/failed
   emission), not only two items; §2.21.2
   frozen-before-stage stands; §2.34.8 effort
   conflict (e8 pinned vs effort owed)
   restored.
6. Omissions: ROADMAP kinds 3+5 absence is
   whole-document, PLAN DP-delta/meta.depth
   naming whole-document (grep), not
   summary-only; queue omission summary-only.
   637MB referents add §2.7 anchors "~159M
   channel-samples / ~637 MB int32 (§2.5 item
   18)"; §2.57.7 "§2.7 raw only" was wrong.
   Screen cannot run; §2.7a/derivation/layout/
   check/table/probe/calibration/coined/
   excerpt-asserts/parse-87+33/expected-hash/
   queue/stage-table/identity-slots/encoder-
   pin/pre-gate/comparator/FORMAT/relocation/
   union/canonicalisation + owner §2.7b/d/e/h
   open (non-exhaustive); no discharge claimed.

### 2.60 Wave-96 amendment: §2.59 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.59 and WAVE95/PLAN/
ROADMAP F7 summaries and pre-amendment §3/§4
where they conflict; prior governs-lists stand;
§2.35-§2.60 inside §3, relocation/scope-
restatement OWED; PLAN/ROADMAP self-include
§2.60 after sweep, circularity present-tense.
Audit-point only, not a pin: held-out 25/33
verified partial, pin 2c671d4 pre-h48, not a
total; CI cd5d2f1 run 51478324711 in_progress
NOT green, last exact-head success 7b6ca9c
run 51463466174 (that head only).
Header corrections: §2.59 governs-scope stale
(WAVE94 only; WAVE95/PLAN/ROADMAP paraphrases
ungoverned, now governed above). §2.12.2 also
§2.13.1/§2.14.1-2, not only §2.13.2; §2.12.5
also §2.20.2, §2.21.2 covers owner-e part only,
not whole owner-null/h-FTO mapping; §2.12.4
relevance still unaddressed, header-list
classification owed. Entropy-offset encoding
pinned §2.15.4/§2.17.2, not owed as encoding
(§2.59 phrasing muddled this); layout discharge
owed (§2.15 closed/discharged claim narrowed
§2.16/§2.17); §2.13.3 inventory partly pinned
beyond §2.14.3/§2.14.5. Queue: §2.38.2+§3 queue
predecessor distinguished from screen blockers;
both-claim originates §2.41.1 mis-citing
§2.38.2, blocker identity unproven §2.42.2,
queue-vs-blocker-vs-distinct-object unresolved,
double-count risk; §2.59 "restates §2.38.2+§3"
erased §2.42.2. Calibration rule pinned §2.51
header, restated §2.52, fuller §2.53 as amended
§2.21.1/§2.22.1; execution owed §2.50-§2.53
alike, does not distinguish §2.50.
1. Bucket §2.59.1 stands plus: performer/artist
   must be truthy encodable string (lone-
   surrogate encode / truthy-non-string strip
   crash tools/corpus_splits.py:18 before file
   key); -Infinity key coerces "-Infinity";
   repeated NaN keys distinct, duplicate "NaN"
   JSON keys, NaN+str sort_keys crash :29;
   0/False/0.0 collide as True/1/1.0, first key
   retained fixes JSON spelling (order-dependent).
2. Gate: e/h filled-at-screen must-not-change
   is value-conditional (§2.34.3/§2.52.3),
   omitted §2.59; arm definition outside markers
   is equality-insufficiency warning, not pinned
   (§2.59 overstated); b/d equality/change rules
   themselves owed; pre-gate + encoder-pin
   remainder §2.52.3 restored.
3. wav: bits>=40 shift-UB only on accessed
   in-bounds sample (frames>0, channels>0,
   planar in-bounds, core/src/wav.cpp:112-122);
   no-access header returned, read-rejected
   :67-70 (§2.59 regressed §2.41.6/§2.52.4
   conditionality). Bits 0-7/33-39, channels
   9-255 output only if write completes (planar
   OOB :112-114 otherwise); channels 0 accesses
   nothing. Duplicate throws: encountered
   full-header chunks only, trailing <8 ignored
   :40, overrun any chunk :43-44, fmt<16 :46,
   extensible<40 iff format 0xFFFE :51-52, bad
   format/sub-format :55-57 (omitted §2.59).
4. benchmark: partial-fmt throw iff sliced body
   <16 (tools/benchmark.py:37-39); declared>=16
   truncated to >=16 sliced bytes silent (§2.59
   unqualified wrong). Zero-frame division after
   flitz encode+decode+decoded-hash, not encode
   alone; bits KeyError after ffmpeg encode,
   before decode. audio_format discard
   §2.33.1/§2.38.3, not new. wav_pcm_info(decoded)
   flitz-branch only, hash only compared;
   original outside try stands.
5. Timing §2.59.5 stands plus: §2.24.5 recording
   location scopes unit/comparison/denominator/
   consequence, and effort e8 not reopened there
   vs §2.34.8 effort conflict -- reconcile OWED.
   §2.22.2 vs-full87, §2.32.8 after-final-best,
   §2.34.8 e-null timing (§2.58.6) stand.
6. Omissions: PLAN DP-delta/meta.depth absence
   naming-only (DP verification PLAN item 5,
   DP delta ROADMAP F7 summary); ROADMAP kinds
   3+5 literal absence whole-document, pointer
   to PLAN item 5; queue omission summary-only.
   637MB referents non-exhaustive: intro/§1/
   §2.5.18/§2.6.23 3-track-attached, §2.7 anchor
   raw only, §3 Denominators neither explicit;
   §2.57.7 already named §2.7, §2.59 "was wrong"
   itself wrong on that reading; neither verified
   nor dump bound, recompute OWED. §3/§4
   omissions stand. Screen cannot run;
   §2.7a/derivation/layout/check/table/probe/
   calibration/coined/excerpt-asserts/parse-87+33/
   expected-hash/queue/stage-table/§2.13.2
   verification/D7+D4/D5 predecessors/attempt
   record/gate+pre-gate partition/identity slots/
   encoder-pin subset-source-timing/pre-gate
   mechanics/comparator/FORMAT/relocation/union/
   canonicalisation + owner §2.7b/d/e/h open
   (non-exhaustive; §2.59 footer dropped several,
   restored); no discharge claimed.

### 2.61 Wave-97 amendment: §2.60 corrections

Docs-only; screen/gate cannot run, no ratio
claim. Governs over §2.60 and WAVE96/PLAN/
ROADMAP F7 summaries and pre-amendment §3/§4
where they conflict; prior governs-lists stand;
§2.35-§2.61 inside §3, relocation/scope-
restatement OWED; PLAN/ROADMAP self-include
§2.61 after sweep, circularity present-tense.
Audit-point only, not a pin: held-out 25/33
verified partial, pin 2c671d4 pre-h48, not a
total; CI 66b7428 run 51483383215 in_progress
NOT green, cd5d2f1 run 51478324711 cancelled
(superseded), last exact-head success 7b6ca9c
run 51463466174 (that head only).
Corrections (rest of §2.60 verified stands):
4. benchmark §2.60.4 qualified: partial-fmt
   throw iff an encountered fmt chunk's sliced
   body <16 (tools/benchmark.py:37-39; earlier
   over-long chunk jump :42 can skip it,
   §2.42.3). Zero-frame division :114 is
   per-codec-branch: flitz branch after
   encode+decode+decoded-hash, ffmpeg branches
   after ffmpeg encode+decode+hash if reached;
   inside per-codec try, recorded {"error":...}
   :96,118-119, not fatal (§2.58.5 restored);
   not conditioned on flitz success. §2.60.4
   universal flitz-only sequencing was wrong.
6. 637MB referents §2.60.6 corrected:
   intro/§1/§2.6.23 "(~637 MB raw bound)"
   attaches to 3-track; §2.5.18 is 87-track
   raw upper bound, 3-track calibration
   separately unmeasured same sentence (§2.57.7
   split restored; §2.60 lumping §2.5.18 as
   3-track-attached retracted); §2.7 anchor raw
   only, §3 Denominators neither explicit;
   neither verified nor dump bound, recompute
   OWED. ROADMAP pointer is to PLAN ranked
   queue generally (ROADMAP:36), not item 5
   specifically; kinds 3+5 in PLAN item 5,
   literal absence in ROADMAP whole-document
   stands. Screen cannot run; §2.7a/derivation/
   layout/check/table/probe/calibration/coined/
   excerpt-asserts/parse-87+33/expected-hash/
   queue/stage-table/§2.13.2 verification/
   D7+D4/D5 predecessors/attempt record/
   gate+pre-gate partition/identity slots/
   encoder-pin subset-source-timing/pre-gate
   mechanics/comparator/FORMAT/relocation/
   union/canonicalisation + owner §2.7b/d/e/h
   open (non-exhaustive); no discharge claimed.

### A/B and the status of B
- A/B rule frozen §2.9.3 (split-hash buckets A 60-69,
  B 70-79, performer-disjoint, no re-roll; 43/44
  targets retired wave 44); lists/counts/hash are
  derived once, pre-dump, by applying that rule.
- B is the screen/kill population and is
  **selection-contaminated** [W22:115]; not a
  confirmation headline; no confirmatory claim from B or
  the full-87 rerun. Only confirmatory number: one-shot
  frozen-33 e8 exact trial. Role of A frozen wave 38
  (§2.7f): diagnostics-only, A/B separate never pooled,
  per-track delta/win-loss; A decides nothing outside
  the §2.7g full-87 branch, where A bytes are pooled
  and can flip passing/best.

### Arms
- Frozen waves 38-41 — §2.7f arm table (Off denominator /
  F7-only / F1-only / F1+F7, add-lambda relation,
  best = max saved bytes among B-passing arms) +
  forced/global-alpha + nested accounting +
  inheritance two-pass (wave-42 scope pins).
  Screen still cannot run (§2.7a + owner
  §2.7b/d/e/h open; §2.9 wave-44 mechanics pins).
  Each arm
  reported forced (diagnostic) and exact-admitted
  [W19:61-63]; combined interaction measured in bytes,
  never by adding percentages [W19:78-80].

### Denominators and reporting
- Primary: aggregate `saving_pct` (§2.1) over aggregate
  excerpt-file bytes (§2.6 item 19), same
  tracks/effort/pin; per-track `delta_bytes` alongside.
  Crop percentages never quoted as full-track.
- Report runtime/memory/dump size vs approx. 637 MB raw
  bound; encoder cost per eligible leaf vs cap still
  OPEN (§2.7b). Decoder cost zero: encoder-only.
- Exact-arm per-track regression with all asserts
  passing is a valid negative (wave-42 item-9
  disposition, §2.9.7); only assert failure halts.

### Gates / kill
- Per-arm kill `saving_pct < +0.02%` whole-file exact on
  B; at most one full-87 selection-contaminated
  anti-false-kill rerun (applies only when no arm passes
  on B, §2.7f; automatic trigger §2.9.3).
- Integrate iff best passing arm `saving_pct >= +0.02%`
  exact on frozen-33 at e8, zero format/decoder change;
  PLAN format-lane gates inapplicable (B14-class). No
  re-selection after frozen-33 touch.

### Sequencing
0. Import (wave 30), generic prior-art check + manifest
   verification (wave 32, §2.8, not a legal FTO opinion;
   A/B rule frozen §2.9.3, lists/hash underived).
1. Freeze §2.7 OPEN items blocking each stage.
2. Heavy order: held-out runner, inheritance verdict,
   AI gate, D7+D4, D5 verdict,
   3-track dump calibration (after D5 verdict, wave-30
   queue decision; must not displace D7/D4), F7/F1 screen
   e6 validation-87 (queue 5, before E2 S7; E2 S7 waits
   for screen verdict, wave-30 decision). One heavy job
   at a time; never change a runner binary mid-run.
3. Best passing arm only: one-shot frozen-33 e8 trial.
   Integration separate iff §2.6 item 22 met.

## 4. Bottom line

F7/F1 items 1-15 are imported into §2/§3 (wave 30;
WAVE19 draft as amended by WAVE22 ratification of item 15
and its frozen gaps); the screen is queued after D7+D4 +
D5 verdict + dump calibration (queue position 5, after
D5, before E2 S7-S10). §2.7f closed waves 38-41
(arm/best-arm rules are the decision surface;
forced/global-alpha/nested/D_bits diagnostics
report-only); §2.9 wave-44 mechanics pins close
§2.7c/g mechanics and §2.7b/d reporting mechanics;
remaining §2.7a + owner §2.7b/d/e/h. Next steps are freezing the §2.7
OPEN items and probe-header freeze (generic prior-art
check + manifest verification done wave 32, §2.8,
not a legal FTO opinion) — not code.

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
done-flag/DP recording remain; S7 waits for the F7/F1
screen verdict, wave-30 queue decision).
