# Wave390 F4 landing — summary

## Landed
- Freeze F4 commit `3c5ddeef52433ed2810962282d1321cb58a2b473` pushed main-only
  (5 files, +317/−33). Probe/analyzer/gate floors 256 MiB
  (gate max(256 MiB, 4× calib RSS)); compile 1.25 GiB, validator-start
  1 GiB, watcher criterion unchanged; pin reset to None.
- Draft inspected against reviewer R1–R7; missing items incorporated
  before landing: R3 mandatory log-only `log_floor` MemAvailable
  disclosure at every probe/analyzer check (held-out probe,
  post-compile probe, analyzer, precalib probe ×2; no extra
  mem_reader calls, no new refusal), R7 corrected sampler numbers
  (177 files / 3,123 samples / longest ≥1 GiB episode 24.9 min,
  level-dependent decay, non-stationary baseline waves385–388 median
  398.7 MiB / 90.8% ≥256 MiB; refuted 160/2,804/9.0-min figures only
  named as superseded), R2 all-105 validator-read disclosure
  (validator read, not gate reading), R3 gate-RSS-unmeasured honesty,
  R5 validator RSS unmeasured + MemoryError fail-closed + gate
  validator floor. R1/R4/R6 already in draft, verified.
- Tests: py_compile OK; synthetic PASS 94 checks and checklist 25/25
  in both pin states (unfilled 4 blockers, filled 3); log_floor unit
  verified. Scoped diff: floors/disclosure/logging only.
- Exact-head CI run 52766356299 on 3c5ddee: completed success,
  50/50 jobs (verified via jobs API, not shards). Remote only main,
  0 PRs, 0 tags, gh strmt7. No release/tag, no gain claimed.

## Execution watcher (armed, idle-first)
- `track1-ram/watcher.py` running (pid recorded in execution log
  session), adapted from wave388: CI gate → pin-fill confirm
  5×30 s ≥1,310,720 kB → pin-fill sole commit + push → remove old
  binary/stale lock → dry-run → precalib (wave320 staged validation
  dumps+manifest) → compile-RSS >1 GiB stop rule → artefacts commit
  + CI poll → calib3 confirm 5×30 s ≥1,048,576 kB → extrapolation →
  gate confirm max(1 GiB validator-start, gate floor) → gate-topk3
  (topk8 only near-miss) → GAP-10 A verdict append with wave388
  disclosure. Confirm caps: pin-fill 90 min, retries 60 min.
- At last check MemAvailable ~314–327 MB, Balloon full 6,443,824 kB,
  pin-fill criterion not met; no stage executed, no attempt consumed.

## Light parallel tracks (scratch only, all complete, stopped before stages)
- Player T3 (P35–P48): P1–P48 apply rc0 in order, static audit clean,
  compile-ready after T1+T2, uncompiled. `track-player-t3/REPORT.md`
- Benchmark freeze prep validation-87 only: 87 tracks/64 clusters/
  5.43 h, local audio 87/87, held-out-118 untouched.
  `track-benchmark-freeze/REPORT.md`
- ai449 runbook: B1 F4 verdict precondition, A then B one commit,
  C separable, I1–I6/B2/B3 table, re-apply-check on post-verdict head.
  `track-ai449-runbook/REPORT.md`
