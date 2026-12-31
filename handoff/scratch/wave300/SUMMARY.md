# Wave300 summary — pin-fill WITHHELD (balloon full), freeze F2 intact

## Verified start=end (coordinator re-verified)
HEAD bf0b415d3773694bb26424dfb64a84d363b03212 (freeze F2),
main...origin/main, remote only refs/heads/main same SHA, 0 open PRs,
0 tags, gh strmt7, sole untracked inherit-form2-ed230ad kept.
Exact-head CI run 52300808810 on bf0b415: completed SUCCESS.
Disk 106G free/150G at start. Nothing landed, no release/tag.

## RAM / pin-fill withheld (correct, not a stall)
Sampler every 30s 15:23:52–15:39:22Z (ram_samples.txt): 32 samples,
MemAvailable 388,416–580,364 kB, 0 samples >= 2,097,152 kB floor,
Balloon 6,443,824 kB (full) except brief 6,247,216–6,403,888 kB dip
15:25:52–15:27:52Z. Sustained criterion: GAP-3 duration still
undefined, wrapper checks instantaneous per invocation (wave299/300
track6); no sample even reached floor, so criterion moot. Floor not
lowered, no attempt consumed, freeze F2 intact. Next when RAM
sustains: pin-fill sole commit pin=bf0b415 -> remove old binary C-1
-> dry-run -> precalib redo -> calib3 -> gate.

## Tracks (coordinator re-ran all 6 checkers, all rc0)
- t1 audit wave299: 23/31 PASS, 8 FAIL as worded (minor/bookkeeping;
  incl. wave299 t6 claimed 40/40 actually 39/39, untraced RAM figures,
  stale signsign-veto wording). No material claim overturned.
- t2 GAP-10 follow-up 39/39: verdict-record skeleton common to A/B,
  11-state timing/whitelist table, per-option executor checks (A/B
  decision cannot be recorded in-repo post-pin-fill; stale
  inherit-form2-ed230ad not allowlisted under pin7 bf0b415, remove
  before dry-run). Nothing implemented, no option chosen.
- t3 H94 residual first-difference entropy lane preregistered NOT
  run, 39/39, kill <=18,082B / advance >=45,206B, P(advance) ~3%,
  no gain claimed.
- t4 P91 Windows prune-missing-playlist-tracks scratch patch
  +222/-0, 10,758B, 22/22, clean + full P1-P90 stacked apply-check
  rc0 (coordinator re-run), uncompiled, post-form-2.
- t5 ai449 row-check directive-allowlist hardening +24/-3,
  reproduced 4/4 (arbitrary #include/#pragma, %: digraph define
  accepted), patched copy refuses all 4, boundary + real header
  accepted, self-test 2 accepts/26 refusals, apply-check rc0,
  frozen 449 244/87/118 unchanged, uncompiled. 14/14.
- t6 precalib-readiness 45/45: pin-fill one-line diff simulated,
  whitelist/C-1/fail-closed re-verified, GAP-7 hashes recomputed
  (not stat-only), GAP-10 open. Wrapper not run. Own wording flaw:
  checker still labels signsign veto open — stale vs Greg's
  2026-12-28 acceptance; not carried as pending.

Held-out 33/33 90,411,667B -5.36% FLAC-8, -0.99% Monkey's,
+1.15% OptimFROG-max, NOT SOTA. AI Mode3/h48 unchanged,
corpus-449 gated untrained, pool/component closed negative.
No gain claimed waves 199-300, no release/tag. Pending Greg:
RAM/host sizing (sole pin-fill blocker), GAP-10 A/B/C (C only
before pin-fill), pin-mechanics confirmation unrecorded,
F7/F1, G3 freeze, H13 threshold.
