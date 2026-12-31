# Wave331 summary — calib3-a1 WITHHELD, GAP-3 F not met (2026-12-29 07:21Z supervision)

**Headline:** calib3-a1 WITHHELD — GAP-3 F fresh confirmation not met, floor not
lowered, nothing landed, no attempt consumed, stale lock left in place, no
compression gain claimed (waves 199–331). Form-2 remains protocol-ready,
blocked solely on RAM/host balloon. Six light parallel tracks completed;
coordinator re-ran all 6 checkers sequentially: t1–t5 rc0, t6 rc1 by design
(see below).

## RAM trace (sampler = first tool call)

24 samples, 30 s apart, 07:23:15–07:34:46Z (`ram_samples.txt`, SAMPLER_DONE):
MemAvailable max 465,236 kB (22.2% of 2,097,152 kB floor, last sample),
min 377,680 kB, first 462,400 kB, **0/24 ≥ floor, longest run 0/5** —
GAP-3 F (5 consecutive ≥2,097,152 kB) NOT met; gate floor 2 GiB (Greg choice
a) also not met. Balloon 6,402,892 → 6,443,824 kB (full, constant after
sample 2). End check 07:35:45Z: MemAvailable 474,784 kB, Balloon 6,443,824 kB,
load 0.52/0.25/0.30, up 26 min, disk 106G avail / 30% used (~/workspace).

## Verified start = end (coordinator, re-queried at end)

HEAD `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616` (wave320 precalib a1 valid;
parent cf02bb3 pin-fill pin=bf0b415 freeze F2), `main...origin/main`, remote
only `refs/heads/main` same SHA (ls-remote, no tags), 0 open PRs, exact-head
CI run 52431148006 on feda993 completed SUCCESS (re-queried, not shard-based),
untracked only `inherit-form2-bf0b415` + `docs/corpus/.inherit-form2-parent.lock`
(stale, left in place — removal only at calib execution after PID-dead
recheck). Nothing landed; all wave331 work scratch-only under
`~/workspace/flitzsound-work/wave331/` (freeze discipline).

## Tracks (coordinator checker re-runs sequential, outputs in track*/coordinator-rerun.txt)

- **t1 wave330 audit: 11 PASS / 3 FAIL-as-worded / 0 material / 1 GAP of 15**,
  checker rc0 (17/17). Wave330 RAM re-parsed: 16 samples, max 1,239,368 kB,
  0/16 ≥ floor, GAP-3 F correctly not met. FAIL-as-worded: (1) wave330
  SUMMARY RAM min stated 724,324 kB, trace min is 666,068 kB (non-material);
  (2) end-check/disk figures SUMMARY-only, unverifiable not contradicted;
  (3) coordinator rc0/sampler-order unrecorded (t1 re-ran all 6 wave330
  checkers itself: all rc0). GAP: held-out/CI/AI/pending items carried,
  worded as such.
- **t2 H155–H158 preregistered NOT RUN**, checker rc0, duplicate-checked vs
  H1–H154 registry, kill ≤18,082 B / advance ≥45,206 B vs e8 incumbent
  90,411,667 B, no gain claimed: H155 component-decomposition per-leaf
  reversible integer pair-rotation; H156 pattern-library within-file refrain
  segment-copy; H157 small-AI tiny trained decoder-derivable predictor-order
  selector; H158 pooled/library same-album session-parameter pool (explicit
  revisit condition; pooled closed negative at scale). Real licence-verified
  data only (corpus-449 244/87/118).
- **t3 P120 player scratch**, checker rc0 24/24: Android merge same-name
  playlists, patch +119/−0, stacked apply-check P1–P119 (119/119) + P120 rc0
  and clean-HEAD rc0, uncompiled, post-form-2, honest labelling (no hardware
  claim; bit-perfect only on exact PCM match).
- **t4 fail-open audit `tools/gen_mode3_tables.py`** (different from wave330
  t4), checker rc0: 14/14 fail-opens reproduced in original (exit 0 on
  malformed bundle/MLP), scratch patch +184/−40 refuses 14/14, valid
  byte-identical 3/3, corrupt clean-refused 11/11, shipped tables pass new
  checks, corpus-449 244/87/118 unchanged. Patch NOT landed (freeze).
- **t5 form-2 readiness: 36 PASS / 0 FAIL**, checker rc0: pin bf0b415
  ancestor, pin-fill sole file/line, precalib a1 5 artefacts exact SHA/size,
  attempt_valid=true, no calib3 stage files (a1 unconsumed), lock PID 21606
  dead (`/proc/21606` absent; left in place, re-confirm before removal),
  binary SHA-256 3fd11e32…6eea = precalib meta exactly. Exact calib3-a1
  sequence reproduced in track5 REPORT from protocol + wave330 t5.
- **t6 GAP-3 F checker over real traces: rc1 by design — MATERIAL scope
  correction.** 125 traces parsed (waves 206–331), 0 parse errors, wave288 no
  trace. MET waves are **294 and 320**, not 320 only: wave294 genuine
  (n=121, max 6,848,776 kB, longest run 27; 2026-12-28 deflation window).
  Scoped post-294, wave320 is the only MET. Wave331 final: n=24,
  max 465,236 kB, run 0, NOT MET. Expectation not silently narrowed.

## Standing (carried, not re-measured)

Held-out 33/33 e8: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's,
+1.15% vs OptimFROG max — NOT SOTA. AI: Mode-3/h48 integrated previously,
corpus-449 untrained/gated, H155–H158 now preregistered NOT RUN.
Pool/component/pattern: pooled closed negative at scale (H158 revisit
condition stated); component/pattern lanes H155/H156 preregistered.
Players P1–P120 scratch stacked, uncompiled, post-form-2.

## Pending Greg decisions (not repeat-asked; silence ≠ consent)

RAM/host sizing (sole calib3 blocker), pin-mechanics confirmation unrecorded,
F7/F1, G3, H13. None foreclosed this wave.
