# Wave394 summary

## Form-2 F4 execution — CALIB3 VALID, gate pending RAM confirmation
- Start: head bf338c3 unmoved, resume watcher pid17695 alive consec=0,
  MemAvailable ~361 MB, balloon full.
- ~16:55Z watcher pid17695 died (restart drain, sample n=32 16:55:02Z
  consec=0, no stage). Restart opened deflation window
  (MemAvailable 1,816,312 kB observed). Coordinator restarted same armed
  executor immediately as pid1886 (no duplicate; head/porcelain verified).
- Criterion met 16:57:40Z: 5x30s >=1,048,576 kB (max 1,786,468 kB).
  Calib3 started 16:57:40Z; parallel tracks stopped on stage start.
- Calib3 ended 17:37:04Z rc=0, **attempt_valid=True**,
  probe_rss_kib=43584, probe_wall=11.88s, analyzer_wall=0.052s,
  extrapolated_gate_wall_s=247.027, gate_floor_kB=262144.
  Floor checks: probe MemAvailable 451,207,168 B vs floor 268,435,456 B
  PASS; analyzer 427,675,648 B vs 256 MiB PASS. (F4 vindicated exactly:
  451 MB would have aborted under F3 1 GiB and under 512 MiB.)
  Validator nlms_shape_files {nlms9:33, nlms10:72}.
- Calib artefacts untracked in repo docs/corpus/inherit-form2-calib3-a1-3c5ddee.*
  (analyzer/meta/per-leaf/stderr/stdout) awaiting watcher verdict commit.
- Watcher pid1886 alive in gate-topk3-confirm sampling floor 1,048,576 kB
  (validator-start), n=1 17:37:04Z MemAvailable 461,440 kB consec=0,
  balloon full. Gate executes automatically on 5x30s >=1 GiB, then
  GAP-10 A verdict append + artefacts commit main-only + exact-head CI.
  If watcher dies, restart same executor immediately (calib artefacts on
  disk; do not re-run calib).
- No compression gain claimed yet (no gate reading/verdict), no release/tag.

## Track1 benchmark hash/provenance (scratch, stopped on calib start)
71/87 validation hashes complete streaming; all 71 SHA-256 match manifest,
68/68 FLAC PCM MD5 match STREAMINFO. Remaining 16 resume post-verdict
one command. Decisions: ALAC include (macosforge/alac Apache-2.0
alacconvert pinned, CAF accounting disclosed); TTA include (ttaenc 3.4.1
GPLv2+ built in CI); OptimFROG narrow conditional http exception
fail-closed with pre-pinned SHA-256, https first. Freeze still blocked.
Report: track1-benchmark-hash/REPORT.md

## Track2 player T6 (scratch, uncompiled)
P81-P100: 102/102 steps check+apply rc0 incl FIX-P50/FIX-P58, all 100
SHA canonical, static clean. Defects: MEDIUM playlist action-row overflow
both platforms (fix-forward in/before T6 landing); LOW prune no-confirm
Android; LOW P100 cap/async append. Compile-ready after T1-T5+fix commit
conditional exact-head CI. Report: track2-player-t6/REPORT.md

## Track3 landing order (scratch)
Consolidated post-verdict checklist preview->release-eng->benchmark
rebased->ai449 (B1 verdict, commit A alone, commit B one commit, C
separable; wave393 shorthand corrected)->player tranches, naming
collisions resolved, conflicts C1-C6/X-items, CI gates per step.
Report: track3-landing-order/REPORT.md

## Next wave logic
Wave395: monitor/restart watcher pid1886 through gate->verdict->artefacts
commit->exact-head CI (verify conclusion, never shards). No parallel load
during gate stage. On verdict: freeze lifts, begin landing order track3
step 1 re-verification on post-verdict head. Resume benchmark hashes 16.
