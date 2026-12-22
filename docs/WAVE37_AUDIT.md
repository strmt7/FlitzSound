# Wave 37 — AI §9.16 pins + class-(A) R7/helpers/I6 authored inert, wave-36 audit, F7 options (2026-12-22)

Coordinator respawn ~18:25 EET after wave 36 landed
`70e2eb5` + correction `07d7624`. Two parallel read-only
child slices (R7/I6 pins vs code; wave-36 claims/stale +
F7 §2.7 options), cross-checked by the coordinator against
files. Light only: held-out e8 runner active, 19/33
verified during this wave (Mendelssohn completed verified,
pin `2c671d4` pre-h48, next track encoding, undisturbed),
RAM ~159-330 MiB available, below compile gates; no
builds/encodes/dumps/training. No new ratio numbers, no
release/tag. CI only as exact-head workflow conclusion:
`70e2eb5` run 51102624195 completed success; `07d7624`
run 51108744230 was queued then in progress at authoring
(NOT green then) and this commit was not pushed until it
completed success (see commit message/report); this
commit's own CI is queued/in-progress, never green, until
its exact-head conclusion exists.

## Landed

1. **AI §9.16 + class-(A) files authored inert/uncompiled**
   (`AI_CORPUS449_FREEZE.md` §9.16;
   `core/include/flitzsound/mode3_hook.hpp`,
   `tools/ai449_dump.hpp`, `tools/ai449_gate.hpp`,
   `tools/ai449_candidate_stub.cpp`,
   `tools/ai_incumbent_parity.cpp`). Wave-37 audit found
   §§9.14-9.15 "unblocked" overstated literally: no C++
   API name was frozen except `kMode3TablesView`/macro,
   and multi-split order, empty-leaf coverage, write-once
   streaming, leaves/dump grammar, argv/process/build
   details would have forced invention. §9.16 pins them
   as coordinator methodological pins (none a Greg product
   call), including empty-leaf count/comparator/sealed
   definition over leaves-artifact tracks only and
   gate-helper primitives-only scope (manifest writers
   stay I4). Files authored exactly to §§9.10-9.16: R7
   view/17 spans/validation/shipped adapter (identity
   `a405af7a...57b9c0` cross-checked vs blob comment),
   v2 dump+leaves loader with decode_index cross sourcing,
   canonical-JSON/write-once/build-flags/env primitives,
   candidate stub refusing candidate mode, I6 full argv/
   refusal-order/stdout contract. No CMake/build reference
   (verified grep), so CI does not compile them; syntax/
   link/smoke unverified until RAM-safe slot. Class-(L)
   `codec.cpp` hook implementation + dump v2 emission
   held; I6 cannot link until then; no I-item checked by
   existence. B1-B3 unchanged.
2. **Wave-36 corrections:** PLAN queue/standing pointer
   was still wave 34 (wave-36 claim overstated; only two
   PLAN spots had been updated) — now wave 37 with
   WAVE35/36/37 listed; PLAN §9 enumeration now attributes
   §9.14-9.15 + §9.16 and class-(A) authored state;
   WAVE36 title §9.14 -> §9.14-9.15 and its CI sentence
   now names `70e2eb5`/`07d7624`; ROADMAP latest-audit
   wave37 + authored state; NEURAL §9.9-9.16; EXTREME
   reaffirmed wave37.
3. **F7 §2.7b/d/e/f/h options sharpened** in
   `F7_F1_SPEC.md` (options only, nothing decided):
   owner decisions actually required are (b) cap
   threshold+consequence or ratify report-only, (d)
   calibration resource budget+consequence, (e) e8
   pre-gate risk posture, (h) effort gate e6+/e8+ and
   formal-FTO stage; (f) arm table/A role/best-arm is
   coordinator-freezable light pre-dump, not frozen here.
   Trade-offs anchored to measured B14 -0.218%/~2x wall
   and hypothesised unsigned F1/F7 magnitudes, never
   quoted as measurements.

## Wave-36 claims audit

Docs-only scope confirmed (70e2eb5 7 files, 07d7624
5 files); §9.14/§9.15 landed as claimed with retraction;
inverted-cross fix correct (`codec.cpp:9385,9776`);
lane numbers correctly scoped; README/BENCHMARKS/
ROADMAP/NEURAL/EXTREME no stale wave pointers beyond
items fixed above. Only errors were the PLAN/title/CI
wording items. Held-out moved 18/33 -> 19/33 verified
during wave 37 (runner's own progress, pin `2c671d4`).

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle -0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED, mlp48 kept; corpus-449 §9.16 pins + class-(A)
  R7/helpers/I6 authored inert uncompiled, codec.cpp
  hook + I1-I5 completion + smokes owed, dumps blocked
  B1+B2+B3.
- **Pool/component:** closed excerpt scale, charged
  negative; revisit passing-asset/full-track only.
  B12 section copy Komiku crop -9.159% e8, full-track
  unmeasured, controls byte-identical.
- **D7+D4:** design/checklist only, stage-0 at S3 exit
  after AI gate; screening -0.209%/-0.099% weak-baseline
  upper bounds; nothing measured this wave.
- **D5:** design-frozen unimplemented; screen -0.134%
  weak-baseline subset; after D7+D4.
- **E2:** design only; screen -0.160% weak-baseline
  mid-only; S7 after D5 + F7 verdicts.
- **F7/F1:** prior-art + manifest done (not legal FTO),
  §2.7 part-frozen waves 33-34, b/d/e/f/h options
  sharpened wave 37, owner decisions listed above, none
  invented; nothing measured.
- **Inheritance form-2:** probe complete, never compiled;
  verdict gate after held-out runner, before AI B1 pin.
- **Held-out e8:** 19/33 verified (pin `2c671d4`,
  pre-h48), runner alive, undisturbed.

## Next

Heavy queue binding unchanged, one heavy job at a time:
held-out e8 33/33 -> inheritance verdict -> AI
corpus-449 gate (B1 pin after inheritance, B2 corpus
root/mapping, B3 slot; codec.cpp R7 + dump v2 compile/
smoke in RAM-safe slot before dumps) -> D7+D4 S0-S6 ->
D5 -> F7 calibration/screen -> E2 S7. Light: I1/I3 + I2
authoring against §§9.7-9.16; F7 §2.7f coordinator freeze
pre-dump; owner decisions b/d/e/h as listed.
