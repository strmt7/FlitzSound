# H220 preregistration — wave375 T2 — PREREGISTERED NOT RUN

## H220 title

**H220 — Per-leaf exact-admitted finite-field GF(p) linear-recurrence
coding of incumbent residuals with a sparse exact exception list**
(p = 2,147,483,647 = 2^31 − 1, order d ∈ {1,2,3,4}).

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY in this
lane, HEAD `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`, freeze F2:
nothing lands, no branch/PR/tag/release. **Status: NOT RUN.
No compression gain is claimed or measured. No data was read**
(no corpus, held-out, validation, or audio read of any kind; no
build, training, or encoding was performed). This is
preregistration only. Any future run requires, in order: freeze
F2 / form-2 sequencing resolved, a Greg decision authorising a
gated re-encode, and the RAM protocol then in force satisfied in
full; if protocol or RAM does not allow, H220 stays NOT RUN and
no floor is lowered to run it.

Context carried in (not re-measured here): frozen held-out total
90,411,667 B, −5.36% vs FLAC-8, −0.99% vs Monkey's −c5000,
+1.15% vs OptimFROG max — NOT SOTA. Pooled/component directions
are closed negative at scale and are not reopened. AI Mode 3 and
h48 are integrated previously; H220 adds no model and no training.

## Distinctness / non-duplication check (performed before writing)

Method: grepped prior wave `SUMMARY.md` and `T2/REPORT.md` files
under `~/workspace/flitzsound-work/wave*/` for H-series titles,
read the H219 report's (wave374 T2) non-duplication list in full
for H200–H218, and ran keyword counts over 550 markdown files
under `wave3*/**/*.md`. For H1–H199 the method was title/keyword
level only: harvested `H<n> — <title>` lines from those files
(108 distinct numbers recovered that way; the rest are cited in
prose form) plus the keyword counts below. This is not a full
body audit of H1–H219; a body audit of the nearest priors is
required before any future run, and a duplicate found there
voids H220 rather than reinterpreting it.

Titles checked against, H210–H219 (verbatim in substance):

- H210 — Encoder-transmitted future log-scale knot trajectory as
  entropy context (context-only)
- H211 — Frozen-table interleaved rANS coding of the residual
  magnitude-tier symbol substream only
- H212 — Sorted residual-magnitude profile with exact
  multiset-permutation order coding
- H213 — Frozen residual-prototype codebook component with exact
  correction
- H214 — Per-leaf exact-admitted integer 5/3 lifting
  wavelet-packet best-basis decomposition
- H215 — Delay-embedding nearest-neighbour successor prediction
  of incumbent residuals with exact correction
- H216 — Decoder-derivable previous-block similarity spanning-tree
  (MST) differential coding
- H217 — Quadtree coding of the residual (time × bitplane)
  magnitude-bit matrix plus raw sign stream
- H218 — E8-lattice coarse component plus exact integer
  correction, both substreams coded by the incumbent entropy stack
- H219 — Per-leaf exact-admitted L1-norm enumerative coding of
  incumbent residuals (blocks of 32, Elias gamma S+1, combinadic
  rank, raw sign bits)

Earlier titles also checked (nearest in spirit, from the same
grep): H200 online kernel-LMS predictor, H201 gradient-boosted
tree predictor, H202 echo-state reservoir predictor, H203
symbolic-regression predictor, H204 integer normalizing-flow
transform, H205 Kalman coefficient tracking, H206 empirical-copula
CDF recalibration, H207 matrix-product-state probability model,
H208 parity-split entropy coding, H209 coprime-modulus (CRT)
residual split, H188 second-stage residual AR whitening, H139
per-leaf GCD factorisation, H150 sign-run + magnitude split,
H168 modulo-M wrapped-residual decomposition, H35 BWT
permutation, H57 coset-syndrome sign binning, H66 move-to-front
recoding.

Keyword evidence over the 550 `wave3*/**/*.md` files:
"berlekamp" 0 files, "finite field" 0, "galois" 0,
"linear recurrence" 0, "GF(" 0 in the SUMMARY/T2 subset.
No title above describes a recurrence over a finite field, and
none codes a leaf as (recurrence coefficients + initial state +
sparse exception list).

### Why H220 is a different mechanism, not a parameter tweak

- vs H219 (L1 enumerative): H219 is order-blind within a block
  and codes a magnitude composition; H220 is maximally
  order-sensitive, codes no magnitudes and no norm, and its
  payload is an algebraic generator plus exceptions. A win for
  one implies nothing for the other.
- vs H188 (integer AR whitening) and predictor lanes
  H200–H203/H205/H215: those predict in the integers/reals and
  entropy-code a dense correction for (nearly) every sample.
  H220 predicts by exact congruence modulo a prime, where
  coefficient quantisation cannot drift (the recurrence is
  exact in GF(p) or the sample is an exception), and pays
  nothing per conforming sample — only a sparse exception list.
  The failure mode is correspondingly different: a handful of
  non-conforming samples is cheap, a small dense error on every
  sample is fatal, the exact opposite of dense-correction lanes.
- vs H209 (CRT split) / H168 (modulo-M wrap) / H57
  (coset-syndrome sign binning): those remap each residual value
  independently through residues. H220 never splits a value; the
  modulus defines the arithmetic of a cross-sample recurrence,
  and each residual is recovered whole.
- vs H212/H217/H218/H213/H216/H214/H210/H211: no sorting, no
  bitplanes, no lattice split, no codebook, no graph, no
  transform, no transmitted context trajectory, no ANS table.
  Inside an admitted H220 leaf the incumbent entropy stack is
  not used at all.
- Closed directions not reopened: no pooled compression (single
  leaf, single channel, no cross-file state), no component
  decomposition, no trained model, no synthetic training data.

## Hypothesis (unmeasured)

Sustained tonal / periodic material (organ, synth pads, looped
or held notes, mains hum) can leave incumbent residuals that are
quasi-periodic with an exact algebraic structure the incumbent
predictor only approximates: a sum of a few discrete sinusoids
satisfies a low-order linear recurrence exactly, and over GF(p)
that recurrence has exact coefficients with no rounding drift,
so a long leaf could be described by ≤4 coefficients, ≤4 initial
values, and exceptions only where the tone starts, stops, or is
perturbed. Honest prior: weak. Real residuals carry noise,
vibrato, and amplitude drift, any of which makes exceptions
dense, and each exception costs 31 bits plus position bits —
far more than the incumbent's per-sample cost — so H220 can win
only on leaves that are almost exactly recurrent. Exact-size
admission bounds the loss to the charged selector bit per leaf.
The controls below decide whether any win is really finite-field
recurrence rather than generic leaf selection.

## Exact mechanism (frozen; no grid, no fitted parameters)

Per leaf, per channel, exact-admitted against the incumbent.
Leaf boundaries, predictor, and all common leaf-header fields are
unchanged; `r[0..L-1]` are the leaf's incumbent residuals, `L`
known to the decoder from existing syntax.

1. Eligibility: encoder rejects the leaf (incumbent emitted) if
   `L < 64`, if any `|r_i| > 1,073,741,823` (= (p−1)/2), or if
   no candidate below is solvable. Map `u_i = r_i mod p` in
   `[0, p)`. Decoder inverse: `r_i = u_i` if `u_i ≤ (p−1)/2`,
   else `r_i = u_i − p`; eligibility makes this exact.
2. Candidate generation (encoder only; choice not transmitted,
   coefficients are): for each `d ∈ {1,2,3,4}` and each start
   `s ∈ {d, ⌊L/4⌋, ⌊L/2⌋, ⌊3L/4⌋}` (distinct values with
   `s + d ≤ L`), solve the `d` equations
   `u_i = Σ_{j=1..d} c_j · u_{i−j} (mod p)` for `i = s..s+d−1`
   over GF(p) by exact Gaussian elimination; singular systems
   are skipped. At most 16 candidates; no other candidates, no
   Berlekamp–Massey, no search over `p` or `d` beyond this set.
   For each candidate compute the exact payload bits (step 4)
   over the whole leaf; pick the smallest, tie-break smaller
   `d`, then smaller `s`.
3. Exceptions: for `i ≥ d`, predicted
   `û_i = Σ c_j · u_{i−j} mod p` uses the actual decoded
   `u` values (so an exception corrects the state and errors
   never propagate). Position `i` is an exception iff
   `û_i ≠ u_i`; its delta is `(u_i − û_i) mod p ≠ 0`.
   The first `d` samples are never exceptions (initial state).
4. Charged syntax, all counted, bit-packed in this order:
   - 1-bit per-leaf selector (charged on every leaf, admitted
     or not; if the format's actual selector cost is larger,
     the larger actual cost is charged and recorded);
   - if selector = 1: `d−1` in 2 bits; coefficients
     `c_1..c_d`, 31 bits each; initial state `u_0..u_{d−1}`,
     31 bits each; exception count `E` in
     `w = ⌈log2(L−d+1)⌉` bits (fixed width, `L,d` known);
     exception positions `i_1 < … < i_E` (each in `[d, L)`)
     as Elias gamma codes of gaps `g_1 = i_1 − d + 1`,
     `g_k = i_k − i_{k−1}` (each ≥ 1, gamma cost
     `2⌊log2 g⌋+1` bits; no trailing gap, `E` is known);
     exception deltas, 31 bits each, in position order;
   - zero padding bits to the next byte boundary at leaf end,
     charged. No other side information exists: `p`, the
     candidate set, and all widths above are protocol constants.
   Payload bits =
   `2 + 62d + w + Σ_k (2⌊log2 g_k⌋+1) + 31E`, plus selector
   and padding as stated. Common header bytes identical in both
   alternatives are counted in both totals in any run audit.
5. Exact-size admission: candidate leaf total bytes =
   `⌈(selector_bits + payload_bits)/8⌉` (+ any container
   overhead if the format imposes it, charged identically);
   incumbent leaf total is its exact coded bytes including its
   own padding. Emit the smaller; **ties go to the incumbent**.
   No per-block escape, no variant menu under this number.
6. Decoder cost (arithmetic estimate, not measured): per
   sample ≤ `d ≤ 4` multiply-adds mod p (64-bit intermediates,
   one Mersenne reduction), plus O(1) exception-list advance.
   Cap: ≤ 4 added MACs/sample and no floating point, no table
   larger than the `d` coefficients/state; breaching the cap
   in an implementation kills H220 regardless of bytes.

### Exact reversible decoding argument

The decoder knows `L`, reads the selector, and if 1 reads `d`,
coefficients, and initial state at fixed widths, then `E` at
known width `w`, then `E` gamma gaps (prefix-free, so positions
are recovered exactly and the bit position is known), then `E`
31-bit deltas. It then reconstructs `u_0..u_{d−1}` from the
initial state and each `u_i` (`i ≥ d`) as `û_i` plus its delta
(mod p) if `i` is a listed exception, else `û_i` — exactly the
encoder's `u_i`, since deltas were defined as the difference and
state uses actual values. The eligibility bound makes
`u_i ↦ r_i` a bijection onto the admitted residual range.
Exactness depends on nothing about the hypothesis: every
eligible leaf round-trips bit-exactly, conforming or not; only
the byte total depends on how sparse exceptions are.

## Data

- Real, licence-verified corpus audio only. Splits are referred
  to generically here — a validation split for the
  mechanism/control check and a frozen held-out split for the
  byte gate — and neither was read for this preregistration.
- No synthetic data for selection or gain evidence (synthetic
  sequences may be used only as decoder unit tests, never
  counted). Nothing is fitted, so no training split is used and
  none may be used to add variants, orders, or primes.
- The frozen held-out split stays untouched unless validation
  passes all controls and a separate authorisation is given.
  One held-out evaluation under this preregistration.
- Under freeze F2 nothing here authorises any run or data read.

## Evaluation protocol (future, gated; not executed here)

1. Body-audit nearest priors (H57, H139, H150, H168, H188,
   H209, H212, H218, H219) and incumbent syntax for duplication;
   a duplicate voids H220. Also confirm no patent/licence issue
   is introduced by the implementation approach before landing
   anything (none is asserted here either way).
2. Confirm freeze/form-2 sequencing, Greg's authorisation, and
   the RAM protocol in force before any encode; record memory
   samples with the run. If RAM/protocol does not allow, stop —
   NOT RUN is the outcome, not a lowered floor.
3. Implement encoder/decoder pair in scratch; exactness gate
   first: bit-exact round-trip (reconstructed PCM SHA-256 equals
   source) on every evaluated file, plus per-leaf assertion that
   reconstructed residuals equal incumbent residuals. Any
   mismatch voids the run.
4. Validation split: exact coded bytes, full charging as in
   step 4–5. Mandatory controls, identical accounting and
   admission:
   - (a) **Shuffled/strided null**: residuals within each leaf
     permuted by a fixed deterministic pseudo-random permutation
     (splitmix64 seeded by leaf index, frozen in the run
     protocol) before candidate generation and coding, inverse
     permutation at decode, no extra signalling. Preserves the
     leaf's residual multiset, destroys temporal recurrence.
     (A mere reversal is not a valid null: a reversed recurrent
     sequence is also recurrent.)
   - (b) **Dense-exception ablation**: same candidates and
     syntax, but a 31-bit delta transmitted for every `i ≥ d`
     (E forced to L−d, positions implicit): isolates whether
     sparsity, not the recurrence parametrisation, carries any
     win.
   - (c) **Order-1 ablation**: candidate set restricted to
     `d = 1`: isolates whether order > 1 matters.
   - (d) **Random-coefficient null**: coefficients drawn from
     the same fixed PRNG instead of solved, same `d` menu and
     accounting: any win here indicates accounting leakage.
   If (a) or (d) matches or beats H220 on validation, the
   recurrence hypothesis is falsified even if bytes improve
   over the incumbent; if (b) matches or beats it, the
   sparsity claim is falsified likewise.
5. Only if validation beats the incumbent and all controls:
   one frozen held-out evaluation, exact-size accounting, no
   retuning and no variant addition afterwards under this number.

## Kill / advance thresholds

These are the standing H-series gates, stated exactly:
**kill threshold <= 18,082 B** and **advance threshold
>= 45,206 B**, applied to the saving (incumbent total bytes −
admitted-candidate total bytes) on the frozen held-out set
whose carried incumbent total is 90,411,667 B (0.02% of which
is 18,082.3334 B, floored to 18,082; 0.05% is 45,205.8335 B,
ceiled to 45,206). That denominator is carried, not re-measured
here; if a future run measures on a different set, these byte
gates do not transfer and must be re-registered before that run.

- Saving <= 18,082 B → H220 killed, no retuning, no
  neighbouring variant (other `p`, `d`, candidate starts, or
  exception widths) under this number.
- Saving >= 45,206 B → H220 may proceed only to a separately
  preregistered confirmation and a Greg decision; advance is
  not integration, landing, or a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed
  nor advanced; no further held-out reads under this
  preregistration.

## Failure modes

- Dense exceptions from noise/vibrato/drift make every leaf
  lose; admission rejects almost everywhere and only selector
  bits are paid (the expected outcome on most material).
- Candidate starts all land on perturbed segments, so solved
  coefficients are wrong even where a clean recurrence exists
  elsewhere in the leaf (frozen candidate set cannot adapt).
- Singular systems on near-silent or purely periodic leaves
  shrink the candidate pool; silence is already near-free for
  the incumbent, so no win is available there anyway.
- 31-bit deltas and 62d-bit coefficient/state overhead dominate
  short leaves; `L < 64` leaves are excluded, longer leaves may
  still not amortise overhead.
- Accounting leakage: selector, padding, or common-header costs
  undercharged would fake a win — controls (a)/(d) and the
  full-charging audit exist to catch exactly this.
- Implementation risk: mod-p arithmetic or gap decoding bugs
  break exactness; the SHA-256 gate voids such a run rather
  than letting it report bytes.

## Falsification / kill conditions

H220 as hypothesised is falsified/killed if any of: validation
fails to beat the incumbent; shuffled null (a) or
random-coefficient null (d) matches or beats the real mechanism
on validation; dense ablation (b) matches or beats it; the
held-out saving is <= 18,082 B; exactness fails anywhere; or
the decoder-cost cap is breached. No reinterpretation under
this number after any of these.

## Revisit conditions

Revisit only if: (i) a future incumbent change leaves residuals
with demonstrably more exact periodic structure (measured, on
validation, before any new preregistration); (ii) exception
deltas can be coded materially cheaper than 31 bits by a
mechanism that is itself preregistered and charged (that would
be a new H number, not a retune of H220); or (iii) Greg directs
a tonal/synthetic-heavy corpus where the prior is stronger.
Absent one of these, a killed H220 stays killed.

**NOT RUN. No compression gain claimed. No data read.**
