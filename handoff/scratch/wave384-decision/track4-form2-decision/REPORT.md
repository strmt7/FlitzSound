# Track 4 — Form-2 unblock decision (wave384, 2026-12-30)

Authority: Greg, 2026-12-30, delegated all decisions to Muse
("use best judgement and make all decisions yourself"). This
report therefore makes a decision, not a menu. No calib3 was
executed, nothing was landed, and no held-out audio/dumps were
read for this report; evidence is protocol/wrapper text,
committed precalib metadata, and wave320/321 records.

## DECISION

**Amend the RAM floors to measured-RSS-justified values via a
new freeze F3, then execute the full sequence locally on this
VM. Do not wait for balloon deflation, do not move execution
to GitHub Actions, and do not abandon form-2.**

Concretely, freeze F3 changes exactly one thing — the
MemAvailable floors — in `docs/INHERIT_FORM2_PROTOCOL.md` and
the matching constants/checks in
`tools/inherit_form2_wrapper.py` (plus their synthetic tests):

| Invocation | Current floor | F3 floor | Measured RSS (precalib a1, bf0b415) |
|---|---|---|---|
| compile | 2 GiB | **1.25 GiB** | 817,452 KiB (`proc_poll:10` sum of descendant RSS, which overcounts shared pages) |
| precalib probe | 2 GiB | **1 GiB** | 33,196 KiB |
| validator | 1 GiB | 1 GiB (unchanged) | unmeasured; streaming, kept conservative |
| calib3 probe | 2 GiB | **1 GiB** | probe class measured 33,196 KiB on validation 3-track; calib-3 dumps total 9,403,542 B |
| calib3 analyzer | 1 GiB | 1 GiB (unchanged) | 27,204 KiB |
| gate/topk8 probe + analyzer | max(1 GiB, 4× calib probe RSS) | **unchanged formula** | — |

Operator procedure (external to the repo, revised under the
same delegated authority): the GAP-3 F sustained-confirmation
mechanism is retained — 5 consecutive 30 s MemAvailable
samples at or above the applicable stage floor, fresh
confirmation after a below-floor drop between stages — but at
the F3 floors. Greg's 2026-12-28 gate-floor (a) instruction
(hold 2 GiB for gate/topk8 even if the formula is lower) is
revoked: the protocol formula max(1 GiB, 4× calib RSS) is
already a 4× safety factor on a measured quantity, and the
2 GiB hold is precisely what has blocked execution. GAP-10 A
(verdict appended post-final-stage) is retained. During the
execution window, no parallel scratch tracks run (one heavy
job at a time, as the protocol already requires), and swap
used is recorded before/after each stage in the reporting
audit (recorded, not gating).

Hypothesis, gate/kill arithmetic (pass ≥0.03% leaf bits,
near-miss 0.02–0.03% → one topk8, kill <0.02%), population
(105 held-out dumps), denominators, accounting rule, the five
disclosures, attempt accounting, and every other pin are
unchanged. The F3 amendment must state this explicitly, state
that no gate reading exists, and cite the measured RSS above
as the floor justification.

## Why this is safe for evidence integrity

What the RAM floor actually protects against, exhaustively:

1. **OOM-kill / crash mid-stage.** Consequence under the
   protocol is an *invalid attempt* (disclosed, committed,
   retry under next suffix), never a false verdict. The
   verdict is an integer comparison on probe output that must
   pass schema, counts, and analyzer aggregate-equality
   checks; a memory-starved run cannot fabricate a pass.
2. **Wall-time distortion.** `wall_s` feeds only the
   extrapolated-gate-wall 4 h planning stop. It is not a gate
   quantity. Memory pressure making calib slower makes the
   extrapolation *more* conservative (more likely to stop).
3. **RSS distortion.** Peak RSS is `ru_maxrss` of the child;
   swapping does not inflate it. The gate floor derives from
   calib RSS with a 4× factor, so even a distorted calib RSS
   is absorbed.
4. **Contention with another heavy job** — addressed by the
   one-heavy-job rule and by running no parallel tracks in
   the execution window, not by the floor value.

The verdict bits themselves are deterministic integer
accounting over hash-pinned inputs; they do not depend on how
much free RAM the host had. The current 2 GiB calib-probe
floor is ~60× the measured probe RSS, and it is not even
protecting a compile: the binary already exists and is
SHA-bound to the valid precalib record, so calib3 as
currently sequenced compiles nothing (wrapper
`need_compile` path, `tools/inherit_form2_wrapper.py:2605-2611`
— the compile floor is checked only if compilation is
needed; the binding checks are validator ≥1 GiB and calib
probe ≥2 GiB). A floor set in wave 40 when compile RSS was
"est. 0.3–0.8 GB unmeasured; measure it, do not assume" has
now been measured: 817,452 KiB. Amending an execution-safety
floor, before any gate reading exists, on the basis of the
measurement the protocol itself demanded, is not moving the
goalposts — the goalposts are the 0.03% integer gate, and
they do not move. Precedent: freeze F2 amended the protocol
for the absent-field schema on exactly this pattern (owner
decision recorded, reviewer sign-off, re-pin, precalib rerun).

Safety factors at F3 floors: compile 1.25 GiB ≈ 1.64× measured
compile RSS (itself an overcounting method); calib probe
1 GiB ≈ 30× measured probe RSS and equal to the validator
floor that already binds the stage; gate formula unchanged
at 4× measured calib RSS with a 1 GiB minimum. The VM also
has ~1 GiB swap as backstop. Residual OOM risk is small and,
per point 1, its worst case is a disclosed invalid attempt
and a retry — the protocol was designed for exactly that.

## Why the other routes are rejected

**(a) Keep waiting.** Calib3-a1 has been withheld waves
321–383 (~31 hours of supervision) because the host balloon
re-inflates to 6,443,824 kB after every reboot and
MemAvailable decays below 2,097,152 kB before five
consecutive samples pass. Full deflation has occurred only
twice (wave294, wave320) in the entire freeze. The wait is
unbounded, and its cost is not idle time: freeze F2 blocks
*all* landing — ~158 player patches, the accumulated
tool fail-open fixes, AI corpus-449, and any release path.
Waiting is the most expensive option on the table.

**(b) GitHub Actions CI.** Rejected on four independent
grounds, any one sufficient:
- *It does not avoid a new freeze.* `ci.yml` has no
  `workflow_dispatch` trigger and `contents: read`
  permissions. Adding a workflow is a commit outside the
  descendant diff-whitelist (pin line + stage artefacts
  only), so execution under F2 stops fail-closed as pin
  drift. CI therefore costs the same F3 freeze cycle as the
  floor amendment, plus everything below.
- *Inputs are not in the repo and must not be put there.*
  The 105 held-out dumps (186 MB staged) and splits file
  live only in the local workspace. The repo is **public**.
  Committing or artifact-uploading held-out dumps publishes
  residual/coefficient data derived from the licence-verified
  corpus (redistribution risk) and permanently destroys
  held-out secrecy — anyone could thereafter tune against
  the exact gate population. There is no private channel
  into a GitHub-hosted runner for 186 MB of local data
  (secrets are capped at 48 KB; artifacts are produced by
  runs, not uploaded to them).
- *Binary binding breaks.* The valid precalib record binds
  binary SHA-256 `3fd11e32…` compiled locally with
  g++ 13.3.0. A CI recompile will not reproduce that SHA, so
  calib in CI aborts on binary-provenance mismatch unless
  precalib is also rerun in CI — requiring the validation
  dumps (55 MB) to be uploaded as well, compounding the
  previous point.
- *Reproducibility is weaker, not stronger.* CI gives RAM
  headroom the measurement does not need (probe RSS 33 MB)
  in exchange for a different host, compiler build, and
  filesystem, with artefact commit-back done by hand. It
  protects against the one risk (OOM) whose consequence is
  already a harmless disclosed invalid attempt.

**(d) Abandon form-2.** Rejected. A verdict in either
direction is valuable: a pass authorises the whole-file
trial; a kill closes form-2 at this incumbent cleanly and
permanently. Abandoning now wastes the completed pin-fill,
valid precalib, and 60+ waves of verification, leaves the
hypothesis to be re-registered from scratch at whatever
incumbent exists after the scratch queue lands (dumps already
predate the current cascade; `replay_mismatch` is disclosed),
and — critically — is not needed to unblock landing, since
the F3 route unblocks it on a bounded schedule. The bounded
cost of finishing (~one freeze cycle) is far below the cost
already sunk and the cost of re-doing it later.

**(e) Hybrid variants** (e.g. floor amendment plus CI
precalib, or waiting with a deadline) add moving parts
without removing any risk identified above. The single
change with the smallest review surface is the floor values.

## Exact execution steps

1. **Freeze F3 commit (main only).** Protocol amendment
   recording: Greg's 2026-12-30 delegation; the floor table
   above with measured-RSS justification; explicit statement
   that hypothesis/gate/population/accounting/disclosures/
   attempt accounting are unchanged and no gate reading
   exists; pin-mechanics and gate-floor-(a) revocation
   recorded as decided under delegation (closing both
   long-pending items). Wrapper: floor constants/checks
   updated to match (compile 1.25 GiB, precalib/calib probe
   1 GiB; validator/analyzer/gate formula untouched), pin
   line reset to `None`, synthetic tests updated to assert
   the new floors in both pin states. **Nothing else rides
   along** — in particular, do not bundle the accumulated
   scratch fail-open fixes; minimal diff, minimal review
   surface. Known low-severity findings remain disclosed in
   scratch for the post-freeze queue.
2. **Independent reviewer sign-off** on F3 (scoped: floor
   justification arithmetic, wrapper diff confined to floors
   + pin reset + tests, protocol text consistency), recorded
   in the protocol before pin-fill, mirroring F2.
3. **Exact-head CI success** on F3 (whole-workflow conclusion
   at that head; no shard claim).
4. **Pin-fill sole commit** (wrapper pin line `None` → F3
   SHA), pushed; remote verified main-only.
5. **Dry-run rc0**, stale lock removed after PID-dead
   recheck, old `inherit-form2-bf0b415` binary removed (new
   pin recompiles; F2 precalib artefacts stay committed and
   disclosed, superseded as guard exactly as F2 superseded
   F).
6. **Precalib rerun at F3** when the sustained criterion at
   1.25 GiB is met; artefacts committed; valid record
   required before any held-out invocation. (Compile RSS
   re-measured here; if it exceeds ~1 GiB, stop and
   re-justify before calib — do not proceed on the old
   number.)
7. **Calib3-a1** when sustained ≥1 GiB confirmation passes
   (fresh confirmation after any below-floor drop);
   extrapolation check (>4 h stops and re-plans); then
   **gate-topk3** at max(1 GiB, 4× calib RSS) with fresh
   sustained confirmation; **topk8 only** on integer
   near-miss. No parallel tracks during stages 6–7.
8. **Verdict record**: integer arithmetic, attempt history
   (including wave320 interruption and F/F2 supersession),
   observed MemAvailable/floors per invocation, swap
   before/after, the five disclosures verbatim plus the F2
   absent-field disclosure, GAP-10 A verdict append to the
   protocol doc post-final-stage, stage artefacts committed,
   exact-head CI before any green claim. Freeze lifts on
   verdict (pass or kill); scratch landing queue then
   proceeds in its established order.

Expected duration: steps 1–4 are ordinary landing work
(hours); steps 5–7 wait only for MemAvailable sustained at
1–1.25 GiB, which recent waves exceed at peak in most
post-reboot windows (maxima 1.0–1.8 GiB in waves 368–382),
unlike the 2 GiB floor met twice ever. This is an estimate,
not a commitment; if 1.25 GiB sustained also proves
unreachable over a further 48 hours, the fallback decision
is to lower the compile floor to 1.1 GiB (still 1.44×
measured) by the same amendment pattern — not to reopen
CI or abandonment.

## Risks and mitigations

- **Perception of goalpost-moving.** Mitigated by: amendment
  before any gate reading; gate arithmetic/population
  untouched and stated so; justification from the protocol's
  own demanded measurement; reviewer sign-off; full
  disclosure in the verdict record. The floor was an
  execution-safety parameter set under admitted ignorance
  ("unmeasured; measure it, do not assume"), not an evidence
  threshold.
- **OOM/invalid attempt at lower floors.** Worst case is a
  disclosed invalid attempt and retry under the next suffix;
  no verdict can be fabricated. Safety factors (1.64×
  compile, ~30× probe, 4× gate) plus swap backstop make it
  unlikely.
- **New defect introduced by the wrapper edit.** Mitigated
  by minimal diff, synthetic tests asserting new floors,
  reviewer sign-off scoped to the diff, dry-run, and precalib
  rerun as a full smoke before any held-out invocation.
- **Balloon behaviour worsens further.** Fallback above;
  floors at 1 GiB are within even degraded recent maxima.
- **Freeze cost during F3 cycle.** Bounded and short
  relative to 63 waves already spent; every step is on the
  critical path to lifting the freeze entirely.

## Bottom line

The 2 GiB floor was a guess made before measurement, guarding
against a failure mode whose consequence is a harmless,
disclosed, retryable invalid attempt. Measured reality —
33 MB probe, 817 MB compile — does not justify holding the
entire repository frozen indefinitely for it. Amend the
floors under a new freeze, execute locally, get the verdict,
and lift the freeze.
