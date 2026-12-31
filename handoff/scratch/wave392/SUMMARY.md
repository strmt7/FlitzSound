# Wave392 SUMMARY — 2026-12-30 ~16:22–16:25 UTC (supervision 18:21 EET)

Coordinator + 3 light scratch tracks beside gated watcher. Nothing landed/committed/pushed; no compression gain claimed (none measured); held-out not read by coordinator/tracks (see D1 caveat about wave391 generator).

## Watcher / head / CI (read-only, start→end)
- Watcher pid1885 alive throughout (elapsed 01:29→01:31). calib3-confirm n=89 (16:22:30Z, MemAvailable 472,888 kB) → n=94 (16:25:00Z, 441,880 kB); range in window ~442–473 MB, consec=0 always, floor 1,048,576 kB never approached, balloon full 6,443,824 kB. No stage started; no interference.
- Head unchanged bf338c38aefca9b8b9933b7b19dc59c39e9dcead local=remote, remote only main (ls-remote: HEAD+main), untracked only inherit-form2-3c5ddee.
- Exact-head CI run 52775134214 re-verified at end: status completed, conclusion success, headSha bf338c3 (50/50 per spawn verification).

## Track1 — benchmark-freeze2 adversarial review (track1-benchmark-review/REPORT.md, 174 lines)
Verified exact: 87 validation-only tracks, buckets/cluster_keys 87/87, 64 clusters, strata/hours/bytes, archival 28 subset, CSV↔manifest, disclosed nulls, generator opens no audio, no held-out row/id/performer reproduced.
New defects beyond wave391's disclosed B1–B6/G1–G6 (all still freeze blockers):
- MAJOR D1: `heldout_read:false` overstated — make_draft.py:66-74 loads all 11 manifests whole and reads every row's performer (held-out included) before discarding. Audio/dumps untouched, nothing reproduced, but metadata was read; wording must be corrected before any freeze claim relies on it.
- MAJOR D2: schema fail-open — mutation tests all accepted (frozen:true with nulls, split:"heldout", bucket 0, duplicate track, path:"..wav", etc.); most expressible in JSON Schema despite deferral claim.
- MAJOR D3: pins pin no settings — 16 competitor rows all url/sha/binary/version null, no argv/thread/container field exists; sac-veryhigh/best present contradicting REPORT; ALAC/TTA absent; TAK/ALS gate ambiguity.
- MAJOR D4: spec-byte ambiguity — literal `\`+`0` in specs vs actual NUL in generator (recomputation-verified); needs hex/test vector.
- Minor D5–D11: no source hashes/commit, silent overwrite, kind()/stratum() gaps, licence URL rewritten unverified, duplicate LibriSpeech hosts, 118/449=26.3% vs 20-pt bucket unreconciled, archival cost understated, single-line JSON.
Conclusion: draft is arithmetically sound but NOT freeze-ready; D1–D4 + B/G items must close first.

## Track2 — preview-sequence + player-t4 review (track2-preview-player-review/REPORT.md, 149 lines)
Log/tree analysis only, no apply re-run (~436 MB MemAvailable), everything uncompiled — apply-clean ≠ build evidence (both wave391 reports state this correctly).
Verified: preview log re-derives exactly (7 standalone, 7/7 sequence, negative control rc1, counts match); T4 apply.json re-derives exactly (60 entries all rc0, +969/−80, paths exist, git-format); both T4 defects confirmed in stacked tree (duplicate `import android.os.Build` MainActivity.kt:14–15; P58 unguarded ALBUM_ARTIST PlaybackService.kt:511, only SecurityException catch :557 vs unused guard Library.kt:201).
Defects: MEDIUM stale base 3c5ddee vs head bf338c3 (diff wrapper+precalib only, transfer likely but unproven; T4 lacks re-verification section); MEDIUM Tranche-A order P1→P2→P3→CF not the logged order (CF last after H1; rests on wave388); LOW run.sh not reusable verbatim, some claims not in log; LOW T4 provenance thin; LOW cross-queue build.gradle.kts contention (preview R1/H1 + player P53), preview-vs-player order unfixed, targetSdk-36 impact unaudited.
Freeze handling, C1–C6, exact-head CI gates, T4 mandatory fix-commit verdict sound. No landing authorised (freeze holds).

## Track3 — post-form-2 next-lead design (track3-next-lead/REPORT.md, 251 lines)
Checked H-series first (registry_h1_h138.tsv; wave340/341 kills/undecided; wave342–377 H188–H222 preregistered NOT RUN; wave384/385 queue + registry freeze; wave390 ai449 runbook) — chosen experiment is NOT a new H-number, respecting registry freeze.
Design: union-objective h48 at fixed width, judged on exact whole-file bytes. h48 trained on per-leaf surrogate but admission ships min-size leaf from union — wrong functional; soft-min (τ=0.05) + 65th bundle feature, width unchanged (h64 failed: capacity not constraint). Arms A0 incumbent / A1 64-feature plain control / A2 65-feature soft-min candidate on identical corpus-449 rows/seed/flags + validation-only ablations.
- Stage 0 folds in h48 whole-file measurement (= queue step-1 e8 re-measure post-verdict). Sac-gap targeting rejected: advance tier 45,206 B = 1.73% of 2,618,568 B Sac gap, 4.41% of 1,024,342 B OptimFROG gap — designing toward unidentified mechanism.
- Population train-244 / validation-87 selection / one guarded heldout-118 shot; held-out-33 never tuned on.
- Thresholds kill 18,082 B / advance 45,206 B materiality layered over frozen corpus-449 gates (val ≥0.008%, heldout ≥0.010% + ≥117/118); leaf win without whole-file win = kill.
- Cost caps decoder ≤5,472 MACs/bit, decode ≤A0+2%, encode ≤A0+5%; exact-size admission, side info charged, verify-by-readback + decode-SHA 100%, slice/concentration guards, D7+D4 <0.05% reorder rule.
Design only; execution gated on form-2 verdict + RAM.

## Cross-check / honesty
- Coordinator spot-checked: report files exist (174/149/251 lines), head/remote/CI re-verified at end, watcher samples read start+end. Track-internal recomputations taken from track reports (light methods stated), not independently re-run wholesale under RAM constraint.
- No gain claimed, nothing landed, watcher untouched, calib3 still withheld on RAM (MemAvailable falling: 473→442 MB in window).
- Next: on sustained ≥1 GiB + GAP confirmation watcher executes calib3 itself; post-verdict queue per track3 Stage 0; benchmark freeze blocked on D1–D4+B/G; preview/player landing blocked on freeze + T4 fix-commit + re-anchor to bf338c3.
