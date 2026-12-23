# Wave 63 audit (2026-12-23)

Coordinator wave63, docs/spec only: held-out e8
runner undisturbed (22/33 verified throughout;
RAM tight). No builds/encodes/training, no
compression gain claimed. Three parallel read-only
child audits (AI §9.40; F7 §2.26; form-2 + stale
sweep), cross-checked by coordinator against
code/docs before landing (ai449_canonical.py:53-60
tuple/key/surrogate, ai449_gate.hpp:257/294/355-357
open/linkat flags, probe:576-583/645-673
contributor/preliminary/replay, F7 §2.17.7 stage
matrix, §2.20.5 halt shape, §2.23.8). Coined pins
flagged [COINED]; OWED items not coined.

CI: prior head ac79e95 run 51274721110 was
in_progress at spawn and at pre-push check (not
green; no shard treated as green); b887fa5 run
51269725360 completed success is the prior head
only. This head's CI is whatever its own
exact-head run concludes.

## AI corpus-449 (§9.41)

Retractions: recovery hash_verify absence (pre-crash
entry remains at access_head), duplicate-seq partial
kill (poisoned normal recovery), pairwise-disjoint
snapshot (G7 exception), killed running-null example.
Corrections/completions: sentinel_create full entry
(access_kind/timestamp/argv/tool), corpus-manifest
full-identity equality + exactly-one splits_identity,
fail-hash_verify retry rule [COINED], capture-partial
suffix grammar, writer round-trip bounds + shipped
writer incidental rejects, strip set enumeration owed,
duplicate-key scope, trace clone/mmap/open-flag masked
verdicts, failure/snapshot owed pins. Blockers
restated: B1, B2+§9.18.3(a), B3, env-null smoke, I2
flags, threads, plus OWED pins. AI unchanged: h48
-0.3203% exact held-out leaf bits 111/111, whole-file
unmeasured; h64 gate FAILED, mlp48 kept; corpus-449
untrained, B1-B3 blocked. Parser/trace specified,
not measured.

## F7/F1 (§2.27)

Retractions: null rule overbreadth vs stage matrix,
"only blocker lines stale" (§3 Inputs manifest line,
§2.23.8), totals unscoped re halts, Komiku-singular
derivation (all 33 owed), bf6effe wave-59 label
(wave-58 §2.22). Gaps OWED: corpus-root/stem/draft
marker, manifest_mismatch recording + repair path,
expected-hash slot. Gate preflight order/halt/touch/
fields/read discipline and dump-assert predicate
pinned [COINED]; layout-discharge comparator restored.
Derivation 3+33 still OWED; screen cannot run;
owner §2.7b/d/e/h open; lengths unmeasured.

## Form-2 + stale sweep

G2 value-bounds misassignment corrected (validate_spec
bounds no dump magnitudes); contributor bounds/abort
scope, position-overflow precondition, sorted-order/
bucket isolation, hist+warmup abort [COINED] scope;
wave-61 superseded lines tagged inline; governing
clause added. G1/G2/G6 + G3 residuals owed; owner
fix-vs-freeze + scope OPEN; probe never compiled/
run; execution gated recorded held-out 33/33.

Stale sweep: no definite stale claim in README/
PLAN/ROADMAP/EXTREME/BENCHMARKS checked classes
(held-out 22/33 current, no ac79e95 green claim,
pool/component/AI correct). Pointers extended
wave-62 -> wave-63 audit (22/33 unchanged, runner
active); PLAN/ROADMAP/EXTREME extended through
wave63 / §9.41 / §2.27 / WAVE63_AUDIT; PLAN audit
list WAVE55 omission fixed. Omissions left as-is
(README/BENCHMARKS corpus-449-untrained and pool/
component status unstated, not misstated).

## Named tracks

- AI/neural: above; corpus-449 freeze §9.41,
  untrained, B1-B3 blocked.
- POOL/library: closed negative to N=141;
  carrier / same-album-full-track revisit only.
- Component/pattern: negative; bar-template +
  B12 exceptions, B12 full-track unmeasured.
- Form-2: above; G3 enumerated not closed,
  G1/G2/G6 owed.
- F7/F1: above; §2.27, screen cannot run.
