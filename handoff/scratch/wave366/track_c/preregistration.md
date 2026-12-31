# H211 preregistration — wave366 track (c) — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound` read-only, freeze F2: nothing
landed/committed/pushed/edited in the repo from this lane. No run, no
training, no dumps, no held-out reads were performed. Light compute only
(grep over summaries/markdown headings, arithmetic). Scratch only under
`~/workspace/flitzsound-work/wave366/track_c/`.
**No compression gain is claimed or measured. H211 is NOT RUN.**

## Numbering verification

- `grep ~/workspace/flitzsound-work/wave3*/SUMMARY.md` for H204–H21x:
  H210 was wave365 ("Encoder-transmitted future log-scale knot trajectory
  as entropy context only … Checker 0 failures rc0"), preceded by H209
  (wave364), H208 (wave363), H207 (wave362), H206 (wave361), H205
  (wave360), H204 (wave359).
- No `H211` exists in any `wave3*/SUMMARY.md` (grep rc=1, no matches), and
  no `H211` in `wave3*/*.md`, `wave3*/*/*.md`, or `wave3*/*/*/*.md`
  markdown outside this lane (grep rc=1; a full recursive grep was
  abandoned as too heavy under RAM pressure and replaced by these
  bounded-depth markdown greps — disclosed, not hidden).
- Therefore **H211 is the next free H number** and is preregistered here.

## Recent topics checked (non-duplication)

- H204 — frozen integer normalizing-flow residual-block transform.
- H205 — decoder-derivable Kalman-filter predictor-coefficient tracking.
- H206 — empirical-copula conditional-CDF residual recalibration.
- H207 — matrix-product-state/tensor-train model over magnitude tiers.
- H208 — parity-split (even-first) residual entropy coding.
- H209 — coprime-modulus (CRT) residual split.
- H210 — transmitted future log-scale knot trajectory as entropy context.

Title/keyword greps over prior H headings also checked close neighbours:
modulo/wrap (H168 modulo-M wrapped residual), GCD factorisation (H139),
warm-start snapshots (H128/H148), two-pass/future-neighbour conditioning
(H208), histogram prior as logit offset (H196), grammar dictionary
(H140). No prior title uses ANS/rANS/FSE/asymmetric-numeral coding.
Closed directions are not reopened: pooled many-song compression (closed
negative at scale) is not used; D1 non-causal FIR prediction (rejected
below kill gate) is not used — the predictor and residual values are
unchanged, and decoding remains causal at sample level (see buffering
note below).

## H211 mechanism

**Frozen-table interleaved rANS coding of the residual magnitude-tier
symbol substream only, exact-admitted per leaf.**

Per leaf, the incumbent predictor, residual values, sign coding, and
low-bit/mantissa coding are unchanged. Only the coding of one symbol
class changes: the magnitude tier (bit-length class) of each residual,
currently coded inside the incumbent adaptive bitplane/arithmetic stack,
is instead extracted as a symbol sequence and coded with a tabled
range asymmetric numeral system (rANS):

1. A small menu of K frozen tier-frequency tables (K in {1, 4, 8},
   selected on validation only, see protocol) is trained offline on
   train-244 and frozen into the decoder. Tables are quantised to
   2^10 or 2^12 total frequency (validation-selected), every tier
   assigned frequency >= 1 so any tier sequence is codable.
2. The encoder chooses, per leaf, either the incumbent coding of the
   whole leaf, or the H211 coding: a charged selector (incumbent vs
   H211, plus table index when H211), the tier sequence rANS-coded in
   reverse symbol order with I interleaved states (I in {1, 4},
   validation-selected), and sign/low-bit coding by the incumbent
   stack conditioned exactly as at present on the (now separately
   decoded) tiers.
3. The decoder reads the selector, rANS-decodes the leaf's tier
   sequence into a leaf-sized buffer (tiers must be known before
   sign/low-bit decoding of that leaf; this is leaf-local buffering,
   not non-causal prediction — no future sample value is used to
   predict any sample), then decodes sign/low bits as at present.

## Why it could help (hypothesis, unmeasured)

The incumbent stack spends bits on tier/significance through adaptive
binary contexts whose probability quantisation and adaptation lag are
tuned for the whole bitplane stack, not for the tier marginal alone.
A static, finely quantised (10–12 bit) frequency table matched to the
leaf's tier distribution class can in principle code tiers closer to
their marginal entropy than an adapting binary decomposition, and
interleaved rANS carries probability mass in its state with only
whole-word renormalisation flushes. The honest prior is weak: a good
arithmetic coder is already near entropy, so the plausible gain is
small and may be zero or negative once selector/state/flush overhead
is charged — which is exactly what the kill gate below is for. Any
gain must come from measured exact bytes, not from this argument.

## Exact-size admission (all side information charged)

Admission is **per leaf, exact-size, with incumbent fallback**:

- Candidate leaf cost = selector bits (incumbent/H211 + table index,
  coded at their true coded size in the leaf header, not assumed free)
  + rANS stream bytes + all renormalisation/flush words + final state
  words for all I interleaved states + byte-alignment padding to the
  leaf boundary + sign/low-bit stream bytes as actually coded under
  H211 + any length fields the format needs to delimit the rANS
  substream.
- Incumbent leaf cost = incumbent coded leaf bytes including its own
  header/flush/alignment, measured the same way.
- The encoder emits the smaller; **ties go to the incumbent**. No leaf
  can grow. Frozen tables cost 0 bytes per file (they are decoder
  constants; their size, K x n_tiers entries, is disclosed as decoder
  footprint, and a transmitted-table variant is explicitly out of
  scope for H211 so no table bytes can be hidden).
- Whole-file accounting in any future run must additionally charge
  file/frame headers unchanged, and report selector/state/flush/
  padding bytes as separate line items so overhead cannot hide inside
  the tier stream.

## Decoder cost cap

Cap: **<= 4 added MACs/sample** (rANS decode is table lookup plus
integer multiply/add per tier symbol, i.e. <= 1 multiply/sample at one
tier per sample; the cap allows headroom for state renormalisation
bookkeeping and is a hard cap, not a target). Added memory: one
leaf-sized tier buffer plus K frozen tables. If a future implementation
exceeds the cap or needs per-sample division, H211 is killed regardless
of size.

## Selection protocol (train-244 / val-87, heldout untouched)

- **Train-244 only**: fit the K tier-frequency tables (deterministic
  clustering of per-leaf tier histograms, fixed seed and iteration
  count recorded before fitting; quantisation to 2^10/2^12 with
  frequency floor 1). No validation or held-out data in table fitting.
- **Val-87 only**: select K in {1, 4, 8}, interleave I in {1, 4}, and
  table precision in {10, 12} bits by exact total coded bytes under
  per-leaf admission. The full grid (12 cells) is reported, not just
  the winner, to expose selection noise.
- **Controls/ablations (mandatory, same val-87 leaves)**:
  1. Incumbent control: identical leaves coded by the incumbent stack
     (the admission baseline; saving is measured against this).
  2. Uniform-table ablation: same rANS machinery with a uniform tier
     table — isolates table matching from coder mechanics.
  3. Random-selector ablation: table index chosen uniformly at random
     per leaf (selector still charged) — isolates selector value.
  4. Shuffled-tier sanity control: tier order permuted within leaf
     under a fixed seed; static-table rANS size should be near
     invariant, so a large change signals an accounting bug, not a
     gain. This control can invalidate a run; it cannot support one.
- **Heldout-118 is untouched** by fitting, selection, and controls.
  No held-out-33 reading either, until/unless the validation result
  clears the advance bar below and a separate single-shot held-out
  protocol is preregistered. One selection decision, frozen before
  any held-out access; no re-selection after seeing held-out numbers.

## Kill / advance thresholds

On the carried frozen held-out 33 proxy total of **90,411,667 B**
(carried from prior waves, **not re-measured** in this lane):

- **Kill: saving <= 18,082 B** (18,082 / 90,411,667 = 0.0199996…%,
  i.e. the series 0.02% bar; 0.02% of the proxy is 18,082.3334 B).
- **Advance: saving >= 45,206 B** (45,206 / 90,411,667 = 0.0500002…%,
  i.e. the series 0.05% bar; 0.05% of the proxy is 45,205.8335 B).
- Between kill and advance: undecided; no integration, no held-out
  shot, revisit only under the conditions below.
- Validation-stage analogue: the same percentages applied to val-87
  incumbent bytes gate whether a held-out shot may even be proposed;
  percentages, not absolute proxy bytes, transfer between corpora.

## Risks / patent caution

- **Patent/licence caution (material)**: ANS-family coding (rANS/FSE)
  has a history of patent claims and licence-encumbered reference
  implementations. H211 must not copy any existing ANS/FSE code or
  tables. Before any implementation lands — and before any release
  consideration — a patent/licence review of the specific rANS
  variant is required, and Greg's explicit decision obtained. This
  preregistration asserts nothing about patent status; it flags the
  risk so it cannot be discovered after the fact.
- Weak-prior risk: incumbent arithmetic coding may already be at tier
  entropy; overhead (selector + I final states + alignment per leaf)
  can easily exceed any table-matching gain on short leaves.
- Buffering/latency: leaf-local tier buffering delays sign/low-bit
  decode within the leaf; acceptable only if player latency budgets
  (checked separately) allow it. No streaming claim is made here.
- Selection overfit: 12-cell grid on val-87 can overfit; full-grid
  reporting and the random-selector ablation are the mitigations.
- Table mismatch on unseen genres: per-leaf incumbent fallback bounds
  the loss to zero per leaf by construction, but also caps upside.

## Revisit / kill conditions

- Kill permanently if: val-87 saving <= 0.02% of val incumbent bytes;
  or decoder cost exceeds 4 added MACs/sample; or patent/licence
  review finds the variant encumbered without an acceptable licence;
  or the shuffled-tier control exposes unfixable accounting error.
- Advance only if: val-87 saving >= 0.05% with all controls behaving
  (uniform and random-selector strictly worse than selected config),
  followed by a separately preregistered single held-out-33 shot
  judged against 18,082 B / 45,206 B on the 90,411,667 B proxy.
- Revisit (without held-out access) only if a materially different
  tier-symbol definition or leaf size changes the overhead balance,
  recorded as a new preregistration amendment before any run.

**Status: PREREGISTERED NOT RUN. No gain claimed.**
