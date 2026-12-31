# Wave359 SUMMARY — 2026-12-29 supervision 21:21Z (23:21 EET)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed

RAM sampler was first tool call: 14 samples 30s apart,
21:22:40–21:29:10Z (`ram_samples.txt`). MemAvailable max
612,228 / min 512,328 / last 603,732 kB; **0/14 ≥ 2,097,152 kB
floor; longest run 0/5** required. Balloon 6,443,824 kB on all
14 samples and at end check. Floor not lowered. Stale lock +
current-pin binary left untouched; nothing landed (freeze F2);
no release/tag/PR/branch. No compression gain claimed
waves199–359. Calib3-a1 withheld waves321–359.

## Repo / CI / VM end state

- HEAD start = end = `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`
  (wave320 precalib a1 valid artefacts, pin bf0b415 freeze F2),
  local == origin/main (ls-remote verified track e). Remote only
  `main` (HEAD + refs/heads/main), 0 tags local+remote,
  0 open PRs, gh login `strmt7`.
- Exact-head CI run 52431148006 on feda993: completed **SUCCESS**
  (workflow conclusion, headSha verified — not a shard claim).
  Latest 30 runs 30/30 completed; queued=0, in_progress=0,
  none stacked.
- Untracked exactly: `docs/corpus/.inherit-form2-parent.lock`
  (PID 21606 dead, track d re-verified; recheck immediately before
  removal at calib3 execution) + `inherit-form2-bf0b415`
  (1,171,816 B, SHA-256 matches committed precalib meta;
  current-pin binary, do NOT remove).
- VM end 21:33:43Z: MemAvailable 578,188 kB, Balloon 6,443,824 kB,
  load 0.48/0.39/0.27, disk 30% (106G avail), up 35 min.

## Parallel light tracks (coordinator re-ran all checkers sequentially: 5/5 rc=0, `coordinator-rerun.txt`)

a. **H204 preregistered NOT RUN** (`track-a-h204/`, rc=0, 49 PASS
   + ALL PASS): frozen integer normalizing-flow (additive
   affine-coupling) residual-block transform trained offline on
   train-244, latent exact-coded by incumbent stack, exact-admitted
   per leaf, 1-bit selector charged. Distinctness: 203 unique
   H1–H203 titles, none missing; mechanism keywords 0 title hits
   (coupling 2 / latent 1 / even-odd 1 / transform 7 generic,
   addressed); body grep 0 except H200 keyword list. Caveat
   title/keyword-level, body audit of nearest priors required
   pre-run, duplicate ⇒ void. Kill ≤18,082 B / advance ≥45,206 B
   on 90,411,667 B, P(kill)≈87%, no gain claimed.
b. **P147 player scratch** (`track-b-p147/p147.patch` +154/−0,
   7,478 B, 3 Android files, rc=0): remove bidi controls
   U+202A–U+202E/U+2066–U+2069 from playlist names, directional
   marks kept; gap real at HEAD (0 hits apps/, absent prior
   patches, P146 latest prior). Clean-HEAD apply-check rc=0,
   stacked P141→P147 rc=0 (full P1–P140 not re-run).
   UNCOMPILED static only, not landed. Follow-up P148 Windows parity.
c. **Fail-open audit `tools/ai_convert_adapters.py`** (fresh: 0 hits
   in 100 wave300–358 SUMMARY/track-c/audit files; `track-c-audit/`,
   rc=0, PASS_COUNT=7 FAIL_COUNT=0): 8 grouped defects, 13 repro
   cases at HEAD (vacuous empty success, NaN written, trailing vec
   ignored, charge untied to shipped adapter, unchecked qb,
   duplicate JSON keys, newline token injection writing extra
   POOL record, non-atomic truncation clobbering prior output).
   Repros used light stub torch, labelled. Severity LOW (no
   CI/gate/form-2 consumer; docs/NEURAL.md + evaluator only).
   Scratch patch 164 lines apply-check on temp copy, patched bad
   cases fail closed, valid output byte-identical all 4 kinds.
   NOT landed (F2).
d. **Form-2/ai449 readiness** (`track-d-readiness/`, rc=0, 33 PASS):
   all PASS — HEAD==origin/main, pin bf0b415 ancestor (2 commits
   pin..HEAD), pin-fill cf02bb3 sole-change, precalib a1 5 artefacts
   worktree==blob, binary+wrapper SHA match meta, lock PID 21606
   dead (left in place), no calib3/gate/verdict stage files
   (attempt unconsumed), corpus-449 manifest-level 244+87+118=449
   (audio NOT re-hashed). Sequence unchanged: fresh GAP-3 F →
   PID-dead recheck → lock removal → calib3-a1 → extrapolation →
   gate/topk8 at max(2 GiB, S) → GAP-10 A verdict append;
   checkpointing prohibited.
e. **CI/hygiene** (`track-e-ci/`, rc=0): as Repo/CI section above.

## Standing (unchanged, carried, not re-measured this wave)

- Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs
  Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA.
- AI: Mode3/h48 integrated unchanged; corpus-449 gated, untrained.
- Pool/component: closed negative at scale (charged).
- **No compression gain claimed waves199–359.** Nothing landed wave359.

## Pending Greg (unchanged, not repeat-asked, none foreclosed)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation
unrecorded, F7/F1, G3, H13. Silence is not consent.
