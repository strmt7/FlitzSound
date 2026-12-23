# Wave82 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified, pin
2c671d4 pre-h48, partial not a total), RAM
critically low (~117-249Mi available during
wave), no compression gain claimed. Four child
audits cross-checked by coordinator (spot-
verified §9.42.4 writer-bounds citation error,
§2.9 closure of §2.7c/g at F7_F1_SPEC:754-756
+ §2.36.2 deletion order, split-return
codec.cpp:8468-8470, C5 partner-unknown
1899-1901/1945-1947, missing §2.39/§9.52
enumerations; wave81 statements found wrong
are corrected plainly below, not repeated).

CI: head f86c578 exact-head run 51389606409
in_progress at 17:33 UTC, no conclusion --
NOT green. Prior 61c9bdc run 51383573372
completed cancelled; 302fce8 cancelled;
fa82975 run 51369925867 completed success
exact-head (that head only). This head's CI
is whatever its exact-head run concludes; not
green until success conclusion.

## AI corpus-449 (§9.60)
§9.59 corrections: false citation §9.42.4 ->
§9.41.2/§9.44.4; registrar status extended
§9.56.6/§9.57.6/item 6; recorded argv[0] form
OWED (launched only fixed); bundle/oneshot
path (not name) absent; final331 train/
validation dumps+companions; chain circularity
removed (§9.59.10/§9.56.10 out); item-1
rmdir/O-flag/openat2 and item-6 argv/tool
equality re-listed; item-5 buffering condition
restored, WAVE81 "completed" overstated;
governs-list ambiguity clarified; ROADMAP
§9.52 enumeration fixed. h48 union -0.3203%
leaf bits 111/111 whole-file unmeasured; h64
gate FAILED mlp48 kept; corpus-449 untrained;
B1-B3+I2 blocked/open.

## F7/F1 (§2.46)
§2.7c remainder/§2.7g RETRACTED as open/
omitted: closed §2.9, deletion §2.36.2,
verified §2.37/§2.38 -- §2.44 reintroduced,
§2.45 propagated, WAVE81 inherited; PLAN/
ROADMAP remaining-list correct. Ranges at
f86c578 §2.20-§2.45/§2.9-§2.45, §2.39 omission
fixed in sweep, self-inclusion recurses;
encoder-pin field set pinned (§2.31.3),
pre-gate §2.32.8/§2.33.7/§2.34.8 (not §2.33.8);
calibration list still non-exhaustive, stage
table OWED; over-long-data fmt condition
restored; valid-bits drops are at read, not
write_wav; truncation sliced-body >=16;
pre-S8 deferrals discharged except S7 items,
phase-4/F7-in-DP + done-flag detail omitted
from §4; footer kind-assert 33. Screen cannot
run; owner §2.7b/d/e/h open.

## Form-2
Split-return completed (post-DDS equality
still returns split); depth_offset also DDS
8088/gain-trend 7435, stale comment 4352-4355,
DP mode-3 meta.depth signed mismatch provable
(gate(interval)-gate(nominal)), no failure
claimed unexecuted; filler seeding iff
completed, seg_len==0 history assignment,
unchecked shift UB in seeding; payload
alpha+128 needs alpha>INT_MAX-128 + gates,
C4 masked -r; INT64_MIN pre-empted by arith/
bitplane/mode3 before bundled in shipped
path; inherit stale fields inert except
lpc_source, decoder warmup pre-empted by
validate_spec; wrap needs magnitude proof,
write_rice -r UB; C5 pred==0 OR partner-
unknown, c5_prediction wrap precise, C4
screen -r. G1/G2/G6+G3 owed; gated ON held-out
33/33 (22/33 now); probe never compiled/run;
owner fix-vs-freeze + fix-scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured, no queue position
until pre-registered); B14 crop-scoped only.
Players/GPU: unchanged, PLAYER_OUTPUT adds
61c9bdc cancelled + f86c578 run 51389606409
in_progress NOT green, apps/ unchanged
0ca8c47..f86c578, no hardware verification,
WASAPI exclusive not implemented.
Stale sweep wave81->82/§9.59->§9.60/§2.45->
§2.46 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL, incl. §2.39/§9.52
enumeration fixes; historical records and
enumerations append-only, not rewritten; named-
track wording audited, no banner overclaim
found (body present-tense flags mitigated by
banners, recorded in child audit, not landed
as rewrites this wave). Heavy work blocked by
runner/RAM; light only.
