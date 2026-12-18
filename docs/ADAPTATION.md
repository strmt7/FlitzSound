# Adaptation-rate, warm-start and quantization audit (2026-12-17)

Offline audit of every online-adaptive state in the codec: per-class
adaptation rates, warm-start priors, and probability/weight
quantization. Probes: `tools/adapt_probe.cpp` (entropy models) and
`tools/adapt_nlms_probe.cpp` (NLMS/sign-sign cascade). No format
change unless a bundle clears the 0.25% held-out integration gate
(docs/EXTREME.md) robustly; the unused bitplane mode 3 is the
integration vehicle if one does (per-leaf exact trial against
modes 0/1/2, old files unaffected).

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

## Adaptive-state inventory (shipped values)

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
| NLMS mu / sign-sign step | per-segment exact portfolio search (3-bit codes) | zero weights |
| NLMS weight update | factor Q12, truncating delta, e clamp +-65536, energy reg 4096, weight clamp 2^17*32/order | — |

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

### Verdict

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
