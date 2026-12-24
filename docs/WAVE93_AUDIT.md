# Wave93 audit (2026-12-24)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (23/33 verified at
wave-93 audit, pin 2c671d4 pre-h48, partial
not a total; newest verified
82_cullah_microphone_city.wav 2,350,287 B,
next held-out e8 encode running untouched),
RAM tight (~517Mi available at spawn, load
~2-4.6, disk 107G avail; 4 light parallel
auditors), no compression gain claimed.
Child AI/F7/form-2/stale audits cross-checked
by coordinator against source (COMPETITORS
wave-91 pointer, ROADMAP:43/44, wav.cpp
uint8 truncation, codec.cpp:1809 underflow,
range_coder.hpp finish :57, ai449_gate
serialisers, E_TRACK_REVIEW:129,272 spot-
verified); wave92 statements found wrong
corrected plainly.

CI: head 7b6ca9c run 51463466174 completed
success exact-head (that head only; was
in_progress at spawn, NOT green then).
Prior 5e55dfb run 51448182410 completed
success exact-head (that head only). This
head's CI is whatever its exact-head run
concludes; not green until success conclusion.

## AI corpus-449 (§9.71)
ROADMAP:43 interior enumeration ended §9.68
(sole includer :44, §9.70.1 label corrected),
§9.69+§9.70+§9.71 appended wave93; PLAN
:316,323,331; COMPETITORS:20 stale wave-91
count pointer fixed 23/33 wave-93;
E_TRACK_REVIEW:129 leaf-admission, :272
exact-leaf only, qualifiers omitted,
exempt-or-fix OWED; h48 sweep non-exhaustive
(7 more sites re-verified); serialiser
starts :559,586,599,617,646, ratio_json to
:652, write_canonical_json_once :658-672;
non-1:1 section/wave qualifier restored;
retained scope and item-10 set stand,
§9.69-§9.71 items 1-5 no .10; remainder
§9.60-§9.71. Union min(bundle,mlp48)
-0.3203% exact held-out leaf-admission bits
790/797 111/111 e5 hybrid crops whole-file
unmeasured; mlp48 alone -0.2644%; h64 union
-0.3219% 790/797 gate FAILED (required
>=0.010pp, actual +0.0016pp, missed 19,988
bits), mlp48 kept; h64 alone -0.2790%
786/797; corpus-449 untrained. Blockers
§9.71.5 open, I2 owed.

## F7/F1 (§2.57)
Header pinned-vs-owed split (§2.12.3/
§2.33.4/§2.34.5 owed, §2.31.4 omitted),
topic-not-section separation, queue origins;
bucket track/tracks-type, truthy-only strip,
JSON-key/unhashable, invalid-JSON, surrogate,
duplicate-argv cases; comparator schemas
origins, summary-scoped omissions, present-
tense circularity; gate partition +§2.32.3/
§2.33.2, preflight/pre-gate split, narrowed/
widened restored, encoder-pin owed cites;
wav.cpp alias mod classes (bits congruent
{8,16,24,32} mod 256, channels 1-8 mod 256;
wave92 k=1 sets corrected), duplicate
fmt/data last-wins; benchmark later-partial-
fmt, pcm_bytes truncated, order-independent
duplicates, zero-frame div-by-zero :114,
unvalidated fmt fields; timing vs mechanics
separated, timing specifics; 637MB referents
split (§2.5.18 87-track bound vs 3-track
unmeasured), neither verified nor dump
bound. Screen cannot run; §2.7a/derivation/
layout/check/table/probe/calibration/coined/
excerpt-asserts/expected-hash/queue/stage-
table/identity-slots/encoder-pin/pre-gate/
comparator + owner §2.7b/d/e/h open
(non-exhaustive).

## Form-2
Done-flag full gates, bundled re-offered via
inherit try_exact (lambda once-only only),
run_mode3_final never offers bundled, empty-
trial consumption mechanisms; payload_limit
underflow window sharpened (header_bits/8 in
{byte_limit-3,-2,-1}, SIZE_MAX-2..SIZE_MAX;
real code bug codec.cpp:1809, abandonment/
perf only, admission strict-exact, production
reachability unproven, owner fix-vs-freeze
OPEN, not fixed this docs wave); limit checks
complete-bytes only, byte_limit=0 abandons
nothing pre-first-plane, finish pending_+1
bits unbounded, range_coder cite :57-67;
governing limits heuristic vs exact selection;
sparse-inner cites/conjuncts, grid lane 6
effort>=9 floor; prev-LPC encoder mirror,
frame-local. G1/G2/G6 owed, G3 enumerated not
closed, G4/G5 enforcement owed; gated ON
held-out 33/33 (23/33 now); probe never
compiled/run; owner fix-vs-freeze+scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped
(262,144-sample crops, e6, 9/9, -0.218% total,
no banner number without that scope).
Players/GPU: PLAYER_OUTPUT wave93, apps/
unchanged 0ca8c47..7b6ca9c (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave92->93/§9.70->§9.71/§2.56->
§2.57/22/33->23/33 across README/BENCHMARKS/
COMPETITORS/EXTREME/LIBRARY_MODEL/NEURAL/
PLAN/ROADMAP/PLAYER_OUTPUT/POOL (two
pre-existing lags fixed: COMPETITORS inner
wave-91, ROADMAP §9.68 enumeration);
historical enumerations append-only; no
banner overclaim (e8 -4.99% vs FLAC-8,
behind OptimFROG/Sac, not SOTA). Heavy work
blocked runner/RAM/e8 encode.
