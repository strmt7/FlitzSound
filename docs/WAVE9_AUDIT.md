# Wave 9 audit (2026-12-22)

Read-only audits while detached runners continue under VM RAM
pressure (hypervisor balloon ~5.7-6.3 GiB of 8 GiB; available
82-406 MiB during the audit). No builds/encodes/training were
launched by wave 9; the three pre-existing runners were monitored,
not duplicated or killed. Screening numbers below are upper bounds
with baselines named, never codec claims (D1 lesson:
-0.177% screening -> -0.0132% whole-file exact, rejected).

## Runners in flight (unproven until they finish)

1. **Cumulative held-out re-measure** (`wave6-heldout`): e8, frozen
   33x20 s held-out, 1 serial worker, binary pinned at `2c671d4`,
   source and decoded PCM SHA-256 checked per track, shortest-first
   order (partials are biased to cheaper files). At audit: 11/33
   verified, 19,844,697 bytes on those 11 (all 16-bit; same-11
   FLAC-8 21,598,322 = -8.119%, Monkey-c5000 -0.794%, OptimFROG max
   +2.583%, Sac --high +8.112% — do not extrapolate). Contention
   ratio vs the rerun3 proxy is 2.51x; remaining-22 estimate
   ~63.7 h wall at current contention (estimate only; restarts lose
   the in-flight encode).
   - `2c671d4` already contains enhanced+cross entropy, B12, B14,
     Mode 3 mlp32 union (-0.2792% leaf), bundled C4/C5 + C8 DP.
   - Current main's shipped-codec delta over the pin is exactly
     C-series deeper (swap/inherit/DP4096, `571f854`) + Mode 3
     mlp48 union (-0.3203% leaf, `546ab4a`).
   - Valid claim on completion: cumulative e8 total at head
     `2c671d4`, labelled pre-h48 / pre-C-series-deeper, vs frozen
     baselines (FLAC-8 95,527,523; Monkey 91,320,084; OptimFROG max
     89,387,325; prev e8 90,763,381). Not valid: any claim about
     current main, h48/h64, D7+D4, e9/e10, full tracks, or SOTA.
2. **e9 crop** (`wave6-e9e10`): last paired crop
   `53_kimiko_ishizaka_prelude_no_1_in_c_major_bwv_846` (32768
   samples) still encoding; restarted after the ~22:53 UTC VM
   restart. Crop scope only when it lands.
3. **h64 final training** (`wave7-ai`): train+validation,
   54,000,703 rows/epoch, 8,256 MACs/row, 12 epochs; ep0
   loss/row 0.71566, ep1 0.71498 at audit. Train-only selection
   already measured: validation raw -0.2698% (63/64 wins) vs h48
   train-only -0.2543%, clearing the pre-registered 0.008 pp bar;
   raw (not EMA) selected. On completion, export is automatic;
   the held-out union evaluation is a manual one-shot
   (`scripts/final_heldout.sh` with the raw int model) with gate
   union <= -0.3303% (>=0.010 pp better than h48 -0.3203%) and
   >=110/111 track wins; held-out touched once, no iteration.
   Nothing auto-invokes it and no script guards against evaluating
   EMA or re-running — the operator must enforce the protocol.
   Integration (mlp loops h[48]->h[64], table regen, FORMAT blob,
   pydecoder, conformance) is scoped, not scripted.

## Inheritance codebook: headline correction

PLAN queue #2 quotes -0.179% of all-leaf bits (275/315 wins).
Audit of `tools/brainstorm2_wave6_c1c12_probe.cpp` shows that
figure is **track-scope, pre-form-0, and not a transmitted
codebook**: it is a history index (nearest previous coefficient
vector in the same stream), so codebook transmission charge is
correctly zero, but:

- Track scope crosses frames and breaks seek/frame independence;
  frame-scope all-leaf value is unstated and much smaller at e5
  frame size. At e8 (262144-sample frames) frame history is far
  richer, which is the strongest argument the lane can clear the
  0.02% whole-file gate.
- It is not incremental over shipped form 0 (baseline is
  own-coefficients, not min(own, inherit)): increment ceiling
  ~0.068 pp of all-leaf bits track-scope, less frame-scope.
- Probe charged an anti-recency index code and +4 bits/leaf of
  syntax overcharge; a shipped age-based `ue(age-2)` form-1 syntax
  (kind 3, order 0, form 1) with a mandatory last-K=32 ring cap
  (~4-8 KB/stream decoder state, crafted-file bound) should do
  better than the probe on those two points.
- Next step is stage-0 dump replay scoring
  `min(base, inherit, codebook)` (incremental over form 0),
  frame vs track scope separately, with age distribution; build
  only if frame-scope incremental >= 0.03% of all-leaf bits on e5
  dumps or the age distribution shows e8 frames unlock the
  track-scope wins. Whole-file trial must use 20 s excerpts, not
  32768-sample crops (crops truncate the history this lane needs).
  Transmitted-VQ codebook: do not build (global VQ already failed;
  same-performer pool verdict unchanged).

## D7+D4 readiness

Neither lane is implemented (no echo/phase4 code in core,
pydecoder, or FORMAT). `docs/D7D4_EXACT_TRIAL_DESIGN.md` is
complete and its anchors hold at `e40b34d`: D7 = 4 sparse echo
taps, 108 bits/leaf charged; D4 = 4-phase future context,
+6/+7 bits; both terminal-leaf finals admitted only via
`try_exact` against the final incumbent, phase-4 before echo.
Predeclared gate per lane independently: >=0.02% whole-file on
primary heldout-12 crops (32768 samples, e6), no per-track
regression, >=4/12 wins, no track >50% of saving, then >=0 on
the remaining 21. Stage-1 compute ~15-50 CPU-min for 13 tracks x
4 variants plus one build — the prerequisite is code, not
compute. Smallest first step: one crop (`75_komiku`, not the
known-best 76), four variants, smoke/calibration only; a single
crop cannot pass/fail the gate. Screening -0.209% (D7) / -0.099%
(D4) are upper bounds vs weak baselines; naive D1 shrink puts D7
near pass, D4 near fail. Any per-track regression = bug, stop.

## E-track queue

E2 hybrid sparse geometry is the only E screening pass (-0.160%
admitted, every performer negative but Kimiko-concentrated;
judged ~0.00-0.04% whole-file) and must share syntax/instrument
with the D7 trial, queued after D7/D4. Then E7+E6 dump round and
E10 dump test (light). E1/E5/E12 closed as formulated; E3
subsumed by D7; E9 mechanism closed (D2/D11/C2); E8 pool absorbed
by bias non-replication; E13 exact case already shipped via
sparse-PCM `decim`.

E7/E6 feasibility: computable from existing corpus-387 dumps
(`wave6-ai/data/dumps_all`, 387 files) with no new encodes, but
the naive forms are **not decoder-causal** under bitplane-major
entropy decode (full previous residual / exact stage spread are
unknown while entropy-decoding). Causal E6 forms (higher-part and
cross-stream residue) are dump-computable; E7 exact spread is an
offline oracle screen only — shippable forms are a charged
per-leaf summary or a bit-exact higher-plane approximation.
First test: one streaming probe atop the frozen baseline logit,
small regularized correction fit on train split, validation gate
>=0.01 pp over the then-incumbent (h64 if it lands, else h48);
oracle-only pass with causal fail = recorded negative.

## Queue from here

1. Harvest runners as they finish (held-out completion claim as
   scoped above; e9 crop n=10; h64 one-shot union gate).
2. Inheritance stage-0 incremental replay (near-zero compute).
3. D7+D4 implementation + stage-1 exact trial, staggered.
4. E2 shared-syntax trial; E7+E6 causal dump probe; E10 dump test.
5. Corpus scale continues; pool/component only as carriers for a
   passing asset, per recorded conditions.
