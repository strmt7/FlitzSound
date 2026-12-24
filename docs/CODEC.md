# Codec design: beating FLAC honestly

> Status (2026-12-24, wave114, docs/WAVE114_AUDIT.md): measured
> standing is in docs/BENCHMARKS.md. Frozen held-out 33 e8 pin
> `5ae8512` is -4.99% vs FLAC-8, beats Monkey's -c5000 by 0.61%,
> behind OptimFROG max by 1.54% and Sac --high on 16-bit: not
> SOTA. Cumulative-stack e8 re-measure pin `2c671d4` (pre-h48) is
> partial, 26/33 verified at wave-114 audit, not a total. Mode 3
> h48 is -0.3203% exact held-out leaf-admission bits, e5 hybrid
> crops, 111/111, whole-file unmeasured; h64 gate FAILED, mlp48
> kept; corpus 449 (244/87/118), no corpus-449 model trained.
> The design estimates/targets in the opening sections below are
> historical (2026-12-14) unless a dated section says otherwise.

## The honest starting point

FLAC is already close to the practical entropy limit for 16-bit stereo
music. Thirty years of lossless codecs have moved only a few percent
beyond it:

| Codec | Typical size vs FLAC-8 | Notes |
| --- | --- | --- |
| ALAC | ~1-3% larger | Compatibility format, not a ratio target |
| WavPack | ~same | Features (hybrid, DSD), not max ratio |
| TAK | ~2-3% smaller | Very fast decode; closed-source encoder |
| Monkey's Audio | ~2-4% smaller | Slow decode at high presets |
| MPEG-4 ALS | ~2-8% smaller | ISO standard, patent pool, poor adoption |
| OptimFROG | ~4-5% smaller | Conventional ratio leader; very slow, closed |
| SAC | beyond OptimFROG on some corpora | Research codec, extreme encode cost |
| Large neural AR models | ~6-11% smaller on tested stereo music | 90M+ parameter decoder, orders of magnitude slower, worse at 24-bit |

Sources and methodology discussion: Hydrogenaudio lossless comparison,
the OLAC evaluation, and Long/Novack/Donahue (2026), "Benchmarking
Language Modeling for Lossless Compression of Full-Fidelity Audio".
Full citations are collected in [BENCHMARKS.md](BENCHMARKS.md).

Conclusion: **a verified 4-6% advantage over FLAC-8 across diverse
held-out music, at fast Android decoding speed, would place FlitzSound
among the best lossless codecs ever made.** Claims of 20%+ on general
music are not supported by any published evidence and will not be made
here. Where much larger gains are real — speech, mono, tonal/synthetic,
silence-heavy, hi-res sample rates, wasted-bits material — they are
reported as their own slices, never folded into a headline music number.

## Where the gains come from

Techniques, roughly in order of expected value (gains overlap, they do
not add):

1. **Ordinary least-squares prediction** instead of FLAC's autocorrelation
   LPC: optimize the actual segment residual, not a stationary
   approximation. (~1-3%)
2. **Backward-adaptive NLMS cascade** after the forward predictor: the
   decoder repeats the adaptation, so no side information is spent.
   (~0.5-2%)
3. **Generalized joint stereo**: optimal rational mixing coefficient
   and cross-channel prediction — beyond FLAC's mid/side-only
   decorrelation. (Interchannel delay was measured negative and
   is not shipped; see below. ~0.5-2% design estimate.)
4. **Adaptive segmentation**: variable segment sizes chosen by exact
   coded size, long for stationary passages, short at transients.
   (~0.5-2%)
5. **Context-adaptive entropy coding** of residuals: arithmetic,
   partitioned Rice and bitplane modes 0-3 (incl. mode-3
   probability bundle / mlp48 union, bundled C4/C5 escape),
   exact-trialled against Rice where they win. (~0.5-2% design
   estimate; shipped scopes are in the dated sections.)
6. **Pitch/long-term prediction** where exact bit accounting proves it
   pays. (0-2%, material-dependent)
7. **Higher LPC orders** at hi-res sample rates, carefully regularized.
8. **Wasted-bits / sparse-LSB detection** for processed audio (reported
   separately; can be large, must not distort music claims).
9. **Portfolio selection** (the FlitzZip inheritance): frames trial
   multiple encodings — decorrelation modes, predictors, entropy
   coders, segment splits — by exact coded size, header bits
   included. This is not an exhaustive guarantee: some candidate
   sets are pre-ranked to a top-N exact-trial set, so crowding
   regressions are possible and are recorded where measured.
   The never-worse-than-incumbent guarantee holds for the
   additive exact-admission lanes against their incumbent.
10. Bitplane context modelling, the compact learned mode-3
    bundle/mlp48 model and dictionary/repeat matching
    (bar-template kind 7, section-history/B12) have since shipped
    as exact-admission lanes (dated sections below). A large
    neural profile, if ever shipped, is explicitly optional and
    never required for normal playback.

## Profiles (historical design targets, not shipped)

The original Fast / Balanced / Archival profile targets (2-4% /
4-6% / 5-8% vs FLAC-8) were never shipped as profiles: there is
no profile flag in the file. What shipped is encoder effort
0-10 (default 6); effort changes only encoder search, and every
effort produces files any conforming decoder can read. The GPU
accelerator is optional (null by default) and only nominates
candidates for exact CPU selection; it is never required.

## Non-negotiables

- Completely lossless: bit-exact PCM, CRC-32C per frame, SHA-256 of
  canonical PCM in whole-file encodes (streaming encodes carry
  no PCM hash or seek table), verify-by-readback on every encode.
- Integer-only deterministic decoding on Windows x64/ARM64 and Android
  ARM; no floating point in the normative decode path.
- Independent frames (except section-history-flagged files,
  effort >= 8 whole-file, which give up independent frame
  decodability): sample-accurate seeking, streaming, error
  containment.
- Decoder small, dependency-free, fuzzed; encoder may be complex and
  GPU-accelerated, decoder must be fast on a phone.
- No copied code from closed codecs (TAK, OptimFROG are targets, not
  sources); patent-sensitive standardized tools (MPEG-4 ALS, integer
  MDCT) require legal review before any adoption.

## Measured negatives (do not retry without new evidence)

- Coefficient coordinate-descent refinement after OLS quantization:
  +0.019% on Haydn excerpt frames (2026-12-14). Negligible.
- Interchannel delay search (-64..64): best delay is 0 on Haydn,
  Cohen and Rosevere excerpts (2026-12-14). Cross-channel FIR taps
  already cover the useful lag range.
- Library-level shared models: see docs/LIBRARY_MODEL.md verdict.
- Significance-context cold-start priors in bitplane model (self=0
  p=0.08-0.16, neighbour/prev-magnitude raises): mixed, pop -594 B
  but Haydn +769 B, Komiku +42..+619 B at effort 5 (2026-12-15).
  SSE bucket-centre prior alone kept instead.
- Adaptive bitplane mixer weights (online gradient, several learning
  rates): worse than fixed 2:1:1 mix on pop excerpt (894,576 vs
  894,185 bytes, 2026-12-15). Fixed mix kept.

## Screening probe: sign-sign cascade stage (2026-12-15)

Offline only, no codec/format change. Proxy residuals (screening,
not codec residuals): mid/side, per-16384-frame OLS-16 with
shift-14 quantized coefficients, Haydn/Borodin/Cohen/Rosevere
excerpts, first 65,536 samples/stream, stages reset per frame,
metric exact optimal-Rice bits/sample averaged over both streams
and 4 tracks. NLMS stage is an integer replica of the codec
cascade; sign-sign is Q14 weights, `w += step*sign(err)*sign(past)`,
step swept 2..64.

| Configuration | bits/sample |
|---|---:|
| OLS-16 only | 12.083 |
| NLMS 32/4096 | 11.005 |
| NLMS 32/4096 + NLMS 16/2048 | 10.670 |
| Sign-sign 32 alone, best step 64 | 11.141 |
| NLMS 32 + sign-sign 128 step 16 (as 2nd stage) | 10.675 |
| NLMS 32+16 + NLMS 64/1024 (3rd-stage control) | 10.547 |
| NLMS 32+16 + sign-sign 64 step 16 (3rd) | 10.554 |
| NLMS 32+16 + sign-sign 128 step 16 (3rd) | **10.512** |

Reading: sign-sign alone loses to NLMS at equal order, and as a
second stage only ties the NLMS second stage. As a *third* stage
it improves every track (mean -0.158 bits/sample, -1.48% relative
to the 2-stage proxy) and beats the third-stage NLMS control by
0.036 bits/sample. Caveats: OLS-16 proxy is far weaker than the
real predictor portfolio and the proxy NLMS orders (32+16) are far
below effort>=6 codec orders (to 256 plus large second stage), so
the gain will shrink, possibly to zero, on real residuals; Rice
metric, no header/decode-cost accounting (order-128 third stage
adds decode MACs). Verdict: positive screening signal worth one
exact-size codec variant trial behind an effort gate, measured on
real residuals; not evidence for shipping as-is.

## Sign-sign variant sweep (2026-12-15, effort 6, exact bytes)

Single-variant replacement of the third stage, 20 s excerpts,
verified lossless. Pop (16_soft_and_furious_game_on): 64/8
890,576; 64/16 890,569; 64/32 890,587; 128/8 890,848; 128/16
890,665 (previous); 128/32 890,595; 256/8 **890,436**; 256/16
890,686; 256/32 890,562. Haydn: 64/16 2,652,674; 128/16
2,652,611; 256/8 **2,649,215**. Offering both 128/16 and 256/8
crowded exact candidates and lost on pop (890,526). Encoder now
offers only 256/8. Format unchanged (order/step codes existed).

## Gap analysis vs Sac / OptimFROG (2026-12-15)

Matched held-out head-to-head (`467c17c`): OptimFROG max -6.43%
vs FLAC-8 overall vs FlitzSound e6 -4.02%; 16-bit slice Sac
`--high` -13.33% vs e6 -5.69% (Sac ~0.5x realtime decode,
16-bit only; OptimFROG ~3.5x). Sources are public descriptions
only: Sac README/Hydrogenaudio/encode.su author posts (Sac is
MIT-licensed; ideas noted clean-room, no code copied) and
OptimFROG AES/Hydrogenaudio material (closed source, target
only). Ranked implementable gaps, gains overlap and do not add:

1. **Long frames / adaptation persistence (measured prototype
   below, est. 0.6-2%).** Sac's default frame is 20 s; our
   16-bit auto frame is 16,384 samples (~0.37 s), resetting
   NLMS/sign-sign weights, bitplane contexts and OLS side
   information ~54x more often per excerpt. Prototype, effort 5,
   exact bytes, 3x 20 s 44.1k/16 excerpts (pop/Komiku/Loyalty):
   frame 16384 total 4,708,491; 65536 total 4,681,298
   (**-0.58%**, pop -1.36%, Komiku -0.20%, Loyalty -0.58%);
   262144 total 4,677,989 (**-0.65%**). Encode time roughly
   unchanged. Cost is seek granularity/error containment, so
   the product answer is likely decoupling: long adaptation
   state with periodic seek checkpoints, or larger frames only
   at archival effort. This is the highest-value next step and
   needs no format invention beyond frame-size policy first.
2. **Per-frame meta-parameter optimization, DDS-style
   (est. 0.5-2%, encoder-only).** Sac optimizes ~53 predictor
   meta-parameters per frame with DDS (~1000 trials on 20% of
   the frame at `--high`); the author states optimization modes
   buy 1-2% at ~100x compute. We trial a fixed portfolio
   ladder; Track E measured <=0.5% headroom over e6 from
   existing knobs, so DDS must reach per-segment parameters
   (mu/order/step/decorrelation per segment), not just effort
   selection. Zero decode cost; GPU ranking is the enabler.
3. **Deeper/wider adaptive cascade + stereo prediction
   (est. 0.5-2%).** Sac/ALS-class designs cascade up to five
   backward stages incl. an RLS stage and a sign-sign combiner,
   with interchannel prediction inside the cascade (ALS paper:
   interchannel worth ~3% over intra-only; OptimFROG rotation
   preprocessing before stereo prediction averaged 0.23%, up
   to 5.10%, on 51.6 GB CD corpus). Ours: OLS + NLMS + NLMS +
   sign-sign, cross-FIR only as a depth<=1 leaf kind, no RLS,
   no combiner, decorrelation fixed per frame. Patent caution
   applies to ALS-specific structure; generic RLS/combiner and
   per-segment decorrelation are the clean-room route.
4. **Richer bitplane probability estimation (est. 0.5-1.5%).**
   Sac's bitplane coder uses SSE plus multiple logistic-mixed
   probability estimators (PAQ lineage). Ours: 192 contexts +
   SSE + one second model + trained correction table (-0.36%
   held-out). Richer keys on the correction table measured
   only +0.09pp, so the remaining gain needs genuinely new
   context signals (e.g. local scale/energy, cross-channel
   residual state), not more cells of the same key.
5. **Sparse rank remapping (est. ~0% general, large on sparse
   slices).** Sac rank-maps residuals against the occupied
   value set with a transmitted usage map; author/forum
   evidence is it matters mainly for sparse-spectrum /
   lossyWAV-style material and is near-zero on ordinary music.
   Cheap to trial behind exact admission; report as its own
   slice, never folded into headline numbers. Context-
   dependent bias/constant removal (CDCCR in the literature)
   is the related untested variant: our simple bias correction
   already measured negative, so only the context-dependent
   form is worth a probe.

Realistic closure: gaps 1-4 plausibly sum (with overlap) to
2-4% on 16-bit, closing most of the OptimFROG gap and part of
the Sac gap; matching Sac --high on 16-bit likely also needs
its decode-speed sacrifice (~0.5x realtime), which conflicts
with the player-first design. 24-bit already beats Monkey's
Insane and trails OptimFROG by ~1.5pp, so long frames +
meta-optimization are the priority there too.

## Long frames (gap 1, implemented 2026-12-15)

Full matrix, exact bytes, 20 s excerpts pop/Komiku/Loyalty
(44.1 kHz/16) + Haydn (48 kHz/24), throttled VM under parallel-agent
contention (times indicative only; larger frames were not slower):

| effort | 16384 | 65536 | 131072 | 262144 |
| --- | ---: | ---: | ---: | ---: |
| 5 | 7,378,178 | 7,324,412 (-0.73%) | 7,315,441 (-0.85%) | 7,312,757 (-0.89%) |
| 6 | 7,318,790 | 7,281,693 (-0.51%) | 7,276,368 (-0.58%) | 7,269,426 (-0.67%) |
| 8 | 7,316,689 | 7,278,001 (-0.53%) | 7,272,689 (-0.60%) | 7,266,578 (-0.69%) |

Per file, gains are largest on pop (e5 -1.36% at 65536) and Haydn
(e5 -1.00%), smallest on Komiku (e5 -0.20%) and Loyalty at e6
(-0.14%); 262144 occasionally loses to 131072 on a single file
(pop e5, Loyalty e8). Marginal gain past 65536 is ~0.1% per
doubling, so auto frame policy trades it against seek granularity
(frame = smallest seekable/error-contained unit): effort 0-4 keep
~0.37 s rate-based frames, effort 5 uses 65536 (~1.5 s), effort 6-7
131072 (~3 s), effort 8-9 262144 (~6 s), effort 10 whole-file
archival epoch partition trial (nominal 1048576) / streaming
524288 (see the effort-10 section below), scaled with sample rate to
hold durations roughly constant, capped at 2^20. Explicit
`--frame-samples` overrides; the streaming encoder uses the same
policy (a frame must fill before it emits, so streaming latency
scales with frame duration). Versus the previous auto policy
(16384 at 16-bit, 131072 only for 24-bit effort >=6) this is
-0.73% at e5, -0.22% at e6 and -0.33% at e8 on this set. Format
unchanged: frame size was always declared in StreamInfo/seek table.
Decoupling adaptation state from seek checkpoints remains the
further step if the remaining ~0.1%/doubling is wanted without
coarser seeks.
Known regression: Rosevere ambient (44.1 kHz/16) at e5 is 888,026
bytes with auto 65536 vs 885,160 at 16384 (+0.32%); sparse/ambient
material can prefer short frames, as first seen 2026-12-14. An
exact per-file frame-size trial would bound this but multiplies
encode cost; implemented at effort 10 as a per-epoch partition
trial ("Effort 10 archival epoch trial" below), not at e<=9.

## Long-frame gate depth (implemented 2026-12-16)

The db534b6 held-out rerun regressed vs the previous e6 on 8/33
tracks, worst 76_komiku_we_need_a_plan +33,539 B (+2.23%). The
24-bit regressed tracks (54/59/101, +15..+1,211 B) had the same
131072 auto frame before and after, so those are cascade-rounding
candidate reselection; the 16-bit regressions are the long frame.
Root cause: segment portfolio gates are keyed on tree depth,
calibrated when the auto frame was 16384 (depth d = segment of
16384>>d samples). Inside a 131072 frame the same absolute segment
sits 3 levels deeper, so gates silently withdrew candidates:
sign-sign and NLMS orders >64 only on segments >=32768 (was
>=4096), pitch/cross-FIR only >=65536 (was >=8192), DDS and split
depth likewise shifted. Per-file frame-size trial measured at e6
on the 8 regressed tracks + 4 winners (89/100/44/93): exact
16384-frame encodes total 30,116,015 B vs auto 30,049,238 B; an
oracle per-file min(auto, 16384) trial would save 40,437 B
(-0.135% on this regression-biased subset) at roughly double
encode cost. Instead the encoder now starts the segment tree at
a negative gate depth, -floor(log2(nominal_frame_samples/16384))
(nominal frames <=16384 unchanged; partial final frames use the
nominal size, measured better than actual-length gating), making
every portfolio gate a function of absolute segment length again
while decorrelation, wasted-bits and predictor history persist
across the long frame. GPU dispatch
gates and residual-dump depth still use actual tree depth.
Encoder-only, format unchanged, conformance vectors still valid.
Same 12 tracks, e6 exact bytes: gate-depth total 29,936,836 B,
**-112,402 B (-0.374%) vs auto**, beating the oracle frame trial
on 11/12 tracks (44_komiku_opening +41 B vs auto is the only
non-gain; exact-candidate crowding). Worst track recovered fully:
76_komiku 1,540,670 -> 1,501,750 B (-2.53%, also -5,082 B below
its 16384-frame encode); 75_komiku -17,561 B, 45_komiku
-14,333 B, 92_jesse_spillane -11,712 B vs auto. Encode time rises
(solo 76_komiku e6: 95 s auto -> 110 s gate-depth on the throttled
VM; pitch-residual construction is now segment-local instead of
whole-frame to bound the extra pitch candidates). A bounded
per-file frame-size trial is therefore not implemented: it costs
~2x encode for less than the gate fix already recovers. Effort 8
spot check (auto 262144 vs 16384 vs gate-depth, exact bytes):
76_komiku 1,539,742 / 1,500,156 / **1,496,173** (-2.83% vs auto);
92_jesse_spillane 1,856,535 / 1,840,826 / **1,831,933** (-1.33% vs
auto, and now below its e6 gate-depth size, fixing the e8>e6
anomaly on that track). DDS and GPU dispatch keep actual-depth
gating to bound expensive trials per frame. Held-out 33-track
totals with the fix are still owed; do not quote the 12-track
subset as a corpus result.

## Per-segment DDS meta-parameter search (gap 2, implemented 2026-12-16)

Effort >= 8 only, encoder-only, format unchanged. For each segment
at actual depth <= 2 with len >= 8192 (DDS deliberately keeps
actual-depth gating after the gate-depth fix, to bound expensive
meta-search trials per frame), coordinate descent (first
improvement, <= 6 rounds) over the cascade meta-parameters -- NLMS
order/mu, second-stage order/mu/on-off, sign-sign order/step/on-off
-- starting from the best-ranked portfolio variant. Each trial is
scored by exact bitplane-coded size on a 16,384-sample segment
prefix plus cascade header bits; the winner gets one extra exact
full-segment trial (all entropy methods), so DDS adds a candidate
and can never crowd one out. Decorrelation k is per-frame in the
format, so per-segment k would need a format change; a finer
per-frame k ladder (+-16/32/128) was tried and reverted -- the
energy pre-rank displaced better modes from the exact top-3
(pop +187 B, Komiku +180 B vs cascade DDS alone).

Exact bytes, effort 8, 20 s excerpts, throttled VM (times under
parallel-agent contention except where noted):

| excerpt | e8 before | e8 + DDS | delta |
| --- | ---: | ---: | ---: |
| pop (44.1k/16) | 875,658 | 870,845 | -0.55% |
| Komiku (44.1k/16) | 1,811,506 | 1,800,193 | -0.62% |
| Haydn (48k/24) | 2,632,339 | 2,612,361 | -0.76% |
| total | 5,319,503 | 5,283,399 | **-0.68%** |

Encode time roughly doubles at effort 8 (pop alone: 103 s -> 204 s
with the k ladder, similar without); effort 8-9 is the archival
tier, and Sac's optimization modes buy their 1-2% at ~100x, so
this is well inside the archival budget. Variants measured during
development: 8,192-sample prefix scored by all entropy methods
gave pop 871,847 (-0.44%); 16,384 prefix with all-method scoring
and steepest descent gave pop 870,182 (-0.63%) at higher cost.
Remaining headroom: DDS over LPC order/shift and base predictor
choice, deeper segments, and GPU-batched trial evaluation.

## Effort 9 extreme DDS (implemented 2026-12-16/17)

Encoder-only, format unchanged; effort 9 keeps effort 8's
portfolio and adds wider DDS trials, so it can only add
candidates. Steepest descent (<= 24 rounds, neighbour screening
on an 8,192-sample screen, exact bitplane scoring on a
32,768-sample prefix), up to 4 starts on segments >= 65,536,
searchable base-predictor dimension, DDS at terminal segments
down to 8,192 samples, and a parent-leaf DDS trial when a split
only narrowly beats the leaf. Compression-only tier: encode time
is many times effort 8 on the throttled VM (not comparable under
parallel-agent contention).

Exact bytes, verified lossless. 20 s excerpts, e9 vs the e8
baseline of the same pre-enhanced-model tree: pop 863,613 ->
856,083 (-0.87%), Rosevere 877,520 -> 853,260 (-2.76%);
Komiku/Haydn e9 20 s encodes were interrupted by a VM restart
(e8 baselines 1,800,490 / 2,612,121). After rebasing onto the
enhanced-model main, 5 s crops: pop e8 217,102 -> e9 214,540
(-1.18%); Komiku e8 591,975 and Haydn e8 738,205 measured, e9
crops interrupted. Do not pool the 20 s and 5 s figures.

## Effort 9 joint DDS (implemented 2026-12-18)

Encoder-only, format unchanged. The extreme DDS above searched
one segment's cascade+base dimensions in isolation, behind three
heuristics that were never exact-priced: the split energy gate,
the decorrelation energy pre-rank (exact top-3 of 7 modes), and
cold DDS starts per segment. Effort 9 now searches those
dimensions jointly, with every addition exact-admitted so the
joint search is a superset of the previous one:

- **Segment boundaries:** dyadic split exploration is ungated at
  nodes >= 16,384 samples, and a split is accepted only after
  beating the fully DDS-refined parent leaf (previously the
  parent search was paid only when a split won narrowly).
- **Decorrelation:** the generalized-k ladder widens to
  k +/- {32, 64, 128} and the exact trial set grows from the
  pre-ranked top-3 to top-3 plus the next two modes. The finer
  ladder that regressed in the gap-2 experiment did so by
  displacing modes from the exact set; as a superset it cannot.
- **Joint DDS pass:** after the baseline DDS pass, a second,
  deeper pass refines from the incumbent and warm starts only:
  65,536-sample scoring prefix, 16,384-sample screen, top-10
  exact-scored neighbours, fine-grid NLMS mu steps inside the
  descent, order/shift +/-2 steps, finer pitch lag/gain steps,
  and diagonal paired moves (base order/shift/source stepped
  together with cascade rate, order+shift together) when single
  moves stall. Stream 1's scoring is entropy-joint: neighbours
  are scored by the smaller of the plain enhanced and
  cross-conditioned bitplane modes the exact trial may emit.
- **Warm-start:** the previous segment's winning spec (parent
  incumbent into the left child, left winner into the right) is
  an extra exact trial and DDS start. Frames still encode in
  parallel and deterministically; warm state never crosses a
  frame boundary.

Exact bytes, verified lossless (`flitzsound test`), effort 9,
16,384-sample crops at offset 262,144 of the four standard
excerpts, previous e9 vs joint e9 (same binary, joint search
toggled). Full-excerpt e9 encodes were not run: a single
65,536-sample crop already exceeds 400 CPU-seconds of baseline
e9 on the throttled, contended VM, so 20 s excerpts are
multi-thousand-CPU-second encodes at current e9 settings.

| excerpt crop | e9 before | e9 joint | delta |
| --- | ---: | ---: | ---: |
| pop (44.1k/16) | 15,468 | 15,404 | -64 (-0.41%) |
| Komiku (44.1k/16) | 43,370 | 43,168 | -202 (-0.47%) |
| Haydn (48k/24) | 43,671 | 43,545 | -126 (-0.29%) |
| Rosevere (44.1k/16) | 13,894 | 13,601 | -293 (-2.11%) |
| total | 116,403 | 115,718 | **-685 (-0.59%)** |

Encode cost rises several-fold over the previous e9 on these
crops (wall times not comparable under parallel-agent
contention); effort 9 remains the compression-only tier. The
16k-crop frame is a single short frame, so the split and
warm-start gains at the 262,144-sample archival frame size are
unmeasured and likely differ in mix; the additive construction
bounds every frame at or below the previous e9 size.

## Effort 9 wave-3 joint search (implemented 2026-12-18)

Encoder-only, format unchanged. A third search layer on top of the
joint DDS above; the baseline and joint passes are untouched and
every wave-3 addition is an exact-admitted trial, so the search
remains a strict superset of the joint search and cannot enlarge
a file.

- **Wave-3 DDS pass:** after the joint pass, a third pass refines
  from the incumbent and warm starts with a 131,072-sample scoring
  prefix, top-14 exact-scored neighbours, +-2 cascade steps, the
  long sign-sign lane (512/1024, dense/combiner steps, crossing
  the 256 boundary with the step remapped into the target table)
  inside the neighbourhood instead of only as fixed exact trials,
  base order/shift +-3, plain-LPC -> cross-FIR conversion, and
  finer pitch/template lag/gain steps. Scoring is entropy-joint
  in the wider sense: neighbours are priced by the smaller of the
  bitplane modes (plain and, for stream 1, cross-conditioned) and
  exact partitioned-Rice size, the methods the final exact trial
  may emit.
- **Diagonal CMA-ES population phase:** in the wave-3 pass, a
  sep-CMA population (16 samples x 3 generations, deterministic
  per-segment seed) searches a continuous embedding of cascade
  order/rate, sign-sign order/step, base order/shift and pitch
  gain jointly, warm-started at the coordinate optimum. Samples
  are screen-ranked; acceptance is by exact prefix score only.
- **Entropy-aware coefficient coordinate descent:** OLS refits
  minimize squared error, not coded bits, and no earlier search
  moved the quantized coefficients themselves. Each quantized LPC
  coefficient (own + cross taps), the pitch/template gain and a
  global coefficient scale are perturbed, screened by an
  approximate log-magnitude entropy proxy on the primary
  residuals and by exact Rice size through the cascade, and the
  best few (including combined per-coefficient moves) are
  exact-trialled as complete leaves, iterating while they win.
- **Decorrelation coordinate search:** the next two pre-ranked
  modes beyond the joint top-5, then generalized-k coordinate
  steps of +-16/+-8 around the winner (bounded trials, re-centring
  while a step wins), each a complete exact frame encode
  warm-started from the winner's segment specs.
- **Segmentation:** dyadic split exploration ungated one level
  deeper, to 8,192-sample nodes; a split is accepted only after
  beating the parent leaf priced with all DDS passes, fine-mu
  and coefficient descent.

Exact bytes, verified lossless (`flitzsound test`), effort 9,
8,192-sample crops at offset 262,144 of the four standard
excerpts, joint e9 vs wave-3 e9 (same binary, wave-3 bits
toggled by a temporary ablation knob that was removed before
landing; with the bits disabled, pop/Rosevere reproduce the
joint sizes byte-for-byte). 8k crops because the throttled,
contended VM made 16k wave-3 encodes multi-thousand-second
wall-clock jobs; do not pool these with the 16k joint figures
above.

| excerpt crop | e9 joint | e9 wave-3 | delta |
| --- | ---: | ---: | ---: |
| pop (44.1k/16) | 7,959 | 7,959 | 0 |
| Komiku (44.1k/16) | 22,382 | 22,279 | -103 (-0.46%) |
| Haydn (48k/24) | 22,244 | 22,240 | -4 (-0.02%) |
| Rosevere (44.1k/16) | 6,076 | 6,072 | -4 (-0.07%) |
| total | 58,661 | 58,550 | **-111 (-0.19%)** |

Held-out subset (performer-disjoint split, same crop protocol):
Ishizaka BWV 846 prelude (96k/24) 20,631 -> 20,631 (0);
Musopen Brahms symphony 1/iii (48k/24) 20,721 -> 20,714
(-7, -0.03%); total 41,352 -> 41,345 (-0.02%). The standard
Komiku crop is byte-identical to held-out 44_komiku_opening at
this offset, so it is not counted twice. Ablating the
decorrelation coordinate search alone on the Komiku crop costs
57 of its 103 bytes (22,336 without it; without the wave-3 DDS
pass 22,281, without coefficient descent 22,280, without the
deeper split/entropy-joint scoring 22,282), so the stereo
decorrelation trials are by far the largest single contributor
and the other layers are worth 1-3 bytes each on this crop.
Held-out gains are near zero: most of the standard-crop gain is
one Komiku crop, and the joint search has already saturated
most of these dimensions at this scale. Encode cost rises
roughly 3x over joint e9 on these crops (CPU time per crop,
contention makes wall times incomparable); effort 9 remains
the compression-only tier, decode cost and format are
unchanged, and the additive construction bounds every frame at
or below the joint e9 size. That monotonicity is why this
lands despite the small held-out gain: it can only shrink
files, at encode-time cost only.

## Effort 10 archival epoch trial (implemented 2026-12-19)

Encoder-only, format unchanged. Effort 9's remaining frame-level
heuristic was the uniform 262144-sample (~6 s) auto frame: the long-
frame matrix above shows ~0.1% per doubling past 65536 with
occasional per-file regressions (Loyalty e8, Rosevere ambient at
shorter frames), and the adaptation-persistence probe below measured
-0.116% for carrying adaptation state across leaves/frames, with the
recorded cheaper revisit being per-file frame-size policy. Effort 10
is that revisit, at epoch granularity instead of per file:

- **Epoch frame-partition trial.** The whole-file encoder splits the
  file into epochs of the largest candidate frame size and
  exact-encodes each epoch under every candidate partition -- the e9
  auto frame scaled by 1/4, 1/2, 1, 2, 4 (65536..1048576 samples at
  44.1/48 kHz, epoch ~24 s; scaled with sample rate, capped at the
  format's 2^20 record limit) -- keeping the partition with the
  smallest charged bytes (payload + 12-byte record header + 20-byte
  seek-table entry per frame; ties keep the smaller frame). Longer
  frames persist decorrelation, wasted-bits and predictor history
  across what would be frame resets; sparse/ambient epochs can still
  pick short frames. Frame records already may be any size in
  1..2^20 with an exact seek table, so decoders and seeking
  (`decode_range` across partition boundaries is tested) are
  unchanged and error containment follows the chosen record size
  (subject to the usual section-history exception: a winning
  section leaf in the chosen partition sets the must-understand
  flag exactly as at e8/e9); the header nominal frame size
  declares the epoch size. An explicit `--frame-samples`
  overrides and disables the trial. The streaming encoder cannot
  look ahead over an epoch and uses the e10 auto frame (524288,
  ~12 s, at 44.1/48 kHz).
- **Search budget.** The in-frame search budget is e9's exactly;
  the budget scaling at e10 is spent on the partition trial itself
  (~5x e9 encode CPU). Scaling DDS starts/rounds/prefix was
  rejected on monotonicity grounds, not just saturation: extra
  starts refine additively, but they change the incumbent that the
  incumbent-derived later lanes (archival long sign-sign, fine-mu,
  coefficient descent, split acceptance, decorrelation choice)
  build on, so a stronger DDS incumbent can screen out or displace
  a later-lane win and the final leaf is not a strict superset of
  e9's. The measured budget curve is also flattening -- joint DDS
  -0.59% on 16k crops, wave-3 -0.19% on 8k crops but only -0.02%
  held-out (above). A direct rounds/starts curve (12/24/48 rounds,
  4/8 starts, Rosevere 8192-sample crop at offset 262144, exact
  bytes) was attempted 2026-12-19 and not completed: the first e9
  crop encode exceeded 40 CPU-seconds at the contended VM's
  ~4 CPU-seconds/minute share for this agent, so the curve is
  owed, not claimed; it would need an additive-pass construction
  (extra budget as a separate exact-trialled pass, never replacing
  the e9 incumbent path) to land without breaking the bound.
- **Monotonicity.** The e9 uniform partition is one candidate and
  the in-frame search is exactly e9's, so that candidate is
  byte-identical to the e9 auto encode and an e10 auto file is
  never larger than the e9 auto file, epoch by epoch, with
  seek/record bytes charged (header bytes are partition-invariant:
  the nominal frame size and the section-history flag are
  fixed-width fields). One corner needed explicit handling
  (fixed 2026-12-19, wave-5 audit): when the whole file fits in
  one e9 auto frame, standalone e9 plans a single frame and
  builds no section graph, while the trial plans several
  partitions and does; section trials are exact-admission per
  leaf but a winning section leaf becomes the incumbent later
  lanes derive from, so graph presence is not a strict superset
  of the no-graph search. The e9 candidate therefore encodes
  without the graph in exactly that case, restoring
  byte-identity; other partitions keep the graph and can only
  win on exact charged bytes against it. The bound is stated for
  the same search configuration: with `--gpu`, it additionally
  assumes the accelerator answers deterministically, as any
  run-to-run byte-identity claim does. Encode cost is roughly
  one e9 encode per candidate partition (~5x e9 CPU, parallel
  across trial frames, memory bounded by encoding waves of
  epochs); decode cost
  is unchanged except seek granularity follows the chosen partition
  (worst case one 2^20-sample frame).

Measured basis, and what is not yet measured: the long-frame matrix
above (20 s excerpts, exact bytes) gives the frame-size curve up to
262144 -- at e8, 65536 -> 131072 -> 262144 totals 7,278,001 ->
7,272,689 -> 7,266,578 (-0.084% for the last doubling), with a
per-file oracle min over those three sizes of 7,266,379 (-0.003%
vs uniform 262144; only Loyalty prefers 131072). The epoch trial
adds the 524288/1048576 partitions the matrix never measured
(diminishing-returns extrapolation of the matrix trend is roughly
-0.04%/-0.02% per further doubling -- an estimate, not a claim) and
per-epoch rather than per-file choice, which is where the
adaptation-persistence probe's -0.116% total / -0.436% Rosevere
signal lives. Exact e10-vs-e9 measurement so far is one crop
(2026-12-19, wave-5 audit, Release build of the fixed tree,
contended VM so wall times are indicative only; CPU is rusage):
LibriSpeech 18_librispeech_422-122949-0013, first 32768 samples
(16 kHz mono 16-bit; e9 auto frame 65536, candidates
16384..262144) -- e9 34,957 B at 93.4 CPU-s, e10 34,957 B at
422.8 CPU-s (4.52x), both verified bit-exact on decode; the e10
file differs from the e9 file in exactly one byte (the nominal
frame-size field), i.e. the e9 partition won and no candidate
partition gained on this crop. Stereo 32768-sample crops at e9
alone exceed 300 CPU-s each on this VM (decorrelation-mode
trials multiply the segment search), so a diverse stereo /
full-excerpt e10 measurement is still owed: at ~5x e9 encode
cost it is a multi-thousand-CPU-second encode per excerpt and
was not completed 2026-12-19 (two VM restarts killed the
in-flight encodes). Until it lands, the e10 claim is exactly
the monotonicity bound above, the unit-tested
never-larger-than-e9 assertions, and the one exact crop above
-- no corpus ratio.

Wave-6 crop update (2026-12-21, docs/BENCHMARKS.md): the
stratified held-out crop run at the 2c671d4 stack was resized
down to 16384/32768-frame (~0.35 s) crops after restarts kept
killing in-flight e9 encodes, which puts every e10 candidate
partition above the whole crop -- all candidates collapse to
one frame, so that run deliberately has no e10 rows and cannot
measure the epoch trial. It does give exact paired e9-vs-e8
crop bytes (n=5, -1.041%, 5/5 wins, ~24x e8 encode CPU), crop
scope only. A meaningful e10 measurement still needs
multi-epoch material (well above 65536 frames at 44.1/48 kHz);
until it lands the e10 claim is unchanged from the paragraph
above.

## Gap 3 prototype: RLS / sign-sign combiner / interchannel cascade (2026-12-16)

Offline only, no codec/format change. Real codec residuals:
`--dump-residuals` at effort 6 on 10 s crops of pop
(16_soft_and_furious_game_on, 44.1k/16), Komiku
(44_komiku_opening, 44.1k/16) and Haydn (04_haydn_lark_quartet4,
48k/24). Each candidate is an extra backward-adaptive stage
after the current cascade, predicting the coded residuals from
their own past (decoder-causal), weights reset per leaf, metric
exact optimal-Rice bits/residual vs the current coded residuals
(pop 3.9867, Komiku 11.1999, Haydn 11.7840). Rice is a proxy for
the bitplane coder, so percentages are screening-grade, not
exact file sizes. Weighted totals below weight by base Rice bits
across the three crops.

| extra stage | pop | Komiku | Haydn | weighted | decode MACs/sample |
| --- | ---: | ---: | ---: | ---: | ---: |
| sign-sign 512/1 | -0.90% | -0.07% | -0.14% | -0.21% | 512 |
| sign-sign 1024/1 | -1.44% | -0.06% | -0.12% | -0.28% | 1024 |
| NLMS 256 mu0.25 (float) | +0.40% | +0.48% | +0.02% | +0.27% | 256 |
| RLS 16, lambda 0.9999, delta 1e4 (float) | -0.23% | +0.20% | +0.10% | +0.09% | ~272 + division |
| RLS 32, lambda 0.99995, delta 1e4 (float) | -0.33% | +0.31% | +0.21% | +0.17% | ~1056 + division |
| combiner SS{32,128,512}, cstep 64 | -0.98% | -0.13% | -0.16% | -0.27% | 672 |
| combiner SS{64,256,1024}, cstep 64 | -1.49% | -0.16% | -0.16% | **-0.35%** | 1344 |
| oracle per-leaf min{base, SS512/2, combiner x2} | -1.38% | -0.17% | -0.27% | -0.39% | up to 672 |
| interchannel SS own0+other cur+8, step 8 | +0.73% | -0.08% | -0.02% | +0.07% | ~9 (stream 1) |

Reading: the gain is real but concentrated in pop (loop/sample
material with long-period structure the 256-tap sign-sign stage
cannot reach); on Komiku/Haydn every variant is <=0.27%. No
variant clears the 0.4% weighted gate, and the best combiner
costs 1344 extra decode MACs/sample on top of the current
cascade's ~416 -- over 4x decode predictor work for -0.35%
screening-grade. Per-leaf exact admission (oracle row, -0.39%
before charging any per-leaf flag/header bits) does not
rescue it. RLS is worse: unregularized (delta 1, lambda <=
0.9995) it diverges catastrophically on coded residuals
(+22% to +185%), and even regularized float RLS loses on
Komiku/Haydn -- the least-squares objective mismatches the
heavy-tailed, near-white coded residuals, and a deterministic
integer RLS would need covariance bounding/regularization
machinery for a negative return. Interchannel prediction inside
the cascade is ~zero overall: per-frame decorrelation plus
cross-FIR already capture what the other stream's coded
residuals offer (best single cell -0.08% on Komiku, +0.73% on
pop). Patent caution also applies to ALS-style MCC/RLS
structure; the generic sign-sign combiner is the clean-room
form, but at this measured gain and decode cost it does not
earn a format change. Verdict: do not implement. Revisit only
if (a) a much cheaper long-memory stage appears (e.g. sparse/
strided taps reaching lag 1024 at ~128 MACs), or (b) the
product gains an archival tier where 4x decode predictor cost
is acceptable and pop-like material is weighted higher.
Untested: RLS/combiner *replacing* cascade stages on primary
residuals rather than added after them; the add-on form is the
upper bound for an extra stage, and replacement would have to
beat the tuned NLMS+NLMS+sign-sign cascade it displaces.

## Sparse/strided long-memory sign-sign revisit (2026-12-16)

Offline only, no codec/format change. This is the revisit named in
the gap-3 verdict above: a sparse/strided sign-sign stage of ~128
taps reaching lag 1024+ after the current cascade, at ~128 decode
MACs/sample instead of the dense combiner's 1344. Protocol:
`--dump-residuals` at effort 8 (the archival tier it would ship
in, i.e. after long frames and per-segment DDS, unlike gap 3's
effort-6 residuals) on 10 s crops of pop
(16_soft_and_furious_game_on, 44.1k/16), Komiku
(44_komiku_opening, 44.1k/16), Haydn (04_haydn_lark_quartet4,
48k/24) and Rosevere (09_lee_rosevere_curiousity, 44.1k/16).
Extra stage predicts coded residuals from their own past
(decoder-causal), weights/history reset per leaf, metric exact
optimal-Rice bits vs current coded residuals (pop 3.9637, Komiku
11.1745, Haydn 11.7919, Rosevere 4.2435 bits/residual; weighted
by base Rice bits, 28,411,830 total). "Oracle" is per-leaf
min{base, stage + 8 flag bits}, the upper bound for exact
per-leaf admission. Rice is a proxy for the bitplane coder, so
percentages are screening-grade. Geometries screened: power-law
tap spacing (dense head 0/16/32/64 + geometric tail to lag
1024/2048/4096), uniform stride 3/4/6/8/16, dyadic blocks to lag
4080, long-lag-only (257-4096), 32-256 taps; steps 0.25-2
(Q14-equivalent, Q16 weights), clamp, per-lag step taper,
prediction shrink and weight decay variants.

| extra stage (128 taps unless noted) | pop | Komiku | Haydn | Rosevere | weighted always | weighted oracle |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| stride 4 (lag<=509), step 0.5, round | -0.49% | -0.01% | -0.03% | -0.04% | **-0.079%** | -0.092% |
| stride 8 (lag<=1017), step 0.5, round | -0.53% | -0.01% | -0.02% | +0.03% | -0.071% | -0.090% |
| power-law d32->2048, step 0.5, round | -0.41% | -0.02% | -0.02% | +0.11% | -0.049% | -0.073% |
| power-law d0->1024, step 0.5, round | -0.47% | -0.02% | -0.03% | +0.07% | -0.065% | -0.085% |
| dyadic to 4080, step 0.5, round | -0.43% | -0.01% | -0.02% | +0.11% | -0.048% | -0.073% |
| long-only 257-2048, step 1, round | -0.53% | +0.03% | -0.01% | +0.19% | -0.036% | -0.079% |
| dense 512, step 1, round (512 MACs) | -1.08% | +0.02% | -0.12% | -0.08% | -0.183% | -0.242% |
| dense 1024, step 1, round (1024 MACs) | -1.56% | +0.07% | -0.08% | +0.43% | -0.142% | -0.295% |

Reading: sparse taps capture only about a third of the dense
long stage's pop gain (-0.49% vs -1.56%): the loop structure
needs dense coverage of the lag range, not a geometric sampling
of it, and Komiku/Haydn stay at ~0.00-0.03% for every geometry.
Best sparse variant is -0.079% always-on / -0.092% oracle
weighted -- 4-5x below the 0.4% implementation gate, before
charging format/header complexity. Exact per-leaf admission
cannot rescue it. Verdict: do not implement; the gap-3 revisit
condition (a) is now tested and closed at ~128 MACs. Revisit
only under condition (b) (pop-weighted archival tier accepting
512-1024 extra decode MACs, where dense 512/1024 oracle is
-0.24/-0.30% on this set).

One real discovery from the screen, recorded for follow-up: the
prediction rounding mode dominates everything else. With the
codec's current floor rounding (`cascade_prediction` floor-divides
by 2^14) every sparse variant was net-negative weighted
(+0.17..+0.28% always-on, Rosevere +1.2..+1.7%, worst leaves
+9.5%): the -0.5 LSB floor bias is large against small coded
residuals (pop/Rosevere ~4 bits/residual). Round-to-nearest
prediction flipped all variants negative. Replicating the
*existing* cascade offline from the dumps' primary residuals
(floor replication bit-identical to the dumped coded residuals,
0 mismatches in 3,605,604) and switching only its prediction to
round-to-nearest gives, same Rice proxy: NLMS stages only
-0.158% weighted (pop -0.54%, Rosevere -0.70%), sign-sign stage
only -0.008%, all stages **-0.239%** (pop -1.02%, Rosevere
-0.86%, Komiku/Haydn ~0.00%). That is a format change (decoder
prediction arithmetic) with zero decode-cost increase, larger
than the sparse stage it was found through, and it overlaps the
sparse gain on pop/Rosevere -- so any future long-memory stage
must be re-screened on post-rounding residuals. Not implemented
here; needs exact-codec trial (candidate re-selection, all
efforts) and conformance regeneration before adoption.

Exact-codec trial 2026-12-16: adopted. `cascade_prediction` now
rounds to nearest (`floor_div_pow2(acc + 2^13, 14)`, ties toward
positive infinity, as in `lpc_predict`), normative in
docs/FORMAT.md; conformance vectors regenerated (same PCM cases,
sizes unchanged). Exact complete-file bytes, 20 s excerpts, before
-> after:

| excerpt | effort 5 | effort 6 | effort 8 |
| --- | ---: | ---: | ---: |
| pop | 880737 -> 874356 (-0.725%) | 880171 -> 873839 (-0.719%) | 870845 -> 863621 (-0.830%) |
| Komiku | 1813094 -> 1813095 (+0.000%) | 1812124 -> 1812116 (-0.000%) | 1800193 -> 1800296 (+0.006%) |
| Haydn | 2643114 -> 2643180 (+0.002%) | 2633948 -> 2633940 (-0.000%) | 2612361 -> 2611974 (-0.015%) |
| Rosevere | 888026 -> 882696 (-0.600%) | 888141 -> 881956 (-0.696%) | 886757 -> 880229 (-0.736%) |
| total | 6224971 -> 6213327 (-0.187%) | 6214384 -> 6201851 (-0.202%) | 6170156 -> 6156120 (-0.227%) |

Net positive at every effort, matching the proxy's shape (large on
small-residual pop/Rosevere, ~0 on Komiku/Haydn; worst single cell
Komiku effort 8, +103 bytes from candidate re-selection). Full test
suite passed; every encode verified lossless by readback.

## Sparse rank remapping (gap 5, offline probe 2026-12-16)

Negative: not implemented. `tools/sparse_rank_probe.cpp` on real
coded residuals (`--dump-residuals`, effort 5, 10 s stereo
44.1 kHz/16-bit slices, ~882k residuals each). Per leaf/frame/file
scope, zigzag residuals are rank-mapped against their occupied
value set (full, or capped at 63..16383 with larger values shifted
down by the unoccupied slots), charged a realistic usage map (min
of bitmap / gap Exp-Golomb / gap Rice + header + 1 admission bit
per leaf), and compared min-of-coders (Rice/partitioned exact,
arithmetic/bitplane ideal bits with exact integer adaptation,
correction on/off) with exact admission. Leaf-scope frequency-rank
and magnitude-rank variants were also trialled. Best admitted
result per slice (negative = smaller):

| slice | best admitted | oracle (map free) |
| --- | ---: | ---: |
| pop (ordinary) | -0.033% | -0.093% |
| Komiku (ordinary) | 0.000% | -0.912% leaf / -0.067% file |
| pop/Komiku lossyWAV-like (512-block, 0-6 bits removed by level) | -0.006% / 0.000% | -0.031% / -0.269% |
| pop/Komiku strong quant (0-10 bits removed) | -0.006% / -0.002% | -0.016% / -0.079% |
| pop cycle-quant (0/2/4/6 bits, 512-block) | 0.000% | -0.042% |
| pop/Komiku MP3-128k-decoded | -0.020% / 0.000% | -0.064% / -0.143% |
| pop/Komiku AAC-128k-decoded | -0.037% / 0.000% | -0.108% / -0.149% |
| pop wasted-64 control | -0.010% | -0.014% |
| sparse-spectrum synthetic (6 partials) | 0.000% | +0.001% |
| grid-512 staircase synthetic | 0.000% | +0.017% |
| chiptune synthetic (square/triangle, 256-grid) | -0.153% (-0.232% magnitude-rank) | -0.223% |

Reading: no slice gains largely, and general cost is ~0 only
because exact admission almost never fires. The map is the wall:
where the oracle gain is real (Komiku leaf-scope -0.912%,
frequency-rank -1.262%), the occupied set is thousands of values
per leaf and transmitting it costs more than the payload saving;
sharing the map per frame/file amortizes the cost but also
destroys the tailoring (Komiku file-scope oracle only -0.067%).
Where residuals are genuinely sparse-valued (grid, sparse
spectrum, wasted-bits), the existing predictor + wasted-bits +
bitplane coder already extracts it (occupancy ratio ~0.9-1.0 over
a tiny range, nothing left to remap). Blockwise-quantized
(lossyWAV-like) and lossy-decoded material -- the slices rank
remapping is supposed to win -- gain at most 0.04% admitted.
Verdict: do not implement; a format change (new entropy variant
plus map syntax and decoder bounds) for <=0.04% on its target
slices and ~0.15-0.23% only on synthetic chiptune is not worth
it. Revisit only with evidence from real lossyWAV-processed
corpus material showing materially larger oracle gains, or a map
representation much cheaper than bitmap/gap coding of the
occupied set.

## Multi-tap pitch / pitch-in-cascade probe (2026-12-16, negative)

Exact-size codec trial (prototype kinds 6/7 in a scratch worktree,
not merged; format unchanged on main). Two variants, each offered
only where the existing pitch search fires (stream autocorrelation
> 0.5, gate depth <= 1, effort >= 6), each with NLMS-cascade
variants and one extra exact trial per segment so exact-slot
crowding cannot hide a win:

- **Kind 6, multi-tap LTP:** 3 pitch taps at lag-1/lag/lag+1 joint
  OLS with LPC order 8/16 in one shifted sum (shift 14, combined
  L1 bound as kind 5), replacing single-tap kind 4's sequential
  pitch-then-LPC.
- **Kind 7, pitch in cascade:** OLS-16 primary residuals pass a
  fixed-gain pitch stage `r2[i] = r[i] - gain*r[i-lag]` (lag/gain
  from residual autocorrelation, threshold 0.25) before the NLMS
  cascade; decoder inverts it after cascade decode.

Exact complete-file bytes, effort 6, 4 s crops of the standard
20 s excerpts, every encode verify-by-readback + `test` OK
(throttled VM under heavy parallel-agent contention; times
indicative only, variant encodes were materially slower):

| excerpt | base | kind 6 multi-tap | kind 7 residual pitch |
| --- | ---: | ---: | ---: |
| Schubert piano tonal 44.1k/24 | 194,046 | 194,173 (+127) | 194,046 (0) |
| pop Game On 44.1k/16 | 174,004 | 174,004 (0) | 174,004 (0) |
| Haydn quartet 48k/24 | 271,697 | 271,697 (0) | 271,697 (0) |
| total | 639,747 | 639,874 (+0.02%) | 639,747 (0.00%) |

Verdict: do not implement; neither variant reaches the 0.3%
slice gate on any excerpt, and multi-tap's only movement is a
+127 B crowding regression on Schubert (its NLMS variants
displace incumbent bases in ranking despite the extra exact
trial). Reading: single-tap pitch+LPC plus the NLMS/sign-sign
cascade (orders to 256) already capture the usable periodicity
at these lags; joint 3-tap OLS and a fixed residual-pitch stage
add candidate-generation cost for no exact-size gain. Caveats:
4 s crops, one excerpt per slice, kind 7 gated on stream
periodicity (residual-pitch search was not run ungated), no
harmonic taps (lag/2lag/3lag) or fractional-lag interpolation
trialled. Revisit only with a slice where single-tap pitch
already wins leaves by a wide margin, or an ungated residual
lag search showing correlation the cascade misses.

## Coefficient coding / LPC refinement revisited with DDS (2026-12-16, negative)

Experiment in a scratch clone (env-toggled, never on main): does
cheaper LPC coefficient coding, a wider shift ladder, or DDS
coefficient refinement clear a 0.2% exact-size gate?

Offline bound first: signed Exp-Golomb coefficient coding costs
23.8 bits/coefficient on the dumps34 leaves (1,820 leaves, effort
5 era) vs 14.6 for per-leaf Rice; tap-decay Rice
(`k_i = max(0, k - i/3)`, later taps are systematically smaller)
reaches 362,688 vs 606,990 Exp-Golomb bits. That looks large
until divided by file size: long frames make leaves big, so the
coefficient header is a small share, smallest exactly where DDS
runs. Variants trialled, all exact complete-file bytes,
verify-by-readback + `test` OK, pop excerpt
(16_soft_and_furious_game_on, 44.1k/16, 20 s — low
bits/sample, so the most favourable material for header savings):

| variant | effort | base | variant | delta |
| --- | ---: | ---: | ---: | ---: |
| Rice coeff coding (u1 mode flag, exact min vs Exp-Golomb, tap-decay k) | 5 | 874,356 | 873,813 | -543 (-0.062%) |
| Rice coeff coding | 8 | 863,613 | 863,297 | -316 (-0.037%) |
| Rice + shift ladder {10,12,14,16} | 6 | 873,839 | 873,589 | -250 (-0.029%) |
| Rice + DDS coefficient refinement | 8 | 863,613 | 863,298 | -315 (-0.036%) |

DDS refinement as trialled: after cascade coordinate descent,
multi-scale (8/4/2/1 unit) coordinate descent over quantized
coefficients plus shift +/-2 neighbours (coarser requantization
for cheaper coding, finer for smaller refinement steps), scored
by exact bitplane size of primary residuals on an 8,192-sample
prefix plus coefficient header weighted by prefix/segment, winner
getting the usual exact full-segment trial. It added +1 byte
over Rice alone on pop: the 2026-12-14 refinement negative
(+0.019% Haydn) stands even joint with DDS — OLS quantization at
shift 12/14 is already fine enough that the cascade absorbs what
little perturbation remains. The shift ladder likewise adds
nothing over Rice alone (candidate crowding eats it).

Verdict: do not implement; best variant is 3x below the 0.2%
gate on the most favourable excerpt, and higher-bits/sample
material (Komiku/Haydn class) dilutes header savings further.
Revisit conditions: bundle Rice coefficient coding (a real,
never-worse -0.04..-0.06%) into the next deliberate format
change where its spec/pydecoder/conformance cost is already
paid; do not spend a format change on it alone. Coefficient
refinement is closed unless a much coarser quantization regime
(e.g. shift <= 8 with refinement) is ever adopted for other
reasons.

## Adaptation persistence across leaves/frames (2026-12-16, negative)

Question: long frames already amortize adaptation resets; would
carrying NLMS/sign-sign cascade state and/or the bitplane context
model across leaves and frames (an "adaptation epoch": state per
stream, cascade banked by config, seek points only at epoch
boundaries, decode-forward within an epoch) buy enough to justify
losing independent frame decodability within the epoch?

Probe (`tools/persistence_probe.cpp`) on effort-6
`--dump-residuals` JSONL, 20 s excerpts. Exact bitplane payload
bytes per leaf (range-coder flush per leaf, correction on/off
minimum); primary residuals and leaf specs taken from the dump
unchanged, so no predictor re-selection — this isolates the
adaptation-carry effect and, if anything, understates it
(persistence could also allow deeper splits / smaller
min_segment, unmeasured). Reset replication mismatch = 0 on all
leaves.

| excerpt | leaves | reset | bp-carry | casc-carry | both-carry | both delta |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Haydn 48k/24 | 17 | 2,630,854 | 2,630,700 | 2,628,881 | 2,628,650 | -0.084% |
| Komiku 44.1k/16 | 104 | 1,807,175 | 1,806,165 | 1,807,476 | 1,806,488 | -0.038% |
| pop 44.1k/16 | 19 | 871,036 | 870,719 | 870,823 | 870,520 | -0.059% |
| Rosevere 44.1k/16 | 142 | 864,108 | 862,720 | 861,605 | 860,338 | -0.436% |
| **total** | 282 | **6,173,173** | | | **6,165,996** | **-0.116%** |

Variants: within-frame-only carry captures most of the gain on
Komiku/pop but only about half on Rosevere (861,387 vs 860,338);
resetting on decorrelation-mode change costs ~nothing except
Rosevere (861,346). Cascade carry alone can lose (Komiku
+301 B); bitplane carry alone is never worse here.

Verdict: do not implement. -0.116% total is far below the 0.4%
gate, and the costs are structural: frames inside an epoch are
no longer independently decodable (error containment and seek
granularity become the epoch; decode-forward seek of a 60 s epoch
is ~2.4-4 s worst case at measured decode speeds), or serialized
checkpoints cost ~4-6 KB/stereo (768 bitplane probs plus cascade
weights/histories, banked by config), viable only at epoch
>= ~60 s. Exact per-epoch admission (carry vs reset flag) would
bound regression, but cannot manufacture gain. The one real
signal is Rosevere-class sparse/ambient material (-0.436%),
where many small leaves pay repeated cold starts; that is the
same slice long frames regressed on, so the cheaper revisit is
per-file frame-size/leaf policy there, not epoch state (landed
2026-12-19 as the effort-10 per-epoch frame-partition trial,
which bounds this slice by exact admission instead of carrying
adaptation state across frames). Revisit
conditions: a corpus slice where small-leaf material dominates
and both-carry clears 0.4% on exact complete-file bytes, or a
pool/archive format (docs/POOL.md direction) where epoch state is
already paid for by shared-model amortization.

## Context/fractional bias correction (2026-12-16, below gate)

`tools/bias_correction_probe.py`: does a decoder-causal conditional
mean remain in coded residuals after the NLMS/sign-sign cascade?
Developed in full across families, all integer/fixed-point, state
reset per leaf, context from past reconstructed residuals only:
global EMA mean (Q8, decays 2^-3..2^-8), fractional hash-dithered
EMA subtraction, sign tracker, median tracker, scale-proportional
bias, extra FIR tap on past residuals, per-context EMA mean
(prev signed bucket x17, prev magnitude x sign, local-scale x sign,
prev+prev2 sign, signed x scale, leaf-config; decays 2^-4..2^-6,
count shrinkage 0/8), learned offline context->mean tables
(train split only, shrinkage alpha 10/100/1000, optional online
EMA on top), and oracle per-leaf mean/median bounds (17 bits
charged). Protocol: frozen performer split 45 train / 33 held-out,
effort-5 dumps34 residual dumps (3 s crops; residuals predate long
frames/rounding/gate-depth), leaf cap 8,192 residuals/file
preferring small leaves, 70 held-out leaves / 270,801 residuals,
current coder 10.1430 bits/residual replicated exactly (integer
adaptation + shipped correction table + per-leaf flag). Per leaf
exact admission: min(current, 1 flag bit + min(bitplane
corrected/uncorrected, exact Rice, exact partitioned Rice) of
bias-removed residuals).

Exact-admission held-out results (always-on in parentheses):

| variant | held-out |
|---|---:|
| ctx EMA prev-signed17, decay 2^-6, shrink 8 | **-0.205%** (-0.171%) |
| ctx EMA prev2-sign, decay 2^-6, shrink 8 | -0.190% (-0.142%) |
| ctx EMA prev-signed17, decay 2^-5, shrink 8 | -0.179% (-0.121%) |
| extra tap 2/16 r[-1] | -0.164% (-0.099%) |
| scale-proportional 4/64 | -0.160% (-0.143%) |
| sign tracker step 8/256 | -0.132% (-0.126%) |
| oracle leaf median (+17 b) | -0.118% (-0.091%) |
| global EMA / dithered EMA, decay 2^-5 | -0.094% (-0.020% / -0.019%) |
| learned prev-signed17 mean table a1000 | -0.029% (+3.068%) |

Findings:

- **Real but below the 0.25% integration gate.** Best is slow
  per-context EMA mean (-0.205% admitted, -0.171% always-on, so
  admission is not manufacturing the gain). Not integrated; no
  format change. This is the strongest single below-gate entropy
  signal measured so far (local-max table -0.171%, MoE -0.141%),
  and it is ~17 state words + 1 lookup/sample, integer-exact.
- **Rice screening badly misranks this stage**: best ctx EMA is
  only -0.009% by optimal-Rice always-on but -0.171% by exact
  bitplane bits. Bias removal reshapes the zigzag distribution
  the bitplane contexts see; screening such stages by Rice alone
  would have rejected the lead. (Same warning applies to other
  residual-shaping stages.)
- **Learned mean tables are actively harmful always-on**
  (+3.07% exact, +15.4% Rice for prev2-sign): conditional means
  are outlier-skewed while conditional medians sit at ~0 (prev2
  sign contexts: mean -17..+19, median 0..1 on a 20-dump check).
  Subtracting the mean shifts the median mass away from zero.
  Slow online EMA works precisely because it stays a small
  fraction of the conditional mean. Any learned variant must be
  median/trimmed/Huber-based or heavily shrunk toward zero, not
  mean-based; alpha up to 1000 did not shrink enough.
- Fractional dither bought nothing over rounding (-0.094% both);
  faster EMA decays (2^-3..2^-4) and larger sign steps lose;
  oracle leaf mean/median bounds (-0.115% / -0.118%) sit *below*
  the context EMA, so the gain is conditional structure, not
  per-leaf DC.
- Primary-residual Rice proxy: ctx EMA prev-signed17 decay 2^-5
  -0.355% pre-cascade, suggesting part of the signal exists
  before the cascade; cascade interaction (bias stage before
  NLMS, or jointly tuned) is unmeasured.

Revisit conditions, in order: (1) stack ctx-EMA bias with the
local-max/cross context stack (-0.243% alone) — if the signals
are even partly independent the stack clears 0.25%; (2) decay
2^-7/2^-8, shrink and strength (0.5x/0.75x/1.25x) tuning and
ctx+tap combination at exact admission (round-2 grid in the
probe, `--round2`; not completed 2026-12-16 under VM CPU
contention — exact Python bitplane evaluation is the bottleneck,
a C++ probe or fresh dumps would close it); (3) median/trimmed
learned tables; (4) fresh current-codec dumps (long frames +
rounding + gate-depth) before any integration decision, since
dumps34 residuals predate those changes.

## Bias + local-max stack on fresh dumps (2026-12-16, negative)

`tools/bias_localmax_stack_probe.cpp`: revisit condition (1) of
the bias section above, on the fresh uncapped population of the
local-max retrain (effort-5 dumps, 3 s crops, frozen split
45 train / 33 held-out, 384 held-out leaves / 11,096,073
residuals, current 10.1517 bits/residual). Local-max W=8
alpha=100 subcell tables trained on the train split separately
for original and bias-transformed (ctx-EMA prev-signed17,
decay 2^-6, shrink 8) residuals; per-leaf exact admission
against Rice/partitioned (exact) and arithmetic (ideal),
flag bits charged.

| variant | held-out |
|---|---:|
| bias ctx-EMA alone (1 flag) | +0.038% |
| local-max W=8 alone (1 flag) | -0.193% |
| stack bias+local-max (2 flags / 1 flag) | -0.159% / -0.159% |
| oracle per-leaf mode choice | -0.210% |
| stack always-on | -0.158% |

Findings:

- **The bias gain does not replicate on fresh long-frame
  residuals**: -0.205% on capped small leaves from pre-long-frame
  dumps34 becomes +0.038% admitted (+0.039% always-on) uncapped
  on current-codec dumps. The old signal was small-leaf /
  cold-start structure that long frames and gate-depth already
  absorbed; it is not a stackable entropy stage.
- **Stacking destroys part of the local-max gain**
  (-0.159% vs -0.193% local-max alone): bias-transformed
  residuals are worse input for the bitplane+local-max coder
  even with the table retrained on transformed residuals.
  Oracle mode choice (-0.210%) shows the two signals overlap
  almost entirely where bias helps at all (a few Cullah/Jesse
  tracks); there is no independence to harvest.
- Not integrated; no format change. Local-max alone remains
  below the 0.25% gate (-0.193%, every held-out track
  improving). Cross-channel online context was not retested
  here (composition-dependent, -0.243% stack on the earlier
  subset); a joint bias/local-max/ICM probe was in flight in
  parallel and may supersede the cross/ICM combination numbers.

## Per-segment rotation preprocessing (EXTREME rank 5, 2026-12-16, negative)

Developed in full as a prototype frame mode 5 in a scratch clone
(not integrated): two-shear integer rotation per segment,
`side = L - floor(k1*R/1024)`, `mid = R + floor(k2*side/1024)`,
k1 in [-2048,2048], k2 in [0,1024] (Q10), jointly grid-optimized
per segment (coarse + refinement) on first-difference log-energy
of both streams, segment lengths 8192/16384, both concatenated
(history crosses rotation boundaries) and independent
(segment-tree root per rotation segment, cross-stream reference
retained) variants. Every variant was exact-encoded through the
full predictor/cascade/entropy portfolio and admitted per frame
only if smaller than the existing decorrelation portfolio winner
(independent / mid-side / left-side / right-side / generalized
per-frame k), so the comparison is exact complete-file bytes,
side information (segment code, independent flag, per-segment
k1/k2 Exp-Golomb) charged. Decoder inverse implemented and
verified: every output passed `flitzsound test` (CRC + PCM
SHA-256). Original design from generic lifting math; no
competitor code or behaviour copied.

Exact bytes, effort 6, 6 s crops (266240 samples/channel;
Haydn 290816 at 48 kHz/24-bit), throttled VM under heavy
parallel-agent contention (times not comparable, sizes exact):

| excerpt | base | + rotation trials | delta |
|---|---:|---:|---:|
| pop (Soft & Furious) 44.1k/16 | 265555 | 265555 | 0 |
| Komiku opening 44.1k/16 | 720912 | 720875 | -37 (-0.005%) |
| Haydn quartet 48k/24 | 878728 | 878728 | 0 |
| Rosevere ambient 44.1k/16 | 257761 | 257510 | -251 (-0.097%) |
| **total** | **2122956** | **2122668** | **-288 (-0.014%)** |

Offline proxy (`tools/rotation_proxy_probe.py`, OLS-16 residuals
+ optimal Rice, per-segment k grid): per-segment rotation was
worse than per-frame generalized decorrelation on pop
(+0.80% at 16384), Komiku (+0.61%), Rosevere (+4.42%), and
essentially tied on Haydn (-0.007%); smaller segments were
worse everywhere (boundary discontinuity + side information).

Verdict: **not implemented** — total -0.014% is an order of
magnitude below the 0.2% gate. Per-frame generalized
decorrelation plus cross-channel FIR and the NLMS/sign-sign
cascade already capture the usable interchannel structure;
rotation's published OptimFROG gain (avg 0.23%) does not
transfer on top of that portfolio. Revisit only jointly with a
predictor-order/coefficient-magnitude objective inside the
EXTREME search tier (exact-size DDS over k1/k2 per segment
rather than the difference-energy proxy), or on material with
rapidly rotating stereo image (live/choral) not in this slice.

## Per-segment decorrelation mode switching (2026-12-16, negative)

Developed in full as a prototype frame mode 5 in a scratch clone
(not integrated): the frame is divided into fixed blocks; each
block exact-trials the top-2 (top-3 variant) decorrelation modes
by first-difference energy pre-rank from independent / mid-side /
left-side / right-side / generalized with k fitted per block
(+-64 k-ladder variant), per-stream wasted bits per block, and
segment trees per block. Predictor history crosses block
boundaries: both sides derive it by transforming the already-known
L/R samples before the block (last 4096) into the block's mode,
wasted-bit shifted, so long-frame adaptation continuity is kept.
Admitted per frame only if the complete payload beats the
per-frame-mode portfolio; decoder inverse implemented, every
output passed `flitzsound test` (CRC + PCM SHA-256).

Exact complete-file bytes, effort 6, 20 s excerpts, throttled VM
under heavy parallel-agent contention (times not comparable,
sizes exact; base = mode-5 trial disabled, same binary):

| excerpt | base | block 16384 | block 32768 | block 65536 |
|---|---:|---:|---:|---:|
| pop 44.1k/16 | 873839 | 871058 (-0.318%) | 870332 (-0.401%) | 870012 (-0.438%) |
| Komiku 44.1k/16 | 1812157 | 1812042 (-0.006%) | — | 1812153 (~0%) |
| Haydn 48k/24 | 2633940 | 2633940 (0%) | — | 2633940 (0%) |
| **total (16384)** | **5319936** | **5317040 (-0.054%)** | | |

Block 8192 was worse than 16384 on pop (872743) and Komiku
(1812087); top-3 modes and the k-ladder changed nothing at
16384/65536 (identical bytes). Even the per-file oracle block
choice totals 5315994, -0.074%. Encoder cost roughly doubled
(block trials on top of the frame portfolio).

Verdict: **not implemented** — -0.054% total is far below the
0.3% gate for a format change. The gain is concentrated in pop
(electronic, locally varying stereo correlation); Komiku and
Haydn stereo structure is already captured by per-frame
generalized decorrelation + cross-FIR + cascade. Larger blocks
help pop monotonically (fewer segment-tree resets), suggesting
much of the remaining delta is segment-root re-trial rather than
mode switching itself. Revisit only on material with rapidly
varying stereo image, or jointly with a cheaper exact trial
(shared candidate ranking across blocks).

## Sparse-PCM lane: block grid / companding index / decimation (2026-12-17, slice win, exact-flagged prototype)

Positive on its target slices, by large margins. This is EXTREME
rank 12 / B13 (quantization-history forensics), and it is *not* the
sparse-rank remapping closed above: rank remapping recodes residuals,
whose occupied set is dense; this lane recodes the PCM in the
coordinates its quantization history left it in, so the predictor
stops wasting bits on grid noise. Frame-level wasted-bits cannot see
it: block-quantized material has a different grid per block, so the
frame common trailing-zero count collapses to the minimum (usually
0), and the per-block wasted-bits in the decorrelation-switching
prototype above used blocks >= 8192, far above the 512-sample grid
period of lossyWAV-style processing.

Method (`tools/sparse_pcm_probe.py`): real corpus excerpts, slices
derived by documented processing only (lossyWAV-style 512-block bit
removal by level, stronger block quantization, 8-bit reduction,
ffmpeg mu-law/A-law/MP3-128/AAC-128/Opus-64/ADPCM round-trips,
sample-repeat / linear-interpolation / zero-stuffed x2 upsampling,
noise gate; plus natural sparse slices as-is). No synthetic audio.
Whole-file exact trial: encode the slice with the current codec,
encode each exactly-invertible transform (inverse asserted
sample-for-sample) with the same codec/effort, charge every side bit
(admission+lane header, per-block parameters / dictionary / gap
codes, rounded up to bytes). Admitted = min(baseline, best lane).

Lanes: `grid{B}` divide all channels by 2^w per B-block, w = common
trailing-zero count (per-channel and general-gcd variants also
trialled); `mulaw`/`alaw` code the G.711 level index when every
sample is a companding level (known table, no dictionary charge;
generic occupied-value `dict` also trialled); `decim` exact
decimation of repeat/interp/zero-stuffed upsampling; `zeropack`
nonzero-frame packing with Exp-Golomb gaps; `dc{B}` per-block DC
removal; `mono` dual-mono/silent-channel collapse.

Exact vs current (binary built from 083f255, effort 5, 5 s stereo
44.1k/16 excerpts, complete bytes + charged side bytes):

| slice | base | best lane | total | delta |
|---|---:|---|---:|---:|
| Komiku 76 lossyWAV-like | 265962 | grid512 | 214274 | -19.43% |
| Komiku 76 strong-quant | 148315 | grid512 | 95617 | -35.53% |
| Josh Woodward 61 lossyWAV-like | 360434 | grid512 | 293428 | -18.59% |
| Josh Woodward 61 strong-quant | 193699 | grid512 | 128142 | -33.84% |
| Komiku 76 mu-law-decoded | 380324 | mulaw index | 161160 | -57.63% |
| Komiku 76 clean (control) | 386904 | none applicable | 386904 | 0% |
| Komiku 76 MP3-128-decoded | 322293 | none applicable | 322293 | 0% |

Screening (effort 3, 3 s, earlier binary, same-binary baseline;
direction and slice coverage, not the headline claim): grid512
lossyWAV-like -12.89% Komiku / -14.68% Josh / -22.07% Rosevere,
strong-quant -19.74% / -28.65% / -51.83%; grid256 within 0.1pp of
grid512, grid1024/2048 monotonically worse (w = block minimum),
per-channel grid and gcd512 no better than common grid512 (extra
side bits, decorrelation damage); mu-law index -54.64% / -47.58% /
-53.39%, A-law index -48.36%, generic dict within 0.25pp of the
known-table index; decim repeat-x2 -38.71%, interp-x2 -30.84%,
zero-stuffed-x2 -9.73%. Negatives, not admitted anywhere: 8-bit
reduction (grid/dict +0.1..+1.9% -- frame wasted-bits already
extracts a constant grid), MP3/AAC/Opus/ADPCM-decoded (dense PCM, no
grid; AAC grid +0.05%, ADPCM gcd +0.04%), noise-gated and natural
sparse slices (vox stem zeropack +26.98%, gated/Rosevere/speech/
Monplaisir no lane -- predictor + constant leaves already extract
exact zeros; packing destroys predictor continuity), dc2048
(+0.1..+5.4% except interp-x2 -0.70%, dominated by decim).

Why it wins: in grid coordinates the residual LSBs that were
deterministic functions of the prediction (x on a 2^w grid, pred not)
disappear; in companding-index coordinates the nonuniform step noise
that made mu-law PCM near-incompressible for LPC (380324 bytes for
5 s, worse than the clean original's 386904 at far lower fidelity)
becomes a smooth signal. Side cost is negligible (grid512: 217
bytes per 5 s; index/decim: 1 byte).

Implemented exact-flagged as a prototype container outside the
normative format (`tools/sparse_pcm_lane.py`, disjoint from core):
encoder trials plain + applicable lanes, emits the smallest complete
container (flag + lane + params + transformed .fls payload; JSON
header deliberately wasteful, so container wins are conservative),
decoder inverts exactly. Verified round-trip byte-exact WAV on
mu-law (admitted mulaw, -39.90% vs plain container at effort 1),
lossyWAV-like (grid512, -18.71%), repeat-x2 (decim, -41.01%) and
clean (plain, +0.00%) 2 s Komiku slices.

Verdict: **adopt into the next format revision** as a per-frame (or
per-file) flagged pre-transform with compact side syntax (grid512
w-sequence at 4 bits/block, companding table id, decimation mode),
exact admission against the plain portfolio; zero regression on
clean/lossy-decoded material by construction. Expected general-music
gain ~0; slice gain 10-58% on block-quantized, companded and
upsampled material, which is common in real libraries (lossyWAV
archives, G.711/telecom WAVs, sample-rate-converted files). Open
refinements, in order: grid-snap prediction (history in original
domain, should beat quotient-domain LPC at block boundaries),
w-sequence entropy coding, per-frame vs per-file flag granularity,
24-bit / mono / >2-channel coverage, real lossyWAV-processed corpus
slice to replace the simulated derivation.

Integrated 2026-12-17 into the core format as the mode-5 sparse-PCM
pre-transform wrapper (docs/FORMAT.md): per-frame exact admission
(wrapped payload strictly smaller than plain, else plain bytes
unchanged), lanes grid512 (u4 w per 512-block, trial gated on w
varying with mean >= 0.5 so uniform grids stay with frame
wasted-bits), mu-law/A-law index (16-bit only), and decimation
(repeat2/repeat4/zero-stuffed2/interp2). The inner payload is a
complete plain frame; nested mode 5 is refused. Pydecoder and
conformance vectors cover lanes 0/1/3; fuzz seeds include mode-5
frames. Integrated exact bytes (Komiku 5 s stereo 44.1k/16 slices
derived as in the probe, effort 1, complete .fls vs the pre-lane
encoder, round-trip asserted): clean 611347 -> 611347 (+0.00%,
byte-identical), lossyWAV-like 440769 -> 391706 (-11.13%, grid),
strong-quant 237338 -> 191307 (-19.39%, grid), mu-law 460543 ->
314006 (-31.82%, index), A-law 446325 -> 312992 (-29.87%, index),
repeat-x2 1019773 -> 611361 (-40.05%, decimation), interp-x2
719920 -> 611377 (-15.08%, decimation; the frame-final odd sample
is stored explicitly, without which per-frame interp admission
fails at frame boundaries), MP3-decoded control 587170 -> 587170
(+0.00%, byte-identical). Effort-1 wins
are smaller than the effort-5 probe headline above because the
plain baseline is also weaker; admission is exact at every effort.

## Stereo residual cross-prediction as replacement lane (2026-12-17, negative)

Exact-size codec trial (prototype in a scratch clone at `083f255`,
env-toggled, not merged; format unchanged on main). Question: can
cross-prediction from the other stream's *residuals* replace the
existing sample-domain cross-channel FIR lane (kind 5), rather than
being added on top of the cascade (the add-on form measured
~zero in the gap-3 prototype above)? The lane was replaced
like-for-like so candidate count and exact-trial slots are
unchanged: stream 1 keeps the same two kind-5 candidates (own LPC
order 12/16, shift 14, 8 cross taps at lags 0..7, joint OLS fit,
same NLMS-variant generation), but the cross taps read stream 0's
primary residuals (post-predictor, pre-cascade, in stream 0's
wasted-bit-shifted domain; zero at warm-up samples and
constant/verbatim leaves, exactly as the decoder captures them)
instead of stream 0's samples. This is forward-adaptive OLS on an
innovation basis, not the backward sign-sign interchannel stage
screened before. Original design from generic joint least squares;
no competitor code or behaviour copied.

Exact complete-file bytes, effort 6 (the lowest effort offering
the cross lane), standard excerpts, every encode
verify-by-readback plus `flitzsound test` OK in both modes
(throttled VM under heavy parallel-agent contention; times not
comparable, sizes exact):

| excerpt | base (sample cross-FIR) | residual cross lane | delta |
| --- | ---: | ---: | ---: |
| pop 44.1k/16, 882000 samples | 866582 | 866580 | -2 (-0.000%) |
| Komiku 44.1k/16, 670320 samples | 1805060 | 1806338 | +1278 (+0.071%) |
| Haydn 48k/24, 960000 samples | 2627510 | 2628317 | +807 (+0.031%) |
| Rosevere 44.1k/16, 882000 samples | 864178 | 868166 | +3988 (+0.462%) |
| **total** | **6163330** | **6169401** | **+6071 (+0.099%)** |

Verdict: **not implemented** — as a replacement lane it loses on
3 of 4 excerpts and ties on pop, so it would spend a format
change (new predictor kind, or redefining kind 5's reference)
for +0.099% total. Reading: stream 0's samples carry the
predictable, long-memory component that is correlated across
channels, and the sample-domain FIR exploits it jointly with
stream 1's own LPC; primary residuals have already whitened most
of that component away, leaving contemporaneous innovation
correlation that the entropy coder's cross-channel context
(method 3 mode 2) already partly extracts. The loss is largest
exactly where kind 5 earns its keep (Rosevere ambient, +0.462%).
Caveats: effort 6 only (effort >= 8 DDS refits cross bases and
was not trialled with the residual reference); 8 taps only, matching
the replaced lane; the add-on form (both lanes offered, exact
admission per leaf) was deliberately not trialled in this track —
it would need its own exact trial against candidate-crowding, and
the prior interchannel add-on evidence is negative. Revisit only
on material where kind 5 rarely wins leaves but innovation
correlation is demonstrably high, or if the sample lane is ever
removed for decode-cost reasons and a cheaper cross lane is wanted
at a measured small ratio cost.

## Archival dense long sign-sign / combiner lane (implemented 2026-12-17)

The gap-3 revisit condition (b) is now met: effort 9 is the
archival tier, so the dense 512/1024-tap sign-sign stage and the
sign-sign combiner are implemented as exact-flagged effort-9
trials, replacing the incumbent leaf's sign-sign stage (the
screening probes added a stage after the full cascade; the
combiner's {order/16, order/4, order} sub-filters already span
the classic 256-tap scale, and replacement keeps decode cost at
512-1344 MACs/sample on winning leaves instead of stacking on
top of the existing stage). Encoding reuses the previously
refused sign-sign order codes 6/7 (orders 512/1024) with the
step code reinterpreted: codes 0-3 are dense steps {1,2,4,8},
codes 4-6 are combiner base steps {2,4,8} (sub-steps {4,2,1}s,
combiner step 16s, combiner weights init 16384/3 clamped to
+-16384, sub-filters adapted on the combined error sign -- the
gap-3 winning form), code 7 is refused. No header bits are
added, every pre-existing bitstream decodes identically, and
older decoders refuse long-stage leaves. Normative equations
are in docs/FORMAT.md ("Adaptive cascade"); the independent
Python decoder implements them and reproduced a long-stage
pop file bit-exactly.

Encoder admission is exact and additive, like DDS itself: after
the DDS-refined trials at a terminal segment (len >= 8192), the
incumbent spec's sign-sign stage is replaced by each of
{dense 512 step 1, dense 1024 step 1, combiner 512 base 4,
combiner 1024 base 4}, screened by exact Rice size of the coded
residuals (admitted to the exact trial within 6.25% of the
incumbent's exact bits, since bitplane coding beats Rice by a
few percent on cascade leaves) and admitted only when the
complete leaf encoding is strictly smaller. The lane therefore
cannot enlarge a file; its costs are encode time (four extra
screened trials per terminal segment at effort 9) and decode
MACs on leaves where it wins, which is why it is effort-9-only.

Exact complete-file bytes, effort 9, first 32768 samples of each
excerpt (pop/Komiku/Rosevere 44.1k/16, Haydn 48k/24; short crops
because a 20 s effort-9 encode is ~400-600 CPU-seconds and the
VM was saturated -- do not pool these with the 20 s figures
above; longer leaves amortize the 512/1024-tap adaptation
better, so these are a lower bound on the lane's per-leaf
effect, not a full-excerpt claim), verified lossless:

| excerpt | base e9 | + long lane | delta |
| --- | ---: | ---: | ---: |
| pop | 29,340 | 29,300 | -40 (-0.136%) |
| Komiku | 90,275 | 90,122 | -153 (-0.170%) |
| Haydn | 106,238 | 106,083 | -155 B, -0.146% |
| Rosevere | 25,118 | 25,118 | 0 (byte-identical) |
| total | 250,971 | 250,623 | -348 B, -0.139% |

Reading: the lane fires and wins exact size on pop and Komiku
even on 32768-sample crops where adaptation warm-up is a large
fraction of the leaf, and is a byte-identical no-op where it
does not win (Rosevere). This is consistent with the screening
oracle (-0.24/-0.30% weighted for dense 512/1024 on 10 s
effort-8 residuals) once replacement-vs-add-on and crop length
are accounted for. A full 20 s effort-9 confirmation on these
four excerpts remains open (CPU-bound, not blocked on design);
the exact-admission construction bounds the downside at zero
bytes regardless.

## MDL synth program lane (kind 6, implemented 2026-12-17)

B2 exact follow-up to the screening probe in docs/EXTREME.md
("B2 prototype result"). The program is not a replacement
predictor: it is a cascade-input lane. A segment (len >= 8192) is
partitioned into 4096-sample sub-blocks; each sub-block carries a
charged admission flag and, when admitted, up to 12 fitted free
sinusoidal partials (format allows 16) with quadratic polynomial
amplitude envelopes (6 signed 12-bit coefficients per partial,
power-of-two coefficient step). Frequencies sit on a
sr/(4096*128) grid, charged 18 bits each; a partial costs 90
charged bits all-in. The coded sequence is `e = x - model`
(model 0 in non-admitted sub-blocks and before the segment),
offered as three exact-trial extras -- LPC-16 on `e`, LPC-16 on
`e` plus the NLMS/sign-sign cascade (128/1024, 32/2048,
sign-sign 256/step 8), and `e` directly into the same cascade --
so the lane can never crowd a portfolio candidate out of its
trial and is admitted only when the complete leaf, every program
parameter charged, is strictly smaller. Both stereo streams are
offered (that mattered: first-stream-only capped the Rosevere win
at -0.242%, below the 0.3% gate; both streams reached -0.472%).
Effort >= 8 only. Synthesis is integer-only (Q30 oscillator
recurrence, CORDIC rotation coefficients from the transmitted
frequency code, Q15 envelope coordinate; docs/FORMAT.md "Synth
model"); the independent Python decoder implements it and
reproduced a kind-6 file bit-exactly. Decoder safety: frequency
codes, coefficient shift <= 24, LPC order/shift/L1 bounds, and
`|e| <= 2^min(eff_width+1,40)` are all refused out of range, so
crafted programs cannot overflow reconstruction.

Encoder fit is greedy spectral-peak matching pursuit with
quadratic-envelope partials and phase-slope frequency
refinement, checkpointed at 4/6/8/10/12 partials. A sub-block is
screen-admitted only when OLS-LPC-16 + optimal-Rice bits of the
exact integer-model residual plus charged parameters beat the
same screening of the raw block by 1.5%. That OLS screen is the
honest one: the original B2 screening used autocorrelation
LPC-32 and overstated headroom several-fold (Komiku weekly_fair
screened -5.3% admitted there; against OLS the same programs
lose and admit nowhere).

Exact complete-file bytes, 131072-sample crops at 5 s offset
(real licence-verified excerpts; short crops because effort-8/9
encodes are minutes of CPU each on the saturated VM -- do not
pool with 20 s figures), baseline = same tree with the lane
disabled, verified lossless:

| crop | base e8 | + synth e8 | delta |
| --- | ---: | ---: | ---: |
| Rosevere curiousity (pop/ambient) | 120,717 | 120,147 | -570 (-0.472%) |
| Cohen gazing (pop) | 328,771 | 328,771 | 0 |
| Komiku weekly_fair | 161,574 | 161,574 | 0 |
| Soft and Furious game_on (electronic) | 122,377 | 122,377 | 0 |
| Haydn Lark quartet | 343,146 | 343,146 | 0 |

Variants on Rosevere e8: B=2048 first-stream -0.128%,
B=4096 first-stream -0.242%, B=4096 both streams -0.472%
(13/32 root sub-blocks admitted in the winning mode);
screening margin 0% was worse (-0.052% at B=2048) than 1.5%.
Effort 9 Rosevere: base 118,836 -> 118,342 (-494, -0.416%).

Reading: the >= 0.3% slice gate is met on sustained
synth/ambient material (Rosevere) and the lane is a
byte-identical no-op where OLS already captures the tonal
structure (electronic/Komiku/Cohen/Haydn crops admit ~nowhere).
Exact admission bounds the downside at zero bytes; costs are
archival encode time (program fit per candidate segment) and
decode synthesis on winning leaves (~12 partials x ~10 ops).
Deeper variants that could widen the win: harmonic programs
with bitmap + linear envelope (~half the parameter bits),
program persistence/delta coding across sub-blocks, and shared
stereo parameters. Retry only with one of those, screened
against OLS, not autocorrelation.
## Fine NLMS mu grid (implemented 2026-12-17)

Follow-up to the adaptation audit (docs/ADAPTATION.md): the classic
3-bit NLMS mu table {512..16384} has ratio-2 steps at the low end,
and an intermediate mu beat the searched grid optimum whole-leaf
held-out (-0.086% at train-selected mu x0.75). NLMS order code 6
(previously refused) is now a fine-mu escape per stage: a `u3`
classic order code (0-5; nested escape refused) and a `u4` code
into {256, 384, 512, 768, 1024, 1536, 2048, 3072, 4096, 5120,
6144, 7168, 8192, 10240, 12288, 14336} -- the classic values
interleaved with intermediates, plus 256 below the classic
minimum; 16384 stays classic-only. The escape costs 4 extra
header bits per stage, is emitted only for non-classic mus, and
older decoders refuse escape leaves. Order code 7 stays refused.
Normative layout in docs/FORMAT.md; the independent Python
decoder implements it.

Encoder admission is additive exact trials off the incumbent
leaf (like DDS and the long sign-sign lane): once a leaf is
final, neighbouring union-grid mus (one/two fine steps down, one
up; stage 2 alone and both stages together) are screened by
exact Rice size on a 16384-residual prefix and the two
best-screened variants get a complete exact encode, admitted
only when strictly smaller including the escape header bits.
The lane therefore cannot enlarge a file. DDS deliberately
keeps stepping the classic mu table: stepping the union grid
changed its prefix-scored search path and regressed pop e8 by
+498 B exact (856,131 -> 856,629), while additive trials off
the DDS-refined incumbent cannot regress.

Exact complete-file bytes, verified lossless (CRC + PCM hash),
base = pre-change encoder at the same head otherwise:

| excerpt | e6 base | e6 fine | delta | e8 base | e8 fine | delta |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| pop (44.1k/16) | 866,582 | 866,246 | -336 (-0.039%) | 856,131 | 855,631 | -500 (-0.058%) |
| Komiku (44.1k/16) | 1,805,060 | 1,804,267 | -793 (-0.044%) | 1,793,480 | 1,793,308 | -172 (-0.010%) |
| Haydn (48k/24) | 2,627,510 | 2,625,555 | -1,955 (-0.074%) | 2,605,568 | 2,605,115 | -453 (-0.017%) |
| Rosevere (44.1k/16) | 864,178 | 862,903 | -1,275 (-0.148%) | 868,407 | 867,383 | -1,024 (-0.118%) |
| total | 6,163,330 | 6,158,971 | -4,359 (-0.071%) | 6,123,586 | 6,121,437 | -2,149 (-0.035%) |

Reading: every excerpt wins at both efforts, consistent with
the audit's whole-leaf signal once the incumbent is a portfolio
(not per-leaf searched) mu at e6 and DDS-refined at e8, and
only the two best-screened neighbours are exact-trialled.
Rosevere gains most, as the audit's low-bits/residual leaves
suggested. Costs are encode time (prefix screens plus up to
two exact encodes per final NLMS leaf) and 4 header bits on
escape leaves; decode cost is unchanged (same NLMS stage, a
different mu constant).

## Archival lanes deepened: long-stage steps, sparse lanes 4-6 (2026-12-18)

Three archival-tier follow-ups, all exact-admission so none can
enlarge a file; costs are encode time (and, for the sparse lanes,
a format extension older decoders refuse, failing closed).

**Dense long sign-sign / combiner, deeper trial set.** The
effort-9 lane above trialled only {dense 512/1024 step 1,
combiner 512/1024 base 4}. It now trials every step the format
admits at those orders except dense step 8 -- dense steps
{1,2,4} and combiner base steps {2,4,8} at both orders, twelve
variants, the original four first so the Rice screen threshold
tightens as winners land. No format change. Exact complete-file
bytes, effort 9, verified lossless, base = same head without the
expanded set (short crops; adaptation warm-up dominates, so
these are a lower bound on the per-leaf effect, not a
full-excerpt claim -- do not pool with the 20 s figures):

| crop | base e9 | + deeper set | delta |
| --- | ---: | ---: | ---: |
| pop 8192 | 7,613 | 7,613 | 0 (identical) |
| Komiku 8192 | 23,518 | 23,517 | -1 |
| Haydn 8192 | 26,928 | 26,928 | 0 (identical) |
| Rosevere 8192 | 6,600 | 6,600 | 0 (identical) |
| pop 16384 | 14,815 | 14,815 | 0 (identical) |
| Komiku 16384 | 46,001 | 46,001 | 0 (identical) |
| Haydn 16384 | 52,705 | 52,705 | 0 (identical) |
| Rosevere 16384 | 12,867 | 12,863 | -4 (-0.031%) |

Reading: at crop lengths the extra steps are nearly free of
effect -- the original four settings already capture almost all
of the lane's win, and the joint DDS now also steps long
orders/steps within their own tables (2026-12-18 hardening
fix). The expanded set is kept because exact admission bounds
the downside at zero bytes and longer leaves (where the lane
earns its -0.14% at 32768) are exactly where step choice has
room to matter; the honest claim is "no regression, -1 to -4 B
on these crops", not a ratio improvement.

**Sparse-PCM refinements (lanes 4-6, relaxed grid gate).**
Format extension in docs/FORMAT.md: lane 4/5 are mu-law/A-law
index for >16-bit containers (levels scaled by 2^(bits-16) --
a companded source stored at 24/32 bits, where the grid lane
could only recover the level, not the smooth index); lane 6 is
the block grid at 256-sample blocks; and at effort 9 the grid
gate relaxes from mean w >= 0.5 to any varying w with positive
sum (sparse quantization: a few strongly quantized blocks among
clean ones). Lane 6 and the relaxed gate are effort-9 trials
only; scaled companding trials at every effort like lanes 1/2.
The independent Python decoder implements lanes 4-6 and
reproduced a lane-4 file bit-exactly; crafted scaled-lane-in-
16-bit wrappers are refused in tests.

Exact complete-file bytes on derived slices (documented
processing of real excerpts only; 8192-sample crops unless
noted), verified lossless:

| slice | base | + refinements | delta |
| --- | ---: | ---: | ---: |
| Rosevere mu-law levels in 24-bit, e9 | 28,625 | 2,800 | -25,825 (-90.2%) |
| Rosevere mu-law levels in 24-bit, e5 16384 | 14,516 | 5,082 | -9,434 (-65.0%) |
| Rosevere mu-law 16-bit control, e5 16384 | 5,066 | 5,066 | 0 (identical) |
| Rosevere grid512 control, e5 16384 | 5,043 | 5,043 | 0 (identical) |
| Komiku sparse-quantized (w=4 every 16th 512-block, mean w 0.25), e9 | 23,518 | 23,192 | -326 (-1.39%) |
| Rosevere grid256-quantized, e9 | 2,985 | 2,985 | 0 (identical) |

Reading: scaled companding is the large win -- plain coding of
mu-law levels in a 24-bit container is near-incompressible
(28,625 B for 8192 stereo samples, worse than the clean
excerpt), and the index lane recovers the 16-bit index size.
The relaxed gate wins -1.39% on its target slice, which the
mean-w gate previously refused to trial at all. Lane 6 did not
win on the grid256 slice (the 512 quotient already captures
the level-based w sequence there; the doubled side bits eat
the finer quotient) -- it stays as an exact-admission trial
for material quantized on a genuinely finer period, with no
claim beyond zero regression.

## Section template lane (B12, implemented 2026-12-19)

The B12 section-graph probe (docs/LIBRARY_MODEL.md prototype 5)
measured -3.986% within-track long-lag saving on structured
material against a weak LPC-16 + Rice baseline, cross-track ~0,
edit-script DP within 0.0016 pp of the per-block oracle. The
in-codec generalization keeps that shape and discards the pool:
kind 7 (bar template) now also codes a 32768-sample section as a
gain-scaled copy of decoded PCM up to 2^23 samples earlier, with
LPC-16 on the correction and the incumbent NLMS/sign-sign cascade
inherited, admitted per leaf by exact coded size against the full
stack at effort >= 8. Per-leaf admission is the edit script:
consecutive leaves at one lag are a COPY run, a lag change is a
jump, an ordinary leaf is an insert; the probe's DP-vs-oracle gap
says explicit op syntax would buy nothing measurable.

Format (docs/FORMAT.md "Section history"): must-understand bit 0,
set only when a winning leaf actually references positions before
its frame, so unflagged files keep independent frame decodability
and pre-flag decoders refuse flagged files at the header. The
template sample is defined in the current frame's stream
coordinates (its decorrelation mode/coefficient and wasted-bits
shift applied to decoded PCM history), which makes the reference
meaningful across frames that chose different decorrelation.
Flagged files decode frames in order with a bounded retained
history (2^23 + 64 samples/channel in the reference decoder),
range decoding decodes forward from the first frame, streaming
retains the same history, and sparse-PCM inner frames stay
frame-local. `--no-section-history` / `EncodeOptions` opt out;
streaming encodes never set the flag.

Encoder search: a whole-track section graph (quarter-block
spectral fingerprints, cosine retrieval with diversity
suppression, shift-refined waveform correlation, diagonal
propagation of the previous block's lag as COPY continuation)
proposes at most two lags per 32768-sample block at |corr| >= 0.6,
alongside the in-frame bar-template lag. Long leaves are trialled
only when the copy run covers the whole node; split exploration
is forced down to block size along candidate paths so edit
boundaries are priced exactly. Frames still encode in parallel:
candidates and template materialization read the original PCM.

Exact in-codec trial (effort 8, auto 262144-sample frames,
complete-file bytes, verified lossless; section vs
`--no-section-history` on the same binary). Full-track encodes
repeatedly died to VM OOM/restarts under swarm contention, so the
receipt is 1048576-sample crops chosen from the probe's diagonal
runs; the full 13-track slice remains to be measured on a quiet
machine and no full-track percentage is claimed here:

| crop | no-section | section | delta |
| --- | ---: | ---: | ---: |
| 76 Komiku blocks 10-41 (repeat lag 10 blocks, corr 0.987) | 1,656,448 | 1,504,741 | -151,707 (-9.159%) |
| 41 Loyalty Freak blocks 0-31 (repeat lag 10 blocks, corr 0.688) | 2,011,451 | 2,011,451 (no flag, byte-identical) | 0 |
| 63 Zabriskie control blocks 0-31 | 1,790,584 | 1,790,584 (no flag, byte-identical) | 0 |

Reading: where the repeat is near-identical the lane converts
the probe's gross saving into exact bytes at a scale no local
predictor reaches; where correlation is moderate (41 crop) no
section leaf beat the full stack and the file stayed unflagged,
matching the probe's concentration (four fifths of gross saving
at |corr| >= 0.95). Exact admission bounds the downside at zero
bytes per leaf; the costs are encoder search time, the flagged
file's seek/error-containment semantics above, and decoder
history memory. Revisit: 16384-sample section leaves, corr-gate
and top-k tuning against the full slice, warp (probe: shift+gain
captured nearly all), DDS base moves for section leaves at
effort 9/10, and the full-track measurement itself.

Full-track slice measurement (wave 5, 2026-12-19): the exact
instrument is now in-tree -- `measure_section_history` /
`flitzsound section-measure --effort 8` reports per-frame payload
bytes with and without section history; the complete-file delta is
exactly the sum of per-frame deltas (header size is
variant-independent, frame records carry the same 12-byte
overhead). Frames with no gated candidate (|corr| >= 0.6 in any
32768-sample block) encode byte-identically in both variants --
the graph reaches the search only through candidate lag trials
(len >= 32768) and candidate-forced split exploration
(len > 32768) -- so candidate-only runs give the exact delta, and
non-candidate frames need one encode for the denominator. At
effort 8 the without-section encode also memoizes segment subtrees
whose search is provably identical in both variants (nodes shorter
than a section block, or with no gated block in range; stream 1
additionally requires identical cross-residual buckets), so the
with-section encode re-searches only candidate paths. Both
variants run the complete file-encode search, bundled C4/C5,
coefficient-inheritance, swap-order and DP trials included:
those lanes were originally skipped under the instrument to save
screening cost, on the mistaken argument that omitting a lane
from both A/B variants keeps the delta exact -- it does not,
whenever the lane wins asymmetrically, which is exactly how the
wave-6 swap/inherit lanes broke the `section_measure` test on
2026-12-20 (exact-head CI failure at 4c9110e; the sanitizer
quick shard also timed out at 25 minutes on the added file-encode
cost). The memo key therefore carries the previous LPC leaf's
coefficients (inheritance input) and the decode order (swap
input). The `section_measure` test asserts the measured delta
and full totals equal `encode()` complete-file sizes with and
without section history on stereo material with a winning
section leaf. Graph
density over the full probe slice (13 primary + 6 control tracks,
full length): primary 397/422 candidate frames and 2484/3321
gated blocks (74.8%); control 165/277 candidate frames and
539/2188 gated blocks (24.6%) -- candidate-only skipping saves
little on structured material, as the density says. The exact
per-frame slice run itself is checkpointed/resumable per frame
but still outstanding under VM swarm contention (effort-8 frame
pairs are hundreds of CPU-seconds; the contended VM gives each
worker a few percent of a core), so no full-track percentage is
claimed yet; the crop receipt above and the probe remain the
gate evidence.

Wave-6 slice run (2026-12-20, binary at 2c671d4, current stack
with C4/C5 skipped under the instrument per that commit;
1 worker, `--trust-noncandidate`, staggered probe-saving order
76/77/41/control-63 first, durable per-frame JSONL in the
wave6-b12 run directory, resumable by frame): track selection
replicated exactly from the probe (`select_tracks`, cap 3;
13 primary + 6 control). Komiku 76 graph verified exact:
21 frames, 20 candidate frames, gated blocks 150/161, header
518 bytes. Frame pairs on the current stack measure far above
the wave-5 estimate -- the first repeat-region frame pair
(Komiku 76 frame 2, including graph rebuild) passed 600
CPU-seconds unfinished at a ~10%-of-a-core share under the
1.5-core cell quota, so the 699-frame slice is ~100 core-hours
at this rate and no full-track percentage is claimed yet; the
wave-6 slice runner checkpointed exact per-frame bytes as they
landed; it is not running now. Superseded as queue item by PLAN item 7: the
13+6 slice/e8 shape above is historical, not a
pre-registered population/effort/gate; B12 full-track
measurement is owed with no queue position until
pre-registered, and no full-track ratio is claimed. Effort 6 needs no measurement: the section graph is
built only at effort >= 8 (`encode()` gate), so
`--no-section-history` is a no-op at e6 and the delta is
exactly 0 bytes with no flag on every track by construction.

Seek verdict (2026-12-19, flagged Komiku 76 crop file vs its
unflagged twin, reference-decoder API): full decode, streaming
decode, and range decodes at frame boundaries, inside the repeat,
at the tail, empty, and a large unaligned range are all
bit-exact for both files; out-of-bounds ranges throw. Clearing
the must-understand flag on the flagged file makes full and
repeat range decodes throw (no silent wrong audio); an unknown
must-understand bit is refused at probe and decode; corrupting
the tail frame leaves an early range exact but full decode
throws; corrupting frame 0 blocks a later range in the flagged
file (decode-forward dependency honoured) while the unflagged
file's later range stays exact (frame independence preserved).
Verdict: seek semantics are as specified -- flagged files seek
by decoding forward with bounded history, unflagged files keep
independent frames, and every tamper/corruption path fails
closed.

## Gain-trend coefficient refits (B14, implemented 2026-12-19)

Follow-up to the B14 screening result (docs/EXTREME.md "B14 + B8
prototype result"): decay-LPC admitted -2.41% on the ambient
slice against a weak autocorrelation-LPC-32 + Rice baseline, as
generic amplitude-trend stationarization, not a reverb-tail
effect. The exact in-codec form needs no format change and no
charged parameter. The screening de-decay transform
y = x*exp(+a*n/N) with LPC fitted in the flattened domain is
algebraically exponentially time-weighted OLS of the ordinary
coefficients (weights exp(2*a*n/N)) plus a per-lag taper
exp(-a*(i+1)/N), so a gain-trend variant is just a different
quantized coefficient set in the existing leaf header; the
decoder is untouched and older decoders read the files.

Encoder admission is additive exact trials off the incumbent
leaf (like DDS and fine-mu): once a leaf is final (including
the effort-9 split-acceptance comparison), the incumbent
predictor (kinds 3/4/5/6/7, same kind/order/shift/cascade) is
refitted under exponential weights for total trends of
+-{2, 3.5, 5.5, 8, 12, 18, 24, 36, 48, 60, 90, 120} dB across
the segment, screened by primary-residual partitioned-Rice size
plus coefficient header bits, and the five best-screened
variants get a complete exact encode, admitted only when
strictly smaller. Effort >= 6, segments >= 8192 samples. The
lane therefore cannot enlarge a file. A local-energy-weighted
refit (weights 1/smoothed local energy, the nonparametric
relative-error form) rode in the same pool during measurement
and never screened into the exact trials; it is not shipped.

Exact complete-file bytes, verified lossless, 262144-sample
crops at 2 s offset from the licence-verified excerpts, effort
6, base = the full shipped stack at a24e72e (after the B12
section lane and effort-10 epoch trial landed) without the
lane; re-measured on that base, every file byte-identical to
the first measurement on the pre-B12 base. A lane file also
decodes bit-exactly with the base binary (Rosevere crop
checked), as the no-format-change design requires:

| crop | base | + lane | delta |
| --- | ---: | ---: | ---: |
| pop game_on (44.1k/16) | 261,361 | 261,194 | -167 (-0.064%) |
| Komiku we_need_a_plan (44.1k/16) | 439,387 | 436,757 | -2,630 (-0.599%) |
| Haydn lark quartet (48k/24) | 744,870 | 744,719 | -151 (-0.020%) |
| Rosevere curiousity (44.1k/16) | 256,427 | 252,419 | -4,008 (-1.563%) |
| Cohen gazing (24-bit) | 683,071 | 682,285 | -786 (-0.115%) |
| Zabriskie body/brains (24-bit) | 482,766 | 481,973 | -793 (-0.164%) |
| Zabriskie march_to_the_sky (24-bit) | 542,321 | 541,796 | -525 (-0.097%) |
| Zabriskie another_version_of_you | 292,735 | 292,650 | -85 (-0.029%) |
| Dubruiel emergence | 546,912 | 546,794 | -118 (-0.022%) |
| ambient slice (last six) | 2,804,232 | 2,797,917 | -6,315 (-0.225%) |
| total | 4,249,850 | 4,240,587 | -9,263 (-0.218%) |

Every crop wins. The screening number does not transfer as
stated -- the ambient slice is -0.225% exact, not -2.41% --
because the shipped cascade already harvests most trend
stationarization; what survives is concentrated where the
screening said it would be (Rosevere -1.56%, Komiku -0.60%).
Grid extent matters more than the screening suggested: its
chosen decay sat at the +-12 dB grid edge in over half the
blocks, and on the Rosevere crop the exact gain grew with the
grid (-0.64% at +-36 dB with 3 exact trials, -1.28% at +-60,
-1.56% at +-120 with 5 trials), with winning trends spread
across the whole grid including both extremes. At extreme
|trend| the weight ratio across the segment is enormous and
the fit effectively prices one end of the leaf -- a subset-fit
coefficient portfolio that keeps cascade continuity, unlike a
split, which resets the cascade and pays a second header. That
is the honest mechanism at the extremes; the small-|trend|
wins are the screening's stationarization. Cost is encode time
only (24 screened refits plus up to five exact encodes per
final leaf; pop crop sequential wall 19.1 s -> 37.2 s on the
measurement VM, roughly 2x at effort 6); decode cost and
format are unchanged. Section-history kind-7 incumbents refit
against their materialized template, exactly as their
residuals are computed. Revisit:
middle-window subset fits (the grid only prices the ends),
wider grids, more/better-screened exact trials, and
cascade re-optimization after a lane win.

## Bundled C4/C5 entropy + C8 DP segmentation (implemented 2026-12-20)

Follow-up to the wave-5 C prototypes (docs/EXTREME.md
"C5/C7/C8/C4/C12 prototype results"): C4 masked outlier
separation (-0.76% exact on held-out e5 dumps), C5 per-leaf
stereo residual regression (-0.235% of total), and C8 DP
segmentation (-0.31% exact-cost DP under the screening coder)
are integrated as exact-admission lanes. Both assign meaning
only to previously refused codes, so existing files decode
identically and older decoders fail closed: bundled C4/C5 is
the bitplane method-3 maximum-plane-63 escape (method 3 mode 3
itself is the probability bundle / mlp48 union landed
2026-12-19, wave-6 tables 2026-12-20; bundle submode effort
>= 5, mlp48 submode effort >= 8; h48 union -0.3203% exact
held-out leaf-admission bits, e5 hybrid crops, 111/111,
whole-file unmeasured; h64 gate FAILED, mlp48 kept), DP
segmentation is frame mode 6
(docs/FORMAT.md "Bundled C4/C5 escape" and "DP-segmented
frame").

Bundled C4/C5 (effort >= 5, leaves >= 1024 residuals): the
incumbent final leaf is re-trialled with C5 alone (top two
screened alphas around the least-squares centre), C4 alone
(top two screened thresholds), and C4+C5 combined (top alpha,
thresholds screened on regression-reduced residuals), each
exact-encoded with the enhanced bitplane model (cross context
when a partner stream is retained). Screening scores are
mean-absolute approximations; admission is by complete writer
bits against the actual complete encoding of every other
entropy method and mode (including mode 3), so a bundled leaf
is emitted only when strictly smaller and no leaf can regress.
C4 outlier positions are known-zero in the masked bitplane
coding (bits not coded, no context update), with Rice-gap
positions and Rice/arithmetic excesses; C5 predicts
`round(alpha * partner / 128)` from stream 0's retained coded
residuals.

C8 DP segmentation (effort >= 8, frames >= 131072 samples;
lattice refined to 4096 later on 2026-12-20 — see "DP lattice
refinement" below, which governs over the 8192 figures here):
dynamic programming over boundaries on an 8192-sample lattice
with candidate interval lengths {8192, 16384, 24576, 32768,
49152} plus a final partial interval. Interval costs in the DP
are the prototype's exact screening coder (OLS-16 shift-12,
coefficients and length syntax charged, exact optimal Rice
bits); pricing every interval with the full segment search was
measured first and abandoned -- it had not finished a 3 s
effort-8 crop after 3.6x the plain encode CPU time. The
DP-chosen intervals are exact-encoded with a bounded segment
search (no DDS/template/section/synth/pitch/gain-trend trials
inside intervals, so a DP win never uses section history),
each interior boundary is exact-refined by a proxy-screened
+-8192 shift, and the whole mode-6 frame (inner decorrelation
mode, interval counts and lengths all charged) is admitted
only when strictly smaller than the plain frame payload. The
trial also runs under the section-measure instrument, which
replicates the file encode exactly (see the instrument note
above).

Exact complete-file bytes, verified lossless, 3 s crops at 2 s
offset from the licence-verified excerpts. First measurement
base = shipped stack at ef797bc (before mode 3 landed), built
from that exact tree; an earlier comparison against a stale
branch binary in the build directory overstated the gain and
was discarded. After mode 3 landed on main (3354b94), the e5
crops were re-measured against that base with bundled
admission against mode 3 included. The new decoder decodes
base files bit-exactly; older decoders refuse bundled leaves
(maximum plane 63), as designed. The independent Python
decoder decodes the bundled crop files and the new
`bundled-c45-16` conformance vector byte-identically.

| crop | effort | base | + lanes | delta |
| --- | ---: | ---: | ---: | ---: |
| Komiku (44.1k/16) | 5 | 230,637 | 230,471 | -166 (-0.072%) |
| Rosevere (44.1k/16) | 5 | 135,238 | 135,222 | -16 (-0.012%) |
| Haydn (48k/24) | 5 | 435,166 | 435,119 | -47 (-0.011%) |
| e5 total (ef797bc base) | 5 | 801,041 | 800,812 | -229 (-0.029%) |
| Komiku (44.1k/16) | 8 | 216,449 | 216,438 | -11 (-0.005%) |
| Komiku (44.1k/16) | 5 | 230,315 | 230,156 | -159 (-0.069%) |
| Rosevere (44.1k/16) | 5 | 135,104 | 135,104 | 0 (not admitted) |
| Haydn (48k/24) | 5 | 434,974 | 434,967 | -7 (-0.002%) |
| e5 total (3354b94 base) | 5 | 800,393 | 800,227 | -166 (-0.021%) |

The prototype percentages do not transfer at face value: the
shipped cascade, gain-trend refits, section lane, enhanced
entropy stack and mode 3 already harvest most of what C4/C5
found on e5 dumps; what survives is concentrated on Komiku
(2 bundled leaves, -159 bytes against the mode-3 base), and
at e8 the remaining bundled win on that crop was 11 bytes
across 3 bundled leaves. The DP frame was not admitted on
the e8 crop (frame stayed plain decorrelation mode 3), so
the C8 transfer under the shipped segmenter is still
unproven on real material; the lane is exact-admitted and
cannot regress a frame, but no crop win is claimed for it.
Encode CPU time on the measurement VM rose roughly 20-25%
at e5 against the mode-3 base (Komiku user 63.5 s -> 78.8 s,
Haydn 107.6 s -> 131.4 s); wall times were
contention-inflated and are not quoted. Decode cost is
unchanged except masked/C5 arithmetic on bundled leaves.
Revisit: held-out corpus re-measure of the bundled lane,
exact-cost DP interval pricing at e9/e10 where the archival
budget is larger, and inherit-coefficients admission from
the C8 prototype.

## Swap-order frame + coefficient inheritance + DP lattice 4096 (wave-6 C-series deeper, implemented 2026-12-20)

Three exact-admission lanes from the wave-6 C-series revisit
(docs/EXTREME.md "C-series deeper (wave 6)", where C2
warm-start/envelope, C4 bundle-stack, C5 forward deeper forms,
C7 onset and C1 refitted trajectory are closed with numbers;
all wave-6 variants were scored against the current shipped
incumbent, not the old screening baseline):

Swap-order frame (mode 7, effort >= 5, stereo frames >= 8192
samples): the winning decorrelation mode is re-encoded with
stream 1's segment tree first, so stream 0 gains the reverse
C5 partner, cross-residual context and kind-5 reference from
stream 1 while stream 1 loses them; admitted only when the
complete frame payload is strictly smaller. Held-out
frame-level exact admission on effort-5 dumps: -0.0213% of
leaf-entropy bits (bundle form, 193/297 frames), -0.0256%
with time-varying alpha (not integrated). Encode cost roughly
doubles for stereo frames at effort >= 5 (full segment search
in both orders); decode cost unchanged. Skipped inside the
sparse-PCM wrapper (inner payload stays modes 0-4); runs under
the section-measure instrument like every other lane. DP mode 6
+ swap is not combined.

Coefficient inheritance (kind 3 order-0 escape form 0,
effort >= 5, leaves >= 1024 samples): final-leaf exact trial
re-encoding the incumbent leaf with the previous LPC-bearing
leaf's order/shift/coefficients in the same stream and frame,
cascade and entropy stack unchanged, coefficient syntax
replaced by the 8-bit escape. Held-out exact replay:
-0.2927% on leaves with a same-frame predecessor (35/45
wins). Forms 1-3 are reserved and refused (form 1 allocated
to D7, form 2 to the inheritance codebook, form 3 to
D5 pitch-neighbour; docs/D7D4_CHECKLIST.md syntax
freeze); codebook measured stronger (-0.3379%
same-frame subset) and is queued as inheritance
form-2 (PLAN item 2, gated on recorded held-out
33/33), with D7 in PLAN item 4. Disabled inside
DP intervals (interval cache is predecessor-independent); runs
under the section-measure instrument, whose memo key carries
the predecessor coefficients.

DP lattice refinement (encoder-only): C8 DP lattice
8192 -> 4096, interval lengths add 4096, boundary refinement
+-4096. Screening-coder exact DP at 4096 was -0.8809% vs the
8192 lattice (33/33 held-out tracks; 2048: -1.2152%), but
that coder is not the shipped segmenter, so no codec gain is
claimed from it; whole-frame exact admission still decides,
and DP encode cost rises.

Exact complete-file bytes, verified lossless, effort 5, 3 s
crops at 2 s offset (Komiku 44_komiku_opening 44.1k/16,
Rosevere 09_lee_rosevere_curiousity 44.1k/16, Haydn
04_haydn_lark_quartet4 48k/24), base binary built from
184eb12 (the tree this change rebased onto) vs the new
binary, same crops:

| crop | base | + lanes | delta |
| --- | ---: | ---: | ---: |
| Komiku | 353,319 | 353,235 | -84 (-0.024%) |
| Rosevere | 135,104 | 134,723 | -381 (-0.282%) |
| Haydn | 434,967 | 434,720 | -247 (-0.057%) |
| total | 923,390 | 922,678 | -712 (-0.077%) |

Encode user time rose about 50-65% at effort 5 (Komiku
103.3 s -> 157.0 s, Rosevere 16.2 s -> 24.5 s, Haydn
133.6 s -> 220.7 s; wall times contention-inflated, not
quoted), dominated by the swap trial's second full segment
search. Decode cost is unchanged. The independent Python
decoder decodes the crop files byte-identically, and the
`swap-inherit-16` conformance vector pins both new syntaxes.
A held-out corpus re-measure is still owed before any corpus
claim; the DP-lattice refinement is unmeasured on crops
(effort >= 8 only).
