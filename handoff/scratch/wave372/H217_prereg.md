# H217 preregistration — wave372 T2 — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound` HEAD `feda993` (verified
read-only this lane), freeze F2: land NOTHING, no commits, scratch only
at `~/workspace/flitzsound-work/wave372/`.
**Status: NOT RUN. No compression gain is claimed or measured.**
No encoding, training, fitting, corpus/held-out audio read, or heavy-RAM
work was performed in this lane. Any future run requires, in order:
freeze F2 / form-2 sequencing resolved, a Greg decision authorising a
gated re-encode, and the RAM protocol then in force satisfied in full
(for the form-2 gate that is GAP-3 F: 5 consecutive 30 s samples with
MemAvailable ≥ 2,097,152 kB, fresh confirmation after any below-floor
drop; the floor is never lowered to run H217). If protocol or RAM does
not allow, H217 stays NOT RUN.

## Numbering and non-duplication check (performed before writing)

- Read wave371 `SUMMARY.md` and `H216_prereg.md` in full: H216
  (decoder-derivable previous-block similarity spanning-tree / MST
  differential coding) is the latest H item. Grep of wave3* SUMMARY /
  markdown for H200–H216 confirms one new H per wave through H216,
  and `H217` had no matches in wave3* markdown before this file.
  Therefore H217 is the next free number.
- Title survey: extracted `## H<n>` headings over `wave*/**/*.md`
  (H1–H9, H11, H13, H115–H210 recovered by heading; H211–H216 by
  their preregistration files / wave summaries). No title describes
  quadtree, significance-map, or two-dimensional partition coding.
- Keyword file counts over `wave*/**/*.md` (bounded grep, this lane):
  "quadtree" 0, "octree" 0, "Morton" 0, "Z-order" 0,
  "bit interleav*" 0, "Cartesian tree" 0, "Stern" 0, "mediant" 0;
  and over `wave3*/**/*.md`: "significance map" 0,
  "significance bitmap" 0, "quad-tree" 0.
  Caveat, stated plainly: this is title/keyword-level evidence, not a
  full body audit of H1–H216 (several early lanes, e.g. H10/H12 and
  parts of H14–H114, were recovered only via later summaries/keyword
  lists, which inflate some other terms' counts). A body audit of the
  nearest priors below is required before any future run, and a
  duplicate found there voids H217 rather than reinterpreting it.

### Distinctness from nearest priors

H217 (below) codes, per leaf and channel, the binary matrix of
residual-magnitude bits over (time × bitplane) as a recursive
two-dimensional quadtree of homogeneous rectangles, plus a raw sign
stream. Nothing is fitted, predicted, copied, or transmitted beyond
the charged selector, plane count, quadtree node codes, and signs.

- H216 previous-block MST differential coding: data-dependent parent
  graph from the previous block, signed differences coded. H217 has
  no graph, no parent/difference relation, no previous-block input;
  its partition is of the current leaf's own bit matrix, and the
  transmitted node codes are the information, not a reordering.
- H208 parity-split / H141 polyphase split: fixed even/odd temporal
  subsequences with neighbour conditioning. H217 splits neither by
  parity nor by a fixed subsequence; rectangles adapt in both time
  and bitplane extent to homogeneity, with charged structure.
- H116 bit-reversed scan, H161 scan-order selector, H189 stride
  reordering, H191 boustrophedon scan: permutations of coding order
  over an unchanged symbol set. H217 permutes nothing; homogeneous
  rectangles are represented by one node code instead of per-cell
  bits, which is a different symbol stream with its own charged cost.
- H212 sorted-magnitude + multiset-permutation coding: sorts within
  the leaf and codes the permutation. H217 preserves time order,
  sorts nothing, and codes no permutation.
- H150 sign-run + magnitude split, H193 exponent/mantissa split,
  H131 sparse-outlier + dense-core split, H209 CRT split: one-
  dimensional value decompositions into component streams. H217
  does not decompose values; magnitude bits stay in place in a 2-D
  matrix and only their spatial homogeneity is exploited.
- H143 wavelet-packet / H214 adaptive wavelet-packet best-basis,
  H163 lapped MDCT-like, H118 cosine-like lifting: reversible
  transforms to new coefficient values, tree charged where adaptive.
  H217 applies no transform and creates no coefficients; its tree
  partitions the original magnitude-bit matrix, not subbands.
- H195 frame-cluster decode order, H154 onset-anchored boundaries,
  H159/H172/H176 trend components: frame/leaf-level restructuring or
  subtracted trend. H217 acts inside one leaf on bit cells only.
- H140 grammar dictionary, H156-family segment copy, H213 prototype
  codebook, H146 sparse atoms: repeated-pattern references with
  charged indices/offsets. H217 references no pattern, past segment,
  or codebook entry.
- Predictor / probability lanes (H199–H207, H210, H211, H215):
  H217 changes no prediction and no probability model; it is an
  alternative exact representation of the same residuals, admitted
  only on exact coded size.
- Closed directions are not reopened: no pooled many-song
  compression (single leaf, single channel), no D1 non-causal FIR
  (no prediction at all; the leaf is buffered exactly as the
  incumbent leaf already is), no synthetic training data.

## Hypothesis (unmeasured)

Residual magnitude bits are not scattered uniformly over the
(time × bitplane) plane: loud passages form contiguous time ranges
with high planes set, quiet/silent passages form large all-zero
rectangles spanning many planes, and within a steady passage the
highest set plane changes slowly. A quadtree that spends one short
node code on each homogeneous rectangle should therefore represent
the magnitude-bit matrix in fewer exact bytes than the incumbent
per-bit bitplane stack on leaves with strong 2-D clustering, even
after charging every node code and the raw sign stream.
Honest prior: weak. The incumbent stack already entropy-codes bits
with contexts, which prices long zero runs cheaply; raw (uncontexted)
node codes and raw sign bits may well lose everywhere. Exact-size
admission bounds the loss to the charged selector; the controls
below decide whether any win is really 2-D homogeneity.

## Exact mechanism (frozen; no grid, no fitted parameters)

Per leaf, per channel, exact-admitted against the incumbent:

1. Let `r[0..N-1]` be the leaf's incumbent residuals (predictor and
   leaf boundaries unchanged), `N` known to the decoder from the
   existing syntax. Let `P` = bit-length of `max |r[t]|`
   (`P = 0` iff all residuals are zero). If `P > 31`, the leaf is
   incumbent-coded (no range extension under this number).
2. Form the binary matrix `S[t][p]`, `t in [0,N)`, `p in [0,P)`,
   where `S[t][p]` is bit `p` of `|r[t]|` (p = 0 is the LSB plane).
   The matrix plus signs determines every residual exactly.
3. Quadtree coding of `S` by recursive rectangular partition,
   depth-first pre-order, children in fixed order
   (low-time/low-plane, low-time/high-plane, high-time/low-plane,
   high-time/high-plane, skipping empty children):
   - A node covering rectangle `[t0,t1) × [p0,p1)` that is
     homogeneous (all 0 or all 1) is a leaf of the tree.
   - A non-homogeneous node with area > 1 splits at
     `tm = t0 + ceil((t1-t0)/2)` and `pm = p0 + ceil((p1-p0)/2)`,
     except that an axis of extent 1 does not split (so a 1×k or
     k×1 rectangle splits into two children, a general rectangle
     into up to four).
   - Node codes are a fixed prefix code written as a raw bitstream:
     `0` = homogeneous zero, `10` = homogeneous one, `11` = split.
     A 1×1 node is homogeneous by definition and uses `0`/`10`;
     the decoder knows each rectangle's extent, so no code is
     ambiguous and no split code can appear at area 1 in a valid
     stream (encoder must never emit it; decoder rejects it).
4. Sign stream: for each `t` with `r[t] != 0`, in increasing `t`,
   one raw bit (0 = positive, 1 = negative), appended after the
   quadtree bitstream in the same raw bitstream. No sign context,
   no entropy coding of node codes or signs under this number —
   that austerity is deliberate, so a win cannot be credited to a
   borrowed context model.
5. Charged syntax, all counted in exact bytes: 1-bit per-leaf
   selector (or the format's existing selector cost if larger,
   whichever is actually charged, recorded in the run protocol),
   5-bit `P`, the quadtree + sign bitstream padded to a byte
   boundary, and any flush/alignment bytes the container requires.
   Admission: encoder computes exact total coded bytes of incumbent
   vs H217 for the leaf including all of the above and emits the
   smaller; ties go to the incumbent. If `P = 0`, H217 is just
   selector + `P` (empty matrix, no signs) and competes on that
   exact size like any other leaf.
6. No training, no AI model, no free parameters to select: the
   split rule, child order, prefix code, and raw sign stream above
   are the whole mechanism. Decoder cost (arithmetic estimate, not
   measured): node visits are bounded by twice the number of tree
   leaves, tree leaves partition the `N×P` matrix, so worst-case
   visits are `O(N·P)`; the run must record actual node visits per
   sample and the kill cap below applies. No floating point, no
   multiplication in the decoder path beyond index arithmetic.

## Data

- Real, licence-verified corpus audio only (corpus-449 splits as
  recorded: train-244 / validation-87 / heldout-118; frozen
  held-out-33 excerpts for the byte gate below). No synthetic data
  for selection or gain evidence; the shuffled/permuted controls
  below are deterministic transforms of the same real residuals,
  used only as falsifiers, never as evidence of gain.
- Nothing is fitted, so train-244 is not used at all and must not
  be used to add variants. Validation-87 is the mechanism/control
  check; heldout-118 stays untouched unless H217 advances and a
  separate confirmation is preregistered. One held-out-33
  evaluation under this preregistration.
- Under freeze F2 nothing here authorises any run, corpus read, or
  gated re-encode.

## Protocol (future, gated; not executed here)

1. Body-audit nearest priors (H116, H131, H141, H143, H150, H161,
   H189, H191, H193, H208, H212, H214, H216) and the incumbent
   bitplane syntax for duplication; a duplicate voids H217.
2. Confirm freeze/form-2 sequencing, Greg's authorisation, and the
   RAM protocol in force (see header) before any encode; record
   MemAvailable samples with the run. If RAM/protocol does not
   allow, stop — NOT RUN is the outcome, not a lowered floor.
3. Implement encoder/decoder pair in scratch; exactness gate
   first: bit-exact round-trip (reconstructed PCM SHA-256 equals
   source) on every evaluated file, plus a debug assertion that
   the decoded matrix/signs reproduce `r[t]` per leaf. Any
   mismatch voids the run.
4. Validation-87: exact coded bytes, full charging as in step 5
   of the mechanism. Mandatory controls, identical accounting and
   admission: (a) raw row-major `S` bits + signs (no tree),
   (b) binary split on time only (segment tree over columns),
   (c) binary split on bitplane only, (d) fixed-seed shuffled
   time columns before quadtree coding (signs follow their
   columns; inverse permutation at decode), (e) fixed-seed
   shuffled bitplane rows. If any control matches or beats H217
   on validation-87, the 2-D homogeneity hypothesis is falsified
   even if bytes improve over the incumbent.
5. Only if validation-87 beats the incumbent and all controls:
   one held-out-33 evaluation on the set that produced the
   carried total below, exact-size accounting, no retuning,
   no variant addition afterwards under this number.

## Kill / advance thresholds

Denominator: carried held-out total **90,411,667 B** (frozen
held-out-33 excerpts, e8 re-measure), used only as the gate
denominator, not re-measured here. Saving = incumbent total bytes
− admitted-candidate total bytes on that same held-out set; if a
future run measures on a different set, these byte gates do not
transfer and must be re-registered before that run.

- **Kill:** saving ≤ **18,082 B** (0.02% of 90,411,667 B =
  18,082.3334 B, floored) → H217 killed, no retuning, no
  neighbouring variant under this number.
- **Advance:** saving ≥ **45,206 B** (0.05% of 90,411,667 B =
  45,205.8335 B, ceiled) → H217 may proceed only to a separately
  preregistered confirmation (heldout-118 one-shot, decoder-cost
  measurement on target-class hardware) and a Greg decision;
  advance is not integration, landing, or a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed
  nor advanced; no further held-out reads under this
  preregistration.

## Falsification / kill conditions

H217 as hypothesised is falsified/killed if any of: validation-87
fails to beat the incumbent; any control in protocol step 4
matches or beats the real mechanism there; held-out saving
≤ 18,082 B; exactness fails anywhere; `P > 31` fallback or
selector/`P`/padding overhead is material on the evaluated set
(recorded, not assumed); or measured decoder cost exceeds 64
added simple integer ops/sample, needs floating point, or needs
entropy-coded node codes / sign contexts to reach its numbers
(those would be a different, separately preregistered mechanism).

## Risks

- The incumbent contextual bitplane stack may already price
  homogeneous regions near-optimally, leaving the raw node codes
  nothing to win; this is the expected failure mode.
- Raw sign bits discard whatever sign context the incumbent uses,
  which can swamp a genuine magnitude-matrix win on dense leaves.
- Checkerboard-like low planes (noise LSBs) force deep splitting
  toward per-cell codes at ~2 bits/cell worst case; exact
  admission protects bytes per leaf but selector bits are paid.
- Leaf length `N` and plane count `P` are rarely powers of two;
  the ceil-midpoint rule is exact but rectangle shapes are
  irregular, which may fragment homogeneous regions at edges.
- A near-miss must not be rescued by adding node-code contexts,
  sign contexts, or split-rule variants under this number.

## Decoder determinism / exactness

Fully deterministic integer/bit arithmetic: rectangle extents,
split points, child order, and prefix codes are exact functions of
`N`, `P`, and the decoded node codes; signs are read in time order
for exactly the columns the decoded matrix marks non-zero.
Reconstruction `|r[t]| = sum_p S[t][p]·2^p` with the sign bit is
bit-exact by construction. No floating point, no randomness
(controls' fixed seeds are encoder-side falsifiers only and never
enter the H217 stream), no platform-dependent ordering.
