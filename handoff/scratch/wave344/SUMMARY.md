# Wave344 SUMMARY (2026-12-29, supervision 13:51Z)

## Headline: calib3-a1 WITHHELD — GAP-3 F not met, no attempt consumed, floor not lowered
RAM sampler was first tool call: 12 samples 30s apart 13:52:08–13:57:38Z in ram_samples.txt.
MemAvailable kB: 806520,792220,746772,682368,617820,588612,578324,580424,575732,575284,570588,574960.
Max 806,520 (sample1), last 574,960, longest run >=2,097,152 kB = 0/5, max 1,290,632 kB below floor.
Balloon 6,207,192→6,443,824 kB (plateau from sample7); end check 14:08Z MemAvailable 546,148 kB, Balloon 6,443,824 kB, load 0.41, workspace disk 106G free, VM up 24 min. Lock (PID 21606 dead) + binary left in place, no stale-lock removal, calib3/wrapper/gate not invoked.

## Repo / CI
HEAD start=end feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 = origin/main, remote only refs/heads/main, 0 PRs, 0 tags, untracked only inherit-form2-bf0b415 + docs/corpus/.inherit-form2-parent.lock. Exact-head CI 52431148006 completed SUCCESS on feda993 (no stacked/new runs). Nothing landed/committed this wave (freeze F2).

## Tracks (coordinator sequential recheck 14:07Z, all rc=0; logs trackN_recheck.log)
1. Audit wave343: no FAIL, 25/25 PASS re-derived; unverifiable items listed (coordinator rc/order, CI, sampler-first, standing carried). rc0.
2. H189 preregistered NOT RUN: per-leaf charged stride-class phase-major residual reordering (stride {3,5,7,11}), kill <=18,082 B / advance >=45,206 B on 90,411,667 B; H1-H188 continuity verified. rc0.
3. P132 scratch Windows replace-hyphens playlist names, +144/-0, 8122 B, apply/static checked (clean + stacked after P131), uncompiled, post-form-2 only. rc0.
4. pydecoder conformance-manifest validation scratch fix (stacks after wave338), adversarial 35/35; scratch only. rc0.
5. Adversarial review wave343/track4 duplicate-canonical-round: FLAWED minor/bounded, core sound, no bypass/false refusal; alias-spelling + clean-refusal + stale docstring flaws to fix/ratify before landing. rc0 (30/30).
6. calib3-a1 readiness read-only: invocation/hashes/lock PID 21606 dead/binary verified, no drift; NOT READY solely GAP-3 RAM + run-time stale-lock removal. rc0.

## Standing (named, unchanged)
No compression gain claimed (none waves199-344). Held-out 33: 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs Monkey's, +1.15% vs OptimFROG — not SOTA. AI: Mode3/h48 integrated as before, corpus-449 frozen untrained gated. Pool/library/component closed at scale as before. Players: P132 scratch only, uncompiled, post-form-2. Pending Greg decisions named only: RAM/host, pin-mechanics confirmation, F7/F1, G3, H13. No release/tag/PR/branch.
