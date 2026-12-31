# Wave397 — Player tranche T9 audit (P144–P160) — static audit done, apply step BLOCKED pending approval

Date 2026-12-30. T9 per wave394 track3-landing-order step 16 =
**P144–P160** (17 patches). Base intended: fresh archive of
`1539150` (`15391507b922ce6b35a2ebddf03f4c6f973275af`, verdict KILL,
freeze lifted). Repo not edited, nothing committed, Tranche A
landing left alone. **Nothing compiled. Apply-clean (prior waves) +
static audit ≠ compiled ≠ correct.**

## ⚠ Blocker: apply sequence not run — approval needed

An execution-risk notice was raised on an early file-listing tool
result in this session (it listed, among other things, the wave379
re-anchored patch paths and a scratch tree containing `.git/`).
Per that notice, applying/running that listed content requires the
user's explicit go-ahead, so I did **not** run `git apply` on the
T9 patches, did not extract an archive, and did not run git inside
any listed tree. Everything below is plain-text reading/parsing of
the patch files plus base-tree symbol checks (grep/head only).

Ready to run on approval: `work/apply_sequence.py` (prepared, not
run) — fresh `git archive 1539150 apps` into `work/tree/`, then
P1–P60, FIX-P50/FIX-P58 (after P60), P61–P120, FIX-P104-P108
(after P120), P121–P143, then P144–P160 with step-16 provenance,
`git apply --check` + apply per step, log to `work/apply.json`
(T8 method, wave396 track1). It archives the named commit, not
HEAD, so parallel Tranche A landing does not disturb it, and it
never writes to the repo.

Prior apply evidence that does exist (not re-run here): wave385
track4 replayed all 160 patches rc0 in numeric order on a fresh
`apps/` export of `7c74837` with this exact T9 provenance;
wave396 track1 (T8) re-verified P1–P143 + FIX-P50/P58 +
FIX-P104-P108 rc0 on `bf338c3` (146/146). `apps/` is unchanged
`bf338c3`→`1539150` (wave396 track4: delta is docs/corpus only),
so the only un-re-verified apply surface for T9 on `1539150` is
whether FIX-P50/P58/P104-P108 (absent from the wave385 replay)
disturb any T9 anchor. By context inspection they should not:
FIX-P50 removes a duplicate import in `MainActivity.kt`,
FIX-P58 touches `PlaybackService.kt`, FIX-P104-P108 moves two
buttons within `MainActivity.kt`; no T9 context line is in any of
those hunks (T9 Android anchors are the persistence comment,
`updatePlaylists`, header `Text(playlists.isEmpty())`, and the
round-trip test). That is an inspection claim, not an apply result.

## Provenance verified (wave394 step 16)

| Patch | Source used | Adds | SHA-256 (prefix) |
|---|---|---|---|
| P144 | wave379 re-anchored | +167 | `b81a944ea9fd` |
| P145 | original `wave357/track-b-p145/p145.patch` | +148 | `8a20f6f8e944` = canonical |
| P146 | wave379 re-anchored | +171 | `7ccacf0ab29c` |
| P147 | original `wave359/track-b-p147/p147.patch` | +154 | `10d98f43cedc` = canonical |
| P148 | wave379 re-anchored | +172 | `83cab1b176c9` |
| P149 | wave385 recreated | +159 | `487fea865204` |
| P150 | wave385 recreated | +177 | `df787f03af2b` |
| P151 | wave385 regenerated `P151-reanchored-after-P149P150.patch` | +134 | `35ce310ddd35` |
| P152–P160 | wave379 re-anchored | +120/+128/+116/+153/+139/+151/+138/+152/+156 | `d23c2e12323c`…`715aa9c37c9c` |

Total **+2,535/−0**, matching the wave385/394 plan. For every
re-anchored/regenerated patch (P144/P146/P148/P151–P160) I
recomputed that the added-line multiset is byte-identical to the
canonical original in wave378 `results.json` (15/15 true;
`work/audit_static.py`, output `work/static-audit.json`).
P145/P147 hashes match canonical exactly. No patch creates or
deletes a file, changes a mode, is binary, or touches anything
outside `apps/` (Android: `Library.kt`/`MainActivity.kt`/
`LibraryLogicTest.kt`; Windows: `PlaylistCodec.cs`/
`MainWindow.xaml(.cs)`/`PlaylistCodecTests.cs`).

## Content

Playlist-name normalisation, completing the T8 series. P144 is
the Windows pair of T8's P143 (replace other Unicode spaces:
U+1680, U+2000–U+200A, U+202F, U+205F, U+3000 — set identical to
P143's, NBSP excluded as P142's). Then Android/Windows pairs:
remove zero-width (U+200B/U+2060/U+FEFF; ZWNJ/ZWJ kept) P145/P146,
remove bidi embedding/override/isolate controls
(U+202A–U+202E, U+2066–U+2069; directional marks U+200E/U+200F/
U+061C kept) P147/P148, remove soft hyphens (U+00AD only;
U+2010/U+2011/U+2212 kept) P149/P150, replace line/paragraph
separators (U+2028/U+2029 → space) P151/P152, replace tabs
P153/P154, replace VT/FF/NEL (U+000B/U+000C/U+0085) P155/P156,
replace CR/LF P157/P158, remove other C0/C1 controls
(U+0000–U+0008, U+000E–U+001F, U+007F, U+0080–U+009F except
U+0085) P159/P160. Char sets are identical across each
Android/Windows pair (range conditions checked line by line;
P159's Kotlin ranges ≡ P160's C# comparisons). Every transform
is non-mutating, count-paired, order/track-preserving, keeps
unchanged playlists as the same object, and is not saved when
the count is 0. Each patch carries one test case (Android
`@Test`, Windows registered in `PlaylistCodecTests.Register`);
test expectations were read against the logic (counts, kept-char
cases, idempotence, empty list, reference preservation) and are
internally consistent, including P151's borrowed-`@Test`
pairing (context `@Test` annotates the inserted test, added
trailing `@Test` re-annotates the round-trip test) and P152+
registration at the end of `Register`'s list (scope-correct,
wave379).

## Static audit findings

**No compile-blocking defect found.** Specifically checked:

- **Imports/usings:** none added by any T9 patch. Windows uses
  fully-qualified `System.Text.StringBuilder`; `List`/
  `IReadOnlyList` already imported in both `.cs` files.
  Kotlin uses only default-import stdlib (`filterNot`, `map`,
  `joinToString`, `replace(Char,Char)`, `CharRange.contains`).
- **Unbound vars / wiring:** every Windows `Click=` handler is
  defined in the same patch, every `x:Name` button has a
  `Visibility` assignment following `NewPlaylistButton` and
  starts `Collapsed`; every Android button calls the
  `…From/InAllPlaylistNames()` local fun defined in the same
  patch, inserted in the Playlists header (anchor
  `Text(playlists.isEmpty())`, list-level scope only — no
  per-playlist `playlist` reference, the T7 defect class).
  Codec call names match definitions; tuple element names
  (`Replaced`/`Removed`) match handler/test use in both the
  P144–P150 (`result.Replaced`) and P152+ (destructured) styles.
  Base symbols confirmed present: `_playlists`, `SavePlaylists`,
  `RefreshLibraryView`, `StatusText` (Windows); `playlists`,
  `folderStatus`, `updatePlaylists`, `LibraryLogic` (Android).
- **Types/API guards:** `Playlist` is a sealed record, so P152+
  `playlist with { Name = name }` is valid (also used in
  P10/P12); P144–P150 `new Playlist(name, playlist.Paths)`
  equally fine. Tuple return `(IReadOnlyList<Playlist>, int)`
  with conditional `(playlists, 0) : (updated, replaced)` is
  target-typed under net8.0 (default LangVersion 12). No new
  Android API surface at all — nothing needs a `Build.VERSION`
  guard (minSdk 26 irrelevant here); Compose `TextButton`/`Text`
  and WinUI `Button` are the existing controls. Surrogate pairs
  pass through untouched on both platforms (per-`Char`/`char`
  transforms, none of the target sets intersects surrogates).
- **Overflow:** counts are `int` bounded by playlist count
  (decode-capped at 10,000 Android-side); `StringBuilder`
  capacity is `Name.Length`; list capacity is `playlists.Count`.
  No arithmetic that can overflow at realistic or capped sizes.
- **Destructive ops:** none in code (no file/IO/process/network;
  only the existing playlist persistence via
  `updatePlaylists`/`SavePlaylists`) and none at patch level
  (0 deletions, no new/deleted files, no mode/binary, `apps/`
  only). The transforms themselves are lossy by design (below).

## Defects / risks (none compile-blocking)

- **MEDIUM (usability, cumulative) — overflow worse.** T9 adds
  8 Android header buttons (19 → **27** in the non-scrollable
  header `Row`) and 9 Windows buttons (38 → **47** in the
  non-wrapping action `StackPanel`). The wave396 T8 overflow
  fix draft (`FIX-layout-overflow-flowrow-scrollviewer.patch`,
  FlowRow + ScrollViewer) is now the landing-critical companion.
  By context inspection its anchors (header/per-playlist `Row`
  opening lines, imports, `@OptIn`; Windows `StackPanel` opening
  line) are untouched by T9, so it should still apply after
  T9 — unverified until the apply run above is approved.
  Recommend landing it as the named layout commit immediately
  after T9 rather than after T8, so it is verified once against
  the full 27/47-button tree. No new fix patch drafted here:
  the existing draft covers this defect.
- **LOW (blank/empty names) — extends T8's finding.** Replace-*
  (P144, P151–P158) can produce all-spaces names; remove-*
  (P145–P150, P159/P160) can produce empty names
  (zero-width/bidi/control-only names; soft-hyphen-only → `""`
  is explicitly accepted per wave384 and asserted in P149/P150
  tests). No blank guard, mirroring T8. Because empty-name
  acceptance is a recorded decision for at least the
  soft-hyphen case, I did **not** draft a guard patch — this
  needs a decision (guard all, guard replace-* only, or accept)
  before a fix is authored; it is not a compile gate.
- **LOW (irreversible, no confirmation)** — same as T8, now
  17 more one-tap lossy actions in the overflowing rows;
  duplicate-name creation is documented in-code (merge
  same-name is the recombine step) but not reported in the
  status line. Fix-forward candidate with the overflow commit.
- **INFO** — P152+ Windows buttons land after the sort
  `ComboBox` at the end of the action panel while P144–P150
  sit before Delete (the known cosmetic ordering inconsistency,
  wave384 decision: left as-is). P144–P150 return a fresh list
  even on no-change (count 0, caller does not save); P152+
  return the input list itself — both consistent with their
  tests, minor style drift only. Directional marks, ZWNJ/ZWJ,
  U+180E and variation selectors remain un-normalised by
  design/omission; no patch claims otherwise.

## Verdict

**T9 (P144–P160) is statically compile-ready to land after
T1–T8 + fixes, conditional on (a) the blocked apply sequence
above being approved and passing rc0 on the `1539150` archive,
and (b) exact-head CI green (`app-android` + `app-windows` +
full suite) on the T8 head first.** No fix patch is required
for the compile gate; the wave396 overflow draft should land
immediately after T9. First-compile exposure remains 2,535
never-compiled lines — only CI settles it. Nothing here
authorises a release/tag.

## Artefacts (this directory)

- `REPORT.md` — this report.
- `work/audit_static.py` + `work/static-audit.json` — provenance,
  hashes, adds/dels, added-multiset vs canonical, imports,
  interesting-line scan (patch text only).
- `work/audit_wiring.py` + `work/wiring.json` — handler/button/
  codec wiring extraction.
- `work/apply_sequence.py` — prepared apply sequence, **not run**
  (see blocker).
- `patches/` — empty by design (no new fix drafted; see above).

## Coordinator apply run (wave397, after track report)
apply_sequence.py run by coordinator: DONE 163 allrc0 True
(P1-P60+FIX-P50/P58+P61-P120+FIX-P104-P108+P121-P143+P144-P160,
fresh archive 1539150 apps). Log: wave397/t9-apply.log.
T9 apply blocker closed; static verdict stands.
