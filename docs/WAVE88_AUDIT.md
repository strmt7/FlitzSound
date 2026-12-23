# Wave88 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified at
wave-88 audit, pin 2c671d4 pre-h48, partial
not a total), RAM low (~127-234Mi available),
no compression gain claimed. Four child audits
cross-checked by coordinator; wave87 statements
found wrong corrected plainly, not repeated.

CI: head bc5ceda run 51428248473 in_progress
at wave88 commit preparation (NOT green;
polled before push, see commit message for
conclusion at push time). Prior dcb1fd5 run
51421010163 completed cancelled; be33897 run
51416090739 completed cancelled; 5d2443f run
51409367272 completed success exact-head
(that head only). This head's CI is whatever
its exact-head run concludes; not green until
success conclusion.

## AI corpus-449 (§9.66)
Wave87 NEURAL enumeration account incomplete
(three ranges advanced); h48 leaf-admission/e5
hybrid qualifier missing in README/COMPETITORS/
BENCHMARKS/PLAN/EXTREME, fixed wave88;
within-recovery pairing conditional (§9.42.1),
owed-narrowing retracted; RAM/registrar/order
citation chains corrected (§9.58.6/§9.45.1
retracted); retained examples non-exhaustive;
item-10s §9.49.10/§9.51.10/§9.52.10 added,
§9.64/§9.65 have no .10; §5 disclosures this
round only, kill is §7. Union min(bundle,mlp48)
-0.3203% exact held-out leaf-admission bits
790/797 leaves 111/111 e5 hybrid crops
whole-file unmeasured; mlp48 alone -0.2644%;
h64 union -0.3219% gate FAILED, mlp48 kept;
corpus-449 untrained. B1-B3+I1/I3-I6+env/
threads/RAM-safe+I2 + §9.59.10/§9.63.10 open
(non-exhaustive).

## F7/F1 (§2.52)
§2.51 header resurrection rule inverted,
governs scope narrowed; calibration citations
completed (§2.9.6/§2.20.1), replaced[] owed;
A/B hash shorthand lost per-file newline,
verbatim §2.11.5 restored; comparator union
adds code/§3/§4/competitors JSON/named tools,
circularity threefold; gate-header value-
conditional/classifications restored; wav.cpp
and benchmark.py edge cases completed; timing
§2.28.3 restored in full; §2.50.6/§2.50.8
stand. Screen cannot run; §2.7a/derivation/
layout/check/table/probe/calibration/coined/
excerpt-asserts/expected-hash/queue + owner
§2.7b/d/e/h open (non-exhaustive).

## Form-2
Bundled universal gate false: inherit variant
trials bundled+mode-3 after bundled_done
(7500); 8466 split-close-DDS not leaf-return.
Depth/mode-3 gate encoder-only, decoder accepts
any count/effort. Selection charged-size not
exact except bundled admission; tie order
pinned. Decoder Rice k=31 / partitioned order
0,7 accepted, encoder-unemitted. DP inherit
encoder/decoder asymmetry; frame order
swapped->DP->sparse pinned. G1/G2/G6 owed,
G3 enumerated not closed, G4/G5 enforcement
owed; gated ON held-out 33/33 (22/33 now);
probe never compiled/run; owner
fix-vs-freeze+scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped.
Players/GPU: PLAYER_OUTPUT wave88, apps/
unchanged 0ca8c47..bc5ceda (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave87->88/§9.65->§9.66/§2.51->
§2.52 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; ROADMAP §9.18-9.64 lag
(missed wave87) corrected to 9.66; historical
enumerations append-only; no banner overclaim
(e8 -4.99% vs FLAC-8, behind OptimFROG/Sac,
not SOTA). Heavy work blocked runner/RAM.
