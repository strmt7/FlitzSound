# Wave73 audit (2026-12-23)

Docs/spec only; no builds/encodes/training, held-out
runner untouched (22/33 verified live, pin 2c671d4
pre-h48, partial not a total), no compression gain
claimed. Four child audits cross-checked by
coordinator (spot-verified: benchmark.py:39
truncated-fmt, wav.cpp channels/bits/valid-bits/
write_wav, codec.hpp:26 frames(), codec.cpp
1808-1809 payload_limit, excess/screen order,
stale CODEC/COMPETITORS/FORMAT/PLAYER_OUTPUT).

CI: head 56679d0 exact-head run 51335852185
in_progress at audit (observed 13:01 UTC, NOT
green; not inferred from shards). Prior d1fc6f0
run 51328368468 completed success exact-head.
This head's CI is whatever its exact-head run
concludes; not green until that conclusion is
success.

## AI corpus-449 (§9.51)
No false code citation in §9.50; dropped owed
scope restored: trace verdicts, timestamp
producer/partial scope, writer rejects in shipped
Python+C++, sentinel temp/crash/entry/disposition,
prepare recovery states, registrar argv/rebuilt/
hash_verify scope, G3 bundle reconciliation,
sentinel-stat duty question, O_CLOEXEC process
classes, B1/B3 named + I2 coined ratification.
h48 -0.3203% leaf bits 111/111 whole-file
unmeasured; h64 gate FAILED mlp48 kept;
corpus-449 untrained B1-B3 + I2 conditional
blocked; no parser/trace smoke run (hash vectors
excepted). ai449_rows.hpp has no includer.

## F7/F1 (§2.37)
Placement after Inputs (not inside), layout debt
separated; "full set" blockers retracted for
§2.22.7 chain + sequencing, expected-hash stage-
scoped; truncated fmt <16 bytes only; frames
equivalence channels/format/truncation conditions;
valid-bits absence scope; write_wav OOB exact
condition, bits 33-39/channels=0 header rejection,
header-vs-payload mismatch; independent check
§2.20-§2.37 owed. Owner §2.7b/d/e/h, §2.7a,
layout, derivation 3+33 still owed. Screen
cannot run.

## Form-2
Bundled candidate range 993..1023 (992
unattainable); plane-63 ordering position-
dependent; excess UB preceded by main/screen
trials; payload_limit underflow exact threshold;
ring bounds/cross_coeffs all kinds; dump identity
template/x_prefix/lpc_source/inherit_coeffs/
bundled flags; wrap vs signed-overflow UB
classification; DP nominal exact. G1/G2/G6+G3
owed; execution gated ON recorded held-out
33/33 (22/33 now); probe never compiled/run;
owner fix-vs-freeze OPEN.

## Tracks by name
AI/neural: as above, blocked on held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component decomposition: negative except
bar-template/B12 (B12 full-track unmeasured, no
queue position until pre-registered; CODEC.md
supersession note added wave73).
Stale sweep: CODEC form allocation + B12 runner,
COMPETITORS banner, FORMAT swap-inherit,
PLAYER_OUTPUT head/CI range fixed; wave72
enumerations in README/BENCHMARKS/EXTREME/
LIBRARY_MODEL/NEURAL/PLAN/POOL/ROADMAP advanced
to wave73/§9.51/§2.37. All heavy work blocked by
held-out runner / RAM; light audit only this
wave, honestly.
