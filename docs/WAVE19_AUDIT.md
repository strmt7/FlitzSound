# Wave 19 audit (2026-12-22, ~04:30 UTC–)

Coordinator respawn (wave18 coordinator cancelled, leaving
untracked WAVE18_AUDIT.md — verified, stale CI/h64 lines
corrected in place, committed with this file). Three parallel
lightweight read-only agents (F7/F1 freeze draft, D7+D4 S0 +
G1/G4 design, docs stale-fix audit); no heavy compute added
except the guarded h64 gate below. HEAD at start =
origin/main = `9f708bd`, remote only `main`, 0 open PRs,
0 tags. CI run 50967301657 for `9f708bd` completed SUCCESS
(exact-head workflow conclusion, verified via gh — supersedes
wave18's in_progress/NOT-green and `a1c5824` as last success).
`git diff --name-only e58378d..9f708bd` = 8 docs files only
(BENCHMARKS, D7D4_CHECKLIST, F7_F1_SPEC, WAVE13–17 audits):
code-identical to `e58378d`, HEAD `9f708bd` (D7+D4 S0 baseline
wording verified to this HEAD; re-verify at capture).

## Runners (exact counts)

1. Held-out e8 (pin `2c671d4`, pre-h48): **14/33 verified**
   (track 88_jesse_spillane_ruffling_feathers finished,
   2,489,949 B, enc 5,753.61 s, verified=true), partial total
   26,620,214 B; track 15 (87_cullah_reigning_fire) encoding
   since 04:31 UTC. Partial only — no total/ratio claim.
   Whole-file cumulative gain still unmeasured.
2. e9 crops COMPLETE 11/11 exact (wave18/`9f708bd`):
   423,374 vs e8 427,359 B, saving_pct +0.933% vs e8,
   −21.31% vs FLAC-8 (delta-negative convention), 16,384-sample
   crops, pin `2c671d4`, pre-h48, crop scope only.
3. AI/neural h64: training DONE 04:30:16 UTC
   (FINAL_TRAIN_SCRIPT_DONE; ep11 loss/row 0.71346; raw+EMA
   int exports 33,918 B each). Guarded gate: dummy-log
   dry-test now evidenced 4/4 (boundary pass 237,799,409
   bits + 110/111 rc0; bits +1 rc3; wins 109/111 rc3;
   malformed rc1; no sentinel touched). Guarded one-shot
   `final_heldout_guarded.sh` launched detached ~04:37 UTC
   (nice 10, OMP 3; validation integer-exact check first,
   sentinel before held-out touch; log
   wave7-ai/logs/guarded_gate_wave19.log). Gate: union bits
   ≤237,799,409 AND wins ≥110/111; EMA quarantined, no
   fallback; unguarded final_heldout.sh NOT run (chmod 640).
   Result pending at this writing — see next audit/supervision
   for GATE_PASS/GATE_FAIL with exact bits. Integrated claim
   remains h48 −0.3203% exact held-out LEAF bits, 111/111.

## F7/F1 freeze draft (items 1–15, pre-hoc, not yet ratified)

Binding conventions: saving_pct = 100·(off−on)/off (positive =
improvement), delta_bytes = on−off, bare signed % banned.
Draft resolutions: (1) shrunk object = transmitted LPC q_i
(+ cross-FIR c_i jointly, kind 5); pitch/NLMS/tables excluded.
(2) Ridge to zero: (G + α·tr(G)/p·I)a = g. (3) α menu
{0,1e-5,3e-5,1e-4,3e-4,1e-3,3e-3,1e-2,3e-2,1e-1} per leaf,
exact-admitted; global-α diagnostic only. (4) Encoder-only,
no new syntax/index, decoder/format unchanged, ties keep
incumbent. (5) F1+F7 = ridge-regularised IRLS, not sequential.
(6) Eligible: final-portfolio kinds 3/4/5/6/7, order ≥1,
len ≥8192, inheritance sources excluded; screen e6, gate e8.
(7) Huber only, δ=1.345·σ̂ (MAD), fixed; L1 dropped v1.
(8) IRLS ≤10 iter, fail-closed to incumbent. (9) Incumbent
order/shift, post-quantisation exact size only. (10) Per-leaf
exact admission strictly-less; forced arm diagnostic; any
exact-arm per-track regression = accounting bug, halt.
(11) Validation 87 performer-disjoint A/B by frozen hash rule:
A=43 tracks/33 performers, B=44/31 (manifest-derived; list +
hash frozen in probe header, no re-roll); headline = B.
Frozen-33 ⊂ heldout-118 assumed by construction — identity
mapping NEEDS manifest verification before gate; F7/F1 touches
frozen-33 once, heldout-118 untouched (no double-count).
(12) 20 s excerpts from 0:30; "whole-file" = complete
excerpt-file bytes incl. header. (13) Stream-sample dump spec
frozen (per-leaf signal/history/config/exact bits, bit-for-bit
recompute assert, post-h64-verdict pin in header — pin does
not exist until h64 verdict); "minutes, <200 MB" WITHDRAWN
(raw upper bound ≈159M channel-samples ≈637 MB int32;
eligible coverage + 3-track calibration unmeasured).
(14) Denominator = aggregate excerpt-file bytes, same
tracks/effort/pin; F1+F7 saving NOT additive (0.10+0.03=0.13%
banned as claim; interaction measured in bytes on combined
arm). (15) Kill per arm at saving_pct < +0.02% whole-file
exact (saved < ceil(0.0002·off)): screen on B (one full-87
scaled rerun, selection-contaminated, anti-false-kill only),
then best passing arm touches frozen-33 once at e8, integrate
iff ≥+0.02% with zero format/decoder change. Classification
as B14-class encoder-only refit (PLAN +0.10/+0.25% format-lane
gates inapplicable) is a coordinator-ratification item.
Cannot freeze without data: post-h64 pin, dump size/time/RAM,
encoder-cost cap, frozen-33⊂118 mapping, e6→e8 transfer.

## D7+D4 S0 capture + G1/G4 oracle designs

S0 checklist drafted (baseline identity restated at capture —
full SHAs, remote/PRs, exact-head CI, e58378d diff, pinned
binary; frozen protocol: e6, 32768 single frame, crop at
2.0 s, stage-1 primary-12 integer threshold
ceil(0.0002·off), primary-13 reported only, stage-2 = 20
tracks enumerated, 4 variants/track, regression blocks
integration, G1 secondaries advisory; corpus/crop pinning;
flag-off reference hashes + pre-created results file).
Still blocked: checklist G3 (flag mechanism + pre-gate
default) and G4 (pre-gate commit policy) block S1; G2 by S3,
G5 by S7. G1/G4 hereafter = brainstorm-G screens.
G1 regret-guided allocation oracle: full-knowledge regret
greedy allocation at equal exact-trial budget B = incumbent
trial count, 0 added syntax, 0 decode MACs/sample, kill if
oracle ceiling saving_pct < +0.02% whole-file exact on
validation. G4 quantisation-lattice oracle: per-leaf menu
(DDS mandatory member) minimising fully-charged exact bits
incl. lattice-ID syntax, kill immediately if charged ceiling
< +0.02%. Common: post-h64 incumbent only, exact admission,
validation-87 screen (slice predeclared), heldout-118 once
after validation pass, frozen-33/heldout-111 never tuning.

## Inheritance probe readiness (verified, not compiled)

tools/inherit_extended_probe.cpp (49,008 B),
inherit_extended_analyze.py, inherit_synthetic_logic_test.py
present; not in CMakeLists; header: not compiled/run on real
dumps, first use = --max-tracks 3 calibration. RAM-blocked
only (wave18 runbook stands; kill gate frame-scope ≥0.03% of
kind-3 leaf bits). First freed heavy slot after h64 gate.

## Docs stale-fix pass (verified discrepancies, applied)

README status, ROADMAP state/checkboxes, PLAN update/in-flight,
BENCHMARKS e9-subset scope + missing 14/33/h48/h64/CI lines
corrected to verified state above (e9 crops complete, h48
leaf-only scope, pooled closed negative, corpus 449,
head-to-head vs Monkey's/OptimFROG/Sac measured, TAK/ALS
unmeasured-licence). BENCHMARKS e9 section itself was current.

## Named tracks

- **AI/neural**: h48 integrated −0.3203% leaf only; h64
  training done, guarded gate running (above). No whole-file
  cumulative AI gain measured.
- **Pooled/library**: closed negative at scale (charged
  ≤0.009% LOO; N=50–141 negative); carrier-only revisit.
- **Component**: B12 section-copy crop win only (−9.159%
  crop, full-track unmeasured); inheritance uncompiled;
  bar-template/MDL crop/exact trials only.
- Negatives standing: D1 whole-file saving_pct −0.0132%
  rejected; D2 below gate; per-sample transformers rejected
  (MACs/sample); EMA h64 quarantined unevaluated by protocol.

## Next queue

h64 guarded-gate verdict → if pass, integration from fresh
origin/main (mlp h48→h64, table/FORMAT/pydecoder/conformance,
exact-head CI); if fail, keep h48, record negative, no EMA.
Then inheritance compile+calibration (one heavy job at a
time, behind heldout e8); F7/F1 ratify item-15 classification
+ frozen-33⊂118 mapping; D7+D4 G3/G4 freeze → S0; G1+G4
oracle screens post-h64; E2 after D7+D4. No release/tag/PR/
branch. CI for this commit: exact-head conclusion to be
verified by supervision, never shard inference.
