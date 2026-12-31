# Wave211 Track5 — Brainstorm round 7: original compression leads (scratch only)

No repo modification/commits/heavy compute. Nothing run; no gain claimed.
Context as tasked: held-out 33/33 = 90,411,667 B, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG max, NOT SOTA. Kill gate
throughout: **<0.02% = saving < ceil(0.0002·D)**, D = summed incumbent
bytes on the test population; at held-out scale **18,083 B**
(0.05% = 45,206 B, 0.10% = 90,412 B, ceil arithmetic).
All upper bounds below are labelled priors/scenario arithmetic, not
measurements. Screens use real licence-verified data only (corpus-449
validation-87 excerpts preferred; frozen-33 only as confirmation, since
it has served many decisions). Synthetic PCM only for plumbing tests,
never in a gate population.

## Excluded as already queued/closed (checked vs wave210 t5/t1, round 6)

form-2, D7+D4, D5, E2, F7/F1, G1 distribution-MLP, G2 hyperprior,
G3 frame DP, G4 surrogate search, G5 coefficient lattice, G6 forensic
grid, G7 wavelet, G8 partial tracks, G9 conditional sign, G10 residual
reordering, pool/component/B12 section-copy, D1 non-causal FIR, CTW,
stereo rotation, standalone MLP/GRU, Mode-3/h48 (integrated). Every
lead below is outside that set and outside the incumbent stack (OLS
LPC, cross-FIR, NLMS/sign-sign cascade, pitch+LPC, wasted-bits,
Rice+bitplane ICM/ISSE/local-max/cross stack, exact-size portfolio,
C4/C5/C8 DP, sparse-PCM, MDL synth, B14).

Ranking criterion: expected value net of falsification cost, decode
cost, syntax/leakage risk.

---

## H1 (rank 1). Predictive coding of leaf side-information across segments

**Mechanism.** Audit first, then code: every per-segment parameter the
decoder needs (LPC coefficients, leaf/mode choice, Rice/entropy
parameters, pitch period/gain, wasted-bits count) is currently charged
some number of bits — measure exactly how many, per parameter class,
in existing held-out files. Then replace fixed-width (or weakly
contextual) parameter coding with decoder-derivable prediction:
coefficient deltas from the previous segment's coefficients (same
channel, and cross-channel), entropy-coded with a small adaptive model
conditioned on delta magnitude class; mode sequence arithmetic-coded
conditioned on previous mode; optionally a per-track coefficient
codebook (transmitted, charged) + indices, exact-size choice among
{incumbent, delta, codebook} per track. Zero new syntax if the rule is
fixed; 1 bit/track if exact-size choice is signalled.

**Why it could beat incumbent.** Portfolio/DP leaves multiply segment
count and parameter diversity; parameter streams are temporally smooth
(same instrument/room across adjacent segments) even when residuals
are not. This attacks bytes no residual-side idea can reach, and is
orthogonal to every queued item (they all change residuals or search).

**Upper bound (scenario arithmetic).** Saving ≤ total side-info bytes
S. Held-out ≈36.8M samples/channel (wave210 shapes). If mean segment
were 4,096 samples ⇒ ~9,000 segments/channel; at a hypothetical
16–48 B parameters/segment/channel, S ≈ 0.29–0.86 MB (0.3–1.0% of
file); delta/context coding recovering 25–50% of S ⇒ **0.08–0.5%**.
If the audit finds S < 36 kB total, the idea is dead on arrival —
that is the point of auditing first. Prior: 0.02–0.2%.

**Cost.** Decode ~0 MACs/sample (parameter arithmetic decode is
per-segment). Encode: one extra exact-size pass over parameter
streams, negligible vs incumbent search.

**Kill gate / cheap falsification.** Step 0 (hours, parse-only, real
files): instrument a scratch parser over existing held-out `.fls`
files; report S by class. **Kill H1 if S < 72,332 B** (even 25%
recovery then misses 18,083 B — bound stated before looking).
Step 1: offline re-encode of the extracted parameter streams from
validation-87 encodes with delta+context coding, exact charged bytes
incl. any codebook; kill if saving rate <0.02% of validation incumbent
bytes; advance to frozen-33 confirmation only at ≥0.05% screen rate.
Constants (context classes, adaptation rates) frozen on train split
before validation look.

**Risks/leakage.** Incumbent may already delta-code (audit reveals;
then H1 closes cheaply — a good outcome). Parser must not misattribute
payload bytes as side-info: cross-check parsed totals = file sizes
exactly, per file, or the audit is void.

## H2 (rank 2). Causal mixture-of-experts prediction (per-sample gating)

**Mechanism.** Incumbent portfolio picks one leaf per segment. Instead
run K existing experts in parallel (e.g. OLS-LPC, pitch+LPC, cross-FIR,
NLMS cascade) and predict with a convex combination whose weights are
a decoder-derivable function of each expert's trailing residual energy
(exponentially weighted, fixed or per-segment-signalled decay/temperature,
2–4 bits/segment). Weights update per sample or per 16-sample block;
all experts update on the true decoded signal, so decoder replicates
exactly. Residual = x − Σ w_k·pred_k, integer rounding rule frozen.

**Why it could beat incumbent.** Regime switches inside a segment
(note onsets, drum hits over sustained pad, vocal entry) force the
single-leaf choice to compromise; trailing-error gating tracks the
locally-best expert at sub-segment timescale with almost no side
information. Distinct from Mode-3/h48 (entropy-side) and G4 (search).

**Upper bound (prior).** Oracle per-sample best-expert is the ceiling;
realistic causal gating captures a fraction. If experts disagree
materially on 10–30% of samples with 5–15% residual-energy advantage
there, entropy saving plausibly **0.05–0.3%**; near-zero on stationary
material. Prior: 0.03–0.25%.

**Cost.** Decode: sum of expert costs, order 50–150 MACs/sample
(labelled estimate; at 48 kHz stereo ≈ 5–15M MAC/s, realtime-trivial,
but must be audited against player budget). Encode: experts already
evaluated by portfolio search; gating simulation adds ~1 pass.

**Kill gate / cheap falsification.** Needs per-expert prediction dumps
(same dump family as ai449; if unavailable, scratch-instrument encoder
on validation excerpts only). Step 0 oracle bound: per-sample
best-expert residual entropy (incumbent entropy proxy, exact charged
gate bits = 0 for the bound) vs best single leaf, on validation-87
excerpts. **Kill if oracle saving <0.04%** (causal gating cannot beat
the oracle; 2× margin over kill gate). Step 1: causal trailing-energy
gate, constants frozen from train; kill if <0.02% rate on validation;
≥0.05% to confirm on frozen-33.

**Risks/leakage.** Expert dumps must be from the exact incumbent pin;
gate constants tuned on validation would leak — train-only tuning,
one validation look. Integer rounding/weight quantisation must be
bit-exact decoder-replicable (fixed-point spec before any test).

## H3 (rank 3). Time-varying predictor: backward-adaptive refinement of transmitted LPC

**Mechanism.** Two variants, one harness. (A) Transmit segment LPC as
now, then decoder adapts coefficients per sample/block from decoded
residuals (normalised LMS-style update with per-segment signalled
step size, 2–3 bits, exact-size choice incl. step=0 = incumbent).
(B) Transmit two coefficient sets (segment start/end) and interpolate
in a stable parameter domain (reflection/LSF) across the segment.
Variant A preferred: half the side-info of B, adaptation is
decoder-derivable.

**Why it could beat incumbent.** Fixed coefficients assume stationarity
inside the segment; vibrato, tremolo, filter sweeps, crescendi violate
it. NLMS cascade is a separate leaf, not a refinement of the OLS leaf;
H3 combines OLS initialisation (good start) with tracking (good
continuation), which neither leaf does alone.

**Upper bound (prior).** Bounded by within-segment nonstationarity
regret. Plausibly **0.02–0.15%** overall, concentrated in expressive/
modulated slices; zero on stationary material by exact-size fallback.

**Cost.** Decode: coefficient update ≈ order-p MACs/sample on top of
prediction (p = LPC order; labelled estimate +16–64 MACs/sample), or
block-update every 16 samples to cut it ~16×. Encode: simulate
adaptation during search (one pass/segment/step-size candidate).

**Kill gate / cheap falsification.** Offline simulation on real
validation excerpts: take incumbent segment coefficients + PCM,
simulate variant A for a frozen step-size grid, score residuals with
incumbent entropy proxy, charge step-size bits, exact-size vs step=0.
Kill if saving <0.02% rate on validation; advance ≥0.05%. No training
data, no fitted constants beyond the frozen grid (grid chosen on
train excerpts).

**Risks/leakage.** Adaptation instability on transients (mitigated by
exact-size fallback per segment — worst case is incumbent bytes +
step bits, charged). Fixed-point update rule must be specified before
testing; float simulation results do not transfer automatically.

## H4 (rank 4). Sparse long-lag tap predictor (early-reflection / delay taps)

**Mechanism.** Add a leaf: prediction from a small set (≤8–16) of
non-contiguous long lags (up to ~50 ms) with quantized coefficients,
lags chosen by encoder search over autocorrelation/cross-correlation
peaks of the segment (same channel and cross-channel), lags+coefficients
transmitted and charged, optionally combined with short LPC (residual
of LPC predicted by sparse taps, or joint). Exact-size portfolio entry.

**Why it could beat incumbent.** Pitch+LPC covers one period; cross-FIR
covers short inter-channel lags. Studio delay effects, chorus, slapback,
room early reflections and repeated rhythmic patterns create sparse
long-lag structure neither reaches. This is within-segment prediction,
not component/pool reuse (closed) and not B12 copy.

**Upper bound (prior).** Slice-dependent: near-zero on dry material,
potentially 0.5–2% on delay/reverb-heavy slices; diluted overall
**0.02–0.2%** if such slices are ≥10% of corpus. Unknown slice share
is exactly what the screen measures.

**Cost.** Decode: ≤16 MACs/sample. Encode: peak search per segment
(autocorrelation already computed for pitch/LPC in some form; greedy
tap selection with exact-size rescoring, bounded candidates frozen).

**Kill gate / cheap falsification.** Offline on validation excerpts:
from incumbent LPC residuals, greedy-select ≤8 long lags (≥256 samples)
per segment by residual-energy reduction, quantize coefficients,
charge lag+coefficient bits at frozen widths, score with entropy
proxy. Kill if net saving <0.02% rate; also report slice distribution
— a pass driven by one track is a slice result, not a general one,
and needs a second population before integration.

**Risks/leakage.** Greedy selection overfitting segment noise: charged
side-info + exact-size fallback bound the loss; screen population
must not be used to tune lag-count/width constants (train only).

## H5 (rank 5). Entropy-state inheritance + flush carry across segments

**Mechanism.** Within a frame, segments currently presumably start
entropy coding from reset context counts and flush/align the coder
per segment. Change to: context counts inherited from previous segment
(decoder-derivable, optionally decayed by a fixed factor), arithmetic/
ANS state carried across segment boundaries, 1 bit/segment exact-size
choice {reset, inherit}. Frame boundaries still reset (seek preserved).

**Why it could beat incumbent.** Adaptation transient is paid per
segment per context; with many contexts and short segments the
transient is pure overhead, and adjacent segments usually share
statistics. Flush/alignment padding is similarly per-segment waste.
Orthogonal to G1/G2 (no model, no transmitted correction).

**Upper bound (scenario arithmetic).** Saving ≤ (transient regret +
flush bytes). If ~9,000 segments/channel (H1 scenario) and regret+
flush were 2–8 B/segment/channel, saving = 36–144 kB = **0.04–0.16%**.
If segments are long or contexts few, ≈0. Prior: 0–0.1%, audit decides.

**Cost.** Decode ~0 MACs/sample; segments within a frame become
sequentially dependent (already true for prediction history in most
designs — must verify seek granularity claim unchanged: frame-level
seek unaffected). Encode negligible.

**Kill gate / cheap falsification.** Step 0 audit on real files/code:
count segments, flush/alignment bytes per segment, context count and
reset policy. **Kill if total flush bytes + upper-bound transient
(contexts × segments × 1 bit, generous) < 18,083 B** at held-out
scale. Step 1: replay entropy coding of validation residuals with
inheritance vs reset, exact bytes; kill <0.02% rate.

**Risks/leakage.** If incumbent already inherits, closes at audit.
Error-propagation/seek semantics must be re-stated in format docs if
adopted; checkpoint/resume manifest must bind the inheritance flag.

## H6 (rank 6). Decoder-known residual conditioning: range truncation + predicted-value context

**Mechanism.** Two zero-side-bit entropy refinements. (A) Range-aware
coding: residual feasibility interval is known to decoder
([−2^(b−1), 2^(b−1)−1] − pred, tightened by wasted-bits); truncate/
renormalise the coded distribution to the feasible interval instead of
spending probability mass on impossible values. (B) Add context
feature buckets from predicted value/slope (|pred| class, sign of
slope) to the bitplane/Rice context — residual statistics near peaks
(limiter-shaped) differ from those near zero crossings.

**Why it could beat incumbent.** ICM/ISSE contexts are residual-history
based; the feasible-range constraint and pred-magnitude conditioning
are information the decoder already has that a history-only context
cannot represent, concentrated exactly on loud/clipped material where
residuals are largest.

**Upper bound (prior).** (A) is bounded by probability mass currently
assigned to infeasible values — measurable exactly in replay;
plausibly 0.01–0.08% on loud slices, less overall. (B) 0.01–0.06%.
Combined prior **0.02–0.1%**, cheapest decode on this list.

**Cost.** Decode: table/bucket lookup, ~1–3 ops/sample, no MACs of
consequence. Encode: same conditioning in existing entropy pass.
Syntax: none if fixed rule; context-table size grows (decoder memory,
audited).

**Kill gate / cheap falsification.** Replay validation residual+pred
dumps through incumbent entropy model with/without (A) and (B),
exact ideal-codelength difference (then exact bytes for survivors).
Kill each sub-variant independently if <0.02% rate; do not bundle a
failing variant with a passing one. Bucket boundaries frozen from
train dumps.

**Risks/leakage.** Dump prerequisite (pred per sample). Context
fragmentation: more contexts ⇒ slower adaptation; replay must use the
real adaptive coder, not static conditional entropy, or the screen
overstates. (A) must handle wasted-bits/shift interaction exactly.

## H7 (rank 7). Monotone warp predictor (limiter/saturation-aware)

**Mechanism.** Leaf variant: pred' = warp(pred) where warp is a
monotone piecewise-linear function (few knots, or 2-parameter family:
threshold + slope beyond it), parameters per segment transmitted and
charged, exact-size choice incl. identity warp. Residual = x − warp(pred).

**Why it could beat incumbent.** Mastering limiters, tape/console
saturation and soft clipping make the true conditional mean a
compressed function of the linear prediction; a linear predictor
systematically overshoots near peaks. No incumbent leaf models a
static output nonlinearity.

**Upper bound (prior).** Concentrated on loud/limited slices:
0.1–0.5% there, **0.01–0.08%** overall depending on slice share.
Overlaps H6(B) partially (both exploit peak behaviour) — test H6
first; H7 only on residual gain after H6, or vice versa, never sum
both priors.

**Cost.** Decode: 1 table lookup + interpolation ≈2 MACs/sample.
Encode: fit warp per segment from (pred, x) pairs, exact-size rescore.

**Kill gate / cheap falsification.** From validation pred/residual
dumps: fit frozen-family warp per segment on the segment itself
(parameters charged), score exact entropy proxy vs identity. Kill if
<0.02% rate. Fitting on the scored segment is legitimate here only
because parameters are charged and exact-size fallback applies —
state this in the registration to avoid leakage confusion.

**Risks/leakage.** Warp + coefficient joint search could creep into
G5 territory; keep warp family frozen and small. Slice-share risk as
H4.

## H8 (rank 8). Inter-channel long/fractional delay alignment leaf

**Mechanism.** Per segment, search integer delay (±~1,024 samples) plus
fractional refinement (short interpolation filter, coefficients
transmitted/charged) aligning one channel to the other before
cross-prediction/decorrelation; exact-size portfolio entry, delay=0 =
incumbent.

**Why it could beat incumbent.** Spaced-microphone stereo, Haas/delay
effects and dual-mono-with-delay put the inter-channel relation at
lags beyond cross-FIR order, and fractional offsets smear it across
taps. Alignment concentrates it into few taps.

**Upper bound (prior).** Binary/slice: large on affected material,
zero elsewhere; overall **0–0.1%**, unknown slice share. Ranked below
H4 because H4's same-channel taps partially capture delay effects and
H8 needs stereo-specific plumbing.

**Cost.** Decode: delay line + ≤8-tap interpolation ≈8 MACs/sample on
one channel. Encode: cross-correlation peak search per segment
(bounded, frozen range).

**Kill gate / cheap falsification.** Screen on validation stereo
excerpts: per-segment cross-correlation peak lag distribution +
offline aligned cross-prediction residual score, charged parameters.
**Kill if <5% of segments show a dominant off-zero lag peak** (slice
too small to reach 0.02% overall under any plausible per-segment
gain — bound arithmetic stated at registration) or if net saving
<0.02% rate.

**Risks/leakage.** Mono/dual-mono exact cases may already be handled
by decorrelation (screen reveals). Fractional-delay filter must be
integer-exact specified.

## H9 (rank 9). Exact-pattern segment modes

**Mechanism.** Detector + modes for segments where a channel (or side
channel) is exactly: constant, linear ramp, period-2/3 repetition,
exactly equal/negated/scaled copy of the other channel, or exact
arithmetic progression after wasted-bits shift. Mode + parameters
transmitted, charged; exact-size fallback.

**Why it could beat incumbent.** Fades, generated tones, dual-mono
passages, silence-adjacent beds: entropy coding of near-zero residuals
still costs ~1 bit/sample class overhead; exact modes cost ~0.
Sparse-PCM/MDL-synth cover some of this — H9 is only the residual
exact-pattern set they miss, which the audit must establish.

**Upper bound (prior).** Audit-bounded: (pattern samples × current
coded bits/sample). Prior **0–0.05%**; likely slice-only.

**Cost.** Decode ~0. Encode: linear scan detectors.

**Kill gate / cheap falsification.** Pure PCM scan of validation
excerpts (real data, light): count maximal exact-pattern runs
≥256 samples by type; upper-bound saving = runs' samples × 1 bit
(generous) scaled to held-out. **Kill if bound <18,083 B equivalent
rate** before building anything.

**Risks/leakage.** Duplicate-of-incumbent risk highest here; audit
must compare against what sparse-PCM/MDL already capture on the same
runs, not against raw PCM.

---

## Sequencing recommendation

1. **Audits first (H1 step 0, H5 step 0, H9 scan)** — parse/scan only,
   hours each, each can kill or size its idea exactly. No queue
   displacement; run in light slots alongside form-2.
2. **Dump-dependent screens (H2 oracle, H6 replay, H7)** — share one
   pred/residual/expert dump harness; build it once when ai449 dump
   blockers (B1–B3/I1–I6) are being addressed anyway. H2 oracle is the
   highest-information single screen on this list.
3. **Simulation screens (H3, H4, H8)** — offline, validation-only,
   after audits; each independent, cheapest-first H3 → H4 → H8.
4. Nothing here pre-empts form-2 → ai449 → D7+D4; survivors join the
   queue behind them unless an audit shows ≥0.1% at near-zero decode
   cost (H1/H5/H6 candidates), which would justify Greg re-sequencing.
   No format revision is required by H1/H5/H6/H9 as specified;
   H2/H3/H4/H7/H8 are new leaves (syntax codepoint question = Greg/
   format decision at integration time, not at screen time).

## Summary (ranked)

| Rank | Lead | Prior | Decode | First test |
|---|---|---|---|---|
| 1 | H1 side-info predictive coding | 0.02–0.2% | ~0 | parse audit, kill if S<72,332 B |
| 2 | H2 causal mixture-of-experts | 0.03–0.25% | 50–150 MAC/s | oracle bound, kill <0.04% |
| 3 | H3 backward-adaptive LPC refinement | 0.02–0.15% | +p MAC/s | offline simulation |
| 4 | H4 sparse long-lag taps | 0.02–0.2% | ≤16 MAC/s | greedy offline screen |
| 5 | H5 entropy-state inheritance/flush | 0–0.1% | ~0 | audit, bound vs 18,083 B |
| 6 | H6 range-truncation + pred context | 0.02–0.1% | ~0 | entropy replay |
| 7 | H7 monotone warp predictor | 0.01–0.08% | ~2 MAC/s | dump fit screen |
| 8 | H8 inter-channel delay alignment | 0–0.1% | ~8 MAC/s | lag-peak screen |
| 9 | H9 exact-pattern modes | 0–0.05% | ~0 | PCM scan bound |

All kill gates <0.02% (18,083 B held-out scale) as specified per lead;
priors are estimates, not measurements; nothing run, nothing landed.
