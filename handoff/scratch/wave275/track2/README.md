# Wave275 Track2 — H70 preregistration: own higher-part popcount-threshold context lane

Scratch only (`~/workspace/flitzsound-work/wave275/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` NOT modified (freeze F,
head ed230ad); no repo edits/commits/builds/downloads/heavy
compute this track. Standing: held-out 33/33 e8 total
**90,411,667 B** (90411667B), -5.36% vs FLAC-8,
-0.99% vs Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; NOT run; preregistration only.**
Every outcome statement below is modal: H70 might help, might
not, and only the §5 gates applied to a future exact measurement
would decide. Checker: `check.sh`, output in `check.log`,
**47/47 PASS** (exact count asserted by the checker itself).

Family: **one extra decoder-known context bit — whether the own
residual's already-decoded higher part `z[n] >> (p+1)` has
popcount >= 2 (at least two set bits above the plane being
coded) — splitting the incumbent enhanced bitplane primary
context key.** Predictor, coefficients, scan order, residual
values, arithmetic coder and every other context would be
incumbent; the only format addition would be a 1-bit selector
per offered leaf (§3), charged inside exact-size admission. No
model would be learned or trained, no parameter fitted or
transmitted, and nothing would cross a leaf, track, or pool
boundary.

## 0. Numbering and duplication / distinctness check

Checked against the canonical log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
scan bounded to waves <=274 (checker-asserted, so this lane's own
later log line cannot rot the check), and against the H-lane
titles in `~/workspace/flitzsound-work/wave*/track2/README.md`
(H31-H69 titles, waves 236-274) plus the consolidated earlier
list. The log records the H-lane sequence through H69 (wave274:
diagonal previous-sample higher-plane bit context); recent
lanes: H62 low-plane raw bypass, H63 gain ramp, H64 pair
coefficient descent, H65 sinusoid atoms, H66 move-to-front, H67
2-adic valuation, H68 Haar lifting, H69 diagonal bit; earlier
consolidated list H1-H61 in wave274 track2 §0 (side-info,
mixture-of-experts, backward-adaptive LPC, sparse long-lag, state
inheritance, residual conditioning, monotone warp, inter-channel
delay, exact patterns, IRLS LPC, tail truncation, lag-windowed
LPC, nonlinear taps, time-reversed leaf, fused sign, population
priors, nibble symbol, mixer/intercept/cascade/adaptation-rate/
context-granularity menus, max-plane elision, harmonic
correction, two-phase scan, k(t) trajectory, zero-run token,
warped LPC, median-clamped LPC, ARMA, Hilbert quadrature, LFO
delay, fractional-difference, morphological pull, Burrows-Wheeler,
GARCH context, distance-transform, set-partitioning tree,
changepoint-age, top-share, mass-asymmetry, magnitude-tier,
leaf-position, previous-bit, next-sample mirror, model-surprise,
visit-gap, parent-bit, excess-over-max, Gray code, temperature
recalibration, streak-length, prediction-bias cancellation,
entropy-state reset, sign-pair deferral, delay-embedding,
coset-syndrome, signed-digit, sorted-gap + permutation, modular
wrap, parent-marginal pooling). The next number is **H70**.
Bounded keyword scan: "popcount" has zero hits in log lines with
wave <=274 and in no wave236-274 track2 title (both
checker-asserted), and a grep over wave2*/track2 READMEs found
no "popcount" anywhere. Disclosure: "parity" does occur in
earlier preregistrations, but only for the queued D4 even/odd
future-context scan order and, in H50, for Gray refinement bits
being parity-like; neither counts set bits in the own higher
part nor contexts on that count, and H70 reopens neither.

The quantity is exact and narrow: incumbent own-side summaries
read the higher part's length (magnitude tier / self_sig) or its
lowest bit (parent bit, H48). H70 would read its Hamming weight
thresholded at two — how many higher bits are set, not how high
the highest is nor what the nearest one is. Checker-verified
(synthetic): at p = 0, z = 16 (binary 10000) and z = 20 (10100)
share bit_length 5 and parent bit bit_1 = 0, yet their higher
parts 1000 and 1010 have popcounts 1 and 2, so H70 separates a
pair no magnitude-tier or parent-bit key separates.

| Neighbour | Why H70 would not be it |
|---|---|
| H42 own-magnitude-tier refinement context | H42 keys on the own magnitude's tier (essentially bit_length of the higher part). H70 keys on its set-bit count threshold; same tier, different count is exactly the §0 example (16 vs 20), so H70 is not a re-keying of tier |
| H48 own parent-bit | H48 reads the single bit bit_{p+1}(z[n]). H70 reads whether at least two bits anywhere above p are set; the parent bit can be 0 with H70's bit 1 (z = 20, p = 0) and 1 with H70's bit 0 (z = 2, p = 0: higher part 1, popcount 1, parent bit 1), so neither determines the other |
| H69 diagonal previous-sample bit, H44 same-plane previous-bit, H45 next-sample mirror | Those read other samples' bits (previous at p+1, previous at p, next higher magnitude). H70 reads only the own sample's higher part and no neighbour at all |
| H49 excess-over-neighbourhood-max, H37 distance-transform, H38 set-partitioning tree | Neighbourhood-max excess, plane-start significance geometry and dyadic significance trees respectively; H70 computes no neighbourhood quantity, geometry or tree |
| H50 Gray-coded bitplanes | H50 relabels residual values so refinement bits become parity-like. H70 relabels nothing: values, bits and order are incumbent, and only the primary count state pricing each bit is split |
| H67 2-adic valuation context, H62 low-plane raw bypass | H67 contexts on the previous residual's trailing-zero count; H62 bypasses coding low planes. H70 contexts on the own higher part's set-bit count and codes every incumbent bit |
| D4 parity future context (queued, not an H lane) | D4 is a fixed even/odd scan order conditioning on neighbours. H70 keeps incumbent scan order, reads no future sample, and "popcount" is a set-bit count, not index parity |
| H53 prediction-bias cancellation, H54 entropy-state reset, H61 parent-marginal pooling, H51 temperature recalibration | Those change predictor output, reset timing, count-state pooling or logit scaling. H70 changes none of those; it only refines which primary count state prices each bit, with incumbent adaptation and reset |
| H68 Haar lifting, H63 prediction-gain ramp, H19 residual intercept | Those transform residual values or prediction. H70 leaves residuals and prediction untouched and transmits no parameter |
| Mode-3 / h48 AI (integrated), pooled/component (closed negative), MLP/GRU/CTW/fractal/companding/rotation negatives | No learned model, no training, no pool/library/component sharing, no rotation; one decoder-derived bit splitting an existing online context |

## 1. Hypothesis / observation

Observation: plane-major coding makes the own higher part
decoder-known before plane p is coded, yet incumbent own-side
keys summarise it by length/significance and (in H48's proposal)
its lowest bit. A higher part with a single set bit means the
residual magnitude sits near a power of two at this scale; a
higher part with two or more set bits means the magnitude is
spread across scales, which might co-occur with a different
conditional distribution for the next refinement bit — for
example through where the magnitude sits inside its
[2^k, 2^{k+1}) band and how the local envelope is shaped.
Checker-verified boundary of the claim (synthetic logic, not
evidence): the H70 bit is forced 0 at the top two planes
(p = max_plane: higher part 0; p = max_plane - 1: higher part
0 or 1, popcount <= 1), and forced 0 whenever the higher part
is 0, 1, 2 or any other power of two; it carries new
information only where at least two higher bits are set, and
there it is not determined by bit_length plus parent bit (§0
example, and the converse direction in the H48 row).
Hypothesis: conditional on the incumbent key, the popcount
threshold might still correlate with the current bit, so
splitting the primary count state on it might price bits more
accurately on a non-trivial share of enhanced-bitplane leaves,
reducing exact coded leaf size net of the §3 selector charge by
enough in aggregate on the frozen held-out 33 to clear the §5
advance gate. The null is equally explicit: magnitude tier,
self_sig, local-max and the ISSE/correction stages might already
absorb everything the threshold knows, the active share (planes
at least two below the leaf maximum with two higher bits set)
might be too small, and doubling the primary states might
dilute adaptation (counts split across twice as many states,
each warming up slower) by more than the split earns — in
which case aggregate net saving `S` would land at or below the
kill gate. Both outcomes would be decided by §5 only.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Context split (decoder-exact)

H70 would be offered on each leaf whose incumbent winning
entropy method is the enhanced bitplane model (including its
cross-channel mode, cross contexts unchanged); leaves won by
Rice, partitioned Rice, plain bitplane, Mode-3/h48, verbatim or
any other incumbent method would not be offered and would carry
no selector bit, offered-ness being decoder-derivable from the
incumbent method/mode header fields. On an offered leaf with
zigzag residuals z[0..N-1] coded plane-major, MSB first, exactly
as incumbent, the variant would differ from incumbent in exactly
one way: when coding bit_p(z[n]) the primary context index
cidx (0..7, from incumbent self_sig/prev_sig/next_sig) would be
extended to cidx' = 2*cidx + b, where

- b = 1 if popcount(z[n] >> (p+1)) >= 2, else b = 0.

No special cases: at the top two planes b = 0 by construction
(§1), and b depends only on the own sample, so there is no
n = 0 rule and no neighbour read. The primary ICM count-state
table and its per-context history/last-bit arrays would be sized
[24][16] instead of [24][8] (plane bucket x cidx'), cold-started
and adapted by the incumbent rules per extended state; the
second model, SSE/ISSE tables and logit stage, correction and
local-max tables, cross contexts, plane order, sample order
within a plane, and the arithmetic coder would be incumbent and
unchanged. One threshold only: no popcount tier menu (no
>= 3 variant, no full-count key), no neighbour popcount, no
weighting — any of those would need a new preregistration.

Examples (checker-verified, synthetic): z = 20 gives b = 1 at
p = 0 (higher part 1010, popcount 2) and b = 0 at p = 2 (higher
part 10, popcount 1); z = 16 gives b = 0 at every plane;
cidx' is a bijection onto 0..15 with cidx = cidx' // 2 and
b = cidx' mod 2.

### 2.2 Decoder determinism

The decoder, on seeing the selector set, would decode planes
MSB-first exactly as incumbent; when coding plane p, every plane
above p has already been decoded for all samples, so the own
higher part z[n] >> (p+1), and hence its popcount, is already
known. Encoder and decoder therefore derive identical cidx'
sequences in integer arithmetic only: no floating point, no
randomness, no transmitted state, no read across a leaf
boundary. Reconstruction would be incumbent prediction plus
recovered residual, exactly as incumbent, after the leaf payload
is decoded, so frame/leaf seek granularity would be unchanged.
Losslessness would hold by construction (the split changes only
probability assignment, never the bit sequence) and would
additionally have to be verified bit-exact in the §6 protocol;
any mismatch would invalidate the run rather than count as a
result.

### 2.3 What would not change

Predictor coefficients and search, prediction values, residual
values and order, frame structure, seeking, arithmetic coder,
second/SSE/ISSE/correction/local-max/cross models and their
adaptation would be incumbent. No state would cross a leaf or
frame boundary (not H5): extended primary states reset per leaf
exactly as incumbent primary states do. The selector bit of §3
would be the only choice; no other candidate generation or
per-leaf parameter choice would be permitted as registered.

### 2.4 Cost / MACs note

H70 would add **0 MACs/sample**: one popcount (a single
instruction on target CPUs, or a small table lookup) and one
compare per coded bit; no multiplication. Decoder state would
grow by the doubled primary table (24 x 16 vs 24 x 8 count
states, +192 states, plus doubled history/last-bit arrays;
disclosed, not hidden). A future advance verdict would not by
itself make H70 shippable without a decode-cost/format decision,
and any future measurement would have to report realised state
size.

## 3. Exact side-info accounting and exact-size admission

Per offered leaf: exactly **1 selector bit**, charged at face
value inside the exact trial; this is the entire side
information — no parameters, tables or threshold-choice bits
would be transmitted, and side information is charged, never
free. No entropy coding of the selector beyond the incumbent
stream's own packing/flush behaviour would be assumed or
permitted as registered. The doubled-state warm-up/dilution
cost is inside the exact coded size, not assumed away.

Exact-size admission, per offered leaf: the selector bit would
be emitted either way (0 = incumbent payload, 1 = H70 payload),
and the H70 variant would be emitted only if its exact coded
leaf size — selector bit plus variant payload, including any
stream-flush/packing difference — would be strictly smaller
than the incumbent exact leaf size plus the same selector bit
for the same segment; equivalently the variant payload alone
must be strictly smaller, and against a no-H70 file an admitted
leaf's net gain is its payload saving minus the 1 selector bit,
while a non-admitted offered leaf loses exactly that 1 bit. No
estimated or proxy sizes would decide admission; §2 defines
exactly one H70 variant per offered leaf, so there is no
candidate ranking stage. Whether per-leaf wins aggregate past
the §5 gates is precisely the open modal question.

## 4. Risks and interactions

(a) **Redundancy (modal risk):** where the higher part is a
power of two or smaller than 3, b = 0 is forced, and where
b = 1 the magnitude's position inside its band may already be
priced indirectly by magnitude tier, local-max, the second model
and the ISSE/correction stages, leaving near-zero conditional
information. (b) **Adaptation dilution:** doubling primary
states halves the visits per state on average; slower warm-up
might cost more than the split earns, especially on short
leaves, and the b = 1 states would be the sparser half.
(c) **Active-share ceiling:** b can be 1 only on planes at
least two below the leaf maximum and only for samples with two
higher bits set, and only enhanced-bitplane leaves would be
offered; if that active share of the held-out total is small,
even a real per-bit effect might not reach the advance gate —
the §6 protocol must report offered/admitted counts so the
ceiling is visible. (d) **Sign-plane weakness:** at p = 0,
b reads the whole magnitude's set-bit count, whose correlation
with the sign bit might be negligible while still splitting
states there. (e) **Interaction with queue:** H13-H69 would
change residuals, primary keys and pricing on the same leaves
(H42/H48/H69 most directly); H70 would have to be measured
against the incumbent at its queue position, behind H13-H69,
not against today's incumbent if the queue lands first.
(f) **Format/versioning:** new syntax (selector bit + extended
primary key interpretation) would require the post-form-2
format path; nothing here authorises landing under freeze F.

## 5. Gates and modal expectation

Net saving `S` would be 90,411,667 − H70 exact total on the
same frozen held-out 33, same incumbent arm. Standing H-lane
gates, unchanged:

- **Kill:** S <= 18082 B (18082 / 90411667 = 0.0199996%
  ≈ 0.02%).
- **Advance:** S >= 45206 B (45206 / 90411667 = 0.0500002%
  ≈ 0.05%).
- **Undecided:** 18082 B < S < 45206 B.

Gate ordering: kill threshold 18082 < advance threshold 45206,
both positive and below the 90411667 B total (checker-asserted).
Scale: advance would need ≈ 9.0412 B net per accepting leaf if
5,000 leaves were to accept the lane, ≈ 22.603 B if 2,000 were
to; the kill threshold would be ≈ 3.6164 B per accepting leaf
at 5,000 (checker-verified arithmetic; leaf counts are
illustrations, not measurements).

Modal outcome: **kill** (small net saving, plausibly slightly
negative from selector bits and dilution, below the kill gate),
undecided second. P(advance) ≈ 2%. Prior range for `S`: roughly
−6,000 B to +32,000 B. For: exact admission makes the lane
one-sided per leaf, side information is a single bit, and the
bit read is provably not a function of magnitude tier plus
parent bit (§0), so it is not a re-keying of an incumbent or
queued quantity. Against: §4(a)-(d) — redundancy with
tier/local-max/ISSE, dilution with a sparse b = 1 half,
active-share ceiling (top two planes always inactive),
sign-plane weakness — plus base rate: H9/H11/H12 were killed at
their gates and most H13-H69 lanes remain unrun behind the
form-2 gate, so the prior for a new lane clearing 0.05% of the
held-out total is low. This prior is a preregistered
expectation, not evidence.

**Revisit conditions:** if killed as registered, H70 would be
closed. Revisit only under a new preregistration if (i) the
incumbent context architecture were to change so the pooling
H70 splits (magnitude tier / self_sig / local-max) no longer
existed, or (ii) licence-verified non-held-out evidence were to
show material conditional information in the higher-part
popcount given the incumbent key at that time, or (iii)
H42/H48/H69 landing first were to change the primary key so the
popcount threshold conditioned differently than as registered
here. Threshold, tier-menu or neighbour-popcount retuning after
seeing held-out data would not be a revisit; it would be a new
lane.

## 6. Exact future test protocol (NOT run)

1. Only post-form-2 / as the coordinator orders, at H70's queue
   position behind H13-H69; RAM/protocol gates of that time
   would apply. Real licence-verified data only: the frozen
   held-out 33, no tuning on it, mechanism exactly as §2-§3.
2. Two arms, same incumbent: incumbent exact total and H70
   exact total, per-track and per-bit-depth slices reported;
   bit-exact decode verification of every H70 file against the
   canonical PCM hash.
3. Report `S`, offered-leaf count, accepting-leaf count,
   selector-bit cost, and payload delta separately; no other
   H13-H69 variant may be folded in beyond whatever is in the
   incumbent at that queue position.
4. Verdict by §5 only. Kill/undecided ⇒ H70 closed as
   registered, revisit per §5 conditions only. Advance ⇒
   decode-cost/memory and format-versioning decisions still
   required before any landing; no gain is claimed by this
   document.
