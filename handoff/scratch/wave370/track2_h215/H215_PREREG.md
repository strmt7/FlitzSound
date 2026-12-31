# H215 preregistration — wave370 track2 — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound`, HEAD `feda993` (verified
read-only in this lane), freeze F2: land NOTHING, no commits, no heavy
compiles/training/dumps, no held-out or corpus audio reads. Scratch only:
`~/workspace/flitzsound-work/wave370/track2_h215/` (this file plus
`check_h215.py`).
**Status: NOT RUN. No compression gain is claimed or measured.**
No training, fitting, encoding, or corpus access was performed.

## Numbering and non-duplication

- Wave369's design item is H214 (per-leaf exact-admitted integer 5/3
  lifting wavelet-packet best-basis decomposition); wave368's is H213
  (frozen residual-prototype codebook with exact correction). H214 is
  therefore the last used number, so H215 is next.
- `grep -R "H215"` over `wave3*/SUMMARY.md` and `wave369/` returned no
  matches before this file was written.
- Title extraction over prior scratch markdown (`wave*/**/*.md`,
  excluding `wave370/` and worktree copies) recovered H115–H214 titles;
  the recent sequence is H205 Kalman coefficient tracking, H206
  copula recalibration, H207 matrix-product-state model, H208
  parity-split coding, H209 CRT split, H210 future log-scale knots,
  H211 rANS tier coding, H212 sorted magnitude profile, H213 prototype
  codebook, H214 wavelet packet. None is a nearest-neighbour /
  delay-embedding predictor.
- Keyword search over every `wave*/**/*.md` file (excluding
  `wave370/`): "delay embedding" 0 files, "Takens" 0, "simplex
  projection" 0, "nearest neighbor" 1 file (`wave261/track2/README.md`,
  where it appears only inside a quoted distinctness keyword list, not
  as a hypothesis), "nearest neighbour" only in copied repo docs.
  This is title/keyword-level evidence; a body audit of nearest priors
  is required before any future run, and a duplicate voids H215.

### Distinctness from nearest prior H items

H215 (below) predicts each incumbent residual from the successors of
the nearest matching *delay-embedding vectors in the already-decoded
residual history of the same frame*, and codes the exact correction.
Nearest prior items, and the mechanism difference:

- H213 frozen residual-prototype codebook: a trained/frozen set of
  prototype vectors fitted on train-244, selected per block by charged
  index+gain, plus correction. H215 has no codebook, no fitted
  prototypes, and no per-block index; its "dictionary" is the causal
  decoded history itself, rebuilt identically by the decoder, so
  nothing about it is transmitted or fitted.
- H200 online kernel-LMS predictor correction with novelty-admitted
  dictionary: a kernel-weighted linear model updated online (LMS) over
  a dictionary admitted by a novelty criterion. H215 performs no
  learning/update rule and fits no weights; it is a memory-based
  successor average over exact nearest neighbours in delay space.
- H201/H202/H203 frozen GBRT / echo-state / symbolic-regression
  predictor corrections: parametric models fitted offline on train-244.
  H215 fits nothing; all parameters are a small frozen grid selected
  on validation-87 (below).
- H142 hashed exact trailing-tuple context bucket: uses trailing
  tuples only to bucket entropy-coding probabilities; residual values
  are unchanged. H215 changes the coded values (correction stream)
  and uses approximate (nearest, not exact-tuple) matching.
- H124/H156/H160/H164/H169/H173/H177 segment-copy/template family:
  copies a contiguous past waveform segment (with charged offset,
  gain, transposition, etc.). H215 copies no segment and transmits no
  offset; it averages single successor samples of scattered,
  non-contiguous history positions chosen by embedding distance.
- H127 pitch-synchronous periodic/aperiodic split and H188
  second-stage residual-domain AR whitening: fixed-lag/linear
  structure. H215's effective lag set is data-dependent per sample
  (whichever history positions match), not a transmitted lag or taps.
- H214 wavelet packet / H212 sorted profile / H211 rANS: transforms or
  entropy codings of the residual sequence. H215 is a causal
  predictor correction; the correction sequence is then coded by the
  incumbent machinery.

Closed directions are not reopened. Pooled many-song compression is
not used: history is within one frame of one file, reset at frame
boundaries; nothing is shared between songs and deleting a song
affects nothing else. D1 non-causal FIR prediction is not used: the
incumbent predictor is unchanged and `p[t]` depends only on residuals
decoded before `t` (plus the charged per-leaf gain class, below).

## Mechanism

**H215 — decoder-derivable delay-embedding nearest-neighbour
residual-correction predictor (within-frame causal history,
bucket-indexed candidate cap), exact-admitted per leaf.**

Direction: component decomposition / pattern library realised as
memory. If the incumbent residual still contains recurring local
dynamics (a repeated decay shape, a periodic leftover, a recurring
attack), then past moments whose recent residual trajectory resembles
the current one should have similar next residuals; averaging their
successors gives a correction the incumbent linear predictor cannot
express, at zero transmitted dictionary cost.

Definitions, frozen by this preregistration:

- Admission unit: one incumbent leaf. The incumbent predictor and the
  true residual sequence `r[0..N-1]` per channel are unchanged. If a
  leaf contains multiple channels, H215 is applied to each channel
  separately (own history per channel, no cross-channel coupling) and
  admitted or rejected jointly for the whole leaf.
- History scope: history resets at the start of each independently
  decodable frame (preserving independent decodability/seek) and
  carries across leaves within a frame. Incumbent-coded leaves still
  append their true residuals to history; H215-coded leaves append the
  reconstructed residuals. Encoder and decoder histories are therefore
  identical at every sample.
- Query vector at sample `t`: `q = (r[t-1], r[t-1-s], r[t-1-2s], ...,
  r[t-1-(d-1)s])` with embedding dimension `d in {3, 4, 6}` and stride
  `s in {1, 2, 4}` (grid selected on validation-87). If any component
  lies before the frame start, `p[t] = 0` (cold start, no signalling).
- History entries: for each earlier position `i` in the same frame
  and channel with `i <= t-1` and a fully in-frame embedding vector
  `v_i = (r[i-1], r[i-1-s], ..., r[i-1-(d-1)s])`, the entry is
  `(v_i, y_i = r[i])`. Only the most recent `W` eligible entries are
  retained, `W in {4096, 16384}` (grid). Entries are added as decoding
  proceeds; an entry becomes eligible only once its successor `r[i]`
  is decoded, so no future information is ever used.
- Candidate retrieval (bounded, deterministic): each embedding
  component is bucketed by `(sign, tier)` where
  `tier = min(15, floor(log2(|x| + 1)))` computed in integers. The
  cell key is the tuple of per-component buckets. Candidates are the
  retained entries in the same cell as `q`, examined most-recent-first,
  at most `Cmax in {8, 16}` (grid) examined per sample. If fewer than
  `k` candidates exist in the cell, `p[t] = 0` (no widening to
  neighbouring cells — that would be a different, separately
  preregistered variant).
- Neighbour selection: L1 distance `dist_i = sum_j |q_j - v_i[j]|`
  (signed 64-bit integer arithmetic; no floating point anywhere).
  Select the `k in {4, 8}` (grid) smallest distances; ties broken by
  larger `i` (more recent) first, then smaller `i`. The examined set
  and tie-breaking are identical at encoder and decoder.
- Correction prediction: let `S = sum of the k selected successors
  y_i`. With per-leaf gain class `g in {1/2, 3/4, 1}` (charged, below),
  `p[t] = sign(S) * floor((g_num * |S| + (g_den * k) / 2) / (g_den * k))`
  where `(g_num, g_den)` is `(1,2)`, `(3,4)`, or `(1,1)`; integer
  division throughout. The coded correction is `e[t] = r[t] - p[t]`;
  the decoder recovers `r[t] = e[t] + p[t]` exactly. No clipping or
  wrapping: if the incumbent entropy coder cannot accept the full
  correction symbol range actually occurring, H215 is invalid as
  specified, not silently clipped.
- Correction coding: the leaf's correction sequence `e[0..N-1]` per
  channel is coded as one substream with the incumbent residual
  entropy-coding machinery fed `e` in place of residuals: context
  features evaluated on already-decoded `e` history within the leaf,
  entropy state fresh at leaf start, substream flushed and
  byte-aligned at leaf end. Any incumbent context feature depending on
  true residual/PCM history rather than decoded symbol history and
  leaf constants must be disabled (held fresh/zero) in the candidate;
  the exact feature mapping must be enumerated in the run protocol
  before validation, and if the incumbent coder cannot be driven this
  way, H215 is killed as unspecified rather than improvised.
- Encoder choice (deterministic, frozen): per leaf, the encoder
  exact-codes the incumbent leaf and the H215 leaf at each of the
  three gain classes, and emits the smallest under the accounting
  below; ties go to the incumbent, then to the smaller gain. The gain
  choice inspects the whole leaf (as any selector does) and is
  charged; `p[t]` itself is strictly causal.

No parameters are fitted to data anywhere in H215: the tier function,
distance, tie-breaking, and gain menu are fixed above; the only
selection is the `(d, s, W, Cmax, k)` grid cell on validation-87.

## Hypothesis (unmeasured)

The incumbent predictor is (locally) linear and its entropy contexts
price residuals without reference to recurring trajectory shapes. On
material with repeated local dynamics — sustained periodic leftovers,
repeated notes/decays, loops — the successor average of matching
delay vectors should have smaller magnitude than `r[t]` itself often
enough to pay the selector+gain charge. The honest prior is weak:
a good predictor already leaves a near-white residual, exact-cell
bucketing may starve candidates (forcing `p[t] = 0`), successor
averaging can add variance where matches are spurious, per-leaf
entropy-state resets cost bytes, and correction-history contexts are
a poorer match than residual-history contexts. Signalling overhead is
tiny (selector + 2 gain bits per leaf), so the gates below are a
clean test of whether any real recurrence gain exists. Any gain can
only come from measured exact bytes on real data, and may be zero or
negative.

## Exact-size admission (all side information charged)

Admission is **per leaf, exact-size, with incumbent fallback**:

- Candidate leaf cost = header bytes `ceil(3 / 8) = 1` byte, where the
  3 bits are the incumbent-vs-H215 selector (1 bit) plus the gain
  class (2 bits; the fourth codepoint is reserved/invalid and must
  be rejected by the decoder) — header padding to the byte boundary
  is inside this term
  + correction substream bytes as actually coded, including
  entropy-coder flush/final-state bytes and byte-alignment padding
  + any length field the format needs to delimit the correction
  substream, charged as actually coded (omitted only if leaf length
  alone delimits it).
- Incumbent leaf cost = incumbent coded leaf bytes including its own
  header, flush, and alignment, measured the same way. The selector
  and gain bits are charged to the candidate only, which is
  conservative (a real format would carry the selector either way);
  H215 must win despite that charge.
- The encoder emits the smaller; **ties go to the incumbent**. No leaf
  can grow.
- There is no other side information: no codebook, dictionary, fitted
  table, latent, lag, or offset is transmitted — history is
  decoder-derivable. `(d, s, W, Cmax, k)` are format-level constants
  of the selected configuration; if a future format signals them per
  file/leaf, those bits must be charged in that design's accounting.
  Decoder footprint added is the retained history (`W` entries of
  `d` int64 components + successor, at most 16384 * 7 * 8 B =
  917,504 B per channel worst case) plus bucket index; this is
  disclosed, costs 0 bytes per file, and counts against the decoder
  cost cap below.

## Decoder cost cap

Per sample, worst case: one cell-key computation (`d <= 6` tier
computations), at most `Cmax <= 16` candidate distance evaluations
(`d <= 6` subtract/abs/add each, i.e. at most 96 simple integer ops),
selection of `k <= 8` neighbours from at most 16, and one successor
sum. Hard cap: **at most 128 added simple integer ops per sample**
and no per-sample division except the single gain rounding division
(or its shift/multiply equivalent for `g in {1/2, 3/4, 1}`), no
floating point, no unbounded search. If a faithful implementation
exceeds the cap or the disclosed history footprint, H215 is killed
regardless of bytes. Any future run must report measured decoder
ops/sample (mean and max) and peak history memory; encoder cost
(three exact-coded candidates per leaf) must also be measured and
reported, though not capped at this phase.

## Selection protocol (train-244 / validation-87 / heldout-118)

- Corpus split is the frozen corpus-449 split: train-244 /
  validation-87 / heldout-118. **Heldout-118 is untouched** by this
  preregistration and by any selection; it is read only in a single
  guarded final evaluation if H215 advances past validation, under a
  separately approved run protocol (freeze F2 currently forbids it).
- Train-244: used only for implementation smoke tests, exactness
  round-trip checks, and decoder-cost measurement. Nothing is fitted
  on it (there is nothing to fit), and no grid cell is selected on it.
- Validation-87: selects exactly one grid cell from the frozen grid
  `d in {3,4,6}`, `s in {1,2,4}`, `W in {4096,16384}`,
  `Cmax in {8,16}`, `k in {4,8}` (72 cells), by total exact admitted
  bytes (candidate accounting above, incumbent fallback per leaf).
  Ties go to the cell with smaller `Cmax`, then smaller `W`, then
  smaller `d`, then smaller `s`, then smaller `k` (cheaper decoder
  preferred). No grid extension after seeing validation results; a
  wider grid needs a new preregistration.
- Mandatory controls on validation-87, same accounting, same selected
  cell: (i) shuffled-successor control — successors permuted within
  each cell by a frozen deterministic permutation, destroying the
  trajectory→successor relation while preserving marginals;
  (ii) random-candidate control — `k` candidates chosen by a frozen
  seeded PRNG from the examined set instead of nearest;
  (iii) most-recent control — `k` most recent cell entries regardless
  of distance; (iv) zero-gain sanity — `p[t] = 0` forced, which must
  lose to the incumbent by at least the header charge. If any of
  (i)–(iii) matches or beats the real mechanism on validation-87, the
  recurrence hypothesis is falsified (below) even if bytes improve.
- Exactness gate before any byte comparison: bit-exact round-trip on
  every evaluated file (reconstructed PCM SHA-256 equals source), and
  encoder/decoder history-state agreement asserted per sample in a
  debug build. Any mismatch voids the run.
- The carried held-out total **90,411,667 B** (frozen held-out-33
  excerpts, e8 re-measure) is used only as the gate denominator
  below; it is **not re-measured** here. If a future run measures
  saving on a different set than the one that produced 90,411,667 B,
  the byte gates do not transfer and must be re-registered before
  that run.

## Kill / advance thresholds

Saving = incumbent total bytes − admitted-candidate total bytes,
exact-size accounting above, on the held-out set that produced the
carried total 90,411,667 B.

- **Kill:** saving ≤ **18,082 B** (0.02% of 90,411,667 B =
  18,082.3334 B, floored) → H215 killed, no retuning, no grid
  extension, no neighbouring-cell variant under this number.
- **Advance:** saving ≥ **45,206 B** (0.05% of 90,411,667 B =
  45,205.8335 B, ceiled) → H215 may proceed to a separately
  preregistered confirmation (heldout-118 one-shot, decoder-cost
  measurement on target-class hardware) and a Greg decision; advance
  is not integration and not a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed nor
  advanced; no further held-out reads under this preregistration, and
  any continuation needs Greg's decision plus a new preregistration.
- Validation-87 pre-gate: if the selected cell does not beat the
  incumbent on validation-87 exact bytes, or any mandatory control
  matches/beats it, H215 is killed without touching held-out data.

## Falsification criteria

H215 as hypothesised is falsified/killed if any of:

1. Validation-87 selected cell fails to beat the incumbent, or the
   shuffled-successor, random-candidate, or most-recent control
   matches or beats the real mechanism there (gain, if any, is then
   not recurrence).
2. Held-out saving ≤ 18,082 B under the accounting above.
3. Exactness fails anywhere, encoder/decoder histories can diverge,
   or the correction symbol range exceeds what the incumbent coder
   accepts.
4. Decoder cost exceeds 128 added simple integer ops/sample, needs
   floating point, unbounded search, or neighbouring-cell widening
   to reach its numbers.
5. The body audit of nearest priors (required pre-run) finds H215
   duplicates a prior H item in mechanism.
6. Candidate starvation dominates: `p[t] = 0` on so large a fraction
   of samples that the mechanism is effectively the incumbent plus
   header charge (report the fraction; if > 95% of samples in
   admitted leaves have `p[t] = 0`, the mechanism as specified is
   falsified even if a few leaves win).

## Risks

- **Weak prior / near-white residual:** the most likely outcome is
  kill; successor averaging may simply add variance.
- **Candidate starvation vs spurious matches:** exact-cell bucketing
  is a hard trade-off; both failure modes are measured (starvation
  fraction, controls) rather than tuned away post hoc.
- **Decoder memory/compute:** up to ~0.9 MiB history per channel and
  up to 128 ops/sample is materially heavier than context-only
  hypotheses; advance requires the cost report, and Greg may reject
  on cost even if bytes pass.
- **Frame-reset cold start:** short frames may never accumulate
  useful history; per-frame-length breakdown must be reported.
- **Entropy-context mismatch:** correction-history contexts may price
  `e` worse than residual-history contexts price `r`, masking a real
  prediction gain; the controls share this handicap, so the
  comparison stays honest, but absolute gates may kill a mechanism
  that a better coder would pass — that is accepted, not retuned.
- **Licence/patent:** nearest-neighbour/delay-embedding prediction is
  a generic technique; no existing implementation may be copied, and
  a patent/licence review plus Greg decision are required before any
  implementation lands (nothing lands under freeze F2 regardless).
- **Freeze discipline:** this is scratch preregistration only. No
  code, training, encoding, or held-out read is authorised by it.

## Revisit / kill conditions and Greg decision

- Killed H215 stays killed under this number; neighbouring-cell
  widening, distance-weighted successors, cross-channel history, or
  trained embeddings are new hypotheses needing new numbers and
  Greg's go-ahead.
- Advance (≥ 45,206 B) triggers only a confirmation preregistration
  and a Greg decision — never automatic integration, landing, or
  release. Under freeze F2 nothing in this file authorises any run.
