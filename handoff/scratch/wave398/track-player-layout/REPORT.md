# Wave398 — Player layout-overflow fix finalised (scratch only)

Date 2026-12-30. Audited the wave396 draft
(`wave396/track1-player-t8/patches/FIX-layout-overflow-flowrow-scrollviewer.patch`,
sha256 `0c91198d…dc8a`) against the full 163-step stacked tree
(wave397 `track-player-t9/work/tree`: P1–P160 + FIX-P50/P58 +
FIX-P104-P108 on `1539150`, apply 163/163 rc0). Repo
`~/workspace/flitzsound-work/FlitzSound` not edited/committed/pushed
(parallel landing had it dirty/moved — left alone); no release/tag;
nothing compiled. **Apply-clean + static audit ≠ compiled ≠ correct.**

## Verdict: draft sound but incomplete — final patch supersedes it

`patches/FIX-layout-overflow-flowrow-scrollviewer-final.patch`
(sha256 `b96f9f81…2782`, +40/−6, 2 files). Land as a named layout
commit **immediately after the full 163-step sequence**, not after
T8, so it is verified once against the final tree.

### Gap found in the wave396 draft (the reason for the revision)

The draft was written at T8 (38 Windows buttons, one panel). At T9
the Windows playlist actions are **47 buttons split across two
panels**: 42 in the action `StackPanel` (`MainWindow.xaml:115–286`,
counted) **plus 5 in the Sort-combo panel** (`:300–329`:
`ReplaceLineSeparators/Tabs/VtFfAndNel/CrAndLf` +
`RemoveOtherControlCharacters`, from P152–P160, each with a long
"…in playlist names" label). The draft wrapped only the first
panel, leaving the second — combo + 5 long buttons, well over
1,000 px — clipping exactly as before. The final patch wraps
**both** panels in identical horizontal `ScrollViewer`s
(`MaxWidth="860"`, horizontal Auto, vertical Disabled/Hidden) and
updates the stale counts in comments (Android 19→27, Windows
38→42+5). No other change to the draft's approach.

## Measured

- Original draft on a throwaway copy of the 163 tree:
  `git apply --check` + apply **rc0** (hunks at offsets +191/+277
  Android, +16 Windows — T9 growth only, anchors intact, as wave397
  predicted by inspection; now an apply result, not inspection).
- Final patch on a second fresh copy of the 163 tree:
  `--check` + apply **rc0**, result byte-identical (`diff -r`,
  excl. scratch `.git`) to the edited tree. XAML well-formed
  (2 `ScrollViewer` open/close), Kotlin brace/paren balance clean,
  button counts unchanged by the patch.
- Counts re-verified on the stacked tree: Android Playlists header
  **27 `TextButton`s** + playlist-count `Text` in a non-scrollable
  `Row(SpaceBetween)`; per-playlist row **16 `TextButton`s**;
  Windows 42 + 5 as above. No other Android `Row` is in this class
  (next densest are transport/queue rows, ≤~6 actions in the
  segments checked); no other Windows panel exceeds ~680 px
  (top open-files panel 4×160 + spacing).

## Why the fix addresses overflow, per platform

- **Android — wrap.** Header `Row` → `FlowRow(spacedBy 8/4.dp)` and
  per-playlist `Row` → `FlowRow(...)`: all 27+count / 16 actions
  wrap onto further lines at phone width instead of clipping
  unreachable. Title `Column` drops `Modifier.weight(1f)`
  (no `RowScope` inside `FlowRow` — keeping it would not compile).
  `Row`/`Alignment` imports stay used elsewhere (15 `Row(` remain).
  FlowRow inside `LazyColumn` `item{}`/`items{}` is fine (intrinsic
  height, no nested scroll). Side effects to accept: header count
  text now wraps as an item among buttons (was `SpaceBetween`
  partner); a long playlist name wraps multi-line and pushes its
  buttons to following lines (no `maxLines`/ellipsis added —
  deliberate minimal change; add ellipsis later if it looks bad).
- **Windows — scroll.** WinUI 3 base controls have no wrapping
  panel and the csproj references only WindowsAppSDK 1.6.250108002
  (no CommunityToolkit `WrapPanel`), so horizontal `ScrollViewer`
  is the no-new-dependency fix: trailing actions scroll into reach,
  scrollbar appears on overflow (`Auto`). Content
  `HorizontalAlignment="Center"` is safe here: with horizontal
  scrolling enabled the panel is measured at full extent width, so
  centring is within the extent (no left-edge unreachable offset);
  when the visible subset fits, it centres as before. Keyboard Tab
  focus should scroll focused buttons into view (WinUI behaviour —
  device-check item, not verified).

## Residual risks (uncompiled — CI/device settles)

1. **Android FlowRow API**: `@OptIn(ExperimentalLayoutApi::class)`
   on `NowPlayingScreen` covers both uses; included for
   compose-bom 2024.12.01 (`app/build.gradle.kts`). If the resolved
   foundation version has FlowRow stable, the opt-in is harmless.
   `Arrangement.spacedBy(4.dp)` as `verticalArrangement` relies on
   the `HorizontalOrVertical` return type — standard, but
   first-compile exposure. No new dependency.
2. **Windows narrow windows still clip elsewhere** (pre-existing,
   not this defect): outer centred `StackPanel` in `Grid Padding=32`
   inside `NavigationView LeftCompact`; fixed-width children
   (`LibraryList`/`SeekSlider` 560, top panel ~676) set a floor —
   below roughly 740 px content width the column clips regardless
   of the ScrollViewers, and `MaxWidth=860` caps the scroll
   viewport on wide windows (by design, matches centred column).
   Follow-up if small-window support matters: stretch-width column
   + fluid list/slider widths. No window min-size is set in code.
3. **Discoverability/UX**: 47 actions behind horizontal scroll
   (Windows) and ~4 wrapped lines (Android header) is reachable
   but poor; the real fix is grouping the normalisation actions
   into a menu/sub-view. This patch is the minimal unblock so
   nothing is unreachable; it does not make the layout good.
   Same for the one-tap lossy actions (wave396/397 LOW) — untouched.
4. First-compile exposure of the whole 163-patch queue stands;
   this patch adds only the FlowRow/ScrollViewer surface above.

Scratch trees deleted after verification; only this report and the
final patch remain in `wave398/track-player-layout/`.
