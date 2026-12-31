# H219 preregistration — wave374 T2 — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound` is under freeze F2:
land NOTHING, no commits/branches/PRs/tags, scratch only at
`~/workspace/flitzsound-work/wave374/T2/`. The repo working tree and
the form-2 lock/binary were not touched by this lane.
**Status: NOT RUN. No compression gain is claimed or measured.**
No encoding, training, fitting, corpus/held-out audio read, or
heavy-RAM work was performed in this lane; this is preregistration
only. Any future run requires, in order: freeze F2 / form-2
sequencing resolved, a Greg decision authorising a gated re-encode,
and the RAM protocol then in force satisfied in full (for the
form-2 gate that is GAP-3 F: 5 consecutive 30 s samples with
MemAvailable >= 2,097,152 kB, fresh confirmation after any
below-floor drop; the floor is never lowered to run H219). If
protocol or RAM does not allow, H219 stays NOT RUN.

Context carried into this preregistration (not re-measured here):
frozen held-out-33 total 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs
Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA. Pooled /
component directions are closed negative at scale and are not
reopened below. AI Mode 3 and h48 are integrated; H219 adds no
model, no training, and no per-sample matrix work.

## Numbering and non-duplication check (performed before writing)

H218 (wave373 T2, E8-lattice coarse/fine decomposition of blocks
of 8 residuals) is the latest H item read in this lane, so H219
is the next free number. Recent titles read via the wave373
report's non-duplication list, plus H218 itself:

- H200 — Online decoder-derivable kernel-LMS (KLMS) predictor
  correction with novelty-admitted dictionary
- H201 — Frozen gradient-boosted regression-tree predictor
  correction from decoder-derivable lagged-difference features
- H202 — Online decoder-derivable echo-state reservoir predictor
  correction with frozen random recurrent state, NLMS readout
- H203 — Frozen symbolic-regression expression-tree predictor
  correction evolved offline on train-244
- H204 — Frozen integer normalizing-flow (additive affine-coupling)
  residual-block transform trained offline on train-244
- H205 — Decoder-derivable Kalman-filter coefficient tracking of
  the transmitted leaf predictor
- H206 — Online decoder-derivable empirical-copula conditional-CDF
  recalibration of the residual from the previous residual's
  probability-integral-transform rank
- H207 — Frozen matrix-product-state (tensor-train) autoregressive
  probability model over the residual magnitude-tier sequence
- H208 — Parity-split (even-first) residual entropy coding: odd
  residuals conditioned on both already-decoded even neighbours
- H209 — Coprime-modulus (CRT) residual split: quotient plus two
  small coprime residue symbols
- H210 — Encoder-transmitted future log-scale knot trajectory as
  entropy context (context-only)
- H211 — Frozen-table interleaved rANS coding of the residual
  magnitude-tier symbol substream only
- H212 — Sorted residual-magnitude profile with exact
  multiset-permutation order coding
- H213 — Frozen residual-prototype codebook component with exact
  correction
- H214 — Per-leaf exact-admitted integer 5/3 lifting wavelet-packet
  best-basis decomposition
- H215 — Delay-embedding nearest-neighbour successor prediction of
  incumbent residuals with exact correction
- H216 — Decoder-derivable previous-block similarity spanning-tree
  (MST) differential coding
- H217 — Quadtree coding of the residual (time x bitplane)
  magnitude-bit matrix plus raw sign stream
- H218 — E8-lattice coarse component plus exact integer correction,
  both substreams coded by the incumbent entropy stack

Earlier titles skimmed in this lane (headings H115-H191 in prior
scratch reports) include, nearest to H219: H139 per-leaf GCD
factorisation, H150 sign-run + magnitude-stream split, H168
modulo-M wrapped-residual decomposition, H187 time-mirror pair
decomposition, H188 second-stage residual AR whitening, H189
stride-class reordering, H190 second-difference transform, H191
boustrophedon scan. The wave373 lane's keyword counts over
`wave3*/**/*.md` recorded "enumerative" 0 and "combinadic" 0;
no title above enumerates a fixed-L1-norm composition class.
Caveat, stated plainly: this is title/keyword-level evidence plus
the H218 body read in full, not a full body audit of H1-H218.
A body audit of the nearest priors below is required before any
future run, and a duplicate found there voids H219 rather than
reinterpreting it.

### Distinctness from nearest priors

H219 (below) codes each block of 32 consecutive incumbent
residuals by its exact L1 norm `S = sum |r_i|` plus the
combinadic rank of the magnitude composition
`(|r_1|,...,|r_32|)` among all compositions of `S` into 32
nonnegative parts, plus one raw sign bit per nonzero residual.
No incumbent entropy coder, no probability model, and no
prediction is used inside an admitted H219 leaf at all: the
index is a fixed-length `ceil(log2 C(S+31,31))`-bit integer.

- H212 sorted-magnitude profile + permutation: sorts magnitudes
  and codes the permutation restoring order; the magnitude
  multiset itself is coded as values. H219 never sorts, codes
  no permutation, and codes no magnitude values: order is
  carried implicitly by which composition of the single scalar
  `S` the rank names. A sorted-profile win would not imply an
  enumerative win or vice versa.
- H217 quadtree time x bitplane matrix: codes magnitude bits
  plane by plane with spatial partitioning. H219 has no
  bitplanes, no tree, and no per-bit contexts; its only
  magnitude information is `S` and one rank integer per block.
- H218 E8 lattice: additive coarse/fine split of the same
  residuals, both parts entropy-coded by the incumbent stack.
  H219 splits nothing additively, rounds nothing, and bypasses
  the incumbent stack entirely inside the leaf.
- H150 sign-run + magnitude split (and control (c) below):
  magnitudes remain a symbol stream for the incumbent coder.
  In H219 magnitudes are not symbols; only their sum and
  composition rank are transmitted.
- H139 GCD factorisation, H168 modulo-M wrap, H209 CRT split:
  per-sample or per-leaf algebraic factorisations of values.
  H219 factorises nothing; `S` is a norm, not a divisor/modulus,
  and the rank is a counting index, not a residue.
- Predictor / probability lanes (H200-H207, H210, H211) and
  transform lanes (H204, H214): H219 changes no prediction, no
  probability model, and applies no transform; residuals are
  reconstructed in original coordinates and order.
- H208 parity split, H215 delay-embedding prediction, H216
  spanning-tree differences, H213 prototype codebook: partition,
  prediction, graph, and fitted-codebook mechanisms. H219
  partitions no sample from its block, predicts nothing, builds
  no graph, and fits/stores no codebook — the composition class
  is defined by counting alone.
- Closed directions are not reopened: no pooled many-song
  compression (single leaf, single channel, no cross-file state),
  no component decomposition, no D1 non-causal FIR (no prediction
  at all), no synthetic training data (nothing is trained).

## Hypothesis (unmeasured)

For iid discrete-Laplace residuals, every signed vector with a
given L1 norm `S` is equiprobable, so conditioning on `S` and
enumerating the composition class is the optimal code for that
model, and transmitting `S` per 32 samples adapts to local scale
at 1/32 sample granularity with no adaptation lag or context
dilution. Incumbent residuals are not iid — the contextual stack
exploits correlation and finer scale structure H219 cannot see —
so H219 can win only on leaves that are near-stationary and
weakly correlated at block scale, where the incumbent's context
machinery pays more in adaptation/model cost than it recovers.
Exact-size admission per leaf bounds the loss to the charged
selector. Honest prior: weak (see Risks); the controls below
decide whether any win is really local-L1 enumerative coding.

## Exact mechanism (frozen; no grid, no fitted parameters)

Per leaf, per channel, exact-admitted against the incumbent:

1. Let `r[0..N-1]` be the leaf's incumbent residuals (predictor
   and leaf boundaries unchanged), `N` known to the decoder from
   the existing syntax. Partition into consecutive blocks of 32;
   the final partial block has `m = N mod 32` samples
   (`1 <= m <= 31`, omitted if `m = 0`) and is coded by the same
   rule with `m` in place of 32. No padding samples are invented.
2. Per block of length `m` (32, or the final `m`): compute
   `S = sum |r_i|` (exact integer, `S >= 0`). Transmit `S` as an
   Elias gamma code of `S+1`: `2*floor(log2(S+1))+1` bits.
3. Magnitude composition: `a_i = |r_i|`, `sum a_i = S`. The
   compositions of `S` into `m` nonnegative parts are in exact
   bijection with choices of `m-1` bar positions among `S+m-1`
   stars-and-bars slots; there are `C(S+m-1, m-1)` of them.
   Transmit the combinadic rank of the block's composition in
   lexicographic bar-position order as a fixed-length unsigned
   integer of `B = ceil(log2 C(S+m-1, m-1))` bits (`B = 0` when
   the count is 1, i.e. `S = 0` or `m = 1`). Ranking/unranking
   is exact integer binomial arithmetic; no floating point
   anywhere in encoder or decoder.
4. Signs: after the rank, one raw bit per nonzero `a_i`, in
   sample order (0 = positive, 1 = negative). Zero residuals
   transmit no sign bit; the decoder knows `a_i` before reading
   signs, so the sign-bit count is decoder-derivable.
5. Bit packing: selector bit (step 6), then per block in order
   [gamma(S+1), rank(B bits), sign bits], concatenated into one
   bitstream per leaf, byte-aligned at leaf end with zero
   padding bits, all padding charged.
6. Charged syntax, all counted in exact bytes: 1-bit per-leaf
   selector (or the format's existing selector cost if larger,
   whichever is actually charged, recorded in the run protocol),
   every block's gamma/rank/sign bits, leaf-end alignment
   padding, and any container overhead. Candidate leaf total =
   `ceil((selector_bits + sum of block bits)/8)` plus container
   overhead if any. Admission: encoder computes exact total
   coded bytes of incumbent vs H219 for the leaf including all
   of the above and emits the smaller; ties go to the incumbent.
   No block-size menu, no per-block escape, no variant selection
   under this number: block length 32 is frozen.
7. No training, no AI model, no free parameters: block length,
   gamma code for `S`, lexicographic combinadic rank, and sign
   convention above are the whole mechanism. Decoder cost
   (arithmetic estimate, not measured): per block, unranking
   `m-1 <= 31` bar positions, each a binomial-coefficient search
   over integers of at most `B` bits (for 16-bit residuals
   `S <= 32*32768`, so `B <= ceil(log2 C(1048607,31)) < 512`
   bits; exact bound recorded in the run protocol for the
   actual bit depth). No floating point, no MACs beyond
   big-integer binomial updates.

### Exact reversible decoding argument

The decoder knows `N`, hence every block length `m`. For each
block it gamma-decodes `S+1` (gamma codes are prefix-free, so
`S` is recovered exactly and the bit position after it is
known), computes `B` from `(S, m)` by the frozen formula, reads
exactly `B` rank bits, and un-ranks: lexicographic combinadic
unranking is the exact inverse of ranking on the finite set of
`C(S+m-1, m-1)` bar-position choices, yielding one composition
`(a_1,...,a_m)` with `sum a_i = S` — the same composition the
encoder ranked, since ranking is a bijection onto
`[0, C(S+m-1, m-1))` and the transmitted rank lies in that
range by construction. It then reads one sign bit per nonzero
`a_i` (count known from the composition) and sets
`r_i = -a_i` if the sign bit is 1, else `r_i = a_i` (with
`r_i = 0` when `a_i = 0`). This reproduces the encoder's
residual block bit-exactly for every integer input, including
`S = 0` (all-zero block: `B = 0`, no sign bits) and `m = 1`
(`a_1 = S`). Exactness never depends on the Laplace hypothesis,
on block stationarity, or on encoder choices — there are no
encoder choices beyond admission.

## Data

- Real, licence-verified corpus audio only (corpus-449 splits as
  recorded: train-244 / validation-87 / heldout-118; frozen
  held-out-33 excerpts for the byte gate below). No synthetic
  data for selection or gain evidence; the strided-grouping
  control below is a deterministic regrouping of the same real
  residuals, used only as a falsifier, never as evidence of gain.
- Nothing is fitted, so train-244 is not used at all and must
  not be used to add variants or block sizes. Validation-87 is
  the mechanism/control check; heldout-118 stays untouched
  unless H219 advances and a separate confirmation is
  preregistered. One held-out-33 evaluation under this
  preregistration.
- Under freeze F2 nothing here authorises any run, corpus read,
  or gated re-encode.

## Evaluation protocol (future, gated; not executed here)

1. Body-audit nearest priors (H139, H150, H168, H209, H212,
   H213, H217, H218) and the incumbent entropy-stack syntax for
   duplication; a duplicate voids H219.
2. Confirm freeze/form-2 sequencing, Greg's authorisation, and
   the RAM protocol in force (see header) before any encode;
   record MemAvailable samples with the run. If RAM/protocol
   does not allow, stop — NOT RUN is the outcome, not a lowered
   floor.
3. Implement encoder/decoder pair in scratch; exactness gate
   first: bit-exact round-trip (reconstructed PCM SHA-256 equals
   source) on every evaluated file, plus a debug assertion per
   block that the un-ranked composition sums to `S` and
   reproduces `|r_i|` exactly. Any mismatch voids the run.
4. Validation-87: exact coded bytes, full charging as in step 6
   of the mechanism. Mandatory controls, identical accounting
   and admission: (a) strided-grouping null control — blocks
   formed deterministically by stride `ceil(N/32)` through the
   leaf (same block lengths, same coding, inverse regrouping at
   decode, no extra signalling since the regrouping is a
   protocol constant): destroys temporal locality of `S` while
   preserving the leaf's residual multiset; (b) whole-leaf
   ablation — one composition for the entire leaf (`m = N`, one
   `S`, one rank): isolates per-32 local scale adaptation;
   (c) sign/magnitude-split control — magnitudes coded by the
   incumbent entropy stack as a symbol stream plus raw sign
   bits, same selector charging: isolates enumerative coding
   from a generic sign split; (d) fixed-`B` ablation is NOT
   applicable (rank length is forced by counting); instead,
   byte-alignment control — candidate charged with per-block
   byte alignment instead of per-leaf: checks the win is not a
   bit-packing artefact. If control (a) matches or beats H219
   on validation-87, the locality hypothesis is falsified even
   if bytes improve over the incumbent; if (b) matches or beats
   it, the local-adaptation claim is falsified likewise; if (c)
   matches or beats it, the enumerative claim is falsified.
   Note, disclosed: within-block shuffling is NOT a valid
   control here — H219's byte total is invariant under
   within-block permutation by construction (same `S`, same
   `B`, same nonzero count), which is itself the order-blindness
   risk recorded below.
5. Only if validation-87 beats the incumbent and all controls:
   one held-out-33 evaluation on the set that produced the
   carried total below, exact-size accounting, no retuning, no
   variant or block-size addition afterwards under this number.

## Kill / advance thresholds

Denominator: carried held-out total **90,411,667 B** (frozen
held-out-33 excerpts, e8 re-measure), used only as the gate
denominator, not re-measured here. Saving = incumbent total
bytes - admitted-candidate total bytes on that same held-out
set; if a future run measures on a different set, these byte
gates do not transfer and must be re-registered before that run.

- **Kill:** saving <= **18,082 B** (0.02% of 90,411,667 B =
  18,082.3334 B, floored) -> H219 killed, no retuning, no
  neighbouring variant under this number.
- **Advance:** saving >= **45,206 B** (0.05% of 90,411,667 B =
  45,205.8335 B, ceiled) -> H219 may proceed only to a separately
  preregistered confirmation (heldout-118 one-shot, decoder-cost
  measurement on target-class hardware) and a Greg decision;
  advance is not integration, landing, or a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed
  nor advanced; no further held-out reads under this
  preregistration.

## Falsification / kill conditions

H219 as hypothesised is falsified/killed if any of:
validation-87 fails to beat the incumbent; control (a) strided
grouping matches or beats the real mechanism there (locality
claim dead even if enumerative coding helps — that would need
its own preregistration, not a reinterpretation of H219);
control (b) whole-leaf matches or beats it (local-adaptation
claim dead); control (c) sign/magnitude split matches or beats
it (enumerative claim dead); held-out saving <= 18,082 B;
exactness fails anywhere; selector / gamma-`S` / rank-waste /
alignment overhead is material on the evaluated set (recorded,
not assumed); or measured decoder cost exceeds 64 added simple
integer ops/sample beyond the incumbent stack (big-integer
unranking counted honestly in the run protocol), needs floating
point, or needs a block-size menu, per-block escape, arithmetic
coding of the rank, or context modelling of `S` to reach its
numbers (those would be a different, separately preregistered
mechanism).

## Risks / failure modes

- Order-blindness is total within a block: H219 prices a block
  only by `(S, nonzero count)`, so all correlation, periodicity,
  and transient structure the incumbent contexts exploit is
  surrendered. This is the expected failure mode; admission
  then correctly rejects H219 on most leaves and only selector
  bits are paid.
- Rank-length waste: `ceil(log2 C(S+31,31))` wastes up to
  (just under) 1 bit per 32-sample block versus fractional-bit
  coding, and gamma coding of `S` is a universal code, not
  matched to the true `S` distribution — both are deliberate
  austerity so a win cannot be credited to a borrowed coder,
  and both may simply cost more than the mechanism earns.
- Sign bits are raw: any sign predictability (e.g. tonal
  residuals) is paid at 1 bit per nonzero sample in full.
- Blocks are aligned to leaf start with no regard to transients;
  one large residual inflates `S` for its whole block, raising
  `B` for all 32 samples (the composition class grows with `S`
  even if 31 samples are near zero).
- On short leaves the per-block gamma overhead and leaf-end
  alignment padding are proportionally larger; exact admission
  bounds the damage to the selector, but such leaves then
  contribute nothing.
- Big-integer unranking cost grows with residual bit depth
  (24-bit leaves give larger `S` and `B` than 16-bit); if the
  decoder-cost cap above is breached on either slice, H219 is
  killed as specified even if bytes improve.

## Modal outcome (estimate, not measured)

Estimate only, no data behind it beyond the priors above:
roughly 80-90% probability H219 is killed at or before the
held-out gate (most likely validation-87 fails to beat the
incumbent after controls, or admission fires too rarely to
reach 18,082 B), roughly 10-15% inconclusive band, under 5%
advance past 45,206 B. These are honest prior estimates for
planning, not measurements and not a gain claim.

## Decoder determinism / exactness

Fully deterministic integer arithmetic: block partition, gamma
decoding, rank length `B(S, m)`, combinadic unranking, and sign
placement are exact functions of `N` and the transmitted bits;
reconstruction is bit-exact by the bijection argument above.
No floating point, no randomness (the strided control's
regrouping is a protocol constant and never enters the H219
stream), no platform-dependent ordering, no dependence on the
Laplace hypothesis for correctness.

Checker: `python3 check_t2.py` -> PASS, rc=0 (recorded after run; rerun after appending this line also rc=0).
