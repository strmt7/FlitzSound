# Wave76 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total; PID 1908
encoding 55_kimiko e8, ~1.25GB RSS), RAM
critically low, no compression gain claimed.
Four child audits cross-checked by coordinator
(spot-verified wav.cpp:95-122, codec.cpp
byte_limit_for/mapped/header gate, F7
derivation scope).

CI: head ba382fd exact-head run 51353816272
in_progress at landing check -- NOT green, no
conclusion yet. Prior 4c86f7c run 51347318256
completed success exact-head (that head only);
7de9f0e success exact-head; 56679d0 cancelled.
This head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.54)
§9.53 corrections: trace "full restored" false
(§9.50.1/§9.52.1 owed stand, unlisted-flag
orphaned); timestamps regressed §9.47.2 scope;
registrar equality scoped normal/recovery/
rebuilt; G3 bundle.txt other-name is [COINED]
pin not §9.29.2 derivation; 4/5/8/9 retained
lists stand, WAVE75 overclaimed; "no parser/
trace code" retracted to no §9.21 parser/harness
or smoke run; chain ranges -9 not -10. h48
-0.3203% leaf bits 111/111 whole-file unmeasured;
h64 FAILED mlp48 kept; corpus-449 untrained;
B1-B3+I2 conditional blocked.

## F7/F1 (§2.40)
Derivation 3+33 not 87+33 (parse 87+33 stage-
scoped); dump calibration queue predecessor;
comparator shorthand expanded (competitors JSON,
§2.11.2/6 schemas); receipt full-header chunks
only, benchmark.py validates some; >=44
arithmetic 12+24+8; stale channel_mask pin;
RIFF/data_len truncation conditional (payload
2^32 no RIFF wrap yet disagreement); excess
<8/replacement; bits>=40 ordering either-first;
bits33-39 conditional. Screen cannot run.

## Form-2
Filler coverage/full primary equality; plane-63
zigzag generic vs reachable split (masked UB
unreachable via bundled caller, mode-3 not
first); C5 ordering header-gate conditional;
payload header exactly 21, byte_limit=2 pre-gate
or gate; wrap candidates byte_limit_for/best-
Rice removed (not wraps), real accumulations
named; nominal DP gate(interval)-gate(frame);
section_history is validate_spec spec field.
G1/G2/G6+G3 owed; gated ON held-out 33/33
(22/33 now); probe never compiled/run; owner
fix-vs-freeze + fix-scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component: negative except bar-template/B12
(full-track unmeasured, no queue position until
pre-registered). Stale sweep wave75->76/
§9.53->§9.54/§2.39->§2.40 across README/
BENCHMARKS/COMPETITORS/EXTREME/LIBRARY_MODEL/
NEURAL/PLAN/ROADMAP/PLAYER_OUTPUT/POOL;
PLAYER_OUTPUT adds ba382fd in_progress NOT
green, apps/ unchanged 0ca8c47..ba382fd.
Heavy work blocked by runner/RAM; light only.
