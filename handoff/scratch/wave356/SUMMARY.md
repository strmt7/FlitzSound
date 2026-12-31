# Wave356 SUMMARY — 2026-12-29 supervision 19:51Z (21:51 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call: 14 samples 30s apart, 19:52:30–19:59:00Z
(`ram_samples.txt`). MemAvailable max 1,826,344 / min 799,040 / last
799,040 kB, monotonically decaying (one +81,304 kB uptick sample 11);
**0/14 ≥ 2,097,152 kB floor; longest run 0/5** required. Balloon
5,126,548 → 6,191,404 kB during sampling, full 6,443,824 kB by end
(re-inflating after ~19:50Z reboot; parent snapshot 2,028,328 kB just
below floor was already decaying). Floor not lowered. Stale lock +
current-pin binary left in place untouched; nothing landed (freeze F2);
no release/tag/PR/branch. No compression gain claimed waves199–356.

## Repo / CI / VM end state

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1 valid artefacts, pin bf0b415 freeze F2),
  local == origin/main (ls-remote verified track e). Remote only
  `main`, 0 tags, 0 open PRs, gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, headSha verified — not a shard claim; 50/50 jobs).
  Latest 20 runs all completed, none queued/in-progress/stacked.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock` (5 B,
  contents `21606`, PID dead — recheck immediately before removal at
  calib3 execution) + `inherit-form2-bf0b415` (1,171,816 B, SHA-256
  `3fd11e328611690bd158d34c4c9cd5ee8d4ea2baef73166827f872268a246eea`,
  matches committed precalib meta; current-pin binary, do NOT remove).
- VM end 20:05:59Z: MemAvailable 505,456 kB, Balloon 6,443,824 kB
  (full), load 0.27/0.32/0.25, disk 30% (106G avail), up 15 min, 4 cores.

## Parallel light tracks (coordinator re-ran all checkers sequentially: 5/5 rc=0, `coordinator-rerun.txt`)

a. **H201 preregistered NOT RUN** (`track_a_h201.md`, rc=0): frozen
   gradient-boosted regression-tree predictor correction from
   decoder-derivable lagged-difference features, exact-admitted per leaf,
   charged 1-bit selector, fixed-point decode, no adaptation/transmitted
   params. Distinctness: 200 unique H1–H200 titles, 7 keywords
   (gradient-boosted/boosted/decision-tree/random-forest etc.) 0 title
   hits; body-audit caveat before any run, duplicate ⇒ void.
   Kill ≤18,082 B / advance ≥45,206 B on 90,411,667 B, P(kill)≈82%,
   no gain claimed.
b. **P144 player scratch** (`p144.patch` +167/−0, 9,228 B, 4 Windows
   files, rc=0): Windows parity for P143 — replace other Unicode spaces
   (Zs except space/NBSP) in playlist names; gap verified real at HEAD
   (0 hits apps/, absent prior patches except Android P143).
   Clean-HEAD apply-check rc=0, stacked P141→P142→P143→P144 rc=0
   (full P1–P140 not re-run). UNCOMPILED static only, not landed.
c. **Fail-open audit `tools/pool_container.py`** (fresh: 0 hits in
   wave300–355 SUMMARYs; `track_c_audit.md`, rc=0): 11 repros DEFECT at
   HEAD → OK patched (unhashed gap bytes, overlapping payloads, duplicate
   track names, standalone_len lie, negative-overhead admission bypass,
   silent ghost-remove, manifest-hash newline collision, reserved-field/
   pin/pool_id/CLI-arity laxities). Scratch patch +135/−18 apply-check
   rc=0; selftest PASS HEAD and patched (identical archive stats).
   NOT landed (F2).
d. **Form-2/ai449 readiness** (`track_d_readiness.md`, rc=0): 6/6 PASS,
   identical to wave355 — pin bf0b415 ancestor, pin-fill cf02bb3
   sole-change (1 file 1+/1-), precalib a1 valid at feda993 (5 artefacts,
   meta markers + wrapper SHA re-verified), binary SHA matches meta,
   lock PID 21606 dead (left in place), no calib3/gate/verdict stage
   files (attempt unconsumed), corpus-449 recomputed 244+87+118=449,
   frozen hashes match. Sequence unchanged: fresh GAP-3 F → PID-dead
   recheck → lock removal → calib3-a1 → extrapolation → gate/topk8 at
   max(2 GiB, S) → GAP-10 A verdict append; checkpointing prohibited.
e. **CI/hygiene** (`track_e_ci.md`, rc=0 on coordinator re-run; track
   agent itself did not run checker): as Repo/CI section above.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's
  -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged), revisit only as
  carrier for a passing asset / same-album full-track evidence.
- **No compression gain claimed waves199–356.** Nothing landed wave356.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Silence is not consent.
