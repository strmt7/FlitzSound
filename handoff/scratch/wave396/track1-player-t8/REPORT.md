# Wave396 Track1 — Player tranche T8 audit (P121–P143) + layout-overflow fix draft (scratch only)

Date 2026-12-30. T8 per wave394 track3-landing-order step 15 =
**P121–P143** (23 patches, +3,038/−2; canonical paths/hashes from
wave378 `track-b/results.json`, queue in wave332–355 track dirs).
Base: fresh `git archive bf338c3 apps` in `work/tree/`. Repo
untouched (HEAD still `bf338c38aefca9b8b9933b7b19dc59c39e9dcead`
before and after; only pre-existing untracked calib3 artefacts +
`inherit-form2-3c5ddee`); gate watcher left alone, load kept light
(MemAvailable ~266–273 MB), no builds/encodes. **Nothing landed,
nothing compiled, no held-out read. Apply-clean + static audit ≠
compiled ≠ correct.**

## Measured

- **146/146 steps `git apply --check` + apply rc0 in order**: P1–P60,
  wave393 FIX-P50/FIX-P58 at their T4 position (after P60), P61–P120
  (T5–T7), wave395 FIX-P104-P108 at its T7 position (after P120),
  then P121–P143 (T8). Per-step log `work/apply.json` (script kept:
  `work/apply_sequence.py`); **all 143 queue patch SHA-256s match
  wave378 canonical** — stale-base concern remains retired through
  P143, and FIX-P104-P108 does not break any T8 anchor.
- T8 shape: playlist-name normalisation series, **no new files**, no
  manifest/gradle/csproj changes, **no new imports/usings at all**.
  Adds per file: Windows `PlaylistCodecTests.cs` +702,
  `PlaylistCodec.cs` +541, `MainWindow.xaml.cs` +330,
  `MainWindow.xaml` +44 (11 buttons × 4 lines); Android
  `LibraryLogicTest.kt` +555, `Library.kt` +469, `MainActivity.kt`
  +328, `UsbOutputLogicTest.kt` +43, `UsbOutput.kt` +26/−2 (the only
  deletions in the tranche). Every patch carries exactly one test
  case (P121 carries two `@Test`s; 11 Android `@Test` total in
  P123–P143 odd, 11 Windows tests registered in
  `PlaylistCodecTests.Register`; 6–7 assertions Android, 13–17
  `Check.` Windows per patch).
- Content: P121 Android USB bit-perfect label guard (below); P122
  Windows merge-same-name (completes P120 Android — T7/T8 boundary
  verified as wave394 asked); then Android/Windows pairs trim
  P123/P124, collapse spaces P125/P126, lowercase P127/P128, replace
  underscores P129/P130, hyphens P131/P132, dots P133/P134, curly
  apostrophes P135/P136, curly double quotes P137/P138, typographic
  dashes P139/P140, non-breaking spaces P141/P142, and P143 Android
  replace-other-Unicode-spaces with **no Windows counterpart in T8**
  (presumably P144 in T9 — same boundary pattern as P120/P122,
  verify at T9).
- Stacked tree static checks: no duplicate imports/usings in any
  `.kt`/`.cs`, crude brace balance clean everywhere, all XML/XAML
  well-formed, 76 XAML `x:Name`s no duplicates, all 57 `Click=`
  handlers resolve to a `.cs` definition, no TODO/FIXME. All 11 new
  Windows buttons start `Visibility="Collapsed"` and follow
  `NewPlaylistButton.Visibility` (Playlists view only) — checked
  each assignment exists in `MainWindow.xaml.cs` ~822–843. No new
  SDK-guard/MediaStore surface. Unlike T7, **no wrong-scope button
  insertions found**: all 11 new Android buttons are in the header
  `Row` where only list-level state is referenced (no `playlist`
  reference), verified by reading the stacked header block.
- Logic layer read: transforms are non-mutating, count-changed
  paired, no-op results are not saved on either platform, order/
  tracks untouched, duplicate-name creation is documented in-code
  (merge same-name is the explicit recombine step). Trim/collapse
  guard blank results (all-whitespace names left as-is). P122
  selection remaps by reference, falling back to the merged survivor
  by exact name; Windows codec has no track cap, so the T7 P120
  `MAX_TRACKS` bypass has no Windows analogue (the Android P120 LOW
  from wave395 still stands). P121 is a genuine honesty improvement:
  `isClaimableTrackFormat` (claimable encoding + mono/stereo mask +
  positive rate) now gates `selectExactBitPerfect`,
  `sinkChainIsDirect`, and downgrades a caller-asserted
  `BIT_PERFECT_PREFERRED` status to `NO_EXACT_MATCH` when the track
  is null/unknown — fail-closed in the right direction, with tests
  for unknown mask (0, 0x3c), zero/negative rate, and null track.

## Defects in T8

- **MEDIUM (usability, cumulative) — overflow now severe; fix
  drafted below.** Android Playlists header `Row` (non-scrollable,
  `SpaceBetween`) now holds **19 buttons** (T7's 8 post-fix + 11 new
  normalisation buttons) plus the playlist-count text; per-playlist
  row holds **16 `TextButton`s** (unchanged in T8). Windows action
  panel is one non-wrapping centred horizontal `StackPanel` with
  **38 buttons** (27 at T7 + 11; visibility subsets aside). Trailing
  actions clip unreachable at phone/normal window widths on both
  platforms; no compiler catches this.
- **LOW (blank names) — replace-* transforms lack the blank guard
  trim/collapse have.** A playlist named `_`, `-`, `.`, `...`, or
  only NBSP/other Unicode spaces becomes all-spaces (`"_"` → `" "`)
  on both platforms (P129–P143 pairs), creating a blank,
  indistinguishable name that rename would have rejected, and which
  then exact-matches any other blanked name in merge same-name.
  Leading/trailing spaces are likewise created (`"_mix_"` →
  `" mix "`), documented as deliberate (P123 can trim), but the
  all-blank result is not guarded or mentioned. Fix-forward: skip a
  playlist whose transformed name is blank, mirroring trim/collapse.
- **LOW (irreversible, no confirmation) — all 11 normalisation
  actions are one-tap and lossy** (lowercase destroys casing,
  replace-* destroys punctuation) with no confirmation, undo, or
  status warning that duplicates were created, sitting in the
  overflowing rows above where misclicks are likeliest.
  Pattern-consistent with earlier tranches, but T8 multiplies the
  count. At minimum the status line could report duplicates created.
- **LOW (cross-platform parity) — collapse-spaces differs:**
  Android `Regex("\\s+")` is ASCII-whitespace only, Windows
  `Split((char[]?)null, RemoveEmptyEntries)` splits on all Unicode
  whitespace (NBSP, U+2000–U+200A, …), so the same name collapses
  differently per platform until P141/P143 are also run on Android.
  Cosmetic, but it undercuts the exact-name-matching purpose.
  Lowercase (`lowercase()` vs `ToLowerInvariant()`) may likewise
  differ on exotic code points; cosmetic.
- INFO — char sets for curly apostrophes (U+2018/U+2019), curly
  double quotes (U+201C/U+201D), typographic dashes (U+2013/U+2014)
  and NBSP (U+00A0) are identical across platforms; P143's other-
  spaces set (U+1680, U+2000–U+200A, U+202F, U+205F, U+3000) is
  Android-only until its Windows pair lands.
- INFO — each transform is O(playlists × name length) on the UI
  thread; fine at realistic sizes.

## Layout overflow fix (drafted, scratch only)

`patches/FIX-layout-overflow-flowrow-scrollviewer.patch`
(sha256 `0c91198d…dc8a`, +31/−7 lines over 2 files):

- Android: header `Row` → `FlowRow` and per-playlist `Row` →
  `FlowRow` (`Arrangement.spacedBy(8.dp)`/`spacedBy(4.dp)`; title
  `Column` drops `Modifier.weight(1f)` — no `RowScope` inside
  `FlowRow`), plus `FlowRow`/`ExperimentalLayoutApi` imports and
  `@OptIn(ExperimentalLayoutApi::class)` on `NowPlayingScreen`
  (FlowRow is experimental under compose-bom 2024.12.01, checked in
  `apps/android/app/build.gradle.kts`). Actions wrap to further
  lines instead of clipping.
- Windows: the 38-button action `StackPanel` is wrapped in a
  horizontal `ScrollViewer` (`MaxWidth="860"`,
  `HorizontalScrollBarVisibility="Auto"`, vertical disabled) so
  trailing actions scroll into reach. WinUI 3 has no built-in
  wrapping panel in the base controls used here, hence scroll over
  wrap on Windows; `MaxWidth` bounds it inside the centred column,
  so at windows narrower than ~924 px it can still clip — a
  stretch-width outer column is the follow-up if that matters.
- Verified: `git apply --check` + apply rc0 on a copy of the stacked
  P143 tree, resulting tree byte-identical to the edited draft,
  XAML still well-formed. **Uncompiled** — FlowRow opt-in/API shape
  and ScrollViewer behaviour are CI/device questions.
- Landing position: named layout commit after T8; ideally after the
  full P1–P160 queue (or re-anchor any T9 patches touching these
  rows/panel — the patch touches only the row/panel opening lines,
  imports and the `@OptIn`, so button-anchored T9 patches should
  mostly still apply, but that is unverified until T9).

## Residual compile risks, ranked (only CI settles)

1. No statically-certain compile defect found this tranche (contrast
   T7's HIGH). Remaining risk is first-compile exposure of 3,038
   never-compiled lines, densest in `PlaylistCodec.cs` (+541) and
   `Library.kt` (+469); no new imports means no new transitive-
   dependency risk. The drafted overflow patch adds its own
   first-compile exposure (FlowRow experimental API).
2. Behavioural: P121 label downgrade, all 11 normalisation actions
   and the overflow fix need CI smoke / real widths; pure-logic
   tests only.

Verdict: **T8 (P121–P143) is compile-ready to land after T1–T7 +
FIX-P50/P58 + FIX-P104-P108**, conditional on exact-head CI green
(`app-android` + `app-windows` + full suite) on the T7 head first
(wave385 gate). The drafted overflow fix should land as a named
layout commit in/after T8's tranche rather than ride further —
header/panel clipping is now the worst usability defect in the
queue; blank-name guard and duplicate-creation status are named
fix-forwards, none blocking the compile gate. Fix-forward commits
name the P-number. Nothing here authorises landing during the
form-2 freeze, and no release/tag.
