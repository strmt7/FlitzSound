# Wave 36 — AI §9.14-9.15 pins, wave-35 corrections, next-lane readiness (2026-12-22)

Coordinator respawn ~17:15 EET after wave 35 landed
`8f46ebf`. Three parallel read-only child slices
(§9.13 remaining pins, wave-35 claims + stale sweep,
inheritance/D7+D4 readiness), cross-checked against
files. Light only: held-out e8 runner active at 18/33
verified (18 lines `results.jsonl`, all verified, pin
`2c671d4` pre-h48, Mendelssohn encoding, undisturbed),
RAM ~93 MiB available at respawn, below §9.8 compile
gate; no builds/encodes/dumps/training. No new ratio
numbers, no release/tag. CI only as exact-head workflow
conclusion: `8f46ebf` run 51092568069 was in progress
at authoring (NOT green then) and completed success
before this commit was pushed; `70e2eb5`'s own CI was
queued/in-progress at authoring (later success, recorded
in `07d7624`); `07d7624` CI status is its exact-head
conclusion only, never green from this text.

## Landed

1. **AI §9.14 + §9.15 correction**
   (`AI_CORPUS449_FREEZE.md`): six §9.13 pins addressed
   as coordinator
   methodological pins from evidence — I6 path/argv
   grammar, manifest ownership + build-flags macro,
   dump `"version":2`, MLP view spans, empty-leaf
   stdout channel, 17-span view inventory. None is a
   Greg product call; I6 source path and macro name are
   coined in §9.14 and flagged as such, not sourced.
   Post-landing cross-check found gaps (I6 flags
   destination, held-out empty-leaf source, MLP-global
   wording, feat-delta conversion, duplicate split,
   legacy v2 consumers); §9.15 closes them and retracts
   "all resolved/unblocked" for §9.14 alone. Class-(A)
   unblocked only with §9.15, still uncompiled/inert
   until RAM-safe slot; class-(L)
   `codec.cpp` held for compile + bit-identity smoke.
   B1-B3 unchanged, no code authored.
2. **Wave-35 corrections:** §9.13 (A) authorable-now
   contradiction fixed (authorable once pins pinned);
   inverted cross skip fixed (`entropy_method < 0` skip,
   only >=0 first-decoded sourced; `codec.cpp:9385,9776`);
   F7 §2.7f residual "diagnostics-only (current §3)"
   qualified option 1 of 3 undecided; stale PLAN
   pointers (wave36, §9.10-9.15), PLAN inheritance form
   wording (form-0 shipped; form-1=D7, form-2 codebook;
   form-3=D5 per D5_DESIGN, not stated in PLAN), ROADMAP
   latest-audit wave36 + §9.14-9.15 gate; NEURAL §9.15 and
   EXTREME wave36 queue pointers. Note: wave35 froze no
   F7 §2.7 item — §2.7 part-frozen waves 33-34,
   remaining b/d/e/f/h sharpened wave 35 (audit only);
   PLAN/ROADMAP now say part-frozen waves 33-34.

## Wave-35 claims audit (no number wrong)

Docs-only 7 files confirmed; `7a36b4f` run 51085273654
and `8f46ebf` run 51092568069 both completed success
(exact-head conclusions, verified before push);
held-out 18/33 verified pin `2c671d4`; R7/I6 files
absent, tools outside CMake, `codec.cpp` in build so
class-(L) right; F7 fixes landed as claimed. Only
errors were the wording/stale items fixed above.

## Next-lane readiness (once runner finishes)

Queue binding, one heavy job at a time: held-out e8
(33/33, pin measures `2c671d4` only) -> inheritance
verdict -> AI corpus-449 gate -> D7+D4 S0-S6 (D4
stage-0 at S3 exit) -> D5 -> F7 calibration/screen ->
E2 S7. D7+D4 stage-0 is NOT immediate post-runner.

- **Inheritance form-2:** probe never compiled, not in
  CMake. First: pin durable output path + RSS wrapper
  argv, calibration `--max-tracks 3`, extrapolate
  wall/RSS, then gate; gate values `tracks_done=105`,
  `split_entries=105`; analyzer aggregates must match
  probe exactly (future check, not yet evidence). The
  durable-output/RSS-wrapper pin is new readiness work,
  not sourced from WAVE13/18.
  Kill gate frame-scope incremental >=0.03% leaf-bit
  denominator (not whole-file); near-miss within
  0.01pp -> `--topk 8` before killing. Pass authorises
  only a whole-file 20s trial (protocol not yet frozen
  — pre-register before build). Negatives preserved:
  dumps34 bound <=~0.022% below gate not a kill at e8
  frame size; -0.179% screening is not gate quantity.
- **AI gate:** B1 pin after inheritance verdict, B2
  corpus root/mapping, B3 slot free; kill rules §7
  fail-closed unchanged; h64 FAILED, mlp48 kept.
- **D7+D4:** no stage-0 command exists today
  (`try_echo`/`try_phase4` absent); S0-S3 built first,
  one slice/commit, exact-head CI success before next.
  S0 re-anchor baseline vs actual HEAD, flag-off hashes,
  corpus manifest SHA re-verify (mismatch = stop).
  D4 stage-0 kill: admitted saving <
  `ceil(leaf_bits/5000)` (0.02%) primary-12+76 e6.
  Screening -0.209%/-0.099% weak-baseline upper bounds,
  D1 shrink calibration stands.

## Lane status (honest, incl. negatives)

- **AI:** shipped mlp48+bundle -0.3203% exact held-out
  leaf bits 111/111 (whole-file unmeasured); h64 gate
  FAILED, mlp48 kept; corpus-449 §9.14-9.15 pins landed,
  I1-I6 code owed, dumps blocked B1+B2+B3.
- **Pool/component:** closed excerpt scale, charged
  negative; revisit passing-asset/full-track only.
  B12 section copy Komiku crop -9.159% e8, full-track
  unmeasured, controls byte-identical.
- **D7+D4:** design/checklist only, stage-0 at S3 exit
  after AI gate; nothing measured this wave.
- **D5:** design-frozen unimplemented; screen -0.134%
  weak-baseline subset; after D7+D4.
- **E2:** design only; screen -0.160% weak-baseline
  mid-only; S7 after D5 + F7 verdicts.
- **F7/F1:** prior-art + manifest done (not legal FTO),
  §2.7 part-frozen 33-34, b/d/e/f/h owner decisions
  remain (cap, calibration, ceiling referent, e8
  pre-gate, arm table/A role, effort gate, FTO) — none
  invented; nothing measured.
- **Inheritance:** form-2 probe complete, never
  compiled; gate after held-out runner.
- **Held-out e8:** 18/33 verified (pin `2c671d4`,
  pre-h48), runner alive, undisturbed.

## Next

Heavy: runner -> inheritance -> AI gate -> D7+D4 ->
D5 -> F7 -> E2, per readiness above. Light: author
R7 header + helpers + I6 (class A, inert uncompiled),
hold `codec.cpp` (class L) for RAM-safe slot; F7
§2.7b/d/e/f/h decisions as sharpened wave 35.
