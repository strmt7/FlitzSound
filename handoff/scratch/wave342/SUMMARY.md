# Wave342 — calib3-a1 WITHHELD, GAP-3 F not met

Supervision 2026-12-29 14:51 EET / 12:51 UTC. RAM sampler was first tool call:
10 samples x30s 12:52:12–12:56:42Z (ram_samples.txt). MemAvailable max
603,776 kB (sample 5), min 494,128 kB, last 512,672 kB, 0/10 >= floor
2,097,152 kB, longest run 0/5. Balloon constant 6,443,824 kB all samples.
GAP-3 F (5 consecutive 30s >=2,097,152 kB) NOT met: calib3-a1 withheld,
no attempt consumed, floor not lowered, lock+binary left in place,
nothing landed, no compression gain claimed (none waves199-342).

HEAD start=end feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 = origin/main;
remote only refs/heads/main; no PRs (gh pr list empty), no tags;
gh logged in as strmt7. Exact-head CI run 52431148006 completed SUCCESS
on feda993 (verified via gh run list; not a shard claim). Untracked only
inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock (PID 21606).
End check ~13:02Z: MemAvailable 614,428 kB, balloon 6,443,824 kB,
load 0.77/0.51/0.28, disk 106G free.

Held-out standing unchanged (not re-measured): 33/33, 90,411,667 B,
-5.36% vs FLAC-8, -0.99% vs Monkey's, +1.15% vs OptimFROG max, NOT SOTA.
AI: Mode3/h48 integrated (standing); corpus-449 gated, untrained.
Pool/component: closed negative at scale (standing, earlier waves);
wave342 track2 is a new H187 preregistration only, not a pool rerun.

Tracks (scratch only, coordinator re-ran all 6 checkers sequentially, all rc0,
logs trackN_recheck.log):
1. Wave341 audit: load-bearing claims pass; 6 minor fail-as-worded items
   (see track1/REPORT.md, incl. proxy-gate direction, omitted H15 conditions,
   schematic invocation parenthetical, pool/component parenthetical).
2. H187 preregistered NOT RUN: per-leaf time-mirror (palindromic) residual
   pair decomposition, selector charged; kill <=18,082 B / advance
   >=45,206 B on 90,411,667 B proxy. H1-H186 chain verified.
3. P130 scratch player patch (Windows replace underscores in playlist
   names, parity with P129 Android), +138/-0, apply/static checked,
   uncompiled, land post-form-2 only.
4. ai449 adversarial re-test of wave341/track5 refreshed patch: 45/45 held,
   EXPECT_CUMULATIVE rounds 0-5 gap closed; NEW gap found: duplicate
   canonical round without splits block poisons anchored/delta cumulative
   checks (reproduced rc0 acceptance) — scratch only, not landed.
5. Core static audit, new defect class: quadratic front-erase in
   StreamDecoder/StreamEncoder buffers (analytic ~167.7 GB memmove model
   for 100 MiB whole-file feed); scratch offset-cursor patch apply-checked,
   uncompiled, not landed, output bytes unchanged by design.
6. calib3-a1 readiness re-verified read-only: invocation sequence, splits387
   + staged-dumps hashes match wave341, lock PID 21606 dead, binary hash
   matches; sole blockers GAP-3 F RAM + stale-lock removal at run time.

Pending Greg decisions (named only, not decided): RAM/host sizing,
pin-mechanics confirmation unrecorded, F7/F1, G3 freeze, H13 threshold.
