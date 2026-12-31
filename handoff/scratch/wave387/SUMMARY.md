# Wave387 SUMMARY (incremental)

Design: IDLE-FIRST. Track 1 RAM watcher minimal load 30 min, criterion 5x30s >=1,048,576 kB, calib3-a1 immediately on criterion. Track 2 only light scratch track beside watcher (wave386 findings fixes). More tracks only after 30 min idle watch or stages complete.
State at start: head 07b5f2a, exact-head CI SUCCESS 50/50, calib3-a1 withheld wave386.
Status: both tracks spawned, running.

## Track 2 complete
All 3 wave386 findings fixed scratch-only, verified sequence apply rc0 on fresh 07b5f2a: table_version shard registration (counts 23/12/11 unchanged, union 28 groups; stale 26-group comments corrected; learned_table_id --check step folded), --version/--help preview-first re-anchor (no duplicate handler), buildToolsVersion integrated patch re-anchored post-release-0001. Nothing landed. Track 1 watcher still running.

## Track 1 complete — criterion NOT met
63 samples 30s, 31.0 min idle-first, max MemAvailable 386,660 kB, 0 >=1,048,576 kB floor, balloon full all samples. Calib3-a1/extrapolation/gate/verdict withheld, no attempt consumed, repo untouched 07b5f2a, exact-head CI success stands.
## Tracks 3-5 added after idle watch
ai449 landing rehearsal, benchmark CI pilot readiness, player tranche-2 audit — light scratch only.

## Track 3 complete
ai449 rehearsal PASS full-archive: 6 patches apply in order, self-tests 3/23 -> 4/41 -> 4/45, order mechanically enforced. Landing: B1 verdict gate first, then A 0000, B 0001-0004 one commit (§9 same-commit is discipline not patch-enforced — verify diff), C 0005 separable. Re-apply-check on post-verdict head.

## Track 5 complete
Player T2 = P11-P34 apply rc0 in sequence after T1, symbol/API audit clean, no amendments, compile-ready after T1 under exact-head CI gate. P14-P20/P23 plain diffs (git apply not am). Residual Media3/WinRT risks only CI settles.

## Track 4 complete
Benchmark CI pilot patch scratch, landing-order no conflicts both directions rc0. Fixed unconditional exit-1 shard blocker, PATH/version recording, fail-open fetch pins (manual/unpinned refused, validate-pins), plan caps fail-closed. Shard priors documented, no speed claim. Owed: corpus/pin freeze, build commands, staged pilot argv confirmation, artifact SHA pins.

## Wave387 outcome
Calib3-a1 withheld: idle-first 63 samples max 386,660 kB, 0 >= floor, balloon full. No stage/verdict/attempt/landing/release/tag/gain. Head 07b5f2a untouched, exact-head CI success stands. Scratch tracks 2-5 complete verified.
