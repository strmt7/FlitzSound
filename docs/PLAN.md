# FlitzSound next-wave plan

Planning/brainstorm synthesis, 2026-12-16 evening. Inputs: EXTREME.md,
CODEC.md, NEURAL.md, LIBRARY_MODEL.md, POOL.md, BENCHMARKS.md,
COMPETITORS.md, ROADMAP.md and the 2026-12-16 commit history.
This plan does not replace those documents; it sequences what happens
next and, per owner direction, gives every promising lead a full
development path instead of a quick rejection. A negative result
closes a *variant*, not a direction, until its recorded revisit
conditions have actually been run.

## Owner direction governing this plan

- Extreme compression ratios are the goal; frequent planning and
  brainstorming; do not quickly reject ideas, develop in full.
- Think extremely long and hard per task/decision; super extensive
  online research and development; copy nothing — original ideas,
  local small AI models (possibly several), extensive training and
  refinement.
- Pooled many-song compression improving with pool size; delete =
  uncompress pool, recompress remainder.
- Component decomposition, repeated sounds, pattern library.
- FlitzZip/FlitzFS/FlitzRAM read-only idea sources, never modified.
- **Speed does not matter at this phase, only compression.** The VM
  is slow now; Greg will later run on a very fast computer. Encode
  budgets of 10-100x e8, hours per track at EXTREME tier, and slow
  training runs are acceptable. Decode cost must still be declared
  per lane (player product), but it no longer vetoes research.
- **Proper real data only** for training and compression claims; no
  purely synthetic material. Synthetic signals remain allowed for
  correctness/conformance/fuzz, never as compression evidence.
- Main only, verified claims, exact-size admission, held-out
  performer-disjoint measurement, model/template bytes charged,
  no release/tag/publication without Greg's explicit permission.

## Where we stand (measured, 2026-12-16) — HISTORICAL, superseded

> Superseded by "Planning synthesis update" and "Ranked queue
> from here" below (wave115 pointers). Historical top-10 items
> (e.g. pooled archive, classifier/federation) are closed where
> the update says so; do not read them as the live queue.

Frozen held-out, 33 excerpts, complete bytes, SHA-verified:
e6 -4.12%, e8 -4.50% vs FLAC-8; Monkey's `-c5000` -4.40%;
OptimFROG max -6.43%. 16-bit slice: e8 -6.39%, OptimFROG -9.08%,
Sac `--high` -13.33%. 24-bit: e8 -2.66% beats Monkey's -2.15%,
OptimFROG -3.84%. Corpus now 122 licence-verified tracks
(train 70 / validation 6 / held-out 46 after round 5; prior claims
used the 107-track corpus — quote corpus version with every claim).

Landed 2026-12-16: long frames (e5 65536, e6-7 131072, e8-9 262144),
per-segment DDS at e>=8 (-0.68% e8, 3 excerpts), cascade
round-to-nearest (-0.19/-0.20/-0.23% e5/e6/e8), long-frame
gate-depth fix (76_komiku e6 -2.53%, e8 -2.83%; held-out rerun
with the fix still owed), encoder -32..-37% and decoder -46..-56%
wall time byte-identical (AVX2 + NEON qemu-verified), independent
Python decoder from FORMAT.md alone (conformance 12/12, real files
bit-exact), CRC-valid fuzz clean, Windows gapless + WASAPI probe,
Android USB-DAC honest output, corpus round 5.

In flight at plan time (uncommitted, not results): extreme-DDS
codec work, GRU probe, template-VQ-on-real-residuals probe. Their
outcomes feed Wave 1/2 below; do not quote them until committed
with numbers.

## What 2026-12-16 negatives actually closed — and what they did not

| Lead | Measured | Closed | Still open (full path below) |
| --- | --- | --- | --- |
| Sparse rank remapping | <=0.04% target slices | general lane | real lossyWAV corpus slice; cheaper map |
| RLS / combiner / interchannel add-on | best combiner -0.35% weighted, 4x decode | add-on form | replacement lane; dense long archival lane (pop ~1.5%) |
| Sparse/strided long sign-sign | -0.08% oracle | sparse geometry | dense 512/1024 archival lane |
| Multi-tap pitch / pitch-in-cascade | 0.00..+0.02% exact | gated form | ungated residual search, harmonic/fractional taps, pitch contexts |
| Coefficient coding / DDS LPC refinement | best -0.062% pop e5 | standalone format change | bundle Rice coeff coding into next format change |
| Adaptation persistence | -0.116% total, Rosevere -0.436% | epoch for general | small-leaf/ambient policy; pool epoch reuse |
| Bitplane local/cross contexts | -0.243% held-out, train -0.030% | this protocol | full uncapped 45/33 dumps, mode-gated cross, finer local-max |
| Richer correction keys | +0.092pp at 32x table | this corpus size | retrain on 122-track corpus, hierarchical shrinkage |
| Mixture of experts | -0.141% vs single -0.150%, oracle -0.148% | depth/scale gating | classifier/component gating with charged signalling, more data |
| Neural predictor (generic MLP) | far behind OLS+NLMS | generic replace/augment | online-adaptive, long-context, post-cascade exact-admission |
| Genre/artist tables + coeff priors | negative vs generic table | narrowing | hierarchical shrinkage toward generic, larger pool |
| Transform-domain pattern reuse | fingerprints match timbre, corr -0.17 | waveform reuse | classification/conditioning signal only |
| Component decomposition | ~0.05% file scale upper bound | template w/o separation | stem-isolated evidence, source-separation research |
| Pool byte-dict/concat | negative N=1..25, penalty shrinks | byte sharing | shared statistical state / AI / templates (POOL.md design ready) |
| Cross-song template VQ | oracle -0.42% vs weak LPC+Rice baseline | nothing yet | decisive test on real coded residuals (in flight) |
| Exact history / shared tables (earlier) | 0 hits; control-matched | exact form | fuzzy history + exact correction (sibling idea #2) |

Reading: the probability-model cell space and add-on stages are
saturating. The unspent slope is (a) search budget/objective,
(b) new probability primitives, (c) stereo structure, (d) pooled
statistical state, (e) trained models on much more real data.
Speed no longer vetoes any of these.

## Ranked next wave (top 10) — HISTORICAL, superseded by ranked queue below

Gains are planning estimates vs current e8, overlapping, not claims.
Every item: exact-size admission, held-out gate, charged bytes,
real data only, clean-room original implementation.

### 1. EXTREME search tier (e9): joint search, exact objective, no speed limit
Full path: generalize e8 DDS (coordinate descent, cascade params,
16k prefix) to joint DDS/CMA-ES over LPC order/shift/base, NLMS
orders/mus, sign-sign, stage on/off, decorrelation mode/k/rotation,
segment boundaries, pitch, entropy hyperparams, bias strength.
Warm-start from previous frame optimum and portfolio winners;
multi-start; budget allocation by predicted gain/evaluation;
proxy-regret measurement (prefix vs exact) published in CODEC.md;
GPU-batched candidate evaluation, CPU exact verification.
Gate: >=0.3% held-out at 10x e8 cost to continue, then scale
budget 100x and re-measure the slope. Est. 0.5-2.0%, zero decode
cost. This is the Sac lesson: asymmetry is the product, and speed
no longer matters.

### 2. Held-out rerun + corpus-version discipline
Rerun frozen held-out e6/e8/e9 with gate-depth fix on the
122-track corpus splits; publish per-slice (16/24-bit, genre,
mono/stereo) with bootstrap intervals and worst tracks. Every
future claim quotes corpus version, effort, frame policy.
Gate: none — this is the measuring instrument for everything else.

### 3. Pooled archive v1: shared statistical state, charged
Implement POOL.md `.flpool`: manifest, shared correction/context
tables trained on pool, exact admission per segment vs standalone,
delete = rebuild from remaining songs, standalone export, privacy
local-only. Evaluate leave-one-track-out and leave-one-artist-out,
pool sizes 1/5/10/25/50, same-album/artist/genre/library slices,
must beat other-artist control (the earlier failure mode), not
merely standalone. Then layer assets in order: tables, priors
(hierarchical shrinkage toward generic), template dictionary,
model deltas. Est. 0.5-5% pooled, slice-dependent.

### 4. Template/component dictionary on real residuals, full development
Decisive test first (in flight): gain-shape VQ templates on real
coded residuals, performer-disjoint, exact admission, charged.
If >=0.25% held-out: format lane + pool dictionary + coherence
catalog (FlitzFS banded fingerprints) for sublinear search as pool
grows + fuzzy history reference (FlitzZip idea) as the within-pool
form. If below gate: scale codebook/training data (122 tracks,
full tracks not excerpts), index/gain entropy coding, shorter
blocks, residual-domain templates — full path before closing.
Est. ~0% general, 1-10% loop/electronic pooled slices.

### 5. Small-AI federation, extensive training on real data
Not one model: (a) classifier/router (genre/instrument/segment)
selecting tables/priors/portfolio, charged signalling;
(b) correction models (tiny GRU/SSM/MLP) distilled to tables/LUTs,
trained on full 122-track corpus minus held-out, full tracks,
many epochs, seed variance, int8 measured; (c) component-proposal
models (onset/loop/sample matching, exact size decides);
(d) online-adaptive/long-context predictor only as post-cascade
exact-admission lane. MoE revisit with classifier gating.
Decode MACs declared per profile; archival lane may spend more
now that speed is deprioritized, but determinism is non-negotiable.
Est. 0.1-0.5% standalone, more pooled.

### 6. Probability-model primitives (one variable at a time)
ICM/ISSE bit-history states on a context subset; per-class
adaptation rates; warm-start priors per plane/class; significance/
refinement/sign counter audit; probability quantization audit;
full uncapped local-max/cross-channel rerun with mode-gated mixing.
Gate 0.1% offline to continue, 0.25% exact to integrate.
Est. 0.05-0.4% stacked.

### 7. Stereo structure: per-segment rotation/decorrelation joint search
Rotation preprocessing + joint stereo prediction (published
OptimFROG-adjacent, generic math, clean-room), per-segment
decorrelation jointly optimized with predictor order inside the
EXTREME search (item 1), coefficient-magnitude penalty.
Residual-domain cross prediction as replacement lane, not add-on.
Est. 0.1-0.5%, slice-dependent up to more.

### 8. Bias correction, original design
Context-dependent bias (CDCCR lineage, generic) and fractional-part
rounding bias after cascade, adapted slowly so as not to fight
NLMS; DDS-tuned strength. Simple bias was negative; these forms
are untested in current cascade. Est. 0.05-0.3%.

### 9. Archival lanes, declared in format
Dense long sign-sign/combiner 512-1024 taps (pop ~1.5% screening),
tiny GRU correction, sparse-PCM lane — each exact-admission,
decode cost printed in file info/player UI. Speed deprioritization
makes these viable research even at high decode cost; player
honesty rules still apply. Est. 0.1-0.35% weighted, slices higher.

### 10. Corpus + training-data scale-up (real data only)
More licence-verified real tracks/full albums (same-artist pools,
electronic/loop/sample-heavy, speech, metal, jazz, classical,
16/24-bit, mono/multichannel), provenance ledger, frozen splits
versioned. Training and pool evaluation are data-bound; every
model/table/template result above improves or dies honestly with
more real data. No synthetic compression evidence, ever.

## Wave sequencing

- **Wave 1 (now):** items 1, 2, 6, 8 in parallel; finish in-flight
  GRU/template probes and fold results in; item 10 continuously.
- **Wave 2:** items 3, 4, 5 (pool + templates + AI federation are
  one system: classifier proposes, templates/models provide shared
  state, exact admission decides, pool charges bytes).
- **Wave 3:** items 7, 9 integrated into EXTREME search space and
  format lanes; bundle Rice coefficient coding into the same
  deliberate format change; conformance regeneration.
- **Continuous:** brainstorming/planning sessions like this one;
  sibling re-mining; competitor licence checks (TAK/ALS blocked,
  verified reasons in COMPETITORS.md); players/GPU/format-freeze
  tracks continue but compression is the priority at this phase.

## Kill/continue discipline (without quick rejection)

A lead is closed only when its revisit conditions have run at
full scale (full corpus, full tracks, exact admission, charged
bytes) and still miss the gate. Screening negatives get a scaled
rerun before closure. Integration gates remain: 0.1% continue,
0.25% integrate, 1% headline. Search saturation gate: <0.3%
held-out at 10x e8 cost moves effort to model structure.
Success definition unchanged from EXTREME.md: standalone e9 beats
OptimFROG max on frozen held-out and closes most of the Sac
16-bit gap at declared decode cost; pooled profile beats
standalone by a charged margin growing with pool size on at least
one real slice. Anything less is reported plainly as lagging.

## Planning synthesis update (2026-12-22, brainstorm round 4; wave19, updated through wave115 on 2026-12-24)

This section supersedes the 2026-12-16 standing/sequencing above
where they conflict; the owner direction and kill/continue
discipline are unchanged. Inputs: EXTREME.md rounds B/C/D and the
new round 4 (E1-E15), NEURAL.md through wave-7, CODEC.md,
BENCHMARKS.md, and commits through `9f708bd` (exact-head CI run
50967301657 SUCCESS, historical). Queue/standing below updated
through wave115 (docs/WAVE27_AUDIT.md, docs/WAVE29_AUDIT.md,
docs/WAVE30_AUDIT.md queue decisions binding,
docs/WAVE32_AUDIT.md, docs/WAVE33_AUDIT.md,
docs/WAVE34_AUDIT.md, docs/WAVE35_AUDIT.md,
docs/WAVE36_AUDIT.md, docs/WAVE37_AUDIT.md,
docs/WAVE38_AUDIT.md, docs/WAVE39_AUDIT.md,
docs/WAVE40_AUDIT.md, docs/WAVE41_AUDIT.md, docs/WAVE42_AUDIT.md, docs/WAVE43_AUDIT.md, docs/WAVE44_AUDIT.md, docs/WAVE45_AUDIT.md, docs/WAVE46_AUDIT.md, docs/WAVE47_AUDIT.md, docs/WAVE48_AUDIT.md, docs/WAVE49_AUDIT.md,
docs/WAVE50_AUDIT.md, docs/WAVE51_AUDIT.md, docs/WAVE52_AUDIT.md,
docs/WAVE53_AUDIT.md, docs/WAVE54_AUDIT.md,
docs/WAVE55_AUDIT.md, docs/WAVE57_AUDIT.md, docs/WAVE58_AUDIT.md, docs/WAVE59_AUDIT.md, docs/WAVE60_AUDIT.md, docs/WAVE61_AUDIT.md, docs/WAVE62_AUDIT.md, docs/WAVE63_AUDIT.md, docs/WAVE64_AUDIT.md, docs/WAVE65_AUDIT.md, docs/WAVE66_AUDIT.md, docs/WAVE67_AUDIT.md,
docs/WAVE68_AUDIT.md, docs/WAVE69_AUDIT.md, docs/WAVE70_AUDIT.md, docs/WAVE71_AUDIT.md, docs/WAVE72_AUDIT.md, docs/WAVE73_AUDIT.md, docs/WAVE74_AUDIT.md, docs/WAVE75_AUDIT.md, docs/WAVE76_AUDIT.md, docs/WAVE77_AUDIT.md, docs/WAVE78_AUDIT.md, docs/WAVE79_AUDIT.md, docs/WAVE80_AUDIT.md, docs/WAVE81_AUDIT.md, docs/WAVE82_AUDIT.md, docs/WAVE83_AUDIT.md, docs/WAVE84_AUDIT.md, docs/WAVE85_AUDIT.md, docs/WAVE86_AUDIT.md, docs/WAVE87_AUDIT.md, docs/WAVE88_AUDIT.md, docs/WAVE89_AUDIT.md, docs/WAVE90_AUDIT.md,
docs/WAVE91_AUDIT.md, docs/WAVE92_AUDIT.md, docs/WAVE93_AUDIT.md, docs/WAVE94_AUDIT.md, docs/WAVE95_AUDIT.md, docs/WAVE96_AUDIT.md, docs/WAVE97_AUDIT.md, docs/WAVE98_AUDIT.md, docs/WAVE99_AUDIT.md, docs/WAVE100_AUDIT.md, docs/WAVE101_AUDIT.md, docs/WAVE102_AUDIT.md,
docs/WAVE103_AUDIT.md,
docs/WAVE104_AUDIT.md, docs/WAVE105_AUDIT.md, docs/WAVE106_AUDIT.md, docs/WAVE107_AUDIT.md, docs/WAVE108_AUDIT.md, docs/WAVE109_AUDIT.md, docs/WAVE110_AUDIT.md, docs/WAVE111_AUDIT.md, docs/WAVE112_AUDIT.md, docs/WAVE113_AUDIT.md, docs/WAVE114_AUDIT.md, docs/WAVE115_AUDIT.md);
CI status is always the exact-head workflow conclusion for the
head in question, never inferred from this section.

### Where we stand now (measured, scoped)

- Frozen held-out 33, e8 re-run (2026-12-19): -4.99% vs FLAC-8
  (33/33 wins), beats Monkey's -c5000 by 0.61% overall, still
  behind OptimFROG max by 1.54% and Sac --high far ahead on
  16-bit. NOT SOTA; reported plainly. The 2026-12-16 figures
  above (-4.50% e8) are stale.
- Shipped since the last plan: Mode 3 union, then wave-6 mlp48 +
  bundle at -0.3203% exact held-out **leaf-admission bits** e5 hybrid crops (111/111
  tracks; whole-file gain unmeasured); h64 guarded gate FAILED
  2026-12-22 (union 237,819,397 > gate 237,799,409 bits, 111/111;
  mlp48 kept, EMA quarantined, no re-run; docs/WAVE21_AUDIT.md); bundled C4/C5 + C8 DP segmentation; swap-order frames;
  coefficient inheritance (form-0 shipped; form-1 = D7,
  form-2 codebook probe source present, never compiled; wrapper/validator/dump-effort reader owed —
  queue item 2);
  DP lattice 4096; B12 section-copy and
  B14 gain-trend lanes; sparse-PCM and MDL synth lanes.
- Closed/negative since the last plan, with revisit conditions
  recorded in EXTREME.md/NEURAL.md: pooled archive at scale
  (charged negative N=50-141), C2 warm-start/envelope transfer,
  C4 bundle-stack, C7 onset boundaries, D2 level-regime dual
  predictor, D1 non-causal cross-FIR exact trial REJECTED
  -0.0132% whole-file (below its 0.02% kill gate; lane reverted
  unshipped), classifier/federation router, per-track/pool
  adapter, tiny GRU. E5 detrend dead in round-4 screening
  (0/118 blocks); E1 reversed leaf below gate (-0.025% admitted
  screening).
- In flight, not results: cumulative held-out e8 pin `2c671d4`
  (pre-h48, pre-C-deeper) 26/33 verified at wave-115 audit, runner stopped, remaining 7 blocked (BENCHMARKS) (not a claim;
  at 33/33 it measures that pin only, not current main/h48); e9
  crops COMPLETE 11/11 exact -0.933% vs e8 (423,374 vs
  427,359 B, -21.31% vs FLAC-8, 16384 samples, pre-h48);
  e10 vacuous at this crop length; full-excerpt e9 still owed;
  players/CI hygiene.
  Do not quote cumulative stack gains until the held-out re-run
  concludes; CI green is a separate exact-head conclusion.

### Ranked queue from here

1. **Held-out e8 runner to 33/33** (26/33 verified; owner decision 2026-12-24: frame-boundary encoder checkpoint/resume implemented and verified byte-identical, docs/CHECKPOINT.md; checkpoint runner finishing remaining 7 Kimiko Ishizaka 96 kHz/24-bit excerpts under the same pin `2c671d4`, form-2 gate unchanged). CI green is
   a separate exact-head workflow conclusion, not a queue item.
2. **Inheritance form-2 codebook**: probe source present, never compiled; wrapper/validator/dump-effort reader owed in filled amendment.
   Gate: frame incremental >=0.03% of scored usable kind-3 leaf
   bits (near-miss -> --topk 8); first run --max-tracks 3
   calibration with peak-RSS. Protocol pre-registered wave 40
   (docs/INHERIT_FORM2_PROTOCOL.md, wave-41 execution,
   wave-42 reproducibility, wave-43 pre-compile
   template, wave-44/45/46/47/48/49/50/51/52 template-clarification amendments (wave-46: five-line stdout header/counts/frame/track/gate, gate values ignored; wave-47: meta redaction/wall_s/stderr/empty-stdout; wave-48: snapshot/attempt/template-meta/wall_s-rational/dump-set/row-count/analyzer-verbatim; wave-49: analyzer naming/dumpdir/topk8/sequencing/serialisation; wave-50: failure-path/env/path/stability/serialisation-forms; wave-51: meta-env/compile-failure/env-whitelist/stability/RSS/usable/wrapper/validator; wave-52: meta-env/commit-timing/validator-equivalence/accounting/failure-matrix/wrapper/checker; wave-53: warmup/cross accounting decision owed, wrapper/meta/stability/retry/validator/schema pins; wave-54: accounting decision analysis, owner choice open; wave-55: verification/refinements, gaps G1-G6 pinned; wave-56: inline min()-arm correction under wave-55 heading; wave-57: swap-order correction, base-warmup/analyzer-schema/pointer pins; wave-58: citation/warmup-bias/swap-scope/G4-type/G5 corrections; wave-59: 21-field/warmup-scope/swap-two-block corrections; wave-60: attempt-naming/row-order/swap-adoption corrections; wave-61: integral-float/histogram-tie/row-order/age-null corrections + G3 usable scope; wave-62: G3 closure retracted, reconstruction-contributor/extent/abort pins; wave-63: G2-bounds/overflow/order corrections; wave-64: hist+warmup/bounds-enumeration/overflow corrections; wave-65: hist-scope/pin-vs-implementation/closed-overflow/bounds/position/bucket corrections; wave-66: hist exact boundary/disabled-field/decorr-range/zigzag-split/position/bits/value-bound corrections; wave-67: zigzag sites/enumerate/naming/position-conditional/bits/value-bound cumulative corrections; wave-68: screen_thresholds site/synth_block/consistency/disabled/bounds corrections; wave-69: zigzag-reachability/exact-value-bound/identity/consistency corrections; wave-70: best-rice/value-bound-scope/reachability/mode-5/depth-nominal corrections; wave-71: plane-63/arith-UB/masked-bw/depth corrections; wave-72: bundled-gate-asymmetry/plane63-conditions/excess-UB/payload-limit/depth-split/ring-shift corrections; wave-73: bundled-range/plane63-ordering/excess-order/payload-limit-exact/ring-cross/dump-identity/wrap-class corrections; wave-74: bundled-conditional/masked-plane63/excess-vectors/payload-limit-iff/ring-bounds/dump-submode/wrap-scope/nominal-three-way corrections; wave-75: bundled-992/gate-split/plane63-zigzag/excess-alpha/payload-limit-header/ring-cross-validator/inherit-base-arm/wrap-gap-sum/nominal-depth corrections; wave-76: filler-coverage/zigzag-reachability/C5-gate/payload-exact21/wrap-candidates/nominal-DP/section-history corrections; wave-77: nominal-split/filler-equation/payload-scope/mode3-gate/section-history-split/wrap-bound/C5-ordering corrections; wave-78: nominal-DP-disabled/filler-coordinates/payload-generic/mode3-ordering/section-history/wrap-count/C5-conditional corrections; wave-79: nominal-narrowing/filler-scope/payload-uncalled/mode3-executed/section-uses/wrap-average/C5-sequence corrections; wave-80: nominal-acceptance/filler-window/payload-called/mode3-gate/section-decoder/wrap-k30/C5-preconditions corrections; wave-81: nominal-DP/depth_offset/filler-known/payload-uncalled/mode3-union/section-null/same_spec-ten/wrap-size_t/C5-pred0 corrections; wave-82: split-return/depth-mismatch/filler-seeding/shift/payload-alpha/mode3-preempt/inherit-inert/wrap-magnitude/C5-partner-unknown corrections; wave-83: split-gate/depth-primary/filler-kind/shift-guard/payload-underflow/c4-mask/arith-order/inherit-observable/warmup-validate/rice-mean-k/probe-ring/c5-reach corrections; wave-84: pin-gate/depth-decoder/gain-inert/mode3-gates/filler-oob/shift63/c4-caller/payload-reach/maxz-dead/bundled-unreach/inherit-qualify/coeffs-kind2/rice-count/probe-harmless/c5-unknown corrections; wave-85: header-asof/depth-signed/gain-consume/mode3-n/filler-alias/primary-literal/shift-acc/c4-lane/payload-complete/preempt-int64min/bundled-rice-reach/inherit-live/coeffs-validate/rice-accum/probe-scope/c5-lambda corrections; wave-86: int64min-order/depth-retained/mode3-allowarith/dp-swapped/payload-alpha-cond/inherit-source/probe-shift corrections; wave-87: int64min-qualifiers/bundled-reach/depth-consumer/comparison-count/dp-swapped-gates/g4g5-enforcement corrections; wave-88: bundled-inherit-bypass/depth-decoder/charged-selection/rice-decoder-bounds/dp-inherit-asymmetry/frame-order corrections; wave-89: bundled-gates/decoder-count/charged-ue/k-conditions/dp-no-inherit/admission-citation/ties/decoder-unemitted/prev-lpc corrections; wave-90: mode3-post-split/bundled-gates/depth-submode/charged-abandonment/mode3-payload/rice-tie/decoder-unemitted/dp-gates/dp-count/prev-lpc corrections; wave-91: mode3-caller/allow-arith-vacuous/dp-depth/byte-limit/ties/decoder-unemitted/dp-retained/prev-lpc corrections; wave-92: allow-arith-conjunct/done-flag-single-call/bundled-payload-limit-underflow/mode3-submode1-check/citation corrections; wave-93: done-flag-gates/bundled-reoffer/payload-limit-window/limit-check-semantics/heuristic-limits/sparse-inner-cites/prev-lpc-mirror corrections; wave-94: done-gate-structure/payload-header-undercount/fix-shape-non-equivalence/arith-limiter/finish-bits/charged-selection/sparse-conjuncts/prev-lpc-fallbacks corrections; wave-95: prev-lpc-default-cite/saturate-qualifier/method-bits-cite/allow-dp-modes/kind6-flag-clear corrections; wave-96: prev-lpc-root/saturate-no-fire/header-base/allow-dp-split/kind6-left-right corrections; wave-97: allow-dp-mode5/prev-lpc corrections, owner decision still open): "lower bound" = frozen-
   incumbent leaf accounting only, not whole-file;
   entropy_effort=5, try_bundled=true; exact input-
   hash format, expected hashes owed before compile;
   kind-3 coverage unknown; execution gated on
   recorded held-out 33/33, not run, probe never
   compiled). The -0.179% all-leaf screening figure is not the gate quantity; do not quote it as expected
   gain (form 1 is D7, not inheritance).
3. **AI union-aware h48 corpus-449** (pre-registered WAVE21;
   freeze + wave-25 §9 + wave-26 §9.7 + wave-27 §9.8 +
   wave-30 §9.9 guard contract + wave-32 §9.10 R7/R8 pins +
   wave-33 §9.11 cross correction + wave-34 §9.12 I6-blocker
   pins + wave-35 §9.13 authoring-readiness pins +
   wave-36 §9.14-9.15 pins + wave-37 §9.16 authoring-surface
   pins + wave-38 §9.17 I1/I3/I2 surface/blockers + wave-39 §9.18 manifest-writer surface/assignment landed,
   class-(A) R7/helpers/I6 authored inert uncompiled
   (wave 37); ai449_rows.hpp inert (syntax-checked wave 38;
   wave-39 edits syntax-check DEFERRED/uncompiled);
   ai449_gate.hpp canonical-JSON writer surface authored
   inert wave 39 (§9.18), syntax check DEFERRED/UNCOMPILED
   (WAVE39/40_AUDIT); wave-40 §9.19 access-log spec is
   docs-only, routine not authored; wave-41 §9.20
   registrar/hardening/leaf_id pins docs-only (§9.18.2
   pin/sentinel assignment superseded by §9.20
   registrar split; wave-42 §9.21 read-surface/
   sealed-hash/ordering pins, wave-43 §9.22 parser/sealed/residual/re-pin pins, wave-44 §9.23 argv/inputs/directory/synthetic pins, wave-45 §9.24 executor/invocations-form/meta_context/capture-seq pins, wave-46 §9.25 manifest/env/parent/capture pins, wave-47 §9.26 blocking-surface/env-supersession pins, wave-48 §9.27 flag/mode grammar pins, wave-49 §9.28 deferred-slot closures/corrections, wave-50 §9.29 authoring-surface pins, wave-51 §9.30 contradiction/interior pins, wave-52 §9.31 interior enumeration, wave-53 §9.32 sealed/role/parent pins, wave-54 §9.33 corrections/recovery/identity pins, wave-55 §9.34 per-INV table, wave-57 §9.35 corrections/read-verify classes, wave-58 §9.36 identity/R-V/executor corrections, wave-59 §9.37 identity/parser/failure corrections, wave-60 §9.38 corrections/identity/parser/trace/failure completion, wave-61 §9.39 corrections/identity/access-chain/parser/trace/failure/snapshot completion, wave-62 §9.40 corrections/access/parser/trace/failure/snapshot completion, wave-63 §9.41 corrections/access/trace/failure/snapshot completion, wave-64 §9.42 corrections/partial-completion/full-blocker restatement, wave-65 §9.43 corrections/crash-intervening/writer-trace scope, wave-66 §9.44 corrections, wave-67 §9.45 corrections, wave-68 §9.46 corrections, wave-69 §9.47 corrections, wave-70 §9.48 corrections, wave-71 §9.49 corrections, wave-72 §9.50 corrections, wave-73 §9.51 corrections, wave-74 §9.52 corrections, wave-75 §9.53 corrections, wave-76 §9.54 corrections, wave-77 §9.55 corrections, wave-78 §9.56 corrections, wave-79 §9.57 corrections, wave-80 §9.58 corrections, wave-81 §9.59 corrections, wave-82 §9.60 corrections, wave-83 §9.61 corrections, wave-84 §9.62 corrections, wave-85 §9.63 corrections, wave-86 §9.64 corrections, wave-87 §9.65 corrections, wave-88 §9.66 corrections, wave-89 §9.67 corrections, wave-90 §9.68 corrections, wave-91 §9.69 corrections, wave-92 §9.70 corrections, wave-93 §9.71 corrections, wave-94 §9.72 corrections, wave-95 §9.73 corrections, wave-96 §9.74 corrections, wave-97 §9.75 corrections; corpus-449 untrained; B1-B3 blocked; no parser/trace smoke has run (canonical hash vectors excepted); remaining B1-B3/§9.18.3(a)/I2-flags/threads); no
   link/smoke for any of these; sole includer of ai449_gate/dump.hpp
   tools/ai_incumbent_parity.cpp; ai449_rows.hpp has no includer (wave 37,
   uncompiled, not in CMake),
   docs/AI_CORPUS449_FREEZE.md; I1-I6 completion owed
   (R7 header/helpers/I6 authored inert wave 37, codec.cpp
   hook + smokes RAM-gated, R8 validator core done wave 32,
   §9.10-9.75 pins incl. dump decode_index/channels;
   §9.18 resolves §9.17 item 3 except §9.18.3, §9.19
   resolves §9.18.3(b) as spec only, §9.20 resolves
   §9.19.5(i)-(iii) as pins only, §9.18.3(a)
   and §9.17 blockers stand (§9.18.3(c)/(d) resolved
   §9.24 wave 45); RAM-safe slot owes
   gate+rows syntax checks, access-log routine,
   registrar, §9.18.1 hardening, leaf_id tightening,
   §9.21 parser), dumps blocked B1-B3 + §9.42-§9.75 still-blocked list +
   §9.18.3(a) + §9.17 blockers): before D7+D4.
4. **D7+D4 S0-S6** (D4 stage-0 inside, at S3 exit, after
   the AI corpus-449 gate — wave-30 decision), then **D5
   pitch-neighbour** (design + wave-25 §12 + wave-26 §12.9 + wave-27 §12.10 picker pre-registration, docs/D5_DESIGN.md), gates per WAVE22.
5. **F7/F1 screen** (parameter import landed wave 30,
   reconciled WAVE19 as amended by WAVE22, kinds 3+5 only):
   generic prior-art check + manifest verification done
   (wave 32, not a legal FTO opinion); §2.7f closed waves 38-42 (core, forced/global-alpha, nested-arm, inheritance two-pass, wave-42 accounting scope; arm/best-arm rules are the decision surface, forced/global-alpha/nested/D_bits diagnostics report-only); §2.7g dump identity partially frozen wave 42; wave-43 item-9/header/eligibility/exact-forcing reconciliation; wave-44 §2.9 + wave-45 §2.10 + wave-46 §2.11 + wave-47 §2.12 + wave-48 §2.13 + wave-49 §2.14 + wave-50 §2.15 + wave-51 §2.16 + wave-52 §2.17 + wave-53 §2.18 mechanics/layout pins + wave-54 §2.19 independent check + wave-55 §2.20 residual interiors + wave-57 §2.21 corrections + wave-58 §2.22 pins + wave-59 §2.23 + wave-60 §2.24 + wave-61 §2.25 + wave-62 §2.26 + wave-63 §2.27 + wave-64 §2.28 + wave-65 §2.29 + wave-66 §2.30 + wave-67 §2.31 + wave-68 §2.32 + wave-69 §2.33 + wave-70 §2.34 + wave-71 §2.35 + wave-72 §2.36 + wave-73 §2.37 + wave-74 §2.38 + wave-75 §2.39 + wave-76 §2.40 + wave-77 §2.41 + wave-78 §2.42 + wave-79 §2.43 + wave-80 §2.44 + wave-81 §2.45 + wave-82 §2.46 + wave-83 §2.47 + wave-84 §2.48 + wave-85 §2.49 + wave-86 §2.50 corrections/pins + wave-87 §2.51 + wave-88 §2.52 + wave-89 §2.53 + wave-90 §2.54 + wave-91 §2.55 + wave-92 §2.56 + wave-93 §2.57 + wave-94 §2.58 + wave-95 §2.59 + wave-96 §2.60 + wave-97 §2.61 (layout NOT discharged; independent check OWED, §2.18 as amended by §2.20-§2.61 against §2.9-§2.61/§3/§4/code/corpus manifests/competitors JSON/schemas (§2.11.2/§2.11.6)) (owner b/d/e/h unchanged; DP verification spec executable not run; probe does not exist); freeze remaining §2.7a + owner §2.7b/d/e/h open
   (b/d/e/h owner items, part-frozen waves 33-34; no values invented),
   then dump calibration after D5 verdict, screen, verdict;
   E2 S7 waits for the screen verdict, not the import
   (wave-30 queue decision).
6. **E2 order-33 S7-S10** after D5 and F7/F1 verdicts
   (consolidation docs/E2_DESIGN.md; G5 partial freeze
   wave-25 + §8 items 10-11 matrix/parity wave-26 and
   pre-S8 freezes wave-27; S7 = plumbing + pin/state +
   done-flag/DP recording, S10 deferrals remain;
   sequencing item 11 -> F7 import (landed) -> F7/F1 screen
   verdict -> S7 -> S8 -> S9 -> S10). E3/E10, E11-E13, search-slope:
   deferred, unscheduled.
7. **Corpus scale** continues (449 licence-verified tracks at
   round 10; continuous, not sequenced after E2): every
   AI/table/template result is data-bound. Pool revisits
   only as carrier for a passing asset or on same-album/full-track
   evidence (closed negative to N=141; excerpt
   same-album already charged-negative). Component
   decomposition templates/VQ/NMF negative;
   bar-template (kind 7) + B12 lanes shipped e>=8
   exact-admission; B12 section-copy full-track
   measurement owed (population/effort/gate not yet
   pre-registered, no full-track ratio claimed, no queue
   position until pre-registered).

### Discipline carried forward

Exact admission against the final incumbent (never pre-final);
screening percentages are upper bounds calibrated by D1's
-0.177% -> -0.0132% shrink; gates 0.1% continue / 0.25%
integrate / 0.02% whole-file kill for additive lanes; real
licence-verified data only; model/template/codebook bytes
charged; decode cost declared per lane; main only; no
release/tag without Greg's explicit permission; CI claimed
green only on exact-head workflow conclusion of success.
