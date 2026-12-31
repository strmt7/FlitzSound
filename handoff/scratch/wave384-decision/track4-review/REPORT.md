# Track 4 review — independent scoped review of F3 decision (wave384, 2026-12-30)

Reviewer scope: Track 4 decision report, protocol
(`docs/INHERIT_FORM2_PROTOCOL.md`), wrapper
(`tools/inherit_form2_wrapper.py`), wave320 precalib artefacts
(`docs/corpus/inherit-form2-precalib-a1-bf0b415.*`), supervision
`ram_samples.txt` history, CI config. No repo edits, no stage
execution, no held-out audio/dumps read.

## VERDICT: SIGN OFF WITH REQUIRED FIXES

The decision — amend RAM floors via freeze F3 (compile
1.25 GiB, precalib/calib probe 1 GiB, validator/analyzer
1 GiB unchanged, gate max(1 GiB, 4× calib RSS) unchanged),
execute locally, do not wait / do not use CI / do not abandon —
is sound on the evidence. The required fixes below are about
diff completeness and honest recording, not about the floor
values. Landing F3 is gated on them, and the actual F3 diff
still needs the scoped diff inspection Track 4 step 2
prescribes before pin-fill (this review signs the decision,
not a diff that does not exist yet).

## Verified

1. **Measured RSS numbers are exact.** Precalib a1 meta
   (`attempt_valid=true`, pin bf0b415): compile
   `peak_rss_kib=817452` (`proc_poll:10`, wall 52.6 s),
   probe `33196` (`rusage_children`, 8.35 s), analyzer
   `27204`. Binary SHA-256 `3fd11e32…`, g++ 13.3.0, as
   Track 4 states. Safety factors recompute: 1.25 GiB /
   817,452 KiB = 1.64×; 1 GiB / 33,196 KiB ≈ 30×; current
   2 GiB calib-probe floor ≈ 60× probe RSS.
2. **Verdict bits are RAM-independent.** Protocol verdict is
   integer arithmetic (`incremental_bits*10000 >= 3*denom_bits`,
   near-miss band, topk8 once), with invalid-run criteria
   (exit codes, counts =105/3, header/primary/order
   violations =0, per-leaf rows = scored_usable = analyzer
   leaves, exact integer aggregate equality). Memory pressure
   can crash a stage (invalid attempt, disclosed, retryable)
   but cannot fabricate a pass through those checks.
   `wall_s` feeds only the 4 h extrapolation planning stop;
   slower calib makes it more conservative. Track 4's
   analysis here is correct and complete.
3. **Wrapper floor structure as described.** `need_compile`
   path (wrapper:2575, 2605–2611): compile floor checked only
   if compilation is needed; binding calib checks are
   validator ≥1 GiB (2559) and probe ≥2 GiB (2608);
   `gate_floor_bytes = max(GIB, 4*rss*1024)` (2221–2222).
   Calib3 as currently sequenced compiles nothing.
4. **CI rejection grounds hold.** Repo verified PUBLIC
   (`gh repo view`: visibility PUBLIC); `ci.yml` triggers
   are push/pull_request only, no `workflow_dispatch`,
   `permissions: contents: read`. Held-out dumps are not in
   the repo (working tree untracked: only stale lock +
   binary). Binary-SHA binding to the local precalib record
   is real (meta `binary_sha256`). Any one of the freeze,
   public-upload, and binary-binding grounds suffices; I did
   not independently verify the 48 KB secrets cap and it is
   not load-bearing.
5. **RAM history supports feasibility, not certainty.**
   Parsed 75 `ram_samples.txt` files (wave222–383); waves
   ≥321: 52 files. Five-consecutive-sample criterion met in:
   2 GiB — 1 wave ever in sample files (wave320; wave294
   predates sampler files); 1.25 GiB — 9/52 recent waves
   (340, 341, 345, 360, 361, 365, 368, 369, 371);
   1 GiB — 17/52. Caveats: no 1.25 GiB window in waves
   372–383, so precalib compile may still wait hours; and
   supervision samples were taken with parallel agents
   consuming RAM, so an idle execution window should do
   better than these frequencies. Track 4's "most post-reboot
   windows" is slightly optimistic; "roughly one wave in
   six recently, better when idle" is the honest statement.
   The 48 h → 1.1 GiB fallback (12/52 recent waves) is
   reasonable.
6. **Swap backstop exists**: SwapTotal 1,048,572 kB verified
   in `/proc/meminfo`.
7. **Hypothesis/gate/population/disclosures untouched** by
   the decision as specified: population 105, gate 0.03% /
   near-miss 0.02%, accounting, five disclosures, attempt
   accounting all explicitly carried. Nothing in the floor
   amendment logically touches them.

## Required fixes (gate F3 landing)

R1. **Diff scope is incomplete in Track 4 step 1.** It lists
    protocol + wrapper + synthetic tests. Two more surfaces
    encode the 2 GiB floor and will contradict or fail F3:
    - `tools/inherit_form2_checklist_check.py:290-291`
      asserts `"2 * GIB" in wrapper` and
      `"MemAvailable ≥ 2 GiB" in sec`, and line 315 hardcodes
      the 2 GiB blocker text. After F3 this checker fails or
      lies. It must be updated to assert the F3 floors.
    - `docs/INHERIT_FORM2_CHECKLIST_W193.md` current-state
      lines (31, 74, 103–104, 132, 173, 237) state the 2 GiB
      floor as current. Historical entries stay as history;
      current-state lines must be updated or explicitly
      superseded by the F3 record.
    Both are floors-only text; including them does not widen
    the review surface in kind.
R2. **Enumerate every wrapper floor site in the F3 diff.**
    There are 9 `2 * GIB` occurrences: compile ×4 (2607,
    2676, 3732, 3805) → 1.25 GiB; calib probe (2608) and
    precalib probe ×2 (3733, 3820) → 1 GiB; dry-run refusal
    + reported `compile_floor_bytes` (3925, 3931) → must
    match the compile floor it claims to report. The scoped
    diff review must tick each site; a missed dry-run site
    would refuse execution at exactly the RAM levels F3 is
    meant to permit. Wrapper docstring floor mentions
    (lines 17–18, 3660) updated to match.
R3. **Honest recording of the two revocations.** F3 must
    record pin-mechanics as *decided by Muse under Greg's
    2026-12-30 delegation*, explicitly noting Greg's
    confirmation of the original coordinator-landed rule
    remains historically unrecorded (protocol:4315–4319) —
    not as Greg ratification. Likewise gate-floor-(a) was
    Greg's own 2026-12-28 choice; F3 revokes it under
    delegation and must say so plainly, not present the
    formula floor as what was always intended.
R4. **Mid-stage balloon risk disclosure.** Floors are
    checked immediately before each invocation; the balloon
    can re-inflate during the ~53 s compile or the gate run
    and OOM a stage that passed its floor. Consequence is a
    disclosed invalid attempt + retry (no verdict risk), but
    Track 4 does not state it. F3/verdict record must:
    state it, record MemAvailable and swap before *and
    after* each stage, and keep the no-parallel-tracks rule
    for the whole execution window.
R5. **Validator RSS is unmeasured** (no validator sub-object
    in precalib meta; it reads the full dump set in the
    calib stage). The 1 GiB validator floor is unchanged
    from F2, so F3 introduces no new risk, but the amendment
    must not claim every invocation is measured-RSS-justified;
    validator justification is "unchanged, conservative,
    worst case retryable abort."
R6. **Compile-RSS single-sample caveat stated.** 817,452 KiB
    is one `proc_poll:10` measurement (sum of descendant RSS,
    overcounts shared pages; protocol:3956 discloses
    missed-peak). Same TU/flags/compiler at F3 and the
    stop-if->1 GiB rerun rule make 1.64× adequate, but the
    amendment should cite it as n=1 with those properties,
    not as a bound.

## Attacks that did not break the decision

- *Goalpost-moving*: amendment precedes any gate reading,
  gate arithmetic/population untouched, floor was set
  pre-measurement with "measure it, do not assume"
  (protocol:48–51) and has now been measured. F2 precedent
  pattern followed. Perception risk is real but mitigated
  by R3/R6 honest recording.
- *Gate RSS scaling*: gate largest-track RSS is unknown
  (protocol itself notes first-3 may miss peak), but the
  gate formula is unchanged from F2 and 1 GiB is ~30× calib
  probe RSS. F3 does not worsen this.
- *Precalib rerun waste / attempt naming*: new pin ⇒ new
  pinned7 filenames, no collision; calib3-a1 suffix retained
  correctly since wave320 consumed no attempt.
- *Waiting is safer*: waiting has unbounded cost (63 waves,
  freeze blocks all landing) to protect against a retryable
  invalid attempt. Rejected correctly.

## Sign-off

SIGN OFF WITH REQUIRED FIXES R1–R6. With those incorporated,
freeze F3 may land (main only, floors-only diff), followed by
scoped diff inspection, exact-head CI, pin-fill, dry-run,
precalib rerun, calib3-a1, extrapolation, gate-topk3
(topk8 only on integer near-miss), GAP-10 A verdict append —
exactly Track 4's sequence. No release/tag authorised by
this review.
