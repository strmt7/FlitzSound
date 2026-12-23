# Wave69 audit (2026-12-23)

Docs/spec only; no builds/encodes/training, held-out
runner untouched (22/33 verified live, pin 2c671d4
pre-h48, partial not a total), no compression gain
claimed. Four child audits cross-checked by
coordinator against files/code (spot-verified:
ai449_gate.hpp canonical bytes/write-once/stat,
codec.cpp WindowMax/screen_thresholds, FORMAT
1151-1158, stale enumeration lines); child
overstatements narrowed in the landed text.

CI: prior head f50aa47 exact-head run 51313508577
was in_progress at landing check (NOT green; no
conclusion claimed for it). Last exact-head success
cited is 615ada4 run 51305382090, covering that
head only. This head's CI is whatever its exact-head
run concludes; not green until that conclusion is
success.

## AI corpus-449 (§9.47)
Trace citation corrected (§9.41.4/§9.42.5, not
§9.41.5), verdict/recording owed lists restored and
widened (V/output-temp/sealed/anonymous//proc);
timestamp format-only list restored (pin/manifest/
sentinel/etc., superseded names, non-snapshot
partials), producer-vs-validator scoped; writer
"bounded" claim retracted -- canonical_json_bytes/
write-once enforce no depth/size, bound owed at
those points, guard-Python authoring spec only;
sentinel-partial states/dispositions completed;
prepare order/capture/recovery reconciled-or-owed
incl. refuse-pre-existing-root exception; registrar
argv[0] not fixed, sha/bytes dependence corrected;
G3 alias owed restored; sentinel stat owed widened
(stat follows symlinks vs lstat, TOCTOU, G6/G7);
O_CLOEXEC fopen `e` flag corrected, classes widened.
Blockers §9.42.7 full list stands; h48 -0.3203%
leaf bits 111/111 whole-file unmeasured; h64 gate
FAILED mlp48 kept; corpus-449 untrained B1-B3 + I2
blocked; no parser/trace smoke run (hash vectors
excepted).

## F7/F1 (§2.33)
Equivalence under-conditioned corrected (bits set,
frame alignment, fmt describes data; info.* format
identity candidate, only pcm_sha256 provenance
owed); benchmark.py tag/docstring hazards added;
gate equality replaced by equal/stage-varying/owed
partition (effort/calibration/frozen33/parent/e-h
vary by design, ab already pinned); 637MB derivation
shown non-neutral (159M assumes 3 unspecified as
~20s crops; full tracks approx 205.9M/824MB, +29%);
identity-slot and manifest-scope owed widened;
halt precondition/enumeration corrected, after_saving
assertion restored; owner-schema gaps narrowed
(fto_stage domain and b/d consequence slots exist,
structured values owed); pre-gate vs preflight
separated; read/write_wav additions; FORMAT
1153-1154 retained/unknown not refusal scope;
duplicate-path uniqueness prefix-independent.
Verified no correction: 449 stems ASCII unique
lower/NFC, 342 excerpt paths unique, no receipt
generator, no f7f1/F7D1 code. Layout NOT discharged;
derivation 3+33 OWED; screen cannot run; owner
§2.7b/d/e/h open.

## Form-2 + stale sweep
Zigzag reachability exacted (store earliest stream-0;
best_rice_bits precedes arith/bitplane/mode-3;
screen_thresholds -r not an independent bound;
regression subtractions codec.cpp:1898-1902/
1943-1947 and alpha/screen inf/NaN are the new
bundled sites). Exact value bound: z<2^63 i.e.
-2^62<=r<=2^62-1, else bw=64 WindowMax counts[64]
OOB; symmetric cap insufficient. r_at/c5/bundled-
excess reclassified safe/redundant; write_se
probe-unreachable. Identity disclosure extended
(section_history/inherit_coeffs/synth program/
wrapped modes/depth formula), probe-safety vs
validator-identity classified, consistency exacted
(decorr converse, generalized_k, stream_bits table,
entropy method/mode, effort, nominal frame_samples),
disabled/kind table extended, candidate shift UB
scoped to ring-entry. G1/G2/G6+G3 owed; G3
enumerated not closed; probe never compiled/run;
execution gated held-out 33/33; owner fix-vs-freeze
OPEN.

Stale sweep: wave68 had replaced wave67 entries in
PLAN/ROADMAP enumerations -- WAVE67/§9.45/§2.31
restored and extended through wave69/§9.47/§2.33/
WAVE69_AUDIT across README/BENCHMARKS/EXTREME/
LIBRARY_MODEL/NEURAL/PLAN/POOL/ROADMAP;
PLAYER_OUTPUT CI pointer updated to 615ada4/run
51305382090 exact-head (not current); h48 111/111
qualifiers added EXTREME/ROADMAP/BENCHMARKS;
README corpus-449 untrained stated. No stale
CI-green claim found; 22/33 consistent.

## Named tracks
- AI/neural: §9.47, untrained, B1-B3/I2 blocked.
- POOL/library: closed negative to N=141; carrier /
  same-album-full-track revisit only.
- Component/pattern: negative; bar-template + B12
  exceptions, B12 full-track unmeasured.
- Form-2: above; G3 enumerated not closed.
- F7/F1: §2.33, screen cannot run.
- Held-out: 22/33 verified live, runner active
  (encode PID 1859, ~144% CPU, ~1.3GB RSS), pin
  2c671d4 pre-h48; not a total. RAM avail ~198Mi
  at landing check, disk 107G avail.
