# H218 preregistration — wave373 T2 — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound` is under freeze F2:
land NOTHING, no commits/branches/PRs/tags, scratch only at
`~/workspace/flitzsound-work/wave373/T2/`. The repo working tree and
the form-2 lock/binary were not touched by this lane.
**Status: NOT RUN. No compression gain is claimed or measured.**
No encoding, training, fitting, corpus/held-out audio read, or
heavy-RAM work was performed in this lane; this is preregistration
only. Any future run requires, in order: freeze F2 / form-2
sequencing resolved, a Greg decision authorising a gated re-encode,
and the RAM protocol then in force satisfied in full (for the
form-2 gate that is GAP-3 F: 5 consecutive 30 s samples with
MemAvailable >= 2,097,152 kB, fresh confirmation after any
below-floor drop; the floor is never lowered to run H218). If
protocol or RAM does not allow, H218 stays NOT RUN.

Context carried into this preregistration (not re-measured here):
frozen held-out-33 total 90,411,667 B, -5.36% vs FLAC-8, -0.99% vs
Monkey's -c5000, +1.15% vs OptimFROG max — NOT SOTA. Pooled /
component directions are closed negative at scale and are not
reopened below. AI Mode 3 (-0.2792% exact held-out) and h48
(-0.3203% leaf bits) are integrated; MACs/sample is the binding
constraint for AI lanes, and H218 adds no model and no per-sample
matrix work (decoder cost cap below).

## Numbering and non-duplication check (performed before writing)

- Read wave372 `H217_prereg.md` in full: H217 (quadtree coding of
  the residual time x bitplane magnitude-bit matrix) is the latest
  H item, so H218 is the next free number. Keyword grep over
  `wave3*/**/*.md` in this lane: "H218" 0 files before this file.
- Recent titles actually read in this lane (headings / preregistration
  files / wave summaries, waves 355-372 scratch):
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
  All are exact-admitted per leaf where their titles say so.
- Keyword file counts over `wave3*/**/*.md` (bounded grep, this
  lane): "lattice quant*" 0, "E8 lattice" 0, "nearest lattice" 0,
  "covering radius" 0, "checkerboard lattice" 0, "sphere-packing" 0,
  "enumerative" 0, "combinadic" 0. ("Voronoi" appears in 2 files and
  bare "E8" in many, the latter as hex-hash substrings; neither is a
  lattice-quantization title.) Title grep for lattice/quantization
  headings recovered only H115 (probability-quantization dither
  seed), H129/H133/H145 (quantized parameter menus), H140 (dictionary
  over quantized symbols), H188 (quantized AR taps) — none quantizes
  residual vectors onto a fixed geometric lattice.
  Caveat, stated plainly: this is title/keyword-level evidence plus
  the recent bodies above, not a full body audit of H1-H217. A body
  audit of the nearest priors below is required before any future
  run, and a duplicate found there voids H218 rather than
  reinterpreting it.

### Distinctness from nearest priors

H218 (below) decomposes each block of 8 consecutive incumbent
residuals in one leaf/channel additively as a scaled point of one
fixed mathematical lattice (the E8 lattice, defined from scratch
below — no codebook, no training, no transmitted table) plus an
exact integer correction, both substreams coded by the incumbent
entropy stack and the pair exact-admitted per leaf against the
incumbent. One 2-bit scale class per leaf is the only transmitted
parameter beyond the selector.

- H213 frozen residual-prototype codebook: prototypes are fitted
  vectors stored as a frozen decoder constant, selected per block by
  a charged index, correction coded. H218 stores nothing, fits
  nothing, transmits no per-block index; the coarse component is
  constrained to a fixed infinite lattice scaled by one per-leaf
  class, and its coordinates themselves are entropy-coded. A
  codebook win would not imply a lattice win or vice versa.
- H126 learned prototype predictor-coefficient library: prototypes
  are predictor coefficients. H218 changes no prediction.
- H193 exponent/mantissa split, H209 CRT split, H150 sign-run +
  magnitude split, H131 sparse-outlier + dense-core split: scalar,
  per-sample value decompositions. H218's rounding is jointly
  8-dimensional: the parity constraint coupling the 8 coordinates is
  the mechanism, and the cubic-lattice control below (scalar
  rounding, same scales) is preregistered precisely to falsify any
  claim that the joint geometry, rather than a generic coarse/fine
  split, is doing the work.
- H104 Walsh-sequency, H143/H214 wavelet(-packet), H163 MDCT-like,
  H204 normalizing flow: reversible transforms to new coefficient
  values. H218 applies no transform and creates no coefficients; it
  is an additive two-component representation of the same residuals
  in the original coordinates.
- H212 sorted-magnitude + permutation, H217 quadtree bit matrix,
  H208 parity split, H216 spanning-tree differences, H215
  delay-embedding prediction: reordering, partition, graph, or
  prediction mechanisms. H218 preserves order, partitions nothing,
  builds no graph, predicts nothing.
- Predictor / probability lanes (H200-H207, H210, H211): H218
  changes no prediction and no probability model; both substreams
  go through the incumbent stack unchanged, admitted only on exact
  coded size.
- Closed directions are not reopened: no pooled many-song
  compression (single leaf, single channel, no cross-file state; a
  pooled variant would be a different mechanism needing its own
  preregistration and a revisit condition — e.g. a passing
  single-file asset to carry — neither of which is claimed here),
  no component decomposition beyond this single additive split
  judged standalone, no D1 non-causal FIR (no prediction at all),
  no synthetic training data (nothing is trained).

## Hypothesis (unmeasured)

Incumbent residuals in a leaf mix two regimes in one symbol stream:
a coarse, locally smooth component whose 8 consecutive values are
jointly structured, and a fine component that is small and bounded
once the coarse part is removed on a lattice whose covering radius
is smaller than a cubic lattice's at the same density. Coding the
two components as separate substreams should let the incumbent
contexts price each regime better than the mixed stream — the coarse
coordinates are smoother than the residuals, the correction is
bounded and near-uniform — by enough, on some leaves, to pay for
the selector, the 2-bit scale class, and the second substream's
flush/alignment.
Honest prior: weak. The incumbent contextual stack already adapts
to local scale, the parity constraint on coarse coordinates is not
exploited by the incumbent coder (that redundancy is paid, not
harvested, under this number), and splitting one stream into two
pays flush overhead per leaf. Exact-size admission bounds the loss
to the charged selector; the controls below decide whether any win
is really lattice geometry.

## Exact mechanism (frozen; no grid, no fitted parameters)

Per leaf, per channel, exact-admitted against the incumbent:

1. Let `r[0..N-1]` be the leaf's incumbent residuals (predictor and
   leaf boundaries unchanged), `N` known to the decoder from the
   existing syntax. Partition into consecutive blocks of 8; the
   final partial block (if `N mod 8 != 0`) is padded with zero
   residuals to length 8 for the decomposition only — the decoder
   knows `N` and discards the padded positions after reconstruction,
   but the padded coordinates are coded and charged like any other
   (no free tail).
2. Scale menu, frozen: `s in {2, 4, 8, 16}`, selected per leaf by
   the encoder on exact total coded size (step 6), transmitted as a
   2-bit class. No other scales, no per-block scale, under this
   number.
3. Lattice, defined exactly: the coarse component is `s * q` where
   `q` is a point of the E8 lattice, i.e. either all coordinates of
   `q` are integers or all are half-integers (integer + 1/2), and
   the coordinate sum of `q` is an even integer. Equivalently the
   transmitted coarse vector is `q' = 2q`, an integer vector whose
   coordinates are all even or all odd and whose sum is divisible
   by 4; the coarse component is `(s/2) * q'`, an integer vector
   since `s` is even. The correction is `e = r_block - (s/2) * q'`,
   an exact integer vector. Reconstruction is `r_block =
   (s/2) * q' + e`, bit-exact for any `q'`, valid lattice point or
   not — exactness never depends on rounding quality.
4. Encoder rounding rule, frozen and deterministic (defines `q'`;
   optimality is not claimed and not needed): with `y = r_block / s`
   in exact rational arithmetic (numerators `r_i`, denominator `s`;
   no floating point anywhere in encoder or decoder):
   - Candidate A (integer coset): `a_i` = nearest integer to `y_i`,
     ties toward zero. If `sum a_i` is odd, flip the single
     coordinate with the largest `|y_i - a_i|` (ties: lowest index)
     by one step toward `y_i` (if `y_i == a_i` exactly, step toward
     zero; if `a_i == 0` and `y_i == 0`, step to `+1`), making the
     sum even.
   - Candidate B (half-integer coset): `b_i` = nearest half-integer
     to `y_i`, ties toward zero; same parity flip rule on
     `sum b_i` (an integer, since 8 half-integers sum to an
     integer) to make it even.
   - Choose the candidate with smaller squared distance
     `sum (y_i - q_i)^2` compared in exact rational arithmetic;
     ties go to candidate A. Emit `q' = 2q`.
   The decoder never rounds; it reads `q'` and `e` and adds.
5. Coding: the `q'` coordinates of all blocks, in block order then
   coordinate order, form substream 1; the `e` coordinates in the
   same order form substream 2. Each substream is coded by the
   incumbent residual entropy stack exactly as if it were a residual
   sequence (same contexts, same adaptation, fresh state per
   substream per leaf — no state sharing with the incumbent stream
   or between substreams under this number). No parity-aware coding
   of `q'`, no bounded-alphabet coding of `e`: that austerity is
   deliberate, so a win cannot be credited to a borrowed coder.
6. Charged syntax, all counted in exact bytes: 1-bit per-leaf
   selector (or the format's existing selector cost if larger,
   whichever is actually charged, recorded in the run protocol),
   2-bit scale class, both substreams' exact coded bytes including
   each substream's flush/alignment/padding bytes and any container
   overhead, and the coded cost of padded tail coordinates.
   Admission: encoder computes exact total coded bytes of incumbent
   vs H218 for the leaf including all of the above (trying all four
   scale classes) and emits the smaller; ties go to the incumbent.
7. No training, no AI model, no free parameters to select: the
   lattice, rounding rule, scale menu, block size 8, and substream
   order above are the whole mechanism. Decoder cost (arithmetic
   estimate, not measured): per sample, one shift/multiply by the
   constant `s/2`, one integer add, plus the incumbent stack's cost
   now paid on two symbols per sample instead of one — that doubling
   of entropy-stack symbol count is the real decoder cost and is
   capped by the kill condition below. No floating point, no MACs
   beyond the single constant multiply, nothing trained.

## Data

- Real, licence-verified corpus audio only (corpus-449 splits as
  recorded: train-244 / validation-87 / heldout-118; frozen
  held-out-33 excerpts for the byte gate below). No synthetic data
  for selection or gain evidence; the shuffled-coordinate control
  below is a deterministic transform of the same real residuals,
  used only as a falsifier, never as evidence of gain.
- Nothing is fitted, so train-244 is not used at all and must not
  be used to add variants or scales. Validation-87 is the
  mechanism/control check; heldout-118 stays untouched unless H218
  advances and a separate confirmation is preregistered. One
  held-out-33 evaluation under this preregistration.
- Under freeze F2 nothing here authorises any run, corpus read, or
  gated re-encode.

## Evaluation protocol (future, gated; not executed here)

1. Body-audit nearest priors (H104, H126, H131, H150, H193, H204,
   H208, H209, H212, H213, H214, H216, H217) and the incumbent
   entropy-stack syntax for duplication; a duplicate voids H218.
2. Confirm freeze/form-2 sequencing, Greg's authorisation, and the
   RAM protocol in force (see header) before any encode; record
   MemAvailable samples with the run. If RAM/protocol does not
   allow, stop — NOT RUN is the outcome, not a lowered floor.
3. Implement encoder/decoder pair in scratch; exactness gate first:
   bit-exact round-trip (reconstructed PCM SHA-256 equals source)
   on every evaluated file, plus a debug assertion per block that
   `q'` satisfies the lattice constraint (all-even or all-odd
   coordinates, sum divisible by 4) and `(s/2) * q' + e` reproduces
   `r_block`. Any mismatch voids the run.
4. Validation-87: exact coded bytes, full charging as in step 6 of
   the mechanism, scale class chosen per leaf on exact size as
   specified (that choice is part of the mechanism, not a tuning
   step; the menu itself is frozen). Mandatory controls, identical
   accounting and admission: (a) cubic-lattice control — scalar
   rounding `q'_i = 2 * round(r_i / s)` (ties toward zero), same
   scale menu, same two-substream coding: this isolates E8 joint
   geometry from a generic coarse/fine split; (b) fixed-seed
   shuffled coordinates within each block before decomposition
   (inverse permutation at decode, permutation not transmitted —
   seed is a protocol constant): destroys joint 8-D structure while
   preserving marginals; (c) single-stream control — `q'` and `e`
   interleaved into one incumbent-coded stream, same selector/scale
   charging: isolates the two-substream split; (d) scale class
   fixed to `s = 4` for all leaves (2 bits still charged): checks
   the per-leaf scale choice is not carrying the result. If control
   (a) or (b) matches or beats H218 on validation-87, the lattice
   geometry hypothesis is falsified even if bytes improve over the
   incumbent; if (c) matches or beats it, the two-substream claim
   is falsified likewise.
5. Only if validation-87 beats the incumbent and all controls: one
   held-out-33 evaluation on the set that produced the carried
   total below, exact-size accounting, no retuning, no variant or
   scale-menu addition afterwards under this number.

## Kill / advance thresholds

Denominator: carried held-out total **90,411,667 B** (frozen
held-out-33 excerpts, e8 re-measure), used only as the gate
denominator, not re-measured here. Saving = incumbent total bytes
- admitted-candidate total bytes on that same held-out set; if a
future run measures on a different set, these byte gates do not
transfer and must be re-registered before that run.

- **Kill:** saving <= **18,082 B** (0.02% of 90,411,667 B =
  18,082.3334 B, floored) -> H218 killed, no retuning, no
  neighbouring variant under this number.
- **Advance:** saving >= **45,206 B** (0.05% of 90,411,667 B =
  45,205.8335 B, ceiled) -> H218 may proceed only to a separately
  preregistered confirmation (heldout-118 one-shot, decoder-cost
  measurement on target-class hardware) and a Greg decision;
  advance is not integration, landing, or a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed
  nor advanced; no further held-out reads under this
  preregistration.

## Falsification / kill conditions

H218 as hypothesised is falsified/killed if any of: validation-87
fails to beat the incumbent; control (a) cubic lattice or (b)
shuffled coordinates matches or beats the real mechanism there
(geometry claim dead even if a coarse/fine split helps — that would
need its own preregistration, not a reinterpretation of H218);
control (c) matches or beats it (two-substream claim dead);
held-out saving <= 18,082 B; exactness fails anywhere; selector /
scale-class / dual-flush / padded-tail overhead is material on the
evaluated set (recorded, not assumed); or measured decoder cost
exceeds 64 added simple integer ops/sample beyond the incumbent
stack, needs floating point, or needs parity-aware `q'` coding,
bounded-alphabet `e` coding, per-block scales, or a larger scale
menu to reach its numbers (those would be a different, separately
preregistered mechanism).

## Risks / failure modes

- The incumbent contextual stack may already price local scale
  changes near-optimally, leaving the decomposition nothing to win;
  this is the expected failure mode.
- The lattice parity constraint is pure redundancy to the incumbent
  coder: `q'` coordinates carry ~1 bit/block of constraint the
  coder cannot see, paid in full under this number.
- Two substreams pay two flush/alignment overheads per leaf and
  double the entropy-stack symbol count; on short leaves this can
  swamp any per-symbol gain, and exact admission then correctly
  rejects H218 almost everywhere (selector bits still paid).
- The correction `e` is bounded but not small at `s = 16`, and the
  coarse stream at `s = 2` is nearly the residual itself; the
  frozen menu may simply miss the useful regime, and widening it
  after seeing validation results is prohibited under this number.
- Rounding-rule suboptimality (greedy parity flip) inflates `e`
  slightly versus true nearest-lattice-point rounding; a near-miss
  must not be rescued by a better rounding search, parity-aware
  coding, or extra scales under this number.
- Blocks are aligned to leaf start with no regard to transients; a
  transient inside a block forces a coarse component that fits
  neither side, inflating both substreams for that block.

## Decoder determinism / exactness

Fully deterministic integer arithmetic: block partition, scale
class, and substream order are exact functions of `N` and the
transmitted selector/scale bits; reconstruction
`r_block = (s/2) * q' + e` is bit-exact by construction for the
decoded integer vectors, with padded tail coordinates discarded by
known `N`. No floating point, no randomness (the shuffled control's
fixed seed is an encoder-side falsifier only and never enters the
H218 stream), no platform-dependent ordering, no dependence on
encoder rounding quality for correctness.

Checker: `python3 check_t2.py` -> PASS, rc=0 (recorded after run; rerun after appending this line also rc=0).
