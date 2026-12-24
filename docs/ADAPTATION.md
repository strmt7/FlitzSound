# Adaptation-rate, warm-start and quantization audit (2026-12-17)

> Status (wave-106 audit): historical rounds 2026-12-17-20
> below. Current shipped Mode 3 is the corpus-387
> train+validation bundle + mlp48 union, -0.3203% exact
> held-out leaf-admission bits e5 hybrid crops, 111/111,
> whole-file unmeasured; encoder trials bundle effort >=5,
> mlp48 effort >=8. h64 guarded gate FAILED 2026-12-22,
> mlp48 kept; corpus-449 (244/87/118) untrained, B1-B3
> blocked, tables remain corpus-387-fitted. Held-out e8
> re-measure 26/33 verified at wave-106 audit, pin
> `2c671d4` pre-h48 — partial, not a total, and does not
> measure current main/h48.

Offline audit of every online-adaptive state in the codec: per-class
adaptation rates, warm-start priors, and probability/weight
quantization. Probes: `tools/adapt_probe.cpp` (entropy models) and
`tools/adapt_nlms_probe.cpp` (NLMS/sign-sign cascade). No format
change unless a bundle clears the 0.25% held-out integration gate
(docs/EXTREME.md) robustly; the then-unused bitplane mode 3 was the
integration vehicle if one did (per-leaf exact trial against
modes 0/1/2, old files unaffected; superseded: mode 3
integrated 2026-12-19, wave-6 mlp48 refit, see "Bundle refit train+validation,
wave-6 union" below).

## Method

- Population: frozen effort-5 residual dumps, extra3+extra4, 3 s
  crops, performer split (tools/corpus_splits.py) 45 train /
  33 held-out tracks. Train: 13,169,435 residuals, baseline exact
  admission 130,395,360 bits (9.9014 bits/residual).
- Exact scoring only: real `BinaryRangeEncoder` byte counts
  (+27 header bits bitplane, +19 arithmetic), exact Rice /
  partitioned-Rice bits, per-leaf admission
  min(other, mode0, mode1, mode2). No ideal `-log2 p` costs.
- Protocol: one-knob sweeps on train, freeze shortlist, confirm on
  held-out. Warm-start tables trained on train only (empirical
  per-context frequencies, shrinkage alpha; ISSE-logit warm start =
  mean final weights per count state; NLMS warm start = mean final
  weights per stage/order).
- Admission views: `extra` = min(baseline, variant) (new mode-3
  slot, can never lose), `replace` = variant takes over its mode.

## Adaptive-state inventory (shipped values at 2026-12-17 audit, pre-mode-3; mode-3 bundle states are in core/src/codec.cpp / FORMAT.md)

| state | rate / rule | init |
|---|---|---|
| bitplane plain ctx/ctx2/sse | shift 5 | 0.5 / 0.5 / pb centre |
| bitplane enhanced ctx/ctx2/sse | shift 6 (ctx only selects ISSE bucket; ctx2/sse unused in mix) | same |
| ISSE table contexts | shift 5 | pb centre |
| cross contexts (mode 2) | shift 5 | 0.5 |
| count states cs_ctx/cs_ctx2 | alpha 0.05, cap 256 halving | (0,0) |
| ISSE logit weights iw0/iw1 | lr 0.005, truncating division, clamp +-262144 | (65536, 0) |
| method-1 zero/sign/length/suffix | shift 5 | 0.5 |
| method-1 scale EMA | shift 5 | 1.0 (ema_q8=256) |
| NLMS mu / sign-sign step | per-segment exact portfolio search (classic 3-bit codes; fine-mu u4 escape for non-classic mus, see follow-up below) | zero weights |
| NLMS weight update | factor Q12, truncating delta, e clamp +-65536, energy reg 4096, weight clamp min(2^17, 2^17*32/order) | — |

Quantization notes: `AdaptiveProb::update` has a dead zone —
p1 <= 31 (rate 5) never moves on a 0 bit, p1 >= 32737 never moves
on a 1 bit; the rounded/min-step and Q20-state variants audit
exactly that. The ISSE-logit update truncates toward zero
(dead zone |err_q12| < 13 for iw1); `iw_round` audits it.
Count-state probability truncates; `cs_round` audits it.

## Results

Screening population: every 2nd train track (23 tracks,
6,859,315 residuals, baseline 69,521,415 bits, 10.1353 bpr);
held-out confirmation: every 2nd held-out track (17 tracks,
5,836,017 residuals, baseline 56,855,813 bits, 9.7422 bpr).
Full-split baselines: train 45 tracks / 13,169,435 residuals /
130,395,360 bits (9.9014 bpr). Percentages are vs baseline exact
admission; `extra` = new mode-3 slot, `replace` = takes over mode.

### Train screen (one knob at a time, mode 2 unless noted)

| variant | extra | replace | wins |
|---|---:|---:|---:|
| isse_rate 3 (full train) | -0.0001% | +0.0086% | 8/45 |
| isse_rate 4 | -0.0001% | +0.0023% | 5/23 |
| isse_rate 6 | -0.0012% | -0.0011% | 16/23 |
| cross_rate 4 | -0.0012% | +0.0036% | 7/23 |
| cross_rate 6 | -0.0019% | +0.0005% | 10/23 |
| rounded update (dead-zone fix) | -0.0001% | +0.0005% | 6/23 |
| Q20 probability state | -0.0001% | +0.0004% | 5/23 |
| count cap 128 | -0.0001% | +0.0057% | 2/23 |
| count cap 512 | -0.0030% | -0.0019% | 14/23 |
| ISSE logit lr_den 25 (lr 0.01) | -0.0028% | -0.0011% | 12/23 |
| ISSE logit lr_den 100 | -0.0006% | +0.0056% | 8/23 |
| pb from count state | -0.0004% | +0.0007% | 11/23 |
| early schedule: rate-1 first 64 visits | -0.0014% | -0.0014% | 17/23 |
| early schedule: rate+1 first 64 visits | 0.0000% | +0.0022% | 0/23 |
| warm cross contexts | -0.0015% | -0.0013% | 18/23 |
| warm ISSE contexts | -0.0006% | -0.0005% | 15/23 |
| warm count pseudo-counts k=4 | -0.0007% | -0.0006% | 16/23 |
| warm count pseudo-counts k=16 | -0.0007% | +0.0002% | 13/23 |
| warm ISSE-logit weights | -0.0001% | +0.0016% | 4/23 |
| warm all (mode 2) | -0.0021% | -0.0009% | 15/23 |
| warm all (mode 1) | -0.0090% | -0.0080% | 23/23 |
| warm ctx/sse (mode 0 plain) | -0.0003% | -0.0003% | 2/23 |
| rounded (mode 1) | -0.0002% | +0.0017% | 6/23 |
| rounded (mode 0) | -0.0001% | -0.0001% | 1/23 |

Warm rows on train are in-sample (tables trained on full train);
held-out rows below are the evidence. Shipped rates are already
near-optimal: faster adaptation (rate 3/4) loses, slower (rate 6
for ISSE/cross) gains ~0.001-0.002%. Quantization dead zones
(rounded/Q20) cost nothing measurable. The real signals are
count-cap 512, logit lr 0.01, faster early adaptation, and
warm-start priors — largest on mode 1 (no cross model to mask
cold start).

Additional train-screen rows: per-class self_sig rates
(ISSE sig1 rate 4: extra -0.0003%/replace +0.0010%; sig1 rate 6:
-0.0005%/-0.0002%; cross sig1 rate 6: -0.0015%/-0.0006%),
count alpha k=10 (-0.0002%/-0.0001%) / k=50 (~0), ctx rate 5
(-0.0007%/-0.0005%) / rate 7 (-0.0001%/+0.0009%). Method-1
arithmetic: zero/length rates 4/6, EMA shift 4/6, EMA init 1024,
warm contexts and rounded update all move exact admission by
<=0.0002% (method 1 alone is +2.5..+3.5% vs admission, so it
almost never wins a leaf; warm contexts improve method 1 itself
from +2.77% to +2.49% with zero admission effect).

### Held-out confirmation (17 tracks, stride 2)

| variant | extra | replace | wins |
|---|---:|---:|---:|
| count cap 512 (mode 2) | -0.0024% | -0.0018% | 15/17 |
| logit lr_den 25 (mode 2) | -0.0032% | -0.0008% | 9/17 |
| early schedule -1/64 (mode 2) | -0.0018% | -0.0017% | 14/17 |
| warm all (mode 2) | -0.0037% | -0.0035% | 16/17 |
| warm all (mode 1) | -0.0096% | -0.0094% | 17/17 |
| warm no-iw (mode 1) | -0.0097% | -0.0094% | 17/17 |
| bundle mode 2 (cap512+lr25+isse6+cross6+sched+warm isse/cross/cs4) | -0.0100% | -0.0089% | 15/17 |
| bundle mode 1 (same minus cross) | -0.0088% | -0.0005% | 16/17 |

Directions replicate train -> held-out. Note bundle-mode-1
`replace` collapses vs warm alone (-0.0005% vs -0.0094%): the
cap/lr/schedule knobs that help mode 2 hurt mode 1 as a
replacement; their mode-1 `extra` gain is leaf-selection only.

### NLMS / sign-sign cascade (prefix population)

Replay from `primary_residuals`, first 16384 residuals per
NLMS-enabled leaf (transient-weighted; whole-leaf check below),
exact entropy admission (Rice/partitioned/bitplane modes 0+1;
mode 2 excluded as stream-0 cross residuals would change).
Baseline replay reproduces shipped `coded_residuals` exactly
(0 mismatches, both splits). Train: 41 tracks / 266 leaves /
3,529,384 prefix residuals / 33,119,374 bits. Held-out: 33 / 301 /
3,817,680 / 37,502,343 bits.

| variant | train | held-out |
|---|---:|---:|
| delta round-to-nearest (vs trunc) | -0.0018% | -0.0002% |
| factor Q16 (vs Q12) | +0.0012% | -0.0018% |
| e_scaled round (vs floor) | +0.0008% | — |
| energy reg 1024 (vs 4096) | +0.0155% | — |
| mu x1.125 | +0.0314% | +0.0462% |
| mu x0.9375 | — | -0.0197% (26/33) |
| mu x0.875 | -0.0075% (23/41) | -0.0347% (25/33) |
| warm weights (mean final, per stage/order) | -0.0205% | -0.0119% (13/33) |
| weight clamp x2 | 0.0000% | — |
| bundle warm+mu0.875+delta-round | — | -0.0513% (29/33) |

Quantization of the weight update (truncation, Q12 factor,
floor e_scaled, clamp) costs <=0.002%. The mu grid is the one
real signal: scaling the per-segment searched mu by 0.875 gains
on both splits, i.e. the 3-bit mu grid {512..16384} is coarse
enough that an intermediate value beats the searched optimum —
but the prefix population over-weights the adaptation transient,
so the whole-leaf number (below) is the one that counts.

Whole-leaf mu-scale curve (all residuals, same admission;
train 9,618,192 residuals / 92,820,534 bits, held-out
10,469,408 / 105,961,263 bits, replay 0 mismatches; scale
multiplies both stages' searched mu):

| mu scale | train | held-out |
|---:|---:|---:|
| 0.875 | -0.0275% (27/41) | -0.0499% (26/33) |
| 0.8125 | -0.0372% | -0.0699% (25/33) |
| 0.75 | -0.0426% (27/41) | -0.0861% (24/33) |
| 0.6875 | -0.0426% (26/41) | -0.0969% (24/33) |
| 0.625 | -0.0351% | -0.1028% (24/33) |
| 0.5625 | -0.0196% | -0.1012% |
| 0.5 | +0.0068% | -0.0892% |

Warm weights whole-leaf: train -0.0085%, held-out -0.0061%.
Bundle (warm+mu0.8125+delta-round): train -0.0570% (33/41),
held-out -0.0784% (27/33). The mu signal is not a transient
artifact and not prefix-only. Train-selected scale 0.75 gives
held-out -0.0861%. Diagnosis: the 3-bit mu grid
{512,1024,2048,4096,6144,8192,12288,16384} has ratio-2 steps
at the low end, so an intermediate mu beats the searched grid
optimum on most leaves; the encoder search cannot express it.
Proper fix is a finer mu grid (intermediate values in the
encoder search, wider mu code) or a downward grid remap, then
end-to-end re-measurement — encoder re-search will absorb part
of the fixed-scale gain, per-segment choice should add some
back. Still ~3x below the 0.25% gate on its own, and it is a
core/format change outside this track's disjoint scope
(core/src/codec.cpp concurrently modified by another track),
so it is handed off here with exact numbers rather than
integrated in this track.

### Verdict (2026-12-17; superseded — bundle integrated 2026-12-19, see below)

Entropy-model bundle is about **-0.01% held-out** (mode-2 bundle
extra; mode-1 warm alone -0.0097%), roughly 25x below the 0.25%
integration gate. Long frames amortize cold start and prior rate
sweeps already landed near the optimum; quantization dead zones
cost nothing measurable. No mode-3 decoder branch or warm-start
tables are justified. **Entropy side not integrated**; cap 512 +
lr 0.01 + early-fast schedule + warm priors are free riders
(~-0.01%) for a future entropy format change. The NLMS mu grid
is the exception: a robust -0.086% whole-leaf held-out (train-selected mu x0.75)
signal (above), still below gate and requiring a core/format
change outside this track's disjoint scope — handed to the next
format-touching round with exact numbers.

### Follow-up: fine mu grid integrated (2026-12-17)

The handed-off finer mu grid is implemented as the NLMS order
code 6 fine-mu escape (docs/FORMAT.md, docs/CODEC.md "Fine
NLMS mu grid"): intermediate mus interleaved with the classic
table plus 256, additive exact trials off the incumbent leaf,
DDS left stepping the classic table after union-grid DDS
regressed pop e8 by +498 B exact. End-to-end exact bytes on
pop/Komiku/Haydn/Rosevere: e6 total -0.071%, e8 total
-0.035%, every excerpt negative at both efforts -- the
whole-leaf audit signal (-0.086% held-out at mu x0.75)
survives encoder re-search in reduced form, as predicted.

## Wave-3 probability primitives (2026-12-18): below gate, not integrated

Probe: `tools/prob_primitives_wave3_probe.cpp`. Protocol: diverse-corpus
residual dumps (effort 5, 3 s crops), effective splits train 82 /
validation 11 / held-out 46 tracks; tables/warm starts fitted on train
only, variants screened on validation, shortlisted bundles confirmed on
held-out. Exact scoring: real `BinaryRangeEncoder` byte counts, 27-bit
bitplane header, exact Rice/partitioned/arithmetic alternatives,
per-leaf admission `extra = min(baseline admission, variant)` (the free
mode-3 `u2` slot) and `replace = min(other, plain, variant)`. Baseline
replication check `repl` reproduced shipped modes 0/1/2 admission
bit-for-bit (extra +0.0000%, 0 bits). Validation baseline: 11 tracks,
77 leaves, 2,689,264 residuals, 23,124,095 admission bits. Held-out
baseline: 46 tracks, 501 leaves, 16,600,094 residuals, 163,818,424
admission bits (9.8685 bits/residual).

Recovered prior validation rows replicated exactly: soft contexts alone
-0.0533%, + confidence mixing (k=512) -0.1618%, + cross weight 768
-0.1879%. The shippable integer form (1/512-logit odds scaling,
`odds512=1`) cost only 16 bits vs the floating form (-0.1878%).

Main findings (validation `extra` unless stated):

- Cross-context key is the big lever. Shipped key (cross magnitude
  cap 7): -0.1878%. Magnitude cap 15: -0.2531%. Cap 7 x self-significance
  with soft mantissa interpolation: -0.3826%. **Cap 15 x
  self-significance with soft interpolation (`cross_key=7`): -0.4358%**
  (replace -0.4292%, wins 9/11). Deeper splits (prev-significance,
  local-max class, cross sign) did not improve validation
  (-0.4313% / -0.4352% / -0.4185%).
- Cross mixing weight wants to be much larger than shipped, especially
  for high cross magnitude: w_cross 768 -> 1024 -0.4549%, 2048 -0.4797%;
  per-class `cross_w_maghi=1536` (mag >= 4) -0.4737% at w_cross=1024,
  maghi=3072 in the final combo below.
- Per-class adaptation: cross rate 6/256 or 4/256 (vs shipped 8/256)
  -0.4403% / -0.4395% at w_cross=768; asymmetric cross bit-0 rate
  192/256 -0.4435%; ISSE rate 4/256 -0.4403%; early-fast adaptation
  (first 64 visits x2) -0.4392% and wins 10/11. Each is small; they
  stack partially.
- Confidence mixing per component: conf_k_cross=128 helps in combo;
  removing confidence for primary/second/ISSE improves replace
  robustness (wins 11/11) but costs extra (-0.3862% vs -0.4549%), so
  full confidence mixing stays.
- Warm starts (train-fitted, all components, alpha shrinkage):
  -0.4408% vs -0.4358% at w_cross=768 and wins 11/11 (replace 10/1);
  ISSE+cross only -0.4372%. Real but small, and the probe's warm
  cross-context mapping was not updated for key 7 (indices above 31
  fall back to the unknown prior), so a correct warm start may be
  worth slightly more. Not pursued: decoder-known tables are a large
  format surface for ~0.005 pp.
- Quantization audit: essentially neutral. Rounded fractional updates,
  mix rounding, logit shift 3/5, sigmoid interpolation, probability
  quantization/floor, combined correction+local-max delta all within
  +/-0.0002 pp of base. Shipped quantization is not the bottleneck.
  Count cap 512 and ISSE logit lr_den=25 looked better on `extra` but
  collapsed on `replace` (leaf-selection artifacts); rejected.
  Local-max window 16 rejected (-0.1752%, replace -0.1488%).

Held-out confirmation (exact, vs shipped enhanced+cross admission).
Validation gains did not transfer at full strength: the held-out split
is classical/mono-heavy, where the soft/confidence model often loses to
plain enhanced on stream 0 (replace positive on most classical tracks;
per-leaf admission still protects `extra`), while validation is
stereo/speech/jazz-heavy with -2% tracks.

| bundle | validation | held-out extra | held-out wins |
|---|---|---|---|
| key7, w_cross=1024 | -0.4549% | -0.1182% (-193,672 bits) | 39/46 |
| key7 combo (w_primary=384, w_isse=128, conf_k_cross=128) | -0.4754% | -0.1249% (-204,664 bits) | 42/46 |
| key7, w_cross=2048 | -0.4797% | -0.1238% (-202,888 bits) | 39/46 |
| combo + early + maghi=1536 | -0.4939% | -0.1299% (-212,752 bits) | 42/46 |
| maghi=1536 + early + cross_asym0=192 | -0.4853% | -0.1250% (-204,824 bits) | 41/46 |
| combo + early + maghi=3072 + cross_asym0=192 | -0.5109% | **-0.1329% (-217,648 bits)** | 42/46 |

Best bundle cfg: `soft_pb=1,soft_cross=1,soft_pmb=1,soft_lm=1,
conf_k=512,w_cross=1024,odds512=1,cross_key=7,early_visits=64,
early_mult=512,cross_w_maghi=3072,w_primary=384,w_isse=128,
conf_k_cross=128,cross_asym0=192`. Held-out per-track range
[-1.358, +0.000]%; gains concentrate in stereo/speech tracks
(Caruso -1.358%, Komiku level-10 -1.170%) and are near zero on mono
classical. Replace is only -0.1013% (wins 17/46): as an added mode-3
slot it never regresses a leaf, but it is not a replacement for
modes 1/2.

### Verdict (wave-3; superseded — bundle integrated 2026-12-19, see below)

**Not integrated then.** Best held-out gain -0.1329% misses the 0.15%
robust integration gate for this track, despite -0.5109% validation.
A mode-3 implementation (soft contexts, fractional Q8 count states,
key-7 cross contexts, confidence mixing, integer 1/512-logit odds
scaling, sliding-deque local-max mantissa; integer-only decode) was
built and round-trip verified on synthetic mono/stereo (bit-exact,
mono byte-identical between naive and deque local-max), but was not
committed, per the gate. The probe and this record are committed so a
future format-touching round can revive it if (a) a correct key-7 warm
start plus stream-0 improvements close the mono gap, or (b) the gate
is revisited: -0.133% exact, never-regressing per leaf, is a real gain
whose cost is an extra exact encoder trial per leaf and a heavier
decoder probability model. Speed impact was not measured on physical
hardware (shared throttled VM only).

## Probability bundle revival: joint stack clears the gate (2026-12-19)

Same probe, splits and exact scoring as the wave-3 section above
(replication re-verified this round: validation baseline
23,124,095 bits, held-out baseline 163,818,424 bits, `repl`
extra 0 bits, best wave-3 bundle F validation -0.5109% /
held-out -0.1329% / -217,648 bits, all bit-identical).
Components were screened jointly on validation only (11 tracks);
a four-row shortlist was confirmed once on held-out. Probe
extensions this round: correct key-7 warm start (`warm` bit 128,
fitted directly on the 65 key-7 cross contexts with hierarchical
shrinkage toward the parent mag15 x bit frequency), stream-0
overrides (`s0_*`, decoder knows the stream), integerized
feature/table deltas (`delta512=1`, milli-logit deltas rounded
to the 1/512-logit odds table), and exact-result speedups
(confidence-weight tables, constant-divisor ISSE-logit path;
F reproduced bit-identically after them).

What stacked on validation (extra, vs F -0.5109%):

- Confidence mixing off for ISSE only (`conf_k_isse=0`):
  -0.5206%, wins 11/11. The single biggest primitive; removing
  confidence for primary/second instead loses (-0.4959% /
  -0.5047%). Stream-0 confidence-off alone helps (-0.5140%)
  but overlaps `conf_k_isse=0` and drops out of the stack.
- Cross weight for high cross magnitude far beyond the wave-3
  3072: maghi 6144 -0.5186%, 16384 -0.5235%, 24576 -0.5244%
  (flattening; 32768 adds only ~0.0005 pp in the joint
  stack; at mag >= 4 the cross model effectively takes over). With maghi large, base `w_cross`
  wants to fall: 512 beats 768/1024 in the joint stack, and
  `cross_w_mag0=512` adds a little. `cross_w_sig1` overrides
  lose heavily.
- Per-class rates `cross_num=6, isse_num=4`, `early_visits=128`,
  `lr_den=40`, `cs_alpha_milli=100`: each +0.0005-0.002 pp,
  stack partially. Count cap 384 is a leaf-selection artifact
  (extra up, replace collapses), rejected as before.
- Correct key-7 warm start: all-components warm with the old
  mapped cross table -0.5131% on F, correct key-7 table
  -0.5164% (alpha/strength/hierarchy insensitive). Warm is
  worth more in the joint stack than on F (below).
- Significance-density delta (`feat_delta=9`: W8 higher-plane
  significance density /2, 9 buckets, train-fitted delta table
  keyed by stream class x prob32 x bucket x self-sig x density,
  27,648 cells): -0.5263% on F alone, wins 11/11, replace
  wins 11/11. Other feature deltas screened (cross mag/lag,
  local-max variants, visit counts) lose or are neutral;
  feat30 on top of the stack loses.
- Combined correction/local-max table retrain (`table_mode=2`,
  prob64 x lm16, 98,304 cells): -0.5211% on F and helps
  validation in the stack, but **hurts held-out** (below);
  dropped. Feature/table deltas are fitted on shipped-pipeline
  aggregates, not on the stacked pipeline; retraining them on
  the stacked pipeline is a revisit item.

Joint stack (validation extra; H = F + `conf_k_isse=0,
cross_w_maghi=24576, w_cross=512, cross_num=6, isse_num=4,
cross_w_mag0=512, early_visits=128, lr_den=40,
cs_alpha_milli=100`):

| stack | validation | held-out extra | held-out wins |
|---|---:|---:|---:|
| F (wave-3 best) | -0.5109% | -0.1329% (-217,648 bits) | 42/46 |
| H | -0.5464% | -0.1407% (-230,464 bits) | 45/46 |
| H + warm255 | -0.5588% | — | — |
| H + feat9 | -0.5660% | — | — |
| H + warm255 + feat9 | -0.5792% | **-0.1656% (-271,353 bits)** | 45/46 |
| H + warm255 + feat9 + table2 | -0.5835% | -0.1553% (-254,329 bits) | 45/46 |

Held-out per-track range for H + warm + feat9 is
[-1.349, +0.000]%; replace is -0.1580% with wins 45/46
(replace losses 1), so unlike F it is close to a replacement
for modes 1/2, not only a never-regressing extra slot.
Integerizing the feat9 deltas to the 1/512-logit odds table
(`delta512=1`, the decoder-realizable form) is neutral on
validation (-0.5792%, -133,928 vs -133,936 bits).

### Verdict

**Gate cleared: -0.1656% exact held-out vs the 0.15% gate**
(F was -0.1329%), with the table2-free stack
`soft_pb=1,soft_cross=1,soft_pmb=1,soft_lm=1,conf_k=512,
w_cross=512,odds512=1,cross_key=7,early_visits=128,
early_mult=512,cross_w_maghi=24576,w_primary=384,w_isse=128,
conf_k_cross=128,cross_asym0=192,conf_k_isse=0,cross_num=6,
isse_num=4,cross_w_mag0=512,lr_den=40,cs_alpha_milli=100,
warm=255,feat_delta=9,delta512=1`. Revival is justified as
mode 3 (free `u2` slot, per-leaf exact trial, never regresses
a leaf). Integration cost beyond the wave-3 mode-3 model:
decoder-known warm tables (~7k values: ctx/ctx2/sse/isse/
cross7/count-state pseudo-counts/ISSE-logit weights, fitted
on train only) plus the 27,648-cell int8-scaled feat9 delta
table and a sliding significance-density count; one extra
exact encoder trial per leaf. This track's commit scope is
docs/tools only, so core integration (codec/FORMAT/pydecoder,
conformance regeneration, table generation from the train
split, end-to-end byte check) is handed to the coordinator
with this cfg; the unintegrated wave-3 mode-3 patch in
scratch is the starting point but predates conf/maghi/rate/
warm/feat9 changes. Revisit items: retrain feat9 (and warm)
on the stacked pipeline rather than the shipped pipeline;
table2 retrained likewise may stop hurting held-out; MLP
correction stacking on top of this bundle (row-dump support
landed separately) must be measured jointly, not added.
Speed impact not measured on physical hardware (shared
throttled VM only).

## Bundle integrated as mode 3 submode 0 (2026-12-19)

The bundle above was refitted on the corpus-387 train
split only (212 tracks; heldout 111 tracks / 797 leaves /
23,594,686 residuals from e5 hybrid-crop dumps) and
integrated as method-3 mode 3 submode 0, unioned per leaf
with the integer mlp32 (submode 1; docs/NEURAL.md
"Mode 3 integrated"). Exact held-out, 28-bit header
charged: bundle alone -0.1832% (238,150,479 vs
238,587,464 admission bits, 628/797 leaves, 110/111
tracks, range [-1.860, +0.000]%), mlp32 alone -0.1973%,
union **-0.2792%** (791/797 leaves, 111/111 tracks),
clearing the 0.25% union gate. Encoder exact-trials the
bundle at effort >= 5 (mlp32 at effort >= 8) and keeps a
leaf only when the complete payload is strictly smallest,
so no leaf regresses. Normative definition and table
blob SHA-256: docs/FORMAT.md "Method 3 mode 3".

## Bundle refit train+validation, wave-6 union (2026-12-20)

The bundle was refitted on the corpus-387 train+validation
splits (276 tracks) as part of the wave-6 AI round
(docs/NEURAL.md) and integrated as method-3 mode 3 submode 0
with the new mlp48 submode 1. Exact held-out (111 tracks,
797 leaves, 28-bit header): bundle alone -0.1805%
(238,156,751 vs 238,587,464 admission bits, 622/797 leaves,
111/111 tracks; the train-only fit measured -0.1832%),
mlp48 alone -0.2644%, union **-0.3203%** leaf-admission bits e5 hybrid crops (790/797 leaves,
111/111 tracks, whole-file unmeasured), beating the previous union (-0.2792%) by
0.0411 pp. Normative definition and table blob SHA-256:
docs/FORMAT.md "Method 3 mode 3".
