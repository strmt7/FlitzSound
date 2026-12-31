# Wave330 coordinator summary (2026-12-29 ~09:13 EET, Greg status prod)

## Headline
Calib3-a1 WITHHELD — GAP-3 F fresh confirmation not met. Nothing landed,
floor not lowered, no attempt consumed, no compression gain claimed
(waves 199–330), no release/tag/PR/branch. Swarm active: coordinator +
6 parallel light tracks, all checkers re-run by coordinator rc0
(track*/coordinator-rerun.txt). Not stalling on agent side; sole blocker
is host balloon/RAM.

## RAM trace (sampler = first tool call)
16 samples 30 s apart, 07:13:07–07:20:38Z (ram_samples.txt).
MemAvailable max 1,239,368 kB (59.1% of 2,097,152 kB floor, sample 1),
min 724,324 kB, 0/16 >= floor, longest run 0/5. Balloon re-inflating
5,536,128 -> 6,141,408 kB during trace (6,215,588 kB at end check,
MemAvailable 640,756 kB). GAP-3 F (5 consecutive >= floor) NOT met;
calib3-a1 not executed, stale lock left in place. Owned: sampler stop
via pkill matched coordinator's own shell (sigterm); sampler confirmed
dead, end marker appended labelled as such.

## Verified state start=end
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 pin-fill cf02bb3
pin=bf0b415 freeze F2 + precalib a1 valid artefacts), main...origin/main,
remote only refs/heads/main same SHA (ls-remote), untracked only
inherit-form2-bf0b415 (keep) + docs/corpus/.inherit-form2-parent.lock
(stale, PID 21606 dead at track5 check; remove only at execution after
PID-dead recheck). Exact-head CI 52431148006 on feda993 completed
SUCCESS 50/50 (carried, verified wave321; not re-queried this wave, no
new head). Disk 106G free / 30% used.

## Tracks (scratch only, coordinator re-ran all 6 checkers rc0)
- t1 audit wave329: 13 PASS / 4 FAIL-as-worded / 0 material / 1 GAP of
  18; RAM re-parsed exact, headline consistent.
- t2 H151–H154 preregistered NOT RUN (reverb-tail comb/allpass
  component generation; chroma-bucket entropy context; mains-hum
  harmonic subtraction; onset-anchored leaf boundaries), duplicate-
  checked vs H1–H150 registry, kill <=18,082B / advance >=45,206B vs
  e8 pre-h48 incumbent 90,411,667B, no gain claimed.
- t3 P119 Windows remove-duplicate-playlists scratch +154/-0, clean +
  stacked P1–P118 apply rc0, 23/23, uncompiled, post-form-2.
- t4 tools/check_16kb_alignment.py fail-open reproduced 10/10, scratch
  patch refuses 10/10, valid byte-identical 7/7, corrupt clean-refused
  2/2; frozen 449 244/87/118 unchanged.
- t5 form-2 readiness 29 PASS / 0 FAIL: pin bf0b415, precalib a1 valid,
  no calib3 stage files, lock PID dead, binary SHA matches meta,
  exact calib3-a1 sequence quoted. RAM sole gate.
- t6 GAP-3 F checker on real traces: wave320 MET (max 6,113,676 kB),
  waves 303–319, 321–326, 328–330 REFUSE (wave330 final: 16 samples,
  max 1,239,368 kB, longest run 0); wave327 no trace.

## Standing
AI Mode3/h48 unchanged, corpus-449 gated untrained, pooled closed
negative at scale, component/pattern/small-AI preregistration only,
players P1–P119 scratch uncompiled. Held-out 33/33 carried, not
re-measured: 90,411,667B, -5.36% FLAC-8, -0.99% Monkey's, +1.15%
OptimFROG max, NOT SOTA. Pending Greg (not repeat-asked, silence !=
consent): RAM/host sizing (sole calib3 blocker), pin-mechanics
confirmation unrecorded, F7/F1, G3, H13. Next: fresh 5x30s >=2,097,152
kB -> PID-dead recheck, remove stale lock only -> calib3-a1 ->
extrapolation -> gate max(2 GiB,S) -> GAP-10 A verdict append.
