# Wave79 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total), RAM
critically low, no compression gain claimed.
Four child audits cross-checked by coordinator
(spot-verified codec.cpp dp_params/explore vs
acceptance, wav.cpp excess/mask, benchmark.py
returns, ai449 gate/dump headers, §9.56 text).

CI: head fa82975 exact-head run 51369925867
completed success (observed 16:05 UTC, that
head only). Prior a8401f1 run 51362519993,
883505f run 51356090244, ba382fd run
51353816272 cancelled superseded; 4c86f7c run
51347318256 completed success exact-head.
This head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.57)
§9.56 corrections: governing list cited not
overridden (§9.37.6/§9.39.2); recording OWED
full list not fork/clone+faccessat2 only;
unlisted-flag item-9 not item-1; buffering/
splits reconciliation OWED; timestamps
restored not "still dropped", full format-only
scope, pinned-vs-owed split; writers depth/
size all three, bound-or-forbid full list;
4/5/8/9 sentences not parentheticals, §9.52
lists stand; registrar equality cross-entry
in normal and recovery, identities = nine
invocation inputs not tool; G3 bundle paths/
oneshot/probe refusal OWED; gate writer/
dump loader neither §9.21 parser, chain/
blockers full. Retracted: §9.56 partial
restatements read as complete. h48 union
-0.3203% leaf-admission bits 111/111 whole-
file unmeasured; h64 gate FAILED mlp48 kept;
corpus-449 untrained; B1-B3+I2 blocked/open.

## F7/F1 (§2.43)
Ranges at fa82975 §2.20-§2.42/§2.9-§2.42 not
§2.41; comparator omission vs §2.32.10 union;
circularity threefold; §2.28.3 best PASSING +
any recorded pre-gate (conditional); layout
§2.18 condition only, §2.19 NOT discharged,
§2.20 pins still NOT discharged -- layout NOT
discharged, independent check OWED, no
discharge has occurred; sample_rate unchecked
benchmark/read_wav only (validate_audio
checks); over-long data hashes truncated
body; excess fmt unobservable on throw, stale
mask only after successful plain fmt, excess
data last-wins; write_wav drops mask only
(no valid-bits field), novelty = pin-list
attachment; truncation passes conditional,
benchmark declared-u16 divergence pin OWED.
Screen cannot run; owner §2.7b/d/e/h open.

## Form-2
Nominal DP also clears measure_cache/narrows
candidates/bases/orders; split conditions
gate explore_split, acceptance split_bits<
best_bits; filler warmup>=order necessary
only seg_off=0/no prior known, holes
propagate (wave78 unconditional form
retracted); payload alpha=0/out-of-range +
use_cross mismatch uncalled, alpha+128
signed-overflow UB, byte_limit*8 wrap;
mode-0 executed third only with cross, arith
-r first only among write_residuals sites;
section_history != uses_section_history,
decoder kind-7+declared only; wrap near-max
average not literal all-max, shipped bound
needs mean-k proof; C5 full sequence, pred=0
hits C5 z-loop else C4-alone screen. G1/G2/
G6+G3 owed; gated ON held-out 33/33 (22/33
now); probe never compiled/run; owner fix-
vs-freeze + fix-scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured, no queue position
until pre-registered). Players/GPU: unchanged,
PLAYER_OUTPUT adds fa82975 run 51369925867
completed success exact-head, apps/ unchanged
0ca8c47..fa82975, no hardware verification.
Stale sweep wave78->79/§9.56->§9.57/§2.42->
§2.43 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; historical records and
enumerations append-only, not rewritten.
Heavy work blocked by runner/RAM; light only.
