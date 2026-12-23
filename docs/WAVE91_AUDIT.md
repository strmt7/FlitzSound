# Wave91 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified at
wave-91 audit, pin 2c671d4 pre-h48, partial
not a total), e8 crop55 encode running
untouched, RAM low (~226-699Mi available,
parallelism 3 light auditors), no compression
gain claimed. Three child audits cross-checked
by coordinator against source (ADAPTATION:458,
wav.cpp trailing loop, allow_arith vacuity
spot-verified); wave90 statements found wrong
corrected plainly, not repeated.

CI: head fc56865 run 51443301890 in_progress
at wave-91 audit (NOT green). Prior 6fed7c7
run 51437815393 in_progress at wave-90 audit;
40323e1 run 51431065974 completed success
exact-head (that head only). This head's CI is
whatever its exact-head run concludes; not
green until success conclusion.

## AI corpus-449 (§9.69)
Wave90 enumeration 59 labels/60 sections,
PLAN/ROADMAP also advanced; ADAPTATION:458
(§9.68 456 stale), E_TRACK_REVIEW:129,272
exempt-or-fix OWED unsourced append-only,
COMPETITORS wave-89 qualifier fixed; recovery
"completed" retracted, sentinel-partial
+§9.47.4/§9.48.4, sha +§9.54.6/§9.59.6/
§9.62.6; RAM/writer/registrar chains completed
non-exhaustive, sole includer uncompiled;
prepare +§9.54-§9.59, buffering §9.63.5 not
§9.63.3 (reversed label retracted), bare .5
pin; retained combined citations corrected
(not inside §9.54.3, not §9.56.3-§9.63.3);
item-10 union incl. §9.46.10, base §9.42.7;
§7 list non-exhaustive, B2/B3 descriptors,
remainder §9.60-§9.68. Union
min(bundle,mlp48) -0.3203% exact held-out
leaf-admission bits 790/797 111/111 e5
hybrid crops whole-file unmeasured; mlp48
alone -0.2644%; h64 union -0.3219% gate
FAILED (required >=0.010pp, actual
+0.0016pp, missed 19,988 bits), mlp48 kept;
h64 alone -0.2790% 786/797; corpus-449
untrained. Blockers §9.69.5 open, I2 body owed.

## F7/F1 (§2.55)
Dump-field "completed" retracted (§2.10.3/
§2.10.6/§2.11.1/§2.15-§2.22, §2.13/§2.14
separate); stage table + dropped debts
restored, calibration identity split;
bucket argv-order/missing-tracks/type/
whitespace, §2.21.1 :26->:27; comparator
union non-exhaustive, circularity property
not item, PLAN/ROADMAP omissions; gate/
pre-gate §2.33.7/encoder-pin restored;
wav.cpp trailing<8 ignored-as-chunk,
mutation by throw site, declared/stored
aliasing 272/288, write_wav :95-125;
benchmark samples>0/zero-frame/mask/
truncation, trailing-partial cases, hash
provenance separate; timing narrowed
§2.42.2; 637MB bound-wording sites separate
from 3-track attachment, neither verified
nor dump bound. Screen cannot run;
§2.7a/derivation/layout/check/table/probe/
calibration/coined/excerpt-asserts/expected-
hash/queue/stage-table + owner §2.7b/d/e/h
open (non-exhaustive).

## Form-2
Mode-3 8413 caller-gated (effort>=5 &&
have_best_spec, incumbent, kind0/1 none),
parent DDS also unrun on close-gate fail;
allow_arith vacuous never cleared, bundled
via inherit too, done only on gate pass;
depth DP formula encoder>=decoder, negative
not DP case; byte_limit periodic abandonment
not cap, finish >=1B; tie layers completed;
submode-0 decoder-unemitted, alpha=0, C5
partner-known, small bitplane, zero-length
payloads, "completed" retracted; DP retained
bundled/mode-3 lanes; prev-LPC kind0/1/6.
G1/G2/G6 owed, G3 enumerated not closed,
G4/G5 enforcement owed; gated ON held-out
33/33 (22/33 now); probe never compiled/run;
owner fix-vs-freeze+scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped.
Players/GPU: PLAYER_OUTPUT wave91, apps/
unchanged 0ca8c47..fc56865 (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave90->91/§9.68->§9.69/§2.54->
§2.55 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL (ADAPTATION/FORMAT no
wave90 pointers, unchanged); historical
enumerations append-only; no banner overclaim
(e8 -4.99% vs FLAC-8, behind OptimFROG/Sac,
not SOTA). Heavy work blocked runner/RAM/e8.
