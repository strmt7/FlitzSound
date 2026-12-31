# Wave273 Track2 — H68 preregistration: integer Haar lifting (sum-difference) transform on adjacent residual pairs

Scratch only (`~/workspace/flitzsound-work/wave273/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` NOT modified (freeze F);
no repo edits/commits/builds/heavy compute this track.
Standing: held-out 33/33 e8 total **90,411,667 B** (90411667B),
−5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max,
NOT-SOTA. **No gain claimed; nothing measured on real audio;
NOT run; preregistration only.** Every outcome statement below
is modal: H68 might help, might not, and only the §5 gates
applied to a future exact measurement would decide.
Checker: `check.sh`, output in `check.log`, **43/43 PASS**
(exact count asserted by the checker itself).

Family: **one reversible integer-to-integer Haar lifting step —
a sum-difference pair transform — applied to adjacent pairs of
the incumbent residual sequence inside a leaf, before entropy
coding.** Predictor, coefficients, scan/frame structure and the
arithmetic coder would be incumbent; the only format addition
would be a 1-bit selector per offered leaf (§3), charged inside
exact-size admission. No model would be learned or trained, no
parameter fitted or transmitted, and nothing would cross a leaf,
track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Checked against the canonical log
`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
scan bounded to waves <=272 (checker-asserted, so this lane's own
later log line cannot rot the check). The log records the H-lane
sequence through H67 (wave272: "H67 previous-residual 2-adic
valuation trailing-zero context lane preregistered kill <=18082B
advance >=45206B on 90411667B checker47/47 modal kill
P(advance)~2% no gain claimed not run"); recent lanes: H62
low-plane raw bypass, H63 gain ramp, H64 pair coefficient
descent, H65 sinusoid atoms, H66 move-to-front, H67 2-adic
valuation; earlier consolidated list H1–H61 in wave272 track2
§0 (side-info, mixture-of-experts, backward-adaptive LPC, sparse
long-lag, state inheritance, residual conditioning, monotone
warp, inter-channel delay, exact patterns, IRLS LPC, tail
truncation, lag-windowed LPC, nonlinear taps, time-reversed
leaf, fused sign, population priors, nibble symbol, mixer/
intercept/cascade/adaptation-rate/context-granularity menus,
max-plane elision, harmonic correction, two-phase scan, k(t)
trajectory, zero-run token, warped LPC, median-clamped LPC,
ARMA, Hilbert quadrature, LFO delay, fractional-difference,
morphological pull, Burrows–Wheeler, GARCH context,
distance-transform, set-partitioning tree, changepoint-age,
top-share, mass-asymmetry, magnitude-tier, leaf-position,
previous-bit, next-sample mirror, model-surprise, visit-gap,
parent-bit, excess-over-max, Gray code, temperature
recalibration, streak-length, prediction-bias cancellation,
entropy-state reset, sign-pair deferral, delay-embedding,
coset-syndrome, signed-digit, sorted-gap + permutation, modular
wrap, parent-marginal pooling). The next number is **H68**.
Bounded keyword scan over log lines with wave <=272: "Haar",
"lifting" and "wavelet" each have zero hits (checker-asserted);
no H1–H67 title is a residual pair transform.

| Neighbour | Why H68 would not be it |
|---|---|
| H64 adjacent-pair two-coordinate coefficient descent | H64 would search predictor coefficients in pairs; residuals would stay a causal prediction error. H68 would leave coefficients/predictor untouched and arithmetically transform pairs of already-computed residuals (non-causal within the pair) |
| H56 delay-embedding predictor, H29 median-clamped LPC, H4 sparse long-lag, incumbent LPC | Predictors estimate a sample from decoded past. H68 would estimate nothing; it would re-express two residuals jointly as (average-like s, difference d) and invert exactly after both are decoded |
| H50 Gray, H58 signed-digit, H60 modular wrap, H66 move-to-front, H17 nibble symbol | Per-value recodings: each coded symbol is a function of one residual. H68's s and d are each joint functions of two residuals; neither alone determines either input |
| H35 Burrows–Wheeler permutation, H59 sorted-gap + permutation, H25 two-phase scan, H14 time-reversed leaf | Those reorder values/bits. H68 would preserve pair order and positions; values themselves change by the lifting arithmetic |
| H55 cross-channel sign-pair deferral | H55 would reorder sign bits across channels, values unchanged. H68 is within one channel-stream, values transformed, no sign deferral |
| H38 dyadic set-partitioning significance tree | Dyadic interval coding of significance; no arithmetic on residual values. H68 has no tree and no significance partition beyond the incumbent coder's |
| H65 damped-sinusoid atoms | H65 would fit and subtract parametric atoms (transmitted parameters). H68 would fit nothing and transmit no parameters; the transform is a frozen integer formula |
| H26 decorrelation trajectory k(t), incumbent stereo decorrelation | Cross-channel coefficient mixing of channels. H68 mixes adjacent time samples within one channel-stream with fixed coefficients (+1/2, −1), no transmitted coefficient |
| H62 low-plane raw bypass, H67 valuation context, context lanes H36–H54 | Those change how incumbent bits are priced or bypassed. H68 would change the integer sequence fed to the incumbent coder; contexts would be incumbent, merely reset per substream (§2.1) |
| Mode-3 / h48 AI (integrated), pooled/component (closed negative) | No learned model, no training, no pool/library, no cross-leaf sharing; a frozen integer transform only |

## 1. Hypothesis / observation

Observation: a causal predictor whitens residuals only as far
as its model class reaches; adjacent residuals may still share
local level/envelope structure (e.g. both shifted the same way
through a transient the predictor under-tracks), so the pair
(a, b) may carry less joint entropy than two independently
priced residuals suggest. A Haar step concentrates shared level
into s ≈ (a+b)/2 and leaves d = a−b, which would be small
exactly when adjacent residuals agree. Hypothesis: coding the
s-substream and d-substream separately with incumbent entropy
states might price the pair more accurately on a non-trivial
share of leaves, reducing exact coded leaf size net of the §3
selector charge by enough in aggregate on the frozen held-out
33 to clear the §5 advance gate. The null is equally explicit:
the incumbent predictor plus neighbour/magnitude contexts might
already absorb adjacent-residual dependence, d's doubled range
(one extra bitplane) and two fresh entropy-state warm-ups per
leaf might cost more than decorrelation earns, and s might be
no cheaper than a — in which case aggregate net saving `S`
would land at or below the kill gate. Both outcomes would be
decided by §5 only.

## 2. Frozen mechanism (no tuning after seeing held-out data)

### 2.1 Transform and substreams (decoder-exact)

H68 would be offered on the incumbent winning leaf of each
segment, per channel-stream, against the incumbent residual
sequence `r[0..N-1]` in incumbent scan order. If the selector
were set, residuals would be paired as (r[0],r[1]),
(r[2],r[3]), … (alignment offset 0 frozen; no offset menu).
For each pair (a, b) = (r[2i], r[2i+1]):

- `d[i] = a - b`
- `s[i] = b + floor(d[i] / 2)` (mathematical floor, also for
  negative d; integer arithmetic only)

Coded order, frozen: first the s-substream `s[0..M-1]`
(M = floor(N/2)) with a fresh incumbent entropy-coder state,
then the d-substream `d[0..M-1]` with a fresh incumbent
entropy-coder state; if N is odd, the tail residual `r[N-1]`
would be appended unchanged to the s-substream. One lifting
level only: no recursion on s, no second level, no alternative
pairing, no coefficient variants — any of those would need a
new preregistration. Encoder would use int64 intermediates and
would not offer H68 on a leaf whose residuals could overflow
int64 in `a - b` (selector 0 there; decoder never sees the
case). Note s lies between a and b inclusive, while |d| can
reach |a|+|b|: the possible extra d bitplane is part of the
exact coded size, not assumed away.

Examples (checker-verified, forward and inverse):
(a,b) = (10,4) → (s,d) = (7,6); (3,10) → (6,−7);
(−5,−5) → (−5,0); (0,1) → (0,−1).

### 2.2 Decoder determinism

The decoder, on seeing the selector set, would decode the
s-substream then the d-substream with the same fresh incumbent
states, then invert each pair in integer arithmetic:
`b = s - floor(d / 2)`, `a = b + d`; an odd tail would pass
through unchanged. This is an exact inverse for all integers
(checker-verified on the §2.1 examples including negative and
odd d): no floating point, no randomness, no transmitted
state, so encoder and decoder agree by construction.
Reconstructed samples would be incumbent prediction plus
recovered r[n], exactly as incumbent; reconstruction happens
after the leaf payload is decoded, so frame/leaf seek
granularity would be unchanged. Losslessness would hold by
construction and would additionally have to be verified
bit-exact in the §6 protocol; any mismatch would invalidate
the run rather than count as a result.

### 2.3 What would not change

Predictor coefficients and search, prediction values, frame
structure, seeking, arithmetic coder and context definitions
would be incumbent. No state would cross a leaf or frame
boundary (not H5): both substream states reset per offered
leaf. The selector bit of §3 would be the only choice; no
other candidate generation or per-leaf parameter choice would
be permitted as registered.

### 2.4 Cost / MACs note

H68 would add **0 MACs/sample**: one integer subtraction, one
floor-halving (shift) and one addition per pair in each
direction; no multiplication. Decoder state would be two
incumbent entropy states per leaf instead of one (disclosed,
not hidden), and the leaf's residuals would be buffered before
reconstruction (already true at leaf granularity). A future
advance verdict would not by itself make H68 shippable without
a decode-cost/format decision, and any future measurement
would have to report realised state size.

## 3. Exact side-info accounting and exact-size admission

Per offered leaf: exactly **1 selector bit**, charged at face
value inside the exact trial; this is the entire side
information — no parameters, counts or alignment bits would be
transmitted, and side information is charged, never free. No
entropy coding of the selector beyond the incumbent stream's
own packing/flush behaviour would be assumed or permitted as
registered. The two substream flush/packing costs, the extra
d bitplane if used, and both entropy warm-ups are inside the
exact coded size.

Exact-size admission, per leaf: the H68 variant would be
emitted only if its exact coded leaf size — selector bit,
s/d payloads, tail, and any stream-flush/packing difference —
would be strictly smaller than the incumbent exact leaf size
for the same segment. No estimated or proxy sizes would decide
admission; §2 defines exactly one H68 variant per offered
leaf, so there is no candidate ranking stage. Against a no-H68
file the variant could therefore lose at most the 1 selector
bit per offered leaf, and only where not admitted; where
admitted it would by construction be strictly smaller on that
leaf. Whether those per-leaf wins aggregate past the §5 gates
is precisely the open modal question.

## 4. Risks and interactions

(a) **Predictor already whitens (modal risk):** adjacent
residual correlation left by a good LPC + context stack might
be near zero, so H(s)+H(d) ≈ H(a)+H(b) before overheads and
exact admission would admit only noise-level wins.
(b) **Warm-up dilution:** two fresh entropy states per leaf
each see half the symbols; early-leaf pricing might worsen
enough to swamp decorrelation gains. (c) **Range growth:** d
spans twice the residual range; on leaves where adjacent
residuals anti-correlate, d would be larger than either input
and s no smaller — admission rejects those leaves, but they
still pay the selector bit. (d) **Envelope-only dependence:**
if adjacent dependence is mostly in magnitude (shared
envelope) rather than signed level, a signed sum-difference
would capture little of it; magnitude contexts may already
price that part. (e) **Interaction with queue:** H13–H67 would
change residuals and entropy pricing on the same leaves; H68
would have to be measured against the incumbent at its queue
position, behind H13–H67, not against today's incumbent if
the queue lands first. (f) **Format/versioning:** new syntax
(selector bit + substream interpretation) would require the
post-form-2 format path; nothing here authorises landing under
freeze F.

## 5. Gates and modal expectation

Net saving `S` would be 90,411,667 − H68 exact total on the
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
negative from selector bits, below the kill gate), undecided
second. P(advance) ≈ 2%. Prior range for `S`: roughly
−8,000 B to +30,000 B. For: exact admission makes the lane
one-sided per leaf, side information is a single bit, and any
signed adjacent-residual correlation the predictor leaves is
directly harvested by d. Against: §4(a)–(d) — whitening
already done, double warm-up, d range growth, envelope-vs-level
mismatch — plus base rate: H9/H11/H12 were killed at their
gates and most H13–H67 lanes remain unrun behind the form-2
gate, so the prior for a new lane clearing 0.05% of the
held-out total is low. This prior is a preregistered
expectation, not evidence.

**Revisit conditions:** if killed as registered, H68 would be
closed. Revisit only under a new preregistration if (i) a
licence-verified measurement were to show signed
adjacent-residual correlation that the incumbent at that time
demonstrably does not price, or (ii) the incumbent entropy
architecture were to change so double warm-up mattered
materially less (e.g. shared/partially-pooled state landing
first), or (iii) a separately preregistered multi-level or
offset variant were motivated by evidence from non-held-out
data. Level-count, offset or coefficient retuning after seeing
held-out data would not be a revisit; it would be a new lane.

## 6. Exact future test protocol (NOT run)

1. Only post-form-2 / as the coordinator orders, at H68's queue
   position behind H13–H67; RAM/protocol gates of that time
   would apply. Real licence-verified data only: the frozen
   held-out 33, no tuning on it, mechanism exactly as §2–§3.
2. Two arms, same incumbent: incumbent exact total and H68
   exact total, per-track and per-bit-depth slices reported;
   bit-exact decode verification of every H68 file against the
   canonical PCM hash.
3. Report `S`, accepting-leaf count, selector-bit cost, and
   s/d payload sizes separately; no other H13–H67 variant may
   be folded in beyond whatever is in the incumbent at that
   queue position.
4. Verdict by §5 only. Kill/undecided ⇒ H68 closed as
   registered, revisit per §5 conditions only. Advance ⇒
   decode-cost/memory and format-versioning decisions still
   required before any landing; no gain is claimed by this
   document.
