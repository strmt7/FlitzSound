# Wave274 Track2 — H69 preregistration: diagonal previous-sample higher-plane bit context lane

Scratch only (`~/workspace/flitzsound-work/wave274/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` NOT modified (freeze F,
head ed230ad); no repo edits/commits/builds/downloads/heavy
compute this track. Standing: held-out 33/33 e8 total
**90,411,667 B** (90411667B), -5.36% vs FLAC-8,
-0.99% vs Monkey's, +1.15% vs OptimFROG-max, NOT SOTA. **No gain claimed;
nothing measured on real audio; NOT run; preregistration only.**
Every outcome statement below is modal: H69 might help, might
not, and only the §5 gates applied to a future exact measurement
would decide. Checker: `check.sh`, output in `check.log`,
**47/47 PASS** (exact count asserted by the checker itself).

Family: **one extra decoder-known context bit — the diagonal
bit `bit_{p+1}(z[n-1])`, the previous sample's bit one plane
above the plane being coded — splitting the incumbent enhanced
bitplane primary context key.** Predictor, coefficients, scan
order, residual values, arithmetic coder and every other context
would be incumbent; the only format addition would be a 1-bit
selector per offered leaf (§3), charged inside exact-size
admission. No model would be learned or trained, no parameter
fitted or transmitted, and nothing would cross a leaf, track, or
pool boundary.

## 0. Numbering and duplication / distinctness check

Checked against the canonical log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
scan bounded to waves <=273 (checker-asserted, so this lane's own
later log line cannot rot the check). The log records the H-lane
sequence through H68 (wave273: "H68 integer Haar lifting
sum-difference residual-pair lane preregistered kill <=18082B
advance >=45206B on 90411667B"); recent lanes: H62 low-plane raw
bypass, H63 gain ramp, H64 pair coefficient descent, H65 sinusoid
atoms, H66 move-to-front, H67 2-adic valuation, H68 Haar lifting;
earlier consolidated list H1-H61 in wave273 track2 §0 (side-info,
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
wrap, parent-marginal pooling). The next number is **H69**.
Bounded keyword scan over log lines with wave <=273: "diagonal"
has zero hits (checker-asserted), and no wave236-273 track2 title
contains "diagonal" (checker-asserted over that explicit range).
Disclosure: the word does occur in the H44 (wave249) and H48
(wave253) preregistration bodies, only as an explicitly excluded
variant ("No two-back/diagonal variant") and as a revisit example
requiring a new preregistration — it was never itself
preregistered as a lane. H69 is that new preregistration, frozen
in §2; it does not reopen H44 or H48 as registered.

The geometric framing is exact: in the time-plane grid around
the bit being coded at (sample n, plane p), H44 would read the
previous sample's same-plane bit (n-1, p), H48 the own parent bit
(n, p+1), and H45 the next sample's higher-plane magnitude
(n+1, above p). H69 would read the fourth corner, (n-1, p+1) —
the one corner none of H44/H45/H48, and no incumbent key, reads
as a single bit.

| Neighbour | Why H69 would not be it |
|---|---|
| H44 same-plane previous-bit | H44 splits on bit_p(z[n-1]), decoded earlier in the same plane pass. H69 splits on bit_{p+1}(z[n-1]), decoded in the previous plane pass; different bit, different availability moment, different correlation (magnitude just above the plane vs same-plane outcome) |
| H48 own parent-bit | H48 reads bit_{p+1}(z[n]), the same sample one plane up. H69 reads the previous sample one plane up; own-parent is largely implied by own significance, the diagonal is not implied by anything incumbent (§1) |
| H45 next-sample higher-bit mirror | H45 adds a second model keyed by the next sample's higher-bit magnitude tier and splits no key. H69 splits the primary key on one previous-sample bit and adds no model or mixture component |
| Incumbent prev_sig / prev higher-bit magnitude bucket (pmb) / local-max | prev_sig ORs all higher-plane significance of z[n-1] into one bit; pmb buckets bit_length(z[n-1] >> (p+1)); local-max pools a +-8 neighbourhood maximum. None isolates bit_{p+1}(z[n-1]): when pmb >= 2 the diagonal bit is free (checker-verified, §1), so H69 is not a re-keying of an incumbent quantity |
| H37 distance-transform, H38 set-partitioning tree, H42 magnitude-tier, H49 excess-over-max | Plane-start significance geometry, dyadic significance trees, own-magnitude tiers and neighbourhood-max excess respectively; none reads the previous sample's p+1 bit, and H69 computes no geometry, tree, tier or excess |
| H62 low-plane raw bypass, H67 2-adic valuation context | H62 bypasses coding of low planes; H67 contexts on trailing-zero count of the previous residual. H69 codes every incumbent bit and contexts on one named bit position, not a valuation or a bypass |
| H53 prediction-bias cancellation, H54 entropy-state reset, H61 parent-marginal pooling | Those change predictor output, reset timing, or count-state pooling. H69 changes none of those; it only refines which primary count state prices each bit, with incumbent adaptation and reset |
| H68 Haar lifting, H19 residual intercept, H63 prediction-gain ramp | Those transform residual values or prediction (pair sum-difference, transmitted constant, multiplicative ramp). H69 leaves residuals and prediction untouched and transmits no parameter |
| Mode-3 / h48 AI (integrated), pooled/component (closed negative), MLP/GRU/CTW/fractal/companding/rotation negatives | No learned model, no training, no pool/library/component sharing, no rotation; one decoder-derived bit splitting an existing online context |

## 1. Hypothesis / observation

Observation: plane-major coding makes the whole higher-plane
history decoder-known, yet the incumbent primary key pools the
previous sample's higher planes into significance/magnitude
summaries (prev_sig, pmb, local-max). The diagonal bit
d = bit_{p+1}(z[n-1]) separates two situations those summaries
conflate when the previous residual is at least two planes above
the current plane (pmb >= 2): the previous magnitude's bit just
above p is set (previous magnitude reaches into the
[2^{p+1}, 2^{p+2}) band with that bit on, envelope locally
rising or sustained near this scale) versus clear (previous
significance comes only from still higher bits, magnitude
passing through this band's lower half). Checker-verified
boundary of the claim (synthetic logic, not evidence): pmb = 0
forces d = 0 and pmb = 1 forces d = 1, so H69 carries new
information only where pmb >= 2, plus the frozen d = 0 cases
(n = 0, top plane) carry none. Hypothesis: conditional on the
incumbent key, d might still correlate with the current bit
through local envelope continuity at scale 2^{p+1}, so splitting
the primary count state on d might price bits more accurately on
a non-trivial share of enhanced-bitplane leaves, reducing exact
coded leaf size net of the §3 selector charge by enough in
aggregate on the frozen held-out 33 to clear the §5 advance
gate. The null is equally explicit: prev_sig, pmb, local-max and
the ISSE/correction stages might already absorb everything d
knows, and doubling the primary states might dilute adaptation
(counts split across twice as many states, each warming up
slower) by more than the split earns — in which case aggregate
net saving `S` would land at or below the kill gate. Both
outcomes would be decided by §5 only.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Context split (decoder-exact)

H69 would be offered on each leaf whose incumbent winning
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
extended to cidx' = 2*cidx + d, where

- d = bit_{p+1}(z[n-1]) for n >= 1,
- d = 0 for n = 0 (frozen; no wrap, no cross-leaf read).

At the top plane p = max_plane, bit_{p+1} is 0 for every sample,
so d = 0 throughout that plane by construction, with no special
case. The primary ICM count-state table and its per-context
history/last-bit arrays would be sized [24][16] instead of
[24][8] (plane bucket x cidx'), cold-started and adapted by the
incumbent rules per extended state; the second model, SSE/ISSE
tables and logit stage, correction and local-max tables, cross
contexts, plane order, sample order within a plane, and the
arithmetic coder would be incumbent and unchanged. One diagonal
bit only: no two-back bit, no grandparent (plane+2) bit, no
next-sample diagonal, no weighting or menu over which corner to
read — any of those would need a new preregistration.

Examples (checker-verified, synthetic): z[n-1] = 10 (binary
1010) gives d = 1 at p = 2, d = 0 at p = 1, d = 1 at p = 0;
cidx' is a bijection onto 0..15 with cidx = cidx' // 2 and
d = cidx' mod 2.

### 2.2 Decoder determinism

The decoder, on seeing the selector set, would decode planes
MSB-first exactly as incumbent; when coding plane p, every plane
above p has already been decoded for all samples, so
bit_{p+1}(z[n-1]) is already known for n >= 1, and d = 0 at
n = 0 by the frozen rule. Encoder and decoder therefore derive
identical cidx' sequences in integer arithmetic only: no
floating point, no randomness, no transmitted state, no read
across a leaf boundary. Reconstruction would be incumbent
prediction plus recovered residual, exactly as incumbent, after
the leaf payload is decoded, so frame/leaf seek granularity
would be unchanged. Losslessness would hold by construction
(the split changes only probability assignment, never the bit
sequence) and would additionally have to be verified bit-exact
in the §6 protocol; any mismatch would invalidate the run
rather than count as a result.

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

H69 would add **0 MACs/sample**: one bit test and one index
shift/OR per coded bit; no multiplication. Decoder state would
grow by the doubled primary table (24 x 16 vs 24 x 8 count
states, +192 states, plus doubled history/last-bit arrays;
disclosed, not hidden). A future advance verdict would not by
itself make H69 shippable without a decode-cost/format decision,
and any future measurement would have to report realised state
size.

## 3. Exact side-info accounting and exact-size admission

Per offered leaf: exactly **1 selector bit**, charged at face
value inside the exact trial; this is the entire side
information — no parameters, tables or corner-choice bits would
be transmitted, and side information is charged, never free. No
entropy coding of the selector beyond the incumbent stream's
own packing/flush behaviour would be assumed or permitted as
registered. The doubled-state warm-up/dilution cost is inside
the exact coded size, not assumed away.

Exact-size admission, per offered leaf: the selector bit would
be emitted either way (0 = incumbent payload, 1 = H69 payload),
and the H69 variant would be emitted only if its exact coded
leaf size — selector bit plus variant payload, including any
stream-flush/packing difference — would be strictly smaller
than the incumbent exact leaf size plus the same selector bit
for the same segment; equivalently the variant payload alone
must be strictly smaller, and against a no-H69 file an admitted
leaf's net gain is its payload saving minus the 1 selector bit,
while a non-admitted offered leaf loses exactly that 1 bit. No
estimated or proxy sizes would decide admission; §2 defines
exactly one H69 variant per offered leaf, so there is no
candidate ranking stage. Whether per-leaf wins aggregate past
the §5 gates is precisely the open modal question.

## 4. Risks and interactions

(a) **Redundancy (modal risk):** d is determined by pmb whenever
pmb <= 1 (§1), and where pmb >= 2 it may still be priced
indirectly by prev_sig, local-max, the second model and the
ISSE/correction stages, leaving near-zero conditional
information. (b) **Adaptation dilution:** doubling primary
states halves the visits per state on average; slower warm-up
might cost more than the split earns, especially on short
leaves. (c) **Offered-share ceiling:** only enhanced-bitplane
leaves would be offered; if that share of the held-out total is
small, even a real per-leaf effect might not reach the advance
gate — the §6 protocol must report offered/admitted counts so
the ceiling is visible. (d) **Sign-plane weakness:** at p = 0,
d = bit_1(z[n-1]) is the previous magnitude's low bit, whose
correlation with the current sign bit might be negligible while
still splitting states there. (e) **Interaction with queue:**
H13-H68 would change residuals, primary keys and pricing on the
same leaves (H44/H45/H48 most directly); H69 would have to be
measured against the incumbent at its queue position, behind
H13-H68, not against today's incumbent if the queue lands
first. (f) **Format/versioning:** new syntax (selector bit +
extended primary key interpretation) would require the
post-form-2 format path; nothing here authorises landing under
freeze F.

## 5. Gates and modal expectation

Net saving `S` would be 90,411,667 − H69 exact total on the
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
undecided second. P(advance) ≈ 3%. Prior range for `S`: roughly
−6,000 B to +38,000 B. For: exact admission makes the lane
one-sided per leaf, side information is a single bit, the bit
read is provably not a function of the incumbent summaries where
pmb >= 2, and envelope continuity at the adjacent scale is a
real physical correlation a pooled key cannot express. Against:
§4(a)-(d) — redundancy with pmb/prev_sig/local-max, dilution,
offered-share ceiling, sign-plane weakness — plus base rate:
H9/H11/H12 were killed at their gates and most H13-H68 lanes
remain unrun behind the form-2 gate, so the prior for a new lane
clearing 0.05% of the held-out total is low. This prior is a
preregistered expectation, not evidence.

**Revisit conditions:** if killed as registered, H69 would be
closed. Revisit only under a new preregistration if (i) the
incumbent context architecture were to change so the pooling
H69 splits (prev_sig/pmb/local-max) no longer existed, or
(ii) licence-verified non-held-out evidence were to show
material conditional information in the diagonal bit given the
incumbent key at that time, or (iii) H44/H48 landing first were
to change the primary key so the diagonal bit conditioned
differently than as registered here. Corner, plane-offset or
state-sharing retuning after seeing held-out data would not be
a revisit; it would be a new lane.

## 6. Exact future test protocol (NOT run)

1. Only post-form-2 / as the coordinator orders, at H69's queue
   position behind H13-H68; RAM/protocol gates of that time
   would apply. Real licence-verified data only: the frozen
   held-out 33, no tuning on it, mechanism exactly as §2-§3.
2. Two arms, same incumbent: incumbent exact total and H69
   exact total, per-track and per-bit-depth slices reported;
   bit-exact decode verification of every H69 file against the
   canonical PCM hash.
3. Report `S`, offered-leaf count, accepting-leaf count,
   selector-bit cost, and payload delta separately; no other
   H13-H68 variant may be folded in beyond whatever is in the
   incumbent at that queue position.
4. Verdict by §5 only. Kill/undecided ⇒ H69 closed as
   registered, revisit per §5 conditions only. Advance ⇒
   decode-cost/memory and format-versioning decisions still
   required before any landing; no gain is claimed by this
   document.
