# Plan cross-check 1 — FUTURE_IMPLEMENTATION_PLAN.md + handoff/MANIFEST.md vs head 11459e9

Date: 2026-12-31 (checks run ~19:38–19:45 EET). Repo not edited.
Head verified: `11459e9425e82c02cd04b2ef7943e15cdb527317`, remote only
`main`, 0 open PRs, 0 tags, 0 releases (gh). Working tree at check time:
`M README.md`, `?? docs/FUTURE_IMPLEMENTATION_PLAN.md`, `?? handoff/`,
`?? inherit-form2-3c5ddee`.

## Inaccuracies / stale claims (fix before landing)

### HIGH
1. **Exact-head CI for 11459e9 is not green and the cited record does not
   exist in the bundle.** Plan §3: "whose exact-head CI run is recorded in
   the wave406 summary bundled at `handoff/scratch/wave406/`". There is no
   wave406 SUMMARY.md in the bundle (wave406/ holds only the three
   inventories + `track-benchmark/REPORT.md`). Research inventory §5 cites
   `wave406/SUMMARY.md` (2,969 B, sha256 `6f4a4cca…`) — not bundled.
   Live check: CI run 53005436278 for 11459e9 was `in_progress`
   (48/50 jobs completed, no conclusion) at check time. Tools inventory
   §1 "All exact-head CI SUCCESS 50/50 per wave402–406 SUMMARY.md" is
   therefore false/unverifiable for wave406. Plan §3.3 "T1–T5 landed and
   green" is true at tranche head `a9cbb17` (run 52974160661, success,
   50 jobs) but must not be read as head-11459e9 green. §11's
   verify-yourself instruction is correct and load-bearing.
2. **MANIFEST says the form-2 ELF was "removed from the tree" — it is
   still there.** `inherit-form2-3c5ddee` present, untracked, 1,171,816 B,
   sha256 `3fd11e32…eea` (matches manifest). Tree is not clean; landing
   must exclude/delete it explicitly or the "clean handoff" claim fails.
3. **Pending README insertion breaks a sentence.** The 3-line handoff
   blockquote is inserted between "([FlitzZip](…), [FlitzFS](…)," and
   "[FlitzRAM](…))", splitting the sibling list. Move it after the
   closing parenthesis/paragraph.

### MEDIUM
4. **Player tranche accounting is imprecise.** "T1–T5 (P1–P80) landed"
   (§3.3) = 79 P-numbered commits; P53 was never landed as a patch — it
   was brought forward as the SDK36 insets commit `ff7b97f` before T1
   (player inventory states this correctly). The "named fix-forwards
   (283cf3a, d2353b6, a9cbb17)" list omits T4's landed `FIX-P50`
   (`faf311d`) and `FIX-P58` (`ab5afda`). A successor searching history
   for P53/FIX-P50/FIX-P58 will be misled.
5. **§3.3 known-gaps list is partly stale at head** (caveat present but
   items now false): Android launcher icon exists (P51 `3de51dd`,
   `res/mipmap-anydpi-v26/ic_launcher.xml`); `onPlayerError` exists
   (`MainActivity.kt:773`); Windows queue-position restore landed
   (P44 `4728c7a`). Still true: no Android `strings.xml`
   (values/ has colors+themes only), unsigned builds. Delete/annotate
   the closed items rather than relying on "verify before repeating".
6. **Broken/ambiguous path references for a GitHub-only successor.**
   Plan §7.3 `wave401/track-remeasure-prep/REPORT.md`, §7.4
   `wave385/track6-compression/PREREG-e9-probe.md`, §7.6
   `wave161-brainstorm/REPORT.md` lack the `handoff/scratch/` prefix and
   do not resolve from repo root. Inventories use paths relative to
   `~/workspace/flitzsound-work/` (player) or scratch root (tools/
   research) without stating the translation to `handoff/scratch/…`;
   player inventory's canonical
   `~/workspace/flitzsound-work/wave402/track-player-rehearsal/work/apply.json`
   is bundled at `handoff/scratch/wave402/track-player-rehearsal/work/apply.json`,
   and the `REPORT.md` it cites alongside apply.json is NOT bundled
   (only apply.json is). Personal local paths (`~/workspace/…`) also
   appear in all three inventories, against plan §2 "never commit
   personal paths".
7. **Manifest summary claim overstates coverage.** "Wave SUMMARY.md
   files (waves 300–405)" = 100 files; missing within range: 312, 320,
   327, 339, 377, 384, 389 (384 is present as wave384-decision/ reports,
   no SUMMARY). Wave406 summary absent (see 1). Reword to the actual set.
8. **Bundled stale report without a stale warning.**
   `handoff/scratch/wave406/track-benchmark/REPORT.md` describes head
   `f06a391`→`a5efb72`, blockers 106→94, and a landing sequence that has
   since been executed (`2d49dc9`, `a14a8f6`, `11459e9`; blockers now
   84). Neither manifest nor plan flags it as superseded; its "exact
   landing sequence" could be re-followed in error.
9. **Research inventory §5 table contradicts manifest exclusions.** It
   lists wave385 preview patches (01/02) and wave406/SUMMARY.md with
   hashes in the bundle table; manifest correctly excludes the patches
   and the summary is absent. Inventory needs a "not bundled" mark.

### LOW / omissions
10. **§3.4 bench state omits tool-pin residuals:** `flac_decoder` tool
    pin is `status: unpinned`, `argv_verified: false` (binary filled);
    `python: record_at_run`. "FLAC 1.5.0 pin fully filled" is true only
    for competitor rows; §7.2 step 2 (FLAC pilot) does not explicitly
    include flipping the flac_decoder tool pin. Also unmentioned:
    Monkey's pin version already set to 13.74 (plan §4's 13.61 label is
    the historical measurement — correct, but say the pin differs).
11. **ai449 I6 is not a §8 box** (defined in §9.4 extending §8; §8
    checkboxes are B1–B3, I1–I5, all unchecked — verified). Plan §3.5/
    §7.5 "every section-8 box" + I1–I6 list could let a successor check
    §8 only and miss I6's smoke. Name §9.4 explicitly.
12. **§7.6 G-criteria summaries are truncated vs research inventory:**
    G1 omits worst-of-3-seeds, scale-only ablation re-clear, exact-leaf
    kill <0.05%, heldout-118 kill <0.02%; G3 (§6.2/§7.6) omits
    section-ON ≥0.05% and generalisation gates for integration. Plan
    says "the landed docs govern" but G docs are bundled, not landed —
    point at the inventory/design files as governing.
13. **§4 speed attribution overgeneralises:** "~330× Monkey's" is the
    e6 figure from the 2026-12-15 run (BENCHMARKS.md:414), not measured
    for "e6 and above" generally. Decode 24.8× pop is also e6
    (BENCHMARKS table) — plan labels only Haydn e6.
14. **Unverified in checked sources:** §3.1 preset rationale "e6 costs
    roughly 42–58% more time than e5 for −0.06% to −0.35%" — not found
    in README, BENCHMARKS.md, or wave384 track5 report. Cite its source
    or mark estimate. (Not proven false.)
15. §9 repo map is selective (omits e.g. docs/ADAPTATION.md, BEAT_GRID,
    EXTREME, UNSIGNED-BINARIES; tools/bench_public.py) — acceptable if
    read as highlights, but it reads as exhaustive. Add "selected".

## Verified correct (spot-checked against repo/inventories)

- Bench validator at 11459e9: `valid_draft: true`, 0 errors,
  `blocker_count: 84`, `frozen: false`; `--require-frozen` refuses rc1.
  Breakdown 1 manifest (`source_repo_commit` null, 11/12 hashes) + 83
  pins (ALAC 7, TTA 7, Monkey's 15, OptimFROG 15, Sac 24, WavPack 15,
  FLAC 0) matches draft JSONs; validation-87 hashes 87/87; every
  competitor row `argv_verified: false`; ffmpeg/ffprobe 9.1
  `argv_verified: true` from capture 53005133218; FlitzSound pin null.
  `second_decoder_confirm.py --self-test` PASS and `--dry-validate`
  with D-2ND-1 sha256 `cb68b9fb…` PASS (rc0).
- Manifest file list: 414 rows, 4,987,454 B; every size and SHA-256
  recomputed and matching; on-disk scratch set identical, no dupes.
  Player queue 82 steps / 627,525 B recomputed from inventory table;
  all 82 paths present in manifest. Do-not-land items (FIX-P50/P58,
  wave396 layout draft, wave385 preview patches, P53) genuinely absent.
  No private-key/token patterns found in bundle (grep).
- Cited commits exist with matching subjects and are ancestors of head:
  11459e9, 5e6854e (Tranche A, conformance 17/13), 283cf3a, d2353b6,
  a9cbb17, 0290105, 2f5a0b7/ff2ada5/1a01b46 (ai449 A/B/C, CI success
  each), 1539150 (form-2 KILL), ff7b97f, 2c671d4, 3c5ddee, abe5641,
  fb5fe27, 64001fb (SDK36/AGP 8.9.1 — confirmed in gradle files),
  c250d66, b358361, 74a5bb9, 96e4b6d, faf311d, ab5afda, 9065bce,
  10ec499, 2d36f0e, f0abe0c, 28a4ceb, 0e31f83.
- Arithmetic: 43,496,159 + 46,915,508 = 90,411,667; −5.36% FLAC-8
  (95,527,523), −0.99% Monkey's (91,320,084), +1.15% OptimFROG
  (89,387,325), +6.41% Sac 16-bit (40,877,591); gaps 1,024,342 B
  (1.133%) and 2,618,568 B (6.020%); form-2 18,308/220,642,759 =
  0.008298%; kill/advance 18,082/45,206 B = 0.02%/0.05% of proxy.
  All match README/BENCHMARKS.md/INHERIT_FORM2_PROTOCOL.md.
- Conformance 30 cases (17 valid/13 invalid), picture cap 2 MiB,
  corpus-449 449/261/28.30 h, splits 244/87/118, h48 −0.3203% leaf
  111/111, h64 gate failure numbers — all match repo docs.
- CI is 50 jobs (a9cbb17 run); workflows present as listed in §9
  (ci, release, flac-pin, ffmpeg-pin, librispeech-b3-capture,
  public-benchmark); bench/decisions contents as listed; design docs
  D5/D7D4/E2/F7_F1 present in docs/.
- Tranche order/defects in §7.1 (FIX-P104-P108 after P120, LAYOUT-FINAL
  last, P100/P120 caps, one-tap destructive, blank names) match player
  inventory; tool-queue order §7.7 matches tools inventory §7;
  research queue/gates §7.6 match research inventory except item 12.
