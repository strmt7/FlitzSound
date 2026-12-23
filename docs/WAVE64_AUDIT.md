# Wave 64 audit (2026-12-23)

Coordinator wave64, docs/spec only: held-out e8
runner undisturbed (22/33 verified throughout,
pin 2c671d4 pre-h48, runner active; RAM tight).
No builds/encodes/training, no compression gain
claimed. Three parallel read-only child audits
(AI §9.41; F7 §2.27; form-2 + stale sweep),
cross-checked by coordinator against code/docs
before landing (probe:253-270/311-317/555/583/
662-666, F7 §2.20.5 halt shape, form-2 wave-53
validator pin + wave-58 warmup branches).
Coined pins flagged [COINED]; OWED not coined.

CI: prior head 5f3642e run 51277472643 completed
success (exact-head workflow conclusion, verified
via gh 2026-12-23; no shard treated as green);
ac79e95 run 51274721110
completed cancelled (superseded); b887fa5 run
51269725360 completed success is an earlier head
only. This head's CI is whatever its own
exact-head run concludes.

## AI corpus-449 (§9.42)

§9.41 "completion" retitled partial completion.
Retractions/corrections (child-audit defects in
cancelled draft fixed before landing): hash_verify
exactly-one pass-only restated from §9.41.2 (fail
retries supersede §9.22.3/§9.29.8, nine-input
equality pass-only, missing-file fail form OWED),
recovery with no pass entry OWED, snapshot
sole-exception retracted (R inputs + earlier table
outputs excepted, alias-overlap scoped),
sentinel_create schema/tool/sort/TS already pinned
(only argv form OWED), manifest-equality mostly
already pinned (only splits-check actor/timing
OWED), capture-partial regex already full (nothing
new), shipped writer enforces neither bound,
surrogate already ValueError, strip order OWED,
trace undecided verdicts blocking (mmap, three
open flags, four syscalls + general path_exists,
clone3/vfork/posix_spawn/thread-following),
O_CLOEXEC choose-one, linkat flags citation,
killed-null scope, invocations rename scope,
snapshot symlink OWED / timestamp enumeration
only. Blocker list restated incl. RAM-safe
code/smokes, §9.40.7 items, roles 29->35; I2 owner
ratification flagged [COINED] escalation (prior
conditional not removed by any owner record).
AI unchanged: h48 -0.3203% exact held-out leaf
bits 111/111, whole-file unmeasured; h64 gate
FAILED, mlp48 kept; corpus-449 untrained,
B1-B3 blocked. Parser/trace specified, not
measured; no parser/trace smoke has run
(canonical hash vectors excepted).

## F7/F1 (§2.28)

Retractions/corrections (child-audit defects
fixed): after_saving halt-shape parenthetical
(values present, invalid; totals assertion OWED),
null rule scoped to non-null objects in frozen
headers, §2.17.7 stage matrix preserved (draft
marker OWED, empty-string part [COINED], governs
widened §2.17.7/8, §2.20.5, §2.22.1/2, §2.25.2/3/5,
§2.26/§2.27), gate preflight preconditions/attempt
disclosure [COINED] and not the §2.7e pre-gate,
gate path-equality dump-assert does not establish
identity (slot/hash/canonical-equality/failure
consequence OWED, gate cannot freeze until pinned
[COINED]; competitors pcm_sha256 is PCM hash, not
file bytes), recording gaps extended, any
manifest_mismatch blocks screen freeze (core rule
already §2.26.3), blocker carry-forward restored,
layout check scope extended, final-calibration
sentence corrected. Layout NOT discharged; derivation
3+33 OWED; screen cannot run; owner §2.7b/d/e/h
open; item-9 closed, not an owner decision;
excerpt-file verification unmeasured.

## Form-2 + stale sweep

hist+warmup subsumption retracted (operative
both wave-58 branches, primary_const precedes
usability); bounds enumeration extended, not
completed (wave-52 pins + wave-53 validator pin
credited, citations corrected, residuals OWED);
position precondition exacted; bucket isolation
scoped (frame_samples/strata, cross0 allocation,
dump-order counting still affected); inline
superseded tags added in place. G1/G2/G6 + G3
residuals owed; owner fix-vs-freeze + scope
OPEN, text does not decide it; probe never
compiled/run; execution gated recorded
held-out 33/33.

Stale sweep: standing arithmetic rechecked
(held-out 22/33 current, pool/component numbers
correct; AI/F7/form-2 draft defects above found by
child audits and fixed, so draft was NOT correct
as written). Pointer fixes: ROADMAP wave-62
header, PLAN wave-62 pointers, NEURAL banner
pin/runner scope, POOL/LIBRARY_MODEL reaffirmation
+ dates, PLAN/ROADMAP/EXTREME/README/BENCHMARKS
wave-63 attributions extended through wave64 /
§9.42 / §2.28 / WAVE64_AUDIT, EXTREME B12 crop
attribution scoped B12-only. Omissions left as-is
(README/BENCHMARKS corpus-449-untrained and pool/
component status unstated, not misstated).

## Named tracks

- AI/neural: above; corpus-449 freeze §9.42,
  untrained, B1-B3 blocked.
- POOL/library: closed negative to N=141;
  carrier / same-album-full-track revisit only.
- Component/pattern: negative; bar-template +
  B12 exceptions, B12 full-track unmeasured.
- Form-2: above; G3 enumerated not closed,
  G1/G2/G6 owed.
- F7/F1: above; §2.28, screen cannot run.
