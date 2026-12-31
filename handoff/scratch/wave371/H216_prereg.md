# H216 preregistration — wave371 T2 — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound` HEAD `feda993` (verified
read-only, `git rev-parse --short HEAD`), freeze F2: land NOTHING, no
commits, scratch only at `~/workspace/flitzsound-work/wave371/`.
**Status: NOT RUN. No compression gain is claimed or measured.**
No encoding, training, fitting, corpus/held-out audio read, or heavy-RAM
work was performed in this lane; this is preregistration only, and any
future run needs a gated re-encode after freeze F2 / form-2 sequencing
and a Greg decision.

## Numbering and non-duplication check (performed before writing)

- Scratch search: `wave370/track2_h215/H215_PREREG.md` is the latest
  H item (H215, delay-embedding nearest-neighbour successor prediction);
  wave369 = H214, wave368 = H213. Title extraction over
  `wave*/**/*.md` headings recovered H100–H215 (batch files H115–H186
  checked by their `## Hnnn` headings), maximum 215.
- `grep -R "H216"` over `wave3*/**/*.md` before this file: no matches.
  Therefore H216 is the next free number.
- Keyword file counts over `wave3*/**/*.md` (bounded grep, this lane):
  "spanning tree" 0, "graph transform" 0, "graph Laplacian" 0,
  "minimum spanning" 0, "Delaunay" 0, "Voronoi" 0, "lattice" 0.
  This is title/keyword-level evidence, not a full body audit of
  H1–H215; a body audit of nearest priors is required before any
  future run, and a duplicate found there voids H216.

### Non-duplication note — distinctness from nearest priors

H216 (below) codes each residual block as exact differences along a
spanning tree whose edges are derived, identically by encoder and
decoder, from the *value-similarity structure of the previous decoded
block*. No tree, offset, index, or parameter is transmitted per block.

- H215 delay-embedding NN successor prediction: predicts a sample from
  successors of nearest delay-vectors in causal history. H216 makes no
  prediction and uses no delay embedding; it re-represents a whole
  block as root + tree-edge differences, with parents fixed by the
  previous block's similarity graph.
- H156/H160/H164/H169/H173/H177 segment-copy family and H124
  transient template: copy a contiguous past segment with charged
  offset/gain/transposition/etc. H216 copies no segment, transmits no
  offset, and its parent relation is a non-contiguous graph over
  positions within the block, not a time shift.
- H212 sorted-magnitude + multiset-permutation coding: sorts magnitudes
  within the same block and codes the permutation. H216 does not sort,
  codes signed differences (not magnitudes), and its structure comes
  from the previous block, so no permutation/order information is sent.
- H208 parity-split coding: conditions odd residuals on decoded even
  neighbours in fixed position order. H216's parent of a position is
  data-dependent (previous-block similarity), generally not a temporal
  neighbour, and differences replace the coded values.
- H213 frozen residual-prototype codebook / H146 sparse learned atoms /
  H65 damped-sinusoid atoms: fitted/transmitted templates subtracted
  with charged index/gain. H216 fits nothing, has no codebook or atoms,
  and transmits no per-block selection beyond the per-leaf admission
  selector charged below.
- H140 grammar dictionary, H127 pitch-synchronous split, H151 comb/
  allpass reverb generation: symbol grammar / fixed-lag periodicity /
  recursive generation. H216 uses none of these; its only repeated-
  pattern assumption is persistence of *which positions have similar
  residual values* from one block to the next.
- Closed directions are not reopened: no pooled many-song compression
  (structure is within one file, previous block only), no D1 non-causal
  FIR prediction (no future sample predicts any sample; the tree uses
  only already-decoded data, though block decoding buffers one block).

## Hypothesis (unmeasured)

In steady or periodic passages the incumbent residual sequence repeats
its *value-similarity pattern* block to block even when exact values
drift: positions whose residuals were close in the previous block tend
to be close again in the current block. Coding current residuals as
differences along a minimum-spanning-tree (MST) of previous-block
similarity should therefore produce a difference stream with lower
exact coded size than the incumbent sequential residual stream, at zero
transmitted structure cost. Honest prior: weak-to-moderate. The
incumbent predictor already removes much temporal structure, block-to-
block similarity may not persist at the chosen block size, and root +
difference range widening may eat any gain. That is what the falsifier
controls below are for.

## Exact mechanism

Per leaf, exact-admitted against the incumbent (selector charged):

1. Partition the leaf's incumbent residuals (predictor unchanged), per
   channel, into consecutive blocks of B residuals,
   B in {32, 64} (validation-selected, frozen before any held-out read;
   final partial block uses its true length, incumbent-coded).
2. First block of a leaf: incumbent coding (no previous block).
3. For each later block t with residuals r[0..B-1] and previous decoded
   block p[0..B-1] (same channel, same leaf; if leaf/channel boundaries
   intervene, incumbent coding), build a deterministic MST over
   positions 0..B-1 with integer edge weight
   w(i,j) = |p[i] - p[j]| + alpha * |i - j|,
   alpha in {0, 1, 4, 16} (validation-selected, frozen; units are
   residual LSBs per position step). Prim's algorithm from root
   position 0, all arithmetic integer (int64), ties broken by
   (weight, parent index, child index) lexicographically smallest.
   This yields parent[i] for i != 0 and a Prim visit order in which
   every parent precedes its children.
4. Code, in Prim visit order, the root value r[0] and differences
   d[i] = r[i] - r[parent[i]] with the incumbent exact integer entropy
   coder (same coder, applied to this reordered difference stream;
   any coder state adaptation follows visit order identically at both
   ends). No tree information is transmitted: the decoder rebuilds the
   identical tree from p, which it has already decoded exactly.
5. Admission: per leaf, encoder computes exact total coded bytes of
   incumbent vs H216 representation including the charged selector
   (1 bit per leaf, or the format's existing selector cost if larger —
   whichever is actually charged, recorded in the run protocol), and
   emits the smaller; ties go to the incumbent. A leaf whose difference
   values fall outside the incumbent coder's accepted symbol range is
   incumbent-coded (no range extension under this number).
6. No fitted parameters, no training, no AI model: the only free
   choices are (B, alpha) from the frozen grid above, selected on
   validation-87 only. Estimated decoder cost (arithmetic estimate,
   not measured): naive Prim is O(B^2) integer edge evaluations per
   block, i.e. about B/2 = 16–32 simple integer ops/sample for
   B in {32, 64}, plus O(B) reconstruction; no floating point.
   MACs/sample: not applicable (no AI / no multiply-accumulate model);
   the alpha*|i-j| term is one integer multiply per edge evaluation,
   already counted in the ops estimate. Encoder search cost is not
   capped at this phase but must be reported if run.

## Data

- Real, licence-verified corpus audio only (corpus-449 splits as
  recorded: train-244 / validation-87 / heldout-118; frozen held-out-33
  excerpts for the byte gate below). No synthetic data for selection or
  gain evidence; the shuffled/random controls below are deterministic
  transforms of the same real residuals used only as falsifiers, never
  as evidence of gain.
- (B, alpha) selection on validation-87 only; train-244 is not needed
  (nothing is fitted) and must not be used to widen the grid after
  validation. One held-out evaluation under this preregistration.
- Under freeze F2 nothing here authorises any run, corpus read, or
  gated re-encode.

## Protocol (future, gated; not executed here)

1. Body-audit nearest priors (H65, H124, H140, H146, H156 family,
   H208, H212, H213, H215) for duplication; duplicate voids H216.
2. Implement encoder/decoder pair in scratch; exactness gate first:
   bit-exact round-trip (reconstructed PCM SHA-256 equals source) on
   every evaluated file, plus encoder/decoder tree agreement asserted
   per block in a debug build. Any mismatch voids the run.
3. Validation-87: evaluate the frozen (B, alpha) grid by exact coded
   bytes with full selector charging; pick the best cell. Mandatory
   controls at the selected cell, same accounting: (a) shuffled
   previous block (fixed-seed permutation of p before tree building),
   (b) sequential path tree parent[i]=i-1, (c) fixed-seed random
   spanning tree, (d) previous block from a different file position
   (mismatched-texture control). If any control matches or beats the
   real mechanism on validation-87, the similarity-persistence
   hypothesis is falsified even if bytes improve.
4. Only if validation-87 beats the incumbent and all controls: one
   held-out evaluation on the set that produced the carried total
   below, exact-size accounting, no retuning afterwards.

## Kill / advance thresholds

Denominator known from the H215 registry entry: carried held-out total
**90,411,667 B** (frozen held-out-33 excerpts, e8 re-measure), used
only as the gate denominator, not re-measured here. Saving =
incumbent total bytes − admitted-candidate total bytes on that same
held-out set; if a future run measures on a different set, these byte
gates do not transfer and must be re-registered before that run.

- **Kill:** saving ≤ **18,082 B** (0.02% of 90,411,667 B =
  18,082.3334 B, floored) → H216 killed, no retuning, no grid
  extension, no neighbouring variant under this number.
- **Advance:** saving ≥ **45,206 B** (0.05% of 90,411,667 B =
  45,205.8335 B, ceiled) → H216 may proceed only to a separately
  preregistered confirmation (heldout-118 one-shot, decoder-cost
  measurement on target-class hardware) and a Greg decision; advance
  is not integration, landing, or a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed nor
  advanced; no further held-out reads under this preregistration.

## Falsification / kill conditions

H216 as hypothesised is falsified/killed if any of: validation-87 best
cell fails to beat the incumbent; any control in step 3 matches or
beats the real mechanism there; held-out saving ≤ 18,082 B; exactness
or tree agreement fails anywhere; difference range exceeds the
incumbent coder on a material share of leaves (recorded, not assumed);
or decoder cost exceeds 64 added simple integer ops/sample, needs
floating point, or needs grid widening to reach its numbers.

## Risks

- Similarity persistence may be an artefact of steady passages already
  handled by the incumbent predictor, leaving nothing for the tree.
- Difference-stream entropy-coder adaptation in Prim visit order may
  behave worse than sequential order, offsetting smaller differences.
- Root value and long tree paths can widen the symbol range; exact
  admission protects bytes per leaf but selector bits are still paid.
- Block buffering adds one block of decode latency within a leaf;
  frame independence/seek semantics must be confirmed unchanged before
  any integration discussion.
- Alpha/B grid is small by design; a near-miss must not be rescued by
  widening under this number.

## Decoder determinism / exactness

Fully deterministic integer arithmetic: edge weights, Prim tie-breaks,
visit order, and differences are exact integers (int64 intermediates;
residual and difference magnitudes bounded by the incumbent format's
symbol range check in step 5, with incumbent fallback). The decoder
derives the identical tree from the identical previous block, so
reconstruction r[i] = r[parent[i]] + d[i] is bit-exact by induction
from the root. No floating point, no randomness, no platform-dependent
ordering anywhere in the mechanism.
