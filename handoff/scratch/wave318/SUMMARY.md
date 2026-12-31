# Wave318 summary (2026-12-29, supervision 02:51 EET / 00:51 UTC)

## State start = end (coordinator re-verified)
- HEAD `bf0b415` freeze F2, `main...origin/main`, sole untracked `inherit-form2-ed230ad`, remote only `refs/heads/main` same SHA, 0 open PRs, 0 tags, gh `strmt7`.
- Exact-head CI 52300808810 completed SUCCESS (headSha bf0b415…); latest-3 no stacked/in-progress runs.
- Nothing landed (freeze F2), no release/tag, no attempt consumed, no gain claimed (waves 199–318).

## RAM / pin-fill: WITHHELD
- Sampler literal first call 00:52:07Z; 12 samples 00:52:07–01:03:06Z, MemAvailable max 926,756 kB (44.2% of floor), min 307,772 kB, 0 samples ≥2,097,152 kB, Balloon 5,986,768–6,443,824 kB.
- Deviation owned: first sampler died after 00:54:07Z sample (VM uptime reset: 2:00 at start → 10 min at 01:04Z, i.e. reboot ~00:54Z); coordinator found it dead 01:00Z, restarted with `# RESTART` marker in trace, balloon briefly deflated (MemAvailable 926,756 kB at 01:00:16Z) then re-inflated (717,580 kB, Balloon 6,294,516 kB at END 01:03:06Z). Gap breaks any consecutive run regardless; all samples below floor.
- GAP-3 F criterion (5 consecutive ≥2,097,152 kB) not met; floor not lowered; pin-fill withheld. End VM: MemAvailable 574,212 kB, Balloon 6,425,684 kB, load 0.54/0.72/0.49, disk 30% (106G avail).
- Next sequence unchanged: pin=bf0b415 sole commit → remove stale inherit-form2-ed230ad (C-1, before dry-run) → dry-run → precalib redo → calib3 → extrapolation → gate floor (a) max(2,097,152,S) → GAP-10 A verdict append post-final-stage; fresh confirmation only after below-floor drop between stages. GAP-3 F/GAP-10 A external procedure only, not landed.

## Tracks (coordinator re-ran all 6 checkers sequentially, rc=0 each; coordinator-rerun.txt)
- t1 audit wave317: 17 PASS / 5 FAIL-as-worded / 0 material of 22; new immaterial: RAM "(30 s)" nominal (20×30 s + 1×31 s gap); no number contradicted.
- t2 H112 preregistered, not run: final-cascade tap-weight signed-mass coherence (S/A) bucket logit offset; kill ≤18,082 B, advance ≥45,206 B, P(advance) ~2%, modal kill, 84/84. No gain.
- t3 P109 Windows rotate playlist paths: +142/−0, 7,591 B, clean HEAD + stacked P1–P108 (108/108) apply rc0, 22/22, uncompiled, no hardware claim. Players scratch P1–P109.
- t4 tools/gen_mode3_tables.py fail-open: 44 malformed at HEAD (22 rc0 incl. GELU LUT never formula-checked, output aliasing, 6 rc0 under python -O; 22 traceback/partial-write); scratch patch refuses rc2 empty-stdout, valid 2/2 byte-identical, 93/93, apply rc0, frozen 449 244/87/118 unchanged.
- t5 form-2 clock/time discontinuity rehearsal (synthetic, new mode): 18/18; gaps W318-1..5, main: suspend invisible to CLOCK_MONOTONIC can produce binding verdict on false admission precondition (bits sound, precondition not); assumptions not decisions.
- t6 external GAP-3F/GAP-10A/gate-floor checker: synthetic 114 + real 16 = 130/130 incl. final wave318 (waited END); real waves303–318 all REFUSE, wave318 n=12 max 926,756 kB.

## Standing by name
- AI: Mode 3 / h48 unchanged; corpus-449 gated, untrained.
- Pool: pooled compression closed negative at scale (unchanged).
- Component: no new measured result.
- Held-out 33/33 unchanged: 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG max — NOT SOTA.

## Blockers (not repeat-asked)
RAM/host sizing (sole pin-fill blocker), pin-mechanics confirmation unrecorded, F7/F1, G3, H13.
