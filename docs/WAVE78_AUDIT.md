# Wave78 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total), RAM
critically low, no compression gain claimed.
Four child audits cross-checked by coordinator
(spot-verified benchmark.py:37-47, codec.cpp
dp_params disables, ai449_gate.hpp inert header,
guard Python absent, PLAN form-2 topics added).

CI: head a8401f1 exact-head run 51362519993
in_progress at landing check -- NOT green, no
conclusion yet. Prior 883505f run 51356090244
and ba382fd run 51353816272 cancelled
superseded; 4c86f7c run 51347318256 completed
success exact-head (that head only). This
head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.56)
§9.55 corrections: trace per-call fields not
new, fork/clone+faccessat2 recording OWED,
buffering conditional; timestamps partial
enumeration/bounds/launch/checkpoint gaps;
writers C++ inert + bound-or-forbid scope;
items 4/5/8/9 retained lists stand; registrar
hash_verify/sentinel_create equality OWED
normal-vs-recovery (split retracted), sha-may-
change stands; G3 coined snapshot subset stands,
sel244 refusal scope OWED, incumbent pinned
§9.25.5; gate/dump inert/uncompiled, canonical
authoring-only, blocker chain restated. h48
-0.3203% leaf bits 111/111 whole-file
unmeasured; h64 FAILED mlp48 kept; corpus-449
untrained; B1-B3+I2 conditional blocked.

## F7/F1 (§2.42)
Numbering/footer/pointer omissions (wave-75
§2.39, §2.31.9 comparator additions); gate
§2.28.3/§2.26.2 requirements, plural blockers,
dump-calibration identity unpinned, layout
origin §2.12.3; receipt encountered-fmt/over-
long jump/returns, sample_rate unchecked;
read_wav excess scope/trailing/excess-fmt
overwrite; valid-bits pin list incomplete
(write_wav drops mask); uint8 aliasing bits288/
channels257 pass, no-access still emits header.
Screen cannot run.

## Form-2
Nominal DP disables template/joint/synth/pitch/
gain/inherit too, split conditions pinned;
filler primary coordinates pos=hist+warmup+i,
final-x coverage, kind-3 warmup>=order; payload
generic scope wider, exact byte_limit 0-3;
mode-3 ordering 2/1/0, arith -r precedes;
section_history lag/inherit/decoder splits;
wrap ~2^29 count unproved, shipped frames safe;
C5 ordering conditional, unconditional UB
retracted. 22/33 at a8401f1 restated. G1/G2/G6
+G3 owed; gated ON held-out 33/33 (22/33 now);
probe never compiled/run; owner fix-vs-freeze
+ fix-scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured, no queue position
until pre-registered). Players/GPU: unchanged,
PLAYER_OUTPUT adds a8401f1 in_progress NOT
green, apps/ unchanged 0ca8c47..a8401f1, no
hardware verification. Stale sweep wave77->78/
§9.55->§9.56/§2.41->§2.42 across README/
BENCHMARKS/COMPETITORS/EXTREME/LIBRARY_MODEL/
NEURAL/PLAN/ROADMAP/PLAYER_OUTPUT/POOL.
Heavy work blocked by runner/RAM; light only.
