# Wave98 audit (2026-12-24)

Docs/spec only; no builds/encodes/training, no
compression gain claimed. RAM tight (held-out e8
runner active, ~129Mi available at audit, disk
29% used); 3 light parallel read-only auditors,
findings cross-checked by coordinator against
source. Deliberately no wave-number banner churn
this wave: banners citing wave-97 audit remain
true as of that audit; this file records what
changed since.

Held-out re-measure: 26/33 verified at wave-98
audit (pin 2c671d4 pre-h48, partial, not a
total). Newest verified:
75_komiku_level_10_finally_together.wav
1,889,676 B (enc 2732.14 s, dec 23.04 s,
verified true). Runner untouched, now encoding
55_kimiko_ishizaka_prelude_no_2_in_c_minor_bwv_847.wav
at effort 8. At 33/33 this measures that pin
only, not current main/h48.

CI: exact-head run 51487866199 for dd02249
attempt 1 concluded FAILURE at 02:49 UTC:
49/50 jobs success, core-linux (archival,
long_frame) hung in actions/checkout from
02:03 UTC and never reached Configure (docs-
only head; same job 38 s at wave92) —
infrastructure hang, not a code/test failure.
Rerun-failed attempt 2 concluded SUCCESS
(exact-head workflow conclusion for dd02249,
that head only). This commit's CI is whatever
its own exact-head run concludes; not green
until success conclusion.

## FORMAT.md decoder-spec corrections

Independent-decoder spot-check of FORMAT.md
against core/src/codec.cpp found four genuine
discrepancies, all corrected in this commit
(coordinator re-verified each against code):

1. Bundled C4/C5 header summary implied a `u2`
   mode / `u1` submode field after the escape
   plane; the decoder reads has_c5/has_c4/
   use_cross immediately, no mode field in that
   branch (codec.cpp:2301-2311). Summary now
   states the escape replaces mode/submode.
2. Adaptive-context update claimed rate shift 5
   for every method-1/3 context; enhanced
   primary/second/SSE use shift 6, ISSE/cross
   shift 5 (codec.cpp:653-660). Text and the
   `update()` pseudocode (now `shift = 5`
   parameter) corrected.
3. Context-init summary said all non-SSE
   adaptive contexts initialise to 0.5; ISSE
   contexts also initialise to bucket centre
   `pb*2048 + 1024` (codec.cpp:575-583).
4. Entropy cross-channel text named the partner
   "stream 0" / consumer "second stream", wrong
   for mode-7 swapped order: cross residuals
   come from the first decoded stream to the
   second decoded stream regardless of index
   (codec.cpp:9852-9865, 9905-9909). All sites
   (mode 2, mode 3 summary + normative section,
   bundled has_c5/use_cross, mode-3 cross_r
   feature definition) now say first/second
   decoded stream; mode-7 consequence stated
   explicitly (cross/use_cross/C5 partner
   available to stream 0 from stream 1,
   unavailable in stream 1).

Checked consistent (no change): file/frame
headers, CRC-32C and SHA-256 placement and
verification order, decorrelation modes 0-7 and
sparse mode 5, wasted-bits, segment tree and
predictor kinds 0-7, Rice/partitioned Rice,
remaining bitplane headers/parameters. Not
verified: full mode-3 bundle/mlp48 tables,
synth arithmetic, NLMS/sign-sign equations,
appendix table values (spot-check scope).

## Stale-claim sweep

README + 20 non-audit docs swept for key
figures (25/33-era partial claims, -0.3203%
h48 scope, -4.99%/90,763,381 arithmetic
re-verified, h64 gate-failed, corpus 449
244/87/118, CI claims, cross-references):
no genuine stale/inconsistent claim found.
Note the 25/33 figures in banners are now
superseded by 26/33 above; they are explicitly
scoped "at wave-97 audit" and remain true as
scoped. Next banner sweep should advance them.

## Next heavy slot (pre-registration check)

Queue item 2, inheritance form-2 codebook
probe, is first after held-out 33/33
(PLAN.md ranked queue) but is NOT runnable the
moment the runner finishes. Blockers, in
order: recorded 33/33 (26/33 now); owner
fix-vs-freeze + fix-scope decision still OPEN
(incl. warmup/cross-swap accounting); filled
pre-compile amendment with expected input
hashes pre-registered before compile;
G1 wrapper/validator/dump-effort reader does
not exist; G2/G3/G4/G5/G6 enforcement owed;
RAM floors (>=2 GiB compile, gate floor
max(1 GiB, 4x calib peak RSS)). Gate remains
integer: frame incremental >=0.03% of scored
usable kind-3 leaf bits, near-miss 0.02-0.03%
one --topk 8 rerun, below 0.02% kill; pass
authorises only pre-registering a whole-file
trial, not integration. No other compression
experiment is unblocked sooner (AI corpus-449
B1-B3 blocked/untrained; D7+D4 after AI gate;
F7/F1 screen cannot run; E2 after D5+F7/F1;
B12 full-track not pre-registered).

## Tracks by name

AI/neural: Mode 3 h48 union -0.3203% exact
held-out leaf-admission bits, 111/111, e5
hybrid crops, whole-file unmeasured; h64
guarded gate FAILED, mlp48 kept; corpus-449
(244/87/118) untrained, B1-B3 blocked.
Pooled/library: closed negative through
N=141; carrier/same-album-full-track revisit
only.
Component/pattern: negative except
bar-template/B12 (B12 full-track unmeasured,
not pre-registered).
Held-out re-measure: 26/33 verified partial
above, runner active untouched.
CI exact-head: see CI line above; never
claimed green from shards/jobs.
Heavy work blocked runner/RAM; no release,
tag, PR or branch created.
