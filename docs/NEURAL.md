# Autonomous AI compression program

> Historical framing below (2026-12-14) superseded by dated rounds and docs/WAVE105_AUDIT.md. Current: Mode 3 h48 -0.3203% exact held-out leaf-admission bits 111/111 e5 hybrid crops (whole-file unmeasured); h64 gate FAILED 2026-12-22, mlp48 kept; corpus 449, no corpus-449 model trained yet. Queue: held-out 33/33 (26/33 verified at wave-105 audit, pin 2c671d4, pre-h48, partial not a total, runner stopped, remaining 7 blocked (BENCHMARKS)) -> form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2. Pool closed negative to N=141; carrier/same-album-full-track revisit only (excerpt same-album charged-negative). Component/pattern negative except bar-template/B12 (B12 full-track unmeasured). e8 beats Monkey's -c5000 overall, behind OptimFROG max/Sac --high 16-bit: not SOTA.

Owner direction (2026-12-14): integrate autonomous AI into the
software to significantly enhance compression — extensive rounds of
architecture, testing many approaches, creating and training small
AI models. Full permissions, autonomous execution.

## Honest framing

Published evidence: large autoregressive transformers gain ~6.5%
smaller files than FLAC-8 on per-dataset 16-bit music, merely match
FLAC as generalists, and lose on 24-bit; decode is orders of
magnitude slower. The ratio leaders at phone-decodable cost (SAC,
OptimFROG, Monkey's) win via online adaptation: context mixing,
SSE, cascaded adaptive filters, bias correction — "AI" in the
PAQ sense, integer-friendly, no shipped training data.

Binding constraint is MACs/sample, not parameters: stereo 48 kHz
is 96k residual samples/s, autoregressive decode cannot batch.
Budgets: Fast ≤200, Balanced ≤2,000, Archival ≤20,000 MAC/sample.

## Tracks

- **A. Shipped generic neural context model** — tiny QAT int8
  bitplane-logit MLP on top of context mixing; needs ≥100-track
  legally clean corpus before claims.
- **B. Library fine-tune** — per-user local adaptation, model bytes
  charged, exact-size admission (docs/LIBRARY_MODEL.md).
- **E. Encoder-side autonomous search** — DDS/meta-parameter
  optimization against exact coded size, GPU-accelerated; zero
  decode cost. Ship-first track.

## Rounds and gates

0. Infrastructure: residual dumps from real codec, frozen splits,
   reproducible baselines.
1. Cheap strong baselines: bitplane context arithmetic (method 3,
   exact-size admission), context mixing/SSE, bias correction
   (measured negative 2026-12-14 on OLS residuals: bias worsened
   Haydn/Cohen/Rosevere log-magnitude estimate; NLMS already in
   codec, second stage small extra on Cohen/Rosevere only).
2. Architecture screening: MLP ladder, GRU-32/64, bitplane+SSE;
   kill families <0.3% better than round-1 baseline on validation
   or winning only same-album.
3. Corpus expansion + pretraining; ≥1.0% different-artist held-out
   to continue Track A.
4. Quantization: int8 QAT, integer inference, cross-platform
   bit-exact vectors; kill if quantization loss >0.05 bits/residual.
5. Integration: profile flag, exact-size admission, end-to-end
   benchmark vs FLAC-8/WavPack on frozen corpus.

Thresholds: 0.3% keep researching, 1.0% integrate, 2.5%+ headline.
Any >5% general-music claim from a phone-decodable model is a
measurement bug until proven otherwise.

## Rules

Integer-only deterministic decode; no float in normative path.
Exact-size admission per frame/segment: neural path only where
complete coded size wins. Model bytes always charged. Held-out by
artist/album, never by excerpt. Legally clean training data only.

## Round 2 first probe (2026-12-14)

Bitplane MLP (hidden 32, 1,377 params, 8 causal features) trained on
rock/pop + pop/electronic OLS-16 proxy residuals, held-out metal:
11.73 bits/residual vs 12.74 for static plane/significance tables.
The table baseline is weak (no online adaptation), so this is a
screening signal only — the bar is the real codec's arithmetic
coder on real residuals, per round 0/1 gates.

## Probe 2 (2026-12-15, artist-disjoint)

Same MLP trained on 3 Loyalty Freak excerpts, held-out Komiku
(performer-disjoint split): **11.83 bits/residual vs 11.56 table
baseline** — MLP loses cross-artist at this size/features/epochs.
Screening conclusion: tiny hand-feature MLP is not the path;
round 1 logistic mixer + SSE on real residuals remains the bar,
and any trained model needs richer features + far more data.

## Track E headroom probe (2026-12-15)

Encoder-side meta-parameter search upper bound, measured with the
existing CLI (build at main 01797da) on three 20 s excerpts.
Complete bytes, verify-by-readback on every encode. Wall times are
throttled-VM and heavily contended by parallel agents — ratios
only, not speed claims.

| excerpt | e6 auto | e8 auto | e6 f8192 | e6 f32768 | e6 f131072 |
|---|---:|---:|---:|---:|---:|
| Haydn 48k/24 | 2,654,018 (316.5 s) | 2,648,562 (564.0 s) | 2,707,599 | 2,663,120 | 2,648,562 |
| Cohen 44.1k/24 | 2,331,767 (272.0 s) | 2,311,283 (902.9 s) | 2,373,262 | 2,342,629 | 2,311,536 |
| Rosevere 44.1k/16 | 876,592 (155.1 s) | 875,214 (310.0 s) | 877,248 | 878,853 | 893,898 |

Findings:

- Effort 8 vs 6: Haydn -0.21%, Cohen -0.88%, Rosevere -0.16%;
  total -0.47% (5,835,059 vs 5,862,377 bytes) at roughly
  1.8-3.3x wall time. Oracle best-of-these-variants per track
  equals effort 8 on all three, so this variant set shows no
  headroom beyond what effort 8 already captures.
- On both 24-bit excerpts the effort-8 gain is almost entirely
  frame size: e6 with --frame-samples 131072 matches e8 exactly
  on Haydn (2,648,562) and within 253 bytes on Cohen. The other
  effort-8 parameters (autocorrelation candidates, exact-4,
  min-segment 1024) contribute ~0-0.01% there. Rosevere (16-bit,
  frame 16384 at both efforts) shows the non-frame parameters
  alone are worth -0.16%.
- Frame size is the dominant meta-parameter and its optimum is
  material-dependent: 131072 best for 24-bit Haydn/Cohen, worst
  for 16-bit Rosevere (+1.97%); 8192 is bad everywhere here
  (+0.08..+2.02%). Current auto policy (65536 for 24-bit at
  effort >=6, 131072 at >=8, 16384 for 16-bit) is already near
  the measured optimum; a per-track DDS search over frame size
  alone would mostly rediscover it.
- Implication for Track E: a DDS/meta search restricted to
  existing effort/frame knobs has <=~0.5% headroom over effort 6
  on this material, and ~0% over effort 8. Worthwhile search
  must reach parameters the effort ladder does not already vary
  (per-segment NLMS order/mu, decorrelation mode, split policy)
  or make effort-8-quality decisions at effort-6 cost (GPU
  candidate ranking). Zero decode cost still makes it the
  ship-first track, but expected gain is sub-1%, not headline.

## Round 0 residual dump (2026-12-15)

Training data must come from the real codec, not OLS proxies
(probes 1-2 above). `flitzsound encode --dump-residuals <path>`
(or `EncodeOptions.residual_dump_path`) writes a JSONL dump of
the leaves that actually won the encoder portfolio — losing
decorrelation modes, predictor candidates and split alternatives
are discarded with their bitstreams, so the dump describes the
exact published file. Enabling the dump never changes the encoded
bytes (unit-tested); it is not part of the .fls format. Records
are held in memory and written in frame order after
verify-by-readback; `StreamEncoder` truncates + writes the header
at construction and appends per emitted frame.

Schema v1: first line is a header
`{"type":"header","format":"flitzsound-residual-dump","version":1,
"sample_rate","channels","bits_per_sample","effort",
"frame_samples","total_samples"}` (`total_samples` is `null` for
streaming). Each following line is one chosen leaf:

- Context: `frame`, `frame_offset` (samples/channel before the
  frame), `stream`, `decorrelation_mode`, `generalized_k`,
  `stream_bits` (before wasted-bit shift), `wasted_bits`,
  `segment_offset` (within frame), `segment_len`, `depth`.
- Predictor: `predictor_kind` (0 constant, 1 verbatim, 2 fixed,
  3 LPC, 4 pitch+LPC, 5 cross-channel FIR+LPC), `order`, `shift`,
  `coeffs`, `cross_coeffs`, `pitch_lag`, `pitch_gain_q10`,
  `constant_value`.
- Cascade: `nlms` object with `enabled`, `order`, `mu_q14`,
  `stage2_enabled/order/mu_q14`, `signsign_enabled/order/step`.
- Entropy: `entropy_method` (0 Rice, 1 arithmetic, 2 partitioned
  Rice, 3 bitplane; -1 for constant/verbatim).
- Values, all in the wasted-bit-shifted stream domain (the exact
  domain the entropy coder sees): `warmup` + `warmup_values`
  (verbatim history samples at frame start), `primary_residuals`
  (predictor output error, before cascade), `coded_residuals`
  (after NLMS/sign-sign cascade = entropy-coder input; for
  verbatim leaves the stream values themselves; empty for
  constant leaves). For predictor kinds >= 2,
  `len(primary) == len(coded) == segment_len - warmup`, and
  `segment_len` summed over a stream equals the total samples.

Verified 2026-12-15 on the pop excerpt
(`16_soft_and_furious_game_on.wav`, effort 5): 109 leaves over
54 frames, segment lengths sum to 882,000 x 2 channels, per-stream
coverage contiguous 0..882,000, coded+warmup counts exact;
all leaves LPC + NLMS, 38 with sign-sign third stage, entropy
method 3 on 102 leaves / method 1 on 7. Dump file 8.4 MB for
20 s stereo (JSONL is verbose; convert to arrays for training).

## Round 1/2 real-residual MLP probe (2026-12-15)

First trained-model test against the real bar, using round-0 dumps
(`tools/neural_real_probe.py`). Train: 8 excerpts effort 5
(Loyalty Freak 30-33 + Soft & Furious 69-72), 6M bitplane bit-rows
subsampled. Test: performer-disjoint Komiku (44, 45, 75, 76),
32 sampled leaves, 304,920 coded residuals (method 3 on 294,680,
Rice/partitioned on the rest). Bar = exact replication of the
chosen entropy coder per leaf (ideal -log2 p bits, same integer
adaptation): **9.3831 bits/residual**.

Features (26, all decoder-causal in bitplane order): plane/max/
relative plane, significance of self and neighbours +-1/+-2,
neighbour/own higher-bit magnitude buckets, previous bits in the
same plane, leaf metadata (stream, decorrelation, predictor
kind/order, NLMS stage flags/orders, wasted bits, segment length,
depth), position, and — decisive — the current mixer's own
probability (logit) as a correction input.

Results held-out:
- MLP without the mixer-probability feature (hidden 64, 5,761
  params): 9.9546 bits/residual, **+6.09% worse** than current.
  A tiny MLP cannot relearn the online adaptive mixer.
- With correction feature, hidden 64 (5,953 params): 9.3553,
  **-0.30%**.
- Hidden 32 (1,953 params, 3 epochs): 9.3317, **-0.55%**.
- Hidden 16 (721 params, 3 epochs): 9.3334, **-0.53%**.

Interpretation: a tiny shipped MLP as a *correction* on top of the
online mixer generalizes cross-artist on real residuals, ~-0.5%
of entropy-coded size on this slice — above the 0.3% keep-
researching gate, below the 1.0% integrate gate. Cost is the
blocker: 688 MACs/bit-row (hidden 16) x ~16 planes/residual
~= 11k MACs/sample, over the Balanced budget (~2k); archival-only
unless planes are capped / low planes use Rice verbatim, or the
correction is distilled into context tables. Next: train on the
full corpus (all performers except held-out split), cap-plane
variants, int8 QAT check. Not integrated; no format change.

## Cap-plane / gating cost probe (2026-12-15)

Follow-up to the round-1/2 probe (`tools/neural_cap_probe.py`):
same train/test dumps, hidden 16, 3 epochs, 6M train bit-rows,
304,920 held-out residuals, bar 9.3831 bits/residual. The model is
trained on all planes; at inference the correction is applied only
on gated bit-rows and ungated rows fall back to the current mixer's
own probability. Two seeds (42 / 7): all-planes correction is
9.3524 / 9.3352 bits/residual (-0.33% / -0.51%; seed variance is
real, the earlier unseeded -0.53% sits at the good end).
Rows/residual on this slice is 12.53, so all-planes cost is
688 x 12.53 = 8,621 MACs/sample, not ~11k.

| gate | bits/res (s42/s7) | vs current | gain kept | MACs/sample |
|---|---|---|---|---|
| all planes | 9.3524 / 9.3352 | -0.33% / -0.51% | 100% | 8,621 |
| top-4 planes | 9.3948 / 9.3792 | +0.12% / -0.04% | -38% / 8% | 2,752 |
| top-6 planes | 9.3903 / 9.3708 | +0.08% / -0.13% | -23% / 26% | 4,128 |
| top-8 planes | 9.3805 / 9.3607 | -0.03% / -0.24% | 8% / 47% | 5,499 |
| self-significant only | 9.3456 / 9.3447 | -0.40% / -0.41% | 123% / 80% | 4,682 |
| top-4 & sig | 9.3833 / 9.3814 | +0.00% / -0.02% | -1% / 4% | 110 |
| top-6 & sig | 9.3807 / 9.3772 | -0.03% / -0.06% | 8% / 12% | 689 |
| top-8 & sig | 9.3726 / 9.3692 | -0.11% / -0.15% | 34% / 29% | 1,718 |
| low-8 planes (diag) | 9.3447 / 9.3433 | -0.41% / -0.42% | 125% / 83% | 5,499 |
| sig & low-6 | 9.3519 / 9.3539 | -0.33% / -0.31% | 102% / 61% | 3,631 |
| sig & low-4 | 9.3596 / 9.3618 | -0.25% / -0.23% | 77% / 45% | 2,609 |

Findings:
- The correction gain lives in the **low planes and
  already-significant rows**, not the top planes: top-K-only
  correction retains almost nothing (and can hurt). Capping to
  top planes is the wrong direction; the earlier "cap planes"
  intuition is refuted for a correction model (it would apply to
  a from-scratch model, where low planes are near-verbatim).
- Self-significant-only gating keeps most of the gain at 54% of
  rows (4,682 MACs/sample). `sig & low-6` is the best
  cost/retention point measured: -0.33% / -0.31% at 3,631
  MACs/sample, still over the Balanced ~2k budget.
- The only sub-2k gate with real gain is top-8 & sig
  (1,718 MACs/sample, -0.11% / -0.15%) — below the 0.3%
  keep-researching gate on its own. Balanced-profile integration
  needs a cheaper model (fewer features/hidden units) or
  distillation, not just gating.
- **Int8 fake-quant is free**: per-output-channel symmetric int8
  weights (activations float) change held-out CE by at most
  0.0003 bits/residual on every gate/seed (usually 0.0000).
  Quantization is not a blocker; QAT likely unnecessary at
  hidden 16.
- Caveats: inference gating of an ungated-trained model
  (per-gate retraining could specialize and retain more);
  single held-out performer; MACs exclude feature construction
  and the existing mixer. Not integrated; no format change.

## Cheaper correction model probe (2026-12-15)

Follow-up to the cap-plane probe (`tools/neural_cheap_probe.py`):
identical dumps, 6M train bit-rows, held-out Komiku leaves, bar
9.3831 bits/residual. Variants trained on identical rows, two
seeds (42 / 7) per MLP, evaluated all-planes and `sig & low-6`:

| variant | all planes | MACs/samp | sig & low-6 | MACs/samp |
|---|---|---|---|---|
| hidden 8, full 26 feat (297 p) | +0.80% / +0.30% | 3,508 | -0.31% / -0.33% | 1,478 |
| hidden 16, reduced 7 feat (417 p) | -0.51% / -0.47% | 4,812 | -0.34% / -0.34% | 2,027 |
| hidden 8, reduced 7 feat (145 p) | -0.11% / +0.77% | 1,604 | -0.34% / -0.33% | 676 |
| lookup table (1,536 cells) | **-0.40%** | **~0** | -0.30% | ~0 |

Reduced features = mixer logit, plane, self/neighbour +-1/+-2
significance. Findings:

- **The lookup table is the winner on cost**: a learned logit
  correction keyed by (mixer-probability bucket x32, plane bucket
  x24, self-significance), empirical frequency shrunk toward the
  cell's mean mixer probability (alpha=100; alpha 20/500 change
  the result by <=0.01 pp), keeps -0.40% all-planes at ~0
  MACs/sample (table read + add) — inside every decode budget,
  deterministic, no seed variance. Int8 delta (step 1/64 logit)
  is free: identical 9.3457 bits/residual. Only 591/1,536 cells
  were populated by the 6M train rows. In effect this is one more
  SSE-style context stage on the mixer output, learned offline
  instead of adapted online.
- Reduced features do not hurt: hidden 16 / reduced 7 matches
  the full-feature hidden-16 all-planes gain (-0.51% / -0.47%
  vs -0.33% / -0.51%) at 4,812 vs 8,621 MACs/sample, and its
  `sig & low-6` point (-0.34% both seeds, 2,027 MACs/sample)
  sits essentially on the Balanced budget.
- Hidden 8 is unstable all-planes (both feature sets, one seed
  strongly positive) but stable under `sig & low-6`; the
  cheapest MLP point is hidden 8 / reduced 7 gated:
  -0.34% / -0.33% at 676 MACs/sample.
- Int8 fake-quant remains free for every MLP variant
  (|delta| <= 0.0004 bits/residual).
- Caveats: table and MLPs trained on only two performers
  (Loyalty Freak + Soft & Furious); before any integration the
  table must be retrained on the full corpus minus the frozen
  held-out split and re-measured there, and the exact-size
  admission / format-version question decided. Single held-out
  performer. Not integrated; no format change.

## Lookup correction table retrained + integrated (2026-12-15)

Follow-up to the cheap probe: table retrained on the broader
corpus and integrated. Protocol (`tools/train_correction_table.py`):
effort-5 residual dumps from 3 s crops (seconds 8-11) of all 78
extra3+extra4 excerpts; train = frozen split minus held-out
(45 tracks, 9 performers), held-out = 33 tracks, 6 performers
(Andy G. Cohen, Cullah, Musopen Symphony, Jesse Spillane, Kimiko
Ishizaka, Komiku), performer-disjoint via `tools/corpus_splits.py`.
Deterministic leaf subsample capped at 1.2M bit-rows per track:
50.8M train rows, 1,091/1,536 cells populated, alpha=100.

Held-out evaluation is exact ideal bits with the exact integer
transform the codec applies (int8 delta, odds scaling), per leaf
min(current chosen method, corrected bitplane) vs current, method
headers included: 283 leaves, 3,085,094 residuals, current
9.7226 bits/residual, corrected 9.6876, **-0.360%** (method-3
leaves only -0.370%; partitioned-Rice leaves scored at exact
partitioned bits, not the plain-Rice upper bound an earlier
draft of the evaluator used, which overstated the gain as
-0.475%).
so the estimate is stable. Above the pre-committed 0.25%
integration gate, so the table is integrated into the bitplane
coder as the decoder-known constant
`core/include/flitzsound/correction_table.hpp` (generated by the
training script; exact-size admission unchanged, format 0.1
payloads from before this change are not compatible where
bitplane leaves occur). Caveats: 3 s crops, leaf subsampling,
ideal-bits evaluation (range-coder flush/header effects are
second-order and exact admission bounds the downside per leaf).
Exact bytes at effort 5 after integration: Haydn excerpt
2,680,834 -> 2,669,667 (-0.42%), Komiku opening 1,823,803 ->
1,816,631 (-0.39%), pop excerpt 892,858 -> 894,297 (+0.16%,
a regression on that track despite Soft & Furious being in the
train split via other tracks; exact admission bounds each leaf
against the other entropy methods, not against the previous
coder version). Conformance vectors regenerated.

## Richer correction-table keys (2026-12-15, negative vs gate)

Same protocol as the integrated table (45 train tracks / 50.8M
rows, 33 held-out tracks / 283 leaves / 3,085,094 residuals,
current 9.7226 bits/residual, exact integer correction, per-leaf
exact admission; base key reproduces -0.360%). Adding features
to the (prob bucket x32, plane bucket x24, self_sig) key, flat
shrinkage alpha=100 toward cell mean (alpha=500 and hierarchical
shrinkage toward the base-corrected frequency at alpha
100/500/2000 all within 0.01 pp of the alpha=100 number):

| key addition | cells | populated | held-out gain | vs base |
|---|---|---|---|---|
| (base) | 1,536 | 1,091 | -0.360% | — |
| +prev_sig | 3,072 | 1,971 | -0.376% | +0.016 pp |
| +next_sig | 3,072 | 1,870 | -0.395% | +0.035 pp |
| +prev+next | 6,144 | 3,377 | -0.408% | +0.048 pp |
| +prev-magnitude x4 | 6,144 | 3,387 | -0.432% | +0.072 pp |
| +prev-magnitude x8 | 12,288 | 5,335 | -0.435% | +0.075 pp |
| +stream | 3,072 | 1,783 | -0.353% | -0.007 pp |
| +decorrelation mode | 7,680 | 3,669 | -0.339% | -0.021 pp |
| +prev+next+prev-mag x4 | 24,576 | 7,353 | -0.448% | +0.088 pp |
| +prev+next+prev-mag x8 | 49,152 | 10,530 | -0.450% | +0.090 pp |
| +next+prev-mag x4 | 12,288 | 5,865 | -0.450% | +0.090 pp |

Best richer key improves held-out gain by 0.092 pp (hierarchical
alpha=100 on prev+next+prev-mag x8: -0.452%), below the
pre-committed 0.1 pp integration gate, at 32x the table size.
Stream/decorrelation keys hurt. Not integrated; the 1,536-cell
table stands. The neighbour/magnitude signal is real but small —
revisit only with a much larger training corpus.

## New bitplane context signals: local scale + cross-channel (2026-12-16, negative vs gate)

Follow-up to the richer-keys result: the remaining candidate
signals were ones the current model cannot see at all — local
scale (higher-bit magnitude of neighbouring residuals, significance
density, bit density, distance since last one, EMA bit density,
mantissa buckets, position/relative-plane) and cross-channel
residual state (previous stream's coded residual at the same
sample: magnitude bucket relative to plane, its bit at this plane,
sign, local max; stream 0 / mono / missing = unknown bucket, which
is what a decoder retaining the first stream's residuals could
compute). Screened two ways per signal: (1) learned int8 logit
subcell correction on top of the current corrected probability,
keyed by (base cell x signal bucket), hierarchical shrinkage
alpha=100/500/2000 toward the base-corrected mean; (2) an extra
online AdaptiveProb context model keyed by (plane bucket x signal
bucket), mixed three ways (weight 1/5 and 2/6 into the mixer
before correction; weight 1/4 blend after correction, +1 flag bit
charged per leaf). Exact integer replication of the current
coder, per-leaf exact admission against the current chosen method.

Protocol deviation, recorded plainly: fresh effort-5 residual
dumps (3 s crops, seconds 8-11, current long-frame codec) for a
performer-stratified subset of extra3+extra4 — up to 3
hash-selected tracks per performer, all 9 train / 6 held-out
performers retained (21 train / 18 held-out tracks) — instead of
all 78 tracks, because dump generation under parallel-agent
contention was the bottleneck. Two evaluations: the previous
1.2M bit-row cap per file, and all leaves uncapped. The cap is
now a poor protocol: with 65,536-sample frames one leaf is ~1M
rows, so the cap selects ~1 leaf per file and cross-channel gain
depends on whether that leaf happens to be stream 1 (capped
subset-2 run: cross online -0.255% held-out; capped subset-3:
-0.05% for the same variant). The uncapped all-leaves run is the
headline: 243 train leaves / 7,065,233 residuals, 167 held-out
leaves / 5,812,530 residuals, current 10.2644 bits/residual
held-out.

Best held-out results, all leaves, exact admission:

| variant | held-out | train |
|---|---:|---:|
| stack: online cross (mag x bit, weight 2/6) + learned local-max | -0.243% | -0.030% |
| stack: learned local-max + online cross blend 1/4 | -0.224% | -0.031% |
| oracle stream order (cross available both streams) | -0.198% | -0.072% |
| learned local-max (alpha=100) | -0.171% | — |
| learned dens-next / local-mean / higher-ones | -0.124 / -0.114 / -0.107% | — |
| online cross mag x bit alone (best mixing) | ~-0.16% | ~-0.02% |

Findings:

- **Local scale is the robust signal**: learned local-max
  (max higher-bit magnitude bucket in a +-4 window) gains
  -0.171% held-out and every held-out track improves under the
  stack; dens-next, local-mean and higher-ones are the same
  signal in other forms (-0.11..-0.12%).
- **Cross-channel is real but concentrated**: online cross
  context gains up to -1.37% on one Komiku track and -0.42% on
  one Jesse Spillane track, and exactly 0.000% (exact admission
  rejects it leaf by leaf) on Kimiko/Musopen/Cullah material.
  Train gain is only -0.02..-0.03%, so the held-out number is
  composition-dependent and must not be extrapolated.
- Best realizable stack is **-0.243% held-out, below the
  pre-committed 0.25% integration gate**, with a train/held-out
  gap that argues against integrating on this evidence. Not
  integrated; no format change.
- Revisit conditions: full 45/33-track dumps (uncapped leaves),
  mode-gated cross mixing weight (cross hurts where it does not
  help; exact admission currently bounds that per leaf), and
  finer local-max windows/buckets. The local-max learned table
  (1,536 x 8 cells) is the cheapest integration candidate if
  the full-corpus number holds.

## Mixture of experts: gated tiny models (2026-12-16, negative)

Greg's direction: multiple small AI models deeply integrated.
Probe (`tools/neural_moe_probe.py`): 4 tiny MLP experts (hidden 8,
161 params each, 644 total) hard-gated per leaf by decoder-known
features at zero signalling cost — primary gating 2x2 by bit depth
(header bits <=16 vs >16) x residual scale ((max_plane+1) >
0.55*stream_bits; max_plane is in the method-3 header), secondary
(exploratory) sign-sign cascade on/off x scale. Each expert
predicts a logit correction on the current coder's exact corrected
probability (9 features: current logit, plane, relative plane,
self/prev/next significance, prev magnitude, local-max +-4,
position; last layer zero-initialised). Per-expert lookup-table
variant (int8 delta, same 1,536 cells, ~0 MACs) and an oracle row
(best expert per leaf + 2 bits/leaf signalling) bound the gating
headroom. Comparisons: single hidden-8 (same active MACs), single
hidden-16 (similar total params), single lookup table. Int8
fake-quant per expert. Two seeds.

Protocol: frozen split, train 45 tracks / held-out 33 tracks,
effort-5 residual dumps (3 s crops; the dumps34 population the
integrated correction table was trained on — residuals predate
long frames/rounding/gate-depth, recorded plainly; the entropy
coder replicated is the current one, integer adaptation + exact
correction transform + per-leaf flag, verified row-exact against
`train_correction_table.bitplane_rows`). Leaf cap 8,192
residuals/file (small leaves preferred), train rows sampled to
1,453,533, held-out 70 leaves / 270,801 residuals / 3,328,980
rows. Exact ideal bits, per-leaf exact admission against the
current chosen method. Current coder 10.1430 bits/residual.

| variant | held-out | params | MACs/sample |
|---|---:|---:|---:|
| single h16 (s42/s7) | -0.162% / -0.148% | 449 | 5,114 |
| single h8 (s42/s7) | -0.150% / -0.147% | 161 | 1,770 |
| oracle expert +2b/leaf | -0.148% | 644 | 1,770 |
| MoE primary 4xh8 (s42/s7) | -0.141% / -0.138% | 644 | 1,770 |
| MoE primary 4xh8 int8 | -0.141% / -0.138% | 644 | 1,770 |
| MoE secondary 4xh8 | -0.128% / -0.132% | 644 | 1,770 |
| single lookup table | -0.116% | 1,536 | ~0 |
| MoE primary 4x table | -0.081% | 6,144 | ~0 |
| MoE secondary 4x table | -0.040% | 6,144 | ~0 |

Findings:

- **Mixture does not beat single.** At equal active MACs the
  gated experts lose to the single hidden-8 by ~0.01 pp on both
  seeds; the oracle expert choice (-0.148%) shows there is no
  gating headroom to recover — the experts do not specialise
  enough on depth/scale to offset their 4x smaller per-expert
  training sets. Per-expert tables are worse still (data
  fragmentation: -0.081% vs -0.116% single table).
- Int8 fake-quant is free again (identical to 3 decimals).
- Secondary gating degenerated: no held-out selected leaf had
  the sign-sign cascade on in this dump population, so it was
  effectively scale-only 2-expert gating.
- The single-model correction itself (-0.15% at 1,770
  MACs/sample, -0.16% at 5,114) remains below the 0.25%
  integration gate on this protocol; it does not beat the
  local-max table (-0.171%) or the cross+local-max stack
  (-0.243%) measured earlier today.
- Not integrated; no format change. Revisit only with a gating
  signal that actually separates residual regimes (e.g.
  component/genre classification from the signal itself, charged
  signalling) or much larger per-expert training data; depth and
  scale alone do not.

## Neural predictor replacing/augmenting LPC (2026-12-16, negative)

`tools/neural_predictor_probe.py` (NumPy only): tiny MLP, 31 past
values -> hidden 16 GELU -> correction, 529 params, 512
MACs/sample, int8 fake-quant variant. Trained performer-disjoint
(Loyalty Freak 30-33 + Monplaisir 47-49, 20 s excerpts; Adam,
1500 steps x batch 2048, MSE) and tested on 5 s crops (seconds
8-13) of pop (Soft & Furious), Komiku opening, Haydn Lark 24-bit.
Metric is optimal-Rice bits/residual (screening proxy); codec
primary/coded residuals are from effort-5 `--dump-residuals` on
the same crops (primary = OLS LPC, coded = after NLMS/sign-sign
cascade, with decorrelation/segmentation).

Replace mode (predict next sample from past 31 samples):

| excerpt | neural | int8fq | codec primary | codec coded |
|---|---:|---:|---:|---:|
| pop | 9.982 | 9.984 | 4.254 | 3.967 |
| Komiku | 11.921 | 11.923 | 11.242 | 11.011 |
| Haydn 24-bit | 17.781 | 17.795 | 12.945 | 11.209 |

A generic fixed predictor cannot replace per-segment OLS: it
barely beats persistence (pop persistence 9.813) and a closed-form
generic FIR-31 trained on the same pool is likewise far behind
(pop 8.491, Komiku 12.248, Haydn 16.442). Spectrum adaptation is
the whole game at the primary stage; 31 samples of context do not
let a 529-param model infer it. Longer context / online adaptation
would be a different (much more expensive) model class.

Augment mode (predict OLS-32 primary residual, block 16384, from
past 31 residuals normalized by block RMS; oracle block scale,
side-info not charged):

| excerpt | own OLS primary | neural-corrected | codec coded |
|---|---:|---:|---:|
| pop | 4.487 | 4.501 | 3.967 |
| Komiku | 11.590 | 11.576 | 11.011 |
| Haydn 24-bit | 11.960 | 11.948 | 11.209 |

The nonlinear residual stage gains only -0.10..-0.12% where it
gains at all (pop regresses), at 512 MACs/sample, while the
existing backward-adaptive NLMS/sign-sign cascade is 5-13%
ahead of the neural-corrected residuals. Int8 fake-quant is free
(<=0.014 bits, mostly <=0.002) but irrelevant at this gap.
Not integrated; no format change. Revisit only as an
online-adaptive or long-context model, or trained on the codec's
own coded residuals as a post-cascade stage with exact admission.

## Tiny MLP/GRU correction on top of integrated table (2026-12-16, negative vs gate)

Follow-up to the integrated lookup correction table and the
local-scale/cross-channel probe: does a small trained model,
learning a logit correction on top of the *current* corrected
mixer probability (mixer + integrated int8 table), beat the
table alone? Tool: `tools/neural_gru_probe.py` (38 decoder-causal
features: corrected/mixer logits, table delta, plane geometry,
neighbour significance/magnitude, local-max higher-bit magnitude,
significance density, same-plane lag bits, leaf metadata,
cross-channel previous-stream state; C-accelerated exact mixer
replication, verified identical current bits/CE against the
pure-Python replication on a debug leaf).

Protocol: effort-5 residual dumps (3 s crops) for all 78
extra3+extra4 tracks; train = frozen split minus held-out
(45 tracks, 9 performers), held-out = 33 tracks, 6 performers,
performer-disjoint. Deterministic per-track leaf subsample
(cap 6,000 residuals/track, leaves <=8,192 preferred): train
69 leaves / 261,920 residuals / 3,213,508 bit-rows; held-out
39 leaves / 375,378 residuals / 4,733,254 bit-rows
(12.61 rows/residual). Caveat: dumps predate long frames /
gate-depth / round-to-nearest, so the leaf population is from
the older encoder; the entropy coder replicated for evaluation
is the current one including the correction table. Held-out
evaluation is exact ideal bits, model probability Q15-quantized,
per-leaf exact admission against the current coder (min of
chosen method / corrected / uncorrected bitplane, headers
included) with a 1-bit model flag charged per leaf. Current
coder: 10.4114 bits/residual held-out.

| model | params | all-planes | MACs/sample | sig&low-6 | MACs/sample |
|---|---:|---:|---:|---:|---:|
| MLP hidden 16, 2 epochs, 2M rows | 641 | **-0.065%** | 7,868 | -0.012% | 3,523 |
| MLP int8 fake-quant | 641 | -0.065% | 7,868 | -0.013% | 3,523 |
| GRU hidden 8, 300 steps x 16x64 | 1,161 | -0.013%* | 13,766* | -0.004%* | 6,214* |
| GRU int8 fake-quant | 1,161 | -0.017%** | 14,456** | — | — |

*GRU float evaluated on a 12-leaf held-out subset (current
10.4661 bits/residual there) and **int8 on a 6-leaf subset
(current 11.0288), because sequential GRU inference over
4.73M rows was prohibitively slow on the contended VM even
batched/C-accelerated; subsets are not directly comparable to
the full-held-out MLP number, but the GRU is clearly not
ahead of the MLP at ~2x its MACs. Int8 fake-quantization
(per-output-channel symmetric weights) is again free for the
MLP (identical held-out bits to 4 decimals).

Findings:

- On top of the integrated correction table, a richer-feature
  MLP trained across 45 songs retains only **-0.065%**
  held-out — the table already absorbed most of the
  correction signal the earlier -0.33..-0.51% MLP found
  against the uncorrected mixer. Far below the 0.25%
  integration gate, at 7,868 MACs/sample all-planes
  (3,523 gated, where the gain collapses to -0.012%).
- The tiny GRU over same-plane sequences is worse than the
  MLP at higher cost; sequence state adds nothing measurable
  beyond the lag/significance features already in the MLP.
- Not integrated; no format change. A shipped small model
  would need to replace (not stack on) the table+mixed
  contexts, or train on fresh long-frame residuals at much
  larger scale, to have a chance of clearing the gate.

## Full-corpus uncapped correction/local-max retrain (2026-12-16, below gate)

Revisit of the local-scale result above under its recorded
conditions: fresh effort-5 residual dumps (3 s crops, seconds
8-11 of the 20 s excerpts; the 6.1 s Monplaisir excerpt cropped
at its last 3 s) for **all** 78 extra3+extra4 tracks from the
current long-frame codec, **all leaves uncapped** — train
45 tracks / 504 leaves / 13,169,435 residuals / 182.3M bit-rows,
held-out 33 tracks / 384 leaves / 11,096,073 residuals /
147.0M bit-rows, performer-disjoint frozen split. Probe:
`tools/localmax_table_probe.cpp` (exact integer replication of
the bitplane coder and current correction table; per-leaf exact
admission against Rice/partitioned Rice exact bits and
arithmetic ideal bits, method headers charged, bitplane only
where the encoder allows it, >= 256 residuals). Local-max
bucket: max over neighbours j != i, |j-i| <= W of
min(7, bit_width(z_j >> (plane+1))), decoder-causal from higher
planes; int8 subcell delta on top of the corrected probability,
hierarchical shrinkage alpha toward the base-corrected mean.
Also retrained: the base 1,536-cell correction table itself on
all uncapped train rows (alpha=100; 1,138/1,536 cells populated,
996 cells change vs the shipped table, max |delta_q| 61), and
local-max subcells on top of that retrained base.

Held-out, current 10.1517 bits/residual:

| variant | held-out | train (in-sample) |
|---|---:|---:|
| retrained base table alone | -0.008% | -0.025% |
| current + local-max W=2, alpha=100 | -0.145% | -0.224% |
| current + local-max W=4, alpha=100 | -0.176% | -0.264% |
| current + local-max W=8, alpha=100 | **-0.193%** | -0.265% |
| current + local-max W=8, alpha=500 | -0.190% | -0.257% |
| retrained base + local-max W=8, alpha=100 | -0.193% | -0.266% |

Findings:

- The full-corpus uncapped local-max number (-0.193% best,
  W=8) confirms the subset result (-0.171% at W=4; here
  -0.176%) and remains **below the pre-committed 0.25%
  integration gate**. Every held-out track improves at W=4
  (-0.086% Kimiko piano to -0.488% Komiku), so the signal is
  robust — it is simply not large enough alone. Not
  integrated; no format change.
- Retraining the base correction table on uncapped
  current-codec rows buys -0.008% held-out: the shipped table
  (trained capped on pre-long-frame residuals) has not gone
  stale in any material way, and swapping it would churn the
  format/conformance vectors for nothing. Not integrated.
- Wider windows help monotonically (W=2 < W=4 < W=8) but with
  diminishing returns; alpha=100 beats alpha=500 everywhere.
  The remaining candidate from the earlier stack is
  cross-channel online context, whose held-out gain was
  composition-dependent; local-max + cross was -0.243% on the
  subset. If cross is ever integrated, local-max W=8 is the
  natural companion table (12,288 int8 cells, ~0 MACs).

## ICM/ISSE bit-history contexts (2026-12-16, below gate)

Original clean-room adaptation of the published ICM/ISSE idea
(context -> bounded bit-count/history state -> shared adapted
probability table; ISSE: state selects two logit-mixer weights
applied to the mixed probability). No PAQ/ZPAQ code copied;
state designs are ours (`tools/icm_isse_probe.cpp`).

Protocol: fresh effort-5 residual dumps, 3 s crops, extra3+extra4
(78 tracks; frozen performer split 45 train / 33 held-out, no
validation tracks in these manifests), all leaves uncapped,
exact integer replication of the current bitplane coder
(correction-table flag min included), per-leaf exact admission
against the current chosen method (Rice/partitioned exact,
method-1 ideal), variant charged a 1-bit flag. Screening sweeps
ran on a deterministic 15-track train subset (stride 3) under
heavy parallel contention; finalists were re-measured on full
train and full held-out. Current coder: train 9.9513
bits/residual, held-out 10.1517.

What was developed and measured (train-subset admitted gain
unless stated):

- ICM count-state replacing primary ctx (cap 16-1024, alpha
  0.01-1): small caps lose on method-3 leaves (+0.81% cap16);
  large caps win by slower adaptation (cap256/alpha0.05
  -0.100%, cap512/alpha0.02 -0.127%, held-out -0.151%).
- ICM proper (count-state -> shared adapted table, 512 states,
  plane classes 24/8/1, warm/flat init, ctx2 too): ~0% on
  method-3 leaves; shared-table dilution cancels the state
  signal at our context counts.
- Bit-history shared tables (last 4/6/8 bits in context):
  worse on method-3 leaves (+0.04..+0.14%); as an extra mix
  model (weight 2) -0.060% admitted.
- ISSE table (SSE keyed also by primary-context bit history
  2/3/4 bits): -0.045..-0.048%, all tracks win.
- ISSE logit (count-state or 9-bit history selects 2 weights,
  lr 0.003-0.1, plane classes 1/8/24): best single ISSE
  -0.067% (pc1, lr0.01); lr0.1 diverges (+0.40% m3).
- Adaptation-rate controls: rate6 (slower) -0.066% admitted /
  held-out -0.091%; rate4/rate3 lose heavily. Much of the
  ICM-count gain is this same slower-adaptation effect.
- Stacks (developed in full, not quickly rejected):
  rate6 + ISSE-logit -0.105%; + ISSE table -0.131%;
  count256 primary + rate6 + ISSE table + ISSE logit
  **-0.212% train subset, -0.198% full train (45/45 tracks),
  -0.162% held-out (33/33 tracks)**. Variants (both-count,
  pc24, alpha, cap128/512, extra history model) all within
  0.01pp of that stack.

Verdict: best stack is robust (every held-out track improves)
but **-0.162% held-out is below the 0.25% integration gate**;
not integrated, no format change. Decode cost if integrated:
count-state lookup + ISSE table + 2-weight logit stage per
coded bit (float in probe; integerization untested and would
need its own exact measurement). Revisit as a bundle with the
other below-gate entropy gains (local-max table -0.193%,
bias correction -0.205% held-out) under one format change
with joint exact measurement, since these signals overlap
and must not be added arithmetically.

## Joint stack: ICM/ISSE + local-max integrated, bias dropped (2026-12-16)

The bundle revisit above, measured jointly in
`tools/joint_stack_probe.cpp` on one population: fresh effort-5
dumps, 3 s crops, extra3+extra4, frozen performer split 45 train /
33 held-out, all leaves uncapped (held-out 384 leaves, 11,096,073
residuals, current coder 10.1517 bits/residual, replicating the
local-max and ICM probes' baseline exactly). Every combination of
local-max W=8 table (trained per pipeline on train only), ctx-EMA
bias (prev-signed17, decay 2^-6, shrink 8) and the ICM/ISSE stack
was evaluated with per-leaf exact admission. The ICM/ISSE stack is
integerized in the probe (count-state alpha 0.05 as the exact
rational (20*c1+1)/(20*(c0+c1)+2); ISSE logit Q16 weights, Q12
logit / Q15 sigmoid LUTs, lr 0.005 integer updates): integer ICM
alone is -0.162% held-out, matching the float probe, so
integerization is free at this lr (lr 0.01: -0.149%, lr 0.02:
-0.114%, lr 0.0033: -0.164% ICM / -0.314% joint).

Held-out, exact admission (extra-flag semantics; flag-reuse
semantics in parentheses, see below):

| variant | held-out | tracks win/loss |
|---|---:|---|
| local-max | -0.194% (-0.193%) | 33/0 |
| bias | -0.016% (+0.036%) | 19/0 |
| bias+local-max | -0.159% (-0.159%) | 33/0 |
| ICM/ISSE integer | -0.162% (-0.155%) | 33/0 |
| **ICM/ISSE + local-max** | **-0.313% (-0.314%)** | **33/0** |
| bias+ICM/ISSE | -0.124% (-0.110%) | 32/0 |
| bias+ICM/ISSE+local-max | -0.264% (-0.265%) | 33/0 |

Findings:

- The three signals overlap heavily: singles sum to -0.55%, the
  best pair is -0.314%, and adding bias to the pair *hurts*
  (-0.265%). Bias on fresh long-frame dumps is only -0.016%
  (vs -0.205% on the older capped dumps34 population; the
  bias+local-max stack agent independently measured the same
  collapse), so bias is dropped from the bundle. Its revisit
  conditions in docs/CODEC.md stand for other populations.
- ICM/ISSE + local-max clears the 0.25% gate robustly (every
  held-out track improves) and is **integrated** as the method-3
  enhanced model: the existing u1 flag now selects plain (0) vs
  enhanced (1 = ICM count states + ISSE table + integer ISSE
  logit + correction table + local-max table, rate shift 6).
  Flag-reuse semantics measured -0.314% vs -0.313% for an extra
  header bit, so no header change; correction-only leaves lose
  that option, which the measurement shows costs nothing.
  Flag-1 payloads from before this change do not decode with the
  enhanced model (format 0.1, deliberate change, conformance
  vectors regenerated).
- Local-max table (12,288 int8 cells) trained on the train split
  under the integer ICM pipeline, alpha=100; embedded via
  `tools/gen_enhanced_tables.py` into
  `core/include/flitzsound/enhanced_tables.hpp` with the logit /
  sigmoid LUTs, reproduced normatively in docs/FORMAT.md.
- Decode cost: count-state lookup + ISSE table + logit LUTs +
  two odds-scaling divisions per coded bit in enhanced leaves;
  compression-first phase, speed re-optimization deferred.
- Exact complete-file check, effort 5, verify-by-readback + CLI
  test each: pop 874,356 -> 866,899 (-0.85%), Komiku 1,813,095
  -> 1,806,536 (-0.36%), Haydn 2,643,180 -> 2,636,490 (-0.25%),
  Rosevere 882,696 -> 873,851 (-1.00%); total 6,213,327 ->
  6,183,776 (-0.48%). Conformance regenerated (same PCM cases),
  independent Python decoder 12/12.

## Cross-channel stack on enhanced model integrated (2026-12-16)

Follow-up to the local-max/cross evaluation: local-max W8 alone
-0.193% held-out, cross+local-max -0.269% vs the previous
correction model (full-corpus uncapped, exact admission; cross
alone -0.077%). Local-max then landed inside the enhanced
ICM/ISSE model (-0.314%). Cross was therefore re-measured on top
of enhanced (`tools/joint_cross_probe.cpp`, same dumps/split,
local-max retrained per pipeline, cross charged +1 header bit):
enhanced -0.314% held-out, **enhanced+cross -0.467%** (-0.154%
vs enhanced, 27/33 tracks; train -0.505% / -0.084% vs enhanced).
Cross context: AdaptiveProb[24][17] keyed by plane bucket x
(cross magnitude bucket x cross bit, 16 = unknown), mixed
`(2*primary + second + ISSE + 2*cross) / 6` before the ISSE
logit stage; stream 1 only, stream-0 coded residuals retained by
sample index. Integrated as method-3 `u2` mode 2 (0 plain,
1 enhanced, 2 enhanced+cross, 3 refused), encoder exact-trials
every applicable mode per leaf; cross-trained local-max table in
`core/include/flitzsound/cross_localmax_table.hpp`, normative in
docs/FORMAT.md. Conformance vectors regenerated.
Exact effort-6 bytes vs enhanced-only origin (c355d5f): pop
866,630 -> 866,582; Komiku opening 1,805,546 -> 1,805,060;
Haydn 2,627,508 -> 2,627,510 (+2 B mode-field cost, no cross
win); total -532 B, all verified lossless. Conformance 12/12
(CLI + pydecoder).

## Classifier/federation router over expert tables (2026-12-17, negative)

Greg's direction: multiple small AI models, a tiny classifier
routing real segments to experts. Probe
(`tools/classifier_federation_probe.cpp`): because the encoder
already exact-trials every existing entropy mode/predictor per
segment, routing among existing experts cannot beat the portfolio
minimum, so the experts are new models — K=4 class-conditional
int8 logit-correction tables (12,288 cells each, same key as the
shipped local-max table: prob bucket x plane bucket x
self-significance x local-max bucket) applied on top of the
current mode-2 (enhanced+cross) probability, each trained only
on train-split segments of its class. Routers: oracle (encoder
exact-trials all K, class signalled +2 bits/leaf — the upper
bound for any classifier with this expert set); centroid
(nearest of 4 k-means centroids over 8 encoder-side segment
features, +2 bits/leaf); tiny multinomial logistic regression
(8 features x 4 classes = 36 params, trained on
performer-fold-excluded oracle labels, +2 bits/leaf);
decoder-known quadrant router (previous same-stream segment
scale/zero-fraction, 0 signalling) and a decoder-feature
logistic variant (0 signalling). A global K=1 table is the
no-federation control isolating "one more retrained table" from
routing. Proposed format had it won: method-3 mode 3 = mode-2
pipeline + u2 class + expert table (27-bit header accounting,
the codec's own, +2 class bits where signalled).

Protocol: fresh effort-5 residual dumps, 3 s crops, extra3+extra4,
frozen performer split (45 train / 33 held-out, verified against
`tools/corpus_splits.py`), all leaves uncapped (504 train / 384
held-out leaves >= 256 residuals; 13.17M / 11.10M residuals).
Exact integer replication of the shipped bitplane coder (ICM
count states, ISSE + integer logit stage, correction and
enhanced/cross local-max tables from core headers, LUTs taken
from the headers, not recomputed). Current = per-leaf exact
admission min(Rice/partitioned exact, arithmetic ideal, plain,
enhanced, enhanced+cross on stream 1); every router admitted
per leaf against current with signalling charged. Expert-table
shrinkage alpha picked by performer-fold CV inside train only
(alpha=1000 picked; alpha=100 identical to 3 decimals held-out,
reported as sensitivity). Pre-committed gate: integrate only if
a realizable router gains >= 0.25% held-out with a majority of
held-out tracks winning. Current held-out: 10.1043
bits/residual.

| variant | held-out | wins |
|---|---:|---:|
| global table (K=1 control) | -0.009% | — |
| centroid router +2b/leaf | -0.010% | 28/33 |
| logistic router +2b/leaf | -0.010% | 21/33 |
| oracle expert +2b/leaf | -0.013% | 29/33 |
| decoder quadrant router +0b | -0.010% | 29/33 |
| decoder logistic router +0b | -0.008% | 26/33 |
| oracle decoder expert +0b | -0.013% | — |

Train CV (performer-fold-excluded tables) agrees: global
-0.008%, centroid -0.008%, oracle -0.011%, decoder -0.008% at
both alphas. Findings:

- **No federation headroom.** The oracle router — the ceiling
  for any classifier over this expert set — gains only -0.013%
  held-out, and routing adds ~0.001 pp over the single global
  retrained table (-0.009%). The gate is missed by ~25x. The
  shipped correction + cross local-max tables already absorb
  the class-conditional miscalibration these experts could
  express with the same key; what remains is ~0.01%, whoever
  routes it.
- **The classifier itself does not transfer.** Encoder-feature
  logistic oracle-label accuracy is 63.1% on train but 31.8%
  held-out (decoder variant 34.8% / 29.4%, near the 25% chance
  rate); encoder k-means classes are badly shifted held-out
  (largest class 44.4% of train residuals, 76.5% of held-out).
  It does not matter: even perfect routing is worth -0.013%.
- Consistent with the MoE probe (-0.141% gated vs -0.150%
  single, oracle -0.148%): segment-class specialization of the
  entropy correction is exhausted at this key/architecture.
  A federation revisit needs experts that see something the
  current model cannot (new conditioning signal), not a better
  router over same-key tables.
- Not integrated; no format change (mode 3 stays refused).
  Caveats: leaf population is the Dec-16 fresh effort-5 dumps
  (pre-mode-2 portfolio choices; entropy replication is
  current), arithmetic-method comparison is ideal bits, and
  payload byte-rounding is not modelled (same accounting as
  the joint-stack/cross probes).

## B11 charged per-track / pool AI adapter (2026-12-17, negative)

Greg's pooled/per-track small-model direction, measured as a
final-stage logit adapter on top of the current enhanced+cross
probability (`tools/adapter_probe.cpp`): the adapter delta is
applied by the same integer odds scaling as the shipped
correction tables, after mode 1 (stream 0) / mode 2 (stream 1).
Adaptation updates depend only on the pre-adapter probability
and the coded bit, so per-track training on the track's own rows
with the quantized weights charged in full is the realizable
encoder protocol, not leakage. Charge: 8 bits/parameter + 19-bit
header/variant id + 1 bit/leaf flag (a mode-3 signalling design
would make the flag free; charged anyway) + 1 bit/track presence
and 4-bit variant selection for best-of. Per-leaf exact
admission against the current coder (min of other methods exact/
ideal, plain, enhanced, enhanced+cross, 27-bit header).

Protocol: fresh effort-5 dumps, 3 s crops, extra3+extra4, frozen
performer split (45 train / 33 held-out, 384 held-out leaves,
11,096,073 residuals, all leaves uncapped). Replication check:
old-current 10.1517 bits/residual, enhanced+cross 10.1043
(-0.467%), reproducing the joint-cross probe exactly. Adapter
families: lookup tables t128/t256/t512/t1536 (prob-bucket x
plane-bucket x self-sig), tlm256 (prob x local-max x sig),
tplm512, win-only training variants, factorized additive
fact58 (P[32]+L[24]+S[2], SGD), tiny MLP h4/h8 (37/73 params,
7 decoder-causal features, int8 fake-quant, SGD on 150k-row
subsample). Table shrinkage alpha in {10,30,100,300,1000}
chosen per track by exact net (pools: alpha >= 30).

Per-track (train = test track, weights charged per track):

| variant | gross | net | tracks win |
|---|---:|---:|---:|
| t128 | -0.019% | +0.011% | 4/33 |
| t256 | -0.026% | +0.035% | 1/33 |
| t512 | -0.032% | +0.090% | 0/33 |
| t1536 | -0.049% | +0.313% | 0/33 |
| tlm256 | -0.037% | +0.024% | 4/33 |
| tplm512 | -0.029% | +0.092% | 0/33 |
| fact58 | -0.001% | +0.013% | 0/33 |
| mlp4 | -0.001% | +0.009% | 0/33 |
| mlp8 | -0.001% | +0.019% | 0/33 |
| best-of (incl. none) | — | **-0.003%** | 6/33 |

Entropy-coded weights (order-0 entropy of the delta array +
64-bit model allowance, estimate) flip the small tables
marginally negative: tlm256-ent -0.007%, t128-ent -0.005%,
t256-ent -0.004%. Split-half within-track (train first half of
leaves, test second, and reverse; alpha chosen on train half):
gross t128 -0.010%, t256 -0.012%, t512 -0.013%, tlm256
-0.021% — about half the in-sample gain generalizes within a
track; net at 3 s is still positive for every family. Length
scaling (gross per-bit held constant, charge fixed): at 180 s
the tlm256 charge is ~0.001 pp, so split-half gross implies
~-0.02% net on full-length tracks — real but an order of
magnitude below the 0.25% integration gate.

Pool adapters (one adapter trained on the pool, charged once):
all-heldout pool best tlm256 gross -0.013% / net -0.011%
(t1536 gross -0.016% / net -0.005%); per-performer pools best
net Komiku tlm256 -0.027% (gross -0.041%), Cullah -0.014%,
Kimiko -0.012%, Jesse Spillane -0.010%, Musopen t128 -0.005%,
Andy G. Cohen +0.006% (no variant pays). Generic control
(train split -> held-out, charged once): best net -0.002%
(t128/t256/tlm256) — the shipped tables already absorbed the
generic correction; what remains is per-track/pool
miscalibration of ~0.01-0.04% gross.

Findings:

- **The adapter does not pay at 3 s and barely pays at any
  length.** Best realizable per-track policy (exact best-of
  including shipping nothing) is -0.003% on 3 s crops, winning
  on only 6/33 tracks (tlm256 x4, t128 x2; best single track
  Komiku level-10 tlm256 -0.073% net). Even with free weights
  the gross ceiling is -0.049% (t1536 in-sample), and
  split-half/pool/generic gross gains are -0.002..-0.041%.
- **SGD tiny models extract nothing** (fact58/mlp4/mlp8 gross
  -0.001..-0.002% everywhere, per-track and pool): the residual
  miscalibration signal is ~1e-4 bits/row, below SGD subsample
  noise; exact-count table aggregation is the only estimator
  that sees it. A trained adapter would need full-batch/
  aggregate fitting (distillation of the table), at which point
  it is the table with extra steps.
- Local-max keying (tlm256) is consistently the best
  charge-adjusted family, echoing the local-max table result;
  win-only training changes nothing (identical nets).
- Not integrated; no format change. Revisit only as a free
  rider on a pool container that already stores per-pool
  metadata (tlm256, entropy-coded, exact admission: expected
  -0.01..-0.03% on pool material), never as a headline feature.
  Caveats: 3 s crops (charge amortization on full tracks is
  projected, not measured), ideal-bits accounting as in the
  joint probes, leaf population predates mode-2 portfolio
  choices, MLP training is one SGD recipe (150k rows/track,
  3 epochs, Adam lr 0.01).

## Diverse-corpus small-AI correction model (2026-12-17/18)

Greg's priority: create and train a small AI model on super
diverse, reliable real data to greatly enhance compression.
This round deliberately differs from the earlier stacked MLP
(-0.065% held-out) and adapter/classifier probes (~0): training
data is the full licence-verified corpus as of round 6, features
are new multi-scale decoder-causal state the shipped
enhanced+cross model cannot see, and architecture selection is
done on the validation split with held-out touched once.

Data (real only, no synthetic): 141 excerpt tracks with residual
dumps (effort 5, 3 s crops; extra3+extra4 dumps reused, all other
rounds generated identically), frozen performer split
83 train / 11 validation / 47 held-out tracks. Train performers
32, validation 9, held-out 14; depths 16/24-bit, mono/stereo,
44.1/48/96/192 kHz, slices incl. orchestral, piano, chiptune,
hip-hop, metal, electronic, jazz (incl. historical 78 rpm),
speech, choral, folk, world fusion, ambient. Caveat: one
performer-name variant in the manifests ("Czech National
Symphony Orchestra" vs the same with "(Musopen Symphony)")
lands in different splits; recorded, not silently fixed, since
changing splits invalidates prior claims. Extractor
(`tools/ai_diverse_extract.cpp`) replicates shipped plain /
enhanced / enhanced+cross probabilities exactly from core
headers and emits 64 int8-quantized decoder-causal features per
bitplane row: shipped logit, plane/scale, significance
neighbourhood and densities (W=8/32), local-max W=2/8/32,
coding-order bit history/EMA/run length, leaf metadata, full
cross-channel state (signed log-magnitude at lags -1/0/+1,
local cross energy, cross bits at plane-1/plane/plane+1),
component probabilities and their disagreement, ICM count-state
totals/fraction, ISSE history and logit weights, higher-bit
magnitude logs. Training rows: contiguous-chunk subsample,
9.51M train + 1.42M validation rows. Evaluation: deterministic
hash-selected eval leaves (cap ~35k residuals/track before leaf
granularity), per-leaf exact admission
min(current, 28 + model CE) vs current
min(other, plain, enhanced(+cross)) at 27-bit header, model
flag charged +1 bit/leaf.

Architecture search on validation (2 epochs unless noted,
admitted %, 11/11 tracks win for every model):

| model | params | MACs/row | validation |
|---|---:|---:|---:|
| linear | 65 | 64 | -0.0416% |
| mlp16x2 | 1,329 | 1,296 | -0.0829% |
| mlp32x2 | 3,169 | 3,104 | -0.1021% |
| gated32 | 5,249 | 5,152 | -0.0990% |
| mlp64x2 | 8,385 | 8,256 | -0.1084% |
| mlp64x2, 4 epochs | 8,385 | 8,256 | -0.1499% |
| mlp128x2, 4 epochs | 24,961 | 24,704 | -0.1530% |

Causal conv24 was attempted and killed by VM contention before
completing epoch 0; GRU was not rerun (prior round: sequence
state added nothing over lag features). Longer training helps
more than width: mlp64 2->4 epochs -0.108% -> -0.150%
validation, mlp128 buys only +0.003 pp at 3x MACs.

Final: mlp64x2 retrained on train+validation (94 tracks,
10.93M rows), 6 epochs, seed 42, evaluated once on held-out
eval leaves (103 leaves, 47 tracks, 3,799,066 residuals,
49.19M bit-rows, current 9.7209 bits/residual):
**admitted -0.1333%, int8 fake-quant -0.1330%, 46/47 tracks
win** (one track exactly 0.000% under admission). Per-track
range -0.674% (Komiku boss 6) to 0; chiptune/electronic/
hip-hop slices gain most, orchestral/piano least. Weights
(int8 + scales) in `tools/ai_diverse_model.json`; training
script `tools/ai_diverse_train.py`.

Verdict: robustly positive and roughly double the earlier
stacked-MLP result, but **not integrated**: -0.133% is below
the 0.25% integration gate and decode cost is
8,256 MACs/row x 12.95 rows/residual ~= 107k MACs/sample,
which no declared lane can currently justify for 0.13%.
This is not the "greatly enhance" model yet; the probability
correction surface on top of enhanced+cross saturates around
0.13-0.15% even with diverse data, richer features and longer
training. Revisit paths, in order: (1) distill mlp64 into a
table/LUT or mlp16 with the diverse features (mlp16 was
-0.083% validation at 1/6 the MACs); (2) train on full tracks
(not 3 s crops) and all rows (not chunk subsample) at
epochs >= 8 with seed variance; (3) replace rather than stack:
model as the probability primitive inside DDS/e9 search where
its ranking, not just its CE, is optimized; (4) per-track/pool
fine-tune of this diverse-pretrained model with charged delta
weights (B11 adapter was ~0 from scratch; pretrained init is
the untested variant). Caveats: single final seed, eval-leaf
subset population (not full held-out files), 3 s crops,
ideal-bits CE accounting as in joint probes, int8 is
fake-quant (no integer inference implementation measured).

## B6 reversible residual companding bijection per class (2026-12-18, negative)

EXTREME B6: a learned monotonic integer bijection on coded
residuals, chosen per segment class, reshapes the distribution
toward what Rice/bitplane coding prices cheapest; gate >= 0.1%
held-out. One mathematical correction first: a strictly
monotonic bijection Z->Z (or N->N) is the identity, so a
realizable "monotonic compander" is a permutation that is only
approximately monotonic. `tools/companding_probe.cpp` therefore
tests 48 exact bijections on the zigzag domain (collision-free
verified on [0, 2^18) x 8 class dummies, plus the analytic
argument per family): shifts +-1/+-2, sign-asymmetry
interleavings (2:1, 1:2, 3:1, 1:3), Gray/inverse-Gray,
within-octave bit/offset reversal, bit swaps, parity-first,
injective tail/power expansion (gaps in the image), and learned
frequency-rank permutations inside [0, N) for
N = 1024/4096/16384/65536, within-octave rank, and magnitude
rank, each per class scheme (global, stream, scale bucket from
leaf max plane, stream x scale, predictor kind, wasted bits).
The decoder would invert the map before reconstruction;
cross-channel contexts always see the original stream-0
residuals. Learned tables are built from train residuals only
and treated as fixed shipped tables (zero per-file charge, like
the correction tables); selection signalling is charged (+1
bit/leaf fixed per class under exact admission,
+ceil(log2(V+1)) bits/leaf for per-leaf variant choice).

Protocol: fresh effort-5 dumps, 3 s crops, extra3+extra4,
frozen performer split (45 train / 33 held-out, 504/384 leaves,
13.17M/11.10M residuals). Exact integer replication of the
shipped bitplane coder; baseline per leaf = min(Rice/partitioned
exact, arithmetic ideal, 27+plain, 27+enhanced,
27+enhanced+cross on stream 1), bitplane only for leaves
>= 256 residuals. Companded leaf = min(Rice exact, arithmetic
ideal, 27+enhanced(+cross)) on transformed residuals
(partitioned Rice omitted for transformed leaves: conservative).
Replication: held-out baseline 10.1043 bits/residual, old
10.1517, reproducing the B11/joint-cross numbers exactly;
identity variant admitted +0.0000%. Two-stage evaluation for VM
budget: all 48 variants screened on a train-leaf subset (142
leaves, 3.88M residuals, every 4th leaf per train track);
candidates (top-6 parametric + top-6 learned + screen-best per
scheme class, 16 total) evaluated on all leaves. Candidate
selection uses train data only.

Screen (train subset, admitted +1b/leaf): best learned
rank65536@stream -0.0177%, octrank@stream -0.0149%,
rank65536@scale -0.0148%; best parametric shift1 -0.0017%;
every other parametric family >= -0.0013% (asymmetry, Gray,
tail/power expansion, bit swaps, parity all ~0.0000% admitted).
Full evaluation:

| variant / policy | train | held-out | wins |
|---|---:|---:|---:|
| shift1 admitted +1b | — | -0.0020% | 32/33 |
| rank65536@stream admitted +1b | -0.0165% | -0.0001% | 11/33 |
| rank65536@stream always-on | — | +0.1561% | — |
| per-class streamXscale (train-chosen) | -0.0222% | -0.0009% | 23/33 |
| per-class scale, parametric-only | -0.0018% | -0.0017% | 30/33 |
| per-leaf selection, parametric (3b/leaf) | -0.0031% | **-0.0033%** | 33/33 |
| per-leaf selection, learned (4b/leaf) | -0.0241% | -0.0003% | 21/33 |
| per-leaf selection, all 16 (5b/leaf) | -0.0260% | -0.0031% | 33/33 |

Findings:

- **Gate missed by ~30x.** The best realizable policy, per-leaf
  selection among the parametric candidates with signalling
  charged, gains -0.0033% held-out (33/33 tracks) against the
  0.1% gate. Per-class selection (the B6 hypothesis as stated)
  gains at most -0.0017% held-out parametric-only and -0.0009%
  with learned tables included.
- **Learned rank permutations do not transfer.** They are the
  best family on train (-0.0165% single variant, -0.0241%
  per-leaf selection) and collapse held-out (-0.0001% /
  -0.0003% admitted; always-on +0.13..+0.17% for every learned
  candidate). Exact admission rescues them to ~0 by almost
  never firing. The train frequency order inside [0, N) is
  mostly performer-specific detail, and permuting values
  destroys the magnitude/significance structure the bitplane
  contexts price. Charging the table makes it worse, not
  better: rank65536@stream is a 2.10 Mbit shipped table;
  charged once per pool it would add +1.87% to this held-out
  set, charged per track it is absurd. This is distinct from
  the closed sparse-rank lane (per-file occupied-set map,
  docs/CODEC.md): here the map is free and it still fails,
  because the permutation itself does not generalize.
- **The only transferable signal is a per-leaf DC shift.**
  shift+-1/+-2 are the top held-out variants, per-leaf picks
  are 221/229 shifts, and the gain is stable train->held-out
  (-0.0031% -> -0.0033%). It concentrates in low-scale leaves
  (scale bucket 0: -0.0109%; stream 1 x scale 0: -0.0170%).
  That is residual-mean/bias correction wearing a companding
  costume: if it is ever harvested, it belongs in predictor
  bias signalling, not in a companding mode, and at -0.003%
  it does not justify a format change on its own.
- Class schemes are partly degenerate on this population
  (all held-out leaves have wasted_bits = 0; 99.7% of residuals
  are predictor kind 3), so kind/wasted conditioning was
  effectively untested beyond the global table. Scale and
  stream x scale are the only schemes with real population in
  every class, and neither rescues the learned tables.
- Not integrated; no format change. Revisit only if a future
  entropy coder is materially less adaptive than the current
  context-mixing bitplane coder (companding gains come from
  coder shape-mismatch, and the measured mismatch here is
  ~0.003%), or as a by-product of a bias-signalling design.
  Caveats: candidate set was train-screened on a leaf subset
  (non-candidate variants have screen numbers only, all
  >= -0.0061% except the candidates), ideal-bits accounting as
  in the joint probes, leaf population is the Dec-16 fresh
  effort-5 dumps, 3 s crops.

## B10 context-tree weighting over bitplane states (2026-12-18, below gate)

Original clean-room implementation of the published CTW idea
(Willems/Shtarkov/Tjalkens): Bayesian averaging over all prunings
of a context tree instead of committing to one context depth or
one state partition. Probe `tools/ctw_probe.cpp`; no third-party
code. Three families, all final-stage on the shipped
enhanced(+cross) probability, rows from the adapter-probe cache
(exact shipped mode-1/mode-2 probabilities in coding order,
effort-5 dumps, 3 s crops, extra3+extra4, frozen performer split
45 train / 33 held-out, all leaves uncapped; held-out baseline
10.1043 bits/residual, replicating the adapter/classifier
probes). Per-leaf exact admission min(current, 28 + variant CE)
vs current min(other, 27+plain, 27+enhanced, 27+cross), variant
charged +1 header bit/leaf. Hyperparameters screened on a
15-track train subset (stride 3, baseline 10.0696); held-out
evaluated for finalists. Pre-committed gate: >= 0.25% held-out.

Families: (H) online history CTW — per stream key (plane,
plane x primary-context, plane x sig, plane x prob-bucket,
plane x local-max, spatial lags within a plane vs previous bits
of the same context subsequence), binary tree over previous
coded bits, KT node estimators, exact CTW weight-ratio recursion
maintained in log2 domain; (S/T) online state-tree CTW — multiway
tree over decoder-causal state (S: plane > sig > local-max >
prob-bucket > prev/next-sig; T: prob-bucket earlier), same
weighting recursion; (O) offline state-tree CTW — per-node int8
logit-delta experts fitted on train only, BIC marginal
likelihoods, CTW recursion giving static per-node mixture
weights, deepest-only expert as no-weighting control. Online
predictions blend with the shipped probability by weight w
(probability or logit blend); optional count cap with halving
(forgetting). Composite C blends two CTWs at w/2 each.
Verification: `ctw_probe selftest` checks the online recursion
against the brute-force weighted marginal likelihood from final
counts (diff 0.004 bits over 4,000 synthetic bits; synthetic
data used for verification only, all compression numbers are
real corpus).

Train-subset screening (admitted %): history keys beat spatial
lags (plane x context subsequence D6 w1/2 -0.066%, spatial/plane
-0.028%); depth 8 > 6 > 4; KT alpha 0.5 > 0.05; beta 0.5 ~
beta 0.25; logit blend ~ probability blend; pure CTW (w=1) is
far worse in row CE (+0.88..+1.32%) and only admission saves it.
Count-cap forgetting helps everywhere (cap 1024: history
-0.066% -> -0.079% at D8, state tree -0.046% -> -0.055%);
cap 256/512/2048 all worse than 1024 for the composite.
Best train-subset variant: composite history(D8) + state tree,
cap 1024, w=3/4 total, -0.093%. Note several history variants
have positive row CE but negative admitted gain: the encoder
trials CTW per leaf and keeps only leaves where history helps.

Held-out, exact admission (33 tracks, 11,096,073 residuals):

| variant | held-out | wins | row CE |
|---|---:|---:|---:|
| state tree S, cap1024, w3/8 | **-0.048%** | 33/33 | -0.051% |
| state tree S, integerized | **-0.048%** | 33/33 | -0.052% |
| composite H(D8)+S, cap1024, w3/4 | -0.034% | 25/33 | +0.030% |
| composite, integerized | -0.035% | 25/33 | +0.029% |
| composite H(D6)+S, cap1024, w3/4 | -0.034% | 24/33 | +0.033% |
| history H(D8), cap1024, w1/2 | -0.028% | 22/33 | +0.084% |
| history H(D6), no forgetting, w1/2 | -0.020% | 19/33 | +0.150% |
| offline O S-tree CTW, shrink100 | -0.004% | 32/33 | -0.005% |
| offline O S-tree, integerized | -0.004% | 32/33 | -0.005% |
| offline O deepest-only control | -0.005% | 33/33 | -0.006% |
| offline O T-tree CTW | -0.005% | 32/33 | -0.006% |
| offline O S-tree depth 3 | -0.000% | 21/33 | +0.000% |

Findings:

- **Below gate, not integrated.** Best held-out is the online
  state tree at -0.048% (every track wins, per-track
  -0.009..-0.242%), ~5x below the 0.25% gate. The train-subset
  winner (composite) does not transfer as the best variant
  (-0.034% held-out): its history component is the
  selection-driven, track-variable part, while the state tree
  is the robust part. Consistent with ICM/ISSE bit-history
  (-0.162% for the whole stack pre-integration) and the
  classifier/adapter results: the shipped enhanced+cross model
  already absorbs most of what context weighting over these
  states can express.
- **Offline CTW weighting adds nothing**: -0.004% vs -0.005%
  for the deepest-only table at the same key. Whatever
  miscalibration remains in the shipped tables is ~0.005% at
  this state partition, however it is averaged.
- **Integerization is free** (state tree -0.048% float and
  integer; composite -0.034% / -0.035%; offline identical):
  Q23 node probabilities with Q24 reciprocal-table KT updates,
  Q12 log2 weight ratios, Q15 sigmoid-LUT mixture weights,
  integer mixture. One measured trap: Q15 node probabilities
  freeze once counts grow (the incremental KT update truncates
  to zero), which cost almost the entire gain (-0.001% instead
  of -0.021% on the check track); Q23 fixes it and the
  selftest integer-vs-float gap drops to 1e-6 bits/bit.
- Decode cost if ever integrated: state tree is 6 node visits
  per coded bit (31,177 nodes, epoch-stamped reset, ~0.5 MB
  state) in admitted leaves only; composite adds a
  192-stream x 512-node history tree. That is heavy for
  -0.05%; revisit only as a rider in a bundle with other
  below-gate entropy gains under one format change, with joint
  exact measurement (signals overlap; do not add percentages).
  Caveats: 3 s crops, ideal-bits accounting as in the joint
  probes, leaf population predates mode-2 portfolio choices,
  screening subset is 15 of 45 train tracks.

## Distill / full-track / fine-tune follow-up (2026-12-18, below gate)

Revisit paths (1), (2) and (4) of the diverse-corpus round,
same frozen performer split, same per-leaf exact admission
min(current, 28 + model CE) vs shipped enhanced+cross, model
flag +1 bit/leaf, int8 = per-output-channel symmetric weight
fake-quantization (activations float; no integer inference
implementation measured, so this is not yet a normative
integer decode path). Selection on validation (11 tracks,
18 eval leaves, 828,168 residuals, current 8.6784
bits/residual); held-out (47 tracks, 103 leaves, 3,799,066
residuals, 49.19M bit-rows, 9.7209 bits/residual) touched
once for the final model and the train-only students below.
Real licence-verified data only; clean-room. Two VM restarts
killed runs mid-flight; checkpoints/notes were recovered and
partial models are labelled partial, never silently completed.

Longer training (train -> validation, seed 42): mlp64x2
ep8 -0.1799% (int8 -0.1793%), ep12 -0.1900% (int8 -0.1897%),
11/11 wins, vs ep4 -0.1499% and ep2 -0.1084% before.
Final mlp64x2 retrained train+validation ep12: held-out
**-0.1613% float, -0.1610% int8, 46/47 tracks win**, range
-0.879% (Komiku boss 6) to 0.000% (Caruso), vs the ep6
final -0.1333% / int8 -0.1330%. Longer training is worth
+0.028 pp held-out; still below the 0.25% integration gate
at 8,256 MACs/row (~107k MACs/sample), so **not integrated**.

Students (train-only, ep12 unless noted; held-out therefore
handicapped vs the train+validation teacher, declared):

| model | MACs/row | validation | held-out int8 |
|---|---:|---:|---:|
| mlp64x2 (teacher) | 8,256 | -0.1900% | -0.1610% (final) |
| mlp32x2 | 3,104 | -0.1880% | -0.1582% |
| mlp16x2 | 1,296 | -0.1707% | -0.1373% |
| mlp16x2 distilled ep8 | 1,296 | -0.1679% | -0.1363% |
| mlp8x2 | 584 | -0.1513% | -0.1186% |
| additive LUT distilled ep12 | 0 | -0.0796% | not run |
| additive LUT plain ep16 | 0 | -0.0681% | not run |
| mlp16 feat16 subset | ~400 | -0.0693% | not run |

Int8 costs <=0.001 pp everywhere. Distillation (soft-target
weight 2 against the mlp64 teacher) helps at equal epochs
(mlp16 ep8: -0.1679% vs plain -0.1574% validation) but plain
ep12 (-0.1707%) still beats distilled ep8, and held-out
distilled ep8 (-0.1363%) does not beat plain ep12
(-0.1373%): distillation is a training-speed trick here, not
a better student. Distilled mlp16 resumed to ~ep12 total (declared schedule change: ep1 checkpoint + 10 epochs at lr1.4e-3) measures -0.1686% (int8 -0.1687%) validation, still not beating plain ep12 -0.1707%. The additive LUT student
(8,249 entries, 1-D + selected pair tables, int8 deltas at
1/1024 logit; 1/64 measured too coarse) keeps only ~42% of
the teacher gain at 0 MACs/row. mlp32 is the efficient
frontier: 98% of the teacher held-out gain at 38% of the
MACs, before its own train+validation final. A 16-feature
subset loses half the gain; feature pruning is dead.

Full-track training: literal effort-5 full-track dumps for
the 94 train+validation tracks are infeasible on the
throttled VM (>100 s per 3 s crop at e5). Proxy instead:
fixed mid/side + LPC16 + NLMS32 predictor over full tracks
(`tools/ai_fulltrack_residuals.cpp`, keep-every-16 segments,
94 tracks, held-out never encoded), same extractor/features;
proxy enhanced bits/residual +1.9% vs real e5 on the probe
track, so it is a different residual population, declared.
mlp16 pretrained 4 epochs on proxy full-track rows, then
fine-tuned 8 epochs on real crop rows: -0.1402%
(int8 -0.1409%, 11/11) validation, vs plain mlp16 ep8
-0.1574% / ep12 -0.1707%. Proxy full-track pretraining
hurts: the proxy residual population is different enough
that its features mislead the correction model, and no
held-out claim is made for it.

Fine-tuning: per-profile (decoder-known bits x stream, no
signalling) fine-tune of mlp64 ep12 hurts or ties
(ep1 lr5e-4 -0.1843%, ep2 lr1e-3 -0.1897% vs global
-0.1900% validation). Per-track/pool charged int8 delta
adapters on the pretrained mlp64 (leaf-disjoint same-track
training rows, exact admission, entropy/raw charge):
every kind hurts gross, before charge, on leaf-disjoint
validation (generic -0.1900%): scale +0.0035 pp gross
(+0.0082 net of entropy charge), head +0.0184 (+0.0555),
film +0.0117 (+0.0673), filmhead +0.0205 (+0.1197), 0/11
tracks win for every kind; pool adapters hurt more
(+0.018..+0.060 pp gross). Last/full retraining was not
evaluated: its raw int8 charge alone (33.8k/67.1k bits per
track vs ~653k current bits/track on validation eval leaves)
is 5.2%/10.3%, which no gross gain in this family can pay.
Selection on validation therefore rejects per-track/pool
fine-tuning and no held-out adapter run was made. The
pretrained-init variant is as dead as the from-scratch B11
adapter.

Verdict: the correction surface saturates near -0.16%
held-out / -0.19% validation for this feature set; no
variant clears the 0.25% gate, and decode MACs remain the
blocker for the teacher. If a future lane wants this gain,
mlp32 (3,104 MACs/row, int8-lossless) is the candidate to
finalize, not mlp64. Tools: `tools/ai_distill_train.py`,
`tools/ai_lut_train.cpp`, `tools/ai_fulltrack_residuals.cpp`,
`tools/ai_distill_fulltrack.py`, `tools/ai_pertrack_finetune.py`,
`tools/ai_eval_fast.cpp` (GELU/softplus LUT evaluator,
reproduces torch validation numbers exactly to 0.0001 pp),
`tools/ai_pertrack_eval.cpp` + `tools/ai_convert_adapters.py`
(zero-adapter control reproduces generic exactly).
Caveats: single seed for finals (seed-7 final died at ~ep6
in a restart and was not used), eval-leaf subset population,
3 s crops for the real rows, ideal-bits CE accounting,
students held-out are train-only, proxy full-track residuals
are not portfolio residuals.

## Tiny GRU correction, archival exact-admission revisit (2026-12-18, negative)

Re-ask of the 2026-12-16 tiny-GRU result against the current
enhanced bitplane model (ICM + ISSE logit stage + correction
table + local-max table, replicated exactly in C from
BitplaneModel, non-cross mode), at archival exact-admission
terms: the GRU would occupy the currently-refused bitplane
mode 3, so no extra flag bit is charged. Tool:
`tools/gru_archival_probe.py`. Protocol: effort-5 residual
dumps over the diverse corpus, performer-disjoint split
(train 82 tracks / 103 stream-0 leaves / 738,304 residuals as
8192-residual windows, 8.83M bit-rows; held-out 46 tracks /
57 leaves / 393,148 residuals, 4.83M bit-rows). GRU hidden 8
(489 parameters) over coding-order bit rows, 10 decoder-causal
features (current logit, plane bucket, significance triple,
local-max and prev-magnitude buckets, same-plane lag bits,
relative plane), output a tanh-bounded logit delta initialized
at zero (starts exactly at the current coder); 400 Adam steps,
batch 8 x 128 rows after 64 warm-up rows, seed 7. Held-out
evaluation is stream-0 only (no cross-channel mode, so the
current-coder baseline is exact): ideal bits, Q15-quantized
probabilities, per-leaf admission against
min(Rice, partitioned Rice, current bitplane) with headers
charged.

Result: current 9.7509 bits/residual held-out; GRU-admitted
9.7509 (**-0.001%** float, **-0.001%** int8 fake-quantized;
bitplane-only +0.002% both). The sequence state adds nothing
measurable on top of the current model -- two orders of
magnitude below the 0.25% integration gate, and below even
the -0.013% subset figure from before the local-max table
absorbed the remaining correction signal. Not integrated; no
format change (mode 3 stays refused). The archival exact-
admission construction would bound the downside at zero
bytes, but a shipped GRU costs ~500 parameters of decoder
state machinery and sequential per-bit inference for a
measured -0.001%; revisit only if a future entropy model
removes the correction/local-max tables the GRU would then
replace, or with training at a scale where the MLP line
(-0.16% held-out int8, 2026-12-18) also clears the gate.

## mlp32 integer inference, seed variance, bundle union (2026-12-19)

Candidate from the distill section: mlp32x2, 3,104 MACs/row,
train-only ep12 checkpoint (validation -0.1880% float /
-0.1877% int8 fake-quant; held-out eval leaves -0.1582%
fake-quant). Four questions: exact integer inference (int8
was fake-quant with float activations), seed variance,
joint measurement with the wave-3 probability-primitives
bundle (-0.1329% held-out exact, docs/ADAPTATION.md; never
add percentages), and the integration decision vs the
0.25% gate with an exact admission design. Same frozen
performer split, real licence-verified data only, clean-room.
Two VM restarts killed runs mid-flight (seed training at
ep5/ep6, first full-population extraction and exact pass);
relaunched/resumed as declared below, partial results never
silently completed.

### Integer inference is exact and free

Normative integer form (`tools/ai_mlp_int_export.py` spec,
`tools/ai_int_mlp_eval.cpp` evaluator): int8
per-output-channel weights; int32 MAC accumulators
(worst-case bounds 1,040,384 / 33,292,288 / 33,292,288;
observed maxima on the full held-out population 60,491 /
1,944,526 / 1,985,837); int64 requant multipliers (65/row
against 3,104 MACs/row); Q12 pre-activations; GELU LUT over
[-8,8] step 1/256 with linear interpolation, Q10 hidden
units; output delta in 1/512-logit units clamped to
+-2048 (clamp hits 16,206 / 224.4M full-population rows,
0.007%); shipped integer odds scaling with an
exp(delta/512) table. No floating point at decode; weights
3.1 KB, tables ~24 KB. Verification: an independent NumPy
integer reference in the exporter reproduces the C++
evaluator's delta_q9 bit-for-bit on 200,000 validation rows
(0 mismatches), and the evaluator's exact range-encoded
bundle payload total reproduces the wave3 probe's exact
variant total bit-for-bit (163,652,967 bits, full held-out
population).

Measured (per-leaf exact admission, ideal bits unless
stated; flag28 = model flag +1 bit/leaf as before, mode3 =
free mode-3 u2 slot, 27-bit header):

| population | integer | float / fake-quant |
|---|---:|---:|
| validation flag28 | -0.1879% (11/11) | -0.1880 / -0.1877% |
| validation mode3 | -0.1881% | -- |
| validation exact mode3 | -0.1871% | -- |
| held-out eval leaves flag28 | -0.1584% (45/47) | -0.1582% fake-quant |
| held-out eval leaves mode3 | -0.1587% | -- |
| held-out full leaves flag28 | -0.1542% (47/47) | not measured |
| held-out full leaves mode3 | -0.1545% | -- |
| held-out full exact mode3 | -0.1532% | -- |

The integer pipeline costs at most 0.0002 pp against float
and is slightly better than fake-quant on held-out; exact
range coding costs ~0.001 pp against ideal bits. The
full-leaf population (507 leaves, 47 tracks, 224.4M rows,
extractor `--eval-cap-res` raised so every leaf is emitted)
gains a little less than the hash-selected eval subset
(-0.154% vs -0.159%): subset numbers in this line of work
overstate by ~0.005 pp for the MLP and much more for the
bundle (below).

### Seed variance

Two more runs (seeds 7 and 123, same recipe: train-only,
ep12, lr 2.8e-3, bs 16384; both killed by VM restarts at
ep6 and resumed for the remaining 5 epochs at lr 1.4e-3
OneCycle, a declared schedule change against seed 42's
clean 12-epoch cosine) evaluated on validation:

| run | float | int8 fake-quant | integer flag28 |
|---|---:|---:|---:|
| seed 42 (clean) | -0.1880% | -0.1877% | -0.1879% |
| seed 7 (resumed) | -0.1863% | -0.1867% | -0.1869% |
| seed 123 (resumed) | -0.1860% | -0.1860% | -0.1862% |

All 11/11 tracks. Run-to-run range is 0.0020 pp float /
0.0017 pp integer -- small against the 0.19% gain and
against the gate margin below; the resumed runs sit
~0.002 pp behind the clean run, which may be schedule
rather than seed. Seed variance does not threaten the
candidate; it also cannot rescue the gate decision.

Caveat found while running this: `ai_distill_train.py`
creates the model before `train_chunked` calls
`manual_seed(seed)`, so `--seed` controls data order only;
initialization is uncontrolled per-process randomness.
Run-to-run variance below is therefore real, but seed
labels do not reproduce initialization. Not fixed here
(fixing changes the recipe against the seed-42 numbers);
fix before any final-model training run.

### Bundle stack fails; bundle union is the design

Bundle per-row probabilities were dumped for the MLP rows
(wave3 probe `WAVE3_DUMP` / `WAVE3_DUMP_ALL`, leaf identity
verified against leaves.csv by track/ordinal/stream/n, bit
alignment verified on every matched row: 0 mismatches).
Baseline and bundle replicate exactly (163,818,424 adm
bits; bundle extra -0.1329%, -217,648 bits). One held-out
track (28_michael_dubruiel_emergence) has MLP rows but no
probe dump, so bundle populations are 501 leaves / 46
tracks. Ideal bits, mode-3 header 27 (union 28 with its
submode bit):

| variant | eval leaves (102) | full leaves (501) |
|---|---:|---:|
| mlp32 integer | -0.1565% (44/46) | -0.1537% (46/46) |
| bundle | -0.1852% (24/46) | -0.1328% (44/46) |
| stack: odds_scale(p_bundle, delta) | -0.1028% (42/46) | -0.1156% (46/46) |
| union: per-leaf min(bundle, mlp) | -0.3070% (46/46) | -0.2514% (46/46) |

- **Stacking double-counts.** Applying the MLP delta
  (trained to correct the shipped probability) on top of
  the bundle probability is worse than either alone on
  both populations: the bundle already absorbs much of the
  correction the delta encodes. A scaled-delta stack
  (alpha < 1) or retraining on bundle features might do
  better; neither was measured, and union already captures
  most of the joint gain, so stack is not the design.
- **Union gains are nearly additive**: singles sum to
  -0.2865% full-population, union -0.2514%, overlap only
  0.035 pp. The two models correct largely disjoint leaf
  populations (bundle wins concentrate in stereo/speech,
  MLP wins are broad: 46/46 tracks).
- **Eval subsets overstate the bundle badly** (-0.185%
  eval vs -0.133% full): the hash-selected cap-35k leaves
  overweight the tracks where soft contexts win. Any future
  gate measurement in this area must use full leaf
  populations.
- **Exact union: -0.2478%** (163,412,512 exact bits vs
  163,818,424 exact current admission bits, full
  population; per-leaf min(current, 28 + exact payload)
  over bundle/MLP, real BinaryRangeEncoder payloads).
  Ideal-bits union was -0.2514%; exact accounting costs
  0.004 pp.

### Admission design and decision

Exact admission design if integrated: bitplane mode 3
(the free u2 slot) plus a u1 submode {bundle, mlp32};
27-bit mode-3 header + 1 submode bit charged per leaf;
encoder exact-trials complete payloads (range-encoded
bytes) for both submodes against Rice / partitioned Rice /
plain / enhanced / enhanced+cross and keeps the smallest,
so no leaf can regress. Decoder cost is the honest
blocker: both probability models must be implemented
(bundle soft contexts / confidence mixing / key-7 cross
contexts, plus the shipped enhanced(+cross) state running
in parallel because the 64 MLP features are defined on
shipped probabilities and components), feature extraction
per row (unmeasured), and 3,104 MACs/row
(~40k MACs/sample/channel at 13.3 rows/residual
full-population; int8 dot products vectorize well on
VNNI/NEON-dotprod hardware but no physical-hardware number
exists). Encoder cost: two extra exact trials per leaf at
archival efforts.

**Decision: not integrated.** The measured candidate
(train-only mlp32, no train+validation final) reaches
-0.2478% exact full-population union, just below the
0.25% gate, at the highest decoder cost of any candidate
in this round. The margin is within the range a
train+validation final mlp32 could plausibly close (the
mlp64 final gained +0.028 pp from longer training plus
train+validation; mlp32 has had neither), so the revisit
condition is concrete: train the mlp32 final
(train+validation, ep12, init seeding fixed), re-measure
exact union on the full held-out population, and integrate
only if it clears 0.25% exact with the admission design
above. Until then mode 3 stays refused and neither model
ships alone (mlp32 -0.154%, bundle -0.133%, both below
their gates).

## Corpus round 8 training readiness (2026-12-19)

Corpus after round 8: 325 tracks, 177 performer strings,
19.99 h total; train 179 tracks / 94 performers /
11.40 h, validation 55 / 41 / 3.50 h, heldout
91 / 42 / 5.10 h (performer-disjoint frozen hash
buckets). That is enough performer diversity to retrain correction
tables / tiny models with a real validation split for model
selection instead of tuning on heldout, provided training uses
full tracks or many crops per track (20 s excerpts alone are
~1.8 h total) and speech/historical/lossy-derived slices are
labelled or excluded per experiment. Remaining gaps: no
multichannel, 8-bit or 32-bit-integer real material; 48 kHz and
modern opera/choir/a-cappella/big-band/bluegrass/flamenco/tango/
bossa/afrobeat slices still thin or missing; MusicNet (CC BY 4.0,
classical chamber) and Common Voice (CC0 multilingual speech,
mp3-derived short clips) remain deferred candidates.

## Corpus round 9 training readiness (2026-12-19)

Corpus after round 9: 387 tracks, 219 performer strings,
24.53 h total; train 212 tracks / 115 performers /
13.67 h, validation 64 / 49 / 3.95 h, heldout
111 / 55 / 6.91 h (performer-disjoint frozen hash
buckets). Round 9 (62 tracks, files 327-388) targeted the
round-8 gaps: historical opera/choir/tango/big-band/swing/
bluegrass transfers and modern samba/flamenco/folk Commons
material, plus 3 new 48 kHz stereo tracks (corpus 48 kHz
stereo 18 -> 21). Still missing/thin: verified modern
afrobeat and bossa nova lossless, modern opera/choir/big-band/
bluegrass (historical transfers only), multichannel, 8-bit
and 32-bit-integer real material; MusicNet (CC BY 4.0) and
Common Voice (CC0) remain deferred candidates. The 53-minute
Daniel William Lawrence full-album WAV (file 387, heldout)
must be cropped, not used as a single training sequence.

## Corpus round 10 training readiness (2026-12-21)

Corpus after round 10: 449 tracks, 261 performer strings,
28.30 h total; train 244 tracks / 137 performers /
15.64 h, validation 87 / 64 / 5.43 h, heldout
118 / 60 / 7.23 h (performer-disjoint frozen hash
buckets; verified with tools/corpus_splits.py over all
11 manifests). Round 10 (62 tracks, files 389-450) was
validation-weighted (32/23/7) to move validation from
64/387 (17%) toward the frozen 20% bucket share while
heldout was already over-represented; it is a deliberately
slice/bucket-selected set, not a random draw. No model was
retrained on corpus 449 in this change; corpus-387 Mode 3
claims are unchanged and must not be quoted against the
449-track corpus. Still missing/thin: licence-verified full
modern afrobeat and bossa nova (only a short bossa guitar
loop added), modern opera/choir/big-band/bluegrass/flamenco
(historical transfers and tuning/field recordings only),
48 kHz stereo (still 21 tracks; round 10 added none),
multichannel, 8-bit and 32-bit-integer real material;
MusicNet (CC BY 4.0) and Common Voice (CC0) remain deferred
candidates.

## Mode 3 integrated: corpus-387 final union (2026-12-19)

The revisit condition above was executed on corpus 387
(round 9; splits train 212 / validation 64 / heldout 111,
performer-disjoint, no corpus-325 assignment changed).
Final models are fitted/trained on the **train split only**
(validation untouched, heldout untouched until measurement):
bundle warm starts + feat9 delta refitted on 212 train
tracks; mlp32x2 retrained ep12, lr 2.8e-3, wd 1e-4,
bs 16384, seed 42 (seeded before model creation) on
13,611,973 integer rows/epoch from e5 residual-leaf dumps.
Dumps cover all 323 train+heldout tracks; crops are the
existing hybrid 1.024-3.072 s excerpts plus 1.024 s crops
for the 75 tracks that had no dump. A VM restart killed
training after epoch 5; it resumed from the per-epoch
checkpoint at epoch 6 with data order and the OneCycle LR
schedule preserved (`--start-epoch`, Adam state fresh).

Exact held-out measurement (111 tracks, 797 leaves,
23,594,686 residuals, 321,942,672 coded-bit rows; real
range-encoder payloads, 28-bit mode-3 header charged per
leaf, per-leaf min against exact current admission
238,587,464 bits):

| variant | exact bits | vs admission | leaf wins | track wins |
|---|---:|---:|---:|---:|
| bundle alone | 238,150,479 | -0.1832% | 628/797 | 110/111 |
| mlp32 alone | 238,116,727 | -0.1973% | 780/797 | 111/111 |
| union min(bundle, mlp) | 237,921,254 | **-0.2792%** | 791/797 | 111/111 |

Union track range [-1.902, -0.050]%; bundle payload
cross-check against the probe dump: 0 mismatches. The
union **clears the 0.25% gate** (-0.2792% exact), so mode 3
is integrated as designed above: method-3 mode 3, u1
submode {0 bundle, 1 mlp32}, exact complete-payload trial
per leaf against Rice / partitioned Rice / arithmetic /
bitplane modes 0/1/2, strictly smaller wins, no leaf can
regress. Encoder emits bundle trials at effort >= 5 and
mlp32 trials at effort >= 8 (decoder accepts either
submode in any stream); cross-channel information is used
only for the second stream of a stereo frame. Tables are
format constants (`mode3_tables.hpp`, canonical packed
blob 70,366 bytes, SHA-256 in docs/FORMAT.md), generated
by `tools/gen_mode3_tables.py`; the Python decoder carries
the identical blob. Decoder cost is unchanged from the
design note: bundle soft contexts plus, for mlp leaves,
the shipped enhanced(+cross) state in parallel, 64 integer
features and 3,104 MACs/coded bit; no physical-hardware
speed number exists (shared throttled VM only). This is a
leaf-admission-bits figure on e5 hybrid crops, not a
whole-file or full-track compression claim.

## Wave-6 round: mlp48 + train+validation final (2026-12-20)

Next training round atop integrated Mode 3 (-0.2792% exact
held-out). Protocol pre-registered before any new measurement:
selection only on the corpus-387 validation split (64 tracks,
untouched by Mode 3; new hybrid e5 residual dumps, 4 crops of
3.072 s + 60 of 1.024 s at 8 s into the 20 s excerpts, same
encoder binary as the Mode 3 hybrid dumps), held-out touched
once for the final exact union, integrate only if the union
beats Mode 3 by at least 0.010 pp (<= -0.2892%) with at least
110/111 track wins. Real licence-verified data only, frozen
performer-disjoint splits unchanged.

Changes tested (train split only, integer-exact evaluation,
flag-28 accounting, 117 validation eval leaves / 64 tracks /
44,232,648 rows; Mode 3 mlp32 baseline on this population
-0.2057%, 63/64 tracks): training rows per track raised from
the 60k cap to 180k chunk-subsampled rows (42.05M rows/epoch),
8 epochs (vs 12 at the old cap), weight EMA, width 32 vs 48,
seed variance. A new C++ trainer (`tools/ai_mlp_train_fast.cpp`,
same loss/rows/OneCycle recipe, LUT GELU in training only)
reproduces the torch epoch-0 loss to 5 decimals and trains
~3x faster on the throttled VM; VM restarts killed runs
mid-flight twice, resumed from per-epoch checkpoints with
Adam state fresh and EMA state restored (declared).

Validation results (integer, 63/64 tracks for every model):

| model | MACs/row | validation |
|---|---:|---:|
| Mode 3 mlp32 (cap60k ep12) | 3,104 | -0.2057% |
| mlp32 cap180k ep8 raw s42 | 3,104 | -0.2395% |
| mlp32 cap180k ep8 EMA s42 | 3,104 | -0.2412% |
| mlp32 cap180k ep8 raw s7 | 3,104 | -0.2444% |
| mlp32 cap180k ep8 EMA s7 | 3,104 | -0.2455% |
| mlp48 cap180k ep8 raw s42 | 5,424 | **-0.2543%** |
| mlp48 cap180k ep8 EMA s42 | 5,424 | -0.2532% |

Seed range ~0.004-0.005 pp; EMA decay 0.998/0.999/0.9995 all
within 0.001-0.003 pp of raw at the final epoch (EMA helps
mid-training: ep4 raw -0.2065% vs EMA -0.2248%). The data
scale-up is the main lever (+0.034 pp at mlp32), width 48
adds +0.009-0.013 pp over mlp32. Richer features and a
bundle-logit stack were not needed to clear the gate and
remain untested in this round; the 64-feature set is
unchanged.

Final models: mlp48x2 cap180k ep8 seed 42 raw weights
(validation-selected variant) trained on train+validation
rows (276 tracks, 54.00M rows/epoch), bundle refitted on
train+validation. Integer export verified bit-for-bit
against the independent NumPy reference (0 mismatches /
200,000 validation rows). Exact held-out measurement, once,
same population as Mode 3 (111 tracks, 797 leaves,
23,594,686 residuals, 28-bit header, per-leaf min against
exact current admission 238,587,464 bits):

| variant | exact bits | vs admission | leaf wins | track wins |
|---|---:|---:|---:|---:|
| bundle alone | 238,156,751 | -0.1805% | 622/797 | 111/111 |
| mlp48 alone | 237,956,583 | -0.2644% | 784/797 | 111/111 |
| union min(bundle, mlp48) | 237,823,269 | **-0.3203%** | 790/797 | 111/111 |

Union track range [-1.936, -0.068]%; bundle payload
cross-check 0 mismatches. The union beats Mode 3
(-0.2792%) by 0.0411 pp, clearing the pre-registered gate,
so the mode-3 tables are replaced: submode 1 is now mlp48
(5,424 MACs/coded bit, encoder trials at effort >= 8 as
before), bundle tables refitted on train+validation (the
bundle alone is 0.0027 pp worse than the train-only fit on
held-out, within refit noise; the union gain is driven by
the MLP). Canonical blob 72,942 bytes, SHA-256 in
docs/FORMAT.md; conformance vectors regenerated. This is a
leaf-admission-bits figure on e5 hybrid crops, not a
whole-file or full-track compression claim. No
physical-hardware speed number exists (shared throttled VM
only).

## Wave-7 round: mlp64 guarded gate FAILED, mlp48 kept (2026-12-22)

mlp64x2 cap180k ep12 seed 42 raw weights, train+validation,
integer export verified 0 mismatches / 200,000 validation rows.
Guarded one-shot held-out measurement (sentinel
2026-12-22T05:15:20Z, model 33,918 B, SHA-256
ba530b031be0ec75eb3225546b11df4abde01e888c2feb09e3bdd1bdd3a2af2e),
same population as wave-6 (111 tracks, 797 leaves, 23,594,686
residuals, exact current admission 238,587,464 bits), finished
2026-12-22T06:08:44Z, gate_rc=3:

| variant | exact bits | vs admission | leaf wins | track wins |
|---|---:|---:|---:|---:|
| bundle alone | 238,156,751 | -0.1805% | 622/797 | 111/111 |
| mlp64 alone | 237,921,703 | -0.2790% | 786/797 | 111/111 |
| union min(bundle, mlp64) | 237,819,397 | -0.3219% | 790/797 | 111/111 |

Pre-registered gate was union <= 237,799,409 bits (-0.3303%,
>=0.010 pp better than mlp48 union 237,823,269) AND >=110/111
track wins. Wins passed (111/111) and all population invariants
held (bundle cross-check 0 mismatches), but union bits missed
the gate by 19,988 bits: mlp64 union is only 3,872 bits
(0.0016 pp) better than mlp48 union, below the 0.010 pp
integration margin. Per protocol: **not integrated, mlp48
remains the shipped mode-3 submode 1 at -0.3203%**, EMA
variants quarantined unevaluated, held-out not re-touched, no
re-run. Width 48->64 alone is therefore not a sufficient lever
at cap180k/ep12; revisit only via isolated width/length
levers, larger cap, new-offset crops, or corpus-449 round with
a fresh pre-registered gate. Leaf-admission-bits figure on e5
hybrid crops, not a whole-file claim.

Selection detail for the wave-7 round above (pre-registered
2026-12-21 before any wave-7 measurement; corpus 387, frozen
performer-disjoint splits, real licence-verified data only):
candidates train on the train split only (212 tracks) and are
selected on validation (64 tracks, 117 eval leaves,
44,232,648 rows, flag-28 integer ideal bits, same population
as wave 6), so validation is untouched by every candidate
even though the wave-6 final fit consumed it. Bar was
>=0.008 pp better than wave-6 mlp48 validation -0.2543%.
Under VM RAM/CPU stagger (nice 10, OMP 3, sequential queue)
the originally queued isolated levers (h64 ep8, h48 ep12,
h48 seed 7) were consolidated before measurement into one
combined candidate, mlp64x2 cap180k ep12 seed 42
(8,256 MACs/row vs mlp48 5,424; width and length not
isolated). Validation: raw -0.2698% (63/64 tracks), EMA
0.999 -0.2679%, i.e. +0.0155 pp over mlp48, clearing the
selection bar; raw weights selected. The MLP alone did
improve on held-out (-0.2790% vs mlp48 -0.2644%), but the
union gain over mlp48 was only 0.0016 pp because the bundle
marginal over the stronger MLP shrank: union overlap, not
MLP quality, is the binding constraint at this width.
Training rows were zstd-packed per 262,144-row chunk
(train 3.03 GB -> 653 MB) with bit-identical smoke weights
vs the unpacked trainer; VM restarts killed runs repeatedly,
resumed from per-epoch checkpoints with Adam fresh and EMA
restored (declared). Corpus round 10 (449 tracks) was not
folded into the final fit: no residual dumps/rows existed
for the new tracks and the bundle refit would have changed;
that is the next round's data lever, with cap360k,
new-offset crops, isolated width/length/seed levers, and
feature additions (bundle-logit retrain) as the declared
revisit set. Seed variance at h64 was not measured
(compute stagger); the 0.0155 pp validation margin is
~3x the h32 seed range (~0.004-0.005 pp), but the held-out
gate result stands as measured.
Corpus-449 follow-up frozen as protocol in
`docs/AI_CORPUS449_FREEZE.md` (§9 wave-25/26/27 pins, §9.8 sealing/guard, §9.9-§9.75 wave-30/32/33/34/35/36/37/38/39/40/41/42/43/44/45/46/47/48/49/50/51/52/53/54/55/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/88/89/90/91/92/93/94/95/96/97 pins; §9.20 registrar split supersedes §9.18.2 pin/sentinel assignment; §9.28 deferred-slot closures/corrections, §9.31 interior enumeration, §9.32 sealed/role/parent pins, §9.33 corrections/recovery/identity pins, §9.34 per-INV table, §9.35 corrections/read-verify classes, §9.36 identity/R-V/executor corrections, still-blocked list remains);
I1-I6 completion owed (R7/helpers/I6 authored inert
uncompiled wave 37; ai449_rows.hpp inert (syntax-checked
wave 38; wave-39 edits deferred/uncompiled); ai449_gate.hpp
writer surface inert wave 39 syntax-check deferred/
UNCOMPILED; §9.19 access-log spec docs-only; no link/smoke
for any; sole includer of ai449_gate/dump.hpp tools/ai_incumbent_parity.cpp; ai449_rows.hpp has no includer
uncompiled), dumps/training blocked
(B1-B3 incl. inheritance verdict+pin/audio mapping,
§9.42-§9.75 still-blocked list + §9.18.3(a) + I2 flags/threads + §9.17 blockers (§9.18.3(c)/(d) resolved wave 45; §9.25 landed wave 46; §9.26 wave 47; §9.27 wave 48; §9.28 wave 49, §9.29 wave 50, §9.30 wave 51, §9.31 wave 52, §9.32 wave 53, §9.33 wave 54, §9.34 wave 55, §9.35 wave 57, §9.36 wave 58, §9.37-§9.75 waves 59-97),
heavy slot/RAM) — no
corpus-449 model trained/integrated yet; corpus-387 Mode 3
claims above unchanged.