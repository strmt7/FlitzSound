# Wave354 SUMMARY — 2026-12-29 supervision 18:51Z (20:51 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call: 14 samples 30s apart, 18:53:02–18:59:32Z
(`ram_samples.txt`). MemAvailable max 1,253,980 / min 567,392 / last
574,132 kB; **0/14 ≥ 2,097,152 kB floor; longest run 0/5** required.
Balloon 5,734,696 → 6,443,824 kB (full ceiling at last sample; VM had
rebooted ~18:48Z). Floor not lowered. Stale lock + current-pin binary
left in place untouched; nothing landed (freeze F2); no
release/tag/PR/branch. No compression gain claimed waves199–354.

## Repo / CI / VM end state

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1 valid artefacts, pin bf0b415 freeze F2),
  local == origin/main (ls-remote verified track e). Remote only
  `main`, 0 tags, 0 open PRs, gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, headSha verified — not a shard claim).
  Latest 10 runs on main all completed, none queued/in-progress.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock` (5 B,
  contents `21606`, PID dead — recheck immediately before removal at
  calib3 execution) + `inherit-form2-bf0b415` (1,171,816 B, SHA-256
  `3fd11e328611690bd158d34c4c9cd5ee8d4ea2baef73166827f872268a246eea`,
  matches committed precalib meta; current-pin binary, do NOT remove).
- VM end 18:59:41Z: MemAvailable 551,284 kB, Balloon 6,443,824 kB,
  load 3.70/2.13/1.11, disk 30% (106G avail).

## Parallel light tracks (coordinator re-ran all checkers sequentially: 5/5 rc=0, `coordinator-rerun.txt`)

a. **H199 preregistered NOT RUN** (`track_a_h199.md`, rc=0): online
   decoder-derivable isotonic (pool-adjacent-violators) recalibration
   of final bit probability, exact-admitted per leaf, charged 1-bit
   selector. Distinctness: 198 unique H1–H198 titles extracted;
   isotonic/pool-adjacent/PAV 0 title hits (body-audit caveat:
   keyword check only, H51/H99/H100/H101/H194 + incumbent audit
   required before any run, duplicate ⇒ void). Kill ≤18,082 B /
   advance ≥45,206 B on 90,411,667 B, P(kill)≈80%, no gain claimed.
b. **P142 player scratch** (`p142.patch` +149/−0, 8,357 B, 4 Windows
   files, rc=0): Windows parity for P141 NBSP (U+00A0) playlist-name
   handling — gap verified real at HEAD (no NBSP handling either
   platform at HEAD; P141 Android-only). Clean-HEAD apply-check rc=0,
   stacked P141→P142 rc=0 (also P140→P141→P142; full P1–P139 not
   re-run). UNCOMPILED static only, not landed.
c. **Fail-open audit `tools/inherit_form2_checklist_check.py`** (fresh:
   0 hits in wave333–353 SUMMARYs + canonical supervision.log, absent
   wave337 shallow list; `track_c_audit.md`, rc=0): severity LOW
   (false-green CI checklist, ci.yml:129). 3 defect groups, 6 repros
   rc=0 at HEAD where rc=3 expected (critical globals/functions
   deletable if substrings remain in comments; values unchecked —
   GIB=1, COMPILE_FLAGS="-O0" pass; filled CONSTANTS unchecked).
   Scratch patch 5,710 B apply-check rc=0; patched: valid rc=0
   byte-identical, all 6 defects rc=3. Residuals documented.
   NOT landed (F2).
d. **Form-2/ai449 readiness** (`track_d_readiness.md`, rc=0): 6/6 PASS,
   identical to wave353 — pin bf0b415 ancestor, pin-fill cf02bb3
   sole-change, precalib a1 valid at feda993 (5 artefacts, meta
   markers + wrapper SHA re-verified), binary SHA matches meta,
   lock PID 21606 dead (left in place), no calib3/gate/verdict stage
   files (attempt unconsumed), corpus-449 recomputed 244+87+118=449,
   frozen hashes match. Sequence unchanged: fresh GAP-3 F →
   PID-dead recheck → lock removal → calib3-a1 → extrapolation →
   gate/topk8 at max(2 GiB, S) → GAP-10 A verdict append;
   checkpointing prohibited in form-2 stages.
e. **CI/hygiene** (`track_e_ci.md`, rc=0): as Repo/CI section above.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's
  -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged), revisit only as
  carrier for a passing asset / same-album full-track evidence.
- **No compression gain claimed waves199–354.** Nothing landed wave354.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Silence is not consent.
