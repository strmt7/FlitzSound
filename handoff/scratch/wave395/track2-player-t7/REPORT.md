# Wave395 Track2 — Player tranche T7 audit (P101–P120) (scratch only)

Date 2026-12-30. T7 per wave385 tranche plan = **P101–P120** (20 patches,
+2,617/−0, pure insertions; canonical paths/hashes from wave378
`track-b/results.json`). Base: fresh `git archive bf338c3 apps` in
`work/tree/`. Repo untouched (HEAD still
`bf338c38aefca9b8b9933b7b19dc59c39e9dcead`; only pre-existing untracked
calib3 artefacts + `inherit-form2-3c5ddee`); form-2 gate stage had not
started before/during/after (state stages = calib3 only, outcome null),
watcher untouched, no heavy load (MemAvailable ~312–354 MB).
**Nothing landed, nothing compiled, no held-out read. Apply-clean +
static audit ≠ compiled ≠ correct — and this tranche proves why: see
the HIGH defect below.**

## Measured

- **122/122 steps `git apply --check` + apply rc0 in order**: P1–P60,
  then wave393's FIX-P50/FIX-P58 at their T4 position, then P61–P100
  (T5+T6), then P101–P120 (T7). Per-step log in `work/apply.json`
  (script kept: `work/apply_sequence.py`); **all 120 queue patch
  SHA-256s match wave378 canonical** — stale-base concern remains
  retired through P120.
- T7 shape: playlist-list management pairs, **no new files**, no
  manifest/gradle/csproj changes, **no new imports/usings at all**.
  Adds per file: Windows `PlaylistCodecTests.cs` +603,
  `MainWindow.xaml.cs` +469, `PlaylistCodec.cs` +433,
  `MainWindow.xaml` +40 (10 buttons × 4 lines); Android
  `LibraryLogicTest.kt` +480, `Library.kt` +309, `MainActivity.kt`
  +283. Every patch carries exactly one test case (10 Android `@Test`,
  10 Windows registered in `PlaylistCodecTests.Register`; 7–16
  assertions each by `assert`/`Check.` count).
- Pairs: M3U import P101 (Windows; completes P100 Android), merge two
  playlists P102/P103, dedupe tracks P104/P105, clear P106/P107,
  rotate P108/P109, sort list by name P110/P111, reverse list
  P112/P113, sort list by size P114/P115, remove empty P116/P117,
  remove exact duplicates P118/P119, merge same-name P120
  (Android-only in T7; Windows counterpart P122 sits in T8, with the
  unrelated P121 USB patch between — verify the boundary at T8).
- Stacked tree static checks: no duplicate imports/usings in any of 31
  `.kt`/`.cs` files, crude brace balance clean everywhere, all 12
  XML/XAML files well-formed, 65 XAML `x:Name`s no duplicates, all 46
  `Click=` handlers resolve to a `.cs` definition, no TODO/FIXME.
  All 10 new Windows buttons follow `NewPlaylistButton.Visibility`
  (Playlists view only). No new SDK-guard/MediaStore surface.
- Logic layer read in full (all 20 additions): uniformly fail-closed
  and non-mutating — bad index → null, identical Android playlists
  fail closed (rows carry no index), no-op results are not saved,
  Windows list reorder/remove handlers remap the selected index by
  reference (selection clears if the selected playlist was removed),
  sort tie-breaks are explicit (case-insensitive, exact, original
  index on Windows; stable sort on Android). P101 import: 4 MiB cap,
  100,000-entry cap, duplicate/ambiguous library path → null, second
  `#PLAYLIST:` → null, unresolved entry → nothing imported, and it
  re-reads `_library`/`_playlists` after the picker `await` (the
  stale-capture flaw noted in P100/T6 is not repeated). Windows codec
  has no playlist/track caps (P103 comment is accurate), so P101/P103
  need no cap guard. Android P102 merge correctly guards the
  `MAX_TRACKS` (100,000) decode cap.

## Defects in T7

- **HIGH (compile-blocking) — P104 Dedupe and P108 Rotate buttons are
  inserted in the wrong scope on Android.** Both `TextButton`s landed
  in the Playlists **header** `Row` (between "New from library" and
  "Import .m3u", stacked `MainActivity.kt` ~2528/2533), where
  `playlist` is not bound — it exists only inside
  `items(playlists) { playlist -> ... }` below. As stacked, T7 cannot
  compile (`unresolved reference: playlist`, twice), despite applying
  cleanly. P102 Merge / P106 Clear anchored correctly in the
  per-playlist row; P104/P108 anchored on the header's identical
  `}` + `TextButton(` context. Drafted fix, scratch only:
  `patches/FIX-P104-P108-rotate-dedupe-row-scope.patch`
  (sha256 `248638fc…e712`) moves both buttons into the per-playlist
  row after Merge; verified `git apply --check` + apply rc0 on a copy
  of the stacked tree, line/brace counts unchanged, buttons then
  inside `items(playlists)` scope. Land it as a named fix-forward
  commit at the end of T7 (after P120) — do not edit the landed
  P104/P108 commits. Still uncompiled: CI settles it.
- **MEDIUM (usability, cumulative) — the T6 overflow gets materially
  worse.** Android header `Row` (non-scrollable, `SpaceBetween`) now
  holds 10 buttons (Sort by name, Reverse order, Sort by size, Remove
  empty, Remove duplicates, Merge same-name, New from library,
  Rotate, Dedupe, Import .m3u) plus the playlist-count text; the
  per-playlist row holds 14 `TextButton`s (16 once the HIGH fix moves
  Rotate/Dedupe in). Windows adds 10 more buttons to the same
  non-wrapping centred horizontal `StackPanel` (27 buttons in the
  panel total, visibility subsets aside). Trailing actions will clip
  unreachable at phone/normal window widths on both platforms; no
  compiler catches this. The T6 recommendation stands and is now
  urgent before any release build: overflow menu, wrapping
  `FlowRow`/panel, or horizontal scroll, as a named layout commit
  in/before the tranche that first ships — ideally before T7 lands,
  since T7 is where the header row breaks too.
- **LOW (data-loss, unrealistic sizes) — P120 merge-same-name bypasses
  the `MAX_TRACKS` cap P102 guards.** Two same-name playlists whose
  distinct track union exceeds 100,000 merge into one playlist that
  `decodePlaylists` then rejects wholesale on next launch (whole
  persisted set undecodable). Fix-forward: fail closed when any
  merged group would pass `MAX_TRACKS`, with an honest status —
  returning unchanged/0 would misreport as "No same-name playlists",
  so the result type needs a distinct failure (nullable or sealed),
  unlike a silent guard. P120's test has no cap case; P102's does.
- **LOW (destructive, no confirmation) — Clear (P106/P107), merge
  (source removed), dedupe, remove-empty and remove-duplicates are
  all one-tap irreversible**, now sitting in the overflowing rows
  above where misclicks are likeliest. Delete already had no
  confirmation pre-T7, so this is pattern-consistent, but Clear
  empties a playlist in one tap with no count/undo. Mirror the
  Windows P91 prune confirmation (count + cannot-be-undone) at least
  for Clear and merge, in the same fix-forward batch as the T6
  Android prune confirmation.
- **LOW (armed-state UX) — two-tap merge has no expiry or visible
  armed indicator on either platform.** `mergeSource`/`_mergeSource`
  persist across other operations and view switches; the status line
  that announced arming is overwritten by the next action, so a later
  Merge tap merges when the user expected to arm. Fail-closed
  re-resolution prevents merging the *wrong* playlist, not an
  *unexpected* merge. Clear the armed source on view change / other
  playlist mutations, or show it persistently. Windows also starts
  playing the destination on selection (comment acknowledges it).
- INFO — P101 relative M3U paths from other players do not resolve
  (absolute library paths only); documented in-code, fail-closed,
  but "Import" will refuse most foreign .m3u files — expectation
  question for landing, same class as T6's P98 note.
- INFO — sort-by-name/size ordering can differ cross-platform for
  non-ASCII names (Kotlin `lowercase()` vs Windows
  `OrdinalIgnoreCase`); cosmetic.
- INFO — P120 membership test is O(tracks²) (`trackId !in tracks` on
  a list) and P119 is O(playlists² × tracks), both on the UI thread;
  fine at realistic sizes, a freeze risk only near the caps above.

## Residual compile risks, ranked (only CI settles)

1. The HIGH scope defect is statically certain; everything else is
   first-compile exposure of 2,617 never-compiled lines, densest in
   `MainWindow.xaml.cs` (+469, 10 handlers incl. P101 async picker)
   and `MainActivity.kt` (+283, header/row buttons, two-tap merge
   state). No new imports means no new transitive-dependency risk
   this tranche (unlike T5/T6 foundation exposure).
2. Behavioural: P101 file picker/read, merge arming, and all list
   mutations have pure-logic tests only; platform interaction and
   the overflow clipping points need CI smoke / real widths.

Verdict: **T7 (P101–P120) is NOT compile-ready as stacked** — it needs
the drafted FIX-P104-P108 commit folded into its landing sequence
(after P120), after which it is compile-ready to land after T1–T6 +
their fix commits, conditional on exact-head CI green
(`app-android` + `app-windows` + full suite) on the T6 head first
(wave385 gate). The overflow layout fix should land in/before T7's
tranche rather than ride further; P120 cap guard and Clear/merge
confirmations are named fix-forwards, none blocking the compile gate.
Fix-forward commits name the P-number. Nothing here authorises
landing during the form-2 freeze, and no release/tag.
