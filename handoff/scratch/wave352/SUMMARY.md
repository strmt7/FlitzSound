# Wave352 SUMMARY — 2026-12-29 supervision 17:51Z (19:51 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call: 14 samples 30s apart, 17:52:45–17:59:15Z
(`ram_samples.txt`). MemAvailable max 1,626,440 / min 744,744 / last
744,744 kB; **0/14 ≥ 2,097,152 kB floor; longest run 0/5** required.
Balloon 5,262,588 → 6,188,028 kB (inflating through the window, VM had
just rebooted). Floor not lowered. Stale lock + current-pin binary left
in place untouched; nothing landed (freeze F2); no release/tag/PR/branch.

## Repo / CI / VM end state

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (Wave320 precalib a1 valid artefacts, pin bf0b415 freeze F2; parent
  cf02bb3 pin-fill). Remote only `refs/heads/main` at feda993, 0 tags,
  0 PRs total / 0 open (paginated), gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, 50/50 jobs success) — independently re-verified
  track6, not a shard claim.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock` (5 B,
  contents `21606`, PID dead at track5 check — recheck immediately
  before removal at calib3 execution) + `inherit-form2-bf0b415`
  (1,171,816 B, SHA-256
  `3fd11e328611690bd158d34c4c9cd5ee8d4ea2baef73166827f872268a246eea`,
  matches committed precalib meta; current-pin binary, do NOT remove).
- VM end 17:59:28Z: MemAvailable 689,228 kB, Balloon 6,224,692 kB,
  load 0.31/0.51/0.32, disk 30% (106G avail).

## Parallel light tracks (coordinator re-ran all checkers sequentially: 6/6 rc=0)

1. **Audit wave351** (`track1_audit.md`, checker rc=0): 9 material PASS,
   0 material FAIL, 4 minor FAIL-as-worded/omission (track4 patch
   +8/−1 not +9/−2; "21/21 repros" = 12+9 controls; H196 "frozen"
   wording ahead of body; SUMMARY omits track4 F5/F7), 3
   minor/unverifiable groups.
2. **H197 preregistered NOT RUN** (`track2_H197.md`, rc=0): per-file
   charged transmitted hidden-Markov regime path (Viterbi, K=4, 1024-frame
   subblocks, transition-coded, per-state logit offset), keyword-distinct
   vs H1–H196 (hidden Markov/Viterbi/transition matrix/state path 0 hits;
   title/keyword level only, body-audit required before any run).
   Kill ≤18,082 B / advance ≥45,206 B on 90,411,667 B, incumbent pinned
   feda993, real-data-only plan, cyclic-half-shift control, no gain claimed.
3. **P140 player scratch** (`track3_P140.patch` +148/−0, 8,285 B, 4 files,
   rc=0): Windows parity for P139 typographic-dash replacement in playlist
   names. Apply-check clean-HEAD rc=0, stacked P138→P139→P140 clean in
   throwaway copy. UNCOMPILED static only, not landed.
4. **Fail-open audit `tools/corpus_splits.py`** (fresh, not covered
   waves333–351; `track4_failopen.md`, rc=0, 80 PASS): severity
   MEDIUM-LOW. 24 invalid cases rc0/non-empty at HEAD (missing/empty
   performer → filename-bucket leakage hole across splits, vacuous `{}`,
   duplicate-file overwrite, duplicate JSON keys, non-string file coercion,
   performer spelling-variant splits, performer/artist conflict silent).
   Real 449 manifests verified clean (449/449 performer, 0 dup/alias,
   split 244/87/118) — no existing split shown wrong. Scratch patch
   +109/−5 apply-check rc=0, valid-input byte-identical on real manifests
   (47,704 B, sha256 a7b500f7…39335a1). NOT landed; ai449 freeze says
   leave file byte-identical — post-form-2 decision, not a drive-by.
5. **Form-2/ai449 readiness** (`track5_readiness.md`, rc=0): sequence
   re-verified (pin-fill DONE → dry-run DONE wave320, not owed again →
   precalib a1 valid DONE → fresh GAP-3 F → lock removal after PID-dead
   recheck → calib3-a1 unconsumed → extrapolation → gate-topk3, topk8
   near-miss only, floor (a) max(2 GiB, S) → GAP-10 A verdict append).
   Corpus-449 244+87+118=449. Blockers beyond RAM + stale lock: for
   calib3 itself none other; ai449 post-form-2: B1 inheritance verdict,
   B2 audio root/mapping, B3 heavy slot/RAM, I1–I6 incomplete.
6. **CI/hygiene** (`track6_ci.md`, rc=0): as Repo/CI section above.
   Correction to track6 wording: `inherit-form2-bf0b415` is the
   current-pin binary to keep, not a stale file for removal; only the
   lock is stale.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's
  -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged), revisit only as
  carrier for a passing asset / same-album full-track evidence.
- **No compression gain claimed waves199–352.** Nothing landed wave352.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing, pin-mechanics confirmation unrecorded, F7/F1, G3, H13.

Note: supervision.log tail before this wave's append was wave349
(wave350/351 lines absent from the log as checked); one wave352 line
appended in established format, earlier lines not backfilled here.
