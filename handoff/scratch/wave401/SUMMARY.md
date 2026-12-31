# Wave401 summary — ai449 A/B/C + SDK36 insets landed, all exact-head CI SUCCESS 50/50

## Landing step 6 (ai449) — DONE
- Re-verified bundle on `0290105` first (verify.sh/log here): blobs
  unchanged since verdict `1539150` (doc 2572bb4a…, checker
  1dca8760…), diff 0 lines, patch SHA-256s unchanged (refreshed 0000
  `258a8bde…` wave397, not stale wave386), sequential apply rc0,
  self-tests 3/23 → 4/41 → 4/45, §8 boxes unchecked.
- Commit A `2f5a0b7` alone (freeze §9.76 B2-A/I2-A record, 1 file
  +63/−3). Exact-head CI 52869812960 success 50/50 (jobs API).
- Commit B `ff2ada5` one commit 0001–0004 (both bundle files,
  +514/−77), local self-test 4/41. Exact-head CI 52875542435
  success 50/50; CI log shows self-test 4/41 in core shard.
- Commit C `1a01b46` alone 0005 (+27/−2), local 4/45. Exact-head
  CI 52880564407 success 50/50; CI log shows 4/45.
- No §8 box checked, no dump/training authorised; B2/B3/I1–I6
  unchanged. Corpus-449 stays untrained/gated.

## Insets decision — EXECUTED standalone before step 7/T1
- Decision: land now, not at T4 — targetSdk 36 already on main, so
  content-under-system-bars is live. Commit `ff7b97f` (2 files
  +19/−1, wave400 patch = queue P53 brought forward), obligations in
  commit body: regenerate P28 at T2, P50/P52 at T4, DROP P53 at T4,
  never add imePadding() (safeDrawing includes IME).
- Exact-head CI 52885452588 success 50/50 (app-android/core-android
  success). Compile-verified only, no hardware claim.
- Remote only main, 0 PRs, 0 tags/releases. No release/tag.

## Parallel tracks (scratch only)
- Benchmark freeze prep: landed draft byte-identical wave393;
  prototype hash-fill 87/87, validator 469→121 blockers (manifest
  23 + pins 98, none hash-related); exact hash-fill/second-decoder/
  pin-freeze/pilot sequences. track-benchmark-freeze/REPORT.md
- Player step7: insets-first full rehearsal 164 steps rc0 (P53
  skipped, P28/P50/P52 regenerated drafts byte-identical line
  multisets, layout-final after T9 rc0 on insets-first stack);
  T1–T11 sequence with CI gates + obligation bite points.
  track-player-step7/REPORT.md + patches/
- Re-measure prep: e5 33/33 first → e8 → e9 probe sequence updated
  for clean break (+44 B/file TableVersion, gross headline),
  pin/RAM gates, budgets, decision gates. track-remeasure-prep/
- Tool queue: waves333–383 fail-open/leakage patches inventoried,
  apply-checked on ff7b97f, batched landing order (leakage/false-
  green first; corpus_splits landing needs freeze-doc record).
  track-tool-queue/REPORT.md

## Next
Wave402: landing step 7 player re-rehearsal on ff7b97f (163 steps +
P53 skip, regenerated P28/P50/P52), then T1 with exact-head CI
50/50 per tranche; or benchmark hash-fill commit (121 blockers
remain after) — coordinator sequences. No release/tag without Greg.
