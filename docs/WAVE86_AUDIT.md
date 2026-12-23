# Wave86 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total, still
encoding 55_kimiko since 17:42 UTC), RAM low
(~94-395Mi available during wave), no
compression gain claimed. Four child audits
cross-checked by coordinator (spot-verified
codec.cpp arith-before-bitplane 2123-2140,
NEURAL hybrid wording, section numbers
§9.63/§2.49, apps/ unchanged 0ca8c47..be33897;
wave85 statements found wrong corrected
plainly below, not repeated).

CI: head be33897 exact-head run 51416090739
in_progress at wave86 commit time (NOT green;
checked before committing). Prior 5d2443f run
51409367272 completed success exact-head (that
head only); 81a6b2b/0aacb1e success exact-head
(those heads only); f86c578/61c9bdc cancelled.
This head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.64)
§9.63 corrections: header clause count,
registrar chain §9.51.6/§9.55.6/§9.56.6 split
history, sha source §9.53.6, mode-split vs
within-mode pairing distinct, retractions
non-exhaustive, bare-".5" self-binding; OpenMP
recording inference/[COINED], openat2 blocker
conditional; snapshot source §9.41.6, owed
lists non-exhaustive; parity restatements,
writer sub-items; retained-list range,
[COINED] scope, splits-validation conjunct,
buffering tree-only decision; registrar/G3
partial lists, G1 reorder, equality-not-
required, companion+.partial- [COINED]; chain
non-duplicative unproven, item-10s stand,
blocker examples, I2 WHETHER, §5 disclosure
vs binding, hybrid restored inline.
h48 -0.3203% exact held-out leaf-admission
111/111 e5 hybrid crops whole-file unmeasured;
h64 FAILED mlp48 kept; corpus-449 untrained;
B1-B3+I1/I3-I6+env/threads/RAM-safe+I2 open.

## F7/F1 (§2.50)
§2.48-as-amended carry-forward (wave85 header
false, resurrection risk); calibration identity
scoped, dump pins stand; A/B probe-header/
performer/halt/serialization; comparator origin
§2.12.3, chain gaps, calibration queue/blocker;
gate-header partition remainder only; wav.cpp
ranges/thresholds/independent fmt-data/write
truncation; benchmark chunk-supplied fmt/data,
validation partly pinned; §4 mention vs blocker
omission, eligibility named; assert timing
stages, 87 scope; footer carried; §3/§4 tail
named (637MB, Arms, Sequencing, next-steps).
Screen cannot run; §2.7a/derivation/layout/
check/table + owner §2.7b/d/e/h open.

## Form-2
INT64_MIN order inverted wave85: arith first,
abandonment exception, bundled reachability
conditions; depth retained-records only, 7342
consumption, mode-3 allow_arith/n>=256, fourth
comparison; wrapped-modes swapped+sparse, DP
c8/len gates; payload alpha conditional,
admission incumbent-wrap conditional; inherit
lpc_source mislabel broader, constant_value
dumped-only; probe shift hazard pre-guard,
order ranking loop, seg_len cast caveat.
G1/G2/G6 owed, G3 enumerated not closed,
G4/G5 pinned/narrowed; gated ON held-out
33/33 (22/33 now); probe never compiled/run;
owner fix-vs-freeze+scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured, no queue position
until pre-registered); B14 crop-scoped only.
Players/GPU: PLAYER_OUTPUT wave86, apps/
unchanged 0ca8c47..be33897, no hardware
verification, WASAPI exclusive not implemented.
Stale sweep wave85->86/§9.63->§9.64/§2.49->
§2.50 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; historical records/
enumerations append-only (wave-86 entries
appended), not rewritten; no banner overclaim
found (e8 -4.99% vs FLAC-8, behind OptimFROG/
Sac, not SOTA everywhere). Heavy work blocked
by runner/RAM; light only.
