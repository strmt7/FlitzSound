# Wave97 audit (2026-12-24)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (25/33 verified at
wave-97 audit, pin 2c671d4 pre-h48, partial
not a total; newest verified
77_komiku_boss_6_swoop_attack.wav 2,003,828 B,
75_komiku_level_10_finally_together.wav e8 encode
running untouched ~141% CPU), RAM tight
(~505Mi available at spawn, ~267Mi at audit,
disk 29% used, 107G free; 4 light parallel
read-only auditors), no compression gain claimed.
Child AI/F7/form-2/stale audits cross-checked
by coordinator against source (codec.cpp
9808,10232-10238,9682-9686,9768-9772,
2030-2050,2312-2314; F7 §2.5.18/§2.57.7;
benchmark.py:37-42,94-119; apps/ diff empty
0ca8c47..66b7428); wave96 statements found
wrong corrected plainly.

CI: head 66b7428 run 51483383215 in_progress
at wave-97 audit, NOT green. Prior cd5d2f1
run 51478324711 cancelled (superseded by
concurrency), as 7d8e5f1/7fc3d32 before it;
7b6ca9c run 51463466174 completed success
exact-head (that head only). This head's CI
is whatever its exact-head run concludes;
not green until success conclusion.

## AI corpus-449 (§9.75)
§9.74.1 "full set" wrong again: omitted
wave96 sections themselves (F7 §2.60, INHERIT
wave-96, WAVE96_AUDIT) while stating scope
included wave sections; BENCHMARKS cite
:350,476-479, PLAYER_OUTPUT :52-54 wave95 /
:55-58 wave96 / :59 apps range corrected.
67 sections/66 wave labels non-1:1; retained
scope and item-10 set stand, §9.69-§9.75
items 1-5 no .10; remainder
§9.59.10/§9.60-§9.75. E_TRACK_REVIEW:129,272
exempt-or-fix OWED stands. Union
min(bundle,mlp48) -0.3203% exact held-out
leaf-admission bits 790/797 111/111 e5 hybrid
crops whole-file unmeasured; mlp48 alone
-0.2644% 784/797; h64 union -0.3219% 790/797
gate FAILED (required >=0.010pp, actual
+0.0016pp, missed 19,988 bits), mlp48 kept;
h64 alone -0.2790% 786/797; corpus-449
(244/87/118) untrained. Blockers §9.75.5
open, I2 owed.

## F7/F1 (§2.61)
637MB referent regression corrected:
intro/§1/§2.6.23 3-track-attached, §2.5.18
87-track raw upper bound with 3-track
calibration separately unmeasured (§2.57.7
split restored; §2.60 lumping retracted).
Benchmark: partial-fmt throw iff encountered
fmt sliced body <16 (over-long chunk jump
can skip it); zero-frame division per-codec
branch (flitz after encode+decode+hash,
ffmpeg after ffmpeg encode+decode+hash if
reached), inside per-codec try, recorded
error, not fatal, not conditioned on flitz
success. ROADMAP pointer is to PLAN ranked
queue generally, not item 5 specifically;
kinds 3+5 in PLAN item 5. Rest of §2.60
verified stands. Screen cannot run; owner
§2.7b/d/e/h open (non-exhaustive).

## Form-2
allow_dp (c) was wrong: top-level mode 5
NOT refused; decode_frame intercepts it as
sparse-PCM wrapper (10232-10238), routes
only modes <5,6,7 to decode_frame_plain
(10234-10235, allow_dp default true 9808);
mode-5 refusal there unreachable from
current callers. Prev-LPC 7177 default
reliance not root-only: DP interval calls
also omit prev_lpc (9682-9686,9768-9772).
Saturate-to-0 no-fire: bytes_emitted()==0
at every plane-start check (702,1628);
final-plane emission does not fire;
admission 1872-1873 rechecked 2227-2229.
Header 17 never standalone: C4-alone base
before C4 extras (trials 2030-2050; decoder
throws if neither C4 nor C5, 2312-2314);
only 25 (C5-alone) complete no-C4 header.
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
Players/GPU: PLAYER_OUTPUT wave97, apps/
unchanged 0ca8c47..66b7428 (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented, unsigned AAB/MSIX,
Lavapipe correctness-only.
Stale sweep wave96->97/§9.74->§9.75/§2.60->
§2.61, held-out 25/33 re-observed and
re-attributed wave-97, across README/
BENCHMARKS/COMPETITORS/EXTREME/LIBRARY_MODEL/
NEURAL/PLAN/ROADMAP/PLAYER_OUTPUT/POOL;
historical enumerations append-only; no
banner overclaim (e8 -4.99% vs FLAC-8
held-out, behind OptimFROG/Sac, not SOTA).
Heavy work blocked runner/RAM/e8 encode.
