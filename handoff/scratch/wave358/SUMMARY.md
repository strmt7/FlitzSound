# Wave358 SUMMARY — 2026-12-29 supervision 20:51Z (22:51 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call: 14 samples 30s apart,
20:52:33–20:59:03Z (`ram_samples.txt`). MemAvailable max
690,116 / min 526,364 / last 690,116 kB; **0/14 ≥ 2,097,152 kB
floor; longest run 0/5** required. Balloon 6,432,880 kB sample1,
full 6,443,824 kB samples2–13, 6,378,288 kB sample14, back to
6,443,824 kB at end check 21:03:09Z. Floor not lowered. Stale
lock + current-pin binary left untouched; nothing landed
(freeze F2); no release/tag/PR/branch. No compression gain
claimed waves199–358. Calib3-a1 withheld waves321–358.

## Repo / CI / VM end state

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1 valid artefacts, pin bf0b415 freeze F2),
  local == origin/main (ls-remote verified track e). Remote only
  `main` (2 refs: HEAD + refs/heads/main), 0 tags local+remote,
  0 open PRs, gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, headSha verified — not a shard claim).
  Latest 30 runs 0 non-completed; queued=0, in_progress=0,
  none stacked.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock`
  (PID 21606 dead, track d re-verified; recheck immediately before
  removal at calib3 execution) + `inherit-form2-bf0b415`
  (1,171,816 B, SHA-256 matches committed precalib meta;
  current-pin binary, do NOT remove).
- VM end 21:03:09Z: MemAvailable 590,676 kB, Balloon 6,443,824 kB,
  load 0.17/0.24/0.21, disk 30% (106G avail), up 19 min, 4 CPUs.

## Parallel light tracks (coordinator re-ran all checkers sequentially: 5/5 rc=0, `coordinator-rerun.txt`)

a. **H203 preregistered NOT RUN** (`track-a-h203/`, rc=0, 44 PASS):
   frozen symbolic-regression expression-tree predictor correction
   evolved offline on train-244 from decoder-derivable
   lagged-difference terminals, exact-admitted per leaf, 1-bit
   selector charged. Distinctness: 202 unique H1–H202 titles
   (registry+headings, missing=[]; SUMMARYs mention 110),
   symbolic/genetic/expression-tree/program-synthesis/evolutionary
   0 title hits, body grep 0 hits; caveat title/keyword-level,
   body audit of nearest priors required pre-run, duplicate ⇒ void.
   Kill ≤18,082 B / advance ≥45,206 B on 90,411,667 B,
   P(kill)≈89%, no gain claimed.
b. **P146 player scratch** (`track-b-p146/p146.patch` +171/−0,
   9,226 B, 4 Windows files, rc=0): Windows parity for P145 —
   remove zero-width U+200B/U+2060/U+FEFF from playlist names,
   ZWNJ/ZWJ kept; gap real at HEAD (0 hits apps/, 0 in prior
   patches, P145 latest prior). Clean-HEAD apply-check rc=0,
   stacked P141→P146 rc=0 (full P1–P140 not re-run).
   UNCOMPILED static only, not landed.
c. **Fail-open audit `tools/ai_eval_fast.cpp`** (fresh: 0 hits
   wave300–357 SUMMARYs/track files, 386 files; `track-c-audit/`,
   rc=0, PASS_COUNT=12 FAIL_COUNT=0): 12/12 repro defect cases
   rc=0 at HEAD (vacuous -nan% success, truncated-row drop,
   degenerate/trailing-garbage model, duplicate leaf overwrite,
   atof/negative-current, p=32768 inf, bit=7 as 1). Severity LOW
   (no CI/gate consumer; docs/NEURAL.md human gate comparison
   only). Scratch patch 141 lines apply-check rc=0 on temp copy,
   patched bad cases rc=1/2, valid stdout byte-identical.
   NOT landed (F2).
d. **Form-2/ai449 readiness** (`track-d-readiness/`, rc=0, 32 PASS):
   all PASS — pin bf0b415 ancestor (2 commits pin..HEAD),
   pin-fill cf02bb3 sole-change (1 file, pin line only),
   precalib a1 5 artefacts worktree==blob, binary+wrapper SHA
   match meta, lock PID 21606 dead (left in place), no
   calib3/gate/verdict stage files (attempt unconsumed),
   corpus-449 manifest-level 244+87+118=449 (audio NOT re-hashed).
   Sequence unchanged: fresh GAP-3 F → PID-dead recheck → lock
   removal → calib3-a1 → extrapolation → gate/topk8 at
   max(2 GiB, S) → GAP-10 A verdict append; checkpointing prohibited.
e. **CI/hygiene** (`track-e-ci/`, rc=0): as Repo/CI section above.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs
  Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged).
- **No compression gain claimed waves199–358.** Nothing landed wave358.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Silence is not consent.
