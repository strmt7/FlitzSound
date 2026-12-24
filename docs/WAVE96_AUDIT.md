# Wave96 audit (2026-12-24)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (25/33 verified at
wave-96 audit, pin 2c671d4 pre-h48, partial
not a total; newest verified
77_komiku_boss_6_swoop_attack.wav 2,003,828 B,
75_komiku_level_10_finally_together.wav e8 encode
running untouched), RAM critical (~275Mi
available at spawn, ~78-90Mi at audit, load
~3.3-4.2, disk 29% used; 3 light parallel
auditors), no compression gain claimed.
Child AI/F7/form-2/stale audits cross-checked
by coordinator against source (codec.cpp
7177/7189/8517/9372-9376, 1804-1809, 2276,
9818-9822, 10274-10277, 7364-7365, 8409-8410,
8424-8426, 8888-8890; corpus_splits.py:18,29;
benchmark.py:37-39,45; wav.cpp:40-57,67-70,
112-122; apps/ diff empty 0ca8c47..cd5d2f1);
wave95 statements found wrong corrected
plainly.

CI: head cd5d2f1 run 51478324711 in_progress
at wave-96 audit, NOT green. Prior 7d8e5f1
run 51474108351 cancelled (superseded);
7b6ca9c run 51463466174 completed success
exact-head (that head only). This head's CI
is whatever its exact-head run concludes;
not green until success conclusion.

## AI corpus-449 (§9.74)
§9.73.1 "full set" wrong again: omitted
PLAYER_OUTPUT:52-54 CI append and wave95
sections (F7 §2.59, INHERIT wave-95) while
including PLAN:291,339/ROADMAP:46; scope
restated, full §9.74 set in §9.74.1.
PLAN:229-240 interior unchanged wave95.
66 sections/65 wave labels non-1:1; retained
scope and item-10 set stand, §9.69-§9.74
items 1-5 no .10; remainder
§9.59.10/§9.60-§9.74. E_TRACK_REVIEW:129,272
exempt-or-fix OWED stands. Union
min(bundle,mlp48) -0.3203% exact held-out
leaf-admission bits 790/797 111/111 e5 hybrid
crops whole-file unmeasured; mlp48 alone
-0.2644% 784/797; h64 union -0.3219% 790/797
gate FAILED (required >=0.010pp, actual
+0.0016pp, missed 19,988 bits), mlp48 kept;
h64 alone -0.2790% 786/797; corpus-449
(244/87/118) untrained. Blockers §9.74.5
open, I2 owed.

## F7/F1 (§2.60)
Governs scope extended (WAVE95/PLAN/ROADMAP
summaries, pre-amendment §3/§4); §2.12.2 also
§2.13.1/§2.14.1-2, §2.12.5 also §2.20.2,
§2.21.2 owner-e part only; entropy-offset
encoding pinned §2.15.4/§2.17.2 not owed,
layout discharge owed; queue both-claim
§2.41.1 mis-cites §2.38.2, identity unproven
§2.42.2; calibration rule §2.51 header,
execution owed §2.50-§2.53. Bucket: truthy
encodable performer, -Infinity, repeated NaN
duplicate keys/sort crash, 0/False/0.0
collision first-key spelling. Gate e/h
value-conditional, arm outside-markers
insufficiency not pinned, b/d rules owed,
pre-gate/encoder-pin restored. wav bits>=40
UB accessed-sample only, output conditional
on write completion, duplicate throws
full-header only + bad format/sub-format.
benchmark partial-fmt sliced-body <16 only,
division/KeyError ordering, audio_format not
new, decoded-inside-try flitz-only. Timing
§2.24.5 scope + e8-not-reopened vs §2.34.8
reconcile owed. PLAN DP naming-only, ROADMAP
kinds pointer to PLAN; 637MB §2.57.7 already
named §2.7, "was wrong" itself wrong; footer
restored. Screen cannot run; owner
§2.7b/d/e/h open (non-exhaustive).

## Form-2
Prev-LPC root relies 7177 (9372-9376);
saturate-to-0 no-fire underflow exception
(wave-95 "only" wrong); header 17/25 base/
no-C4, delta 4; allow_dp three-way split
(sparse-inner/top-level-inner/mode-5);
kind-6 left/right/whole-node preservation,
right-child parent loss vs decoder retention.
G1/G2/G6 owed, G3 enumerated not closed,
G4/G5 enforcement owed; gated ON held-out
33/33 (25/33 now); probe never compiled/run;
owner fix-vs-freeze OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped
(262,144-sample crops, e6, 9/9, -0.218% total,
no banner number without that scope).
Players/GPU: PLAYER_OUTPUT wave96, apps/
unchanged 0ca8c47..cd5d2f1 (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave95->96/§9.73->§9.74/§2.59->
§2.60, held-out 25/33 re-attributed wave-96,
across README/BENCHMARKS/COMPETITORS/EXTREME/
LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; historical enumerations
append-only; no banner overclaim (e8 -4.99%
vs FLAC-8, behind OptimFROG/Sac, not SOTA).
Heavy work blocked runner/RAM/e8 encode.
