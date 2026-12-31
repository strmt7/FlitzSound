# H221 preregistration — wave376 T2 — PREREGISTERED NOT RUN

## H221 title

**H221 — Per-leaf exact-admitted LSB-first reduced ordered binary
decision diagram (ROBDD) coding of incumbent residual sign/magnitude
bitplanes, with fully charged node tables and no cross-leaf state**

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY in this
lane (its `AGENTS.md` was read; HEAD observed
`feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`), freeze F2: nothing
lands, no edit/commit/push, no branch/PR/tag/release.
**Status: NOT RUN. No compression gain is claimed or measured.
No audio was read** (no corpus, held-out, validation, or audio read
of any kind; no build, encoding, or training was performed). This
is preregistration only, written from first principles plus prior
scratch. Any future run requires, in order: freeze F2 / form-2
sequencing resolved, a Greg decision authorising a gated
re-encode, and the RAM protocol then in force satisfied in full;
if protocol or RAM does not allow, H221 stays NOT RUN and no floor
is lowered to run it.

Context carried in (not re-measured here): frozen held-out-33
incumbent total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs
Monkey's −c5000, +1.15% vs OptimFROG max — NOT SOTA.
Pooled/component directions are closed negative at scale and are
not reopened (see below). D1 non-causal FIR was rejected below its
kill gate. AI Mode 3 and h48 are integrated previously; standalone
MLP and other dense-correction predictor lanes are known negatives
/ superseded; H221 adds no model, no predictor, and no training.

## Distinctness / non-duplication check (performed before writing)

Method: read the H220 report (wave375 T2) including its
non-duplication list, and ran keyword greps over the 554 markdown
files under `~/workspace/flitzsound-work/wave3*/**/*.md`.
Titles checked against, H210–H220 (exactly as found there, line
wrapping removed):

- H210 — Encoder-transmitted future log-scale knot trajectory as entropy context (context-only)
- H211 — Frozen-table interleaved rANS coding of the residual magnitude-tier symbol substream only
- H212 — Sorted residual-magnitude profile with exact multiset-permutation order coding
- H213 — Frozen residual-prototype codebook component with exact correction
- H214 — Per-leaf exact-admitted integer 5/3 lifting wavelet-packet best-basis decomposition
- H215 — Delay-embedding nearest-neighbour successor prediction of incumbent residuals with exact correction
- H216 — Decoder-derivable previous-block similarity spanning-tree (MST) differential coding
- H217 — Quadtree coding of the residual (time × bitplane) magnitude-bit matrix plus raw sign stream
- H218 — E8-lattice coarse component plus exact integer correction, both substreams coded by the incumbent entropy stack
- H219 — Per-leaf exact-admitted L1-norm enumerative coding of incumbent residuals (blocks of 32, Elias gamma S+1, combinadic rank, raw sign bits)
- H220 — Per-leaf exact-admitted finite-field GF(p) linear-recurrence coding of incumbent residuals with a sparse exact exception list

Keyword evidence over those 554 files (files containing the term,
case-insensitive substring unless stated): "binary decision" 0,
"decision diagram" 0, "zero-suppressed" 0, "ZDD" 0, "ROBDD" 0,
"boolean function" 0, "H221" 0 before this file, and word-boundary
"BDD" 0 (a substring grep for "BDD" matched 2 files only inside
longer words). No title above describes representing a residual
bitplane as a Boolean function of the sample-index bits, merging
identical subfunctions, or transmitting a decision-diagram node
table.

**Caveat (binding):** for H1–H199 distinctness is established at
title/keyword level only, via the H210–H220 reports' harvested
title lists, their cited nearest priors, and the keyword counts
above — not by a full body audit of H1–H199 (nor of every
H200–H220 body). A body audit of the nearest priors (at minimum
H35 BWT permutation, H57 coset-syndrome sign binning, H66
move-to-front recoding, H104 Walsh-sequency, H139 per-leaf GCD
factorisation, H150 sign-run + magnitude split, H163 MDCT-like,
H168 modulo-M wrapped-residual decomposition, H188 second-stage
residual AR whitening, H200–H220 as listed, and the incumbent
entropy-stack syntax) is required before any future run; a
duplicate found there voids H221 rather than reinterpreting it.

### Why H221 is a different mechanism, not a parameter tweak

- vs H217 (quadtree time × bitplane): nearest neighbour, and
  genuinely different. A quadtree recursively partitions a
  contiguous rectangle of the (time × bitplane) matrix and pays
  for each region; identical bit patterns in non-adjacent regions
  are coded again. H221 treats each plane separately as a Boolean
  function `f(x_0,…,x_{k-1})` of the sample-index bits and merges
  *isomorphic subfunctions wherever they occur*, adjacent or not,
  and deletes tests whose two branches agree. Sharing is by
  functional equivalence, not spatial partition; there is no
  rectangle, no quadtree node, and no raw sign stream (sign is
  just one more plane, charged identically).
- vs H212/H219 (sorted profile / L1 enumerative): H221 never
  sorts, codes no multiset, norm, composition, or rank, and is
  fully order-sensitive through the index bits.
- vs H213 (frozen prototype codebook) and the closed
  pool/component directions: nothing is fitted, no prototype,
  pattern library, dictionary, or node cache is carried within or
  between leaves/files; every node table is built from this leaf
  alone and charged in full in this leaf. Subfunction sharing is
  within-leaf syntax, not component decomposition of sounds and
  not pooled compression, and must not be extended into either
  under this number.
- vs H214/H104/H163 (wavelet-packet / Walsh / MDCT-like
  transforms) and H204 (normalizing flow): no transform, no
  coefficients, no basis; values are recovered bit-plane by
  bit-plane exactly as integers.
- vs H215/H200–H203/H205 (predictors), D1 non-causal FIR
  (rejected), standalone MLP / AI lanes: no prediction, no model,
  no training, no correction stream. Inside an admitted H221 leaf
  the incumbent entropy stack is not used at all.
- vs H210/H211 (transmitted context trajectory / rANS table),
  H206/H207 (CDF recalibration / MPS probability model), H208
  (parity split): no probability model, context, or entropy coder
  of any kind; the payload is an explicit node table.
- vs H216 (spanning-tree differences), H218 (E8 lattice), H220
  (GF(p) recurrence + exceptions), H209/H168/H57 (residue/coset
  remaps), H139 (GCD factorisation): no graph over blocks, no
  lattice split, no recurrence, no modulus, no factorisation.
  H221's only structure is equality of Boolean subfunctions of
  index bits, LSB-first.

## Hypothesis (unmeasured)

Some leaves' incumbent residuals are near-exactly periodic or
self-similar at power-of-two lags (held tones, loops, periodic
excitation the predictor approximates but does not annihilate).
For a plane that repeats exactly with period `2^m`, the plane as
a function of index bits depends only on `x_0..x_{m-1}`, so its
ROBDD has at most `2^m − 1` nodes regardless of leaf length, and
near-periodic planes share most subfunctions. The incumbent
entropy stack, coding sample-by-sample with local contexts,
cannot charge such a leaf once for a repeated subfunction. Honest
prior: weak. Real residual planes carry noise that breaks
subfunction equality, a single flipped bit can split merged nodes
along its whole path, the node-table syntax below is deliberately
crude (explicit level + two child references per node), and
leaves periodic enough to have tiny ROBDDs are usually already
cheap for the incumbent. Exact-size admission bounds the loss to
the charged selector bit per leaf. The controls below decide
whether any win is really subfunction sharing.

## Exact mechanism (frozen; no grid, no fitted parameters)

Per leaf, per channel, exact-admitted against the incumbent.
Leaf boundaries, predictor, and all common leaf-header fields are
unchanged; `r[0..L-1]` are the leaf's incumbent residuals, `L`
known to the decoder from existing syntax.

1. Eligibility: encoder rejects the leaf (incumbent emitted) if
   `L < 64`, if `B > 31` (step 2), or if `(B+1)·k > 256`
   (decoder-cost cap, step 6). Let `k = ceil(log2 L)`,
   `N = 2^k`; positions `i ≥ L` are padding, defined as residual
   0, and discarded by the decoder. `k`, `N` are derived from
   `L`, never transmitted.
2. Planes: `B = 0` if all `r_i = 0`, else
   `B = floor(log2 max_i |r_i|) + 1`. There are `B+1` planes:
   plane 0 is the sign plane (`1` iff `r_i < 0`); planes
   `1..B` are magnitude bitplanes (`bit (p−1)` of `|r_i|` for
   plane `p`). Padding positions have all plane bits 0. No
   zigzag, Gray code, or other value remap.
3. ROBDD per plane (encoder construction; decoder only
   evaluates): variables are the index bits in the fixed order
   `x_0, x_1, …, x_{k-1}` (least-significant index bit first —
   frozen, no order menu, no per-leaf order choice). The plane
   is the Boolean function `f(i) = plane bit at position i` for
   `i in [0,N)`. Reduce by exactly two rules: merge isomorphic
   nodes (same variable, same low child, same high child) and
   delete nodes whose low and high children are identical.
   Terminals are the constants 0 and 1. No complement edges, no
   cross-plane sharing, no sharing between leaves.
4. Charged syntax, all counted, bit-packed in this order:
   - 1-bit per-leaf selector (charged on every leaf, admitted
     or not; if the format's actual selector cost is larger, the
     larger actual cost is charged and recorded);
   - if selector = 1: `B` in 6 bits; then for each plane
     `p = 0..B` in order: node count `n_p` in `k` bits
     (`0 ≤ n_p ≤ N−1`, since reduction only removes nodes from
     the complete tree); then `n_p` node records, each consisting
     of variable index `j` in `ceil(log2 k)` bits and low/high
     child references, each in `ceil(log2(n_p+2))` bits, where
     references `0..n_p−1` index this plane's node records in
     transmitted order, `n_p` denotes terminal 0, and `n_p+1`
     denotes terminal 1; then one root reference in
     `ceil(log2(n_p+2))` bits with the same convention;
   - zero padding bits to the next byte boundary at leaf end,
     charged. No other side information exists: variable order,
     plane definition, and all widths above are protocol
     constants or derived from `L` and the transmitted `B`, `n_p`.
   Payload bits =
   `6 + Σ_p [ k + n_p·(ceil(log2 k) + 2·ceil(log2(n_p+2)))
   + ceil(log2(n_p+2)) ]`, plus selector and padding as stated.
   Common header bytes identical in both alternatives are counted
   in both totals in any run audit. Every syntax, side-information,
   and table cost is charged; there is no model or table outside
   this accounting.
5. Exact-size admission: candidate leaf total bytes =
   `ceil((selector_bits + payload_bits)/8)` (+ any container
   overhead if the format imposes it, charged identically);
   incumbent leaf total is its exact coded bytes including its
   own padding. Emit the smaller; **ties go to the incumbent**.
   Only admitted if exact coded size strictly improves. No
   per-block escape, no variant menu under this number.
6. Decoder cost (arithmetic estimate, not measured): per sample,
   per plane, traverse from the root, at each node of variable
   `j` following bit `j` of the sample index; levels strictly
   increase along any path, so at most `k` node steps per plane,
   `(B+1)·k ≤ 256` node steps per sample by eligibility, integer
   operations only, no floating point, tables bounded by the
   transmitted node records. Breaching this cap in an
   implementation kills H221 regardless of bytes. The decoder
   must validate before use: every reference in range, every
   variable index `< k`, levels strictly increasing along every
   path (else fail closed, no partial output trusted).

### Exact reversible decoding argument

The decoder knows `L`, hence `k` and `N`; reads the selector,
and if 1 reads `B` (6 bits), then per plane `n_p` (`k` bits),
which fixes the child/root reference width
`ceil(log2(n_p+2))`, then the `n_p` node records and root
reference at fixed widths — so the bit position after each plane
is known exactly and planes are parsed in order. For each
position `i in [0,L)` and plane `p`, traversing the ROBDD with
the bits of `i` yields `f(i)`, because the encoder's reduction
rules (merging isomorphic nodes, deleting equal-branch tests)
preserve the represented Boolean function exactly, and padding
positions `i ≥ L` are never output. Sign and magnitude planes
then give `|r_i|` and its sign, hence `r_i` exactly (sign plane
is 0 wherever `r_i = 0` by construction; even a crafted
sign=1, magnitude=0 decodes to 0, so no negative-zero ambiguity).
Exactness depends on nothing about the hypothesis: every eligible
leaf round-trips bit-exactly, periodic or not; only the byte
total depends on how much subfunction sharing exists. Decoding is
decoder-reproducible and lossless bit-exact by construction, and
any future run must still prove it by readback (below).

## Data

- Real, licence-verified corpus audio only. Splits are referred
  to generically here — a validation split for the
  mechanism/control check and a frozen held-out split for the
  byte gate — and neither was read for this preregistration.
- No synthetic data for selection or gain evidence (synthetic
  sequences may be used only as decoder unit tests, never
  counted). Nothing is fitted, so no training split is used and
  none may be used to add variants, orders, or syntax tweaks.
- The frozen held-out split stays untouched unless validation
  passes all controls and a separate authorisation is given.
  One held-out evaluation under this preregistration.
- Under freeze F2 nothing here authorises any run or data read.

## Evaluation protocol (future, gated; not executed here)

1. Body-audit nearest priors (listed in the caveat above) and
   incumbent syntax for duplication; a duplicate voids H221.
   Also confirm no patent/licence issue is introduced by the
   implementation approach before landing anything (none is
   asserted here either way).
2. Confirm freeze/form-2 sequencing, Greg's authorisation, and
   the RAM protocol in force before any encode; record memory
   samples with the run. If RAM/protocol does not allow, stop —
   NOT RUN is the outcome, not a lowered floor.
3. Implement encoder/decoder pair in scratch; exactness gate
   first: bit-exact round-trip (reconstructed PCM SHA-256 equals
   source) on every evaluated file, plus per-leaf assertion that
   reconstructed residuals equal incumbent residuals, plus
   malformed-node-table fuzz (out-of-range references,
   non-increasing levels) failing closed. Any mismatch voids
   the run.
4. Validation split: exact coded bytes, full charging as in
   steps 4–5. Mandatory controls, identical accounting and
   admission:
   - (a) **Shuffled-position null**: residuals within each leaf
     permuted by a fixed deterministic pseudo-random permutation
     (splitmix64 seeded by leaf index, frozen in the run
     protocol) before plane construction and coding, inverse
     permutation at decode, no extra signalling. Preserves each
     plane's popcount and the leaf's residual multiset, destroys
     index-bit subfunction structure.
   - (b) **No-sharing ablation**: same planes, order, and syntax,
     but neither reduction rule applied (complete decision tree
     node table, `n_p = N−1` per plane): isolates whether
     subfunction sharing, not the plane decomposition, carries
     any win.
   - (c) **MSB-first order ablation**: variable order reversed
     (`x_{k-1}` first), everything else identical: isolates
     whether the LSB-first (power-of-two-period) claim matters,
     as opposed to generic segment structure.
   - (d) **Raw-plane floor**: planes transmitted as raw bits
     (`(B+1)·N` bits plus the same `B`/selector/padding
     accounting, no node tables): a sanity floor — H221 must
     beat this wherever it is admitted, by construction of
     admission against the incumbent it need not, so any
     admitted leaf losing to (d) indicates accounting leakage.
   If (a) matches or beats H221 on validation, the
   subfunction-sharing hypothesis is falsified even if bytes
   improve over the incumbent; if (b) matches or beats it, the
   sharing claim is falsified likewise; if (c) matches or beats
   it, the LSB-first period claim is falsified (a generic-order
   variant would need its own preregistration).
5. Only if validation beats the incumbent and all controls:
   one frozen held-out evaluation, exact-size accounting, no
   retuning and no variant addition afterwards under this number.

## Kill / advance thresholds

These are the standing H-series gates, stated exactly:
**kill threshold <= 18,082 B** and **advance threshold
>= 45,206 B**, applied to the saving (incumbent total bytes −
admitted-candidate total bytes) on the frozen held-out-33 set
whose carried incumbent total (denominator) is 90,411,667 B
(0.02% of which is 18,082.3334 B, floored to 18,082; 0.05% is
45,205.8335 B, ceiled to 45,206). That denominator is carried,
not re-measured here; if a future run measures on a different
set, these byte gates do not transfer and must be re-registered
before that run.

- Saving <= 18,082 B → H221 killed, no retuning, no neighbouring
  variant (other variable order, complement edges, cross-plane or
  cross-leaf sharing, cheaper node syntax) under this number.
- Saving >= 45,206 B → H221 may proceed only to a separately
  preregistered confirmation and a Greg decision; advance is not
  integration, landing, or a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed
  nor advanced; no further held-out reads under this
  preregistration.

## Modal outcome and P(advance) (honest estimate)

Modal outcome: **killed**. Expected picture if ever run: H221 is
admitted on a small minority of leaves (near-silence and
near-exactly periodic leaves, most already cheap), rejected
elsewhere, and the net held-out saving lands at or below the
18,082 B kill threshold — plausibly near zero or slightly
negative once selector bits on every leaf are charged. Reasoning:
incumbent prediction already removes most exact periodicity, so
residual planes are dominated by noise-like bits whose ROBDDs are
large (node count growing roughly like `N/k` for random planes,
each node costing `ceil(log2 k) + 2·ceil(log2(n_p+2))` bits —
far above the incumbent's per-sample cost); equality of
subfunctions is brittle to single-bit perturbations; and the
leaves where sharing is exact are precisely those the incumbent
already codes for very few bytes, leaving little absolute saving
to harvest against a 45,206 B advance bar. **P(advance) ≈ 3%**
(rough range 1–5%): the tail case is a held-out slice with
substantial sustained periodic material whose residuals retain
exact power-of-two-period plane structure the incumbent prices
sample-by-sample. P(inconclusive band) ≈ 10%; P(killed) ≈ 87%.
These are priors, not measurements; no gain is claimed.

## Failure modes

- Noise breaks subfunction equality: node counts explode,
  admission rejects almost everywhere, only selector bits are
  paid (the expected outcome on most material).
- Period not a power of two, or period drifting (vibrato, tempo):
  LSB-first order sees no exact sharing; control (c) may even
  win, falsifying the order claim.
- Padding to `N = 2^k` with zero residuals creates artificial
  structure or artificial breaks at the leaf tail; charged as
  coded either way, but it can distort which leaves admit.
- Sign plane of a tonal residual is a near-square wave with a
  tiny ROBDD, tempting over-reading: the magnitude planes, not
  the sign plane, carry most bytes and are far less shareable.
- Crude node syntax (explicit level, wide references) eats the
  sharing win on medium-size diagrams; improving it afterwards
  is a new preregistration, not a retune.
- Accounting leakage: selector, `B`, node-count, root-reference,
  or padding costs undercharged would fake a win — controls
  (a)/(d) and the full-charging audit exist to catch exactly
  this.
- Implementation risk: reduction or traversal bugs, or accepting
  cyclic/non-increasing node tables, break exactness or hang the
  decoder; the SHA-256 gate and validation rules void such a run
  rather than letting it report bytes.

## Falsification / kill conditions

H221 as hypothesised is falsified/killed if any of: validation
fails to beat the incumbent; shuffled null (a) matches or beats
the real mechanism on validation; no-sharing ablation (b) matches
or beats it; the held-out saving is <= 18,082 B; exactness fails
anywhere; or the decoder-cost cap is breached. No
reinterpretation under this number after any of these.

## Revisit conditions

Revisit only if: (i) a future incumbent change leaves residuals
with demonstrably more exact power-of-two-periodic plane structure
(measured, on validation, before any new preregistration);
(ii) node-table syntax can be coded materially cheaper by a
mechanism that is itself preregistered and charged (that would be
a new H number, not a retune of H221); or (iii) Greg directs a
tonal/loop-heavy corpus where the prior is stronger. Absent one
of these, a killed H221 stays killed.

**NOT RUN. No compression gain claimed. No audio read. Nothing
landed.**
