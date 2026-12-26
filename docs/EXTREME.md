# EXTREME compression architecture proposal

Researched 2026-12-16. Clean-room: published papers, official
documentation, author summaries and benchmark reports only. No
competitor source was read for implementation details, and nothing
here copies Sac, OptimFROG, TAK, ALS, PAQ or neural-codec code.
Estimates are planning ranges, not claims; every candidate must pass
the exact-size, held-out, complete-byte rules in BENCHMARKS.md.

## Owner direction incorporated

Extreme, never-seen-before ratios; invest heavily in architecture;
pooled many-song compression that improves as the pool grows (delete
means uncompress the pool and recompress the remainder); component
decomposition and repeated sounds; multiple small local AI models
deeply integrated for classification, components and compression;
a pattern library; original ideas plus extensive training/refinement
rather than copying.

> Status wave100: pool closed negative through N=141
> (carrier/same-album-full-track revisit only);
> component/pattern negative (bar-template+B12
> exceptions, B12 full-track unmeasured). Direction
> below is historical/revisit framing.

That direction changes the target. A single-file codec is bounded by
the conditional entropy of one track. A pooled archive can also spend
bits once on shared structure: instruments, samples, production
chains, genre statistics, artist/album state, repeated sections and
learned priors. The honest product is therefore two coupled systems:

1. **Standalone `.fls`** — every file independently decodable,
   seekable, streamable, integer-deterministic, phone-decodable.
2. **Pooled archive profile** — a versioned local pool manifest plus
   shared model/dictionary/component assets; each track may reference
   pool state, exact admission decides, model bytes are charged and
   amortized explicitly, and removing tracks triggers a rebuild
   (uncompress + recompress) rather than leaving dangling references.

Never pool unlike claims: standalone, same-album pool, same-artist
pool, genre pool and whole-library pool are separate slices with
separate denominators.

## Where we stand, measured

Frozen held-out 33, cumulative-stack e8 re-measure (pin 2c671d4,
pre-h48, complete 33/33 2026-12-26, BENCHMARKS.md):
90,411,667 B, -5.36% vs FLAC-8 (33/33), -0.99% vs Monkey's
-c5000 (28/33), +1.15% vs OptimFROG max (5/33), Sac --high
-13.33% vs FLAC-8 on the 16-bit slice (43,496,159 B) - not
SOTA (previous complete e8 pin 5ae8512: 90,763,381 B, -4.99%).
Mode 3 h48
-0.3203% exact held-out leaf-admission bits e5 hybrid crops (111/111, whole-file unmeasured); h64
guarded gate FAILED 2026-12-22, mlp48 kept. The 2026-12-16
figures originally here (e8 -4.50%, behind OptimFROG ~0.94%)
are superseded. Sac is 1-16-bit mono/stereo only and decoded at
about 0.5x realtime in our VM run; OptimFROG about 3.5x. Our
encoder remains archival-slow at high effort.

Interpretation: past Monkey's overall at e8, behind OptimFROG,
and far behind Sac on
16-bit. The Sac gap is the architecture question. It is not explained
by one missing block: FlitzSound already has OLS, cascaded NLMS,
sign-sign, generalized decorrelation, cross-FIR, pitch, segment
splitting, bitplane+SSE, a trained correction table, long frames and
per-segment DDS. The remaining slope is calibration, search objective,
adaptation persistence, bias handling, probability-model detail, and
— for pooled material — shared structure no single-file codec can use.

## What the leaders actually do

### Sac

Author summary: simple OLS-NLMS predictor per frame including bias
correction; residuals encoded by a sophisticated bitplane coder
including SSE and various probability estimations; predictor
meta-parameters optimized with DDS per frame; deliberately asymmetric
design. Scope is WAV PCM 1-16 bit, mono/stereo. Published 16-file
44.1 kHz stereo corpus: Sac `--best` 8.303 mean bits/sample,
OptimFROG max 8.493, paq8px 8.530 in one table (8.561 in another
revision), MP4ALS RM23 8.718, Monkey's `-c5000` 8.817, FLAC about
9.33-9.385 depending revision. Encode `--best` took 4 h 37 min for
about 51 MB on an i7-13700H; decode about 1 min. Profiles trade
enormous encode search for the last percent: `--normal` already
89.6% of FLAC-8 size on that corpus, `--best` 88.6%.

Transferable lessons, clean-room:

- **Asymmetry is the product.** Sac spends hours searching a
  ~50-dimensional predictor meta-parameter space per long frame.
  Our e8 DDS gained -0.68% on three excerpts and roughly doubled
  encode time. There is headroom to spend 10-100x more encode at an
  explicit EXTREME tier, provided the objective is exact coded size
  or a very close surrogate and GPU/batch evaluation makes it sane.
- **Bias correction is a named stage**, not an afterthought. Our
  simple bias tests were negative, but context-dependent bias
  (CDCCR lineage) and fractional-part rounding bias remain untested
  in the current cascade.
- **Bitplane probability estimation is plural**: multiple estimators,
  logistic mixing, SSE. We have one primary model, one second model,
  SSE and a trained correction table. Measured saturation signals
  (richer keys +0.09pp; local/cross contexts -0.243% below gate) say
  more cells of the same key are nearly exhausted; new primitives
  (indirect bit-history states, per-class adaptation rates, warm
  starts, state carry) are the testable remainder.
- **Long frames.** Sac default frame length is 20 s (author
  Hydrogenaudio post; a 20 s excerpt is one frame). We moved to
  65536/131072/262144 samples by effort and gained. Adaptation
  persistence across seek checkpoints is the next decoupling step.
- **Search details from release notes**: DDS warm-starts from the
  previous frame's optimum (resetting usually hurts), evaluates on a
  fraction of samples at ~1000 function evaluations, cost functions
  are selectable (L1/RMS/Golomb/entropy/bitplane), cascade target
  decay is exponential and DDS-tuned, stereo model lives inside the
  OLS stage, bias model tracks mean/variance, DE/CMA alternates exist.
  Gap attribution estimate: search budget x frame length 2-4% of the
  16-bit gap, coded-size cost function 0.5-1.5%, bias/decay tuning
  0.5-1.5%, flexible stereo 0.3-1%.
- **fp64 platform sensitivity is a warning, not a model.** Sac warns
  compiler/CPU may affect output. FlitzSound's integer deterministic
  decoder is a genuine differentiator; do not trade it away.

### OptimFROG

Closed source, no format specification; target only. Published AES
work by Ghido & Tabus: rotation-like stereo preprocessing before
stereo prediction improved OptimFROG-AS by up to 5.10%, average
0.23%, on a 51.6 GB CD corpus, at almost no decoder complexity
increase, by reducing optimal interchannel orders and coefficient
magnitudes. Generalized stereo decorrelation plus optimal prediction
is the public description. It supports integer PCM to 32 bit, unlike
Sac, and remains the conventional ratio leader on our held-out set.

Transferable: per-segment rotation/decorrelation jointly optimized
with predictor order, not decorrelation fixed per frame; coefficient
magnitude as an explicit objective term (side-information and
adaptation cost), not only residual energy. Ghido-Tabus follow-on
work on optimization-quantization of least-squares estimates and
sparse stereo predictors points to quantization-aware coefficient
selection: choose quantized coefficients minimizing coded size, not
quantize the MSE optimum. Estimated 0.2-0.5%, encoder-only. The
asymmetric OptimFROG variant retaining max-class ratio at 5-20x
faster decode also proves forward side information can replace much
backward adaptation when search is strong.

### MPEG-4 ALS

Standardized forward-adaptive linear prediction (PARCOR coefficients,
orders far beyond FLAC), block switching, long-term prediction,
joint-channel difference coding, multichannel coding (MCC: residual
predicted from a reference channel residual with adaptive weights and
optional delay), Rice and BGMC entropy coding, plus a backward
RLS-LMS mode: cascaded stages (fixed first-order, RLS, then NLMS
stages) with a sign-sign-trained linear combiner, intra- plus
interchannel prediction. Published Sac-corpus ALS RM23 is behind
OptimFROG and Sac, ahead of Monkey's.

Transferable with patent caution: block-switching granularity,
multi-tap LTP jointly searched, residual-domain cross prediction,
combiner over cascade stage outputs. Our gap-3 probe measured RLS
and combiner add-ons after the current cascade as negative/below
gate; replacement architectures and joint search remain distinct
tests, but ALS-specific structure needs legal review before adoption.

### Monkey's Audio, TAK, WavPack

Monkey's Insane uses cascaded adaptive filters of orders 16/256/1280
in public format descriptions, plus a stereo predictor with intra-
and cross-channel taps adapted by sign rules. That long dense final
stage matches our finding that dense 512/1024 sign-sign captures pop
loop gain sparse taps miss, at high decode MACs. TAK's lesson is
different: Monkey's-High-class ratio at near-FLAC decode speed —
portfolio efficiency and implementation quality, not a new model.
WavPack's multipass decorrelation and median-zone entropy remain
slice winners (chiptune/hip-hop/jazz/folk in our corpus).

### PAQ / context mixing

PAQ7+ mixes many context models in the logistic domain with online
gradient-trained weights, then SSE/APM recalibration. ZPAQ components
include CM, ICM (indirect context: context -> bit-history state ->
probability), ISSE, MIX, SSE and MATCH (predict the bit that followed
the previous occurrence of the context). Mahoney credits ICM-ISSE
chains with most of zpaq's compression. paq8px on Sac's corpus is
close to OptimFROG, at extreme encode/decode cost.

Transferable: ICM/ISSE bit-history states (anti-dilution, recency),
MATCH as a mixer input within a frame, context-selected mixer sets.
Not transferable as-is: hundreds of models and per-bit neural mixing
at phone decode cost; GPL code must not be copied.

### Neural lossless

Long, Novack & Donahue (2026, arXiv:2603.08683) benchmark
autoregressive language-model compression with byte-level Trilobyte
tokenization across 8/16/24-bit: huge gains at 8-bit, consistent but
modest at 16-bit, narrower at 24-bit; per-dataset models much stronger
than generalists in our earlier reading, with 90M+ parameter decoders
and orders-of-magnitude slower decode. Bit depth, not sample rate or
domain, is the limiting factor: low bits are near-noise and no model
predicts them.

Our own measurements agree on shape: tiny MLP standalone loses
cross-artist; MLP as correction on the online mixer gains about
-0.5% held-out; distilled lookup table -0.36% integrated at ~0 MACs.
The binding constraint is MACs/sample and determinism, not parameter
count alone. Quantified: Trilobyte's 90M parameters imply roughly
180M MAC/sample at 16-bit, about 9000x our archival budget of
20000 MAC/sample; OmniZip-S (RWKV, speech) about 388x archival.
No published 2023-2026 neural system beats FLAC largely on 16/24-bit
stereo music within archival MACs with integer-deterministic decode.
State-space/Mamba and RWKV-style recurrences are architecturally
attractive (constant state, linear time) but evidence is 8-bit or
speech; treat as research, not a plan dependency. The feasible
neural shape is frame/subframe-rate: a model evaluated once per
1024 samples may spend ~20M MAC at archival budget predicting
residual scale/shape, bitplane corrections, mixer weights or
predictor-parameter corrections, integerized end to end (CDFs must
be bit-identical, not merely close). Overfitted per-file/per-pool
adapters are the neural form of the pooled archive: weights are part
of the compressed size and must be charged (a 3-minute track can
afford tens of KB if it wins exact size); online adaptation shared
by encoder/decoder avoids transmitting weights but must be
integer-deterministic. Neural-codec reconstruction (DAC/EnCodec) as
predictor is measured poor in Trilobyte's appendix; do not replace
the predictor with a perceptual codec.

> HISTORICAL (2026-12-16 proposal), superseded as a queue by docs/PLAN.md "Ranked queue from here" and docs/WAVE115_AUDIT.md: held-out e8 33/33 -> inheritance form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2. Estimates below are pre-measurement planning ranges, not claims. Pooled archive closed negative at excerpt scale (charged negative through N=141; carrier or same-album/full-track revisit only (excerpt same-album already charged-negative; full-track same-album unmeasured)); component decomposition templates/VQ/NMF negative; bar-template (kind 7) + B12 section-copy lanes shipped e>=8 exact-admission (B12 Komiku crop -9.159%, B12 controls byte-identical; receipt is B12-only); B12 full-track owed, no ratio claimed.

## Ranked architecture proposal

Gains are estimated incremental size reduction vs current e8 on
general music unless a slice is named. They overlap; do not add them.
Decode cost is incremental MACs/sample unless stated. Patent risk is
a planning flag, not legal advice.

| Rank | Proposal | Est. gain | Decode cost | Encode cost | Patent / licence risk |
| ---: | --- | ---: | ---: | ---: | --- |
| 1 | EXTREME search tier: joint DDS/CMA over predictor + decorrelation + segmentation + entropy hyperparams, exact-size objective, GPU-batched | 0.5-2.0% | 0 | 10-100x e8 | Low: generic optimization |
| 2 | Pooled archive: shared priors/tables/component dictionary, exact admission, charged amortization (SUPERSEDED wave 42: closed negative at excerpt scale, charged negative through N=141; carrier or same-album/full-track revisit only (excerpt same-album already charged-negative; full-track same-album unmeasured), docs/POOL.md) | 0% standalone; 0.5-5% pooled was a pre-measurement estimate, not a result | lookup | rebuild on change | Low if original; corpus licence care |
| 3 | Adaptation persistence across seek checkpoints (cascade + entropy state snapshots) | 0.1-0.6% | state load | low | Low |
| 4 | Context/fractional bias correction after cascade (CDCCR-style, original design) | 0.05-0.3% | ~1 lookup/sample | low | Low-medium: published method, implement generically |
| 5 | Per-segment decorrelation/rotation jointly with predictor order | 0.1-0.5% | tiny | medium | Medium: OptimFROG/ALS adjacent; generic rotation math |
| 6 | ICM/ISSE bit-history states for a context subset | 0.05-0.4% | +1 dependent lookup/bit | low | Low-medium: PAQ GPL code not copied; algorithm published |
| 7 | Multi-tap pitch/LTP + pitch-lag contexts, DDS-chosen | 0-0.4%, tonal/pop higher | low-medium | medium | Medium: ALS LTP adjacent |
| 8 | Component decomposition lane: repeated waveform/residual templates with exact references (SUPERSEDED: templates/VQ/NMF negative; bar-template + B12 exceptions, B12 full-track unmeasured) | ~0% general; 1-10% loop/electronic slices | copy/reference | high search | Low if original |
| 9 | Tiny integer GRU/SSM correction distilled to tables/LUTs (SUPERSEDED: tiny GRU, classifier/federation, and per-track/pool adapter negative/below gate; h48 integrated leaf-only, corpus-449 untrained/blocked) | 0.1-0.5% | 0-2000 by profile | training | Low-medium: model/data provenance |
| 10 | Per-class adaptation rates, warm-start priors, probability quantization audit | 0.02-0.2% | 0 | offline sweep | Low |
| 11 | Dense long sign-sign/combiner archival lane (512-1024 taps) | 0.1-0.35% weighted; pop ~1.5% | 512-1344 | medium | Medium: Monkey's/ALS adjacent |
| 12 | Sparse-PCM portfolio lane (gated, exact admission) | ~0% general; large sparse | branch | exact check | Low |
| 13 | Integer MDCT lane | ~0% expected general | medium | medium | High: SLS/Dolby patent history; do not adopt without FTO |
| 14 | Large AR transformer profile | up to several % 16-bit per-dataset; weak 24-bit | enormous | enormous | Medium: weights/data/determinism |


## Proposal details

### 1. EXTREME search tier (encoder-only, ship first)

Current e8 DDS: coordinate descent over cascade meta-parameters,
depth<=2 segments, 16384-sample prefix, exact bitplane size. It
gained -0.68% and doubled encode time. EXTREME generalizes it:

- **Search space**: LPC order/shift/base choice, NLMS orders/mus,
  sign-sign order/step, stage on/off, decorrelation mode/k/rotation,
  segment boundaries, pitch lag/gain/taps, entropy method and
  adaptation-rate class, bias-table strength. Discrete and continuous
  parameters in one vector; DDS for the outer loop (shrinking subset
  perturbation suits expensive objectives), CMA-ES or coordinate
  refinement for local polish, multi-start from portfolio winners.
- **Objective**: exact complete coded size of the segment/frame,
  including every side-information bit. Prefix scoring only as a
  screening stage with a measured proxy-to-exact correction; finalists
  always exact. Sac's cost-function menu (L1/RMS/Golomb/entropy/
  bitplane) exists because proxy choice matters; we should measure
  proxy regret explicitly and publish it in CODEC.md.
- **Budget allocation**: spend evaluations where predicted gain per
  evaluation is highest (segment entropy, disagreement between
  portfolio candidates, transient density). Easy segments keep the
  portfolio winner. This is where GPU batching belongs: thousands of
  candidate cascade evaluations are embarrassingly parallel; CPU
  verifies exact size. GPU proposes, CPU disposes — unchanged rule.
- **Profiles**: e9 EXTREME declares encode cost honestly (minutes to
  hours per track acceptable for archival), decode cost unchanged
  unless a declared archival lane (dense long stage, neural) is used.
  Never let EXTREME search silently change what a conforming decoder
  must implement; format flags declare lanes.

Kill criterion: if 10x e8 encode budget buys <0.3% held-out, search
is saturated and effort moves to model structure.

### 2. Pooled archive (the never-seen-before axis)

Design rules:

- **Pool manifest**: versioned, content-hashed list of member tracks
  (canonical PCM SHA-256), shared assets, and per-track reference
  records. A track file in pool mode is not standalone; the player
  must say so plainly and offer standalone export.
- **Shared assets, smallest first**: (a) context/correction tables
  trained on the pool; (b) coefficient/decorrelation priors;
  (c) component dictionary (below); (d) tiny integer model delta
  weights. Each asset is charged: report bytes/track at pool sizes
  1/10/100/1000 and the break-even pool size. An asset that only wins
  by hiding its bytes is rejected.
- **Exact admission per segment**: pool reference vs standalone
  encoding, complete bytes including reference syntax. Pool mode can
  therefore never lose to standalone on the same track except for
  manifest overhead, which is reported.
- **Delete/rebuild semantics** (owner direction): removing tracks
  uncompresses the pool and recompresses the remainder, so shared
  assets never reference deleted material and ratios re-optimize.
  Rebuild is incremental where possible (retrain tables, re-run
  admission) but correctness never depends on incrementality:
  verify-by-readback every track after rebuild.
- **Privacy/locality**: pool training is local; no upload; shared
  assets derived from copyrighted audio stay on the user's machine
  and are never committed or redistributed. Corpus research uses
  licence-verified material only.
- **Evaluation**: leave-one-track-out and leave-one-artist-out within
  pool; same-album, same-artist, same-genre and whole-library slices;
  cold-start curve vs pool size. Earlier library tests were negative
  for shared tables/history at track level (same-artist gain matched
  other-artist control; exact history zero hits) — pooled claims must
  beat that control, not merely beat standalone.

Expected shape: shared statistics alone are probably worth tenths of
a percent; component/sample reuse is where pooled electronic, hip-hop
and soundtrack libraries can win whole percents. Classical pools win
through production/room/instrument priors, if at all.

### 3. Component decomposition and pattern library

Original design, exact admission, slice-reported:

- **Analysis**: multi-resolution segmentation (transients, beats,
  sustained tones); cluster waveform and residual segments by
  normalized correlation under gain/polarity/time-shift; recurring
  drum hits, loops, bass notes, synth patches and room tails become
  dictionary components with exact integer templates.
- **Coding**: a segment may reference a component plus a coded
  residual difference (never a lossy approximation alone). Reference
  syntax charges component id, gain, shift, polarity and length.
  Fuzzy matches are allowed only because the residual makes it exact.
- **Small AI role**: classifiers propose component boundaries and
  candidate matches (instrument/onset/loop detection); exact size
  decides. A wrong classification costs encode time, never bytes.
- **Standalone vs pooled**: within-track repetition first (loops),
  then pool dictionary. Earlier exact-history tests found zero exact
  hits; fuzzy template + residual is the untested form, and its
  oracle bound must be measured before format work.

### 4. Multiple small AI models, deeply integrated

A federation, not one model:

- **Classifier/router**: genre/instrument/segment-type posteriors
  select context tables, priors and portfolio subsets. Decoder needs
  only the transmitted class id (or derives it causally); encoder
  search shrinks.
- **Correction models**: tiny integer GRU/SSM/MLP correcting mixer
  logits, distilled to lookup tables where possible (our -0.36%
  table is the template). Balanced budget <=2000 MAC/sample; archival
  <=20000; Fast ~0.
- **Predictor models**: small convolutional/recurrent residual
  predictors augmenting LPC on primary residuals, integer quantized,
  exact admission per segment. Must beat the cascade it displaces,
  not merely add to it.
- **Component models**: onset/loop/sample matching proposals (above).
- **Training discipline**: licence-clean corpus, performer-disjoint
  held-out, model bytes charged, int8 quantization loss measured,
  cross-platform bit-exact vectors, seed variance reported. A model
  that wins only same-album is a pool asset, not a shipped prior.

### 5. Probability-model primitives worth one test each

- ICM/ISSE bit-history states on a context subset.
- Per-class adaptation rates (significance/refinement/sign),
  counter-halving thresholds, warm-start priors per plane/class.
- Significance/refinement counter split and sign context audit:
  confirm the 192 contexts already separate them; if not, split.
- Probability quantization audit: exact size vs sum of -log2 p.
- Cross-frame entropy/cascade state carry with checkpoint snapshots
  for seek; measure transient loss at frame starts directly.

Each is a one-variable offline test on recorded residuals with a
pre-committed gate (0.1% to continue, 0.25% to integrate), following
the NEURAL.md discipline that produced both the correction table and
the honest negatives.

### 6. Prediction structure

- Per-segment decorrelation/rotation jointly optimized with order;
  coefficient-magnitude penalty in the objective.
- Multi-tap pitch/LTP with DDS-chosen lag/gain/taps; pitch-lag
  residual contexts in the entropy model.
- Residual-domain cross prediction as a replacement lane, not an
  add-on (add-on measured ~zero).
- Dense long sign-sign (512/1024) as a declared archival lane for
  loop material; sparse/strided geometry is closed (negative).
- CDCCR-style context bias and fractional-part rounding bias after
  the cascade, adapted slowly so as not to fight NLMS adaptation.

## What not to do

- Do not chase 20% general-music claims; no published evidence
  supports them at 16/24-bit. Extreme means beating Sac/OptimFROG
  measured, plus pooled/component slices where large gains are real.
- Do not copy Sac (MIT) or PAQ (GPL) code, OptimFROG/TAK behaviour
  beyond published descriptions, or ALS reference structure without
  legal review. Original implementation from published algorithm
  descriptions, with provenance recorded.
- Do not adopt integer MDCT, ALS PARCOR/LTP/MCC/BGMC as a package,
  Dolby/DTS tools, or CABAC-specific designs without a freedom-to-
  operate review. Generic LPC, Rice, arithmetic coding, NLMS/sign-sign
  adaptation and context mixing have deep prior art; specific
  standardized combinations are the risk.
- Do not ship float in the normative decoder, per-file models whose
  bytes are not charged, or pool references that break standalone
  playback silently.

> HISTORICAL (2026-12-16 proposal), superseded as a queue by docs/PLAN.md "Ranked queue from here" and docs/WAVE115_AUDIT.md: held-out e8 33/33 -> inheritance form-2 -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2. Estimates below are pre-measurement planning ranges, not claims. Pooled archive closed negative at excerpt scale (charged negative through N=141; carrier or same-album/full-track revisit only (excerpt same-album already charged-negative; full-track same-album unmeasured)); component decomposition templates/VQ/NMF negative; bar-template (kind 7) + B12 section-copy lanes shipped e>=8 exact-admission (B12 Komiku crop -9.159%, B12 controls byte-identical; receipt is B12-only); B12 full-track owed, no ratio claimed.

## Sequenced plan with gates

1. **Search**: EXTREME DDS objective-fidelity measurement, then joint
   search space + GPU batching. Gate: >=0.3% held-out at 10x e8 cost.
2. **Bias + persistence**: fractional/context bias, state carry with
   checkpoints. Gate: >=0.1% offline, >=0.25% exact to integrate.
3. **Entropy primitives**: ICM/ISSE, adaptation rates, warm starts.
   Same gates; kill fast.
4. **Stereo/pitch**: per-segment rotation, multi-tap LTP. Gate:
   >=0.3% on affected slices, no general regression.
5. **Components**: oracle bound for fuzzy template+residual within
   track, then pooled dictionary. Gate: oracle >=1% on loop slice
   before format work.
6. **Pool**: manifest + shared tables/priors with charged amortization
   and leave-one-out evaluation; delete/rebuild semantics. Gate:
   beats other-artist control, not only standalone.
7. **AI federation**: router + distilled correction + component
   proposals; predictor model only if it displaces cascade cost.
8. **Archival lanes**: dense long stage, tiny GRU/SSM, declared in
   format; decode cost printed in file info and player UI.

Success definition: standalone e9 beats OptimFROG max on the frozen
held-out set and closes most of the Sac 16-bit gap at declared decode
cost; pooled profile beats standalone by a measured, amortization-
charged margin that grows with pool size on at least one real slice.
Anything less is reported plainly as lagging, as now.

## Patent and licence notes (not legal advice)

- FLAC/Rice/LPC/mid-side: deep prior art, RFC 9639; low risk.
- Sac: MIT-licensed; reading/benchmarking is fine, copying code into
  an AGPL codec still needs provenance care — we implement clean-room
  from descriptions regardless (owner direction: original ideas).
- PAQ/paq8px: GPL; algorithm descriptions are published, code is not
  copied. ZPAQ specification describes ICM/ISSE/MATCH components.
- OptimFROG/TAK: closed; targets only. TAK licence terms remain
  unverified (COMPETITORS.md); OptimFROG binary local measurement
  only, never redistributed.
- MPEG-4 ALS: ISO reference licence is scoped to conforming products
  with a patent warning; Via's current MPEG Audio program lists
  AAC/MPEG-H, not ALS; essential-patent status unverified. Do not
  implement ALS as a package without FTO review.
- Integer MDCT/SLS: patent filings by Samsung/Thomson and others;
  US 7,991,622 (Microsoft, integer-reversible MLT) reported active
  to 2029-12-15. High risk, low expected gain. Skip.
- PAQ context mixing + SSE: ZPAQ author states no patents known for
  ZPAQ as specified, but US 7,864,083 (Mahoney/Ocarina, filed 2009)
  covers particular context-mixing of numeric sequences. Open source
  does not prove patent freedom; compare our mixer/SSE design against
  that family before release. Nominal expiry ~2029 before adjustment.
- Neural models: active patenting plus data/weight licensing;
  train on licence-clean data, ship integer weights with provenance,
  never import third-party weights without exact terms review.
- Copyright licence is not patent clearance: MIT/BSD (Sac, WavPack,
  Monkey's) contain no express patent grant. AGPL-3.0 grants only
  contributors' essential claims. Integer implementation does not
  avoid method claims. Formal FTO review list: integer MDCT,
  PAQ-style mixing+SSE, exact ALS combinations, neural correction,
  licensed-format player support, any adapted third-party code.

## Sources (accessed 2026-12-16)

- Sac author summary: https://audio-file.org/2024/11/06/sac-state-of-the-art-lossless-audio-compression/
- Sac repository and benchmarks: https://github.com/slmdev/sac
- Sac discussion (profiles, DDS/CMA, frame size): https://encode.su/threads/1137-Sac-(State-of-the-Art)-Lossless-Audio-Compression/page5
- Ghido & Tabus, Adaptive Design of the Preprocessing Stage for
  Stereo Lossless Audio Compression, AES 122 (2007):
  https://aes2.org/publications/elibrary-page/?id=14070
- Liebchen et al., The MPEG-4 Audio Lossless Coding Standard,
  AES 119 (2005): http://elvera.nue.tu-berlin.de/files/0737Liebchen2005.pdf
- Liebchen, MPEG-4 ALS — The Standard for Lossless Audio Coding
  (2009): http://elvera.nue.tu-berlin.de/files/1216Liebchen2009.pdf
- Huang et al., Cascaded RLS-LMS Prediction in MPEG-4 Lossless Audio
  Coding, IEEE TASLP 16(3), 2008: http://cs.joensuu.fi/sipu/pub/RLS-LMS_TIP2008.pdf
- Ulacha & Wernik, OLS+ and CDCCR multistage coder, Applied Sciences
  9(23):5218, 2019: https://www.mdpi.com/2076-3417/9/23/5218
- Tolson & Shoemaker, Dynamically Dimensioned Search, Water
  Resources Research 43, 2007: http://www.cs.ubc.ca/~hutter/earg/papers09/2005WR004723.pdf
- Mahoney, PAQ/context mixing and SSE: https://en.wikipedia.org/wiki/PAQ
- ZPAQ components (CM/ICM/ISSE/MATCH): https://en.wikipedia.org/wiki/ZPAQ
- Long, Novack & Donahue, Benchmarking Language Modeling for
  Lossless Compression of Full-Fidelity Audio, arXiv:2603.08683 (2026)
- Monkey's Audio theory: https://www.monkeysaudio.com/theory.html
- TAK overview: https://wiki.hydrogenaudio.org/index.php?title=TAK
- Hydrogenaudio lossless comparison:
  https://wiki.hydrogenaudio.org/index.php?title=Lossless_comparison
- Internal measurements: docs/BENCHMARKS.md, docs/CODEC.md,
  docs/NEURAL.md, docs/COMPETITORS.md, docs/LIBRARY_MODEL.md

## Brainstorm session 2026-12-16: original ideas, developed not dismissed

Owner direction: frequent planning/brainstorming, do not quickly reject
ideas, develop in full; real data only; speed does not matter at this
phase, only compression. Each idea below states hypothesis, a concrete
test on real corpus material, a keep/kill gate, decode cost, and its
classification / component / pool / AI link. A negative first test moves
an idea to its named deeper variant, not to the bin. All ideas are
original formulations for FlitzSound; none copies competitor code.

### B1. Segment classification -> predictor-family experts (prototyped below)
Hypothesis: tonal, transient, noisy and periodic blocks want different
predictor families; a decoder-reproducible classifier (causal features
only, zero side bits) or a tiny trained gate can pick the family the
exact-size portfolio would have picked, freeing trial budget for deeper
search within the family. Test: oracle vs rule classifier per 4096-block
(`tools/classify_oracle_probe.py`). Gate: oracle headroom >= 1% screening
and rule captures >= half, else develop trained gate on causal features
before judging. Decode cost: feature extraction per block, negligible.

### B2. MDL program synthesis for synth-like segments
Hypothesis: electronic segments are literally generated by oscillators,
envelopes and filters; encoding a short program (waveform class,
frequency trajectory, envelope breakpoints, filter state) plus exact
residual can beat sample prediction where the generator is simple.
Test: fit 1-3 oscillator + exponential-envelope models to electronic
excerpts, exact residual Rice bits vs LPC-32, parameters charged.
Gate: any admitted segment class with >= 5% segment saving. Deeper
variant if negative: program as *predictor input* to the cascade
instead of replacement. AI link: classifier proposes program class.

### B3. Pool stem-atom dictionary (NMF-style, integer)
Hypothesis: a pool of songs shares component atoms (kick, snare, bass
note, string swell) better represented as a learned non-negative
spectral dictionary with sparse activations than as waveform templates
(which failed: phase unconstrained). Residual stays exact and
time-domain. Test: learn 256 atoms on train performers, sparse-code
held-out spectrograms, measure residual bits after subtracting the
integer-rounded reconstruction. Gate: >= 0.25% held-out charged.
Deeper variant: atoms conditioned per pool, retrained on delete.

### B4. Beat-grid time-warped bar template
Hypothesis: repeated bars are time-warped, not sample-identical;
aligning repeats on a beat grid with per-repeat warp curve + gain
makes the template residual small where fixed-lag pitch fails.
Test: electronic/pop excerpts, bar segmentation by onset periodicity,
warp-aligned template residual vs pitch+LPC. Gate: >= 0.3% on the
electronic slice. AI link: beat tracker is a tiny trained model.

### B5. Fractal cross-scale prediction
Hypothesis: musical structure repeats across scales (motif at half /
double rate, octave partials); a block predicted from a resampled
earlier block (integer interpolation, gain charged) captures what
fixed-lag prediction cannot. Test: search scale factors 1/2, 2, 3/2
over previous 4 s, exact residual bits, oracle admission. Gate:
>= 0.2% oracle on any slice before building the search index.

### B6. Reversible residual companding bijection per class
Hypothesis: a learned monotonic integer bijection on residuals,
chosen per segment class, reshapes the distribution toward what
Rice/bitplane coding prices cheapest; entropy is invariant under
optimal coding but our coders are not optimal for every shape.
Test: power-law / piecewise companders on real coded residuals,
exact bitplane bits before/after, table charged. Gate: >= 0.1%
held-out. Deeper variant: compander co-trained with correction table.

### B7. Future-anchor hierarchical interpolation
Hypothesis: non-causal prediction (midpoint from both neighbours,
recursively) wins on smooth tonal material where causal LPC pays for
phase lag; anchors are exact samples already in the stream.
Test: included as `interp` family in the B1 probe. Gate: wins a
recognisable class of blocks. Deeper variant: interpolation inside
the cascade as an extra stage with exact admission.

### B8. Residual sign prediction from phase class
Hypothesis: magnitude is what contexts model well; sign is modelled
crudely. In tonal segments the sign of the next residual correlates
with local phase (zero-crossing position). Test: sign accuracy /
bits saved conditioning on quantized phase of dominant partial,
real residuals. Gate: >= 0.05 bits/residual on tonal slice.

### B9. Pool mastering-chain fingerprint conditioning
Hypothesis: tracks from one album/pool share a mastering chain
(EQ curve, limiter, dither); conditioning context tables on a
pool-estimated spectral-tilt / crest-factor fingerprint transfers
where artist/genre labels did not. Test: leave-one-track-out,
fingerprint from other pool tracks only, charged. Gate: beats the
generic table held-out. This is the deeper variant of the negative
genre-conditioning result, not a repeat of it.

### B10. Context-tree weighting over bitplane states
Hypothesis: weighting many context depths (CTW-style) beats fixed
context selection, as in PPM's success on text. Test: offline
bitplane probability with depth-weighted mixing on real residuals,
held-out. Gate: >= 0.15% at <= 4x probability-model cost.
Patent caution: check PAQ-family claims before any integration.

### B11. Per-track adapter, charged (small-AI fine-tune)
Hypothesis: a tiny int8 adapter (few hundred bytes) fine-tuned per
track or per pool on the track itself, charged to the file, beats
the generic correction table when the track is long enough to
amortize it. Test: adapter size vs gain curve on full tracks,
exact admission vs generic table. Gate: net positive at <= 1 KB.
Pool link: adapter trained on pool, deleted-track retrain semantics.

### B12. Section graph with edit script
Hypothesis: verse/chorus structure means whole sections repeat with
edits (added layer, different ending); encoding section B as an
edit script over section A plus exact residual beats per-frame
coding. Test: self-similarity section segmentation on pop/electronic,
edit-aligned residual bits. Gate: >= 0.3% on structured material.
Deeper variant: cross-track section graph inside a pool.

Implemented 2026-12-19 as the section template lane (kind 7
generalized across frames, must-understand bit 0, exact per-leaf
admission; docs/CODEC.md "Section template lane"). Probe:
-3.986% within-track long-lag vs weak baseline, cross-track ~0
(B15 closed). Exact crop receipt: Komiku 76 blocks 10-41
-9.159% complete-file bytes at effort 8 vs `--no-section-history`;
moderate-correlation and control crops exactly 0 (byte-identical,
unflagged). Full 13-track slice measurement outstanding (VM
OOM/restarts under swarm contention killed full-track encodes);
no full-track percentage claimed yet. Wave 5 (2026-12-19): exact
per-frame measurement instrument in-tree (`section-measure`,
candidate identity + segment memoization, test-asserted vs
`encode()` sizes), slice graph density primary 397/422 candidate
frames / 2484/3321 gated blocks vs control 165/277 / 539/2188,
seek semantics verified exact/fail-closed on the flagged crop;
checkpointed slice run still outstanding under contention. Superseded as queue item by PLAN item 7: 13+6 slice/e8 shape is historical, not pre-registered population/effort/gate; no queue position until pre-registered.

### B13. Quantization-history forensics
Hypothesis: much real material carries a hidden grid (lossy decode,
16-in-24 padding, sample-rate conversion, limiter ceiling);
detecting the grid and coding in grid coordinates removes
structured noise the predictor wastes bits on. Test: grid detection
on corpus slices known/suspected processed vs clean control,
residual bits in grid coordinates. Gate: >= 0.2% on processed slice,
zero regression on clean (exact admission).

### B14. Parametric reverb-tail / decay model
Hypothesis: ambient/classical tails are exponential decays with
slowly varying spectrum; a per-segment decay-rate + spectral-shape
model predicts the tail envelope, residual codes the detail.
Test: Rosevere/classical tails, envelope-model residual vs LPC.
Gate: >= 0.3% on ambient slice. AI link: classifier labels tail
segments; component link: tail is a separable component.

### B15. Same-source genealogy across a pool
Hypothesis: pooled songs often share literal sources (same sample
pack, same drum machine, same synth preset); a pool-level source
catalogue with fuzzy fingerprint matching finds reuse that
per-track analysis cannot see. Test: fingerprint collision rate
across corpus performers vs within, exact-residual saving where
collisions occur. Gate: any cross-performer collision class with
admitted saving; negative result still maps the pool's structure.

### B1 prototype result (2026-12-16)
Real data, 5 s crops, mid channel, 4096-blocks, optimal-Rice screening
(`tools/classify_oracle_probe.py`): pop oracle family choice -4.48%
vs best single family (fixed2 wins 21/53 blocks, lpc32 32/53);
Komiku -0.39% (pitch wins 7/53); Haydn -0.00% (lpc32 wins 52/53).
The naive causal rule classifier is far worse than best-single
everywhere (+4.2% to +59.9%; it over-triggers the pitch family).
Reading, developed not dismissed: (1) family diversity headroom is
real but slice-dependent, largest exactly on electronic/pop material;
(2) the shipped exact-size portfolio already harvests oracle-style
selection, so classification only pays if it frees search budget or
routes to families the portfolio does not contain (B2/B4/B7);
(3) hand rules are hopeless here - the classifier must be a small
trained model on causal features with the oracle labels as targets,
which is the named deeper variant and the next B1 step. Interp (B7)
won zero blocks in this form; its deeper variant is cascade-internal
interpolation, not standalone replacement.

### B2 prototype result (2026-12-17)
Real data, 5 s crops at 5 s offset, mid channel, 4096-blocks, optimal-Rice
screening (`tools/mdl_synth_probe.py`): free partials (<=12, quadratic
envelope), 1-3 harmonic oscillators (bitmap harmonics, linear envelope,
phase not locked -- conservative), hybrid, and the deeper variant
program+LPC-8/16/32 on the exact residual. Frequencies phase-refined,
snapped and charged (18 bits), coefficients quantized to 12 bits and
charged, bitmaps/counts/variant/admission flag charged; baseline LPC-32
coefficients unquantized (generous). Slices: Komiku 6 tracks/312 blocks,
electronic 7/364, pop 6/312.

- Program as replacement FAILS: forced free/harmonic/hybrid
  +22.6/+34.0/+37.2% (Komiku), +35.7/+56.2/+60.2% (electronic),
  +38.1/+54.7/+58.4% (pop) vs LPC-32; standalone wins 0/0/4 blocks
  (best 5.6%). The residual of a good parametric fit is small but
  smooth/correlated, and Rice coding wastes exactly that structure.
- Program as predictor input (deeper variant) PASSES the >=5% segment
  gate: mdl+lpc forced -0.33/-1.38/-4.99%, admitted (flag charged)
  -1.24/-2.40/-5.52% vs LPC-32; coverage 34/39/64% of blocks
  (29/33/58% of base bits); winning-segment saving mean 4.6/8.6/11.2%,
  median 3.7/5.3/6.0%, max 22/31/45%; blocks saving >=5%: 43/74/109,
  >=20%: 1/18/47. Every admitted win is mdl+lpc. LPC-64 context:
  +0.53/+0.40/+0.38% vs LPC-32 (order is not the missing ingredient).
- Slice reading: wins concentrate where the generator is sustained
  synth/ambient (Rosevere -22.3% admitted, Cohen -15.6%, Soft and
  Furious game_on -16.3%, Komiku weekly_fair -5.3%, we_need_a_plan
  -4.0%) and vanish on dense/percussive material (most Komiku and
  Loyalty Freak blocks ~0%). Screening caveat: Rice+LPC-32 is far
  weaker than the shipped cascade+bitplane coder, so these are
  upper-bound headroom numbers against a weak baseline, not codec
  claims; the transferable claim is the mechanism (parametric model
  removes tonal energy LPC order cannot, LPC then codes the smooth
  model error) and its segment class.
- Next step if pursued: exact trial as a cascade input lane at
  archival effort (model residual into NLMS/bitplane instead of
  Rice+LPC), integer decoder synthesis (oscillator recurrence, no
  float in decode path), shared stereo parameters; kill if the
  exact admitted saving on electronic/pop/Komiku slices is <0.3%.
- Block-size sensitivity (2048, Komiku/electronic, same crops):
  admitted -1.77/-3.02%, coverage 36/44% of blocks, win median
  4.3/5.4% -- shorter segments help (stationarity beats parameter
  amortization); a real lane should trial 1024-4096 segment lengths.

### B2 exact trial result (2026-12-17, implemented)

The exact cascade-input trial above was run at archival effort
(kind 6 lane, docs/CODEC.md "MDL synth program lane",
docs/FORMAT.md "Synth model"). Verdict: the screening headroom
was mostly a weak-baseline artefact -- against OLS-LPC-16
screening the same free-partial programs admit almost nowhere,
and electronic/Komiku/Cohen/Haydn 131072-sample crops at effort
8 are byte-identical with the lane on. But on genuinely
sustained synth/ambient material the lane wins exact size with
every parameter charged: Rosevere curiousity crop -0.472% at
effort 8 (120,717 -> 120,147 B; B=4096 sub-blocks, both stereo
streams -- first-stream-only was -0.242%, below gate). That
clears the >= 0.3% slice gate, so the lane is implemented
(effort >= 8, exact admission, integer CORDIC synthesis).
Program-as-replacement remains dead; harmonic-bitmap programs
and cross-block program persistence are the named follow-ups.

### B5 + B7 prototype result (2026-12-18)

Real licence-verified excerpts, 44.1 kHz/16-bit/stereo,
`tools/fractal_future_anchor_probe.py` (original clean-room
formulations; `--self-test` verifies hierarchical inverse exactness
and cross-scale search recovery on a planted synthetic motif --
machinery only, no synthetic numbers below). Main run: 12 tracks x
64 blocks of 4096 samples/channel after 4 s of history (768 blocks,
baseline 49,283,206 bits): electronic/pop/chiptune 5 tracks,
ambient/synth 3, tonal classical 2, rock/jazz control 2. Baseline
per block/channel is OLS-LPC-16 (quantized coefficients charged
12 bits each) + optimal Rice; every variant is exact-admission
scored, min(baseline, variant) + 1 flag bit/block, all side
information charged at fixed-length codes. This baseline (L/R, no
cascade, Rice) is far weaker than the shipped decorrelation +
OLS/NLMS/sign-sign cascade + bitplane coder, so percentages are
upper-bound screening numbers, not codec claims; a stronger-proxy
bound is reported below. Bitplane proxy (exact replication of the
shipped probability model, ideal bits, verified bit-identical
against `tools/train_correction_table.py` rows) was scored on the
first 6 blocks/track (72 blocks).

#### B5 fractal cross-scale prediction: pure form fails the gate

A block is predicted from an earlier segment resampled by scale
r in {1/2, 2/3, 3/4, 1, 4/3, 3/2, 2} (main run; --deep adds
1/4, 1/3, 3, 4), source inside the previous 4 s, shared
source/scale across channels, per-channel gain; source offset
18 bits + scale 4 bits + gain 10 bits/channel charged. Search is
FFT correlation of smoothed/decimated-x16/differenced mono over
every candidate source per scale (a coarse source grid misses
waveform matches, which decorrelate within a few samples -- the
first prototype's grid search was replaced for exactly this
reason), full-rate local refinement, exact-bit scoring of the top
candidates in both joint-regressor (OLS taps + g*template) and
cascade-input (OLS on x-g*template) forms. r=1 is a plain long-lag
template (B4 territory) and is reported separately; fracX excludes
r=1 and is the pure cross-scale claim.

- fracX admitted **-0.018%** overall (104/768 blocks): electronic
  -0.024%, ambient -0.035%, tonal 0.000%, control -0.002%. Best
  tracks Rosevere -0.15% and game_on -0.13%. The pre-registered
  gate (>= 0.2% oracle on any slice) **fails by an order of
  magnitude** on every slice. Winning blocks are small: median
  saving 0.068% of block bits, max 2.23%, only 5 blocks >= 1%.
- Admitted scale wins are near-1 tempo ratios, not octave/motif
  transposition: r=3/4 wins 55 blocks, 4/3 wins 23, 1/2 wins 13,
  2/3 and 3/2 win 7 each, 2 wins 1. Cross-scale musical repetition
  at waveform level essentially does not occur in this corpus;
  what little exists is tempo-warped repetition, i.e. an extension
  of the B4 warp search, not a fractal mechanism.
- Form matters: fracX joint -0.015%, cascade -0.002%, direct
  replacement 0 wins (forced +69% for the best candidate overall).
  For r=1 the ranking inverts: frac1 admitted -1.211% (265/768),
  cascade-input -1.174% vs joint -0.089% -- subtracting the
  template first lets OLS model the added layer, which joint taps
  on the mixture cannot. That -1.2% is B4 template value against a
  weak baseline (B4's exact e8 trial measured -0.202% on Komiku),
  not B5 evidence.
- Deeper variants (6 tracks x 32 blocks, --deep) do not rescue it:
  finer decimate-x8 search -0.075% joint vs -0.058% main search
  (search miss is not the explanation), 12 s history -0.063%,
  gain-ramp/offset/two-template/anti-aliased-or-cubic resampling
  all at or below plain joint. Residual-domain templates look
  better against the weak baseline (-0.291% admitted) but split by
  scale they are r=1 again (frac1 -0.269%, fracX -0.037%).
  Block size: fracX -0.017% at 2048, -0.044% at 8192.
- Stronger-proxy bound: on the deep subset, mid/side OLS-16 alone
  is -6.44% vs the L/R baseline and sparse long-lag OLS (taps to
  lag 1024, coefficient-free) on mid/side is -7.77%; against the
  per-block minimum of {mid/side, sparse L/R, sparse mid/side,
  OLS-32} -- still weaker than the shipped cascade -- fracX is
  **+0.001% (1 winning block)** and residual-domain -0.010%,
  while r=1 template retains -0.808%. Bitplane admission on the
  72-block subset (-2.46% for the best fractal form) is likewise
  dominated by early r=1 loop blocks and is not fracX evidence.

Verdict B5: **kill as a standalone lane; do not build a cross-scale
search index or format syntax.** Revisit only inside B4-style warp
search (adding a scale dimension to an existing template lane at
marginal encoder cost, expected screening value <= 0.02%) or in a
pooled/component context where a cross-scale relationship is known
a priori rather than searched for.

#### B7 future-anchor hierarchical interpolation: full form dead, depth-1/2 ambient niche only

Dyadic decomposition of block + right-boundary anchor (coded once
as the next block's anchor; charging it 32 bits/block for frame
independence changes nothing material), midpoints predicted from
anchors at +-spacing (linear / 4-point cubic / fitted taps),
details Rice-coded per level, depth-limited forms coding the
remaining decimated anchor sequence with OLS-LPC-16.

- Full hierarchical interpolation is dead: cubic admitted -0.002%
  (6/768 blocks, forced +9.34%), linear 0 wins (forced +23% on the
  deep subset), pooled-level Rice forced +37%. This closes the B1
  `interp` observation in its developed form, not just the naive
  odd/even version.
- Depth-limited cubic (the cascade-internal form) is the only live
  variant: depth-oracle admitted **-0.116%** overall (86/768),
  depth-1 alone -0.091% (79/768); admitted depth choice is 1 in
  48 blocks, 2 in 19, 3 in 15, deeper/full in 4. By slice:
  ambient/synth -0.486%, tonal -0.076%, electronic -0.039%,
  control +0.001%. By track: Rosevere -2.05%, game_on -0.35%,
  fur_elise -0.13%, everything else ~0. Winning blocks save a
  median 1.14% of block bits (max 8.53%).
- Bitplane proxy agrees in shape: hier admitted -0.090% on the
  72-block subset, ambient slice -0.300%, control +0.001%.
- Deeper variants (deep subset) are all negative or neutral:
  fitted taps, per-level shrinkage alpha, lifting update, causal
  detail correction, future-anchor spline regressors (anchors
  every 8/16/32, linear and cubic), and hierarchical transform of
  the OLS residual admit ~nowhere. L/(R-L) and mid/side stream
  gains are decorrelation, not interpolation: depth-oracle on
  mid/side is -0.223% against mid/side OLS-16 on the deep subset.
- Stronger-proxy bound: against the same per-block strong minimum
  as B5, depth-oracle is -0.015% overall on the deep subset, but
  Rosevere retains **-0.166%** (4 winning blocks of 32) -- the
  only B5/B7 mechanism besides r=1 template that survives the
  stronger baseline anywhere. Block size: depth-oracle -0.350% at
  2048 and -0.368% at 8192 on the deep subset (durations differ;
  -0.373% at 4096), so the effect is not a block-size artefact.

Verdict B7: full hierarchical interpolation and spline/residual
forms are **closed**. Depth-1/2 cubic interpolation on ambient/
sustained material is a real but narrow screening effect
(-0.49% ambient slice vs weak baseline, -0.17% on Rosevere vs
strong proxy), below the 0.3% slice gate once the baseline is
strengthened. It does not justify format work alone; if an exact
trial is ever bundled with other archival-lane work, trial
depth-1/2 cubic as an exact-admission cascade-internal lane on
Rosevere/ambient crops first and kill below 0.1% exact on that
slice. Decoder cost if trialled: anchors decoded first, ~4 ops
per interpolated sample, boundary-anchor dependency across blocks
or its charged equivalent.

Combined best-of (frac1 template + depth-oracle) screening is
-1.304% overall; that number is B4 template value plus the B7
ambient niche and must not be quoted as a B5/B7 gain.

### B14 + B8 prototype result (2026-12-18)

Real licence-verified excerpts, mid channel, 10 s crops at 2 s
offset, `tools/reverb_sign_probe.py` (original clean-room
formulations, all parameters charged, admission flag charged).
Slices: ambient 6 tracks (Rosevere, Cohen, Zabriskie x3, Dubruiel),
classical 7 (Haydn, Schubert, Mendelssohn, Beethoven, Borodin,
Goldberg 96 kHz, London Philharmonic choir 192 kHz), control 4
(Woodward, Komiku, Soft and Furious, Loyalty Freak). Screening
baseline is autocorrelation LPC-32 + optimal Rice, far weaker than
the shipped OLS/NLMS/sign-sign cascade + bitplane coder, so
percentages are upper-bound headroom, not codec claims.

#### B14 parametric reverb-tail / decay: exponential envelope dead,
gain-trend stationarization passes screening but is not tail-specific

Long blocks (16384 samples, scaled by sample rate; 156/200/104
blocks per slice, tail subset = log-RMS slope <= -3 dB/block:
41/55/19 blocks). Variants, all charged in full: decay-LPC
(de-decay transform y = x*exp(+a*n/N), LPC-32 in the flattened
domain, residual mapped back, total decay grid-searched per block
and charged 5 bits); exp-partials (K<=8 decaying modes
exp(-a_k*n/N)*(c*cos+s*sin), per-mode rate charged, + LPC-16 on the
exact model residual); quad-partials (same K with B2's quadratic
envelopes + LPC-16). Primary metric codes residuals with optimal
Rice per 1024-sample sub-block, the control for plain envelope/scale
adaptation (sub-block Rice alone is -1.51/-1.26/-1.88% vs global
Rice on ambient/classical/control, so a model that only beats
global Rice would be an artefact; none of the readings below rely
on that).

- Decay-LPC admitted vs sub-block-Rice LPC-32: **ambient -2.41%,
  classical -3.53%, control -1.26%**; tail subset -2.80/-3.85/
  -1.18%. The >= 0.3% ambient gate passes against this baseline,
  but the mechanism is not reverb-specific: gains are nearly as
  large off-tail and on the control slice, and the grid search
  picks crescendo (negative decay) as readily as decay (median
  chosen decay on tail blocks +3.5 dB/block ambient/classical,
  0.0 control). It is generic amplitude-trend stationarization of
  a long estimation window.
- Segmentation does not reproduce it: LPC-32 refit every 4096
  samples (coefficients charged per sub-block) admits only
  -0.41/-0.26/-0.92% and is forced-worse than the long-block
  baseline on most blocks (median block ratio 1.11 Rosevere, 1.06
  Haydn) -- shortening the estimation window destroys tonal pole
  placement. The decay transform's value is keeping long-window
  estimation while removing the amplitude trend, which is exactly
  the combination the shipped NLMS cascade approximates by
  continuous adaptation; how much survives against the cascade is
  unmeasured and is the only question that matters.
- Exp-partials admitted -1.65/-1.74/-0.60% (tail -1.89/-2.62/
  -1.26%), but quad-partials admit -5.97/-4.72/-2.14% (tail
  -6.85/-5.77/-2.24%) at the same K with coefficients charged:
  forced exp-vs-quad is **+6.15/+3.13/+2.16% overall and
  +8.49/+3.36/+1.06% on tail blocks**. The exponential-envelope
  hypothesis fails decisively even on tails -- real tails beat,
  arrive late and decay non-monotonically, and the quadratic
  envelope's extra freedom (already shipped as kind 6) is worth
  far more than the exponential's parameter saving. Per-mode
  decay rates are dead; do not build an exp-envelope lane.
- Per-track decay-LPC: Rosevere -4.94%, Zabriskie another_version
  -5.39%, Cohen -3.85%, Schubert -4.19%, Goldberg -4.78%, Haydn
  -4.04%, choir -3.04%, vs Loyalty Freak -0.55%, Woodward -1.03%.
  Quad-partials reach -14.11% Rosevere, -12.78% another_version,
  -11.80% Cohen against this weak baseline (long-block partials;
  kind 6 already harvests the 4096-sub-block form exactly, -0.472%
  on Rosevere at effort 8).
- Next step if pursued: exact trial of a per-segment exponential
  gain-trend parameter (one charged parameter scaling the cascade
  prediction) at archival effort on ambient/classical crops; kill
  if exact admitted saving is < 0.3% on either slice. The
  screening number must not be quoted as expected codec gain.

#### B14 exact trial result (2026-12-19, implemented)

The exact trial above was run against the full shipped stack
(decorrelation + OLS/NLMS/sign-sign cascade + bitplane coder),
262144-sample crops at 2 s offset, effort 6, exact
complete-file bytes with the lane on vs the a24e72e stack
without it (re-measured after B12/effort-10 landed; every
file byte-identical to the pre-B12 measurement;
docs/CODEC.md "Gain-trend coefficient refits" has the table). The form that shipped is not a charged gain-trend
parameter: the de-decay transform is algebraically
exponentially time-weighted OLS plus a per-lag taper, so
variants are ordinary quantized coefficients in the existing
leaf header -- no format change, no side information, no decode
cost, exact admission off the incumbent leaf.

Verdict: **integrate**. All nine crops win (pop -0.064%,
Komiku -0.599%, Haydn -0.020%; ambient slice -0.225% with
Rosevere -1.563%, Cohen -0.115%, Zabriskie x3 -0.164/-0.097/
-0.029%, Dubruiel -0.022%; total -0.218%). The ambient
aggregate is below the screening's 0.3% kill gate as literally
stated, but that gate was written for a charged-parameter lane
with decoder cost; at zero format/decode cost and 9/9 robust
wins the lane clears the bar the gate was protecting. The
-2.41% screening number must not be quoted as codec gain: the
cascade already harvests most of it. Two findings beyond the
screening: the exact gain kept growing as the trend grid
widened past the screening's +-12 dB edge (Rosevere -0.64% at
+-36 dB, -1.28% at +-60, -1.56% at +-120), and at the extremes
the mechanism is subset-fit coefficient selection (pricing one
end of a long leaf while keeping cascade continuity), not
trend stationarization. A local-energy-weighted refit never
screened into the exact trials and was dropped. Revisit:
middle-window subset fits, wider grids, better screening/more
exact trials, cascade re-optimization after a lane win,
full-excerpt and held-out re-runs at archival effort.

#### B8 sign prediction from phase class: gate fails, prev-sign dominates

LPC-32 residuals in scaled 4096-blocks; sign of each nonzero
residual coded prequentially (KT adaptive per context cell, reset
per track; adaptation cost paid exactly) under causal contexts
only. Dominant-partial phase estimated causally (trailing FFT peak
+ Goertzel, refreshed every scaled 256 samples). Nonzero residuals:
2.54M ambient, 4.96M classical (2.18M at <= 48 kHz), 1.71M
control. Baseline is magnitude-bucket only, the shipped arithmetic
coder's sign model (1.0000 bits/nonzero everywhere -- sign is
unbiased given magnitude bucket). Gains in bits/nonzero residual:

- Phase class: phase8_bucket +0.0131/+0.0074/+0.0103 pooled
  (ambient/classical/control), phase16_bucket +0.0137/+0.0076/
  +0.0110; tonal top-quartile blocks +0.0274/+0.0141/+0.0256
  (phase16_bucket +0.0295/+0.0146/+0.0294). Every slice is below
  the >= 0.05 bits/residual gate even per nonzero residual (per
  residual overall roughly half: tonal ~+0.027/+0.014/+0.025).
  **Gate fails.** Rosevere alone reaches +0.079 tonal
  (phase16_bucket) -- the pooled result is not one track.
- Controls behave: shuffled phase gains -0.0000..-0.0006 (sanity),
  oracle in-sample phase8 equals KT phase8 to ~0.0001 (adaptation
  is not the limiter), prediction-sign +0.001..+0.003, signal-slope
  sign +0.023/+0.030/+0.019 pooled -- slope beats phase.
- Previous residual sign dominates everything: prevsign_bucket
  +0.235/+0.319/+0.141 pooled, +0.318/+0.352/+0.176 tonal.
  Phase incremental beyond prev-sign (prev+phase8+bucket minus
  prev+bucket) is only +0.0033/+0.0015/+0.0037 pooled and
  +0.0056/+0.0025/+0.0116 tonal. Phase was mostly a proxy for
  residual sign-run structure. For |r| = 1, phase gains <= 0.001
  and prev-sign <= 0.018: small-residual sign is near-unpredictable.
- Caveat that bounds all of this: LPC-32 residuals are smooth, so
  sign runs are long; the shipped NLMS cascade whitens the residual
  and the bitplane coder's ICM bit-history contexts already see
  recent sign bits in-context. The transferable question is
  prev-sign (not phase) on shipped residual dumps: measure
  prevsign_bucket gain on effort-5/6 dumps; only if it survives
  above ~0.02 bits/nonzero there is a sign-context change worth an
  exact trial. Phase-class sign contexts are dead as a standalone
  mechanism.

## Brainstorm round 2 (2026-12-19): 15 new ideas beyond B1-B15

Owner direction stands: frequent brainstorming, develop in full, do
not quickly reject, real data only, compression only at this phase.
Round 2 deliberately avoids re-treading B1-B15 and the shipped lanes
(OLS/NLMS/sign-sign cascade, cross-FIR, pitch, kind-6 synth, kind-7
template, bitplane+SSE+correction table, DDS, long frames). Each idea
states hypothesis, a concrete real-data test, a keep/kill gate, decode
cost, and its classification/component/pool/AI link. A negative first
test moves an idea to its named deeper variant, not to the bin. All
formulations are original clean-room proposals for FlitzSound; none
copies competitor code. C1 and C2 were prototyped in this round
(results after the list); the other thirteen are ranked roughly by
expected value per unit of prototype effort.

### C1. Coefficient-trajectory LPC (prototyped below)
Hypothesis: within a long block the true predictor drifts (vibrato,
filter sweeps, moving performers); a constant coefficient set pays
for the average pole placement, while linearly interpolating between
two endpoint sets fitted on each half tracks the drift at the cost of
one extra charged coefficient set. Distinct from B14 (amplitude-trend
stationarization) and from NLMS adaptation (which chases the drift
causally and noisily; the trajectory is encoder-fitted, lookahead,
and smooth). Test: OLS-16 endpoints per 4096-block, interpolated
prediction, exact Rice bits, both sets charged 12 bits/coefficient,
admission flag charged (`tools/brainstorm2_probe.py`). Gate: >= 0.3%
admitted on any slice vs constant OLS-16 before an exact cascade
trial; kill below 0.1% everywhere. Deeper variants if marginal:
delta-charged second endpoint (charge only the difference from the
first set), trajectory inside the cascade as the OLS stage's
replacement, quadratic (3-point) trajectory, shared stereo trajectory
with per-channel endpoints. Decode cost: one lerp per coefficient
per sample (16 FMA/sample in integer form), or lerp once per
sub-block of 16 samples with negligible loss to test.

### C2. Explicit scale-envelope side channel (prototyped below)
Hypothesis: every adaptive probability model pays an adaptation-lag
tax after level changes (onsets, drops, entries); transmitting a
compact lookahead scale envelope (optimal Rice k / log-scale per
64-256 samples, charged) lets the coder start each sub-block at the
right scale instead of discovering it. Distinct from adaptation
persistence (carrying state across frames) and B14 (signal-domain
gain trend): this is probability-domain side information, exact-
admitted per block. Test: OLS-16 residuals, causal previous-sub-block
k vs transmitted optimal k (4 bits/sub-block), admission charged.
Gate: >= 0.15% admitted at some sub-block size vs the causal coder
before testing against the shipped bitplane model (which adapts
per-bit, so the screening number is an upper bound). Deeper variant:
envelope predicted from the previous block / beat phase and only the
correction transmitted; envelope shared across stereo streams.
Decode cost: table lookup per sub-block, negligible.

### C3. Residual distribution-shape prior per segment
Hypothesis: residual shape (generalized-Gaussian exponent beta)
varies by material -- near-Laplacian on percussive, heavier-tailed
on tonal, near-Gaussian on dense mixes -- and the bitplane coder's
implicit shape is fixed; a charged per-segment beta (3-4 bits)
driving the initial probability tables / SSE bucket centres prices
each segment's shape correctly from sample zero. Test: fit beta per
4096-block on real OLS/cascade residuals, ideal bits under fitted
GG vs fitted Laplace, beta charged; then exact trial as prior-only
change. Gate: >= 0.1% ideal-bits headroom held-out. AI link: beta is
a classifier feature / class label. Decode cost: table select.

### C4. Outlier/impulse separation (two-component residual coding)
Hypothesis: a small fraction of residuals (transient onsets the
predictor misses) carries a large fraction of bits under any
single-scale model; separating them into a sparse position+value
list and coding the dense remainder at its own smaller scale beats
one-component coding even when the coder is adaptive, because the
adaptation itself is polluted by outliers. Test: OLS/cascade
residuals, threshold sweep, positions coded by gap Rice, values by
Rice, remainder Rice/bitplane-proxy, threshold charged, admission
flag. Gate: >= 0.2% on transient-rich slices. Deeper variant:
outliers predicted by an onset detector (classification link) so
positions cost less; component link: the outlier list is a
transient component. Decode cost: scatter-add of sparse list.

### C5. Joint stereo residual pair coding
Hypothesis: after decorrelation the two streams' residuals still
share same-sample structure (common transients, common noise floor);
coding the side residual conditioned on the mid residual of the
same sample (sign, magnitude bucket, zero/nonzero) captures mutual
information per-stream contexts cannot. Distinct from cross-channel
FIR prediction (waveform domain, causal lags) -- this is entropy-
domain, same-sample. Test: prequential KT bits for side-residual
sign/bucket with vs without mid-residual context on real dumps.
Gate: >= 0.02 bits/sample incremental. Deeper variant: full 2D
symbol for the small-magnitude region where most pairs live.
Decode cost: one extra context index.

### C6. Fractional-sample interchannel delay
Hypothesis: microphone spacing and stereo wideners create sub-sample
interchannel delays; integer delay search was negative (best delay
0, CODEC.md) and cross-FIR covers integer lags, but a charged
fractional delay (1/4-sample grid, integer allpass interpolation)
aligns phase before decorrelation where FIR taps must spend several
coefficients approximating the same shift. Test: per-frame delay in
{-2,-1.75,...,2} samples on classical/choral/live slices, exact
admission vs generalized decorrelation + cross-FIR proxy. Gate:
>= 0.2% on any slice. Deeper variant: per-band fractional delay
(two bands). Decode cost: short allpass/FIR interpolation per frame.

### C7. Onset-aligned segment boundaries
Hypothesis: fixed-grid segment boundaries waste bits twice -- a
segment straddling an onset fits neither side, and the following
segment re-adapts; placing boundaries at detected onsets (positions
charged, ~11 bits each) makes each segment stationary. Distinct
from segment splitting search (which splits on a fixed lattice) and
B4 (beat-grid templates). Test: oracle boundary placement by DP over
onset candidates with exact segment costs (Rice proxy) vs fixed
4096 grid, boundary positions charged. Gate: >= 0.3% on
transient-rich slices. AI link: onset detector is a tiny trained
model; encoder-only, so it may be large. Decode cost: none (lengths
in stream).

### C8. DP-optimal segmentation with state-carryover pricing
Hypothesis: greedy/local segment-split decisions ignore that a
boundary also resets adaptation state and context tables; a global
dynamic program over boundary positions with segment cost = exact
coded bits + measured state-reset penalty finds partitions greedy
search misses, especially mixing very long tonal segments with short
transient ones in one frame. Test: DP over 512-sample lattice,
segment costs from the screening coder, vs fixed and greedy-split
baselines, boundaries charged. Gate: >= 0.2% over greedy. Deeper
variant: DP jointly over (boundary, predictor family) -- the
search-budget form of B1. Decode cost: none.

### C9. Reversible integer lapped-transform lane
Hypothesis: sustained tonal material is sparse in a lapped
frequency basis in a way time-domain prediction only approximates;
an integer lifting lapped transform (original formulation, patent
review required before any adoption -- integer MDCT is flagged
patent-sensitive in CODEC.md) with per-band Rice/bitplane coding
could win the ambient/classical slices where kind-6 already shows
parametric structure pays. Test: offline float prototype first for
headroom (per-band optimal Rice, band scales charged) vs OLS-16 on
ambient/classical; only if headroom >= 1% design the integer
lifting version. Gate: >= 0.3% exact-admitted on a slice.
Classification link: classifier routes tonal segments here.
Decode cost: one inverse transform per block, moderate.

### C10. Cross-band prediction (high band from low band)
Hypothesis: in much real material the high band is generated from
the low band (harmonic series, distortion, excitation); predicting
a highpassed stream from nonlinear functions of the lowpassed
stream (squared, rectified, delayed copies) captures structure a
linear full-band predictor cannot express at any order. Test:
two-band split by simple integer filters, OLS on [high-band history
+ low-band nonlinear features] vs full-band OLS-16, equal total
coefficients charged. Gate: >= 0.2% on electronic/rock slices.
AI link: feature set learned per class. Decode cost: extra feature
computation per sample, small.

### C11. Decoder-derivable residual reordering
Hypothesis: adaptive coders learn fastest when large, informative
residuals come first; reordering a block's residuals by predicted
scale (from frozen causal features the decoder also has: previous
block statistics, predictor state at block start) front-loads
adaptation and groups similar magnitudes, at zero side bits if the
permutation is decoder-derivable. Test: prequential KT/Rice bits in
natural vs scale-sorted order on real residuals, permutation derived
only from pre-block information. Gate: >= 0.1% prequential saving.
Risk to check: predictor state for later samples must not depend on
reordered decoding (residuals only, waveform reconstructed after).
Decode cost: permutation scatter per block.

### C12. Pool shared predictor-coefficient codebook
Hypothesis: LPC coefficient vectors cluster (instruments, rooms,
production chains recur across a pool); a pool-level VQ codebook of
coefficient vectors (index charged per segment, codebook charged
once to the pool, delete = rebuild) prices coefficients at ~8-10
bits instead of 16x12, and the saved bits compound over every
segment of every track. Distinct from B3 (spectral atoms) and B9
(fingerprint conditioning): this shares the predictor itself.
Test: k-means over OLS-16 vectors from train performers, held-out
residual bits with nearest-codebook coefficients + charged index vs
own coefficients charged in full; then in-pool accounting. Gate:
net positive held-out at codebook <= 64 KB. Deeper variant:
codebook entry + charged sparse correction. Decode cost: lookup.

### C13. Metrical-position probability contexts
Hypothesis: residual statistics are periodic at bar level (downbeat
transients, offbeat hats); conditioning probability contexts on
metrical phase (position within the bar, from an encoder beat
tracker, phase transmitted once per frame and charged) gives the
coder a periodic prior adaptation cannot represent. Distinct from
B4 (waveform template) and B8 (phase of a partial): this is
musical-time phase in the entropy coder. Test: prequential bits
with/without bar-phase context (8 phases) on electronic/pop
residuals, tracker phase from onset periodicity. Gate: >= 0.02
bits/sample on the electronic slice. AI link: beat tracker model.
Decode cost: phase counter.

### C14. Guide-track hierarchy (coarse guide + conditional detail)
Hypothesis: a decimated, quantized guide track (e.g. every 4th
sample at reduced precision, coded with the full cascade) plus a
detail stream predicted from the interpolated guide and its local
features beats flat prediction on smooth material, because the
guide is coded with long-context tools and the detail is small and
stationary. Distinct from B7 (anchor interpolation of exact
samples): the guide is lossy and itself entropy-coded, trading
guide bits against detail bits at an encoder-chosen operating
point. Test: guide rate sweep (decimation 2/4/8 x quantization),
total exact Rice bits vs OLS-16 on ambient/classical. Gate:
>= 0.3% on a slice. Deeper variant: guide = kind-6 program output
(program as guide, detail conditional on it). Decode cost:
interpolation + detail prediction.

### C15. Censoring-aware prediction for limited/clipped material
Hypothesis: loud mastered material is censored at a limiter ceiling:
samples at the ceiling carry the information "true value >= ceiling",
and a predictor that knows the ceiling (detected per track/segment,
charged) predicts the censored process better than one treating
plateaus as ordinary samples -- residuals near the ceiling are
one-sided and cheaper than symmetric models price them. Distinct
from B13 (grid forensics): this is a distributional constraint, not
a quantization grid. Test: detect ceiling plateaus on loud slices,
one-sided residual coding (sign known when prediction exceeds
ceiling) vs symmetric, ceiling charged. Gate: >= 0.2% on loud
slices, zero regression elsewhere by admission. Decode cost:
comparison per sample.

### C1 + C2 prototype result (2026-12-19)

Real licence-verified excerpts, mid channel, 10 s crops at 2 s
offset, 4096-blocks, `tools/brainstorm2_probe.py` (original
clean-room formulations; `--self-test` verifies Rice exactness and
planted-drift/scale-jump recovery -- machinery only, no synthetic
numbers below). 12 tracks / 1304 blocks, baseline 49,929,672 bits:
classical 3, ambient 3, electronic 3, control 3. Baseline per block
is constant OLS-16 (coefficients charged 12 bits each) + optimal
Rice. This baseline (mid only, no cascade, Rice) is far weaker than
the shipped decorrelation + OLS/NLMS/sign-sign cascade + bitplane
coder, so percentages are upper-bound screening numbers, not codec
claims. Both variants are exact-admission scored, min(baseline,
variant) + 1 flag bit/block, all side information charged.

#### C1 coefficient-trajectory LPC: below gate, Rosevere niche

Endpoint sets fitted on each half, coefficients linearly
interpolated across the block, both sets charged in full
(2x16x12 bits/block):

- Admitted **-0.121%** overall (243/1304 blocks win): classical
  -0.014%, ambient -0.149%, electronic -0.166%, control -0.202%.
  No slice reaches the pre-registered >= 0.3% gate; forced
  trajectory is +0.264% overall, so this is an admission niche,
  not a general predictor improvement.
- Per track: Rosevere -0.565% (21/107 wins -- the same sustained-
  synth niche kind-6 harvests), Monplaisir live -0.348%, Loyalty
  Freak maxi_metal -0.207%, Arirang -0.189%, Komiku opening
  -0.176% (47/107 wins, forced -0.065% -- the broadest win
  pattern), Beethoven +0.002% (0 wins).
- The extra endpoint set costs 192 bits/block; on winning blocks
  that is 46.7k of the 60.4k admitted saved bits, so the named
  deeper variant (delta-charging the second endpoint at half rate)
  would only reach about -0.17% overall against this weak
  baseline. Against the shipped cascade, whose NLMS stages already
  track coefficient drift causally, transfer would be smaller
  still.

Verdict C1: **do not build as a standalone lane.** Revisit only
bundled with other archival OLS-stage work, as a delta-charged
exact-admission variant trialled first on Rosevere/Komiku crops;
kill below 0.1% exact there. The mechanism is real (drift exists
and interpolation tracks it) but the shipped adaptation already
owns most of it.

#### C2 explicit scale-envelope side channel: screening pass, transfer unproven

OLS-16 residuals Rice-coded per sub-block; causal variant uses the
previous sub-block's optimal k (zero side bits), side-channel
variant transmits optimal k per sub-block (4 bits each):

- Admitted vs causal: **-0.101% @64, -0.121% @128, -0.179% @256**
  overall. The >= 0.15% screening gate passes at 256. By slice
  @256: ambient -0.355%, electronic -0.259%, control -0.187%,
  classical -0.011%. Rosevere alone is -1.305% @256 (its level
  envelope moves constantly); Woodward is the @64 outlier
  (-0.669%), consistent with transient-driven scale jumps.
- Honest bound: the causal coder already beats a single global k
  by -0.246% @256, and the side channel beats global by only
  about -0.42% total. Scale adaptation at 256-sample granularity
  is worth ~0.4% against this baseline, and the shipped bitplane
  coder adapts per-bit with contexts and SSE, so it already
  harvests an unknown -- probably large -- share of both the
  causal and the side-channel gains. The screening pass therefore
  does **not** predict a codec gain; it bounds the adaptation-lag
  tax of a Rice coder, not of the shipped model.

Verdict C2: **passes screening, no format work justified yet.**
The transferable next step is measuring warm-start scale seeding
on shipped effort-5/6 residual dumps with the bitplane probability
proxy (seeded vs cold contexts at block starts, envelope charged);
only if that survives above ~0.05% is an exact trial worth
bundling. Classical material shows no lag tax at any granularity
(-0.011% best), so any trial should target ambient/electronic/
transient slices.

Combined reading: round 2's two prototypes both found real but
small screening effects concentrated in the ambient/electronic
niches, and both fight adaptation the shipped cascade already
performs. That pushes round-2 priority toward the ideas orthogonal
to adaptation -- C5 (same-sample stereo mutual information), C7/C8
(boundary placement / DP segmentation), C4 (outlier separation)
and C12 (pool coefficient codebook) -- which should be prototyped
before either C1 or C2 is revisited.

### C5/C7/C8/C4/C12 prototype results (2026-12-19, wave-5 C)

Frozen performer split extra3+extra4: 45 train / 33 held-out tracks
(6 held-out performers). C4/C5: effort-5 residual dumps, 3 s crops,
814 leaves, baseline = shipped entropy portfolio replicated exactly
(Rice/partitioned/arith/bitplane plain+enhanced+cross, headers
charged) 112,220,205 bits; variants exact-admission per leaf, all
side info charged (`tools/brainstorm2_c45_probe.cpp`, self-test OK).
C7/C8/C12: mid channel 10 s @2 s, OLS-16/Rice screening coder
(weaker than shipped cascade+bitplane; percentages are headroom vs
dyadic-greedy segmentation of same coder, 188,928,389 bits, not
codec claims) (`tools/brainstorm2_c7812_probe.py`, self-test OK;
`tools/brainstorm2_c7812_fast.cpp` exact-DP/C12 fast path, exact-DP
totals bit-identical to the python probe on validated tracks).

#### C4 outlier separation: PASS, masked form -0.76% exact

Masked remainder (outlier positions known-zero from bitmap/gaps,
their bitplane bits not coded and not updating contexts; excess
values Rice/arith; threshold+syntax charged): admitted -0.7599%
total (760/814 leaves), forced -0.7584%; transient -0.6154%,
other -0.8714%; every performer negative (Andy -0.308% ..
Czech -0.936%, Kimiko -0.933%). Best-of-forms -0.7605%. Zeroed
(+0.237% forced, 0 wins) and clipped (+0.461%, 0 wins) are dead:
the win is specifically not coding/updating on outlier positions,
not the smaller remainder scale. Two thresholds -0.7478% (worse
than one). Gate >=0.2% transient: cleared 3x. Caveats: threshold
syntax charged 12 bits (24-bit thresholds may need ~17; +10
bits/leaf adjustment still -0.753%); admission flag 1 bit/leaf not
charged (negligible); e5 dumps only, archival e8 interaction
unmeasured; C4+C5 combined unmeasured. Next: exact trial as new
entropy method in codec at e5/e8, then FORMAT/pydecoder if it
holds.

#### C5 joint stereo pair coding: PASS per-leaf regression

Per-leaf conditional-mean regression side' = side -
round(a*mid/128), a searched per leaf, 8 bits charged, coded
enhanced+cross: -0.4746% on stream-1 bits = -0.2351% of total
baseline (242/400 leaves); transient stream-1 -0.9902% (Komiku
-2.0216%, Jesse -0.9359%), other -0.0880%. Train-fitted global
alpha -0.0113% stream-1, piecewise-by-|mid| -0.0339%: the
coefficient is per-leaf material, not global. Direction swap
-0.0133% total. KT audit contexts (mid mag/sign/exact added to
prev-mag) all lose (-0.06..-0.21 bps): fragmented KT is not the
mechanism; shipped cross context itself is worth -0.2839%
stream-1 vs enhanced-only. Gate >=0.02 bps: per-leaf saves
0.0476 bps/stream-1 residual. Next: bundle with C4 exact trial
(interaction unknown), check alpha grid refinement (step 2
screen, top-2 exact) headroom.

#### C7 onset-aligned boundaries: FAIL, exact costs confirm

Onset DP (detector candidates, 15-bit boundaries, proxy search,
exact rescore) +0.3941% vs dyadic greedy overall, +0.3999%
transient, every performer positive; admission/track only
-0.0066% (4/33 wins). Grid-phase-to-onset +0.8747%. Exact-cost
onset DP on the 2 s subset (6 tracks) is still +0.0275% vs
dyadic, while exact lattice DP there is -0.4218%: proxy regret
is not the gap. Gate >=0.3% transient: sign wrong. Dyadic
greedy already places splits where exact cost says; onset
candidates + boundary charge cannot beat it under this coder.
Do not build; revisit only as candidate generation inside C8's
DP if archival exact DP needs cheaper candidate sets.

#### C8 DP segmentation: PASS exact, proxy was the bottleneck

Proxy DP (512 lattice, 4-bit lengths, train-calibrated proxy,
exact rescore): forced -0.0166% overall, admission/track
-0.1855% (22/33); transient -0.3604%, other +0.2672% (Kimiko
+0.435%). Exact-cost DP over the same lattice, full 33 tracks:
forced -0.3134%, 33/33 wins, transient -0.4493%, other
-0.2013%, 16-bit -0.4487%; every performer negative (Komiku
-0.6888% .. Czech -0.0988%). Inherit-previous-coefficients is a
separate mechanism: dyadic+inherit -0.1137% (33/33),
exact-DP+inherit -0.3495%, i.e. -0.2360% admission over
dyadic+inherit. 2 s subset proxy regret: proxy -0.2564% vs
exact -0.4218%; joint (boundary, order) proxy DP -0.3545%
there, still behind exact fixed-order. Gate >=0.2% over
greedy: cleared by exact DP overall and on both slices.
Caveats: screening coder (shipped cascade segment costs will
differ, likely smaller headroom); exact DP evaluates ~7.8k
segment costs per 10 s track, archival-effort only. Next:
exact-cost DP trial in the shipped segmenter at e8+ with
cost-bounded candidate lengths, plus inherit-coefficients
admission (cheap, all-win screening) at lower efforts.

#### C12 pool coefficient codebook: PASS same-performer pool, FAIL global

4096-blocks, own coefficients charged 192 bits: 190,550,795
bits held-out (python reference 190,550,950). Global codebook
from train performers: entry forced +6.94% (k64) to +7.32%
(k1024), sparse2/4 correction +32..40% forced -- coefficient
vectors do not cluster across performers and wrong entries are
catastrophic; admission vs own caps the damage at best
-0.0090% (k1024 weighted entry) before codebook charge,
+0.0251% at pool-100 accounting, -0.0056% at pool-1000.
Entry+delta-Rice +0.034..0.046% forced; delta-from-previous
+0.0156%, Rice-coded own coefficients +0.0813%: flat 192 bits
is already near-optimal globally. 16384-blocks same picture
(k256 entry adm -0.0076%, +0.0010% pool-100). But
leave-one-track-out same-performer pool codebooks: k64 entry
admission -0.2825%, -0.2438% with codebook charged per pool
track (1.5 KB codebook per performer pool); k256 -0.3125% /
-0.1755% charged on the 30 tracks with >=256 pool vectors
(Andy excluded, pool too small). Gate net positive held-out at
codebook <=64 KB: cleared only in the same-performer pool
form. Next (superseded: pool closed negative to N=141, docs/POOL.md; carrier or same-album/full-track revisit only (excerpt same-album already charged-negative; full-track same-album unmeasured)): per-performer/album codebook inside the pool
container (delete = rebuild), entry+delta/sparse in LOTO form,
and interaction with shipped coefficient syntax (screening
coder charges flat 192 bits; shipped syntax may already price
coefficients below that, shrinking the headroom).

#### C4/C5/C8 integration follow-up (2026-12-20)

C4, C5 and C8 are integrated as exact-admission lanes
(docs/CODEC.md "Bundled C4/C5 entropy + C8 DP segmentation"):
bundled C4/C5 as the bitplane method-3 maximum-plane-63
escape at effort >= 5 (mode 3 itself is the probability
bundle / mlp48 union)
(C4, C5 and combined exact trials on the incumbent leaf),
C8 as frame mode 6 at effort >= 8 (screening-coder DP over
an 8192 lattice, exact-encoded chosen intervals, exact
boundary refinement, whole-frame exact admission; full
exact-cost interval pricing was measured and abandoned as
too slow). Measured transfer on 3 s crops is far below the prototype
percentages: e5 total -0.029% vs the ef797bc base and
-0.021% vs the mode-3 base (3354b94) over
Komiku/Rosevere/Haydn, e8 Komiku -0.005%,
and the DP frame was not admitted on the e8 crop. The
lanes cannot regress (strict exact admission, previously
refused codes), but the held-out prototype gains are mostly
already harvested by the shipped stack; a held-out corpus
re-measure is still owed before any corpus claim.

## Brainstorm round 3 (2026-12-20): 15 new ideas beyond B1-B15/C1-C15

Owner direction stands: frequent brainstorming, develop in full, do
not quickly reject, real data only, compression only at this phase.
Round 3 avoids B1-B15, C1-C15 and the shipped lanes (OLS/NLMS/
sign-sign cascade, causal cross-FIR lags 0..7, pitch, kind-6 synth,
kind-7 template/section, bitplane+SSE+correction+Mode-3 union,
C4/C5/C8 lanes, DDS, long frames, entropy-aware coefficient
descent). Each idea states hypothesis, a concrete real-data test, a
keep/kill gate, decode cost, and its classification/component/pool/
AI link. A negative first test moves an idea to its named deeper
variant, not to the bin. All formulations are original clean-room
proposals for FlitzSound; none copies competitor code. D1 and D2
were prototyped in this round (results after the list); the rest are
ranked roughly by expected value per unit of prototype effort.

### D1. Non-causal cross-channel FIR (prototyped below)
Hypothesis: stream 0 is decoded before stream 1 within a frame
(the cross entropy context already retains stream-0 residuals by
sample index), so the stream-1 predictor may read stream-0 samples
from the future -- taps at negative lags that no causal cross-FIR
(kind 5, lags 0..7) can express. Stereo widening, reverb and
microphone geometry make the side signal a two-sided function of
the mid. Test: own OLS-16 + cross lags {0..7 base, -4..+3 equal-
cost shift, -8..+7 wide, 0..15 equal-tap causal control}, exact
Rice, coefficients charged, admission per block
(`tools/brainstorm3_probe.py`). Gate: wide admitted beats the
equal-tap causal control admitted on held-out performers, else the
gain is just "more taps". Deeper variants: future taps inside the
cascade stages, per-leaf lag-window offset search, future taps of
stream 0's residuals, both-direction coding order choice per frame
(charge 1 bit). Decode cost: same MACs as causal cross-FIR; one
frame of stream-1 latency; taps crossing the frame end must be
clipped/refused by syntax. No pool/AI link; pure predictor geometry.

### D2. Amplitude-regime gated dual predictor (prototyped below)
Hypothesis: limiters, saturation and bus compression make dynamics
level-dependent; a single linear predictor averages the quiet and
loud regimes, while two coefficient sets gated by a causal,
decoder-derivable level statistic (RMS of previous 64 samples vs a
transmitted threshold) price each regime separately. Distinct from
B1 (segment class), C1 (time trajectory) and NLMS (causal chasing):
the gate is instantaneous level, the sets are encoder-fitted.
Test: dual OLS-16 split at the block median gate statistic, both
sets + threshold charged, exact admission vs single OLS-16. Gate:
>= 0.15% admitted held-out before a cascade trial; kill below
0.05% everywhere. Deeper variants: base set + delta-charged second
set, gate on crest factor / saturation indicator instead of RMS,
4 regimes, regime-specific cascade rates. Decode cost: gate RMS
update + set select per sample. Classification link: regime is a
free per-sample class label.

### D3. Quadratic Volterra predictor terms
Hypothesis: distortion, tape saturation and exciter processing are
memoryless-plus-memory nonlinearities; adding a few quadratic
features (sign-preserving squares and pairwise products of the
last ~4 samples, scaled to coefficient range) to the OLS stage
expresses what no linear order can. Distinct from C10 (cross-band
nonlinear features) -- this is full-band, same-stream. Test:
OLS-16 + 6-10 quadratic features, coefficients charged, exact
Rice admission on rock/electronic/loud slices. Gate: >= 0.2%
admitted on any slice. Deeper variant: cubic terms, features
learned per class (AI link), Volterra stage inside cascade.
Decode cost: ~10 multiplies/sample extra.

### D4. Parity two-pass residual entropy coding
Hypothesis: residuals are coded causally, so context sees only the
past; coding even-position residuals first, then odd positions
conditioned on BOTH neighbouring evens, gives every second residual
a future context at zero side bits (order is fixed syntax).
Distinct from C11 (reordering by predicted scale) and B7 (waveform
interpolation): this is entropy-domain, parity-structured. Test:
prequential context bits on real cascade residuals, causal
prev-magnitude context vs parity both-neighbour context, equal
context count. Gate: >= 0.05% on held-out residual dumps.
Deeper variant: 4-phase lattice (positions mod 4, later phases see
more decoded neighbours), parity inside bitplane significance
contexts. Decode cost: two passes over the leaf, scatter store.

### D5. Multi-pitch polyphonic predictor
Hypothesis: shipped pitch is a single lag; polyphonic material
(chords, harmonies, layered loops) has 2-3 simultaneous periods,
and a joint predictor with taps at two pitch lags (gains charged)
captures both where one lag captures the louder. Test: pitch-lag
pairs from autocorrelation peaks, joint OLS refit, exact admission
vs single pitch on classical/choral/electronic slices. Gate:
>= 0.2% admitted on a slice. Deeper variant: pitch lags as sparse
comb teeth (D6), per-voice gain trajectories. AI link: multi-pitch
estimator is encoder-only and may be a trained model. Decode
cost: 2-3 extra taps/sample.

### D6. Harmonic-comb sparse long FIR
Hypothesis: a sustained pitched source is predictable from samples
one, two, three periods ago jointly (period waveform evolves
slowly); a sparse FIR with teeth at multiples of the period
(8-16 teeth reaching lag ~8192) is a long-memory predictor at
small MAC cost, distinct from single-tap pitch and from dense
long sign-sign (measured too costly). Test: period from pitch
search, comb OLS, coefficients charged, vs pitch+LPC on
sustained/classical slices. Gate: >= 0.2% admitted. Deeper
variant: teeth at harmonic-series lags of f0 with per-tooth decay
prior; comb shared across a section. Decode cost: 8-16 MACs/sample.

### D7. Sparse room-echo tap predictor (per track)
Hypothesis: every recording carries a room impulse response --
a handful of discrete early reflections at fixed long lags,
constant across the whole track. A per-track sparse FIR (8-32
taps at encoder-searched lags up to ~100 ms, lags+coefficients
charged once per track/frame-set) subtracts the room where
per-segment predictors cannot reach. Distinct from D6 (periodic
teeth) and B14 (decay envelope): discrete echo geometry. Test:
greedy tap search on train portion, exact admission on held-out
portion of the same tracks and on held-out performers. Gate:
net positive after charging at track scale. Pool link: same-room
tracks share the tap set (delete = rebuild). Decode cost: taps
MACs/sample, bounded history.

### D8. Within-track transient atom clustering
Hypothesis: drum hits and percussive attacks repeat within a track
as near-identical waveforms with gain/polarity/timing variation;
clustering detected transients into a small atom set (atoms
charged once, per-hit index+gain+alignment charged) plus exact
residual beats predicting each hit from scratch. Distinct from B3
(pool spectral atoms) and B12 (section copy): waveform atoms,
transient-only, within-track. Test: onset-aligned hit extraction
on electronic/pop, cluster, exact residual bits vs cascade proxy.
Gate: >= 0.3% on transient-rich slices charged. Component link:
the atom set is the transient component; AI link: hit classifier.
Decode cost: atom scatter-add per hit.

### D9. Residual-domain dictionary (LZ over residuals)
Hypothesis: after prediction, exact repeated residual substrings
remain (loops the predictor almost-but-not-quite captures, digital
silence patterns, quantized tails); a decoder-built dictionary
over residual symbols with match references (position+length
charged) harvests exact repeats no probability model can.
Distinct from B12 (waveform section copy, predictor-domain):
this is entropy-domain over the coded symbol stream itself.
Test: offline match search on real residual dumps, exact charged
bits vs shipped entropy proxy. Gate: >= 0.1% held-out. Deeper
variant: matches over zigzag-byte alphabet, dictionary seeded
from previous frames / pool tracks. Decode cost: copy operations,
bounded dictionary.

### D10. Quantized-state prediction
Hypothesis: predictors read exact past samples, so they chase
dither/noise-floor detail that is itself incompressible; predicting
from a coarsely quantized past (decoder-identical state, quantizer
charged per segment) can produce smaller residuals by refusing to
model noise -- a bias/variance trade the exact-state predictor
cannot choose. Distinct from B13 (detecting an existing grid):
this imposes a chosen state grid. Test: OLS on past quantized to
2^k steps, k swept/charged, exact Rice admission vs exact-state
OLS, especially on noisy/live slices. Gate: >= 0.15% admitted on
a slice. Deeper variant: per-tap quantization (recent taps finer),
quantized state inside NLMS/sign-sign. Decode cost: mask/shift
per tap read.

### D11. Per-sample mixture-of-experts soft gating
Hypothesis: B1 chose predictor families per segment; the true
switching is per-sample (attack vs sustain vs tail within one
segment). A small bank of expert predictors (coefficients charged)
mixed by a decoder-derivable gate -- a fixed tiny function of
causal features (level, zero-crossing rate, residual history) --
tracks regime changes sample-by-sample. Distinct from D2 (hard
level gate, 2 sets): soft mixing, feature gate, more experts.
Test: 3-4 OLS experts + logistic gate on causal features, exact
admission vs best single expert. Gate: >= 0.2% admitted held-out.
AI link: gate/experts co-trained offline on train performers,
frozen into the format; per-track adapter is B11's territory.
Decode cost: experts x MACs + gate; cap experts at 4.

### D12. Block-level sequence prior for entropy contexts
Hypothesis: Mode-3-style per-sample models are MAC-bound, but a
tiny sequence model run once per BLOCK (not per sample) can
predict context-table offsets / scale priors for the next block
from previous blocks' statistics -- musical structure at block
rate, negligible decode cost. Distinct from adaptation persistence
(carrying state, measured negative) and C2 (transmitted envelope):
the prior is computed, not transmitted, and learned. Test: train
on train performers, frozen, prequential bits on held-out residual
dumps with/without block prior. Gate: >= 0.1% held-out at
<= 1k MACs/block. AI link: this is the small-AI direction at the
cheapest possible rate. Decode cost: negligible.

### D13. Learned search-budget allocation (encoder-only AI)
Hypothesis: archival effort spends exact trials uniformly; a
classifier predicting which lanes (section, synth, template, DP,
coefficient descent) will win a leaf from cheap features lets the
encoder spend a fixed budget where it pays, buying compression
with search rather than syntax. Zero format change, zero decode
cost, exact admission unchanged -- the only risk is wasted search.
Distinct from B1 (classifier picks the family): here exact trials
still decide; the model only allocates effort. Test: log lane
wins/features on train tracks, measure exact bytes at fixed trial
budget with/without allocation on held-out tracks. Gate: >= 0.1%
at equal budget, or equal bytes at half budget. AI link: direct.

### D14. Mode-sequence DP across leaves
Hypothesis: C8 optimized boundary positions; leaf mode choices
(predictor family, entropy method, coefficient inheritance) are
still greedy per leaf, ignoring transition effects (state reset,
inheritance value, context warm-up) between consecutive leaves.
A DP over (leaf, mode) with measured transition costs finds mode
sequences greedy choice misses. Test: exact leaf costs for a mode
menu on real frames, DP vs greedy total, transitions priced from
measured reset penalties. Gate: >= 0.1% over greedy exact.
Deeper variant: joint (boundary, mode) DP -- C8's named deeper
form, priced exactly at archival effort. Decode cost: none.

### D15. Sinusoidal partial-track predictor input
Hypothesis: sustained material is a sum of slowly-varying
partials; tracking partial amplitude/phase trajectories (charged
as breakpoint lists) and feeding the synthesized partial sum as
an extra predictor input -- not a replacement -- gives the cascade
a phase-coherent reference LPC approximates only locally.
Distinct from B2 (synth program for electronic segments): general
partial tracking for acoustic sustained material, predictor-input
form. Test: partial tracking on classical/ambient excerpts,
cascade-proxy residual with/without partial input, trajectories
charged. Gate: >= 0.3% admitted on sustained slices. Component
link: partials are the tonal component, residual is the noise/
transient component. Decode cost: oscillator bank per partial,
cap partials; integer phase accumulation required.

### D1 + D2 prototype result (2026-12-20)

Real licence-verified excerpts, held-out performers only (frozen
extra3+extra4 split), 2 tracks per performer x 6 performers
(Andy/Czech/Komiku/Kimiko/Cullah/Jesse), 6 s crops at 2 s offset,
4096-blocks, 920 blocks, `tools/brainstorm3_probe.py` (original
clean-room formulations; `--self-test` verifies Rice exactness and
planted future-correlation / regime-switch recovery -- machinery
only, no synthetic numbers below). D1 baseline is side-stream
own OLS-16 + causal cross lags 0..7 + optimal Rice, 34,281,503
bits; D2 baseline is mid-stream OLS-16 + optimal Rice, 38,052,502
bits. Both baselines are far weaker than the shipped generalized
decorrelation + cascade + bitplane coder, so percentages are
upper-bound screening numbers, not codec claims. All variants are
exact-admission scored, min(baseline, variant) + 1 flag bit/block,
every coefficient/threshold charged.

#### D1 non-causal cross-channel FIR: PASS vs equal-tap control

- Wide (lags -8..+7, 32 coefficients): forced **-0.067%**,
  admitted **-0.177%** of side-stream bits (323/920 blocks win).
  Equal-tap causal control (lags 0..15): forced +0.033%, admitted
  -0.084% (246/920). Future taps therefore roughly double the
  admission gain of the same number of extra causal taps -- the
  effect is the future geometry, not tap count.
- Equal-cost shift (lags -4..+3, same 24 coefficients as base):
  forced +0.196%, admitted -0.064% (360/920 wins -- the broadest
  win pattern, but shallow). Shifting the whole window into the
  future loses the current-sample tap's value on many blocks;
  widening to keep both sides is the right form.
- Per performer, wide admitted: Komiku -0.702%, Andy -0.331%,
  Jesse -0.248%, Cullah -0.110%, Czech -0.041%, Kimiko -0.018%.
  Every performer negative; electronic/ambient-leaning material
  gains most, solo piano least. Side bits are ~47% of the
  (mid+side) screening total, so the whole-file screening bound
  is roughly -0.08% before shipped-stack interaction.
- Honest bounds: generalized decorrelation and the cascade may
  already absorb part of this; kind-5 leaves are only a subset of
  shipped leaves, so transfer could be much smaller. Syntax must
  define frame-end behaviour (future taps past the frame end
  clipped or the leaf refused) and stream-1 decode latency grows
  by up to a frame.

Verdict D1: **passes screening; worth an exact trial** as a
kind-5 variant (cross window -8..+7, exact per-leaf admission,
previously-refused syntax) at effort >= 6, measured on held-out
crops against the shipped stack. Kill if exact transfer < 0.02%
whole-file. Deeper variants queued behind the trial: lag-window
offset search, future residual taps, per-frame coding-order bit.

#### D2 amplitude-regime gated dual predictor: below gate, Komiku niche

- Dual OLS-16 gated by causal RMS-64 vs transmitted median
  threshold: forced **+0.395%**, admitted **-0.015%** of
  mid-stream bits (28/920 blocks win). Nowhere near the >= 0.15%
  gate; the second coefficient set (192 bits/block) is almost
  never repaid.
- Per performer admitted: Komiku -0.066% (18/124 wins -- the only
  real niche, consistent with its level-automated electronic
  material), Andy -0.025%, Cullah -0.015%, Jesse -0.011%, Czech
  +0.002%, Kimiko +0.002%. Classical/piano: zero wins in 412
  blocks. Level-regime dynamics, as gated by RMS, are either
  absent or already tracked by adaptation in the shipped cascade
  (which this weak baseline lacks -- transfer would be smaller).
- The planted-regime self-test recovers the mechanism, so this is
  a data result, not a machinery failure: real level changes are
  mostly gain changes (scale), which entropy adaptation prices,
  not coefficient changes.

Verdict D2: **do not build as a standalone lane.** Revisit only
in delta-charged form (base set + sparse correction for the loud
regime) bundled with other archival OLS-stage work, trialled
first on Komiku-class material; kill below 0.05% exact there.
The gate statistic itself may still serve D11's mixture gate as
one feature among several.

Combined reading: round 3's prototypes split cleanly -- predictor
geometry the shipped stack cannot express (future cross taps)
shows a real, control-beating screening gain concentrated in
electronic/ambient material, while level-regime coefficient
switching does not survive charging. That pushes round-3 priority
toward the other geometry/structure ideas orthogonal to
adaptation -- D4 (parity future context), D5/D6 (multi-pitch /
comb), D7 (room echoes) and D9 (residual dictionary) -- with D1's
exact kind-5 trial first.
#### C-series deeper (wave 6, 2026-12-20)

Method change that frames every number below: variants are scored
against the *current shipped incumbent* per leaf/frame (exact
`write_residuals` at entropy effort 5 including Rice/partitioned/
arithmetic/bitplane plain+enhanced+cross, the mode-3 probability
bundle and bundled C4/C5), side information charged, exact
admission `min(incumbent, variant)` — not the weak OLS/Rice
screening baseline of the original C-series screening. Data:
effort-5 residual dumps (extra3+extra4, 3 s crops), frozen
performer-disjoint split, held-out 33 tracks; stride-2 leaf
subsets unless stated (413 scored leaves, 56,853,060 incumbent
bits). Probes: `tools/brainstorm2_wave6_probe.cpp`,
`tools/brainstorm2_wave6_c1c12_probe.cpp`.

C2 scale-envelope warm-start transfer: CLOSED. Oracle
pre-training the enhanced bitplane model on the leaf itself
(one or two passes) admits only -0.0049% / -0.0061% (forced
+0.20%): the adaptation-lag tax against the shipped incumbent
is tiny, so there is almost nothing for a warm start to win.
Carrying model state from the previous leaf admits -0.0006%
(same frame) / -0.0017% (same track, breaks frame
independence). Explicit sub-block scale envelopes (256/512/1024,
cold and warm-started) win 0/413 leaves, forced +0.54% to
+2.30%. Revisit only if the entropy model changes
fundamentally or much shorter leaves become common.

C4 bundle-stack: DEAD. Masked-outlier separation stacked on
the mode-3 bundle saves 1 bit over 413 leaves (forced +0.30%);
the bundle already prices what C4 separated. C4 remains only
in its shipped bundled form. Revisit if the bundle is removed
or replaced.

C5 forward deeper forms: real but ~-0.01% of total, not
integrated. On the stream-1 subset: time-varying alpha
(4 blocks) -0.0223%, 8-block alpha grid -0.0258%, lag -1
partner -0.0283% (about -0.011% of all scored leaf bits),
alpha refinement -0.0121%, piecewise/deadzone/sign-term all
<= ~-0.01% subset. Revisit if bundled syntax is opened for
another reason; lag -1 and time-varying alpha first.

C5 reverse / swap order: INTEGRATED as frame mode 7
(docs/FORMAT.md "Swapped-order frame", docs/CODEC.md).
Per-leaf reverse conditioning alone is -0.61% of stream 0
(bundle form) but stream 1 loses its partner (+0.35% forced
frame-level); net frame-level exact admission over 297 frames
with both streams (111,921,580 incumbent leaf-entropy bits,
stride 1): -0.0184% (enhanced+cross), -0.0213% (bundle),
-0.0248% (4x2 alpha grid), -0.0256% (time-4 alpha, 202/297
frames). Integrated form is the shipped bundled C5/bundle
stack in swapped order at effort >= 5, whole-frame exact
admission; time-varying alpha (-0.004pp more) is the revisit
form if bundled syntax opens. DP mode 6 + swap combination is
not supported (DP trial stays plain order); revisit if DP
admission becomes common.

C7 onset boundaries: still DEAD (exact-cost onset DP remained
worse than dyadic greedy in the original screening; nothing in
wave 6 revives onset placement). But the C8 DP *lattice* was
too coarse: screening-coder exact DP (OLS-16/Rice, mid channel
10 s @ 2 s, all 33 held-out tracks) improves from
192,303,391 bits (8192 lattice) to 190,609,380 at 4096
(-0.8809%, 33/33) and 189,966,489 at 2048 (-1.2152%, 33/33);
onset candidates union 4096 lattice: 190,412,986 (-0.9830%).
Screening coder only — the shipped dyadic segmenter already
splits to small leaves, so this is not a codec gain claim. The
shipped DP lattice was refined 8192 -> 4096 (encoder-only,
exact frame admission protects against regression; encode
cost rises). Revisit 2048 / onset candidates if DP admission
becomes common at effort >= 8.

C1 bundled: refitted-endpoint trajectory DEAD (halves
-0.0024%, quarters -0.0011% admission, forced +0.25%/+0.63%
against the shipped cascade+entropy). Decoder-known-start
trajectory (previous leaf's coefficients interpolating to the
current leaf's, delta-charged) is real but small: -0.0466%
same-frame subset, -0.0355% same-track subset — much smaller
than plain inheritance. Revisit only if inheritance syntax is ever extended — form 3
is no longer free (D5; forms 0 inheritance, 1 D7, 2 codebook,
3 D5).

C12 coefficient inheritance: INTEGRATED frame-scope
(docs/FORMAT.md "Coefficient inheritance", docs/CODEC.md).
Exact replay on dumps (781 usable leaves; primary residuals
reconstruct exactly, cascade replay differs on 710/781 leaves
because the dumps predate cascade round-to-nearest/fine-mu —
baseline and variants share the current cascade transform, so
the comparison is like-for-like): inherit previous leaf's
coefficients admits -0.2927% on leaves with a same-frame
predecessor (35/45 wins, forced -0.0622%) and -0.1990% with a
same-track predecessor (177/223, forced -0.1093%, about
-0.111% of all-leaf bits; track scope breaks frame
independence and is not integrated — shipped long frames
should cover most leaves). Codebook-index form is stronger
still (-0.3379% same-frame subset, -0.2338% same-track,
275/315 wins, about -0.179% of all-leaf bits) and
delta-from-previous admits -0.026%/-0.027%; codebook is reserved form 2 (form 1 D7, form 3 D5, neither
inheritance; delta-from-previous unallocated), revisit codebook
first (now PLAN queue item 2, docs/INHERIT_FORM2_PROTOCOL.md, gated on recorded held-out 33/33), with the codebook charge and decoder state priced
exactly. The same-performer pool codebook verdict above is
unchanged (pool-only). Inheritance inside DP intervals is
disabled in the encoder (interval cache is
predecessor-independent); revisit if DP admission becomes
common.

#### D1 exact trial result (2026-12-21): REJECTED, below kill gate

The kind-5 cross-16 variant from the D1 verdict above was built
in full (syntax, decoder, Python decoder, crafted tests) and
measured against the shipped stack, then not integrated: exact
transfer is below the 0.02% whole-file kill gate. Form: kind-5
order-0 escape + u2 form (1 = wide lags -8..+7, 2 = causal
0..15 equal-tap control; forms 0/3 refused, old decoders refuse
the escape, fail closed), orders {12,16}, effort >= 6, depth
<= 1, len >= 8192, exact per-leaf admission with all syntax
charged (escape + form + 8 extra coefficients).

Leaf level (effort 6, frozen held-out 33, incumbent
10,319,494 bits): wide admitted 10,294,306 (**-0.2441%**,
13/33 tracks), causal control 10,308,644 (-0.1051%, 10/33),
both forms 10,293,970 (-0.2473%). The future geometry beats
the equal-tap causal control at leaf level too, and the leaf
gate (>= 0.1%) passed -- but leaf wins are concentrated in few
leaves and mostly do not survive frame-level search.

Frame level (effort 6, 32768-sample single-frame crops, whole
file bytes): first admission form (trial priced against the
pre-final incumbent, winner-only finals after) regressed
75_komiku by +156 B and netted only -6 B / 926,914
(-0.0006%) over held-out 12 (-442 B / 984,354, -0.0449%,
including 76_komiku -436 B). Root cause, confirmed from leaf
dumps (identical mode/split tree, stream 0 identical): the
cross-16 leaf was admitted against the pre-final incumbent,
then gain-trend was skipped for the cross-16 incumbent and
fine-mu / coefficient-descent / mode-3 / bundled / inherit
finals priced only the winner, so a pre-final win could lose
to incumbent-plus-finals. The principled fix -- defer the
cross-16 trial until after all finals, admit strictly against
the final incumbent, then offer mode-3 + bundled finals to a
winning candidate -- removes the regression by construction
(leaf-monotonic vs the off search; split/mode choices remain
minima of monotonic options). With that fix (v2): **-130 B /
984,354 = -0.0132%** over 13 tracks, **-85 B / 926,914 =
-0.0092%** over held-out 12, no regressions (wins:
76_komiku -45, 53_kimiko -28 causal, 92_jesse -26,
44_komiku -23, 98_andy -8; all other tracks byte-identical).
That is below the 0.02% whole-file kill gate, so the lane,
its syntax and its tests were reverted unshipped; the patch
and probe are preserved in the working notes outside the
repo. Lesson kept: any future additive trial must be admitted
against the final incumbent (after winner-only finals), never
the pre-final one, or exact admission does not imply
file-level monotonicity.

Revisit only with a deeper variant that plausibly multiplies
the transfer, trialled first on electronic/ambient material
where the wins concentrate: per-leaf lag-window offset search,
future taps of stream 0's residuals, future taps inside the
cascade stages, or a per-frame coding-order bit -- or if the
kind-5 leaf share of shipped encodes grows materially. Kill
again below 0.02% whole-file exact.

## Brainstorm round 4 (2026-12-21): 15 new ideas beyond B1-B15/C1-C15/D1-D15

Owner direction stands: frequent brainstorming, develop in full, do
not quickly reject, real data only, compression only at this phase,
original clean-room formulations. Round 4 is written after three
results that change what is worth proposing: (1) D1 non-causal
cross-FIR passed screening but its exact trial was REJECTED below
the 0.02% whole-file kill gate (-0.0132%, above) -- screening
geometry gains shrink hard against the shipped stack, so every
round-4 gate below is stated at exact/whole-file level, and any
additive trial must be admitted against the final incumbent after
winner-only finals (the D1 lesson); (2) Mode 3 wave-6 (mlp48 +
bundle, train+validation) reached -0.3203% exact held-out leaf-admission
bits e5 hybrid crops (111/111, whole-file unmeasured; NEURAL.md) -- the entropy-model slope is now bought
with data scale and width, not new context cells; (3) wave-6
C-series deeper closed C2 warm-start/envelope transfer and the C4
bundle-stack, integrated swap-order frames and coefficient
inheritance, and left the inheritance codebook form (-0.179% of
all-leaf bits screening) as the largest named unshipped exact
lead. Round 4 therefore avoids B/C/D themes and the shipped lanes,
and favours predictor geometry and syntax the cascade cannot
express, forensic structure of real production chains, and
encoder-only search wins. E1, E2 and E5 were prototyped in this
round under a light-compute budget (results after the list).

### E1. Reversed-leaf coding (prototyped below)
Hypothesis: attacks are predictable forward, decays/reverb tails
are predictable backward; a leaf coded in reverse time order
(predictor reads x[i+1..], residuals scattered back) with exact
per-leaf admission captures the backward-predictable half that no
causal stage can express. Distinct from D1 (cross-channel future)
and B7 (future anchors): same stream, full direction choice.
Test: reversed OLS-16 vs forward OLS-16 on matched positions,
exact Rice, coefficients charged, admission +1 flag bit
(`tools/brainstorm4_probe.py`). Gate: >= 0.05% admitted screening
to justify an exact trial against the shipped stack; kill below
0.02% whole-file exact (the D1 gate). Deeper variants: reversed
cascade stages, reversed entropy contexts, direction choice per
DP interval. Decode cost: same MACs, one leaf of latency, scatter
store. No pool/AI link; pure predictor geometry.

### E2. Sparse tap-geometry menu (prototyped below)
Hypothesis: contiguous OLS order spends coefficients on adjacent
lags whose information overlaps; an equal-count sparse geometry
(dense head + dyadic/Fibonacci tail reaching lag 256-1597) buys
long memory at the same coefficient charge and MAC count, where
dense long sign-sign was measured too costly and pitch/comb (D5/D6)
require periodicity. Test: Fibonacci and dense+dyadic hybrid
16-tap geometries vs contiguous 1..16, equal coefficient charge,
+3 menu bits, exact admission. Gate: >= 0.1% admitted screening,
then exact trial as an OLS-stage geometry option at effort >= 6
admitted against the final incumbent; kill below 0.02% whole-file.
Deeper variants: per-leaf lag subset selection (greedy L0 with
lag-index charge), geometry menu learned per class (AI link),
sparse geometry inside NLMS stage. Decode cost: same MACs, wider
history window (frame-start leaves refuse or clip, syntax must
say which). Classification link: geometry winner is a free class
signal.

### E3. One free long sparse tap per leaf
Hypothesis: a single encoder-searched tap at any lag up to ~65536
(lag + coefficient charged, ~28 bits) captures the one dominant
long-range dependency of a leaf -- a repeated transient, a delay
effect return, a room mode -- without D7's per-track tap set or
D6's periodic comb. Test: correlation search over lags on real
leaves, OLS refit with the tap added, exact admission vs shipped
incumbent on held-out crops. Gate: >= 0.05% exact whole-file;
kill if wins concentrate in < 5% of leaves (search cost without
transfer, the D1 failure shape). Deeper variant: two taps with
joint search, tap lag inherited across leaves (charged once).
Decode cost: 1 MAC/sample, long history buffer. Component link:
the tap is a one-element component reference.

### E4. Polyphase interleaved predictors
Hypothesis: splitting a leaf into even/odd phases, each predicted
by its own lag-2-geometry OLS (odd phase may also read decoded
evens), prices oversampled material -- where adjacent samples are
near-duplicates -- better than one full-rate predictor, because
each phase sees a cleaner, less redundant signal. Distinct from
D4 (parity entropy order) and B7 (interpolation): predictor-domain
phase decomposition. Test: dual OLS-8 phase predictors vs OLS-16,
coefficients charged, exact admission, emphasis on 24-bit and
high-sample-rate slices. Gate: >= 0.1% admitted on any slice.
Deeper variant: 4 phases, phase-specific cascade rates. Decode
cost: same total MACs, interleaved store.

### E5. Polynomial detrend side channel (prototyped below)
Hypothesis: slow level wander (DC drift, infrasonic content,
tape-print-through) forces LPC coefficients to spend order on
trend; a transmitted quadratic trend per leaf, subtracted before
prediction and added back at decode, frees the predictor for AC
structure. Distinct from C2 (scale envelope, closed) and B14
(decay model): additive trend, not gain. Test: quadratic detrend
(48 bits charged) + OLS-16 vs OLS-16, exact admission. Gate:
>= 0.05% admitted screening. Deeper variants: spline trend with
charged knots, trend shared across a frame. Decode cost: trend
evaluation per sample (integer recurrence).

### E6. Modular-residue entropy context
Hypothesis: gain staging, sample-rate conversion and fixed-point
processing leave residuals concentrated on arithmetic progressions;
the residue class of the previous residual modulo a small m
(3/5/7, chosen per leaf, charged) predicts the next residual's
class better than magnitude contexts do. Distinct from B13
(detecting an existing quantization grid) and D10 (imposed state
grid): entropy-domain residue prediction. Test: prequential
context bits on real cascade residual dumps, residue context vs
equal-count magnitude context, held-out performers. Gate:
>= 0.05% on held-out dumps before any syntax work. Deeper variant:
quotient/remainder split coding with predicted remainder. Decode
cost: one modulo per residual. AI link: residue features for the
Mode-3 bundle.

### E7. Predictor-disagreement entropy context
Hypothesis: when the shipped predictor stages (OLS, NLMS,
sign-sign, pitch) disagree, the residual is larger and heavier-
tailed than any single stage's confidence implies; their spread
is a decoder-derivable uncertainty signal the entropy model does
not currently read. Test: add disagreement features (stage-output
spread, sign agreement) to the Mode-3 feature set offline on
existing dumps, integer-exact evaluation, validation-selected.
Gate: >= 0.01 pp validation improvement (the wave-6 integration
discipline) before held-out is touched. Deeper variant: disagreement-
gated bundle/MLP union choice per leaf. Decode cost: stage outputs
already computed; feature extraction only. AI link: direct --
this is a feature-engineering round for the small model, the
cheapest AI slope left after data scale.

### E8. Rounding error-feedback state
Hypothesis: integer predictor rounding discards a fractional error
every sample; feeding that error back into the next prediction
(decoder-identical state, one strength parameter charged per leaf)
noise-shapes the rounding instead of letting it accumulate as
residual bias. Distinct from the measured-negative static/context
bias correction: stateful error diffusion, not a bias table. Test:
error-feedback OLS/cascade proxy vs plain, exact Rice admission,
strength swept and charged. Gate: >= 0.05% admitted screening;
kill if the optimum strength is 0 on held-out performers. Deeper
variant: per-stage feedback in the cascade. Decode cost: one
add/multiply per sample.

### E9. Decoder-derivable AGC-normalized prediction
Hypothesis: predicting a gain-normalized signal (divided by a
slowly varying level estimate computed only from decoded past,
rescaled after prediction) makes one coefficient set serve quiet
and loud passages -- the level-regime effect D2 measured, but
without D2's second charged coefficient set, because the gain is
derived, not transmitted. Distinct from C2 (transmitted envelope,
closed). Test: AGC-normalized OLS-16 vs OLS-16, exact admission,
level-automated slices first (Komiku-class, where D2's niche was).
Gate: >= 0.1% admitted on a slice, >= 0.05% overall screening.
Deeper variant: normalization inside NLMS (level-invariant
adaptation rate). Decode cost: level tracker + scale per sample;
integer division must be specified exactly.

### E10. Shared-coefficient mid-to-side predictor
Hypothesis: mid and side usually share spectral shape; predicting
side with the mid leaf's coefficients scaled by one charged gain
(plus optional sparse delta taps) replaces a full side coefficient
set where the shape truly is shared, and the saved side-information
is the win. Distinct from C12/inheritance (same stream, previous
leaf) and kind-5 cross-FIR (side reads mid samples): coefficient
sharing across streams. Test: exact side-leaf bits, shared+gain vs
own coefficients, on shipped-stack leaf dumps. Gate: >= 0.05% of
side-leaf bits exact. Deeper variant: shared coefficients with
per-tap sign flips (charged bitmap). Decode cost: lower (fewer
coefficient reads). Pool link: none.

### E11. Dither-seed recovery lane
Hypothesis: TPDF-dithered masters carry a pseudo-random LSB
sequence generated by a small set of common PRNGs; if the seed is
recovered (charged once per track), the dither component of every
residual is known exactly and subtracts out. Forensic, slice-only,
but the win on a hit is the full dither entropy. Distinct from B13
(grid forensics): sequence recovery, not grid detection. Test:
offline seed search against LSB planes of real 16-bit held-out
tracks for a declared PRNG family list; report hit rate honestly,
including zero. Gate: any verified hit with charged seed beating
incumbent exact bits on that track; kill the family list after a
full-corpus zero. Decode cost: PRNG per sample on hit tracks only.
No AI/pool link.

### E12. Lossy-codec frame-grid forensic lane
Hypothesis: material decoded from MP3/AAC and re-exported as WAV
carries the source codec's frame grid (1024/2048-sample spectral
windows, band limits, scalefactor quantization); predictor reset
or context switching aligned to a detected grid offset (charged
once per track) prices the grid-boundary structure a grid-blind
predictor averages over. Test: detect grid offset by residual-
energy periodicity on real tracks, exact admission of grid-aligned
context reset vs incumbent. Gate: >= 0.05% exact on detected-grid
tracks, detection false-positive rate reported on clean controls.
Deeper variant: spectral-hole-aware contexts (bands the source
codec zeroed). Decode cost: counter + context select. Classification
link: grid detection is a provenance classifier.

### E13. Sample-rate-conversion kernel predictor
Hypothesis: upsampled sources (44.1 kHz material in a 48 kHz
file, and similar) lie near the range of a known interpolation
kernel; taps placed at the kernel's fractional positions predict
them almost exactly, where integer-lag LPC approximates the kernel
poorly. Distinct from C6 (interchannel fractional delay) and B13
(grid forensics): same-stream kernel-geometry prediction. Test:
detect candidate rate ratios by spectral image energy, kernel-tap
OLS vs OLS-16 exact admission on detected tracks, clean controls
must refuse. Gate: >= 0.2% exact on detected slice. Deeper variant:
per-leaf kernel phase search. Decode cost: fractional-tap reads
via fixed polyphase table. Pool link: same-source tracks share the
detected ratio (B15 territory, charged once).

### E14. Pair-LUT waveform predictor
Hypothesis: a frozen lookup table over quantized (x[n-1], x[n-2])
pairs, trained on train performers and shipped in the format like
the Mode-3 tables, predicts the nonlinear component of the next
sample that linear stages miss -- a table, not a network, so
decode is one lookup and the table bytes are charged once against
the format, not per file. Distinct from the measured-negative
generic neural predictor (per-sample MLP MACs) and D11 (expert
bank): zero-MAC table prediction as a cascade input. Test: train
LUT on train split, exact admission as an extra predictor input
on held-out crops, table size declared. Gate: >= 0.1% exact
held-out at <= 256 KiB table. Deeper variant: LUT over residual
pairs inside the cascade; per-class tables (B1 link). AI link:
the table is a distilled small model.

### E15. Varispeed section copy
Hypothesis: repeated sections are often replayed at a slightly
different speed (tape varispeed, DJ pitch, sample playback at a
different note); B12 section copy at ratio 1.0 misses them, while
a copy with a charged resampling ratio (rational p/q, polyphase
resampling at decode, exact residual) captures the repeat.
Test: section-match search allowing ratios in [0.94, 1.06] on
electronic/pop held-out tracks, exact charged bits vs B12 lane
and incumbent. Gate: >= 0.1% exact on the slice. Deeper variant:
ratio trajectory (slow drift) per copy. Decode cost: polyphase
resampler per copied sample, integer-specified. Component/pool
link: varispeed copies are the within-track form of B15 genealogy.

### E1 + E2 + E5 prototype result (2026-12-21)

Light-compute screening under a RAM-critical VM (other agents'
held-out e8/e9 encodes in flight; this probe is single-threaded,
mid channel only, ~118 blocks): held-out performers only (frozen
extra3+extra4 split), 1 track per performer x 6 performers
(Andy/Czech/Komiku/Kimiko/Cullah/Jesse), 3 s crops at 2 s offset,
4096-blocks stride 2, OLS-16 + optimal Rice baseline 4,652,533
bits, `tools/brainstorm4_probe.py` (`--self-test` verifies Rice
exactness and planted sparse-lag / backward-map / trend recovery
-- machinery only, no synthetic numbers below; note a linear
Gaussian AR is time-reversible, so the E1 planted case is a
backward many-to-one map, declared in the probe). The baseline is
far weaker than the shipped decorrelation + cascade + bitplane/
Mode-3 stack, so percentages are upper-bound screening numbers,
not codec claims -- and D1's fate (-0.177% screening side bits to
-0.0132% whole-file exact) is the calibration for how hard they
shrink. All variants exact-admission scored, min(baseline,
variant) + 1 flag bit/block, coefficients charged 12 bits each.

- E1 reversed leaf: forced **+0.057%**, admitted **-0.025%**
  (42/118 blocks win). Every performer negative admitted (Czech
  -0.061%, Andy -0.032%, Kimiko -0.025%, Cullah -0.022%, Jesse
  -0.012%, Komiku -0.001%) -- broad but shallow, the same shape
  as D1's equal-cost shift. Verdict: **below the 0.05% screening
  gate; do not build standalone.** Revisit only bundled with E2
  geometry work (reversed sparse geometry is untested) or as a
  DP-interval direction bit if DP admission becomes common.
- E2 sparse geometry: Fibonacci forced +5.604% (adjacent-lag
  information is real; pure Fibonacci starves the head), admitted
  -0.102% (35/118, almost all Kimiko -0.349%). Dense+dyadic
  hybrid (1..8, 12, 16, 24, 32, 48, 64, 128, 256): forced
  +0.114%, admitted **-0.160%** (57/118 wins; Kimiko -0.481%,
  Komiku -0.037%, Jesse -0.034%, Andy -0.031%, Cullah -0.010%,
  Czech -0.008% -- every performer negative). Menu of both
  geometries +3 bits: -0.158%, i.e. Fibonacci adds nothing over
  the hybrid once charged. Verdict: **passes the 0.1% screening
  gate; worth an exact trial** as an OLS-stage geometry option
  (hybrid first) at effort >= 6, admitted against the final
  incumbent per the D1 lesson, frame-start history rule declared
  in syntax. Kill below 0.02% whole-file exact. Honest bounds:
  the shipped cascade's long sign-sign stage may already absorb
  part of the long-lag value, and Kimiko (solo piano, long
  periodic structure) contributes most of the gain -- transfer
  could be much smaller and slice-concentrated.
- E5 polynomial detrend: forced +0.119%, admitted +0.003%
  (the flag tax), **0/118 blocks win**. Verdict: **dead as
  formulated**; LPC already prices trend. Revisit only if a
  slice with genuine DC/infrasonic pathology is identified in
  the corpus (none in this population).

Combined reading: round 4's prototypes repeat round 3's split --
geometry the shipped stack cannot express (sparse long taps at
equal coefficient cost) shows a real, broad screening gain, while
additive side channels (trend) and direction choice (reversed)
do not survive charging at this scale. Priority (superseded -- see queue at end of D-series section): E2 exact trial
first, then E3/E7 (cheap, orthogonal), with E11-E13 as forensic
slice hunts whose value is binary and cheap to test offline.

## D-series deeper prototype results (2026-12-21)

After D1's exact rejection (-0.0132% whole-file, above) and D2
below gate, the round-3 priority queue -- D4 (parity future
context), D5/D6 (multi-pitch / comb), D7 (room echoes), D9
(residual dictionary) -- was prototyped in full, several variants
and controls each, plus the cheap D3 (Volterra), D10
(quantized-state) and D11 (soft mixture, D2's deeper form)
screens. D8/D12-D15 were not prototyped this round (ranking at
the end). Probe: `tools/brainstorm3_dseries_probe.py`
(`--self-test` verifies planted Volterra / comb / parity / LZ /
echo recovery and Rice exactness -- machinery only, no synthetic
numbers below). Data: held-out performers only (frozen
extra3+extra4 split), 2 tracks per performer x 6 performers
(Andy/Czech/Komiku/Kimiko/Cullah/Jesse), 6 s crops at 2 s offset,
4096-blocks, mid+side, 1,768 stream-blocks, base OLS-16 +
optimal Rice 70,860,291 bits. Every coefficient charged 12 bits,
lags 10-12 bits, exact admission min(base, variant) + 1 flag bit
per stream-block. Screening caveat as before: the shipped
cascade + bitplane/Mode-3 stack is far stronger than this
baseline and may already absorb part of any gain; D1's shrink
(-0.177% screening to -0.0132% exact) is the calibration. A
screening pass earns an exact trial admitted against the final
incumbent (the D1 lesson); nothing below is integrated.

#### D7 sparse echo taps: PASS, strongest lead

Per-block oracle taps (top-|correlation| lags 64..4410, min
separation 16, lags+coefficients charged, OLS refit): 4 taps
forced **-0.186%**, admitted **-0.209%** (1,240/1,768 wins;
every performer negative, Andy -0.549% to Kimiko -0.069%);
8 taps admitted -0.139% (coefficient charge eats the extra
taps). Against a pitch-1 control on voiced blocks oracle-4
still admits -0.200%, so this is not periodicity in disguise.
Honest within-track transfer (taps selected on the first half
of each crop, applied to second-half blocks, lags charged once
per track-stream, per-stream admission): 8 taps to 100 ms
**-0.140%**, 16 taps to 20 ms -0.157%, 4 taps -0.112% -- the
tap set is a real per-track property, not in-sample overfit,
and most of the value is inside 20 ms. Gate (net positive
after charging at track scale): **pass by a wide margin.**
This subsumes E3's single free tap: 4 taps at -0.209% vs the
single-tap form untested here, and the oracle search is
exactly what an encoder would do. Exact trial form: additive
sparse-tap leaf variant (4 taps, lag range and frame-start
history rule declared in syntax), effort >= 6, admitted
against the final incumbent; per-frame shared tap set as the
deeper form if leaf-level transfer holds. Kill below 0.02%
whole-file exact (the D1 gate). Decode cost 4 MACs/sample.

#### D4 parity / 4-phase future context: PASS

Residual magnitude-bucket context model, prequential-exact
(Polya-urn closed form), equal context count (18) throughout,
contexts reset per block; causal bucket model is -0.053% vs
the Rice base, so the comparison is against a real coder.
Parity (evens first, odds see both neighbours): mean context
admitted -0.058%, max context **-0.080%** (1,622/1,768 wins),
min -0.002%. Controls isolate the effect: left-only -0.012%,
right-only -0.011%, causal lag-2 -0.016% -- neither neighbour
alone explains it; the future neighbour jointly with the past
is the gain. The named deeper variant, 4-phase lattice
(order 0,2,1,3 mod 4), admits **-0.099%** (1,562/1,768;
-0.032% over parity-max pairwise), every performer negative
(Komiku shallowest at -0.037%, forced +0.107% there -- its
residuals are the least neighbour-structured). Gate >= 0.05%
held-out: **pass.** Exact trial form: 4-phase ordering inside
the bitplane significance contexts (not a new coder), priced
against the shipped incumbent on residual dumps first;
kill if dump-level transfer < 0.02%. Decode cost: scatter
store, four passes over the leaf.

#### D5 multi-pitch / D6 comb: pitch-neighbour form passes, rest below gate

The screening base has no pitch lane, so pitch-1 itself
(-0.038% admitted) is mostly already shipped; the incremental
pairwise numbers are the verdict. Second pitch lag over
pitch-1: -0.014% admitted; third over second: -0.011% --
polyphony as formulated is below the 0.2% slice gate
everywhere (best slice Komiku -0.024%). But pitch-1 with
+-1 neighbours plus pitch-2 (fractional-period / period-jitter
taps) admits **-0.134% over pitch-1** (662/1,372 wins; Andy
-0.611%, Czech -0.200%, Cullah -0.099%, Jesse -0.062%,
Komiku -0.056%, Kimiko -0.020% -- every
performer negative, concentrated in delay/reverb-rich
material). That is a pitch-lane variant, not multi-pitch:
exact-trial form superseded by docs/D5_DESIGN.md (kind-3
form-3 leaf, §12 freezes), admitted vs final incumbent;
kill below 0.02%
whole-file. Comb teeth: comb-4 over pitch-1 -0.024%,
comb-8 over comb-4 -0.018%, comb-16 worse -- **below gate**,
the cascade/pitch already prices sustained periodicity at
this scale. Revisit comb only shared across a section
(coefficients charged once) if D7's tap syntax lands, since
comb teeth are then a restricted tap set.

#### D9 residual dictionary: DEAD as formulated

Greedy LZ over base residuals, exact matches, escape-symbol
pricing (literals pay -log2(1-p_escape), matches pay
offset+length - log2(p_escape)): within-block dictionary
1,058 matches, forced +0.010% even at an optimistic 12-bit
match cost; across-block (previous frames seed) 20,947
matches covering 84,415 symbols saving 428,894 Rice bits,
but matches average only ~20 saved bits -- mostly short
zero/quantized runs the entropy coder already prices cheaply
-- so forced is +0.041% at 12-bit match cost, +0.398% at
24-bit. Gate >= 0.1%: **fail by sign.** The exact-repeat
structure lives in the waveform domain (B12 section copy,
shipped), not in residuals. Revisit only over zigzag-byte
alphabet with matches restricted to long runs in
silence/quantized-tail slices, or not at all.

#### D3 Volterra / D10 quantized-state / D11 soft mixture: below gate, niches named

D3: sign-preserving squares (the original formulation) admit
-0.007% total; true even-square Volterra form -0.008% total
but -0.061% on Komiku (85/236 wins) and -0.018% over the
sign-preserving form pairwise -- the even form is the right
geometry, the magnitude is not there. Cubic -0.005%, forced
+2.67% (classical slices explode). Gate >= 0.2% on a slice:
fail. Revisit only as a Komiku-class electronic slice lane
bundled with other OLS-stage syntax, kill below 0.05% exact
there. D10: best-k quantized state admits -0.006% total
(794/1,768 wins, broad and shallow), Kimiko -0.009% (the
96 kHz oversampled slice, as hypothesised), per-tap schedule
no better than best-k. Gate >= 0.15%: fail; the bias/variance
trade is real but two orders too small. Revisit only for
high-sample-rate material if such slices grow in the corpus.
D11: soft logistic mixture of two level experts admits
-0.023% total, Komiku -0.097% (48/236) -- deeper than D2's
hard gate (-0.015% mid-only) and the same niche, still far
below the 0.2% gate; 4-expert quartile form -0.014%.
Level-regime structure is a Komiku-class effect, not a
general lane. Revisit only delta-charged (base + sparse loud
correction) on electronic slices, as D2's verdict already
said; D11's gate statistic adds nothing over D2's there.

Combined reading: the two geometry ideas the shipped stack
cannot express -- sparse long taps chosen per leaf/track
(D7, -0.209%/-0.140%) and future-neighbour entropy context
(D4 4-phase, -0.099%) -- pass their gates with broad win
patterns, joining E2 sparse geometry (-0.160%) as the exact-
trial queue; pitch-neighbour taps (D5 variant, -0.134% over
pitch-1) are the cheap fourth. Everything that re-prices
structure adaptation already tracks (D3/D9/D10/D11, comb,
multi-pitch proper) fails by magnitude, not by sign -- the
niches are named above and none justifies standalone syntax.
Exact-trial order: D7 sparse taps first (largest, subsumes
E3, syntax shared with E2 geometry), D4 4-phase on dumps,
D5 neighbour taps, E2 hybrid geometry (order superseded
2026-12-22 queue (WAVE30/32, reaffirmed through wave115): held-out e8 -> inheritance form-2 -> AI-449 -> D7+D4
(D4 stage-0 at S3 exit) -> D5 -> F7/F1 screen verdict -> E2 S7); all admitted against
the final incumbent, all killed below 0.02% whole-file
exact. Unprototyped D-ideas, ranked for the next round: D13
learned search allocation (encoder-only, zero syntax risk),
D14 mode-sequence DP (needs exact leaf-cost logging), D12
block sequence prior (cheap, Mode-3-adjacent), D8 transient
atoms (component link, heavier), D15 partial tracks
(heaviest, sustained slices only).
