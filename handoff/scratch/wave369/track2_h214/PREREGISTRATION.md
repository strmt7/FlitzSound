# H214 preregistration — wave369 track2 — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound`, HEAD `feda993` (given in the
task and verified read-only by `git rev-parse --short HEAD` in this lane),
freeze F2: land NOTHING, no commits, no repo modification, no experiment
run, no encoding, no training, no corpus or held-out audio reads. Scratch
only: `~/workspace/flitzsound-work/wave369/track2_h214/` containing this
file and `check.py`.
**Status: NOT RUN. No compression gain is claimed or measured.**
Light compute only was used: reading the wave368 summary and searching
prior scratch markdown for H-series titles/keywords.

## Numbering and non-duplication

### Distinctness evidence (searched, before writing this file)

1. `~/workspace/flitzsound-work/wave368/SUMMARY.md` read in full: its
   design item is H213 ("frozen residual-prototype codebook component
   with exact correction"), so H214 is the next unused number.
2. Title/number search over prior scratch: every `wave*/**/*.md` file
   under `~/workspace/flitzsound-work/` (excluding `wave369/`) was
   scanned for `H<number>` mentions; all 213 numbers H1–H213 were found
   (213 distinct numbers, none missing in 1–213), confirming the series
   is contiguous up to H213.
3. Heading search over `wave[23]*/**/*.md` track files (excluding `wt/`
   worktree copies and `wave369/`): extracted `H<number> — title`
   headings; transform-related titles found were H163 (integer lapped
   MDCT-like component), H192 (previous-residual XOR-delta transform),
   and H204 (integer normalizing-flow residual-block transform). No
   wavelet, lifting, Haar, filter-bank, subband, basis, convolution, or
   CNN heading was found.
4. Keyword search over every `wave*/**/*.md` file (excluding
   `wave369/`), file counts: "wavelet packet" 0 files, "best basis"
   0 files, "dilated" 0 files, "WaveNet" 0 files, "phase vocoder"
   0 files, "independent component" 0 files, "LZ77" 0 files. (For
   contrast, the same search found "hyperprior" in 14 files and H194 is
   a hyperprior preregistration, so no hyperprior variant is proposed
   here; "pitch-synchronous" in 13 files with H127 already covering it.)
5. Summary-line checks: `wave310/SUMMARY.md` (H104 reversible integer
   Walsh-sequency transform), `wave323/SUMMARY.md` (H123 median-filter
   harmonic/percussive residual split, H124 onset-aligned transient
   template subtraction), `wave333/SUMMARY.md` (H163 integer lapped
   MDCT-like component), `wave349/SUMMARY.md` (H194 small-AI hyperprior),
   `wave368/SUMMARY.md` (H213 residual-prototype codebook).
6. `grep -R "H214"` over `wave3*/SUMMARY.md` and `wave368/` returned no
   matches (grep rc=1) before this file was written.

### Why H214 is not a prior item

H214 (below) is a per-block adaptive integer wavelet-packet
best-basis decomposition of incumbent residuals: both children of a
node may be recursively split, the pruned tree is chosen per block by
exact coded size, and the tree itself is transmitted and charged.
Nearest prior items, and the mechanism difference:

- H213 frozen residual-prototype codebook: additive scaled-prototype
  component plus exact correction, index+gain per block. H214 has no
  codebook, no prototypes, no gain, and no correction stream; it is an
  invertible transform of the residuals themselves, so the coefficient
  count equals the residual count exactly.
- H212 sorted residual-magnitude profile with multiset-permutation
  order coding: H214 does no sorting and no permutation coding.
- H163 integer lapped MDCT-like component: a fixed lapped transform
  with overlap. H214 has no lapping/overlap, no MDCT, and its
  time-frequency tiling is not fixed — it is a charged per-block tree
  choice over packet nodes.
- H104 reversible integer Walsh-sequency transform: one fixed linear
  transform. H214's transform varies per block under a transmitted
  tree, and its basis functions are localised lifting wavelets, not
  global sequency functions.
- H68 Haar lifting (as listed among H213's nearest items): fixed Haar
  decomposition. H214 uses 5/3 lifting (predict from two neighbouring
  evens, update step — not Haar's pair average/difference), splits
  high-pass children as well as low-pass (packet, not dyadic DWT), and
  chooses the pruned tree per block by exact size with the tree
  charged. A fixed dyadic tree is only a control/ablation here, not
  the mechanism.
- H123 median-filter harmonic/percussive split and H124
  onset-aligned transient templates: signal-domain splits/templates,
  no transform tree, no coefficient stream.
- H194 hyperprior and H210 transmitted future log-scale knots:
  transmitted side information that recalibrates entropy coding of
  unchanged residuals. H214 transmits no latent and no scale field;
  the residuals are replaced by transform coefficients, and the only
  side information is the selector, the tree bits, and stream
  delimiting/flush overhead, all charged.
- H204 normalizing-flow transform: a trained nonlinear coupling
  transform. H214 is untrained, linear-integer, and its only learned/
  selected quantities are the validation-selected grid cell (below);
  no parameters are fitted to data at all.

Closed directions are not reopened. Pooled many-song compression is
not used: nothing is shared between songs, files, or leaves; each leaf
is independently decodable and deleting a song affects nothing else.
D1 non-causal FIR prediction is not used: the incumbent predictor is
unchanged and no future PCM sample predicts any sample. The transform
does inspect a whole residual block at the encoder and the decoder
must receive a whole block's coefficients before inverse-transforming
it, so decoding is block-buffered; that latency is disclosed under
Risks. Reconstruction is exact regardless (integer lifting, below).

## Mechanism

**H214 — per-leaf exact-admitted integer 5/3 lifting wavelet-packet
best-basis decomposition of incumbent residuals, tree charged,
coefficients exact-coded.**

Direction: component decomposition. Each residual block is decomposed
into time-frequency components (packet-node coefficient groups) whose
tiling adapts per block; stationary/tonal leftovers can be isolated in
deep narrowband nodes, transients in shallow wideband nodes, and the
exact-size tree choice decides per block whether that decomposition
pays for its own signalling.

Definitions, frozen by this preregistration:

- Admission unit: one incumbent leaf. The incumbent predictor and the
  true residual sequence `r[0..N-1]` per channel are unchanged. If a
  leaf contains multiple channels, the transform is applied to each
  channel's residual sequence separately and the candidate is admitted
  or rejected jointly for the whole leaf. No cross-channel coupling is
  added.
- Block partition: each channel's residuals are partitioned into
  consecutive full blocks of length `B`, `B in {512, 1024}`
  (validation-selected, protocol below), plus a final partial tail of
  length `N mod B` if non-zero. Full blocks are transformed; the tail
  is never transformed (below). A leaf with no full block cannot use
  H214 and is coded by the incumbent (the selector accounting below
  still applies conservatively).
- Node split (integer 5/3 lifting), for a node sequence `a` of even
  length `m`: evens `s[i] = a[2i]`, odds `o[i] = a[2i+1]`,
  `i = 0..m/2-1`.
  - Predict: `d[i] = o[i] - floor((s[i] + s[i+1]) / 2)` for
    `i < m/2-1`; boundary `d[m/2-1] = o[m/2-1] - s[m/2-1]`
    (replicated even).
  - Update: `s'[i] = s[i] + floor((d[i-1] + d[i] + 2) / 4)` with
    `d[-1] := d[0]` (replicated detail).
  - `floor` is mathematical floor division; division by 2 and 4 may be
    implemented as arithmetic right shift, which is floor division by
    a power of two for two's-complement integers. Encoder and decoder
    must agree bit-exactly on every platform; no floating point.
  - Children: low child `s'`, high child `d`, each of length `m/2`.
    Either child may be split again, recursively, to maximum depth
    `D`, `D in {3, 4}` (validation-selected). Minimum node length is
    `B / 2^D` (32 for B=512, D=4; 128 for B=1024, D=3).
  - Exact inverse: from `s'` and `d`, recover
    `s[i] = s'[i] - floor((d[i-1] + d[i] + 2) / 4)`, then
    `o[i] = d[i] + floor((s[i] + s[i+1]) / 2)` (boundary as above),
    then interleave. This is exact integer arithmetic; no clipping,
    wrapping, or rounding-to-nearest anywhere.
  - Coefficient growth bound: if `|a| <= M` then `|d| <= 2M` and
    `|s'| <= 2M`, so after `D <= 4` levels every coefficient satisfies
    `|c| <= 16M`. All intermediate arithmetic is signed 64-bit. A
    future run must verify the incumbent entropy coder accepts the
    full coefficient symbol range actually occurring; if it does not,
    H214 is invalid as specified (not silently clipped).
- Tree signalling: for each full block, the pruned tree is signalled
  in preorder: one decision bit per visited node at depth `< D`
  (1 = split, 0 = stop/terminal); nodes at depth `D` are terminal
  with no bit. Maximum decision bits per block is `2^D - 1`
  (7 for D=3, 15 for D=4). The decoder reads selector + decision bits
  bit by bit, so the header length is derivable from the bits
  themselves; no separate tree-length field exists or is needed.
- Coefficient order and coding: terminal nodes in preorder
  (low-to-high), coefficients within a node in position order. The
  coefficient sequence of one full block (exactly `B` coefficients —
  the transform is a bijection on the block, so the count is
  conserved) is coded as one independent substream with the incumbent
  residual entropy-coding machinery fed the coefficient sequence in
  place of residuals: context features are evaluated on the
  already-decoded coefficient history within the block, entropy state
  is fresh at each block, and the substream is flushed and
  byte-aligned at the block end (decoder knows `B`, so no block
  length field is needed). Any incumbent context feature that depends
  on true residual/PCM history rather than on the already-decoded
  symbol history and leaf constants must be disabled (held at its
  fresh/zero state) in the candidate; the exact feature mapping must
  be enumerated in the run protocol before validation, and if the
  incumbent coder cannot be driven this way, H214 is killed as
  unspecified rather than improvised.
- Tail coding: if a partial tail exists, it is coded after all
  coefficient substreams as its own substream with incumbent residual
  coding, contexts continuing from the reconstructed true residuals of
  the full blocks (decoder inverse-transforms those first), entropy
  state fresh for the tail substream, flushed/byte-aligned at the
  leaf end. A varint byte-length field for the total coefficient
  substreams precedes them whenever a tail exists, so the tail start
  is delimitable; with no tail, no length field is transmitted (leaf
  length is known from the frame). Tail existence and length are
  derived by both sides from leaf length and `B`; `B` and `D` are
  format-level constants of the selected configuration, and if a
  future format signals them per file/leaf, those bits must be
  charged in that design's accounting.
- Encoder tree search (deterministic, frozen): per full block,
  exhaustive evaluation of every pruned tree of depth at most `D`
  (26 trees for D=3, 677 trees for D=4, by `T(0)=1`,
  `T(d)=1+T(d-1)^2`). Each tree is scored in bits as
  `decision_bits + 8 * coefficient_substream_bytes` (substream bytes
  as actually coded including flush/alignment, not an entropy
  estimate). Smallest score wins; ties go to fewer decision bits, then
  to the shallower tree, then to the lexicographically smallest
  preorder decision-bit string. (Per-block bit-score minimisation is
  the defined search objective; leaf admission below uses true leaf
  bytes, so header packing rounding of at most one byte per leaf is
  accounted there, not hidden.) Encoder cost is not capped at this
  phase but must be measured and reported in any future run: the
  D=4 cell exact-codes 677 candidate trees per 1024-sample block.

No parameters are fitted to data anywhere in H214: the lifting
coefficients are the fixed 5/3 integers above, tree priors are not
used (decision bits are raw packed bits), and the only selection is
the `(B, D)` grid cell on validation-87.

## Hypothesis (unmeasured)

The incumbent predictor whitens most structure, but what remains is
non-stationary: tonal leftovers, attack/decay envelopes, and burst
noise are localised in time-frequency in ways a per-sample adaptive
entropy coder with residual-history contexts may price inefficiently.
A packet decomposition whose tiling adapts per block could concentrate
such leftovers into fewer, more predictable coefficient groups. The
honest prior is weak: a good LPC-style predictor already leaves a
near-white residual, wavelet representations are not known to beat
prediction for lossless audio, coefficient magnitude growth (up to
16x bound, above) can inflate magnitude coding, per-block entropy
state resets and flushes cost bytes, and coefficient-history contexts
are a poorer match than residual-history contexts at node boundaries.
Signalling overhead is small (at most 15 decision bits per block plus
selector/flushes), so the kill gate below is a clean test of whether
any real concentration gain exists. Any gain can only come from
measured exact bytes on real data, and may be zero or negative.

## Exact-size admission (all side information charged)

Admission is **per leaf, exact-size, with incumbent fallback**:

- Candidate leaf cost = header bytes
  `ceil((1 + total_decision_bits) / 8)`, where the 1 bit is the
  incumbent-vs-H214 selector and `total_decision_bits` sums the
  preorder decision bits over all full blocks and channels in the
  leaf (header padding to the byte boundary is inside this term)
  + coefficient-length varint bytes, charged as actually coded,
  whenever a tail exists (omitted only when no tail exists)
  + sum over full blocks of coefficient substream bytes as actually
  coded, including per-block entropy-coder flush/final-state bytes
  and byte-alignment padding
  + tail substream bytes as actually coded including its flush and
  alignment, whenever a tail exists.
- Incumbent leaf cost = incumbent coded leaf bytes including its own
  header, flush, and alignment, measured the same way. The selector
  bit is charged to the candidate only, which is conservative (a real
  format would carry the selector either way); H214 must win despite
  that charge.
- The encoder emits the smaller; **ties go to the incumbent**. No leaf
  can grow.
- There is no other side information: no codebook, no fitted table,
  no per-file adaptation, no latent, no gain. Decoder footprint added
  is one block buffer (`B` int64 values, at most 8 KiB) plus tree
  traversal state; this is disclosed, and costs 0 bytes per file.
- Whole-file accounting in any future run must additionally charge
  file/frame headers unchanged, and report selector+tree header bytes
  (with raw decision-bit count), coefficient-length varint bytes,
  coefficient substream bytes (with flush/alignment bytes separated),
  and tail bytes as separate line items so overhead cannot hide
  inside a substream. Diagnostics to report, never as gain evidence:
  fraction of leaves admitted, mean tree depth, terminal-node count
  per block, and coefficient max magnitude.

## Decoder cost cap (MACs/sample budget)

Cap: **0 added MACs/sample** (hard cap), and at most **14 added
add/subtract/shift operations per sample** in the inverse transform.
The 5/3 lifting uses no multiplications at all. Per level, inverse
update costs 3 add/subtract + 1 shift per even sample and inverse
predict costs 2 add/subtract + 1 shift per odd sample, i.e. 2.5
add/subtract + 1 shift per sample per level; at `D=4` that is 10
add/subtract + 4 shifts = 14 operations per sample worst case, less
for shallower chosen trees. No division (shifts only), no floating
point, no search at the decoder. Coefficient entropy decoding is the
incumbent machinery at incumbent cost. If a future implementation
needs any multiplication, division, or floating point in the inverse
transform, exceeds 14 added operations/sample, or is not bit-exact on
every sample, H214 is killed regardless of size.

## Selection protocol (train-244 / validation-87 / heldout-118)

Corpus split: train 244 / validation 87 / heldout 118, as in the
series. Real, licence-verified corpus audio only; no synthetic data
for selection, controls, or gain evidence (synthetic signals may be
used only for bit-exactness unit checks of the lifting inverse, never
as size evidence).

- **Train-244 only**: no parameters are fitted (see Mechanism).
  Train-244 may be used before validation only for implementation
  sanity: bit-exact roundtrip of transform+inverse on real train
  leaves and verification that occurring coefficient magnitudes fit
  the entropy coder's symbol range. No selection decision may be
  taken from train outcomes other than aborting on non-exactness or
  symbol-range failure. No validation or held-out data in this step.
- **Validation-87 only**: select `(B, D)` from the 4-cell grid
  `B in {512, 1024}` x `D in {3, 4}` by exact total coded bytes under
  per-leaf admission. The full 4-cell grid is reported, not just the
  winner, to expose selection noise. One selection decision, frozen
  before any held-out access; no re-selection after seeing held-out
  numbers.
- **Controls/ablations (mandatory, same validation-87 leaves, same
  `(B, D)` as the selected cell unless stated)**:
  1. Incumbent control: identical leaves coded by the incumbent stack
     (the admission baseline; saving is measured against this).
  2. Identity-tree ablation: H214 machinery with every block's tree
     forced to a single stop bit (no split; coefficients are the
     residuals in original order), selector/header/flush/state-reset
     overhead still charged — isolates the transform+tree from the
     coefficient-coder change (fresh per-block state, coefficient-
     history contexts).
  3. Fixed full-packet ablation: every node split to depth `D`,
     decision bits charged exactly as if transmitted — isolates
     best-basis adaptivity from merely having a packet transform.
  4. Fixed dyadic-DWT ablation: only the low child splits, to depth
     `D`, decision bits charged as if transmitted — isolates the
     packet (both-children) choice from a classic wavelet tree.
  5. Random-tree ablation: tree chosen uniformly at random from all
     pruned trees of depth at most `D` per block under a fixed seed,
     all signalling charged — isolates the value of exact-size tree
     search.
- **Heldout-118 untouched** by sanity checks, selection, and controls,
  and no held-out-33 reading either, until/unless the validation
  result clears the advance bar below and a separate single-shot
  held-out protocol is preregistered. In this lane all three splits
  are untouched: no corpus or held-out audio was read.
- Any future run is additionally gated on freeze F2 lifting / form-2
  completion and on Greg's explicit decision (below); this
  preregistration authorises no run by itself.

## Kill / advance thresholds

Against the carried frozen held-out total of **90,411,667 B**
(carried from prior waves, **not re-measured** in this lane):

- **Kill: saving <= 18,082 B** (18,082 / 90,411,667 =
  0.0199996...%, the series 0.02% bar; 0.02% of 90,411,667 B is
  18,082.3334 B).
- **Advance: saving >= 45,206 B** (45,206 / 90,411,667 =
  0.0500002...%, the series 0.05% bar; 0.05% of 90,411,667 B is
  45,205.8335 B).
- Between kill and advance: undecided; no integration, no held-out
  shot, revisit only under the conditions below.
- Validation-stage analogue: the same percentages (0.02% kill,
  0.05% advance) applied to validation-87 incumbent bytes gate
  whether a held-out shot may even be proposed; percentages, not
  absolute proxy bytes, transfer between corpora.

## Falsification criteria

H214 is falsified / killed if any of the following holds in a future
run conducted under this preregistration:

- Validation-87 exact saving <= 0.02% of validation incumbent bytes.
- The identity-tree ablation matches or beats the selected
  configuration, showing the transform/tree contributes nothing beyond
  the coefficient-coder change and machinery artefacts.
- Either fixed-tree ablation (full packet or dyadic DWT) or the
  random-tree ablation matches or beats the selected configuration,
  showing per-block best-basis adaptivity / exact-size tree search
  contributes nothing; a fixed-tree win would need a new
  preregistration, not a reinterpretation of H214.
- Header + length-varint + flush/alignment overhead alone exceeds the
  gross coefficient-stream saving on validation-87 (the mechanism
  cannot pay for its own side information).
- Decoder cost exceeds 0 added MACs/sample or 14 added
  add/subtract/shift operations per sample, needs division or floating
  point, occurring coefficients exceed the entropy coder's symbol
  range, or reconstruction is not bit-exact on every sample of real
  validation audio.
- Any side information (selector, decision bits, header padding,
  coefficient-length varint, per-block/tail flush and alignment) is
  found uncharged; the run is invalid, not merely adjusted.

## Failure modes

- Already-white residuals: if the incumbent residual has no
  time-frequency concentration left, coefficients are no sparser than
  residuals and magnitude growth plus state resets make the candidate
  lose on most leaves; admission then falls back and the measured
  saving is near zero — a clean kill, by design.
- Coefficient magnitude inflation: deep trees can grow coefficient
  magnitudes toward the 16x bound, adding magnitude planes/bits that
  swamp any concentration gain, especially on 24-bit material.
- Context mismatch: coefficient-history contexts are discontinuous at
  terminal-node boundaries and unlike the residual contexts the
  incumbent machinery was tuned for; the identity-tree ablation exists
  to expose exactly this cost.
- Per-block state reset and flush overhead: fresh entropy state every
  512/1024 samples plus byte alignment is a fixed tax per block,
  worst on short leaves and on leaves just over a multiple of `B`
  (large tail coded with a fresh state).
- Boundary artefacts: replicated-even/replicated-detail boundaries at
  every node split can create large boundary coefficients on blocks
  with strong trends; exact-size tree choice can only avoid splitting,
  not fix the boundary rule (changing it needs a new preregistration).
- Transient smearing: packet nodes spread attack energy across a
  node's support; shallow trees mitigate but the search may still
  prefer trees that hurt entropy coding in ways exact block bytes
  already price in — if so, saving stays below the kill bar.
- Encoder search cost: 677 exact-coded candidate trees per block at
  D=4 may be prohibitively slow even for archival encoding; it must be
  measured/reported, and a pruned/greedy search is a different
  mechanism requiring its own preregistration, not a silent swap.
- Buffering/latency: a block's samples are available only after its
  whole coefficient substream is decoded and inverse-transformed;
  acceptable only if player latency budgets (checked separately)
  allow it. No streaming claim is made here.
- Selection overfit: the 4-cell validation grid can pick a lucky cell;
  mitigated by full-grid reporting, the controls above, and the
  single-shot held-out rule.

## Risks / licence and patent caution

- **Licence/patent caution**: wavelet packets and 5/3 integer lifting
  are generic, long-published ideas, and related transform coding has
  a long patent history in image/video/audio standards (including
  formerly patented families around wavelet and lapped transforms).
  No existing code, tables, or reference implementations may be
  copied; any implementation must be original, written from the
  definitions above. This preregistration asserts nothing about
  patent status. Before any implementation lands — and before any
  release consideration — a patent/licence review of the specific
  variant is required and Greg's explicit decision obtained.
- Weak-prior risk is stated under Hypothesis: prediction residuals
  may simply have nothing left for a packet decomposition to
  concentrate. The small signalling overhead makes the test cheap to
  interpret, but a negative result should be accepted as killing this
  mechanism, not as a prompt to tune boundary rules, depths, or
  context mappings post hoc.
- Corpus risk: validation-87 selection over 4 cells on real,
  licence-verified audio only; no synthetic-only evidence, and no
  held-out peeking to rescue a sub-threshold validation result.

## Revisit / kill conditions and Greg decision

- Kill permanently if any falsification criterion above triggers, or
  if patent/licence review finds the variant encumbered without an
  acceptable licence.
- Advance only if validation-87 saving >= 0.05% with all controls
  behaving (identity-tree, fixed full-packet, fixed dyadic-DWT, and
  random-tree strictly worse than the selected configuration),
  followed by a separately preregistered single held-out-33 shot
  judged against kill <= 18,082 B / advance >= 45,206 B on the
  carried 90,411,667 B total, with heldout-118 still untouched unless
  that separate protocol says otherwise.
- Revisit (without held-out access) only under a new preregistration
  if a materially different boundary rule, lifting filter, block
  length range, or coefficient-context mapping changes the balance;
  no parameter tuning under this preregistration after seeing
  validation numbers beyond the frozen 4-cell selection. Real data
  only in any future run; no synthetic-data gain claims.
- **Greg decision needed before any landing**: nothing in H214 may be
  implemented in the repo, landed, or run against corpus or held-out
  audio until freeze F2 is lifted and Greg explicitly approves
  proceeding (and, separately, the patent/licence review above is
  done). Silence is not approval.

**Status: PREREGISTERED NOT RUN. No gain claimed.**
