# Form-2 consolidated checklist — wave-193 unblock record

Against the wave-191 re-registration amendment in
`docs/INHERIT_FORM2_PROTOCOL.md` (landed wave 192, `072f6c6`;
Greg decision 2026-12-26 form-2 A). This file records how each
amendment blocker is covered by code landed with it, and what
still blocks execution. It is not a gate reading; no probe was
compiled or run on any data in wave 193.

Mechanical half: `tools/inherit_form2_checklist_check.py`
re-derives filled values from the amendment text and compares
them to the wrapper constants/mechanisms (25/25 pass at wave
193). Independent reviewer sign-off (author ≠ checker, checker
+ date) is still owed — see Remaining blockers. The wave-193
author integrated prior scratch work (wave191-wrapper V0–V5,
wave191-validator-fix escapes) and cannot self-certify
independence.

Wave-203 status note (2026-12-26): Greg ratified option A and
the `[PROPOSED]` items (ratification record in the protocol);
pin mechanics below are superseded by the freeze-commit F +
pin-fill-changing-only-the-pin-line rule enforced in the
wrapper header/`head_fn`. Adversarial audit fixes landed in
the wrapper/checklist/staging code (aggregates, track summary
and strata must recompute from per-leaf rows; checklist
alias/nested/critical-global rebinding scan; staging
single-read strict splits, traversal/FIFO/partial-write
refusals): synthetic wrapper test 63 checks, checklist
25/25, no probe compiled or run, no gate reading. Remaining
blockers, exactly: freeze + pin-fill; independent reviewer
sign-off; MemAvailable ≥ 2 GiB at compile/calib (unmet at
wave-203 dry-run, ~0.44 GiB); valid precalib stage at the pin
before any held-out invocation.

## Amendment blockers → coverage

1. **Wrapper/validator/dump-effort reader authored +
   synthetic-tested** — `tools/inherit_form2_wrapper.py`
   (single file, stdlib only): population/hash/calib-3
   validation, uniform dump-header effort (bounded first-line
   read, regular-file only), streaming dump validation
   (header/leaf/nlms field sets and types, conditional
   legality, warmup equality
   `warmup == min(segment_len, max(0, order-segment_offset))`
   on scored usable kind-3 leaves, reporting counts), strict
   probe-stdout/per-leaf/analyzer/meta schemas, validity
   checklist (integer gate arithmetic, analyzer aggregates
   exactly equal on pinned integer fields), cross-stage
   consistency (calib rows multiset-subset of gate, gate/topk8
   monotonicity), attempt derivation/never-overwrite, env
   whitelists, exact argv, redacted meta/stderr, stage-parent +
   fresh measurement-child (`RUSAGE_CHILDREN` there only).
   Constants are the amendment's filled values (splits/dump-set
   SHA-256, 105 dumps, 194617772 bytes, calib-3 names/sizes,
   effort 5, accounting arm `fix+re-register`) — verified
   mechanically against the amendment text.
   Compile RSS: `proc_poll:10` implemented (sum of descendant
   RSS sampled every 10 ms from before exec to after wait;
   sampled peak, missed peaks disclosed by the method label;
   no fallback). Checkpointing prohibited: exact argv/env
   whitelists plus a checkpoint-token abort in the measurement
   child. Synthetic test: `tools/inherit_form2_wrapper_test.py`
   (30 checks) + CI core-shard step; probe syntax-check only in
   CI, never run.
2. **Independent consolidated-checklist check** — mechanical
   checker above (25/25) plus this record. Human/agent
   independent sign-off still owed (below).
3. **Validation precalib staging** —
   `tools/inherit_form2_precalib_stage.py` (dry-run default;
   `--execute` copies 1 MiB-streaming, per-copy SHA-256
   verified, overwrite refused, manifest written) and wrapper
   `precalib` mode (synthetic logic test first, then validation
   split `--max-tracks 3 --topk 3`, manifest hashes verified
   before any invocation, same pin/clean/2 GiB floors, outputs
   `docs/corpus/inherit-form2-precalib-a<N>-<pinned7>.*`).
   Held-out stages refuse (exit 4, no files) until a valid
   precalib record exists at the pin. Wave-194 audit hardening:
   precalib success is never vacuous — manifest entries must
   equal the validation population re-derived from the pinned
   splits, dump-set/splits SHA-256 are recomputed/bound,
   malformed manifests abort exit 4 pre-invocation, a
   pre-existing binary is reused only with bound precalib
   provenance (else exit 4; fresh compile only in its absence),
   success requires `tracks_done == 3` with scored rows > 0 and
   probe/per-leaf/analyzer agreement, and the held-out guard
   re-parses all precalib artefacts with meta fully bound
   (full pin, wrapper/binary/manifest SHAs, exact argv/env)
   instead of trusting meta alone. Staged wave 193 (scratch,
   not committed): 61 validation `.flac` dumps, 55372758
   bytes, dump-set SHA-256
   `d8af25b32ad685e1e78690f7ae0226d9d11b9abbbcdac99bb24a6bb2cc428b42`,
   manifest recorded before any run. Precalib itself has not
   run (pin + RAM blockers below).
4. **Performer `\uXXXX` escape disposition** — recorded and
   implemented field-sensitively: base set and split raw-exact
   (a `held\u006fut` split aborts; the probe would not select
   it), performer JSON-semantic with exact identity partition
   (one strict performer, one raw form; mixed encodings abort;
   hazard/lone-surrogate escapes abort). Population and split
   identity are provably unchanged; performer is inert in
   probe/analyzer/wrapper. This ratifies unescape-equivalence
   for the performer field only — not a blanket unescape.
5. **MemAvailable ≥ 2 GiB at compile/calib** — wrapper-enforced
   fail-closed (compile 2 GiB, calib probe 2 GiB, gate/topk8/
   analyzer `max(1 GiB, 4× calib peak RSS)` rechecked before
   every invocation, validator ≥ 1 GiB, extrapolated gate wall
   > 4 h refuses). `--dry-run` reports pin/RAM refusal state
   with no files and no invocation. Environment still unmet
   at wave 193 (~0.4 GiB available); no compile/run attempted.

## Pin mechanics (discrepancy found, fail-closed)

The amendment pins execution to "the commit containing this
filled amendment + probe patch + wrapper" with the full SHA a
constant in the wrapper. A commit cannot contain its own SHA,
so `pinned_commit` is `None` in the landing commit and every
stage aborts exit 4. The pin-fill commit must record the SHA
(and re-record the amendment apart from the pin, per the
amendment) — which itself moves HEAD past the recorded value
unless the coordinator ratifies an ancestor/unchanged-files
rule (e.g. HEAD descendant of pin with wrapper/probe/analyzer/
amendment byte-identical since the pin). This needs an explicit
coordinator/Greg ratification; the wrapper does not silently
widen the HEAD check.

## Remaining blockers before compile (exact)

1. Pin-fill + pin-mechanics ratification above (Greg/
   coordinator decision; execution not authorised before it).
2. Independent reviewer sign-off on this checklist against
   waves 41–97 (checker + date recorded here).
3. MemAvailable ≥ 2 GiB at compile/calib (environment).
4. Valid precalib stage at the pin (wrapper-enforced before
   any held-out invocation; staging done, run not done).
5. Carried ratifications from the scratch design, unchanged:
   replay closure (`replay_unverified==0` + count equality +
   disclosure, not `replay_mismatch==0`), `%.6f` tie rounding,
   header-line/leaf-count proposed bounds, prior-stage scan
   without validator counts. None silently widened; each is
   disclosed in the wrapper header/code.

No release/tag. Form 2 stays reserved/refused in the format.

## Independent reviewer sign-off (wave204, 2026-12-26)

Checker: wave204 independent reviewer (did not author waves
193-203), 2026-12-26, against head 6e97449: checklist checker
25/25 exit 0; wrapper --dry-run exit 4 (pin + RAM refusals only,
MemAvailable 1364434944 B < 2 GiB); synthetic wrapper test PASS
(63 checks); pin mechanics (freeze F + pin-fill-only-pin-line)
verified in head_fn/_pin_normalized and by scratch simulation;
constants match amendment filled values; precalib staging
verified (61 validation dumps, 55372758 bytes, dump-set SHA-256
d8af25b32ad685e1e78690f7ae0226d9d11b9abbbcdac99bb24a6bb2cc428b42,
manifest hashes match). Scope: checklist in full, wave-191
amendment + ratification, wrapper header/constants/pin/precalib
paths, checklist-checker and staging tools in full, probe job
selection; mechanical checker 25/25 + synthetic test 63 checks +
pin simulation. Not an exhaustive re-derivation of every waves
41-97 clause against all wrapper lines. Verdict: PASS within
that scope; the wave204 coordinator accepts this as discharging
blocker 2 (independent consolidated-checklist check), with the
scope bound recorded here rather than overstated. Freeze-ready
apart from this recording. The "Pin mechanics (discrepancy
found)" and "Remaining blockers" sections above, and the
protocol amendment's HEAD=pin / wrapper-not-yet-authored /
staging-not-yet-done text, are superseded by the wave-203 note
and wrapper header: execution HEAD is freeze F or a descendant
whose net diff from F touches only the wrapper pin line and
stage-artefact additions. This commit is freeze F. Remaining
blockers exactly: pin-fill (next commit, changing only the
wrapper pin line to F's SHA; no other commit may land between
pin-fill and execution); MemAvailable >= 2 GiB at
compile/precalib; valid precalib stage at the pin before any
held-out invocation. Note: the checklist checker prints its
four blocker lines unconditionally (only the pin line is
conditional), so its output does not by itself track this
sign-off.

## Wave-296 status note (2026-12-28): freeze F superseded, new freeze required

Greg decided 2026-12-28, verbatim: "Form-2 A: new freeze,
absent entropy_mode semantics + re-pin (recommended)",
implemented as wave295 option A'. The amendment record is in
`docs/INHERIT_FORM2_PROTOCOL.md` (wave-296 section): wave-294
pin-fill `f6a69da`, valid precalib a1 artefacts `422526d`,
calib3 rc4 pre-invocation abort consuming no attempt and
reading no held-out bits (777 held-out leaves legacy-25 at
top level, no `entropy_mode`; calib-3 subset 35 leaves;
wrapper `LEAF_FIELDS` expects 26), exact-head CI 52288250115
failure (stale synthetic test asserting the unfilled-pin
state; fix bundled into F2, never landed alone — alone it
forecloses execution under freeze F). A' pin: validator
pinned to the exact frozen 25-field leaf schema, a 26-field
leaf aborts, absent `entropy_mode` is unknown and unused
(provably -1 when `entropy_method` is not 3; unknown when it
is 3, 753/777; verified range {0,1,2} — modes 3/4 postdate
dump generation; wave295 0..3 superseded), never defaulted,
inserted, or synthesised, no mode-dependent accounting,
exact verdict-record disclosure sentence in the protocol
record, exact-25 acceptance only inside the hash-bound
frozen populations. Scope is that disposition
plus the bundled test fix, and one
coordinator-included extension beyond Greg's verbatim
wording, disclosed to Greg in the wave-296 report:
`nlms.signsign_mode` absent == 0 (absent in 384/777 held-out
leaves, provable constant, exact legacy-9 `nlms` shape
admitted only sign-sign disabled/order 0/step 0, present
mode outside {0,1} aborts even when disabled, mixed shapes
within one dump abort, set-level mix 33+72 admitted and
`nlms_shape_files` asserted {"nlms9": 33, "nlms10": 72}
in `validate_all` and logged; without it calib re-aborts
at the exact `nlms` check). Greg may veto that inclusion
before pin-fill; the freeze commit is reversible until
pin-fill; silence is not approval. Wave296 track5
independent review: SIGN-OFF WITH REQUIRED FIXES (scoped,
2026-12-28, head `422526d`), its three required fixes
incorporated in the F2 landing patch and recorded in the
protocol sign-off section. Nothing else is waived.

This note supersedes the wave204 sign-off's remaining-blocker
list. Remaining blockers, exactly: new freeze commit F2
(exact-25 validator pin + `nlms` disposition + bundled test
fix + protocol record, pin line reset to `None`; method-3
range {0,1,2} reconciled and track5 sign-off recorded in
the protocol record, no placeholders remaining); exact-head
CI success on F2; pin-fill sole commit (pin = F2 SHA,
descendant diff-whitelist unchanged; closes Greg's veto
window on the `signsign_mode` inclusion); dry-run rc0 and
old `inherit-form2-ed230ad` binary removed; precalib rerun
at the new pin (F2 supersedes F/`f6a69da` as execution pin;
wave-294 precalib a1 superseded as guard, remains a valid
disclosed smoke and zero shape evidence — protocol: any code
change after precalib repeats it; old artefacts stay
disclosed, numbering restarts at the new pinned7); calib3
then gate rerun, calib having consumed no attempt;
MemAvailable >= 2,097,152 kB sustained at
compile/precalib/calib, floor unchanged. Pin-mechanics Greg
confirmation remains unrecorded and is not claimed ratified
by this note. No gate reading, no gain claimed.

## Wave-384 status note (2026-12-30): freeze F3 RAM-floor amendment

Greg delegated all FlitzSound decisions to Muse
2026-12-30. Under that delegation, freeze F3 amends the
MemAvailable floors only (compile >= 1.25 GiB;
precalib/calib probe >= 1 GiB; validator/calib analyzer
>= 1 GiB unchanged; gate/topk8 >= max(1 GiB, 4x calib
peak RSS) unchanged), justified by precalib a1
(bf0b415) measured peak RSS (compile 817,452 KiB,
probe 33,196 KiB, analyzer 27,204 KiB). GAP-3 F
sustained confirmation (5 consecutive 30 s samples) is
retained at the F3 floors; gate-floor (a) 2 GiB hold is
revoked; GAP-10 A retained; pin mechanics recorded as
decided. Hypothesis, gate/kill arithmetic, population,
accounting, disclosures and attempt accounting are
unchanged; no gate reading exists. Full record:
`docs/INHERIT_FORM2_PROTOCOL.md` wave-384 F3 section,
which supersedes the floor/blocker statements above.
Remaining blockers, exactly: F3 freeze commit (floors +
pin reset to `None` + test/checker floor assertions, no
other change); scoped independent reviewer sign-off
recorded in the protocol; exact-head CI success on F3;
pin-fill sole commit; dry-run rc0, old
`inherit-form2-bf0b415` binary removed, stale lock
removed after PID-dead recheck; precalib rerun at the
new pin (stop and re-justify if compile RSS exceeds
about 1 GiB); calib3-a1, extrapolation check, gate,
near-miss topk8 only if called for, verdict record with
GAP-10 A append. Execution window runs idle (no parallel
tracks): sampler history waves321-383 met the sustained
criterion at 1.25 GiB in 9/52 waves and 1 GiB in 17/52,
none at 1.25 GiB in waves372-383, sampled under parallel
load. No release/tag.

## Wave-389 status note (2026-12-30): freeze F4 probe/analyzer/gate floor amendment

Greg delegated all FlitzSound decisions to Muse
2026-12-30. Under that delegation, freeze F4 amends
the MemAvailable floors only (compile >= 1.25 GiB
unchanged; precalib/calib probe >= 256 MiB; calib
analyzer >= 256 MiB; validator-start >= 1 GiB
unchanged; gate/topk8 >= max(256 MiB, 4x calib peak
RSS)), because wave388 calib3 aborted rc4
pre-invocation after the ~39 min in-process validator
(MemAvailable 486,772,736 B < 1 GiB at the probe
check, no attempt consumed; the aborted run did
leaf-validate all 105 held-out dumps (validator
read, not a gate reading), disclosed and
carried into verdict disclosures). Watcher criterion
5x30 s >= 1 GiB unchanged; GAP-10 A retained; pin
mechanics stand as decided at F3. Hypothesis,
gate/kill arithmetic, population, accounting,
disclosures and attempt accounting are unchanged; no
gate reading exists. Full record:
`docs/INHERIT_FORM2_PROTOCOL.md` wave-389 F4 section,
which supersedes the floor/blocker statements above.
Remaining blockers, exactly: F4 freeze commit (floors
+ pin reset to `None` + test/checker floor
assertions, no other change); scoped independent
reviewer sign-off recorded in the protocol;
exact-head CI success on F4; pin-fill sole commit;
dry-run rc0, old `inherit-form2-7c74837` binary
removed; precalib rerun at the new pin (stop and
re-justify if compile RSS exceeds about 1 GiB);
calib3-a1, extrapolation check, gate, near-miss topk8
only if called for, verdict record with GAP-10 A
append. Execution window runs idle (no parallel
tracks). No further floor lowering without new
measured evidence. No release/tag.
