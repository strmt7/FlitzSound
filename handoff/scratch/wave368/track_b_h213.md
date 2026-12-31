# H213 preregistration — wave368 Track B — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound`, HEAD `feda993` (verified
read-only this lane), freeze F2: land NOTHING, no commits, no heavy
encodes, no held-out/corpus audio reads. Scratch only:
`~/workspace/flitzsound-work/wave368/track_b_h213.md` plus its checker.
**Status: NOT RUN. No compression gain is claimed or measured.**
No training, fitting, encoding, or corpus access was performed.

## Numbering and non-duplication

- Wave367 `SUMMARY.md` records H212 as its design item: "sorted
  residual-magnitude profile with exact multiset-permutation order
  coding". H212 is therefore the last used number, so H213 is next.
- `grep -R "H213" wave3*/SUMMARY.md wave367/` returned no matches
  (grep rc=1) before this file was written.
- H213 is distinct from H212 in mechanism, not just in parameters:
  H212 re-represents residual magnitudes within a leaf (sorted gap
  profile + permutation order, signs unchanged, predictor unchanged).
  H213 does no sorting, no permutation coding, and no magnitude/sign
  split. It decomposes each residual block additively into a scaled
  frozen prototype component plus an exact integer correction
  (below). The two could in principle be composed later, but neither
  is a variant of the other, and H213 must be judged standalone
  against the incumbent, not stacked on H212.
- Keyword greps over `wave3*/SUMMARY.md` for codebook, vector
  quantization, prototype vector, k-means, and LBG returned no
  matches. Nearest prior items, and why H213 is not them:
  H104 (reversible integer Walsh-sequency transform of 8-residual
  blocks — a fixed linear transform, no trained prototypes, no
  correction stream); H123 (median-filter harmonic/percussive
  residual split — signal-domain split, no codebook); H124
  (onset-aligned transient template subtraction — event-anchored
  templates, not per-block prototype selection over all residual
  blocks); H126 (16-prototype predictor-coefficient library —
  prototypes are predictor coefficients, residuals are not
  decomposed); H131 (sparse-outlier + clipped dense-core split —
  magnitude clipping, no repeated-pattern component).
- Closed directions are not reopened. Pooled many-song compression
  is not used: the codebook is a frozen decoder constant fitted on
  train-244 only (protocol below); nothing is shared between songs
  in a file or archive, and deleting a song affects nothing else.
  D1 non-causal FIR prediction is not used: the incumbent predictor
  is unchanged and no future sample value predicts any sample. The
  encoder's prototype/gain choice for a block does inspect that
  whole block (as in any transform/block coding), so decoding is
  block-buffered; that latency is disclosed under Risks, and the
  correction stream makes reconstruction exact regardless.

## Mechanism

**H213 — frozen residual-prototype codebook component with exact
correction, exact-admitted per leaf.**

Direction: component decomposition + repeated pattern + small AI.
The codebook is a tiny trained model (at most 256 x 32 int16 values
= 16 KiB, see decoder cap) of recurring residual-block shapes
(e.g. attack/decay contours the incumbent predictor leaves behind);
each block's residual is split into a repeated-pattern component
(scaled prototype) and a novel component (exact correction).

Per leaf, the incumbent predictor and residual values r[i] are
unchanged. Residuals are partitioned into consecutive blocks of
length L, L in {16, 32} (validation-selected, protocol below). A
final partial block always uses the zero prototype (no index, no
gain transmitted for it; its correction equals its residual).

For each full block, the encoder chooses either:

- index 0: zero prototype, component c[j] = 0, correction e[j] = r[j]; or
- index k in 1..K, K in {64, 256} (validation-selected), and a
  signed integer gain_q in [-2^24, 2^24], giving component
  c[j] = (gain_q * p[k][j]) >> 12, where p[k][j] is the frozen
  int16 prototype entry with |p[k][j]| <= 16384, the product is
  exact 64-bit integer arithmetic, and >> is arithmetic shift
  (floor for negative products — defined explicitly so encoder and
  decoder agree bit-exactly on every platform). Correction
  e[j] = r[j] - c[j], exact integer, possibly larger than r[j];
  that is allowed and is charged through its true coded size.

The correction stream e is coded with the incumbent residual
entropy coding, with contexts computed from the reconstructed true
residual history exactly as the incumbent computes them (the
decoder reconstructs r[j] = c[j] + e[j] before moving on, so this
needs no extra transmitted information). Only the coded symbol
changes, r -> e; the entropy coder itself is untouched.

Encoder search (encoder cost is not capped at this phase, but the
rule must be deterministic and frozen before validation): for each
block, evaluate index 0 and every (k, gain_q) candidate where
gain_q starts from the least-squares gain for that prototype
rounded to integer, plus a preregistered local neighbourhood of
gain_q offsets around it; score each candidate by exact coded
block bytes (index bits + gain bytes + correction bytes as
actually coded, not an entropy estimate); emit the smallest, ties
to index 0, then to the smallest k, then smallest |gain_q|.
Prototype sign is folded into gain_q, so the codebook stores one
sign canonicalisation per shape.

Codebook fitting (future, gated; not done here): deterministic
Lloyd/k-means clustering of train-244 residual blocks only,
normalised per block to max-abs 16384 with sign canonicalisation
(first max-abs entry positive), zero/near-zero blocks excluded by
a preregistered threshold. The exact init rule, iteration cap,
distance, empty-cluster rule, int16 quantisation rounding, and
duplicate-prototype handling must be recorded in the run protocol
before fitting. Duplicates, if any, stay in the table and index
bits are still charged at nominal K — no hidden saving from a
shrunk effective codebook. Real, licence-verified corpus audio
only; no synthetic data for fitting, selection, or gain evidence.

## Hypothesis (unmeasured)

The incumbent predictor leaves structured leftovers — repeated
attack/decay/oscillation contours — that per-sample adaptive
entropy coding pays for sample by sample. A scaled prototype can
absorb the repeated shape in one index+gain, leaving a smaller,
less structured correction. The honest prior is weak: index bits
alone cost ceil(log2(K+1))/L bits per sample (7/32 = 0.22
bits/sample at K=64, L=32; 9/16 = 0.56 at K=256, L=16) before
gain bytes and selector/flush overhead, prototype mismatch can
inflate the correction, and an ideal incumbent already captures
much of this structure through contexts. Any gain can only come
from measured exact bytes on real data, not from this argument,
and may be zero or negative — which is what the kill gate is for.

## Exact-size admission (all side information charged)

Admission is **per leaf, exact-size, with incumbent fallback**:

- Candidate leaf cost = selector bits (incumbent vs H213, at true
  coded size in the leaf header, not assumed free) + for every
  full block: fixed-length index bits, exactly ceil(log2(K+1))
  bits per block (index 0 included — opting out of a prototype
  still costs its index) + gain_q bytes as actually coded by the
  incumbent exact integer coding whenever index > 0 (omitted only
  for index 0 and the final partial block) + correction stream
  bytes as actually coded + entropy-coder final state / flush
  bytes for every substream + any length fields needed to delimit
  substreams + byte-alignment padding to the leaf boundary.
- Incumbent leaf cost = incumbent coded leaf bytes including its
  own header, flush, and alignment, measured the same way.
- The encoder emits the smaller; **ties go to the incumbent**. No
  leaf can grow.
- The frozen codebook costs 0 bytes per file (decoder constant);
  its exact size (K x L x 2 bytes, max 16 KiB) is disclosed as
  decoder footprint in any future run report. A transmitted or
  per-file-adapted codebook variant is explicitly out of scope for
  H213 and would need a new preregistration charging every table
  byte. No other side information exists: block length L and K are
  format-level constants of the selected configuration, and if a
  future format instead signals them per file/leaf, those bits
  must be charged in that design's accounting.
- Whole-file accounting in any future run must additionally charge
  file/frame headers unchanged, and report selector, index, gain,
  correction, flush/state, length-field, and padding bytes as
  separate line items so overhead cannot hide inside a substream.
  Prototype hit rate (fraction of blocks with index > 0) and mean
  |gain_q| are reported as diagnostics, never as gain evidence.

## Decoder cost cap

Cap: **<= 2 added MACs/sample** (hard cap, not a target), counted
over the whole leaf decode beyond the incumbent path. The design
uses 1 multiply per sample (gain_q * p[k][j], 64-bit) plus a shift
and an add; the cap of 2 leaves headroom for indexing arithmetic
but nothing more. No per-sample division, no floating point, no
search at the decoder. Added memory: the frozen codebook
(<= 16 KiB) plus one block buffer. If a future implementation
exceeds the cap, needs division/floating point, or is not
bit-exact on every sample, H213 is killed regardless of size.

## Selection protocol (train-244 / validation-87 / heldout-118)

- **Train-244 only**: fit the frozen codebook(s) for each (L, K)
  cell by the deterministic procedure recorded before fitting.
  No validation or held-out data in fitting. Real,
  licence-verified corpus audio only; no synthetic data.
- **Validation-87 only**: select (L, K) from the 4-cell grid
  L in {16, 32} x K in {64, 256} by exact total coded bytes under
  per-leaf admission. The full 4-cell grid is reported, not just
  the winner, to expose selection noise. One selection decision,
  frozen before any held-out access; no re-selection after seeing
  held-out numbers.
- **Controls/ablations (mandatory, same validation-87 leaves)**:
  1. Incumbent control: identical leaves coded by the incumbent
     stack (the admission baseline; saving is measured against
     this).
  2. Zero-prototype ablation: H213 machinery with index forced to
     0 for every block (selector, index bits, flushes still
     charged) — the pure overhead floor of the mechanism.
  3. Shuffled-entry ablation: each prototype's entries permuted
     under a fixed seed (same values, destroyed shape; same K, L,
     gain search, exact correction) — isolates repeated-shape
     matching from merely having a codebook of the same marginals.
  4. Random-index ablation: index chosen uniformly at random per
     block under a fixed seed (gain still exact-byte optimised for
     that index, selector/index/gain all charged) — isolates the
     value of encoder prototype selection.
- **Heldout-118 untouched** by fitting, selection, and controls,
  and no held-out-33 reading either, until/unless the validation
  result clears the advance bar below and a separate single-shot
  held-out protocol is preregistered. In this lane all three
  splits are untouched: no corpus or held-out audio was read.
- Any future run is additionally gated on freeze F2 lifting /
  form-2 completion and on Greg's explicit decision (below);
  this preregistration authorises no run by itself.

## Kill / advance thresholds

Against the carried frozen held-out total of **90,411,667 B**
(carried from prior waves, **not re-measured** in this lane):

- **Kill: saving <= 18,082 B** (18,082 / 90,411,667 =
  0.0199996...%, the series 0.02% bar; 0.02% of 90,411,667 B is
  18,082.3334 B).
- **Advance: saving >= 45,206 B** (45,206 / 90,411,667 =
  0.0500002...%, the series 0.05% bar; 0.05% of 90,411,667 B is
  45,205.8335 B).
- Between kill and advance: undecided; no integration, no
  held-out shot, revisit only under the conditions below.
- Validation-stage analogue: the same percentages (0.02% kill,
  0.05% advance) applied to validation-87 incumbent bytes gate
  whether a held-out shot may even be proposed; percentages, not
  absolute proxy bytes, transfer between corpora.

## Falsification criteria

H213 is falsified / killed if any of the following holds in a
future run conducted under this preregistration:

- Validation-87 exact saving <= 0.02% of validation incumbent
  bytes.
- The shuffled-entry or random-index control matches or beats the
  selected configuration, showing repeated-shape matching /
  prototype selection contributes nothing beyond machinery
  artefacts.
- Selector + index + gain + flush/state + length-field + padding
  overhead alone exceeds the gross correction-stream saving on
  validation-87 (the mechanism cannot pay for its own side
  information).
- Decoder cost exceeds 2 added MACs/sample, needs per-sample
  division or floating point, or reconstruction is not bit-exact
  on every sample of real validation audio.
- Any side information (selector, index, gain, state, flush,
  codebook transmission, length fields, padding) is found
  uncharged; the run is invalid, not merely adjusted.

## Risks / licence and patent caution

- **Licence/patent caution**: vector quantisation and gain-shape
  decomposition are generic ideas with a long history in speech
  coding (including formerly patented CELP-family techniques) and
  in licence-encumbered reference implementations. No existing
  code, codebooks, or tables may be copied; implementation and
  codebook must be original and fitted only on licence-verified
  train-244 audio. This preregistration asserts nothing about
  patent status. Before any implementation lands — and before
  any release consideration — a patent/licence review of the
  specific variant is required and Greg's explicit decision
  obtained.
- Weak-prior / overhead risk: index+gain overhead per block is
  large relative to plausible correction savings, especially at
  L=16 or K=256; short leaves and near-zero residual blocks will
  mostly fall back to the incumbent, capping upside.
- Codebook mismatch: prototypes fitted on train-244 may not match
  unseen material; per-leaf incumbent fallback bounds loss at
  zero per leaf by construction, which also caps upside.
  Selection overfit on the 4-cell validation grid is mitigated by
  full-grid reporting and the controls above.
- Buffering/latency: block-local prototype reconstruction delays
  sample output within the block/leaf; acceptable only if player
  latency budgets (checked separately) allow it. No streaming
  claim is made here.
- Encoder search cost is K x gain-neighbourhood exact-byte
  evaluations per block; acceptable only under the current
  compression-first phase, and must be measured/reported in any
  future run, not assumed.

## Revisit / kill conditions and Greg decision

- Kill permanently if any falsification criterion above triggers,
  or if patent/licence review finds the variant encumbered
  without an acceptable licence.
- Advance only if validation-87 saving >= 0.05% with all controls
  behaving (shuffled-entry and random-index strictly worse than
  the selected configuration, zero-prototype showing the overhead
  floor), followed by a separately preregistered single
  held-out-33 shot judged against kill <= 18,082 B / advance
  >= 45,206 B on the carried 90,411,667 B total, with
  heldout-118 still untouched unless that separate protocol says
  otherwise.
- Revisit (without held-out access) only if a materially
  different block length, codebook size, or gain representation
  changes the overhead balance, recorded as a new preregistration
  amendment before any run. Real data only in any future run; no
  synthetic-data gain claims.
- **Greg decision needed before any landing**: nothing in H213
  may be implemented in the repo, landed, or run against corpus
  or held-out audio until freeze F2 is lifted and Greg explicitly
  approves proceeding (and, separately, the patent/licence review
  above is done). Silence is not approval.

**Status: PREREGISTERED NOT RUN. No gain claimed.**
