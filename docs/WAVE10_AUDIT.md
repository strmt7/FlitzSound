# Wave 10 audit (2026-12-22)

Coordinator respawn after wave 9 was cancelled right after
`08ef2c9`. Light/read-only work only while the three detached
runners live under VM RAM pressure (170-350 MiB available of
7.8 GiB during this audit; no builds/encodes/training launched,
runners monitored, never duplicated or killed). Screening numbers
are upper bounds with baselines named, never codec claims.

## Runners (unproven until they finish; claim scope per WAVE9_AUDIT)

1. Cumulative e8 held-out re-measure (`wave6-heldout`, binary
   pinned `2c671d4`): 12/33 verified at 00:22 UTC (was 11/33).
   Claim on completion stays pre-h48 / pre-C-series-deeper only.
2. e9 last paired crop (`53_kimiko...prelude_no_1`, 32768 samples):
   still encoding since the 22:54 UTC restart. Crop scope only.
3. h64 final training (train+validation, 12 epochs): ep2
   checkpoints written, training continues. Held-out union eval
   remains a manual one-shot (raw int model, gate <= -0.3303%
   and >=110/111 wins, touched once, no iteration).

CI: exact-head run 50929460115 for `08ef2c9` completed success
(verified 00:25 UTC; it was still in_progress, not green, at
00:22). Remote only `main`, 0 open PRs, 0 tags.

## Inheritance: frame gate fails on old frames, undecided at e8 size

Exact incremental `min(base, inherit, codebook)` over form 0 is
not recoverable from saved aggregates (no per-leaf joint bits);
dumps suffice for C++ replay but that is the heavy compute
excluded under RAM pressure. Bound on dumps34 held-out 33,
stride 2 (all-leaf denominator 56,444,500 bits): codebook-frame
saving 0.02132%, inherit-frame 0.01690%, so frame incremental
over form 0 is <= ~0.022% after shipped-syntax correction —
below the 0.03% build gate. Diff-of-savings estimate 0.0044%
frame / 0.0675 pp track. Caveat: dumps34 frames are obsolete
16-32k; frame-scope age>=2 candidate share is 3.0% of eligible
leaves there vs 19.7% in dumps_all held-out (105/111 present,
65k/131k frames), and track winning ages concentrate at 2-8
(K=32 cap non-binding), inside one e8 frame. Do not kill the
lane on dumps34; next step when RAM recovers is the extended
probe (current-cascade base, shipped syntax, age 2..32 ring,
per-leaf JSONL, dumps_all held-out stride 1, no re-encode),
build only if frame incremental >= 0.03% there.

Syntax decision: D7 takes leaf form 1; inheritance age-codebook
moves to form 2 (both claimed form 1 in docs).

## D7+D4: implementable as designed, zero drift

`b56528d..08ef2c9` is docs-only; every design anchor in
`docs/D7D4_EXACT_TRIAL_DESIGN.md` verified at its stated lines;
header charges rechecked (D7 108 bits/leaf, D4 +6/+7 bits).
Estimated diff ~1,100-1,400 lines. Flags for implementation:
split-flip can regress per-track without an admission bug
(parent priced mode3-only before split comparison; children get
finals) — diagnose before reading the gate; echo leakage guards
must be exhaustive (warm/winning/last_lpc/prev_lpc stripping +
cache reset, DDS entry clear, gain-trend/coeff-descent skip,
run_inherit clear); trial control via `EncodeOptions` bools +
CLI flags, not a mutable global (frame-parallel encode);
`test_swap_inherit` form loop must be updated. Smallest smoke:
decoder/FORMAT/pydecoder/crafted first, then D4-only and
D7-only vs off on `75_komiku` 32768 crop e6, calibration only.
Implementation waits for RAM (one build + stage-1 trial is
~15-50 CPU-min once code exists).

## E6/E7/E10: recorded negatives, do not build

Causal dump probe (ridge correction atop frozen enhanced logit,
24 train tracks fit, 16 validation tracks / 7.50M rows; baseline
weaker than Mode 3 incumbent, so a generous screen; held-out
never opened): causal E6 combined +0.00336 pp, causal E6+E7
charged (3 bits/leaf) +0.00162 pp — ~1/3 of the 0.01 pp gate.
Cross-stream residue negative; E7 leaf summary negative once
charged; oracle sign-agreement +0.226 pp is magnitude leakage,
shippable summaries <= 0. E10 proxy: admitted -0.0321% of side
bits (5/21 wins), coefficient-syntax ceiling 0.056%, below the
0.05% gate and ceiling-bound; not standalone. E2 remains the
only E screening pass, queued after D7/D4 sharing its syntax.

## Named tracks

- AI: h64 training in flight (above); E6/E7 negative closes the
  causal-context correction idea as formulated.
- Pool/component: unchanged; carriers only for a passing asset.
- Inheritance/component-history: undecided at e8 frame size,
  probe extension is the next cheap decisive test.

## E2 design and inheritance probe spec (same wave)

E2 hybrid sparse geometry (lags 1-8,12,16,24,32,48,64,128,256;
16 coeffs replacing dense OLS-16, kind-3 only, len >= 4096,
offset >= 256, effort >= 6): screening -0.160% admitted vs a
weak OLS-16+Rice mid-only baseline (Kimiko -0.481% vs next
-0.037%), judged ~0.00-0.04% whole-file. Syntax allocated
kind-3 order 33 (verified free/refused at `08ef2c9`), avoiding
D7 form 1, inheritance form 2, D4 bundled escape; mandatory
contiguous-1..16 control arm separates mechanism from gate.
Gate: held-out-33 e6 crops, kill if aggregate > -0.02%
whole-file; >70% single-performer saving demotes to effort>=8
slice lane. Open decisions before coding: finals treatment,
inheritance-after-hybrid state, EntropyMeta order, D7+E2
composition order, gate-population harmonization with D7.

Inheritance extended-probe spec is ready (form-2 header
11+ue(age-2) pre-NLMS, like-for-like current-cascade base,
per-stream ring kinds 3/4/5/7 cap 32, ages 2..32, per-leaf
JSONL + union aggregates + age histograms, dumps_all held-out
stride 1, load pre-filter mandatory, OMP threads <= 2).
Gate >= 0.03% frame incremental leads to a whole-file 20 s
trial only, never directly to build.

## Queue from here

1. Harvest runners (held-out scoped claim; e9 crop n=10; h64
   one-shot union gate, protocol enforced exactly).
2. Inheritance extended probe when RAM recovers (gate above).
3. D7+D4 implementation + stage-1 exact trial, staggered.
4. E2 shared-syntax trial after D7/D4.
