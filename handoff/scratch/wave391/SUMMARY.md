# Wave391 — summary

## Form-2 F4 execution (watcher monitored, no duplicate stages)
- Original watcher pid 13765 died ~14:53Z in restart drain, no stage
  executed (pin-fill confirm n=23, max ~337 MB, balloon full).
- Restart opened deflation window (MemAvailable 1,891,316 kB).
  Armed executor restarted immediately as pid 1885 (same watcher.py).
- Pin-fill criterion met 14:55:32Z: 5×30 s ≥1,310,720 kB
  (1,847,776 / 1,802,280 / 1,665,356 / 1,602,252 / 1,432,496 kB).
  Pin-fill sole commit `f730e9c` pushed main-only.
- Precalib rc0 valid 14:55:39–14:56:40Z, compile RSS 816,848 KiB
  (proc_poll:10, below 1 GiB stop rule), artefacts `bf338c3` pushed.
  Remote only main, head = origin/main = bf338c3.
- Exact-head CI run 52775134214 on bf338c3: completed success
  (15:38:30Z, watcher-verified). F4 head 3c5ddee CI 52766356299
  success 50/50 stands.
- Calib confirmation then sampled 120×30 s (60 min cap): max
  555,424 kB, 0 ≥1,048,576 kB, balloon full — criterion not met,
  calib3 NOT started, no attempt consumed, no gate reading/verdict.
  Watcher exited 16:38:30Z outcome=calib_criterion_not_met.
- Resume watcher launched 16:39:32Z pid 17695
  (`wave391/watcher_resume_calib.py`, calib-phase only, pre-check
  HEAD bf338c3 + only untracked inherit-form2-3c5ddee verified),
  calib confirmation cap 4 h, then calib→extrapolation→gate→
  GAP-10 A verdict automatically on criterion. Logs/state shared at
  wave390/track1-ram/. If it dies, restart same resume script after
  verifying head/porcelain/state stages.
- No compression gain claimed, no release/tag.

## Light parallel tracks (scratch only, nothing landed)
- Player T4 P49–P60: P1–P60 apply rc0 in order, static audit clean
  except P50 duplicate `import android.os.Build` (planned fix commit
  required) and new P58 runtime defect (ALBUM_ARTIST projection
  unguarded on API 26–29, fix = mirror P11 guard). Compile-ready
  after T1–T3 conditional on fix commit. `track-player-t4/REPORT.md`
- Benchmark freeze step 2 (validation-87 only, held-out untouched):
  draft manifest/schema/cluster-strata CSV/competitor-pins drafted,
  hash fields explicitly null (hashing specified not executed, RAM),
  frozen:false not runnable. `track-benchmark-freeze2/REPORT.md`
- Preview landing sequence: full sequence apply rc0 in order on
  3c5ddee, three-tranche runbook with six sequencing constraints,
  re-verify on post-verdict head. `track-preview-sequence/REPORT.md`
