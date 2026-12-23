# Wave89 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified at
wave-89 audit, pin 2c671d4 pre-h48, partial
not a total), RAM low (~109-175Mi available),
no compression gain claimed. Four child audits
cross-checked by coordinator against source;
wave88 statements found wrong corrected
plainly, not repeated.

CI: head 40323e1 run 51431065974 completed
success exact-head (observed wave-89 audit;
that head only). Prior bc5ceda run 51428248473
completed cancelled; dcb1fd5 run 51421010163
completed cancelled; 5d2443f run 51409367272
completed success exact-head (that head only).
This head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.67)
Wave88 NEURAL account stale re wave88 itself;
wave36 = §9.14+§9.15 non-1:1; h48 qualifier
sweep named-lines only, EXTREME/ADAPTATION/
FORMAT/ROADMAP fixed wave89; within-recovery
owed +crash-before-sentinel/missing-file FAIL;
sha chain +§9.55.6/§9.59.6; RAM chain
+§9.49.3/§9.53.3, writer sites completed;
registrar argv[0] supersession corrected,
§9.58.6 restatement restored; prepare-order
extensions completed; retained 4/5/8/9 scoped;
blocker item-10s scoped, §9.66 no .10; §5
invariants kill, §7 restates. Union
min(bundle,mlp48) -0.3203% exact held-out
leaf-admission bits 790/797 leaves 111/111
e5 hybrid crops whole-file unmeasured;
mlp48 alone -0.2644%; h64 union -0.3219%
gate FAILED (required >=0.010pp, actual
+0.0016pp, missed 19,988 bits), mlp48 kept;
corpus-449 untrained. Blockers enumerated
§9.67.5 (non-exhaustive) open.

## F7/F1 (§2.53)
Calibration citations +§2.21.1/§2.22.1
amendments; bucket prohibition overbroad
retracted (fallback/labels only, hash/
normalisation stand); layout expansion
through §2.41.3+ completed; comparator
§3/§4 via §2.38.8/§2.39.1, §1/§2.1-§2.8
sections; gate-header partition/pre-gate
scope completed; wav.cpp claims conditioned
(overrun throw, fmt mutation site, accessed-
sample conditions); benchmark.py
canonicalisation debt restored; timing not
§2.28.3 in full (re-parse/cost/RSS/attempt-
record/pre-gate consequence added); §2.51.7
§4 probe correction recognised; 637MB
attachment relocated. Screen cannot run;
§2.7a/derivation/layout/check/table/probe/
calibration/coined/excerpt-asserts/expected-
hash/queue + owner §2.7b/d/e/h open
(non-exhaustive).

## Form-2
Bundled/inherit gates completed (have_best_
spec, same_spec), sites/gate-fail return,
mode-3 pre-split, residual-count floor.
Decoder any-count retracted (C4 count 0
rejected); depth F35-only. Charged headers
over/equal/understate by payload (<=254/
255-510/>=511B), wave88 overstate-only
retracted; bundled exact screened-trial only.
k citations mapped + caps/bounds; DP no
inherit emitted at all; frame gates pinned,
DP admission citation 9791-9798 corrected.
Ties bitplane/mode-3/Rice/partitioned/gap/
sparse pinned; decoder-accepted/encoder-
unemitted outlier/arith-excess/short-DP;
prev-LPC stream persistence/chains. G1/G2/G6
owed, G3 enumerated not closed, G4/G5
enforcement owed; gated ON held-out 33/33
(22/33 now); probe never compiled/run;
owner fix-vs-freeze+scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped.
Players/GPU: PLAYER_OUTPUT wave89, apps/
unchanged 0ca8c47..40323e1 (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave88->89/§9.66->§9.67/§2.52->
§2.53 across README/ADAPTATION/BENCHMARKS/
COMPETITORS/EXTREME/FORMAT/LIBRARY_MODEL/
NEURAL/PLAN/ROADMAP/PLAYER_OUTPUT/POOL;
h48 qualifier misses fixed; historical
enumerations append-only; no banner overclaim
(e8 -4.99% vs FLAC-8, behind OptimFROG/Sac,
not SOTA). Heavy work blocked runner/RAM.
