# Wave370 coordinator summary — 2026-12-30 02:52Z start (04:51 EET supervision)

## RAM / GAP-3 F / calib3-a1
- First tool call: RAM sampler, 14 samples every 30s, 02:52:20–02:58:51Z, `ram_samples.txt`.
- MemAvailable max 1,174,688 kB (sample1), min/last 489,996 kB, 0/14 >=2,097,152 kB, longest run 0/5. Balloon 5,759,456 -> 6,443,824 kB (full).
- GAP-3 F NOT met; floor not lowered. calib3-a1 WITHHELD, no attempt consumed, no held-out read, no gate/topk8.
- Untracked stale lock `docs/corpus/.inherit-form2-parent.lock` (contents 21606, PID dead verified) + `inherit-form2-bf0b415` binary left untouched.

## Git / CI
- HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 local == origin/main == live remote; remote only branch main (ls-remote also lists HEAD same SHA); 0 open PRs, 0 tags; status only the 2 untracked form-2 files above.
- Exact-head CI run 52431148006 completed / success, headSha exact match. Nothing landed (freeze F2), no release/tag.

## Tracks (scratch only, coordinator re-ran checkers sequentially rc0/0/0)
- T1 audit wave369: 16 PASS / 0 material FAIL-as-worded / 6 unverifiable / 3 minor (25 checks); checker 19/19 rc0. `track1_audit/AUDIT.md`
- T2 H215 delay-embedding nearest-neighbour residual-correction preregistration NOT RUN, distinct from H213/H214 etc.; kill <=18,082 B / advance >=45,206 B on carried 90,411,667 B; train244/val87/heldout118 untouched; checker 43 PASS rc0. `track2_h215/H215_PREREG.md`
- T3 P154 Windows tab-in-playlist-names parity patch, 174 lines/7,520 B/4 files/+116-0, git apply --check vs HEAD alone rc0, uncompiled, not landed; checker 20/20 rc0. `track3_p154/P154.patch`

## Named tracks / standing
- AI: Mode3/h48 integrated earlier; corpus-449 gated, untrained. No training this wave.
- Pool/component: closed negative; H215 preregistration only, no gain claimed.
- Held-out carried (not re-measured): 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs Monkey's, +1.15% vs OptimFROG-max — NOT SOTA. No compression gain claimed waves 199-370.
- Pending Greg (not foreclosed, not repeat-asked): RAM/host, pin-mechanics unrecorded, F7/F1, G3, H13.

## VM end
- 02:59Z up 11 min, load 0.12/0.46/0.34, MemAvailable 495,960 kB, Balloon 6,443,824 kB, disk 30% (44G/150G).
