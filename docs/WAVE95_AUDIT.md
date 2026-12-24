# Wave95 audit (2026-12-24)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (24/33 verified at
wave-95 audit, pin 2c671d4 pre-h48, partial
not a total; newest verified
81_cullah_soul_hip_hop.wav 2,101,313 B,
77_komiku_boss_6_swoop_attack.wav e8 encode
running untouched), RAM critical (~163Mi
available at spawn, ~80Mi at audit, load
~1.9-4.0, disk 29% used; 3 light parallel
auditors), no compression gain claimed.
Child AI/F7/form-2/stale audits cross-checked
by coordinator against source (prev_lpc
default codec.cpp:7177, method bits :2276,
allow_dp mode>4 :9822, has_last_lpc clear
:7364-7365, benchmark.py:45 audio_format
discard, F7 §2.7 637MB referent, I2 qualifier
§9.67.5, apps/ diff empty 0ca8c47..7d8e5f1);
wave94 statements found wrong corrected
plainly.

CI: head 7d8e5f1 run 51474108351 in_progress
at wave-95 audit, NOT green. Prior 7fc3d32
run 51468798881 cancelled (superseded);
7b6ca9c run 51463466174 completed success
exact-head (that head only). This head's CI
is whatever its exact-head run concludes;
not green until success conclusion.

## AI corpus-449 (§9.73)
§9.72.1 "full set" retracted: omitted
ROADMAP:46, PLAN:291,339 enumeration sites;
full §9.73 set in §9.73.1. I2 cite set
completed (§9.64.5/§9.67.5/§9.68.5; §9.72.5
omitted §9.67.5). 65 sections/64 wave labels
non-1:1; retained scope and item-10 set
stand, §9.69-§9.73 items 1-5 no .10;
remainder §9.59.10/§9.60-§9.73.
E_TRACK_REVIEW:129,272 exempt-or-fix OWED
stands. Union min(bundle,mlp48) -0.3203%
exact held-out leaf-admission bits 790/797
111/111 e5 hybrid crops whole-file
unmeasured; mlp48 alone -0.2644% 784/797;
h64 union -0.3219% 790/797 gate FAILED
(required >=0.010pp, actual +0.0016pp,
missed 19,988 bits), mlp48 kept; h64 alone
-0.2790% 786/797; corpus-449 (244/87/118)
untrained. Blockers §9.73.5 open, I2 owed.

## F7/F1 (§2.59)
§2.12.6 cite corrected (§2.55.1/§2.52.1/
§2.21.1, not §2.54.1); §2.12.4 relevance
unaddressed; header pinned/owed binary
reclassified pinned-fields+owed-remainder
(§2.14.4/§2.13.2/§2.13.3/§2.14.6); queue
origin §2.38.2+§3 not §2.41.1; calibration
rule §2.52 header, execution owed §2.50.
Bucket key cases need valid performer;
NaN/Infinity keys, True/1/1.0 collision.
Gate partition §2.52.3 additions restored.
wav unreadable-output set widened (bits
0-7/33-39/>=40, channels 0/9-255, duplicate
overrun/fmt throws). benchmark audio_format
unvalidated added, conditional division/
KeyError, partial-fmt EOF, decoded-inside-try
contrast. §2.23.5 [COINED] ratification owed;
§2.24.5 owed list in full; §2.21.2 stands;
§2.34.8 effort conflict restored. ROADMAP
kinds / PLAN DP-delta omissions whole-document;
637MB §2.7 referent added. Screen cannot run;
owner §2.7b/d/e/h open (non-exhaustive).

## Form-2
Prev-LPC default cite 7177 (not 8517);
saturate-to-0 qualified (non-underflow band
only vs early-return, removes candidates vs
wrap); decoder method bits 2276 added;
allow_dp=false refuses inner modes 5/6/7;
kind-6 encoder clears has_last_lpc vs decoder
prev survives. G1/G2/G6 owed, G3 enumerated
not closed, G4/G5 enforcement owed; gated ON
held-out 33/33 (24/33 now); probe never
compiled/run; owner fix-vs-freeze OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped
(262,144-sample crops, e6, 9/9, -0.218% total,
no banner number without that scope).
Players/GPU: PLAYER_OUTPUT wave95, apps/
unchanged 0ca8c47..7d8e5f1 (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave94->95/§9.72->§9.73/§2.58->
§2.59, held-out 24/33 re-attributed wave-95,
across README/BENCHMARKS/COMPETITORS/EXTREME/
LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; historical enumerations
append-only; no banner overclaim (e8 -4.99%
vs FLAC-8, behind OptimFROG/Sac, not SOTA).
Heavy work blocked runner/RAM/e8 encode.
