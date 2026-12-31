# Wave321 coordinator summary (2026-12-29 02:51 UTC supervision)

## Verified state start=end
HEAD feda993dc2e9fc0e1ce8a2272715bea4aaf4f616 (wave320 precalib a1 valid
artefacts, pin bf0b415 freeze F2), parent cf02bb3 pin-fill sole commit,
main...origin/main, remote only refs/heads/main same SHA, 0 tags, 0 open
PRs, gh strmt7. Exact-head CI run 52431148006 on feda993 completed
SUCCESS 50/50; cf02bb3 run cancelled (superseded), never claimed green.
Untracked only: inherit-form2-bf0b415 binary (1,171,816 B, SHA-256
3fd11e32... matches precalib-a1 meta binary_sha256) +
docs/corpus/.inherit-form2-parent.lock (5 B, PID 21606). Disk 106G free.
Nothing landed this wave; no release/tag.

## RAM trace
Sampler first tool call 02:55:00Z, 22 samples 30 s apart to 03:05:30Z,
END marker appended. MemAvailable max 1,536,332 kB, min 437,812 kB,
0 samples >= 2,097,152 kB floor; Balloon re-inflated 5,359,620 ->
6,443,824 kB ceiling. GAP-3 F fresh confirmation (below-floor drop
between precalib and calib stages) owed and NOT met.

## calib3 interrupted-attempt disposition (protocol determination)
Coordinator + independent cross-check (crosscheck_calib3.md) agree:
- Attempt NOT consumed. Consumption trigger is stage-file creation
  (docs/INHERIT_FORM2_PROTOCOL.md:466-469, 519-523, 662-665; wrapper
  tools/inherit_form2_wrapper.py:2129-2131 exit 4 = no files/no suffix,
  2814-2821). Crash clause covers crash *after any stage file*
  (PROTOCOL:771-774); no calib3 stage file exists. Per-leaf is created
  O_EXCL before probe start (PROTOCOL:655-659; wrapper:2700) — absent,
  so probe never started; validator/floors are pre-invocation
  (PROTOCOL:709-710, 782-785).
- Rerun permitted as calib3-a1 (same suffix: PROTOCOL:420-425;
  derive_attempt max+1 wrapper:2180-2192, zero calib3 files => a1).
  No new attempt number, no new pin, no Greg decision required by repo
  text. Invalid attempts never block retry; only valid binds
  (wrapper:2509-2516).
- Stale lock: wrapper-only semantics, "a stale lock after a crash
  fails closed (operator removes it)" (wrapper:2447-2455); lock+ binary
  allowlisted untracked (wrapper:3069-3073); binary reuse SHA-bound to
  precalib record (wrapper:2592-2604, verified match, no recompile).
- Floors in repo: validator >=1 GiB, compile >=2 GiB, calib probe
  >=2 GiB, calib analyzer >=1 GiB, gate/topk8 >=max(1 GiB, 4x calib
  peak RSS) (PROTOCOL:337-341; wrapper:2221-2222, 2607-2611).
  GAP-3 F, gate-floor (a) 2 GiB hold, GAP-10 A verdict-append are NOT
  in repo (grep: no hits; repo GAP-10 is a different item,
  PROTOCOL:4039) — Greg/external procedure, operator-enforced only.
- Ambiguities (fail-closed, named): crash-before-any-stage-file is an
  inference from the consumption trigger, not a named case; exact
  interruption point unknowable (validator may have leaf-read held-out
  dumps — "no held-out bits read" must NOT be claimed); lock removal
  sanctioned by code comment only, operator must confirm PID dead;
  "sustained" undefined in repo. Disclosure duty: crash + lock removal
  + rerun-as-a1 in reporting audit/verdict record (PROTOCOL:618-622,
  4010-4013).

## What ran / withheld
calib3 WITHHELD: protocol permits rerun, but RAM criterion unmet
(0/22 samples >= floor, balloon at ceiling). Lock/binary left in place
(removal only at execution, after PID-dead check). Next unblock:
MemAvailable sustained >=2,097,152 kB with fresh GAP-3 F 5 consecutive
30 s confirmation, then operator removes stale lock, run
`inherit_form2_wrapper.py calib3 <abs splits387> <abs staged-dumps>`
(a1), extrapolation, gate-topk3 at max(2 GiB, S) per gate-floor (a),
topk8 only on near-miss, GAP-10 A verdict append scratch-only
post-final-stage. No Greg decision needed for the rerun itself;
RAM/host remains his lever.

## Light tracks (scratch only; coordinator re-ran all 6 checkers
sequentially rc0, coordinator-rerun.txt)
(a) Wave320 audit 37 PASS/0 FAIL: pin-fill sole 1-line change, 5
precalib artefacts valid (attempt_valid=true; gate_frame_pct=0.0 is
precalib validity, not a gate pass), CI 50/50, remote/PR/tags clean.
(b) H115-H118 preregistered NOT RUN (H1-H114 already existed;
kill <=18,082 B / advance >=45,206 B, exact-size charged).
(c) P111 Windows sort playlists by name +148/-0 8,060 B, clean +
stacked P1-P110 apply rc0, UNCOMPILED.
(d) tools/benchmark.py fail-open: exit 0 despite codec
errors/failed verification; scratch patch, 4 cases, fail-open 3/3
before, fail-closed 3/3 after, receipt preserved 8/8.
(e) Interrupted-stage recovery rehearsal synthetic 68 cases,
51/68 HOLD_OPERATOR fail-closed, assumptions A-E1..A-E9 named !=
decisions, gaps named.
(f) GAP-3F/GAP-10A/gate-floor checker 34/34: wave320 pin-fill window
MET as claimed (115 s unobserved gap flagged, no expiry defined),
wave321 floor NOT met, GAP-10 not yet triggered.

## Named status
AI Mode3/h48 unchanged; corpus-449 gated/untrained; pooled closed
negative at scale; component no new measured result; players scratch
P1-P111 uncompiled, no hardware claim. Held-out 33/33 90,411,667 B,
-5.36% FLAC-8, -0.99% Monkey's, +1.15% OptimFROG-max, NOT SOTA.
No compression gain claimed waves 199-321.
Blockers: RAM/host (sole calib3 blocker now), pin-mechanics
confirmation unrecorded, F7/F1, G3, H13.
