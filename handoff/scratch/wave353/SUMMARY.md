# Wave353 SUMMARY — 2026-12-29 supervision 18:21Z (20:21 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call: 14 samples 30s apart, 18:22:36–18:29:06Z
(`ram_samples.txt`). MemAvailable max 860,160 / min 489,328 / last
495,828 kB; **0/14 ≥ 2,097,152 kB floor; longest run 0/5** required.
Balloon 6,033,292 → 6,443,824 kB (full ceiling from sample 9; VM had
rebooted ~18:15Z). Floor not lowered. Stale lock + current-pin binary
left in place untouched; nothing landed (freeze F2); no
release/tag/PR/branch. No compression gain claimed waves199–353.

## Repo / CI / VM end state

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1 valid artefacts, pin bf0b415 freeze F2).
  Remote only `main` at feda993, 0 tags, 0 PRs total / 0 open
  (paginated), gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, 50/50 jobs success) — re-verified track6,
  not a shard claim. 0 in-progress/queued recent runs.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock` (5 B,
  contents `21606`, PID dead — recheck immediately before removal at
  calib3 execution) + `inherit-form2-bf0b415` (1,171,816 B, SHA-256
  `3fd11e328611690bd158d34c4c9cd5ee8d4ea2baef73166827f872268a246eea`,
  matches committed precalib meta; current-pin binary, do NOT remove).
- VM end 18:29:42Z: MemAvailable 452,480 kB, Balloon 6,443,824 kB,
  load 0.38/0.36/0.28, up 14 min, disk 30% (106G avail).

## Parallel light tracks (coordinator re-ran all checkers sequentially: 6/6 rc=0, `coordinator-rerun.txt`)

1. **Audit wave352** (`track1_audit.md`, rc=0): 11 material PASS,
   0 material FAIL, 1 minor FAIL-as-worded (H197 "incumbent pinned
   feda993" — body leaves incumbent unnamed pending run amendment;
   must not be cited as pin at any H197 run), 3 minor
   omission/unverifiable groups (incl. stale second supervision.log
   copy at flitzsound-work/ tail wave341 vs canonical goals log).
2. **H198 preregistered NOT RUN** (`track2_H198.md`, rc=0):
   finite-horizon beam joint exact-size optimisation over incumbent
   leaf-configuration sequence (beam 8, horizon 4, no new syntax,
   decoder unchanged; provably 0 if no config-dependent state crosses
   leaf boundary). Keyword-distinct vs H1–H197 (beam/finite-horizon/
   myopic/joint-exact/DP/trellis 0 hits; title/keyword level only,
   body-audit required before any run). Kill ≤18,082 B / advance
   ≥45,206 B on 90,411,667 B, P(kill)≈78%, no gain claimed.
3. **P141 player scratch** (`track3_P141.patch` +132/−0, 6,784 B,
   3 files, rc=0): Android replace non-breaking spaces (U+00A0) in
   playlist names. Clean-HEAD apply-check rc=0, stacked
   P138→P139→P140→P141 clean in throwaway copy (full P1–P137 not
   re-run). UNCOMPILED static only, not landed. P142 Windows parity
   is natural follow-up.
4. **Fail-open audit `tools/component_decomp_probe.py`** (fresh, absent
   waves333–352 SUMMARYs and supervision.log; `track4_failopen.md`,
   rc=0, 51 PASS): severity LOW (manual screening probe, no CI gate).
   16 fail-open repros at HEAD rc0/plausible TOTAL (vacuous no-args,
   THRESH=nan/inf/2/−5, mono/3ch silently accepted, truncation silent,
   duplicate double-count, sample-rate not threaded). Scratch patch
   +79/−14 apply-check rc=0, refuses all repros rc2/empty stdout,
   valid 44.1 kHz stereo byte-identical (6 configs). NOT landed (F2).
5. **Form-2/ai449 readiness** (`track5_readiness.md`, rc=0): pin
   bf0b415, pin-fill cf02bb3, precalib a1 valid at feda993, binary
   SHA matches meta, lock PID 21606 dead (left in place), no
   calib3/gate stage files (attempt unconsumed), corpus-449
   recomputed 244+87+118=449 (11 manifests, frozen hashes match).
   Sequence: fresh GAP-3 F → PID-dead recheck → lock removal →
   calib3-a1 → extrapolation → gate/topk8 at max(2 GiB, S) →
   GAP-10 A verdict append; checkpointing prohibited in form-2
   stages. Blockers: calib3 RAM/host sole beyond stale-lock step;
   ai449 post-form-2 B1/B2/B3 + I1–I6 incomplete.
6. **CI/hygiene** (`track6_ci.md`, rc=0): as Repo/CI section above.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's
  -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged), revisit only as
  carrier for a passing asset / same-album full-track evidence.
- **No compression gain claimed waves199–353.** Nothing landed wave353.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Silence is not consent.

Note: supervision.log had no wave350/351 lines (verified grep 0/0
before append; track1 checker asserted that pre-backfill state and
was re-run rc=0 before backfilling). Wave350/351 lines backfilled
this wave from their SUMMARY.md files, labelled backfilled, followed
by one wave353 line, all in established format.
