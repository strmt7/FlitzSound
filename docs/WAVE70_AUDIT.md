# Wave70 audit (2026-12-23)

Docs/spec only; no builds/encodes/training, held-out
runner untouched (22/33 verified live, pin 2c671d4
pre-h48, partial not a total), no compression gain
claimed. Four child audits cross-checked by
coordinator against files/code (spot-verified:
ai449_gate.hpp writers/stat/timestamp, wav.cpp,
benchmark.py, codec.cpp best_rice/WindowMax/zigzag
sites, FORMAT 1152-1158, stale enumerations);
child overstatements narrowed in the landed text
(e.g. sha-differ does not imply bytes-differ).

CI: prior head f939b6b exact-head run 51315696788
completed success (verified wave70; in_progress at
spawn, NOT claimed green then). Prior f50aa47 run
51313508577 cancelled, 615ada4 run 51305382090
success. This head's CI is whatever its exact-head
run concludes; not green until that conclusion is
success.

## AI corpus-449 (§9.48)
Governs list completed, [COINED] unused stated;
trace clone3/vfork/posix_spawn restated, mmap
classes widened (output-final/snapshot/capture/
gate artifacts), io_uring/sendfile/copy_file_range
per-class verdicts, per-call fields named;
timestamp producer claim scoped to shipped gate
routine (other producers absent/unpinned);
writer bound bypass via public canonical_json/
string closed-or-forbidden, depth mechanism and
string_array bound owed, Python mirror rejects
restated; sentinel-committed recovery already
pinned (coexistence only owed), recovery_partial
full form owed, guard/ name-set added; prepare
capture conflict resolved (stderr only), rerun
refusal pinned, order gap exacted; registrar
argv[0] launched-fixed/recorded-owed, relocation
retracted; G3 bundle.txt derivable other-name
refusal; sentinel stat duty/TOCTOU scoped;
O_CLOEXEC allowed-vs-required restored, API vs
syscall level distinguished. Blockers §9.42.7
incl. B2+§9.18.3(a) stand; h48 -0.3203% leaf
bits 111/111 whole-file unmeasured; h64 gate
FAILED mlp48 kept; corpus-449 untrained B1-B3 +
I2 blocked; no parser/trace smoke run (hash
vectors excepted).

## F7/F1 (§2.34)
Governs/blockers completed; owner timing conflict
(before-saving vs e/h null->filled) reconciled-
or-owed per decision; receipt provenance whole-
owed (frames absent, rate naming), equivalence
conditions widened (tag/truncation/valid-bits/
rate); gate partition value-conditional
(amendment_reason stage-varying, manifest/
calibration already pinned, arm-table equality
insufficient); 637MB totals recomputed but
"exact" conditional on unverified headers,
637 implies 159.25M not 159M; identity slots
redundant+omitted both corrected; halt
precondition scoped to non-halt scoring;
owner schema fto_stage/ceiling/consequence gaps
exacted; pre-gate owed widened, effort conflict;
block_align overflow retracted (impossible),
planar OOB added; FORMAT 1152-1154/1157-58
citations exacted, PLAN §2.31 skip and ROADMAP
WAVE68 stale fixed. Verified: 449 stems, 342
all-manifest paths, no f7f1/F7D1 code at f939b6b.
Layout NOT discharged; derivation 3+33 OWED;
screen cannot run; owner §2.7b/d/e/h open.

## Form-2 + stale sweep
Best-Rice mapped-wrap retracted (INT64_MIN maps
exactly to 2^64-1; mean/log2 not independent;
quotient_bits wrap needs n bound). Value bound
scoped to plain-bitplane-reaching vectors, not
every write_residuals input; masked/excess
exempted exacted. Reachability narrowed (plain
bitplane precedes later -r sites; masked
negation unreachable; excess-Rice on tie).
Screen order partly corrected. Alpha/screen
inf/NaN sort already excluded by gate. Excess
safety needs transformed !=INT64_MIN. Identity
adds wrapped mode 5/decimation tiling, synth_
blocks/template/x_prefix/lpc_source/cache
classification, segment_abs derivable, depth
planned-nominal ambiguity, probe substring-
extraction extra-field hazard. Candidate shift
pin every ring leaf. G1/G2/G6+G3 owed; G3
enumerated not closed; probe never compiled/run;
execution gated held-out 33/33; owner fix-vs-
freeze OPEN.

Stale sweep: wave70/§9.48/§2.34/WAVE70_AUDIT
extended (not replaced) across README/PLAN/
ROADMAP/BENCHMARKS/EXTREME/NEURAL/POOL/
LIBRARY_MODEL/ADAPTATION; already-stale pointers
fixed (ROADMAP latest-audit WAVE68, EXTREME
WAVE68 x2, NEURAL §9.46/wave-68 body);
PLAYER_OUTPUT CI pointer updated to f939b6b/run
51315696788 exact-head success (not current);
h48 whole-file qualifiers added EXTREME/
ADAPTATION. No false CI-green or pooled/SOTA
claim found; 22/33 consistent.

## Named tracks
- AI/neural: §9.48, untrained, B1-B3/I2 blocked.
- POOL/library: closed negative to N=141; carrier /
  same-album-full-track revisit only.
- Component/pattern: negative; bar-template + B12
  exceptions, B12 full-track unmeasured.
- Form-2: above; G3 enumerated not closed.
- F7/F1: §2.34, screen cannot run.
- Held-out: 22/33 verified live, runner active
  (encode PID 1859 track 55, ~145% CPU, ~1.3GB
  RSS), pin 2c671d4 pre-h48; not a total. RAM
  avail ~104MiB at landing check, disk 107G avail,
  load ~1.2/2.1/1.9.
