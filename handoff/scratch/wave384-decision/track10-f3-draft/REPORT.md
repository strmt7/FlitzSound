# Track 10 — F3 amendment draft (wave384, 2026-12-30, scratch only)

Decision: Track 4 (amend RAM floors via freeze F3, execute
locally). Independent review: SIGN OFF WITH REQUIRED FIXES
R1–R6 (`../track4-review/REPORT.md`); all six incorporated
below. Nothing landed, repo working tree untouched (head
`feda993`, only the two known untracked files), no stage
executed, no held-out audio/dumps read. Patch drafted and
verified in a throwaway `git archive feda993` copy.

Deliverables in this directory:
- `f3-freeze.patch` — the minimal F3 freeze patch
  (5 files, +328/−20; protocol/checklist text dominates).
- `make_patch.py` — asserted edit script for the code
  files (protocol/checklist appends are in the patch).
- `REPORT.md` — this report.

## F3 floors

| Invocation | F2 floor | F3 floor | Measured (precalib a1 bf0b415 meta) |
|---|---|---|---|
| compile | 2 GiB | **1.25 GiB** = `5*GIB//4` = 1,342,177,280 B | 817,452 KiB, proc_poll:10, n=1 |
| precalib probe | 2 GiB | **1 GiB** | 33,196 KiB |
| calib3 probe | 2 GiB | **1 GiB** | probe class 33,196 KiB |
| validator | 1 GiB | 1 GiB unchanged | **unmeasured** (R5) |
| calib3 analyzer | 1 GiB | 1 GiB unchanged | 27,204 KiB |
| gate/topk8 probe+analyzer | max(1 GiB, 4× calib RSS) | unchanged formula | — |
| dry-run refusal/report | 2 GiB | compile floor 1.25 GiB | — |

GAP-3 F sustained sampling (5×30 s, fresh confirmation
after below-floor drop) retained at F3 floors;
gate-floor-(a) 2 GiB hold revoked; GAP-10 A retained.
Hypothesis, gate/kill arithmetic, population,
denominators, accounting, disclosures, attempt
accounting unchanged — stated explicitly in the protocol
amendment. No gate reading exists.

## Every encoding location found (feda993) and disposition

Wrapper `tools/inherit_form2_wrapper.py` — all nine
`2 * GIB` sites (R2), now zero occurrences:
1. :2607 compile (held-out pre-invocation) → COMPILE_FLOOR_BYTES
2. :2608 calib3 probe_floor → PROBE_FLOOR_BYTES
3. :2676 compile (held-out, post-attempt) → COMPILE
4. :3732 compile (precalib pre-invocation) → COMPILE
5. :3733 precalib probe → PROBE
6. :3805 compile (precalib, post-synthetic) → COMPILE
7. :3820 precalib probe (post-compile) → PROBE
8. :3925 dry-run refusal `< 2*GIB` → `< COMPILE_FLOOR_BYTES`
9. :3931 dry-run `compile_floor_bytes: 2*GIB` → COMPILE_FLOOR_BYTES
Plus: docstring floors :17–18 and precalib docstring
:3660 updated; new constants `COMPILE_FLOOR_BYTES =
5 * GIB // 4`, `PROBE_FLOOR_BYTES = GIB` beside `GIB`
(:2137); pin line :79 `bf0b415…` → `None` (freeze state);
validator floor :2559 `GIB`, analyzer :2611, gate formula
:2221–22 untouched. Remaining "2 GiB" strings in wrapper
are the F3 header's historical "2 GiB ->" note only.

Protocol `docs/INHERIT_FORM2_PROTOCOL.md`: historical
floor statements (:48, :76–77, :182, :337–340, :416–417,
:558, :783–784, :828, wave-191 pins :3954/:3974–75/
:4002/:4013/:4021, F2 record :4078/:4084–85/:4308–09,
pin-mechanics :4315–19) left as history; appended
wave-384 F3 section supersedes where in conflict,
recording provenance, floors, justification, R3–R6
caveats, RAM-history feasibility, supersession/re-pin
sequence, fallback, sign-off status. GAP-3/GAP-10 do not
appear in the repo text (external operator procedure);
F3 section records both dispositions so the record
stands alone.

Checklist checker `tools/inherit_form2_checklist_check.py`
(R1): :290–291 `"2 * GIB" in wrapper and "MemAvailable ≥
2 GiB" in sec` → asserts F3 constants + F3 protocol text;
:315 hardcoded 2 GiB blocker → F3 floors blocker; new
floor constants added to `_CRITICAL_GLOBALS` (rebinding
guard, wave203 pattern). Comment :30 mentioning `2 * GIB`
is historical explanation, left.

Checklist doc `docs/INHERIT_FORM2_CHECKLIST_W193.md`
(R1): current-state 2 GiB lines (:31, :74, :103–106,
:132, :173, :237) superseded by appended wave-384 status
note (mirrors wave-296 note pattern; historical entries
unchanged), including idle-window/RAM-history note.

Synthetic test `tools/inherit_form2_wrapper_test.py`:
see test impact below. No floor encodings in
`inherit_form2_precalib_stage.py`,
`inherit_extended_analyze.py`, `inherit_synthetic_logic_test.py`,
or CI (`.github/workflows/ci.yml:127–129` runs py_compile
+ wrapper test + checklist checker — both updated files
are exactly what CI runs). `docs/AI_CORPUS449_FREEZE.md:826`
2 GiB is the ai449 launch rule, out of F3 scope, untouched.
Wave audit docs are history, untouched.

## R1–R6 incorporation

- R1: checklist checker + checklist doc updated (above).
- R2: all 9 wrapper sites enumerated/amended incl.
  dry-run; docstrings updated.
- R3: protocol records pin-mechanics as Muse decision
  under Greg's 2026-12-30 delegation, Greg's confirmation
  of the coordinator-landed rule historically unrecorded,
  explicitly not Greg ratification; gate-floor-(a)
  recorded as Greg's own 2026-12-28 choice revoked by
  Muse under delegation, plainly as revocation.
- R4: mid-stage balloon re-inflation OOM risk disclosed
  in protocol; MemAvailable + swap before AND after each
  stage in verdict record; no parallel tracks whole
  execution window.
- R5: validator RSS unmeasured stated; 1 GiB floor
  justified as unchanged/conservative, not
  measured-justified; amendment does not claim otherwise.
- R6: compile RSS cited n=1, proc_poll:10 overcount +
  missed-peak properties, not a bound; same TU/flags/
  compiler + stop-if->~1 GiB rerun rule stated.
- RAM history: 1.25 GiB criterion 9/52 waves, 1 GiB
  17/52, none at 1.25 GiB waves372–383, sampled under
  parallel load → idle execution window in protocol
  feasibility paragraph, checklist note, and runbook.

## Synthetic test impact

Existing tests encode floors only via mem=0 refusals and
4 GiB pass (test :288, :486, :608–612) — floor-value
agnostic, still pass. Added assertions (both pin states):
exact `COMPILE_FLOOR_BYTES == 5*(1<<30)//4`,
`PROBE_FLOOR_BYTES == 1<<30`, `gate_floor_bytes(0) ==
1<<30`; dry-run refuses 1 B below compile floor, passes
exactly at it. Verified in throwaway copy:
- pin `None` (freeze): wrapper test PASS 94 checks
  (91 before + 3 F3); checklist checker 25/25, 4 blockers
  (pin unfilled, F3 RAM environment, precalib, sign-off).
- pin-filled simulation (dummy SHA): wrapper test PASS
  94; checker 25/25, 3 blockers. Pin restored to `None`
  in patch.
- One checker string initially mismatched protocol
  wording ("precalib/calib probe" vs separate lines);
  caught by running the checker, fixed, re-verified.
- `git apply --check` against fresh `git archive feda993`:
  OK; applied copy checker 25/25. Repo tree untouched.

## Execution runbook (post-landing, from Track 4 + review)

1. Land F3 freeze commit (main only, this patch, floors
   only — no bundled fail-open fixes).
2. Scoped independent diff inspection before pin-fill
   (review signed the decision, not this diff); record
   sign-off in protocol F3 section.
3. Exact-head CI success on F3 (whole-workflow conclusion).
4. Pin-fill sole commit (pin line `None` → F3 SHA);
   remote main-only verified.
5. Idle execution window from here: no parallel/supervision
   scratch tracks. Dry-run rc0; remove old
   `inherit-form2-bf0b415` binary; stale lock removed only
   after PID-dead recheck.
6. Precalib rerun under sustained GAP-3 F at 1.25 GiB
   (5×30 s ≥1,310,720 KiB); artefacts committed; stop and
   re-justify if compile RSS > ~1 GiB. Record
   MemAvailable/swap before/after.
7. Calib3-a1 under sustained ≥1 GiB (fresh confirmation
   after any below-floor drop); extrapolation >4 h stops;
   gate-topk3 at max(1 GiB, 4× calib RSS) fresh
   confirmation; topk8 only on integer near-miss.
   MemAvailable/swap before/after each stage.
8. Verdict record: attempt history (wave320 interruption,
   F/F2 supersession), floors/observed per invocation,
   five disclosures verbatim + absent-field disclosure,
   GAP-10 A append post-final-stage, artefacts committed,
   exact-head CI before any green claim. Freeze lifts on
   verdict (pass or kill).
Fallback (pre-decided): sustained 1.25 GiB unreachable
48 h after pin-fill → compile floor 1.1 GiB by same
amendment pattern, not CI/abandonment. No release/tag.
