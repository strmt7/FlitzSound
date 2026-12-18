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

Frozen held-out split, 33 excerpts, complete bytes, SHA-verified
(BENCHMARKS.md): FlitzSound e6 -4.12% and e8 -4.50% vs FLAC-8;
Monkey's Audio `-c5000` -4.40%; OptimFROG max -6.43%. Sixteen-bit
slice: e8 -6.39%, Monkey's -6.72%, OptimFROG -9.08%, Sac `--high`
-13.33%. Twenty-four-bit slice: e8 -2.66%, Monkey's -2.15%,
OptimFROG -3.84%. Sac is 1-16-bit mono/stereo only and decoded at
about 0.5x realtime in our VM run; OptimFROG about 3.5x. Our encoder
remains archival-slow at high effort.

Interpretation: we are past Monkey's Insane overall at e8, behind
OptimFROG by about 0.94% relative overall, and far behind Sac on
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

## Ranked architecture proposal

Gains are estimated incremental size reduction vs current e8 on
general music unless a slice is named. They overlap; do not add them.
Decode cost is incremental MACs/sample unless stated. Patent risk is
a planning flag, not legal advice.

| Rank | Proposal | Est. gain | Decode cost | Encode cost | Patent / licence risk |
| ---: | --- | ---: | ---: | ---: | --- |
| 1 | EXTREME search tier: joint DDS/CMA over predictor + decorrelation + segmentation + entropy hyperparams, exact-size objective, GPU-batched | 0.5-2.0% | 0 | 10-100x e8 | Low: generic optimization |
| 2 | Pooled archive: shared priors/tables/component dictionary, exact admission, charged amortization | 0% standalone; 0.5-5% pooled, slice-dependent | lookup | rebuild on change | Low if original; corpus licence care |
| 3 | Adaptation persistence across seek checkpoints (cascade + entropy state snapshots) | 0.1-0.6% | state load | low | Low |
| 4 | Context/fractional bias correction after cascade (CDCCR-style, original design) | 0.05-0.3% | ~1 lookup/sample | low | Low-medium: published method, implement generically |
| 5 | Per-segment decorrelation/rotation jointly with predictor order | 0.1-0.5% | tiny | medium | Medium: OptimFROG/ALS adjacent; generic rotation math |
| 6 | ICM/ISSE bit-history states for a context subset | 0.05-0.4% | +1 dependent lookup/bit | low | Low-medium: PAQ GPL code not copied; algorithm published |
| 7 | Multi-tap pitch/LTP + pitch-lag contexts, DDS-chosen | 0-0.4%, tonal/pop higher | low-medium | medium | Medium: ALS LTP adjacent |
| 8 | Component decomposition lane: repeated waveform/residual templates with exact references | ~0% general; 1-10% loop/electronic slices | copy/reference | high search | Low if original |
| 9 | Tiny integer GRU/SSM correction distilled to tables/LUTs | 0.1-0.5% | 0-2000 by profile | training | Low-medium: model/data provenance |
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
