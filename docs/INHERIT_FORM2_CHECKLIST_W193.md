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
