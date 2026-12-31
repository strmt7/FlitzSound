# Wave402 track A — Player step-7 re-rehearsal on ff7b97f (scratch only)

Date: 2026-12-31 (EET). **Repo not edited/committed/pushed** (head
verified `ff7b97ff999139923f57a229197f660df2b0d933` before and after;
`git diff --stat ff7b97f -- apps/` empty; the pre-existing untracked
`inherit-form2-3c5ddee` was already there and untouched). **Nothing
compiled; no emulator/device run; no hardware claim.** Followed
wave401 `track-player-step7/REPORT.md` §2 exactly, on the real
post-insets head: `ff7b97f` *is* the standalone insets commit
("Wave401 Android SDK36 edge-to-edge insets standalone before player
T1 (queue P53 brought forward)"), so there is no insets apply step
here — `apps/` was exported from `ff7b97f` (`git archive`) into
`work/tree/` (scratch git repo, 1.8 MB) and the queue applied on top.

## 1. Rehearsal result: PASS — 163 applied steps rc0 + P53 skip

`work/rehearse.py` ran the §2 sequence with `git apply --check`
before every apply, stopping on any rc≠0 (none occurred). Log:
`work/rehearse.log` (human) + `work/apply.json` (machine).
**163 applied steps, all check rc0 + apply rc0, 0 bad**, composed as
§2 predicts: 159 player patches (P1–P160 minus P53) + 3 fixes +
layout-final. (Not wave397's coincidentally-equal 163, which was
160 + 3 fixes without layout.)

Sequence as executed:

1. P1–P27 canonical wave378 paths.
2. **P28 regenerated** (`wave401/track-player-step7/patches/P28-regenerated-after-insets.patch`,
   sha256 `f3dad1147588f548f3bcfc7c4571d928405c25130300f6d7e3882a495abfff84`)
   rc0. Negative control: original `wave234/track3/P28.patch`
   check **rc1** at this point, as expected.
3. P29–P49.
4. **P50 regenerated** (sha256
   `e5ef874d921a16069d0df5fe964bca8d2f7ccabee9a27dd38abf3862811b8c3c`)
   rc0, P51 rc0, **P52 regenerated** (sha256
   `e32b0b9f669f45b189b4892a20ab1b07fd5a7f73b03a04ad3d3fd32fb3ad66bb`)
   rc0. Negative controls: originals `wave256/track3/P50.patch` and
   `wave258/track3/P52.patch` both check **rc1**, as expected.
   The regenerated drafts apply clean on the real `ff7b97f` base —
   no re-derivation needed.
5. **P53 SKIPPED** (recorded in log; `wave259/track3/P53.patch` not
   applied — duplicates the landed insets commit).
6. P54–P60, then FIX-P50
   (`wave393/track2-player-t5/patches/FIX-P50-duplicate-build-import.patch`,
   sha256 `13acabf1c86425bb071f0bb80a05d2a5fc51b52e50649dbe30fa61523a7c2b96`)
   and FIX-P58
   (`wave393/track2-player-t5/patches/FIX-P58-album-artist-api30-guard.patch`,
   sha256 `b76f0d58b96d595da854300eaadb79b2f6667415706477d26cc393bc268e7d7c`),
   both rc0.
7. P61–P120, then FIX-P104-P108
   (`wave395/track2-player-t7/patches/FIX-P104-P108-rotate-dedupe-row-scope.patch`,
   sha256 `248638fcc803b2b6fa0ebe8de77312d3cb38e291ca404eed182be8767cd8e712`)
   rc0.
8. P121–P143 (T8) rc0.
9. P144–P160 (T9) rc0 with wave394 step-16 provenance: P144/P146/
   P148 + P152–P160 = wave379 re-anchored copies, P145/P147
   canonical originals, P149/P150 = wave385 recreated, P151 =
   wave385 `P151-reanchored-after-P149P150.patch`.
10. **Layout-final**
    (`wave398/track-player-layout/patches/FIX-layout-overflow-flowrow-scrollviewer-final.patch`,
    sha256 `b96f9f813123c4286c379e5df5c3688eb58a3023c8b1d2d7f83605ec9efa2782`)
    rc0 as the last step.

Final-tree invariants (grep, in log): exactly one
`enableEdgeToEdge()` (`MainActivity.kt:111`), exactly one
`safeDrawingPadding()` (root `Column`, `:2219`), exactly one
`activity-ktx` line in `app/build.gradle.kts`, **no `imePadding`
anywhere in `apps/`**. Base export invariants likewise held
(`enableEdgeToEdge()` :90, `safeDrawingPadding()` :518, count 1, no
`imePadding`). Final scratch diff vs base export: 23 files,
+19,323/−428 (tracked files; 25 paths incl. new files).

**Step 7 passes** (wave401 §2 criterion: full sequence rc0 on the
post-insets head). T1 may start. Apply-clean ≠ compiled ≠ correct:
the whole queue remains first-compile exposure, smallest at T1.

## 2. T1 (P1–P10) landing list for the coordinator

10 commits, one per patch, one push, on top of `ff7b97f`. Paths are
canonical (wave378 `track-b/results.json`), relative to
`~/workspace/flitzsound-work/`; sha256 recomputed from disk this run
and **all 10 match the wave378 canonical record**. Patches are plain
diffs with no embedded commit message, so subjects below are
proposed (derived from patch content); keep the P-number in the
subject for fix-forward traceability. Apply with `git apply` (not
`git am`); verify each sha256 before applying; `git apply --check`
before each. T1 total +663/−42 (matches wave394 tranche arithmetic).
No insets obligation in T1. Gate after the push: **exact-head CI
workflow conclusion success, 50/50 jobs**, specifically incl.
`app-android` (testDebugUnitTest + assembleDebug + bundleRelease +
16 KB alignment) and `app-windows` (core DLL + WinUI x64 + unit
tests + unsigned MSIX); queued/in-progress/cancelled/superseded ≠
green; do not stack T2 on a red or still-running head; fix-forward
commits naming the P-number, never edit pushed patch commits;
remote verified only `main`, 0 PRs/tags after the push; no
release/tag without Greg's explicit go. This is the first player
compile — compile fixes are honestly unknown in count.

| # | Canonical path | sha256 | Bytes | +/− | Proposed subject |
|---|---|---|---|---|---|
| P1 | `wave208/track3/patches/0001-P1-player-smtc-metadata-race.patch` | `85bb8f783c527700acf60c699486dbbcbdf6ca46642663b5c865b3036829fb66` | 6,672 | +89/−0 | Player P1 (Windows): SMTC metadata token guard for rapid track changes |
| P2 | `wave208/track3/patches/0002-P2-player-android-group-label-trim.patch` | `ed9a858dc58d71e95b21eb06caa5f2482e4e0f66fcdfc813cbe6b447b8492c68` | 4,487 | +47/−4 | Player P2 (Android): trim album/artist group labels |
| P3 | `wave208/track3/patches/0003-P3-player-smtc-token-long.patch` | `19fa33e1c26e31fc3022871893f79f9bbb53c1afe7a98050ed1ec458d8bc38b6` | 3,648 | +22/−4 | Player P3 (Windows): SMTC metadata token int to long (no wrap) |
| P4 | `wave208/track3/patches/0004-P4-player-android-group-label-tests.patch` | `80efcd8f4454dcd2dc55af6500c540d6b0a84a73ad16fdf2c07128f5639b77d1` | 3,209 | +69/−0 | Player P4 (Android): group-label trim tests |
| P5 | `wave211/track4/patches/0005-P5-player-windows-common-format-smtc-metadata.patch` | `e5340fa92f6c58854aeb3399a72da9094c69e86d2c47f08ca0deda655f55b3d0` | 10,228 | +171/−3 | Player P5 (Windows): common-format SMTC metadata from shell properties |
| P6 | `wave212/track4/patches/0006-P6-player-android-fls-tag-trim.patch` | `543cdee87c782a9daa96685761413d4b731b5723f74dbea94b5d3537f76303d9` | 3,761 | +51/−3 | Player P6 (Android): normalize .fls tags (trim name/value, drop blank) |
| P7 | `wave213/track5/patches/0007-P7-player-android-restored-blank-metadata.patch` | `dd14769c619a59c9be741ad50fca91747fdde82cfaba240cd78514675cb6ce53` | 3,618 | +31/−4 | Player P7 (Android): restored blank metadata restores as null |
| P8 | `wave214/track5/patches/0008-P8-player-windows-stale-playlist-delete.patch` | `d60a8d3e7081a78525ac3911daf09d5ba880292bac5fec36a12fd12a866a9ecb` | 5,086 | +51/−7 | Player P8 (Windows): playlist Delete acts on visible selection only |
| P9 | `wave215/track5/patches/0009-P9-player-android-duplicate-add-status.patch` | `525585e41ffeed9c3b765ea6a65f1f4af9a24cf845d0cb97f8083e95b625a5da` | 4,184 | +58/−12 | Player P9 (Android): duplicate playlist add reports not-added |
| P10 | `wave216/track3/patches/0010-P10-player-windows-pathless-playlist-snapshot.patch` | `55eeb5522c6380ca990c54eeb3eef9815ad55f0f80dab9abf515c71fee7b6db2` | 5,353 | +74/−5 | Player P10 (Windows): playlist snapshot counts and skips pathless entries |

Files touched (for commit-body / review scoping):

- P1: `apps/windows/FlitzSound.App.Tests/TransportLogicTests.cs`,
  `apps/windows/FlitzSound.App/MainWindow.xaml.cs`,
  `apps/windows/FlitzSound.App/TransportLogic.cs`
- P2: `apps/android/app/src/main/java/com/flitzsound/app/Library.kt`,
  `apps/android/app/src/test/java/com/flitzsound/app/LibraryLogicTest.kt`
- P3: same three files as P1.
- P4: `apps/android/app/src/test/java/com/flitzsound/app/LibraryLogicTest.kt`
- P5: `apps/windows/FlitzSound.App.Tests/LibraryLogicTests.cs`,
  `apps/windows/FlitzSound.App/LibraryLogic.cs`,
  `apps/windows/FlitzSound.App/MainWindow.xaml.cs`,
  `apps/windows/README.md`
- P6: `apps/android/app/src/main/java/com/flitzsound/app/FlitzSoundExtractor.kt`,
  `apps/android/app/src/main/java/com/flitzsound/app/Library.kt`,
  `apps/android/app/src/test/java/com/flitzsound/app/LibraryLogicTest.kt`
- P7: `apps/android/app/src/main/java/com/flitzsound/app/PlaybackService.kt`,
  `apps/android/app/src/main/java/com/flitzsound/app/QueueState.kt`,
  `apps/android/app/src/test/java/com/flitzsound/app/QueueStateTest.kt`
- P8: `apps/windows/FlitzSound.App.Tests/LibraryLogicTests.cs`,
  `apps/windows/FlitzSound.App/LibraryLogic.cs`,
  `apps/windows/FlitzSound.App/MainWindow.xaml.cs`
- P9: `apps/android/app/src/main/java/com/flitzsound/app/Library.kt`,
  `apps/android/app/src/main/java/com/flitzsound/app/MainActivity.kt`,
  `apps/android/app/src/test/java/com/flitzsound/app/LibraryLogicTest.kt`
- P10: `apps/windows/FlitzSound.App.Tests/PlaylistCodecTests.cs`,
  `apps/windows/FlitzSound.App/MainWindow.xaml.cs`,
  `apps/windows/FlitzSound.App/PlaylistCodec.cs`

Note: P6 and P9 are headerless plain diffs (no `diff --git` lines);
`git apply` handles them (proved rc0 in this rehearsal, in sequence
on the `ff7b97f` base) — do not use tooling that requires git
headers for those two.

## 3. Artefacts

- `REPORT.md` — this report.
- `work/rehearse.py` — re-runnable rehearsal (exports `apps/` from
  `ff7b97f`, full §2 sequence, negative controls, invariants).
- `work/rehearse.log`, `work/apply.json` — 163-step apply evidence
  (+ P53 skip + 3 negative controls).
- `work/tree/` — scratch final tree (base + queue + fixes + layout),
  retained for coordinator inspection; safe to delete.
