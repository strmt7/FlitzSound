# Wave92 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified at
wave-92 audit, pin 2c671d4 pre-h48, partial
not a total; crop55 e8 finished 22:39 UTC
same size 726,691 B native/generic, next
held-out e8 encode running untouched), RAM
low (~243-343Mi available, parallelism 3
light auditors; AI auditor cancelled
incomplete, coordinator completed that track
directly), no compression gain claimed.
Child F7/form-2 audits cross-checked by
coordinator against source (637MB sites,
corpus_splits, wav.cpp aliases, allow_arith,
payload_limit spot-verified); wave91
statements found wrong corrected plainly.

CI: head 5e55dfb run 51448182410 completed
success exact-head (that head only; was
in_progress at spawn, NOT green then).
Prior fc56865 run 51443301890 cancelled/
superseded; 40323e1 run 51431065974 success
exact-head (that head only). This head's CI
is whatever its exact-head run concludes;
not green until success conclusion.

## AI corpus-449 (§9.70)
PLAN:316 not :315, ROADMAP:38,45 not :43;
h48 qualifier sites re-verified, E_TRACK_
REVIEW:129,272 leaf-admission stated but
e5/111/whole-file qualifiers omitted,
exempt-or-fix OWED unsourced append-only;
writer/includer citations re-verified, RAM/
registrar/prepare chains carried recorded
non-exhaustive not re-derived; retained
scope and item-10 set stand, §9.69/§9.70
items 1-5 no .10; remainder extended
§9.60-§9.70 (§9.69.5 self-omission fixed).
Union min(bundle,mlp48) -0.3203% exact
held-out leaf-admission bits 790/797
111/111 e5 hybrid crops whole-file
unmeasured; mlp48 alone -0.2644%; h64 union
-0.3219% gate FAILED (required >=0.010pp,
actual +0.0016pp, missed 19,988 bits), mlp48
kept; h64 alone -0.2790% 786/797; corpus-449
untrained. Blockers §9.70.5 open, I2 owed.

## F7/F1 (§2.56)
Header list +§2.12.3, non-exhaustive (§2.55
skipped §2.12); PLAN:339 not :338,
governs-clause circularity, schemas/WAVE
audits in comparator union, line-scoped
omissions; pre-gate +§2.34.8/origin chain,
encoder-pin sources; bucket no-argv/{},
duplicate-file last-wins, missing-file/
null/non-string crashes; wav.cpp declared
bits {264,272,280,288}/channels 257-264
aliasing, non-contiguous assignments;
benchmark partial-fmt throw, partial-data
truncated hash, duplicate last-wins,
zero-frame pass, trailing-if-reached;
637MB co-located 3-track sites intro:31/
§1:87/§2.5.18/§2.6.23 (separate wording
retracted), Denominators cite corrected,
neither verified nor dump bound. Screen
cannot run; §2.7a/derivation/layout/check/
table/probe/calibration/coined/excerpt-
asserts/expected-hash/queue/stage-table +
owner §2.7b/d/e/h open (non-exhaustive).

## Form-2
allow_arith conjunct only vacuous, companion
gates fire; done flags single-call, no retry,
consumed pre-same_spec/no-trial; bundled
payload_limit underflow window (abandonment
vacuous, admission strict-exact, production
reachability unproven); mode-3 intra-plane
submode-1 only; governing byte limits and
citation corrections; prev-LPC kind-2 also
not updated, inherited chains; sparse-inner
effort>=5, decoder refuses nested 5/6/7.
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
Players/GPU: PLAYER_OUTPUT wave92, apps/
unchanged 0ca8c47..5e55dfb (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave91->92/§9.69->§9.70/§2.55->
§2.56 across README/BENCHMARKS/COMPETITORS/
EXTREME/LIBRARY_MODEL/NEURAL/PLAN/ROADMAP/
PLAYER_OUTPUT/POOL (PLAN form-2 enumeration
also appended missing wave-91 descriptor;
BENCHMARKS -2.55% ratio untouched);
historical enumerations append-only; no
banner overclaim (e8 -4.99% vs FLAC-8,
behind OptimFROG/Sac, not SOTA). Heavy work
blocked runner/RAM/e8 encode.
