# Wave84 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total), RAM
critically low (~105-161Mi available during
wave), no compression gain claimed. Four child
audits cross-checked by coordinator (spot-
verified §9.61 header/parity attribution,
wav.cpp:53/60-89/97-111, form-2 pin line,
PLAYER_OUTPUT CI lag; wave83 statements found
wrong corrected plainly below, not repeated).
Push deliberately held until prior exact-head
CI concluded, to stop 30-min pushes cancelling
CI pre-conclusion (wave83 lesson).

CI: head 81a6b2b exact-head run 51403350535
completed success exact-head (that head only;
observed before wave84 push, held for this
conclusion). Prior 0aacb1e run 51396161380 completed
success exact-head (that head only);
f86c578/61c9bdc/302fce8 cancelled; fa82975
run 51369925867 completed success exact-head
(that head only). This head's CI is whatever
its exact-head run concludes; not green until
success conclusion.

## AI corpus-449 (§9.62)
§9.61 corrections: §9.61 governs clause +
[COINED]/authorises-nothing restored;
registrar EQUALITY chain incl. §9.61.6,
§9.55.6 superseded excluded, earlier pins
separate; §9.61.5 ambiguous (combined vs
5-buffering); trace full union, unlisted-flag
item-9, OpenMP allowed, openat2 non-smoke
recording OWED; leap-second restored;
parity:261 §9.50.3 alone from §9.49.3 :260;
conflation §9.59 origin, item-1/9 share
open-flag; recovery list partial OWED;
parent strip §9.50.6, nine-input restored,
sha/bytes rule, equality reconciled; heldout
companion/earlier-output, bundle.txt final331
pinned, incumbent/.partial- OWED; chain ends
§9.61.1-9, blockers incl. B2+§9.18.3(a);
PLAN complete wave82, only NEURAL lagged.
h48 -0.3203% exact held-out leaf-admission
111/111 e5 crops whole-file unmeasured; h64
FAILED mlp48 kept; corpus-449 untrained;
B1-B3+I1/I3-I6+env/threads/RAM-safe+I2 open.

## F7/F1 (§2.48)
§2.7g dump identity stands via §2.9.4 (not
superseded), A/B derivation owed only; no
explicit §2.7g deletion, implicit omission
§2.35.1/§2.36.2/§2.37.2; comparator chain
partial (§2.21/§2.22/§2.27.4 origins, "+later"
undefined), restatement OWED; blockers
stage-scoped illustrative; pre-gate origin
§2.28.3 flagged §2.29.1, partition +§2.34.3;
layout §2.12.3 origin to §2.20 residuals, NOT
discharged; data stored planar, truncation
wav.cpp:97/100/107 only (:108 range-safe,
:111 re-emit); benchmark last-encountered,
zero-frame canonicalisation OWED; eligibility
full (kinds 3+5, final-incumbent, hybrid
skipped, second decoded stream); E2 S7/S8
scoped, §4 credited; derivation 3+33 staged,
expected-hash restored. Screen cannot run;
§2.7a/derivation/layout/check/table + owner
§2.7b/d/e/h open.

## Form-2
Pin corrected 2c671d4 (gate NOT met 22/33);
dump depth plain =decoder, DP differs;
gain-trend depth inert; mode-3/DP gates
e>=8, F35 max(depth,0), 9793 DP-frame;
filler warmup OOB, shift 32..63; C4 masked
always via caller, payload shipped reach
OWED admission exact; max_z dead, bundled
unreachable shipped, allow_arith hypothetical;
inherit constant/cache/lpc_source qualified
(mislabel risk); coeffs kind2 exception,
kind6 cited, validate kind-scoped; rice wrap
count, probe warmup harmless, C5 pred0-or-
unknown, screens distinct. G1/G2/G6+G3 owed;
gated ON held-out 33/33 (22/33 now); probe
never compiled/run; owner fix-vs-freeze+scope
OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured, no queue position
until pre-registered); B14 crop-scoped only.
Players/GPU: PLAYER_OUTPUT adds 81a6b2b run
51403350535 success exact-head that-head-only,
apps/
unchanged 0ca8c47..81a6b2b, no hardware
verification, WASAPI exclusive not implemented.
Stale sweep wave83->84/§9.61->§9.62/§2.47->
§2.48 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL; historical records/
enumerations append-only, not rewritten; no
banner overclaim found (e8 -4.99% vs FLAC-8,
behind OptimFROG/Sac, not SOTA everywhere).
Heavy work blocked by runner/RAM; light only.
