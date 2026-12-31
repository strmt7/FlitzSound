# Wave372 — 2026-12-30 05:51 EET / 03:51 UTC supervision

## Headline
calib3-a1 **WITHHELD** — GAP-3 F not met, no attempt consumed, floor not lowered, nothing landed, no release/tag.

## RAM sampler (first tool call)
14 samples 03:52:28–03:58:58Z every 30s (`ram_samples.txt`): max 1,379,112 kB, min 735,248 kB, last 735,248 kB, 0/14 ≥2,097,152 kB, longest consecutive ≥floor 0/5 required. Balloon 5,597,564→6,324,348 kB. GAP-3 F (5 consecutive ≥2,097,152) not met, so stale lock (PID 21606, verified dead rc1) and inherit-form2-bf0b415 binary left in place untouched.

## Repo / CI / VM (end)
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 local==origin/main==live remote; remote only main (+HEAD); 0 open PRs, 0 tags; exact-head CI run 52431148006 completed/success for feda993 (coordinator direct gh check). Status: only untracked docs/corpus/.inherit-form2-parent.lock + inherit-form2-bf0b415. VM end 03:59:19Z: MemAvailable 687,232 kB, Balloon 6,358,608 kB, load 0.19/0.34/0.21, disk 30%, up 10 min.

## Tracks (coordinator re-ran wave371 checkers sequentially: rc0/0/0; P156 apply-check rc0)
- T1 audit371: 14 PASS / 0 FAIL-as-worded / 5 unverifiable (19 checks), no material/minor discrepancy. Checkers T1/T2/T3 rc0/0/0 in-lane and coordinator rerun.
- T2 H217 preregistered, NOT RUN, no gain claimed: per-leaf/channel (time × bitplane) residual-magnitude-bit quadtree of homogeneous rectangles + raw sign stream, charged selector/plane-count/node codes, exact-admitted fallback; non-duplication keyword/title-level (quadtree/octree/Morton/Z-order/significance-map 0 prior files), body audit of nearest priors required before any run, duplicate voids. Kill ≤18,082 B / advance ≥45,206 B on 90,411,667 B denominator.
- T3 P156 Windows scratch patch, uncompiled, not landed: replace U+000B/U+000C/U+0085 in playlist names with one plain space each (Windows parity for P155); 197 lines/8,467 B/4 files/+139−0; apply-check vs HEAD alone rc0 (coordinator rerun); stacked on P154 rc1 (shared anchors, documented, not claimed — re-anchoring needed at landing in numeric order). Python semantics simulation only, not a C# run.

## Carried state
Held-out 33/33: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA. No compression gain claimed waves199–372. AI Mode3/h48 integrated earlier; corpus-449 gated/untrained; pool/component closed-negative at scale, H217 prereg-only.

## Blockers / pending Greg decisions (silence ≠ consent, none foreclosed)
RAM/host (sole calib3-a1 blocker: balloon inflation keeps MemAvailable below 2 GiB floor), pin-mechanics confirmation unrecorded, F7/F1, G3, H13. Next: on fresh GAP-3 F, remove stale lock after PID-dead recheck → calib3-a1 per runbook → extrapolation → gate (floor max(2,097,152,S), fresh confirmation after below-floor drop) → GAP-10 A verdict append.
