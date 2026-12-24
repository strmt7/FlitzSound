# Wave94 audit (2026-12-24)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (24/33 verified at
wave-94 audit, pin 2c671d4 pre-h48, partial
not a total; newest verified
81_cullah_soul_hip_hop.wav 2,101,313 B,
next held-out e8 encode running untouched),
RAM tight (~134Mi available at spawn, ~313Mi
at audit, load ~1.5-3.7, disk 29% used;
4 light parallel auditors), no compression
gain claimed. Child AI/F7/form-2/stale audits
cross-checked by coordinator against source
(corpus_splits.py falsy-file, ai449_gate
serialisers :428/:476, codec.cpp header_bits
13/21 vs written 17/25, range_coder finish,
apps/ diff empty 0ca8c47..7fc3d32 spot-
verified); wave93 statements found wrong
corrected plainly.

CI: head 7fc3d32 run 51468798881 in_progress
at wave-94 audit, NOT green. Prior 7b6ca9c
run 51463466174 completed success exact-head
(that head only). This head's CI is whatever
its exact-head run concludes; not green until
success conclusion.

## AI corpus-449 (§9.72)
Enumeration cite set completed (NEURAL:3,1926,
1935; ROADMAP:38 both ranges, :43 §9.19 start;
full wave94 set §9.72.1); COMPETITORS "only
site" narrowed to count-pointer/h48-sweep
(ROADMAP:43 lag separate); BENCHMARKS:350
"exact held-out" added; E_TRACK_REVIEW:129,272
exempt-or-fix OWED stands; serialiser label
corrected (object builders :559,586,599,617,646
vs canonical_json :428/canonical_json_bytes
:476, identity_of_file :572 interleaved);
I2 ratification incl. whether recipe-affecting
restored (§9.64.5/§9.68.5); 64 sections/63 wave
labels non-1:1; retained scope and item-10 set
stand, §9.69-§9.72 items 1-5 no .10; remainder
§9.59.10/§9.60-§9.72 (WAVE93 dropped §9.59.10).
Union min(bundle,mlp48) -0.3203% exact held-out
leaf-admission bits 790/797 111/111 e5 hybrid
crops whole-file unmeasured; mlp48 alone
-0.2644% 784/797; h64 union -0.3219% 790/797
gate FAILED (required >=0.010pp, actual
+0.0016pp, missed 19,988 bits), mlp48 kept;
h64 alone -0.2790% 786/797; corpus-449
(244/87/118) untrained. Blockers §9.72.5 open,
I2 owed.

## F7/F1 (§2.58)
§2.14.3 pinned not owed; pinned-fields+owed-
remainder for §2.33.4/§2.34.5/§2.31.4/§2.25.2;
§2.12 relevance overbroad, header classification
only; queue origin §2.41.1; calibration rule vs
IDs split. Bucket falsy-file corrected (selected
and strip-crashes :18; empty-string key "");
top-level non-dict, tracks float/bool, dict
file, coerced JSON keys + mixed-key sort crash,
NaN/duplicate-key acceptance, raw performer,
surrogate scope. Gate partition §2.32.3
resurrection retracted (§2.50.3 narrowing).
Timing pinned vs owed separated (§2.24.5 owed
only, §2.22.2/§2.32.8 owed, §2.34.8 e-null
restored). wav trailing conditions completed
(>=44B, alignment under truncated values, fmt
validity), duplicate qualifications, alloc
failure, write_wav bits 9-15/17-23/25-31
unreadable output. benchmark unvalidated
sample_rate/byte_rate/block_align, per-codec
try vs wav_pcm_info outside try, 12B case,
duplicate order qualifications. 637MB referents
completed (§3 Denominators, §4 without),
section cites govern, omission claims summary-
scoped, §2.7f scope difference. Screen cannot
run; §2.7a/derivation/layout/check/table/probe/
calibration/coined/excerpt-asserts/parse-87+33/
expected-hash/queue/stage-table/identity-slots/
encoder-pin/pre-gate/comparator/FORMAT/
relocation/union/canonicalisation + owner
§2.7b/d/e/h open (non-exhaustive).

## Form-2
Done gates include flags + best_spec.kind<2,
per node, gate-fail does not consume;
run_mode3_final no done flag, twice/node,
bundled/inherit never on winning ordinary
split; re-offer conditions, inherit implies
bundled ran, <=6 trials/trial_bundled, empty
screening consumption. payload_limit window
stands, header_bits undercounts written header
by 4 (13/21 vs 17/25); saturate vs early-return
NOT equivalent (payload_limit=0 band); "no ratio
impact" corrected (fixing can change output
size; no correctness/incumbent regression);
byte_limit/payload_limit/write limits separated;
owner fix-vs-freeze OPEN, not fixed docs wave.
Arith limiter pre-1024th only, no pre-finish;
finish pending_old+2 bits + 0-7 pad, finite per
trial uncapped. Selection charged not exact
(arith/bitplane/mode-3 overcharge <=254, exact
255..510, undercharge >=511); excess min exact,
0-branch dead. Sparse conjuncts separated
(256 bitplane/mode-3 only, bundled 1024, inherit
neither; entropy_effort with_mode3 only; grid
lane 0 relaxes e>=9, decimation tlen). Prev-LPC
fallbacks separated, frame+stream+trial, DP
encoder never inherits / DP decoder accepts
form-0, kind 6 updates neither. G1/G2/G6 owed,
G3 enumerated not closed, G4/G5 enforcement
owed; gated ON held-out 33/33 (24/33 now);
probe never compiled/run; owner decision OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped
(262,144-sample crops, e6, 9/9, -0.218% total,
no banner number without that scope).
Players/GPU: PLAYER_OUTPUT wave94, apps/
unchanged 0ca8c47..7fc3d32 (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave93->94/§9.71->§9.72/§2.57->
§2.58/23/33->24/33 across README/BENCHMARKS/
COMPETITORS/EXTREME/LIBRARY_MODEL/NEURAL/
PLAN/ROADMAP/PLAYER_OUTPUT/POOL; historical
enumerations append-only; no banner overclaim
(e8 -4.99% vs FLAC-8, behind OptimFROG/Sac,
not SOTA). Heavy work blocked runner/RAM/e8
encode.
