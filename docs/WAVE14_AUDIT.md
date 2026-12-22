# Wave 14 audit (2026-12-22)

Coordinator respawn ~01:54 UTC. Four light parallel audits; no
heavy compute launched (3 detached runners live, RAM 106-310 MiB
available of 7.8 GiB, load ~4-7, disk 29%). CI exact-head run
50946737466 for `ef78ab4` completed **success** (50/50 jobs,
0 failed, verified ~02:17 UTC; in_progress/not green before
that). Remote only `main`, 0 PRs, 0 tags, clean tree at start.
No push was made while that run was in progress, to avoid
concurrency cancellation of the exact-head run.

## Runners (unproven until they finish)

1. Cumulative e8 held-out (`wave6-heldout`, pin `2c671d4`,
   pre-h48): still 12/33 verified, encoding
   `86_cullah_jane_the_ripper` (etime >80 min, ~102% CPU).
   No partial extrapolation. Claim only at 33/33.
2. e9 paired crops (`wave6-e9e10`, pin `2c671d4`, uniform
   16384): prelude triple complete (flac8 50,240 / e8 41,120 /
   e9 40,844 B verified). Contrapunctus flac8 53,666 / e8
   44,725 B verified; e9 encoding since 01:55 UTC (nice'd,
   ~27% CPU under contention — slow). Paired n=11 NOT yet
   complete. Preliminary n=10 (pre-h48 crop claim only):
   e9 378,822 vs e8 382,634 B = -0.9963%, 10/10 wins, median
   -0.8892%, range -3.7581..-0.2112%; e9 vs FLAC-8 -21.7869%
   10/10. e8 vs FLAC-8 is final at n=11: 427,359 vs 538,012 B
   = -20.5670%, 11/11, median -19.0035%.
   Duplicate-row correction: the second identical contrapunctus
   e8 row (44,725 B) has ALREADY landed (results 67->69);
   `summarize.py` paired totals dedupe last-wins so bytes/
   wins/median/range are unaffected, but its CPU/wall footer
   double-counts (prints e8 n=12 cpu 610.3 wall 2129.9;
   correct deduped n=11 cpu 558.8 wall 1938.4). Do not edit
   results.jsonl while the queue runs. Harvest at results=70:
   final e9 total = 378,822 + contrapunctus e9 bytes vs fixed
   e8 427,359 / FLAC-8 538,012, scoped pre-h48 crop only.
3. AI/neural h64 (`wave7-ai`): ep4 checkpoint 01:37 UTC
   (loss ep4 0.71433 vs ep3 0.71428, +0.00005), ep5 checkpoint
   02:07 UTC, ep6 in progress of 12. No final/int bin yet;
   held-out untouched, no sentinel. Guarded protocol re-checked
   against WAVE13: allowlist/sha/gate (bits <=237,799,409 AND
   >=110/111)/validation int-exact pre-touch all present.
   Minor gaps (not gate-integrity): EMA quarantine moves only
   final EMA files, per-epoch EMA checkpoints remain in
   models/ (no eval path via guarded script); sha recorded not
   pre-pinned and export provenance is existence-only;
   unguarded `final_heldout.sh` still exists — must not run.

## Inheritance / D7+D4 / E2 / F-track

Inheritance probe remains ready-but-uncompiled; compile +
`--max-tracks 3` calibration deferred again — RAM headroom
never genuinely freed (106-310 MiB available vs 0.3-0.8 GB
estimated compile RSS). Gate/sequence per WAVE13 unchanged.
D7+D4: anchor drift re-checked (`b56528d..ef78ab4` docs +
inherit tools only, 10 files); S0 baseline capture + S1
plumbing spec prepared in audit detail, no code/builds while
RAM tight; flag-off byte-identity vs `e58378d` every slice;
E2 after D7+D4 verdicts per WAVE11 amendments. F-track
screens (F1+F7 first) designed, still unmeasured; held-out-33
touched once at exact trial only.

## Pool / component / players / GPU

Pool closed negative at scale (LOO <=0.009%; N=50-141 charged
negative); revisit only as carrier for a passing asset — none
has passed. Component: B12 section-copy crop win stands,
full-track unmeasured. Players/GPU compile-verified in CI
only; no real-device/Windows hardware verification, WASAPI
exclusive not implemented, GPU ranks/proposes with CPU exact
verify, Lavapipe correctness only.

## Sequencing

1. Contrapunctus e9 -> harvest paired n=11 (caveats above).
2. h64 ep6-11 -> raw int export -> guarded held-out gate.
3. Inheritance compile+calibration when RAM genuinely frees.
4. D7+D4 S0-S6, then E2 S7-S9; F7+F1 in a light slot.
   Held-out e8 analyze only at 33/33; never change a runner
   binary mid-run; one heavy job at a time.
