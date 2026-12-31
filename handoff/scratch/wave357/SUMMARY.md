# Wave357 SUMMARY — 2026-12-29 supervision 20:21Z (22:21 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call: 14 samples 30s apart,
20:22:43–20:29:13Z (`ram_samples.txt`). MemAvailable max
1,771,872 / min 801,884 / last 827,112 kB; **0/14 ≥ 2,097,152 kB
floor; longest run 0/5** required. Parent snapshot ~2.0M kB just
below floor had already decayed. Sampler sysfs balloon path was
unavailable (recorded as such); supplementary `/proc/meminfo`
Balloon readings (`balloon_supplement.txt`, 20:24:49–20:29:19Z)
show balloon re-inflating 5,575,828 → 6,165,316 kB, 6,407,304 kB
by 20:31:25Z (full 6,443,824 kB). Floor not lowered. Stale lock
+ current-pin binary left untouched; nothing landed (freeze F2);
no release/tag/PR/branch. No compression gain claimed waves199–357.
Calib3-a1 withheld waves321–357.

## Repo / CI / VM end state

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1 valid artefacts, pin bf0b415 freeze F2),
  local == origin/main (ls-remote verified track e). Remote only
  `main`, 0 tags local+remote, 0 open PRs, gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, headSha verified — not a shard claim).
  Latest 10 runs all completed; queued=0, in_progress=0, none stacked.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock`
  (PID 21606 dead, track d re-verified; recheck immediately before
  removal at calib3 execution) + `inherit-form2-bf0b415`
  (1,171,816 B, SHA-256 matches committed precalib meta;
  current-pin binary, do NOT remove).
- VM end 20:31:25Z: MemAvailable 525,120 kB, Balloon 6,407,304 kB,
  load 1.39/1.54/0.93, disk 30% (106G avail), up 10 min.

## Parallel light tracks (coordinator re-ran all checkers sequentially: 5/5 rc=0, `coordinator-rerun.txt`)

a. **H202 preregistered NOT RUN** (`track-a-h202/`, rc=0): online
   decoder-derivable echo-state reservoir predictor correction,
   frozen random recurrent state + NLMS linear readout,
   exact-admitted per leaf. Distinctness: 201 unique H1–H201
   titles (registry+headings; SUMMARYs mention 109), reservoir/
   echo-state/recurrent/readout etc. 0 title hits; body grep 1
   caveat mention in H200, disclosed. Kill ≤18,082 B / advance
   ≥45,206 B on 90,411,667 B, P(kill)≈86%, no gain claimed.
b. **P145 player scratch** (`track-b-p145/p145.patch` +148/−0,
   7,371 B, 3 Android files, rc=0): remove zero-width characters
   (U+200B/U+2060/U+FEFF; ZWNJ/ZWJ kept) from playlist names;
   P144 verified latest, gap real at HEAD (0 hits apps/, absent
   from 375 prior patches scanned). Clean-HEAD apply-check rc=0,
   stacked P141→P145 rc=0 (full P1–P140 not re-run).
   UNCOMPILED static only, not landed. P146 Windows parity is
   natural follow-up.
c. **Fail-open audit `tools/sparse_rank_probe.cpp`** (fresh: 0 hits
   wave300–356 SUMMARYs/track files; `track-c-audit/`, rc=0,
   PASS_COUNT=23 FAIL_COUNT=0): 15 repro defect cases rc=0 at HEAD
   (vacuous -nan success on missing/empty/garbage input, masked
   partial failure, silent leaf drop/truncation, strtoll clamp,
   atoi frame). Severity LOW (probe-only, no gate/CI consumer
   found). Scratch patch (100 lines) apply-check rc=0 on temp
   copy, patched bad cases rc=1/2, valid stdout byte-identical;
   no selftest exists. NOT landed (F2).
d. **Form-2/ai449 readiness** (`track-d-readiness/`, rc=0): all
   PASS — pin bf0b415 ancestor, pin-fill cf02bb3 sole-change
   (1 file, pin line only), precalib a1 5 artefacts
   worktree==blob, binary+wrapper SHA match meta, lock PID 21606
   dead (left in place), no calib3/gate/verdict stage files
   (attempt unconsumed), corpus-449 manifest-level 244+87+118=449
   frozen splits/manifests hashes match (audio NOT re-hashed,
   light-compute scope). Sequence unchanged: fresh GAP-3 F →
   PID-dead recheck → lock removal → calib3-a1 → extrapolation →
   gate/topk8 at max(2 GiB, S) → GAP-10 A verdict append;
   checkpointing prohibited.
e. **CI/hygiene** (`track-e-ci/`, rc=0): as Repo/CI section above.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs
  Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged).
- **No compression gain claimed waves199–357.** Nothing landed wave357.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Silence is not consent.
