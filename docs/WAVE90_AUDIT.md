# Wave90 audit (2026-12-23)

Docs/spec only; no builds/encodes/training,
held-out runner untouched (22/33 verified at
wave-90 audit, pin 2c671d4 pre-h48, partial
not a total), RAM low (~61-388Mi available,
parallelism reduced to 3 light auditors),
no compression gain claimed. Three child audits
cross-checked by coordinator against source;
wave89 statements found wrong corrected
plainly, not repeated.

CI: head 6fed7c7 run 51437815393 in_progress
at wave-90 audit (NOT green). Prior 40323e1
run 51431065974 completed success exact-head
(that head only); bc5ceda run 51428248473
completed cancelled. This head's CI is
whatever its exact-head run concludes; not
green until success conclusion.

## AI corpus-449 (§9.68)
§9.66 unnamed-target list completed (item 1
too); NEURAL enumeration 58 labels/59
sections; h48 qualifier sweep scoped to
current status lines (E_TRACK_REVIEW:129,272
exempt-or-fix OWED, WAVE89 overclaim
retracted); crash-before-sentinel is
pre-sentinel, recovery owed completed
(sentinel-partial, FAIL-PASS, duplicate-seq);
sha chain qualified (§9.55.6 sentence only);
RAM chain +§9.56.3/§9.63.3/§9.64.2, writer
WriteOnceWriter:280 + inert/uncompiled +
Python sites; registrar split §9.60.6,
§9.58.6 as-corrected; prepare-order
antecedents/§9.60.5/§9.63.3-buffering,
§9.64.3 full-order unreconciled; retained
4/5/8/9 combined-citation + restate OWED;
item-10 §9.44/§9.45 none, §9.67 no .10;
§5 disclosures restored, §7 broader than
restatement; h64 alone 786/797 (§9.67.5
790/797 retracted). Union
min(bundle,mlp48) -0.3203% exact held-out
leaf-admission bits 790/797 111/111 e5
hybrid crops whole-file unmeasured; mlp48
alone -0.2644%; h64 union -0.3219% gate
FAILED (required >=0.010pp, actual
+0.0016pp, missed 19,988 bits), mlp48 kept;
corpus-449 untrained. Blockers enumerated
§9.68.5 (non-exhaustive) open, I2 body owed.

## F7/F1 (§2.54)
Dump-field enumeration completed
(§2.13-§2.22 as amended §2.23-§2.53);
queue-vs-blocker §2.41.1 vs §2.42.2; bucket
"only" retracted (docstring formula,
duplicate overwrite), performer precondition;
layout expansion +§2.29.7-§2.34.10 set;
comparator FORMAT-owed only, section/schema
comparators in union; gate partition
§2.34.3 narrowing applied, pre-gate §2.34.8
enumerated; wav.cpp bits claims write_wav
only (read_wav rejects :68-70), fmt mutation
unobservable/earlier-fmt, have_fmt :59;
benchmark.py §2.51.5/§2.52.5 stand in full,
canonicalisation is wav.cpp; timing
+§2.28.4/§2.28.5/§2.41.1; §4 probe omission
stands (§2.51.7 identified, not corrected);
637MB neither verified nor dump bound
("raw bound" retracted), stale attachment
intro/§1/§2.6.23 only. Screen cannot run;
§2.7a/derivation/layout/check/table/probe/
calibration/coined/excerpt-asserts/expected-
hash/queue + owner §2.7b/d/e/h open
(non-exhaustive).

## Form-2
Mode-3 8413 post-split-children/pre-decision
(wave89 pre-split + parent-never-run
retracted), close gate pinned; bundled
gates completed (allow_arith, effort>=5,
n>=1024, done-consumed); depth F35
submode-1 only, decoder >=0, negative
encoder-only; charged headers also drive
byte_limit abandonment, final ties pinned,
bundled exact vs generated/screened only;
mode-3 >=1B incumbent-conditional; Rice
tie k>k-1>k+1 (wave89 retracted),
partitioned orders 1..6; decoder-unemitted
completed (k=31, gap 25..31, order 0/7,
small bundled, use_cross, arith tie/loss);
DP gates/best_mode/sparse citations; DP
count ue+1 (1<=count<=len); prev-LPC
per-stream-per-frame. G1/G2/G6 owed, G3
enumerated not closed, G4/G5 enforcement
owed; gated ON held-out 33/33 (22/33 now);
probe never compiled/run; owner
fix-vs-freeze+scope OPEN.

## Tracks by name
AI/neural: as above, blocked held-out + B1-B3.
Pooled/library: closed negative through N=141,
carrier/same-album-full-track revisit only.
Component/pattern: negative except bar-template/
B12 (full-track unmeasured); B14 crop-scoped.
Players/GPU: PLAYER_OUTPUT wave90, apps/
unchanged 0ca8c47..6fed7c7 (diff verified
empty), no hardware verification, WASAPI
exclusive not implemented.
Stale sweep wave89->90/§9.67->§9.68/§2.53->
§2.54 across README/ADAPTATION/BENCHMARKS/
COMPETITORS/EXTREME/FORMAT/LIBRARY_MODEL/
NEURAL/PLAN/ROADMAP/PLAYER_OUTPUT/POOL;
ADAPTATION unused-mode-3 superseded;
historical enumerations append-only; no
banner overclaim (e8 -4.99% vs FLAC-8,
behind OptimFROG/Sac, not SOTA). Heavy work
blocked runner/RAM.
