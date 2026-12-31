# Wave317 summary (2026-12-29, supervision 02:21 EET / 00:21 UTC)

## State start = end (coordinator re-verified)
- HEAD `bf0b415` freeze F2, `main...origin/main`, sole untracked `inherit-form2-ed230ad`, remote only `refs/heads/main` same SHA, 0 open PRs, 0 tags, gh `strmt7`.
- Exact-head CI 52300808810 completed SUCCESS (headSha bf0b415…); latest-5 no stacked/in-progress runs.
- Nothing landed (freeze F2), no release/tag, no attempt consumed, no gain claimed (waves 199–317).

## RAM / pin-fill: WITHHELD
- Sampler literal first call; 22 samples 00:22:25–00:32:56Z (30 s, final sample carries END), MemAvailable max 384,652 kB (18.3% of floor), min 298,636 kB, Balloon 6,443,824 kB ceiling every sample, 0 samples ≥2,097,152 kB.
- GAP-3 F criterion (5 consecutive ≥2,097,152 kB) not met; floor not lowered; pin-fill withheld. End VM: MemAvailable 356,604 kB, load 0.34/0.28/0.24, disk 30%.
- Next sequence unchanged: pin=bf0b415 sole commit → remove stale inherit-form2-ed230ad (C-1, before dry-run) → dry-run → precalib redo → calib3 → extrapolation → gate floor (a) max(2,097,152,S) → GAP-10 A verdict append post-final-stage; fresh confirmation only after below-floor drop between stages.

## Tracks (coordinator re-ran all 6 checkers sequentially, rc=0 each; coordinator-rerun.txt)
- t1 audit wave316: 17 PASS / 4 FAIL-as-worded / 0 material of 21; no number contradicted.
- t2 H111 preregistered, not run: final-cascade even-lag vs odd-lag tap-weight mass imbalance bucket logit offset; kill ≤18,082 B, advance ≥45,206 B, P(advance) ~2%, modal kill, 122/122. No gain.
- t3 P108 Android rotate playlist tracks: +107/−0, 5,546 B, clean HEAD + stacked P1–P107 (107/107) apply rc0, 22/22, uncompiled, no hardware claim. Players scratch P1–P108.
- t4 tools/rotation_proxy_probe.py fail-open: 17/17 malformed rc0 at HEAD reproduced (+6 traceback cases); scratch patch refuses rc2 empty-stdout, valid 9/9 byte-identical, 38/38, apply rc0, frozen 449 244/87/118 unchanged.
- t5 form-2 signal-interruption mid-stage rehearsal (synthetic, new mode): 24/24; no scenario produced a valid verdict, but group-SIGINT/SIGHUP/parent-SIGTERM leave no-meta/stale-lock/orphans; gaps W317-1..8, assumptions not decisions.
- t6 external GAP-3F/GAP-10A/gate-floor checker: synthetic 111/111 + real 15 = 126/126 incl. final wave317 (waited END); real waves303–317 all REFUSE, wave317 n=22 max 384,652 kB.

## Standing by name
- AI: Mode 3 / h48 unchanged; corpus-449 gated, untrained.
- Pool: pooled compression closed negative at scale (unchanged).
- Component: no new measured result.
- Held-out 33/33 unchanged: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG max — NOT SOTA.

## Blockers (not repeat-asked)
RAM/host sizing (sole pin-fill blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
