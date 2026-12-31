# Wave217 Track2 — H10 not light-feasible as preregistered; H12 lag-windowed LPC KILLED at proxy stage

Scratch only (`~/workspace/flitzsound-work/wave217/track2/`:
PREREG.md written before H12 measurement, `check_h12.py`,
`results.json`). Repo read-only at freeze F `ed230ad`, clean tree,
nothing committed/pushed/built/encoded. Light compute: H12 run
75.5 s wall at nice 10, one track at a time. **No compression gain
claimed**; standing unchanged (held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA).

## 1. H10 stage-1: NOT run — not feasible exactly as preregistered in this slot

Preregistration (wave215/track2): constants (rho family, scale c,
iteration count, ridge) frozen by selection on **train-244 excerpts
only**, then one validation-87 look; segment 16,384/stream, OLS
order 16 vs IRLS, exact optimal-Rice bits, kill r1<0.04%,
advance r1>=0.10%.

Measured timing benchmark (synthetic segment, timing only, labelled;
numpy, this VM): OLS + 8 IRLS iterations + Rice scoring =
**43.0 ms/segment** (Gram X^T W X dominates: 2.39 ms per Gram).
Population arithmetic: validation-87 = 159,571,600 channel-samples
(wave213/track3) ≈ 9,739 segments ⇒ **≈419 s for one validation
config**; train-244 at 244/87 scale ≈ 27,313 segments ⇒
**≈1,174 s per candidate config** for constant selection. Even a
single train config + the one validation look = ≈1,593 s ≈
**26.6 min > the 20-min slot**, before WAV I/O and before any grid
(≥2 configs for a meaningful rho/c/iteration selection doubles the
train term). RAM is not the blocker (one-track-at-a-time arrays are
tens of MB; MemAvailable measured 943 MB during this track) — time
and specification are.

Specification gaps that "exactly as preregistered" cannot resolve
without new decisions (i.e. a preregistration amendment, not
execution): candidate grid and selection rule for rho/c/iterations/
ridge; weight cap (mentioned in risks, not frozen); MAD definition
(per-segment OLS-residual MAD assumed, not stated); segment warm-up /
history handling; Rice zigzag mapping and k search range; partial
tail segments. Choosing these now and calling it the wave215
protocol would be a re-roll. **H10 therefore remains preregistered
and unrun — neither killed nor advanced, no gain claimed.**

Overlap found this track, for the coordinator: H10 substantially
duplicates the already-queued **F1** (Huber/L1 IRLS OLS refit,
`docs/F7_F1_SPEC.md`, hypothesised 0.02–0.10%, screen gated behind
form-2/ai449/D7+D4/D5). Wave215's keyword audit reported no prior
*test*; the F1 design/spec nonetheless exists. H10 stage 1 should
either merge into the F1 screen or be explicitly differentiated
(log-rho vs Huber/L1) by amendment before anyone spends the
train-244 selection compute. A future feasible slot needs: frozen
grid/selection rule + the gaps above closed by amendment, and either
a ~1 h numpy budget or a validated C/float32 Gram kernel (per-segment
cost is implementation, not intrinsic: 16x16 Gram over 16,384 samples
is 2.2 M FMA/iteration).

H1 remains undecided (unchanged by this track); H11 killed wave216.

## 2. H12 preregistered and kill-tested: KILLED

**H12:** encoder-only portfolio candidate — autocorrelation LPC
order 16 with lag window r_k *= gamma^k (pole-radius shrinkage),
gamma frozen grid {0.98, 0.99, 0.995, 0.999}, coefficients on the
existing shift-12 grid in existing leaf syntax, exact-admit
min{OLS, H12} per segment. Zero new side-info bits, zero decoder
cost, no format change. Distinct from H10/F1 (estimator + spectral
smoothing, objective unchanged), F7 (ridge-to-zero/coefficient
shrinkage, not lag-domain pole shrinkage), G5, H2–H9, H11, D1
(causal). No lag-window/bandwidth-expansion hit in repo docs.

Stage-1 proxy exactly as PREREG.md: validation-87 excerpts,
mid/side streams, 16,384-sample segments (partial tails dropped),
9,635 segments, covariance-OLS arm vs admitted arm, exact
optimal-Rice residual bits + se(q) coefficient bits charged,
warm-up 16 samples excluded both arms. Levinson implementation
self-checked on synthetic AR(2) (recovered 0.886/−0.296 vs true
0.9/−0.3; synthetic only, not in population).

| quantity | exact value |
|---|---:|
| D1 (OLS-arm proxy bits) | 1,804,955,480 |
| admitted bits | 1,804,848,420 |
| saving | **107,060 bits** |
| r1 | **0.00593%** |
| kill gate 0.02% | 360,992 bits |
| advance gate 0.10% | 1,804,956 bits |
| segments won by H12 | 1,165 / 9,635 (gamma wins: 0.98:131, 0.99:50, 0.995:103, 0.999:881) |
| tracks with any saving | 38 / 87 |
| max single-track share | 39.6% (42,388 bits, one track) |
| gamma=1 autocorr arm (attribution, not admitted) | −2.394% vs OLS arm (worse) |

Slices: 16-bit r=0.00846% (71 tracks), 24-bit r=0.00336% (16),
mono r=0.00330% (23), stereo r=0.00622% (64). No slice reaches
0.02%, let alone the 0.3% revisit bar.

**Verdict: H12 KILLED** — r1 0.00593% is 3.4x below the 0.02% kill
gate (and 17x below advance), before cascade/Mode-3 absorption,
which can only shrink it further in an exact trial. Structural
reading: plain autocorrelation LPC is 2.39% worse than covariance
OLS in Rice bits on 16,384-sample segments (windowing/nonstationarity
penalty), and lag-window shrinkage recovers only a sliver of that
gap on 12% of segments — the estimator gap dwarfs the smoothing
effect. Caveats, stated plainly: Rice proxy (not file bytes),
16,384-sample segments vs incumbent 31k–145k leaves, no cascade.
The kill margin (3.4x under kill, all slices <0.01%) is wide enough
that these caveats do not plausibly reverse it; per preregistration
there is no re-look with a retuned gamma grid. Revisit only if the
incumbent estimator moves away from covariance OLS.

## 3. AI / pool / component status (explicit, incl. negatives)

- **AI:** Mode-3 integrated (−0.2792% exact held-out), h48 union
  integrated (−0.3203% leaf bits), h64 FAILED its gate, corpus-449
  untrained (B1–B3/I1–I6 open). H12 touches none of it; its proxy
  denominator is pre-cascade Rice bits, so no double-counting claim
  arises — and it is killed regardless.
- **Pool:** closed negative at scale (leave-one-out ≤0.009%
  charged-negative; N=50–141 charged-negative). Untouched.
- **Component:** templates/VQ/NMF negative; B12 section-copy shipped,
  full-track owed. Untouched.

## 4. Summary

H10 stage 1 was **not run**: exactly-as-preregistered execution
needs ≈26.6 min minimum at measured numpy rates (train-244
selection + one validation look, single config) plus amendment-level
decisions the preregistration leaves open, and it overlaps the
queued F1 screen — merge or differentiate before spending compute.
Instead, **H12 (lag-windowed autocorrelation LPC candidate)** was
preregistered (PREREG.md, before measurement) and kill-tested on
validation-87: exact proxy saving 107,060 / 1,804,955,480 bits =
0.00593% < 0.02% kill gate ⇒ **KILLED**, no stage 2, no gain
claimed, nothing landed under freeze F.
