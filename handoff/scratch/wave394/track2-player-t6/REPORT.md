# Wave394 Track2 — Player tranche T6 audit (P81–P100) (scratch only)

Date 2026-12-30. T6 per wave385 tranche plan = **P81–P100** (20 patches,
+3,234/−0, pure insertions, largest tranche; canonical paths/hashes from
wave378 `track-b/results.json`). Base: fresh `git archive bf338c3 apps`
in `work/tree/`. Repo untouched (HEAD still
`bf338c38aefca9b8b9933b7b19dc59c39e9dcead`, only pre-existing untracked
`inherit-form2-3c5ddee`); form-2 `state.json` stages empty before/during/
after, watcher untouched, calib never started. **Nothing landed, nothing
compiled (MemAvailable ~334 MB at audit start), no held-out read.
Apply-clean + static audit ≠ compiled ≠ correct.**

## Measured

- **102/102 steps `git apply --check` + apply rc0 in order**: P1–P60, then
  wave393's two drafted fix patches (FIX-P50 duplicate import, FIX-P58
  ALBUM_ARTIST API-30 guard with name-based lookups) at their intended T4
  position, then P61–P80 (T5), then P81–P100 (T6). So T6 applies cleanly
  on the fixed stack, not only on the unfixed queue. Per-step log with
  base head, timestamps and patch SHA-256s in `work/apply.json` (script
  kept: `work/apply_sequence.py`); **all 100 queue patch SHA-256s match
  wave378 canonical** — stale-base concern remains retired through P100.
- T6 shape: playlist-management feature pairs, **no new files**, no
  manifest/gradle/csproj changes (no new sourceSet/Compile wiring owed,
  no new cross-queue gradle contention from T6). Touched files only:
  Windows `MainWindow.xaml.cs` +903, `PlaylistCodecTests.cs` +546,
  `PlaylistCodec.cs` +446, `MainWindow.xaml` +40 (10 buttons × 4 lines);
  Android `MainActivity.kt` +518, `LibraryLogicTest.kt` +419,
  `Library.kt` +362. Every patch carries exactly one test case
  (20 total, 4–18 assertions each by `assert`/`Check.` count).
- Feature pairs: add-to-chosen-playlist P81 (Windows; pairs P80 Android
  from T5), rename P82/P83, move playlist P84/P85, move track P86/P87,
  duplicate P88/P89, prune missing P90/P91, sort P92/P93, reverse
  P94/P95, share/copy listing P96/P97, M3U export P98/P99, M3U import
  P100 (Android-only in T6; Windows counterpart, if any, is T7+).
- Stacked tree static checks clean: **no duplicate imports/usings in any
  `.kt`/`.cs`** (31 source files; P50 fix still effective), brace balance
  clean everywhere, all 11 XML/XAML/manifest files well-formed, 55 XAML
  `x:Name`s no duplicates, all 36 `Click=` handlers resolve to a `.cs`
  definition, no TODO/FIXME in `apps/`. Duplicate definition names found
  (`label`/`field`/`publish`/`PreviousActionFor`/`Compute`) are
  pre-existing overloads, none introduced by T6.
- New imports in T6: only P86 `heightIn` + `itemsIndexed`
  (Compose foundation layout/lazy — same transitive-foundation exposure
  as T5's P76, first compile settles it). P82/P86 deliberately use
  fully-qualified `androidx.compose.material3.AlertDialog`/
  `OutlinedTextField` to avoid duplicating the T5 imports — correct on
  the stack. Windows adds no usings: P97 fully-qualifies
  `Windows.ApplicationModel.DataTransfer` (already imported anyway),
  P99 `FileSavePicker` is correctly `InitializeWithWindow`-initialised
  like the four existing pickers, P91 `StorageFile.GetFileFromPathAsync`
  mirrors the playback probe. Android P96/P98 `Intent.ACTION_SEND`,
  P100 `OpenDocument` launcher + 4 MiB capped UTF-8 read on
  `Dispatchers.IO` — all symbols already imported pre-T6. No new
  SDK-guard surface: no `SDK_INT`/`Build.VERSION`/MediaStore/Media3
  additions in T6 added lines.
- Logic layer is uniformly fail-closed and non-mutating, verified by
  reading all 20 logic additions: bad index/blank name → null, duplicate
  rename/add → honest no-op, move targets computed in Long/long
  (hostile-delta overflow-safe), sort/share/export refuse rather than
  drop unresolvable tracks, M3U export neutralises line breaks in
  names/metadata and rejects blank/line-breaking ids/paths, M3U import
  rejects ambiguous second `#PLAYLIST:`, over-cap (>100,000 tracks) and
  any unresolvable entry. Every Windows mutation calls `SavePlaylists()`
  + refresh; every Android mutation goes through `updatePlaylists()`
  (persisting). Windows dialog handlers snapshot and recheck by
  reference/name after each `await`, so a playlist changed meanwhile is
  never silently mutated instead. Android row actions fail closed on
  identical playlists (rows carry no index) — consistent, if limiting.

## Defects / observations in T6

- **MEDIUM (usability, cumulative, not compile-blocking) — playlist
  action-row overflow on both platforms.** T6 adds one button per patch
  to rows that never wrap or scroll. Android: the playlist row in
  `MainActivity.kt` now holds 12 `TextButton`s (Export .m3u, Share,
  Sort, Prune, Duplicate, Order, Up, Down, Rename, Tracks/Hide, Delete,
  Reverse) in a non-scrollable `Row` beside the weighted name column —
  at phone width the buttons' intrinsic widths far exceed the screen,
  so trailing actions clip and are unreachable (the name column is
  squeezed first). Windows: the playlist buttons (Rename, New, Move,
  Reorder, Duplicate, Prune, Sort, Reverse, Copy, Export, Delete) sit in
  one horizontal `StackPanel` with no wrap/scroll in `MainWindow.xaml`;
  a centred panel wider than the window clips at both edges. Neither
  platform compile will catch this. Fix-forward before release (ideally
  in the T6 landing as a named layout commit, else T10): overflow menu,
  `FlowRow`/wrapping panel, or horizontal scroll (P76 already proved
  `horizontalScroll` on Android). This is the one T6 item that should
  not silently ride to a store build.
- **LOW (data-loss asymmetry) — Android prune (P90) has no confirmation
  and prunes against the currently loaded library only.** One tap on
  "Prune" with a partial/different-folder library loaded irreversibly
  removes every track not in that library (logic fails closed only on
  an empty library). Windows P91 probes each path and confirms the
  count in a dialog before removing. Mirror the confirmation (count +
  "cannot be undone") on Android; until then the button is the most
  destructive control in the row above.
- **LOW (consistency) — P100 import bypasses the MAX_PLAYLISTS cap.**
  P88 guards duplicate at 10,000 because one past the cap makes the
  whole persisted set undecodable on next launch (`decodePlaylists`
  returns null); P100's `updatePlaylists(playlists + imported)` (like
  the pre-existing "New from library" path) appends unguarded. Reaching
  10,000 playlists is unrealistic manually, but the guard P88's own
  comment argues for should cover every append path. Also P100 appends
  to the `playlists` value captured when the picker callback was
  composed, after an async IO read — edits made while importing would
  be overwritten; re-read current state at append time.
- INFO — Android share/export logic (P96/P98) uses `associateBy` without
  the duplicate-id rejection P92 and the Windows mirrors (P93/P97/P99)
  have; duplicate library ids would silently last-win in the listing.
  Cosmetic unless duplicate ids actually occur.
- INFO — P98 Android "Export .m3u" shares M3U as `audio/x-mpegurl`
  text via chooser (no file written, no `EXTRA_STREAM`); receivers that
  expect a stream may drop it. Windows P99 writes a real file. Parity/
  expectation question for landing, not a blocker.
- INFO — P81 `AddToPlaylistButton` is the only T6 Windows button with
  no Visibility gating (always shown; handler fails closed outside
  library views by design, per its comment). Intentional, noted so it
  is not mistaken for a wiring omission: the other nine follow
  `NewPlaylistButton.Visibility` (Playlists view only).

## Residual compile risks, ranked (only CI settles)

1. First compile of 3,234 never-compiled lines — the largest tranche.
   Densest surfaces: Windows dialog handlers in `MainWindow.xaml.cs`
   (+903 across 10 handlers, `ContentDialog`/`ListView` construction,
   tuple returns `(List<Playlist>, bool)?` destructuring via
   `outcome.Value`), Android Compose dialogs/rows (+518, P82 rename
   dialog, P86 reorder `LazyColumn` + `itemsIndexed`, P100 activity-
   result launcher). Statically wired; compilers are the first check.
2. Transitive `androidx.compose.foundation` for P86's
   `heightIn`/`itemsIndexed` (no explicit foundation dependency;
   normally supplied via material3/ui — same exposure as T5 P76).
3. Behavioural: prune probing (P91), clipboard (P97), save picker
   (P99), share intents (P96/P98) and document import (P100) have unit
   tests for the pure logic only; the platform interactions are
   device/CI-smoke only. The layout overflow above needs a real
   window/phone width to confirm the exact clipping point.

Verdict: **T6 (P81–P100) is compile-ready to land after T1–T5 + the T4
fix commit**, conditional on (a) exact-head CI green on `app-android` +
`app-windows` + full suite on the T5 head before T6 starts (wave385
gate), and (b) the wave385 split option staying open: if T5's first
compile produces many fixes, split T6 into P81–P90 / P91–P100 rather
than landing 3,234 lines at once. The playlist-row overflow fix and
the Android prune confirmation should land as named fix-forward
commits in/before T6's tranche, not deferred past a release build;
neither blocks the compile gate. Fix-forward commits name the
P-number. Nothing here authorises landing during the form-2 freeze,
and no release/tag.
