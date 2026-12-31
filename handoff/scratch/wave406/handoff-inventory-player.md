# FlitzSound player patch queue — handoff inventory (local-only remainder)

Date: 2026-12-31. Repo `~/workspace/flitzsound-work/FlitzSound` verified at head
`11459e9425e82c02cd04b2ef7943e15cdb527317` (`11459e9`) before writing; repo not modified
by this inventory (only pre-existing untracked `inherit-form2-3c5ddee`). Player tranches
T1–T5 (P1–P80) are landed. Canonical patch list:
`~/workspace/flitzsound-work/wave402/track-player-rehearsal/work/apply.json`
(base `ff7b97ff999139923f57a229197f660df2b0d933`, 163 applied steps rc0 + P53 skipped, 0 bad).
All paths below are relative to `~/workspace/flitzsound-work/`. SHA-256/bytes/+/- were
recomputed from disk for this inventory; every file listed was verified to exist
(82/82 in main table, 3/3 other-fix rows).

**Remaining bundle = 82 steps**: P81–P160 (80 patches) + `FIX-P104-P108` + `LAYOUT-FINAL`,
in exactly the table order (canonical `apply.json` order). Patches are plain diffs with no
embedded commit message, so the Subject column is a derived/proposed subject (from each
patch's added test registration / logic function name; platform from files touched) — keep
the P-number in the landed subject for fix-forward traceability. Apply with `git apply`
(not `git am`); verify SHA-256 and run `git apply --check` before each step.

| Tranche | Steps | Bytes | +/- |
|---|---:|---:|---:|
| T6 (P81–P100) | 20 | 167,431 | +3,234/-0 |
| T7 (P101–P120) | 20 | 138,409 | +2,617/-0 |
| FIX-P104-P108 (after P120) | 1 | 2,103 | +10/-10 |
| T8 (P121–P143) | 23 | 166,255 | +3,038/-2 |
| T9 (P144–P160) | 17 | 145,684 | +2,535/-0 |
| LAYOUT-FINAL (after P160) | 1 | 7,643 | +40/-6 |
| **Total remaining** | **82** | **627,525** | **+11,474/-18** |

## Apply order (do not reorder)

1. **T6: P81 → P100** in numeric order.
2. **T7: P101 → P120**, then **`FIX-P104-P108` immediately after P120** (its canonical
   position — not right after P108; T8 anchors were rehearsed with it in this position).
3. **T8: P121 → P143** in numeric order (note P121 is the Android USB patch between
   P120 Android merge-same-name and its Windows counterpart P122).
4. **T9: P144 → P160** in numeric order, using the exact files in the table — several are
   wave379 re-anchored / wave385 recreated copies (P144/P146/P148/P151–P160), not the
   original wave356–377 files. Do not substitute originals.
5. **`LAYOUT-FINAL` last, after P160** (wave398 final, verified against the full stacked
   tree; not after T8).

Already-landed / superseded fixes must **not** be re-applied: FIX-P50 and FIX-P58 landed
in T4 (see Other fix patches), and the wave396 layout draft is superseded by LAYOUT-FINAL.
P53 is not in the remainder (skipped in rehearsal; duplicates the landed insets commit
`ff7b97f`). Gate each tranche on exact-head CI success before stacking the next; queued /
in-progress / cancelled / superseded ≠ green. No release/tag without Greg's explicit go.

**Caveat — anchors vs current head not re-verified here.** The wave402 rehearsal proved
the full sequence apply-clean (check+apply rc0 at every step) on the `ff7b97f` base.
Current head `11459e9` additionally contains T1–T5 as landed plus fix-forwards not in
that rehearsal (T2 P11 fix `283cf3a`, T4 fix-forward `d2353b6`, T5 fix-forward `a9cbb17`,
the last moving a playback-speed button in Android `MainActivity.kt`) and interleaved
non-player commits. This inventory verified existence/hashes only and did not apply
anything to the repo, so P81+ context anchors against `11459e9` still need a sequential
`git apply --check` rehearsal on the actual landing head before bundling/landing.
Apply-clean ≠ compiled ≠ correct: P81–P160 remain first-compile exposure until CI runs them.

## Known defects carried in this queue

- **HIGH (compile-blocking) — P104/P108 Android button scope** (wave395 T7 audit): the
  Dedupe (P104) and Rotate (P108) `TextButton`s land in the Playlists header `Row`, where
  `playlist` is unbound (it exists only inside `items(playlists) { playlist -> ... }`), so
  T7 as stacked cannot compile (`unresolved reference: playlist`, twice) despite applying
  cleanly. `FIX-P104-P108` (step 41, after P120) moves both buttons into the per-playlist
  row after Merge; land it as a named fix-forward commit — do not edit the P104/P108
  commits. T7 must not be CI-gated as green/complete without this fix in the sequence.
- **Layout overflow (MEDIUM usability, cumulative; no compiler catches it)** (wave394 T6,
  wave395 T7, wave396 T8, wave397 T9, wave398 final): playlist action rows never wrap or
  scroll, so trailing actions clip unreachable at phone/normal window widths. By P160:
  Android Playlists header 27 `TextButton`s + count text in a non-scrollable
  `Row(SpaceBetween)`, per-playlist row 16 `TextButton`s; Windows 47 buttons across two
  panels (42 + 5 in the Sort-combo panel). `LAYOUT-FINAL` (step 82, last) is the fix:
  Android header/per-playlist `Row` → `FlowRow`, both Windows panels wrapped in horizontal
  `ScrollViewer`s (`MaxWidth=860`). It makes everything reachable, not well-organised
  (grouping into a menu remains a follow-up); residual risks: FlowRow experimental-API
  opt-in on first compile, Windows narrow-window clipping elsewhere (~<740 px content),
  Tab-focus scrolling unverified on device.
- **P100 (Android M3U import) — LOW, two parts** (wave394 T6 audit): (a) it bypasses the
  `MAX_PLAYLISTS` (10,000) cap that P88 duplicate guards — `updatePlaylists(playlists +
  imported)` appends unguarded, and one past the cap makes the whole persisted set
  undecodable on next launch (`decodePlaylists` returns null); unrealistic manually, but
  the guard should cover every append path. (b) It appends to the `playlists` value
  captured when the picker callback was composed, after an async IO read — edits made
  while importing would be overwritten; re-read current state at append time (the Windows
  counterpart P101 already re-reads after its picker `await`). No fix patch for P100
  exists in the queue; needs a named fix-forward if/when addressed. Related expectation
  note: P100/P101 resolve only library track ids, so foreign .m3u relative/absolute paths
  are refused fail-closed (documented in-code).
- Other audit notes still open (no fix patches in queue; not blockers for apply order):
  P120 merge-same-name bypasses Android `MAX_TRACKS` cap (LOW, wave395); one-tap
  destructive actions without confirmation incl. Android prune P90 and Clear P106/P107
  (LOW, wave394/395); two-tap merge armed state has no expiry/indicator (LOW, wave395);
  playlist-name normalisation can yield blank/empty names (LOW, wave396/397).

## Main table — remaining patches in apply order

| Step | ID | Tranche | Path | SHA-256 | Bytes | +/- | Subject (derived/proposed) | Exists | Rehearsal check/apply rc |
|---:|---|---|---|---|---:|---:|---|---|---|
| 1 | P81 | T6 | `wave289/track3/P81.patch` | `31c97f64b2e68b206fbbc4685983654f0e454dcf78e24af6d8c28707c291257f` | 11,210 | +232/-0 | Player P81 (Windows): add track to chosen playlist | yes | 0/0 |
| 2 | P82 | T6 | `wave290/track3/P82.patch` | `ae88df54088a776f99df33850d7bb194e83dcc83a45676b090c153613855407f` | 7,929 | +127/-0 | Player P82 (Android): rename playlist | yes | 0/0 |
| 3 | P83 | T6 | `wave291/track3/P83.patch` | `61b01ef5cbbd593e72ef67d6fe04cb42c48e43ed0d54445c5847cf9a9827d481` | 8,256 | +162/-0 | Player P83 (Windows): rename trims and rejects | yes | 0/0 |
| 4 | P84 | T6 | `wave292/track3/P84.patch` | `7d695cf359dbbeb57a5cce59d27843e672b8a44661085af748b8e8ba97506243` | 5,586 | +100/-0 | Player P84 (Android): move playlist | yes | 0/0 |
| 5 | P85 | T6 | `wave293/track3/P85.patch` | `5a4ca1fa93a3634b8d177fd647f45711c3dbf757ffb681dbe787df9a435fbc28` | 8,244 | +159/-0 | Player P85 (Windows): move swaps and rejects | yes | 0/0 |
| 6 | P86 | T6 | `wave294/track3/P86.patch` | `f2ed66a8932cd6f201a2dd9f19461f80ab7f5ddc38fc3a1542ae0ca6a6337e37` | 10,489 | +188/-0 | Player P86 (Android): move playlist track | yes | 0/0 |
| 7 | P87 | T6 | `wave295/track5/P87.patch` | `d90015384540531eda734792e7cfa91ef24e5e452faaabf1b4e8aa3847c158db` | 11,479 | +240/-0 | Player P87 (Windows): move track swaps and rejects | yes | 0/0 |
| 8 | P88 | T6 | `wave297/track4/patch.diff` | `48b9736520ed91e88b2b0030118f9c7b158fcc413d6e025004a9a91fa065da3e` | 5,297 | +84/-0 | Player P88 (Android): duplicate playlist | yes | 0/0 |
| 9 | P89 | T6 | `wave298/track4/patch.diff` | `de70d539c1845a4e8129936373077f1b3e778f6c29b8d12c83e109396a243f02` | 6,169 | +104/-0 | Player P89 (Windows): duplicate copies after original | yes | 0/0 |
| 10 | P90 | T6 | `wave299/track4/patch.diff` | `f2f2bb8550bb0a14d7a1331f1468cd5f5b9bf4f5491d6ef06fbb088115a9cffb` | 5,689 | +108/-0 | Player P90 (Android): prune missing playlist tracks | yes | 0/0 |
| 11 | P91 | T6 | `wave300/track4/patch.diff` | `a5cfc8add7137a26e5f61571d653a64bc228d5ca8ce9aefc89dbf1e87dbac5c8` | 10,758 | +222/-0 | Player P91 (Windows): prune missing paths | yes | 0/0 |
| 12 | P92 | T6 | `wave301/track4/patch.diff` | `9c720cb03e5b200864cf5e0cbe5451a39afaf0934f5b165417a7c3716eb986ef` | 6,855 | +138/-0 | Player P92 (Android): sort playlist tracks | yes | 0/0 |
| 13 | P93 | T6 | `wave302/track4/patch.diff` | `15c3385a9975d1abdb1008b16c0eeb9d2f9b9da1b00c0caeb653eaf906f9f0ad` | 11,209 | +229/-0 | Player P93 (Windows): sort playlist paths | yes | 0/0 |
| 14 | P94 | T6 | `wave303/track4/patch.diff` | `f47673eb46cd87f259a789c6f443a32143caf9634507a7cb255b2befbf8c2a0a` | 5,522 | +100/-0 | Player P94 (Android): reverse playlist tracks | yes | 0/0 |
| 15 | P95 | T6 | `wave304/track4/patch.diff` | `6e53634061e64004f4458a6e9779814e90332c4971eb181f97f99517fb88963d` | 8,825 | +171/-0 | Player P95 (Windows): reverse playlist paths | yes | 0/0 |
| 16 | P96 | T6 | `wave305/track3/patch.diff` | `f8e697e2a074800ad42fe50659fe4cfc13e9ecaa13f90586dd8d043a7cf0d5be` | 5,645 | +108/-0 | Player P96 (Android): format playlist share text | yes | 0/0 |
| 17 | P97 | T6 | `wave306/track3/patch.diff` | `013acdb858b7d81e1d087f042ffb928f86aa55a576cf6700ea04bd70acdd4d41` | 9,394 | +187/-0 | Player P97 (Windows): format playlist share text | yes | 0/0 |
| 18 | P98 | T6 | `wave307/track3/patch.diff` | `c291b4d71fbc6599d90606804c416931ed90918fe5f5e7c96ed59ad14afd40c8` | 7,647 | +157/-0 | Player P98 (Android): format playlist M3U | yes | 0/0 |
| 19 | P99 | T6 | `wave308/track3/patch.diff` | `4a4e1bfe15351cf86ea22c16744e145935d4cde6ead5c6b4153dbd32ad4b68da` | 11,600 | +229/-0 | Player P99 (Windows): format playlist M3U | yes | 0/0 |
| 20 | P100 | T6 | `wave309/track3/patch.diff` | `c53560755cb87a87047a751514a9ed86cb114ae645cdc9d513cfada496bd56a0` | 9,628 | +189/-0 | Player P100 (Android): parse playlist M3U | yes | 0/0 |
| 21 | P101 | T7 | `wave310/track3/patch.diff` | `b8a924f783086bff8b1b44ae0c94e4201ea7cf2fb2728a8e87b09ff17a74e872` | 11,172 | +230/-0 | Player P101 (Windows): parse playlist M3U | yes | 0/0 |
| 22 | P102 | T7 | `wave311/track3/patch.diff` | `682b452036d92469305c758971c3ad6202a8b0e55fbb5268d14366043c0140b6` | 7,531 | +147/-0 | Player P102 (Android): merge playlists | yes | 0/0 |
| 23 | P103 | T7 | `wave312/track3/patch.diff` | `e3973d47f8c46088c476fe546085fede465123049a6a7ba681ffeb2f31bc4df1` | 8,569 | +163/-0 | Player P103 (Windows): merge playlists | yes | 0/0 |
| 24 | P104 | T7 | `wave313/track3/patch.diff` | `bbabd80c2f94adfdfa7deeba1745a7699cb0fdcc7d88f30c96954c37b9f7b0a7` | 5,278 | +102/-0 | Player P104 (Android): dedupe playlist tracks | yes | 0/0 |
| 25 | P105 | T7 | `wave314/track3/patch.diff` | `94089fc007afb1a4d6dea091bff3d386faed3160fd67621d41dd96437809d22e` | 7,624 | +145/-0 | Player P105 (Windows): dedupe playlist paths | yes | 0/0 |
| 26 | P106 | T7 | `wave315/track3/patch.diff` | `88e57d5cf935562eb2dac405bf382d46d2023e8731edfab1257597e33238f64e` | 5,202 | +91/-0 | Player P106 (Android): clear playlist tracks | yes | 0/0 |
| 27 | P107 | T7 | `wave316/track3/P107.patch` | `41aae86d1ee3d464a5e7a96be9fa929521f375fb5e9089015472f111e2effde8` | 6,705 | +120/-0 | Player P107 (Windows): clear playlist paths | yes | 0/0 |
| 28 | P108 | T7 | `wave317/track3/P108.patch` | `208acd1d45933a4739594728e736c16f7961f0ac666a402d820fad09c17dc182` | 5,546 | +107/-0 | Player P108 (Android): rotate playlist tracks | yes | 0/0 |
| 29 | P109 | T7 | `wave318/track3/P109.patch` | `ed429c3922d440ad288381a7d6b3c8e5e82dc45cdcb6fad53b1c1d4ab1f0f334` | 7,591 | +142/-0 | Player P109 (Windows): rotate playlist paths | yes | 0/0 |
| 30 | P110 | T7 | `wave320/track3/P110.patch` | `4ea25e230dcedab45da46f3040e64ad77347d1208b1a54181623172bc11f5cc4` | 5,242 | +108/-0 | Player P110 (Android): sort playlists by name | yes | 0/0 |
| 31 | P111 | T7 | `wave321/track_c/P111.patch` | `4386675841549968eddc5c4c83155d671eab7f968f4bffbbb1a9190d6ac5e229` | 8,060 | +148/-0 | Player P111 (Windows): sort playlists by name | yes | 0/0 |
| 32 | P112 | T7 | `wave322/track_c/P112.patch` | `e2d0755f0144cef69b09090bca7e0ab53f5e508ca9178977dfeda3c696b42d46` | 5,269 | +106/-0 | Player P112 (Android): reverse playlists | yes | 0/0 |
| 33 | P113 | T7 | `wave323/track_c/P113.patch` | `d397f904693164f87322760f6b232ce121744658ce236779c4870b6b32e58e9a` | 8,246 | +153/-0 | Player P113 (Windows): reverse playlists | yes | 0/0 |
| 34 | P114 | T7 | `wave324/track_c/P114.patch` | `77948a8c00a0bab9d559595d29d7b1a48e671a0d8d2584fd2529dd29455a121a` | 5,840 | +112/-0 | Player P114 (Android): sort playlists by track count | yes | 0/0 |
| 35 | P115 | T7 | `wave325/track_c/P115.patch` | `e960f3151e8ba0131910d9c0efaf61498575d0ae35dd44c58357f0b4056f4729` | 8,793 | +163/-0 | Player P115 (Windows): sort playlists by track count | yes | 0/0 |
| 36 | P116 | T7 | `wave326/track-c/P116.patch` | `481a98ba51a02691da2c2f9623abc1004f76c03bff0f365eb32dea17546ed59e` | 4,859 | +89/-0 | Player P116 (Android): remove empty playlists | yes | 0/0 |
| 37 | P117 | T7 | `wave328/track-c/P117.patch` | `f0fe739ef675947e964d6a20df8d0ffd380b83431fb1eac42d43d9b2a081eede` | 7,133 | +127/-0 | Player P117 (Windows): remove empty playlists | yes | 0/0 |
| 38 | P118 | T7 | `wave329/player118/P118.patch` | `664e3ad1becc4053bc077478d0aad09645d013a9bed51f6fc005481418b2fb73` | 5,134 | +91/-0 | Player P118 (Android): remove duplicate playlists | yes | 0/0 |
| 39 | P119 | T7 | `wave330/track3/patch.diff` | `9981e274bc13d1ec7dbc955c870f94a854f61c7e264558b0ce4978df8b15cf35` | 8,312 | +154/-0 | Player P119 (Windows): remove duplicate playlists | yes | 0/0 |
| 40 | P120 | T7 | `wave331/track3/P120.patch` | `6842e292332dca0f40e27c7a93f12d715d88cca95d839c90d949c5a7c299e8e8` | 6,303 | +119/-0 | Player P120 (Android): merge same name playlists | yes | 0/0 |
| 41 | FIX-P104-P108 | T7-fix | `wave395/track2-player-t7/patches/FIX-P104-P108-rotate-dedupe-row-scope.patch` | `248638fcc803b2b6fa0ebe8de77312d3cb38e291ca404eed182be8767cd8e712` | 2,103 | +10/-10 | Player FIX-P104-P108 (Android): move Dedupe/Rotate buttons into per-playlist row scope | yes | 0/0 |
| 42 | P121 | T8 | `wave332/track3/P121.patch` | `d1bd38c1b502d060dea21e0d15041fb7ce3dd43c72441c0f3689ec7f97cf0f64` | 4,752 | +69/-2 | Player P121 (Android): USB bit-perfect label guard (isClaimableTrackFormat) | yes | 0/0 |
| 43 | P122 | T8 | `wave333/track3/P122.patch` | `e2d5607b0509e18edcb0e456d96a6b226e0641e18f2fc59822e761e6192c2e77` | 10,265 | +195/-0 | Player P122 (Windows): merge same name playlists | yes | 0/0 |
| 44 | P123 | T8 | `wave334/track3/P123.patch` | `822a285d730aa597a258aef63d40f35d5b515d4b28cab3dec8040fea57f0abe5` | 5,651 | +102/-0 | Player P123 (Android): trim playlist names | yes | 0/0 |
| 45 | P124 | T8 | `wave335/track3/P124.patch` | `98b55a5da4579d01604225e4999ea903aada28fe081ab87485f652eb97efea17` | 7,712 | +130/-0 | Player P124 (Windows): trim playlist names | yes | 0/0 |
| 46 | P125 | T8 | `wave336/track3/P125.patch` | `6ab94d09bbcff23407def31ccf970d549cbc9c8bce3744af845b21f7e0e34dea` | 5,855 | +106/-0 | Player P125 (Android): collapse playlist name spaces | yes | 0/0 |
| 47 | P126 | T8 | `wave337/track3/p126.patch` | `9eb00699e2fa6a2d2b84d132fbc67ddeb0ae9e30b329349af256f794150c8af1` | 8,343 | +138/-0 | Player P126 (Windows): collapse playlist name spaces | yes | 0/0 |
| 48 | P127 | T8 | `wave338/track3/p127.patch` | `5eabb626d1fee6b8c836303e2fd2ace45b3ab2baf79f1496b625dbb9a4d1b998` | 5,306 | +100/-0 | Player P127 (Android): lowercase playlist names | yes | 0/0 |
| 49 | P128 | T8 | `wave340/trackC/p128.patch` | `f791e33e893109756801703dc68efcefcfdb1658fbc2378f63f37ac074b184b5` | 7,834 | +135/-0 | Player P128 (Windows): lowercase playlist names | yes | 0/0 |
| 50 | P129 | T8 | `wave341/track4/p129.patch` | `a18d842a902ff8ee189a1df8856a2149d6b0db70ec7e980180908d135bb0b3e4` | 6,089 | +120/-0 | Player P129 (Android): replace underscores in playlist names | yes | 0/0 |
| 51 | P130 | T8 | `wave342/track3/P130.patch` | `8fcf82abccf762641f0dee9e69fc7721e124c75a0f44ffa9d2ad16f77e31521b` | 7,913 | +138/-0 | Player P130 (Windows): replace underscores in playlist names | yes | 0/0 |
| 52 | P131 | T8 | `wave343/track3/p131.patch` | `40bfec69d5e63f2a197b3be43777655676a0fc4ff7ae9010f6f3e6376ebab921` | 6,400 | +126/-0 | Player P131 (Android): replace hyphens in playlist names | yes | 0/0 |
| 53 | P132 | T8 | `wave344/track3/p132.patch` | `cfec7cea01833f2c8abc7bdd626eda1ee5f4592ad480eb9ce5d5ad555d985dcb` | 8,122 | +144/-0 | Player P132 (Windows): replace hyphens in playlist names | yes | 0/0 |
| 54 | P133 | T8 | `wave345/track3/p133.patch` | `7c8686641d22fb82d99c8d50c291e7885af0ef189e98b91dda67674210731d5d` | 6,408 | +124/-0 | Player P133 (Android): replace dots in playlist names | yes | 0/0 |
| 55 | P134 | T8 | `wave346/track3/P134.patch` | `fb26d1d457026c19dbc6706828cde30ae72105198f5f9603263441d78b55fcba` | 8,080 | +145/-0 | Player P134 (Windows): replace dots in playlist names | yes | 0/0 |
| 56 | P135 | T8 | `wave347/track3_P135.patch` | `6e78783bc1ff6811f02714a30fe1c840af777bc7ab7c263f558f0c9e3f4e54ce` | 6,692 | +132/-0 | Player P135 (Android): replace curly apostrophes in playlist names | yes | 0/0 |
| 57 | P136 | T8 | `wave348/p136.patch` | `761e91d6257415382cffed1cf43f1e5a50ed91035042ac982e4926b84ca68599` | 8,240 | +147/-0 | Player P136 (Windows): replace curly apostrophes | yes | 0/0 |
| 58 | P137 | T8 | `wave349/p137.patch` | `957f95f995e12c87bff2118c137e3534a7bb981c18d7c670fa616a35f0016b11` | 6,733 | +131/-0 | Player P137 (Android): replace curly double quotes in playlist names | yes | 0/0 |
| 59 | P138 | T8 | `wave350/p138.patch` | `9ba914f6e9130453dc094ca6f4b33a3100bf45a5d1cdf5e17bfe7a1f1fcc5627` | 8,398 | +148/-0 | Player P138 (Windows): replace curly double quotes | yes | 0/0 |
| 60 | P139 | T8 | `wave351/p139.patch` | `c6c967b429c52a35032a407c540ea787390187ac16fdcd35e04527b0ec436c2c` | 6,710 | +132/-0 | Player P139 (Android): replace typographic dashes in playlist names | yes | 0/0 |
| 61 | P140 | T8 | `wave352/track3_P140.patch` | `e302dce6166930cf77579f04edea976bbe43fce74dc91566c7843a63899b4fac` | 8,285 | +148/-0 | Player P140 (Windows): replace typographic dashes | yes | 0/0 |
| 62 | P141 | T8 | `wave353/track3_P141.patch` | `b6ae6d610855ebe0ad00c14195b75f4630d8b64141b6cfb92c1c651341a8f2e6` | 6,784 | +132/-0 | Player P141 (Android): replace non breaking spaces in playlist names | yes | 0/0 |
| 63 | P142 | T8 | `wave354/p142.patch` | `fbdff98fd6a58e9f8abd7d7556239fd9d2cfc23abd3ca7e4136b3616ab15fd62` | 8,357 | +149/-0 | Player P142 (Windows): replace non breaking spaces | yes | 0/0 |
| 64 | P143 | T8 | `wave355/p143.patch` | `f22b6662b365998848334640a3ccb32ef6362407a4ef107c3edd7b1333a797fa` | 7,326 | +147/-0 | Player P143 (Android): replace other Unicode spaces in playlist names | yes | 0/0 |
| 65 | P144 | T9 | `wave379/track-b/reanchored/P144-reanchored.patch` | `b81a944ea9fdb82daf9afba71cd1b544759fc6223a362f7253ea6cd169072401` | 10,605 | +167/-0 | Player P144 (Windows): replace other Unicode spaces | yes | 0/0 |
| 66 | P145 | T9 | `wave357/track-b-p145/p145.patch` | `8a20f6f8e9440214b4043d2cdb454633b7542c250d460f900a39ebb17152895d` | 7,371 | +148/-0 | Player P145 (Android): remove zero width characters from playlist names | yes | 0/0 |
| 67 | P146 | T9 | `wave379/track-b/reanchored/P146-reanchored.patch` | `7ccacf0ab29c3bc552f90dcc5b6eae7de808f96e2af72443bd6411c47f472efb` | 10,737 | +171/-0 | Player P146 (Windows): remove zero width characters | yes | 0/0 |
| 68 | P147 | T9 | `wave359/track-b-p147/p147.patch` | `10d98f43cedc48fb0c6411a81ccd15f5b88b1f787240ab9218cf5c6ff23f228c` | 7,478 | +154/-0 | Player P147 (Android): remove bidi controls from playlist names | yes | 0/0 |
| 69 | P148 | T9 | `wave379/track-b/reanchored/P148-reanchored.patch` | `83cab1b176c9228190f6996f9c14fa2328c55762b9c7530e3393ab6cbd2e1e1c` | 10,763 | +172/-0 | Player P148 (Windows): remove bidi controls | yes | 0/0 |
| 70 | P149 | T9 | `wave385/track4-players/patches/P149-android-remove-soft-hyphens.patch` | `487fea865204d95c81ba9144450559b742f5503615cfb4a5a270a94037346a9c` | 8,317 | +159/-0 | Player P149 (Android): remove soft hyphens from playlist names | yes | 0/0 |
| 71 | P150 | T9 | `wave385/track4-players/patches/P150-windows-remove-soft-hyphens.patch` | `df787f03af2b6bd804f770c6d43253e70dfa33bee6d8f064f9dd3a8f36638b48` | 10,839 | +177/-0 | Player P150 (Windows): remove soft hyphens | yes | 0/0 |
| 72 | P151 | T9 | `wave385/track4-players/patches/P151-reanchored-after-P149P150.patch` | `35ce310ddd351a0e8c3bd3deb085e498578d2fd8768bd44bdfa0d6d345611f3e` | 7,470 | +134/-0 | Player P151 (Android): replace line separators in playlist names | yes | 0/0 |
| 73 | P152 | T9 | `wave379/track-b/reanchored/P152-reanchored.patch` | `d23c2e12323c7d06054515589eeca465e4fdce4e5aa0d4da2fc00a37f4436402` | 7,679 | +120/-0 | Player P152 (Windows): replace line separators | yes | 0/0 |
| 74 | P153 | T9 | `wave379/track-b/reanchored/P153-reanchored.patch` | `760a3758da9b1037890cf783f3e2a8b6015a3877bfedce9254f51a67fdfa6a4b` | 7,091 | +128/-0 | Player P153 (Android): replace tabs in playlist names | yes | 0/0 |
| 75 | P154 | T9 | `wave379/track-b/reanchored/P154-reanchored.patch` | `a6ee36020f1a6f1642f735af3deeb79163ed5c5a03c5167c63db9d8985e987ce` | 7,498 | +116/-0 | Player P154 (Windows): replace tabs | yes | 0/0 |
| 76 | P155 | T9 | `wave379/track-b/reanchored/P155-reanchored.patch` | `c4de1c813913a1dceee64fa3880fad28c513cef2e8b97b2b1a65844b8bd9eb75` | 7,901 | +153/-0 | Player P155 (Android): replace VT/FF/NEL in playlist names | yes | 0/0 |
| 77 | P156 | T9 | `wave379/track-b/reanchored/P156-reanchored.patch` | `ab5e7590afcc0b950a21ab05b3fea5e83ee017f72ff918b3f3be0920d5597c31` | 8,471 | +139/-0 | Player P156 (Windows): replace VT/FF/NEL | yes | 0/0 |
| 78 | P157 | T9 | `wave379/track-b/reanchored/P157-reanchored.patch` | `7a1746d063961cdc986d783df5fae4888bf689ea975b53916a4cf92de6e4ebe3` | 7,820 | +151/-0 | Player P157 (Android): replace CR/LF in playlist names | yes | 0/0 |
| 79 | P158 | T9 | `wave379/track-b/reanchored/P158-reanchored.patch` | `653a26ea7c5b85556262a643d5c434d5d357a9f52c2dfc10da1f2e1caf8e6c9c` | 8,405 | +138/-0 | Player P158 (Windows): replace CR/LF | yes | 0/0 |
| 80 | P159 | T9 | `wave379/track-b/reanchored/P159-reanchored.patch` | `dc316bc6ae0588b3782f8e9862f36a06322ed86fb1de580a45e874cfe9860c9f` | 8,048 | +152/-0 | Player P159 (Android): remove other control characters from playlist names | yes | 0/0 |
| 81 | P160 | T9 | `wave379/track-b/reanchored/P160-reanchored.patch` | `715aa9c37c9c15df73bc916944fac1021e37ca23b27ec5167d1e54db0f2bd327` | 9,191 | +156/-0 | Player P160 (Windows): remove other control characters | yes | 0/0 |
| 82 | LAYOUT-FINAL | final | `wave398/track-player-layout/patches/FIX-layout-overflow-flowrow-scrollviewer-final.patch` | `b96f9f813123c4286c379e5df5c3688eb58a3023c8b1d2d7f83605ec9efa2782` | 7,643 | +40/-6 | Player layout-final (Android+Windows): FlowRow wrap / ScrollViewer for playlist action overflow | yes | 0/0 |

## Other fix patches found (not in remaining bundle)

Searched `wave38x`–`wave406` for `FIX-*.patch`: only the five below exist (the two in the
main table plus these three). A `wave301/track6/fix-sketch.patch` also exists but is
form-2 wrapper hardening, not a player patch — excluded.

| ID | Path | SHA-256 | Bytes | +/- | Subject | Disposition | Exists |
|---|---|---|---:|---:|---|---|---|
| FIX-P50 | `wave393/track2-player-t5/patches/FIX-P50-duplicate-build-import.patch` | `13acabf1c86425bb071f0bb80a05d2a5fc51b52e50649dbe30fa61523a7c2b96` | 525 | +0/-1 | Player FIX-P50 (Android): remove duplicate Build import | **Already landed** wave405 `faf311d` (after P60, before P61 in canonical order) — do NOT bundle/re-apply. | yes |
| FIX-P58 | `wave393/track2-player-t5/patches/FIX-P58-album-artist-api30-guard.patch` | `b76f0d58b96d595da854300eaadb79b2f6667415706477d26cc393bc268e7d7c` | 2,466 | +16/-8 | Player FIX-P58 (Android): ALBUM_ARTIST API 30 guard (name-based lookup) | **Already landed** wave405 `ab5afda` (after FIX-P50) — do NOT bundle/re-apply. | yes |
| LAYOUT-DRAFT (superseded) | `wave396/track1-player-t8/patches/FIX-layout-overflow-flowrow-scrollviewer.patch` | `0c91198ddcd6ca29b9173d5cb0033fe5991f757c5abab1e3e3f01a9af457dc8a` | 5,836 | +30/-6 | Player layout draft (Android+Windows): FlowRow/ScrollViewer overflow fix (T8-era, one Windows panel) | **Superseded** by wave398 final (below/in main table) — do NOT bundle/apply; final also wraps the second Windows panel. | yes |

## Sources

- Canonical sequence/hashes base: `wave402/track-player-rehearsal/work/apply.json` + `REPORT.md` (163 steps rc0 on `ff7b97f`).
- T6/P100/layout origin: `wave394/track2-player-t6/REPORT.md`. T7/HIGH P104/P108: `wave395/track2-player-t7/REPORT.md`.
- T8 + layout draft: `wave396/track1-player-t8/REPORT.md`. T9: `wave397/track-player-t9/REPORT.md`. Layout final: `wave398/track-player-layout/REPORT.md`.
- Landed state: `git log ff7b97f..11459e9` in the repo (T1 P1–P10, T2 P11–P34 + P11 fix, T3 P35–P48, T4 P49–P60 + FIX-P50/FIX-P58 + fix-forward, T5 P61–P80 + fix-forward; P53 skipped as landed insets).

