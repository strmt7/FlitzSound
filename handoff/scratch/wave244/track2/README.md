# Wave244 Track2 — H39 preregistration: MAP changepoint segment-age significance-density context lane

Scratch only (`~/workspace/flitzsound-work/wave244/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H39 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H38
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **explicit regime-age inference over the plane-start
significance-density sequence, as an entropy context** — at the
start of plane `j` the decoder already knows, for every sample in
the leaf, whether a higher plane bit was 1 (the plane-start
significance snapshot `S`). H39 groups the leaf into frozen
16-sample blocks, takes each block's significant-sample count
`y_b`, and runs a frozen max-plus (MAP/Viterbi) changepoint
dynamic program over the block sequence `y_0, y_1, …` in block
order: hypotheses are regime ages `r` (blocks since the last
changepoint), scored by exact-integer Beta-binomial predictive
log-likelihoods plus a frozen hazard penalty. Before block `b`,
the MAP age `r*` and its regime's sufficient statistics give a
predictive significance density `p̂ = (s*+1)/(n*+2)`, bucketed
into 8 frozen classes; the incumbent primary bitplane context key
for **significance bits only** in block `b` is augmented with
that class. Predictor, cascade, segmentation, residual values,
residual order, plane order, refinement-bit and sign-bit coding
are untouched. No transmitted parameters, no learned weights, no
training, no reordering, no new predictor. The signal is
plane-major-native: it uses only higher-plane snapshot
information and earlier blocks of the same snapshot — no future
sample values, no full previous residual, no
reconstructed-signal feature. The window over which density is
estimated is not fixed and does not decay exponentially: it is
the inferred current regime, reset at inferred changepoints.

It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a two-phase bitplane scan (H25),
not a decorrelation trajectory (H26), not a zero-run token lane
(H27), not a frequency-warped basis (H28), not a median clamp
(H29), not a pole-zero/ARMA section (H30), not a quadrature
cross-channel basis (H31), not a modulated delay (H32), not a
fractional-difference kernel (H33), not a morphological
envelope-centre pull (H34), not a suffix-sort residual
permutation (H35), not a recursive conditional-variance state
(H36), not a plane-start distance-transform context (H37), and
not a dyadic interval set-partitioning significance tree (H38).

## 0. Duplication check (H1–H38 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track2`
READMEs, `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H39 absent before this track, 0 hits), the consolidated H1–H37
list in `wave243/track2/README.md` §0 plus its H38 title, topic
files `~/memory/topics/flitzsound*.md`, repo `docs/*.md` (incl.
the B/C/D/E brainstorm headings in `docs/EXTREME.md`), and
keyword grep over prior `wave*/track*/*.md` bounded to waves
≤243 so later waves cannot rot the check. Lane names extracted:

- H1 side-info predictive coding across segments (undecided).
- H2 causal mixture-of-experts per-sample gating.
- H3 backward-adaptive LPC refinement (time-varying predictor).
- H4 sparse long-lag taps (early-reflection/delay taps).
- H5 entropy-state inheritance + flush carry across segments.
- H6 residual conditioning: range truncation + predicted-value context.
- H7 monotone warp predictor (limiter/saturation-aware).
- H8 inter-channel long/fractional delay alignment leaf.
- H9 exact-pattern segment modes (killed: bound 0 bits, longest run 85 < 256).
- H10 entropy-objective IRLS LPC (not light-feasible; overlaps queued F1).
- H11 arithmetic-payload tail truncation (killed, TierA 55 B exact).
- H12 lag-windowed autocorrelation LPC (killed, r1 = 0.00593%).
- H13 nonlinear sign/envelope taps (undecided, r1 = 0.0767% proxy).
- H14 time-reversed causal leaf.
- H15 fused sign pass conditioned on predictor trajectory.
- H16 frozen population priors cold-start entropy contexts.
- H17 nibble-symbol arithmetic residual lane.
- H18 transmitted mixer-weight menu.
- H19 per-leaf transmitted residual intercept menu.
- H20 per-leaf transmitted cascade stage-order permutation.
- H21 per-leaf transmitted bitplane adaptation-rate menu.
- H22 per-leaf transmitted context-granularity menu.
- H23 per-group max-plane elision in enhanced bitplane leaves.
- H24 cross-band nonlinear harmonic-generation correction.
- H25 two-phase significance/refinement bitplane scan.
- H26 continuous decorrelation-coefficient trajectory k(t).
- H27 zero-run token entropy lane.
- H28 frequency-warped LPC allpass-delay lane.
- H29 median-clamped LPC predictor lane.
- H30 pole-zero ARMA predictor lane (MA taps on past residuals).
- H31 Hilbert quadrature cross-channel predictor lane.
- H32 triangular-LFO modulated-delay predictor lane.
- H33 fractional-difference hyperbolic-tap predictor lane.
- H34 causal morphological opening/closing envelope-centre pull lane.
- H35 Burrows–Wheeler suffix-sort residual permutation entropy lane.
- H36 decoder-derivable log-domain GARCH conditional-variance context lane.
- H37 plane-start significance distance-transform context lane.
- H38 dyadic interval set-partitioning significance-tree entropy lane.

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤243 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H39/wave244-and-later lines filtered out as anti-rot):
"changepoint", "change-point", "run-length posterior",
"bayesian online", "regime-age", "hazard rate", "beta-binomial",
"segment-age", "online changepoint", "run length posterior" —
**zero hits in every searched source** (346 source files +
filtered supervision.log). Low-hit neighbours disclosed, not
hidden, with exact bounded counts: "posterior" 1 hits (B-series
classifier/router segment-type posteriors, not a run-length
posterior); "run-length" 13 hits (zero-run / run-length coding
discussion, H27 neighbourhood); "density" 52 hits (incumbent
density-aware contexts and discussion); "since_sig" 12 hits
(mlp48 feature). Generic "significance" / incumbent
`significant[]` state throughout `docs/FORMAT.md` is the state
H39 reads, not a proposed changepoint functional.

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H39 is not it |
|---|---|---|
| H36 GARCH conditional-variance context | Fixed-coefficient EWMA log-variance state over past residual magnitudes; one exponentially-decaying window, half-life ≈10.7 samples | No residual magnitudes, no EWMA: H39 infers a discrete regime age over 16-sample blocks of the plane-start snapshot, with window = inferred regime (up to 40 blocks = 640 samples), reset discontinuously at inferred changepoints; plane-major-native where a per-residual causal state is not |
| H37 distance-transform context / incumbent density, local-max, mlp48 `since_sig` | Price each candidate bit with geometry of nearest significant sample / fixed local density features | H39's feature is a regime-level density estimate with data-chosen window length and age; two blocks with identical local neighbourhoods but different regime histories (just after a burst onset vs long stable quiet) get different classes. Redundancy of the underlying clustering signal is the modal risk (§4a), not a duplication |
| H38 significance tree | Replaces candidate bits with interval-OR node bits; symbolisation change | Every incumbent symbol is still coded individually in incumbent order; H39 only augments the context key of significance bits. No pruning, no node bits |
| C8 DP-optimal segmentation / incumbent segment tree | DP over segment boundaries for predictor/segmentation choice, charged | H39's DP is inside one leaf's entropy context derivation, per plane, over snapshot block counts; segmentation and prediction untouched, nothing transmitted. "DP" surface shared, disclosed |
| C2 explicit scale-envelope side channel | Transmitted per-segment scale envelope | Nothing transmitted; density is decoder-derived from the snapshot the decoder already holds, per plane rather than per segment |
| H21 adaptation-rate menu / H16 frozen priors / H5 state inheritance | Transmitted adaptation choice / cold-start counts / state carried across segments | No transmitted choice, no prior change, no cross-leaf state; the DP resets every plane of every leaf |
| B1 segment classification posteriors | Classifier/router segment-type posteriors for predictor-family experts | No classifier, no segment type, no predictor choice; a two-parameter (age, count) sufficient-statistic DP over snapshot density only |
| H25 two-phase scan / H35 BWT / C11 reordering | Reorder bits, residuals, or phases | Order of every coded symbol is incumbent; only the significance-bit context key gains one class |
| D4 parity future context / D1 non-causal FIR (rejected) | Future-neighbour entropy contexts / future samples in prediction | No future sample values and no later-block snapshot: block `b`'s class is a function of blocks `< b` of the higher-plane snapshot only. Exact admission is against the final incumbent (the D1 lesson) |
| B10 CTW (below gate) / standalone MLP/GRU/transformer (negatives) | Learned/context-tree probability models | No learned model, no training, no context tree; nine frozen constants (§2) define the whole functional |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; the DP is within one leaf, one plane |
| Fractal/companding, stereo rotation/decorrelation, multi-tap pitch (recorded negatives) | Warps / rotations / cross-channel state | None present; no cross-channel term beyond the incumbent mode-2 cross context, unchanged underneath |

Incumbent grounding (from `docs/FORMAT.md` plane-major
specification and prior track2 designs): zigzag residuals coded
plane by plane MSB-first, samples in order within each plane;
primary contexts key on plane bucket, self/prev/next
significance; second model on previous sample's higher-bit
magnitude bucket; SSE/ISSE, ICM count states, correction +
local-max learned tables, cross context (mode 2), Mode-3/mlp48
union; exact-size portfolio admission with header bits included.
H39 is one more exact-admission candidate inside that portfolio
discipline; it changes neither prediction nor segmentation nor
symbolisation, only the significance-bit context key.

## 1. Observation

Significance density at a plane is regime-like, not merely
locally clustered: a burst, a sustained tonal passage, and a
quiet gap each hold a roughly stable per-plane density for
hundreds of samples, then switch. The incumbent significance
contexts see the immediate neighbourhood (prev/next significance,
local-max, density corrections) and adapt their counts at a
fixed rate through regime switches, so just after a switch the
counts are trained on the previous regime, and in a long stable
regime they cannot distinguish "density 0.02, stable for 500
samples" from "density 0.02, just arrived". An explicit
regime-age posterior — here its MAP point estimate — is the
sufficient statistic for exactly that distinction, and the
plane-start snapshot makes it decoder-derivable at zero
transmitted bits. The honest counter-forces are strong:
incumbent density/local-max contexts and mlp48's `since_sig`
already price much of the same clustering (§4a); augmenting the
key by 8 classes dilutes every significance context's training
data (§4b); only significance bits can gain, refinement and sign
bits cannot (§4c); the MAP point estimate discards posterior
uncertainty exactly at regime switches where it matters most
(§4d); and block quantisation (16 samples, one class per block)
blurs onsets inside a block (§4e). H39's claim is only that exact
admission can measure whether regime-age conditioning beats
context dilution on real residuals. No changepoint trial exists
in the docs.

## 2. H39 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** leaves whose incumbent entropy
   method is enhanced bitplane (mode 1, mode 2, or mode 3 /
   cross / mlp48 union on top, §2.4) with `N ≥ 8192` residuals,
   either channel. Shorter leaves and Rice/arithmetic leaves pay
   nothing and are not offered (context-dilution amortisation /
   no bitplane key to augment). Offered-leaf count, offered
   residual count, and offered byte share `s` are reported as
   part of the result.
2. **Block density sequence (frozen):** coding planes and zigzag
   mapping are incumbent. At each plane `j` from `max_plane`
   down to 0, let `S[i] ∈ {0,1}` be the plane-start significance
   snapshot (some plane `> j` bit of `z[i]` was 1 — exactly the
   incumbent `significant[]` array at that moment, identical at
   encoder and decoder). Blocks are `B = 16` consecutive
   samples, block `b` covering `[16b, min(16b+16, N))`, size
   `m_b ≤ 16`, count `y_b = Σ S[i]` over the block. The DP
   below is recomputed from scratch at every plane; nothing
   carries between planes.
3. **Changepoint DP (frozen, exact integer spec):** hypotheses
   are regime ages `r ∈ {0, …, 40}` (blocks since the last
   changepoint; `r = 40` is a capped age whose statistics cover
   the last 40 blocks, a disclosed approximation). For block
   `b` and age `r ≤ b`, sufficient statistics are
   `s_r = Σ_{b-r≤b'<b} y_{b'}`, `n_r = Σ_{b-r≤b'<b} m_{b'}`
   (prefix sums of the snapshot; `s_0 = n_0 = 0`). Scores
   `w_r` are Q20 log2 weights. Initialisation at `b = 0`:
   `w_0 = 0`, all other ages absent (−∞). Before coding block
   `b`'s significance bits, the MAP age is
   `r* = argmax_r w_r` (ties → smallest `r`), predictive
   density `p̂ = (s_{r*}+1)/(n_{r*}+2)`, and context class
   `c ∈ 0..7` by frozen thresholds
   `p̂ < 1/64, 1/16, 1/8, 1/4, 1/2, 3/4, 7/8` (else `c = 7`),
   compared by exact integer cross-multiplication, never
   floating point. After block `b` is processed (its `y_b` is
   snapshot-known, so encoder and decoder update identically
   regardless of coded bits), scores update max-plus with
   frozen hazard `H = 1/48` per block:
   `w'_{min(r+1,40)} = max over predecessors of
   w_r + log2(1−H) + LL(y_b; s_r, n_r, m_b)`, and
   `w'_0 = max_r w_r + log2(H) + LL(y_b; 0, 0, m_b)`, where
   `LL` is the Beta-binomial predictive log2-likelihood
   `log2[ C(m,y) · B(s+y+1, n−s+m−y+1) / B(s+1, n−s+1) ]`
   computed in Q20 integer arithmetic from the frozen table
   `LOG2_Q20[i] = round(2^20 · log2(i))`, `2 ≤ i ≤ 658`
   (arguments bounded by `n+m+2 ≤ 40·16+16+2 = 658`), via
   `lgamma(k+1) = Σ_{i=2..k} LOG2_Q20[i]`. Frozen constants:
   `log2(H)` Q20 = −5856258, `log2(1−H)` Q20 = −31849
   (checker-verified, including that no `LOG2_Q20[i]` rounding
   is within 0.001 Q20 units of a half-integer, so the table is
   mathematically pinned, not float-implementation-defined).
   The falsifier must pin the generated table's hash before any
   encode and report any mismatch as a spec defect. Scores are
   renormalised by subtracting `max_r w_r` after each block
   (exact, order-preserving) to bound magnitude.
4. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: for every
   **significance bit** (candidate sample, `S[i] = 0`) at plane
   `j` in block `b`, the incumbent primary context key `K` is
   augmented to `(K, c)` with `c` from §2.3. Refinement bits,
   sign bits, second model, SSE/ISSE, ICM, correction/local-max
   tables, cross context, and Mode-3/mlp48 union are unchanged
   and sit on top as incumbent (order is unchanged, so their
   position-aligned contexts remain valid); the augmentation
   applies to the underlying primary key only. The falsifier
   must pin the exact context-key construction against the
   shipped coder before any encode and report any inability to
   separate it as a spec defect, not silently substitute another
   coder. No other change: no adaptation-rate change, no prior
   change, no plane elision, no symbolisation change.
5. **History / boundaries (frozen):** snapshot, DP, and contexts
   are per leaf per plane; nothing crosses leaf, frame, or plane
   boundaries (not H5); frame independence, seeking, and
   streaming decode at leaf granularity are intact (plane-major
   decode already buffers the leaf). Predictor history, warm-up
   counts, and cascade state evolution are incumbent.
6. **Syntax:** 1 selector bit per offered leaf, charged even
   when the incumbent wins. Selector 0 = incumbent leaf
   unchanged. Selector 1 = incumbent predictor fields, cascade
   flags, and entropy header in unchanged form, then the §2.4
   entropy payload. **No transmitted parameters at all** — no
   hazard, no block size, no age cap, no threshold table; every
   constant in §2.2–2.4 is frozen in the format. If ever landed:
   new must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest must bind the
   trial flag.
7. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.4 applied to the incumbent residuals.
   No hazard variants, no block-size variants, no age-cap or
   threshold variants, no full-posterior variant, no incumbent
   refit, no second candidate. Admission by the rule above. No
   parameter may change after seeing any partial number.
8. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: empirical significance-bit rate by class `c`
   on offered leaves (if the rate is not monotone increasing in
   `c`, the mechanism story is wrong even if the number
   passes); (ii) win-rate and saving split by incumbent mode
   (1 vs 2 vs 3 — the §4a redundancy population); (iii)
   16-bit/24-bit slices; (iv) per-file win concentration
   (top-file share of total saving); (v) win-rate by `N` bucket
   (context-dilution check); (vi) MAP-age distribution and
   inferred changepoints per leaf (if `r*` is almost always at
   the 40 cap or almost always 0, the DP is degenerate as
   registered); (vii) significance-bit share of offered payload
   (the winnable ceiling, §3).

**Decoder determinism:** integer-only, no floating point; the
class sequence is an exact function of `N` and the per-plane
snapshot `S` (checker-verified on synthetic snapshots, §6,
including all-zero, all-ones, abrupt density switch, and
partial last block). **Decode cost, stated plainly:** per plane
per block, 41 hypothesis updates, each a constant number of
table lookups and integer adds (prefix-sum `lgamma` table,
precomputed once, 659 entries); with at most 32 planes that is
≤ 32·41/16 ≈ 82 integer ops per sample worst case, typically
far fewer planes, **0 MAC/sample** in the predictor sense but
not free — this is the most expensive decode-side context in
the H queue and an advance verdict still needs a decode-cost
decision before landing. Memory is the incumbent
`significant[]`/`bw[]` arrays plus 41 scores and block prefix
sums; no added latency beyond the incumbent leaf buffer, seek
granularity unchanged. Crafted-stream surface is the selector
bit plus incumbent refusals; DP work is bounded by the already
bounded residual count and plane count, scores renormalised per
block, so no new allocation or work bound is needed beyond
incumbent leaf bounds. **Encode cost:** one exact trial per
offered leaf; archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker feeds a synthetic snapshot of 64 blocks at density
1/16 followed by 64 blocks at density 15/16 (deterministic
patterns) and verifies the MAP age grows through the stable
stretch, resets to a small age within a few blocks of the
switch, and the class moves from the low buckets to the high
buckets; that all-zero and all-ones snapshots give classes 0
and 7 respectively after warm-up; and that recomputing the DP
from the snapshot alone reproduces every class exactly. This
illustrates the state dynamics only; it says nothing about
real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: **0 parameter bits** —
§2.6 transmits nothing beyond the selector; the variant total is
incumbent predictor/cascade/header bits (identical, cancel)
plus the §2.4 entropy payload, byte-alignment padding charged
inside the exact total-bit comparison. Admission:
variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`
(selector charged to the file either way, so against a no-H39
file the variant can lose at most 1 bit per offered leaf, by
construction). The real taxes are inside the payload: 8×
significance-context dilution (§4b), MAP point-estimate error
at switches (§4d), block quantisation (§4e), and the
significance-bits-only scope capping the winnable share (§4c).

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If offered residuals were
20M, that is 0.0181 bits/offered residual; if significance bits
were 8M of the offered payload, 0.0452 bits per significance
bit must be saved beyond incumbent context pricing, after
dilution. The winnable ceiling matters more: if offered leaves
are share `s` of the denominator and only share `f` of offered
bytes are significance bits carrying regime structure not
already priced by incumbent contexts, advance needs
0.05%/(`s`·`f`) saving on winnable bytes:
`s = 0.8, f = 0.3` ⇒ 0.208%; `s = 0.8, f = 0.15` ⇒ 0.417%;
`s = 0.5, f = 0.15` ⇒ 0.667%.

## 4. Risks and interactions

(a) **Incumbent already prices density (modal risk):** primary
contexts with prev/next significance, local-max, density
corrections, mlp48 `since_sig`, and the queued H37
distance-transform (if it advances and lands first) may already
capture regime density at the scale that matters; H39 then pays
dilution for a redundant class and lands below the kill gate by
selection noise only. Diagnostic §2.8(i)/(ii) makes the
class-conditional rates and mode split visible; H39 must be
measured against the incumbent at its queue position — if H37
is in that incumbent, that is the comparison, not a reason to
retune. (b) **Context dilution:** 8 classes multiply every
significance context; leaves at the 8192 floor may not train
the split contexts before the leaf ends. (c) **Scope cap:**
refinement and sign bits cannot gain; at low planes most bits
are refinement, and `p̂` saturates near 1, so classes collapse
exactly where most significance bits are coded. (d) **MAP
discards uncertainty:** at a regime switch the posterior is
genuinely spread over ages; the MAP class can be confidently
wrong for several blocks, and max-plus scoring with a capped
age is an approximation to the posterior the family name
evokes — disclosed, frozen, not silently upgraded. (e) **Block
quantisation:** one class per 16 samples; onsets inside a block
are priced by the previous regime, and the snapshot count `y_b`
is a coarse summary (magnitude octave of significant samples is
discarded). (f) **Frozen constants:** hazard 1/48 blocks, age
cap 40, thresholds, and block size are one guess for all
planes, sample rates, and material; regime length at 96/192 kHz
or in dense mixes is mismatched by construction, and retuning
on held-out is prohibited — a different constant set is a new
preregistration. (g) **Decode cost:** ≈82 integer ops/sample
worst case (§2) is real; even an advance verdict does not make
H39 shippable as specified without a decode-cost decision.
(h) **Frozen incumbent:** predictor/cascade are not refitted
jointly with the context change; structure the incumbent
absorbed cannot be handed back. (i) **Queue interaction:**
H13–H38 change residuals/entropy pricing on the same leaves;
form-2 inheritance changes leaf costs and the offered set; no
stacking in the falsifier. (j) **Crafted-stream safety:**
selector must fail closed in old decoders; DP work bounded by
incumbent leaf/plane bounds (§2). (k) Exact admission guarantees
the measured saving is ≥ −1 bit/offered leaf even for a neutral
mechanism; the kill threshold, not zero, is therefore the
meaningful bar, and the §2.8 diagnostics must be reported so a
selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H39's side-info is minimal —
1 selector bit, 0 parameter bits — but its dilution tax,
significance-only scope, and decode cost argue for keeping, not
lowering, the bar a landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (hazard, block size, age cap, thresholds, significance-only
  scope, MAP-vs-posterior all frozen); a deeper variant (e.g.
  full posterior predictive, magnitude-aware block observable,
  or refinement-bit augmentation) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.010%…+0.030% of denominator (−9,041…+27,124 B);
**P(advance ≥0.05%) ≈ 2%** — a prior, not a measurement. For:
regime-scale density (hundreds of samples, reset at switches)
is a statistic no incumbent context explicitly represents —
neighbourhood features are short-range and count adaptation is
fixed-rate through switches; the feature is decoder-derivable
at 0 parameter bits; exact admission caps loss at 1 bit/offered
leaf; offered share is not capped by a mode exclusion. Against:
incumbent density/local-max/`since_sig` pricing of the same
clustering (§4a, the modal failure), 8× context dilution (§4b),
significance-only scope with class saturation at low planes
(§4c), and MAP/block-quantisation coarseness (§4d–e). 2% rather
than higher because dilution plus redundancy must both be
outweighed by regime-age information alone; rather than lower
because the functional is genuinely outside the incumbent
context set and the probe costs almost nothing to admit exactly.

**Revisit conditions:** if killed as registered, H39 is closed;
revisit only with (i) a measured diagnostic (§2.8(i) style, on
real incumbent residuals) showing class-conditional
significance rates separate at gate-relevant scale beyond
incumbent contexts, or (ii) a materially different functional
(e.g. full run-length posterior predictive, octave-aware block
observable, two-sided regime inference) under a new
preregistration with its own distinctness check — never by
retuning the hazard, block size, age cap, or thresholds, or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H39 falsifier at its queue position behind H13–H38;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H38 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data only:
   the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   block sequence + §2.3 changepoint DP + §2.4 context
   augmentation exactly as specified, offered leaves per §2.1,
   admission against final incumbent leaf payload, all bits
   charged. Unit checks before any encode: (i) `LOG2_Q20` table
   regenerated from its formula, hash pinned, Q20 hazard
   constants −5856258 / −31849 verified; DP class sequence
   recomputed from snapshot alone equals encoder classes on
   deterministic pseudo-random and adversarial snapshots
   (all-zero, all-ones, abrupt switch, alternating blocks,
   partial last block, `N` at the 8192 offer floor); class
   threshold boundaries pinned against §2.3 by exact
   cross-multiplication; MAP tie-break smallest-`r` verified;
   (ii) round-trip decode SHA-256 equality on synthetic leaves;
   (iii) selector=0 files byte-identical to incumbent;
   (iv) old decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, class-conditional rate
   diagnostic §2.8(i), MAP-age distribution §2.8(vi), per-file
   table with top-file concentration, 16-bit/24-bit slices,
   win-rate by `N` bucket, significance-bit share §2.8(vii),
   encode/decode wall time. No parameter, scope, or threshold
   changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never
   restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H39 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
