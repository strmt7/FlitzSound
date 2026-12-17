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

(to be filled from probe runs)
