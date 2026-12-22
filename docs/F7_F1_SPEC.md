# F7+F1 screen spec (prose-design only; nothing measured)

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
selection-contaminated, frozen-33 only confirmatory; A/B counts
verified vs manifest and frozen in the probe header pre-dump.
Sequencing is likewise corrected by WAVE22: the screen runs
only after D7+D4, the D5 verdict (queue position 5,
before E2), plus a 3-track dump calibration (~637 MB raw
bound; expected ceiling <= 0.10%; must not displace D7/D4) —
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
  3-track dump calibration (~637 MB raw bound; expected ceiling <= 0.10%;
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
   `(G + alpha * tr(G)/p * I) a = g` [W19:52]. Definitions
   of `G`, `g`, and `p` are not stated in WAVE19/WAVE22
   [OPEN, §2.7].
3. Alpha menu, per leaf, exact-admitted:
   `{0, 1e-5, 3e-5, 1e-4, 3e-4, 1e-3, 3e-3, 1e-2, 3e-2,
   1e-1}` (10 values). Global-alpha is diagnostic only
   [W19:52-54]. How this per-leaf menu relates to the
   screen arms is not defined [OPEN, §2.7].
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
   `sigma_hat` from MAD, fixed; L1 dropped in v1
   [W19:59]. The MAD estimator details (residual
   population, consistency constant, zero-MAD handling)
   and the Huber IRLS weight update are not stated
   [OPEN, §2.7]. "Entropy-loss" is not defined beyond
   this robust loss in WAVE19/WAVE22.
7. IRLS: at most 10 iterations, fail-closed to the
   incumbent [W19:60]. Initialisation, convergence rule,
   singular-Gram / stability safeguards, and arithmetic
   precision are not stated [OPEN, §2.7].
8. Quantisation: incumbent order and shift retained;
   exact size evaluated post-quantisation only
   [W19:60-61; W22:110-111]. Post-quantisation rejection
   on L1/width bounds applies [W22:110-111], but the
   numeric bound values and the coefficient rounding rule
   are not stated in WAVE19/WAVE22 [OPEN, §2.7].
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
    stated [OPEN, §2.7].
13. Efforts: screen at e6, gate at e8 [W19:58]. The
    e6-to-e8 transfer rule is not frozen [OPEN, §2.7].

### 2.5 Population, crops, dump

14. Screen population: validation 87, performer-disjoint
    A/B halves by a frozen hash rule; A = 43 tracks / 33
    performers, B = 44 tracks / 31 performers
    (manifest-derived); track list and hash frozen in the
    probe header, no re-roll [W19:64-66]. A/B counts are
    verified against the manifest and frozen in the probe
    header pre-dump [W22:115-116]. The hash rule itself
    (algorithm, input string, seed) and the track lists
    are not in WAVE19/WAVE22 [OPEN until manifest
    verification freezes them].
15. **B is selection-contaminated; frozen-33 is the only
    confirmatory population** [W22:115]. This supersedes
    the WAVE19 draft "headline = B" [W19:66] and the
    former §3 "headline = confirmation half" mechanics:
    B is the screen/kill population, not a confirmation
    headline. No held-out-33 data at screen stage.
16. Frozen-33 is assumed a subset of heldout-118 by
    construction; the identity mapping needs manifest
    verification before the gate. F7/F1 touches frozen-33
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
    only [W19:81-83]. The exact trigger/decision rule
    for that rerun is not stated [OPEN, §2.7].
22. Gate: the best passing arm touches frozen-33 once at
    e8; integrate iff frozen-33 exact
    `saving_pct >= +0.02%` with zero format/decoder
    change [W19:83-84; W22:108-110]. A failed frozen-33
    trial is reported as-is; no re-selection afterwards.
23. Sequencing: screen only after D7+D4 and the D5
    verdict (queue position 5, after D5, before E2),
    plus a 3-track dump calibration (approx. 637 MB raw
    bound; expected ceiling <= 0.10%; must not displace
    D7/D4); one heavy job at a time [W22:117-118;
    header]. Baseline includes surviving D5 in its
    then-current state, identically in all arms [W25, §4].
    Generic prior-art check (generic Huber/IRLS,
    ridge/shrinkage; clean-room, no originality claim)
    done wave 32 (§2.8); formal-FTO gating decision open.

### 2.7 OPEN items (blocking; no sourced value — do not invent)

a. **Baseline re-pin post-D5.** Rule frozen, pin does not
   exist yet; WAVE19 "post-h64-verdict pin" superseded.
   Invalidation rule frozen wave 33: any encoder-affecting
   change (code, tables, effort/portfolio parameters)
   after dumps invalidates dump + screen; re-dump on the
   new pin. Docs-only changes do not. Pin itself closes
   only when D7+D4+D5 verdicts are recorded and the exact
   head/binary is named.
b. **Encoder-cost cap.** No value/metric/hardware stated
   [W19:87-88]. Cost driver: up to 10 alpha × up to 10
   IRLS iterations per eligible leaf, exact-evaluated
   post-quantisation.
c. **IRLS numerics.** Initialisation, Huber weight
   update, MAD/sigma_hat definition, convergence,
   singular-Gram/stability safeguards, precision,
   G/g/p definitions, rounding rule, numeric L1/width
   bounds all unstated. Only delta, ≤10 iterations,
   fail-closed, post-quantisation exact are frozen.
   Frozen wave 33 from shipped code: G/g/p/rows/signal/
   history per the OLS/B14 gain-trend paths; quantisation
   llround, |scaled| <= 2^20, combined L1 <=
   min(64<<shift, 2^22) (encoder bound, stricter than the
   decoder's); double precision, partial-pivot solve,
   pivot < 1e-18 fails closed; kind/order/shift/cascade
   retained, identical-coefficient variants dropped.
   Still open: menu alpha vs shipped
   lambda = tr(G)/p*1e-7 + 1.0 (replace or add; alpha=0
   is not the incumbent fit), MAD population/constant/
   zero handling, sigma fixed vs updated, Huber weight
   update, initialisation, convergence.
d. **Calibration decision rule.** Which 3 tracks, what
   measured, what "ceiling <= 0.10%" ceilings, pass/fail
   to proceed: unstated.
e. **e6->e8 transfer.** Unstated beyond one-touch /
   no-re-selection [W19:87-88].
f. **Arm vs alpha-menu definition.** Arms never
   enumerated in W19/W22; former §3 arm list was
   PROPOSED, not imported as frozen. Unstated: F1-only
   ≙ alpha=0?, F7-only ≙ ridge OLS over menu?, role of
   A under per-leaf exact-admitted alpha (the B
   contamination mechanism), best-arm selection rule.
   Any reading is an inference requiring ratification.
g. Also unstated: A/B hash rule + track lists (obvious
   performer-hash variants do not reproduce 43/33,
   wave-33 check; rule must be chosen and lists frozen
   pre-dump, counts then derived — searching rules to
   hit the counts would be a re-roll), dump
   format/coverage, full-87 rerun trigger.
   Closed: frozen-33⊂heldout-118 (wave 32, §2.8);
   `len` unit = samples, crop = manifest excerpt native,
   kind-5 channel eligibility (wave 33, items 10/17).
h. Missing opens (wave 33): integration effort gate
   (cited as a §2.7 open in E2_DESIGN, absent here;
   B14 precedent effort >= 6, F7/F1 gate is e8 — e6+ vs
   e8+ undecided), done-flag set point/re-entry,
   alpha/arm tie-breaking, exact-evaluation count vs
   screened subset, formal-FTO gating (build vs release).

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

### A/B and the status of B
- A = 43 tracks / 33 performers, B = 44 / 31,
  performer-disjoint, frozen pre-dump, no re-roll.
- B is the screen/kill population and is
  **selection-contaminated** [W22:115]; not a
  confirmation headline; no confirmatory claim from B or
  the full-87 rerun. Only confirmatory number: one-shot
  frozen-33 e8 exact trial. Role of A OPEN (§2.7f); A
  numbers diagnostics only. [PROPOSED, not ratified:
  report A and B separately, never pooled, per-track
  delta and win/loss counts.]

### Arms
- Not frozen — §2.7f. Screen cannot run until arm
  enumeration + alpha-menu relation ratified. Each arm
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
- Any exact-arm per-track regression halts reading as
  accounting bug [W19:62-63].

### Gates / kill
- Per-arm kill `saving_pct < +0.02%` whole-file exact on
  B; at most one full-87 selection-contaminated
  anti-false-kill rerun (trigger OPEN).
- Integrate iff best passing arm `saving_pct >= +0.02%`
  exact on frozen-33 at e8, zero format/decoder change;
  PLAN format-lane gates inapplicable (B14-class). No
  re-selection after frozen-33 touch.

### Sequencing
0. Import (wave 30), generic prior-art check + manifest
   verification (wave 32, §2.8, not a legal FTO opinion;
   A/B rule/lists/hash still OPEN).
1. Freeze §2.7 OPEN items blocking each stage.
2. Heavy order: held-out runner, D7+D4, D5 verdict,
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
D5, before E2 S7-S10). Next steps are freezing the §2.7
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
