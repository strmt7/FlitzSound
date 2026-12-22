# Wave 15 audit (2026-12-22)

Coordinator respawn ~02:22 UTC. Four light parallel audits,
cross-checked; no heavy compute launched (3 detached runners
live, RAM 81-485 MiB available of 7.8 GiB, load ~3-6, disk
29%). HEAD = origin/main = `3dc51ce`, clean at start, remote
only `main`, 0 PRs, 0 tags/releases, gh as strmt7 (ADMIN).
CI exact-head run 50952430641 for `3dc51ce` completed
**success** (50/50 jobs, verified ~02:48 UTC; in_progress/
not green before that).
Prior `ef78ab4` run 50946737466 completed **success**
(50/50 jobs, exact-head conclusion). No push while the
exact-head run was in progress, to avoid concurrency
cancellation.

## Runners (unproven until they finish)

1. Cumulative e8 held-out (`wave6-heldout`, pin `2c671d4`,
   pre-h48): advanced 12/33 -> 13/33 verified during this
   wave (`86_cullah_jane_the_ripper` 2,267,205 B verified,
   enc 5,584.9 s; now encoding
   `88_jesse_spillane_ruffling_feathers`). No partial
   extrapolation; claim only at 33/33.
2. e9 paired crops (`wave6-e9e10`, pin `2c671d4`, uniform
   16384): results still 69 lines, below harvest threshold
   70. Contrapunctus FLAC-8 53,666 / e8 44,725 B verified;
   e9 encoding since 01:55 UTC (nice'd, ~28% CPU under
   contention). Paired n=11 NOT yet complete. Preliminary
   n=10 (pre-h48 crop claim only): e9 378,822 vs e8 382,634 B
   = -0.9963%, 10/10 wins, median -0.8892%, range
   -3.7581..-0.2112%; e9 vs FLAC-8 484,346 B = -21.7869%,
   10/10. e8 vs FLAC-8 final at n=11: 427,359 vs 538,012 B
   = -20.5670%, 11/11, median -19.0035%. Duplicate
   contrapunctus e8 row (44,725 B, twice): paired totals
   dedupe last-wins, bytes/wins/median/range unaffected;
   `summarize.py` CPU/wall footer double-counts (prints
   e8 n=12 cpu 610.3 wall 2129.9; correct deduped n=11
   cpu 558.8 wall 1938.4). Do not edit results.jsonl while
   the queue runs. Harvest at results=70: final e9 total =
   378,822 + contrapunctus e9 bytes vs fixed e8 427,359 /
   FLAC-8 538,012, scoped pre-h48 crop only.
3. AI/neural h64 (`wave7-ai`): ep6 checkpoint landed
   02:25 UTC, loss ep6 0.71384 (ep5 0.71402, ep4 0.71433,
   ep3 0.71428; cnt=54,000,703 rows, train+validation
   loss, not a held-out metric), ep7 of 12 in progress.
   No final/int bin yet; held-out untouched, no sentinel.
   Guarded protocol re-verified in
   `scripts/final_heldout_guarded.sh`: allowlist/33,918 B/
   sha, gate bits <=237,799,409 AND >=110/111, validation
   int-exact (mismatches 0) before sentinel/held-out touch.
   Minor gaps (not gate-integrity): per-epoch EMA
   checkpoints (now 21) remain in models/ (no eval path
   via guarded script); sha recorded not pre-pinned;
   export provenance existence-only; unguarded
   `final_heldout.sh` still exists — must not run.

## Inheritance / D7+D4 / E2 / F-track

Anchor drift re-checked: `b56528d..3dc51ce` is 11 files
(8 docs + 3 inherit tools), zero `src/include/tests`/apps
code drift, so D7D4/E2 design anchors remain code-valid;
restate flag-off baseline as "code-identical to `e58378d`,
HEAD `3dc51ce`" at S0. Inheritance probe still
ready-but-uncompiled (not in CMake/CI); compile +
`--max-tracks 3` calibration deferred again — RAM never
genuinely freed (81-485 MiB vs 0.3-0.8 GB estimated
compile RSS). Gate/sequence per WAVE13 unchanged
(>=0.03% frame-incremental authorises only whole-file
trial; near-miss <=0.01 pp -> `--topk 8` before killing).
D7+D4 S0-S6 spec frozen in WAVE13/14 prose + 806-line
design doc, no code; E2 S7-S9 after D7+D4 verdicts per
WAVE11 amendments. F7+F1 is least ready: designed in
prose only, no standalone spec/probe — writing that spec
(inputs, validation crops, performer-disjoint A/B split,
denominators) plus a D7D4 S0-S6 checklist doc is the
available light-slot work before any build.

## Pool / component / players / GPU

Pool closed negative at scale (LOO <=0.009%; N=50-141
charged negative); revisit only as carrier for a passing
asset — none has passed. Component: B12 section-copy
Komiku crop -9.159% e8 stands, full-track unmeasured.
Players/GPU compile-verified in CI only; no
real-device/Windows hardware verification, WASAPI
exclusive not implemented, unsigned AAB/MSIX, GPU
ranks/proposes with CPU exact verify, Lavapipe
correctness only. No change since WAVE14 (HEAD is the
WAVE14 commit; this audit is the only new file).

## Sequencing

1. Contrapunctus e9 -> harvest paired n=11 (caveats above).
2. h64 ep7-11 -> raw int export -> guarded held-out gate.
3. Inheritance compile+calibration when RAM genuinely
   frees (first freed heavy slot; cheapest decisive test).
4. Light slot: F7+F1 spec + D7D4 checklist docs; F7+F1
   screen between heavy jobs, held-out-33 touched once at
   exact trial only.
5. D7+D4 S0-S6, then E2 S7-S9. Held-out e8 analyze only
   at 33/33; never change a runner binary mid-run; one
   heavy job at a time.
