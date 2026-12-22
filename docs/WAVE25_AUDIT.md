# Wave 25 audit — freeze pins landed (2026-12-22)

Coordinator respawn 11:21 EET after wave24 landed `be2a5e2`.
Exact-head CI run 51022001503 for `be2a5e2`: **completed
success** (verified before pushing this wave; not shard
inference). Held-out e8 cumulative runner (pin `2c671d4`,
pre-h48) still **16/33 verified partial** — no total/ratio
claim — encoding `101_musopen_brahms_symphony1_iii.wav`;
undisturbed, owns heavy slot. MemAvailable ~170-265 MB all
wave: docs/audit only, no builds/encodes/training. Four
parallel read-only cross-checks; amendments below landed
docs-only with this audit. No codec claim changes, no
release/tag, remote only `main`, 0 PRs/tags at landing check.

## AI corpus-449 — residuals 1-5 pinned (freeze §9)

`docs/AI_CORPUS449_FREEZE.md` §9 (precedence over §§1-8):
1. `<256` training rows: `p_bundle` from fit-in-force state
   machine run fresh on the leaf (no sentinel/mask/exclude);
   share recorded, diagnosis only. Least-change rationale
   recorded; benefit unmeasured, unknowable pre-dumps.
2. Bare `validation_eval`/`heldout_eval` banned (hash-capped
   subsets); canonical write-once `rows_v2/{sel244,final331,
   oneshot}` `*_eval_full` logical streams, deterministic
   order, global-449 `leaf_id`, manifest-role refusal.
3. Integer micro-bit gate: `leaves_v2.csv`, `CE_ubits`,
   full-population U incl. `<256` current-only, exact integer
   thresholds for ceil(0.00008/0.00012/0.00010*A).
4. New I6 incumbent-arm generator + core-parity harness
   (core submode 0/1 only; probe refit cannot reproduce
   shipped blob); probe cross-check = payload+27 pinned.
5. Exact invocations (hidden 48, cap 180000, probe cfg),
   shuffled-ordinal permutation and non-paired init RNG
   recorded not "fixed", exact integer crop arithmetic.
Deferred with reason: crop/decode tool binary (B2 formats),
`<256` share magnitude. I1-I6 code/dumps/training still
blocked B1 inheritance verdict+pin, B2 audio mapping, B3
heavy slot/RAM. Pool/component negatives stand, revisit
conditions unmet; no corpus-449 model trained/integrated.

## D5 — sequencing contradiction resolved (design §12)

Binding: D7 S10 hardwiring waits for D5 verdict incl.
diagnostic 2x2 arm (opt-out-through-S10 rejected, G3 never
froze it); baseline D7 `try_echo` ON both arms. Gate-depth
scoped (explicit len>=8192; depth equivalence only full
frames nominal>=32768). Peak picker: window choice only
deferred, all else frozen (leaf stream not probe mid/side,
mean-subtracted biased ac, lags 21..1023, strict >0.25,
strongest/second ordering, exact suppression). Syntax-order
taps (not lag order), Andy share unquotable. Internal
representation, touch-points (DDS strip-on-entry, cache
conditions, warm-up/estimate/dump/same_spec), and flag
propagation (e10/sparse/DP-off/StreamEncoder/section-measure/
CLI) frozen. Implementation still queue position 4.

## E2 G5 — partial freeze, title corrected (design §8)

"discharging G5" overstatement fixed. Frozen now: performer
mapping (derived from extra3+extra4 manifests, was wrongly
BLOCKED) + integer >70% rule, control switch, arm-matrix
rule, finals-parity mechanics, snapshot-parallel competitors
{D7,D5,E2/control} with plain-kind-3 eligibility, warm-up
256 incl. inherit-after-hybrid/crafted, zero-unexplained-
regressions both arms, slice e>=8 vs general e>=6 mutually
exclusive S10 outcomes. Deferred to S7 re-freeze only: pin/
survivor instantiation, F7/F1 parity offer-vs-forgo if
integrated (F7/F1 vs D5 sequencing frozen in F7_F1_SPEC:
plain kind 3+5 only, form-1/3/hybrid skipped+counted,
`run_f7f1_final` before snapshot competitors).

## Stale-docs fixes landed

D7D4 checklist: baseline restated at `be2a5e2` (wording only,
S0 capture owed, not authorised now), form-3=D5 annotation,
G1-G5 status section replaced (G1 advisory, G2/G3/G4 frozen,
G5 partial), S0/S3/S6 gate wording. PLAYER_OUTPUT status
2026-12-22, CI evidence `a7c1a05` run 51013626294 success,
compile-verified only, no hardware claim. ROADMAP
section-repeat vector, M0/M2 GPU+SIMD, M5 in-progress.
BENCHMARKS held-out 15/33->16/33 (pin/pre-h48/partial scoped;
15/33 win count elsewhere untouched). PLAN wave25 queue
wording + numbering. EXTREME form allocation (0 inherit,
1 D7, 2 codebook, 3 D5) + D5 form supersession + trial-order
supersession. NEURAL corpus-449 blocked status. POOL core-vs-
container heading. README FFmpeg not yet bundled. GPU.md
checked, no stale claim. Historical dated sections untouched.

## Named tracks / heavy queue (unchanged strict order)

1. Held-out e8 runner to 33/33 (16/33, running). 2. Inheritance
compile->calibration->gate (next heavy slot only after 33/33).
3. AI corpus-449 I1-I6 light code+smokes when RAM allows, then
dumps+training+guarded gate before D7/D4 integration.
4. D4 stage-0 -> D7+D4 S0-S6 -> D5. 5. F7/F1 screen.
6. E2 S7 re-freeze -> S8-S9. Players compile-verified CI only;
GPU Lavapipe correctness only, no physical-hardware numbers.
Nothing heavy while RAM critical.
