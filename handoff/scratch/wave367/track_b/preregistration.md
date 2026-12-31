# H212 preregistration — wave367 track B — PREREGISTERED NOT RUN

Repo `~/workspace/flitzsound-work/FlitzSound` HEAD `feda993` read-only,
freeze F2: nothing landed, committed, pushed, or edited in the repo from
this lane. Scratch only under `~/workspace/flitzsound-work/wave367/track_b/`.
Light compute only (bounded greps over summaries, arithmetic, checker).
No run, no training, no dumps, no held-out reads were performed.
**No compression gain is claimed or measured. H212 is NOT RUN.**

## Numbering verification

- Wave366 `SUMMARY.md` records H211 as its design item ("H211
  preregistered NOT RUN (numbering verified, H210 last wave365, no prior
  H211 in wave3* markdown)"), so H211 was last.
- `grep -R "H212" ~/workspace/flitzsound-work/wave3*/SUMMARY.md
  ~/workspace/flitzsound-work/wave366/` returned no matches (grep rc=1).
- Therefore **H212 is the next free H number** and is preregistered here;
  no substitute number was needed.

## Recent topics checked (non-duplication)

- H208 (wave363) — parity-split (even-first) residual entropy coding.
- H209 (wave364) — coprime-modulus (CRT) residual split.
- H210 (wave365) — encoder-transmitted future log-scale knot trajectory
  as entropy context only.
- H211 (wave366) — frozen-table interleaved rANS of the residual
  magnitude-tier substream only.

Keyword greps over `wave3*/SUMMARY.md` for Lehmer, permutation rank,
sorted magnitude, order statistic, and factorial number returned no
matches. H212 uses none of the H208–H211 mechanisms: no parity split, no
modulus/CRT split, no transmitted future trajectory, no ANS/rANS, and no
magnitude-tier substream extraction. Closed directions are not reopened:
pooled many-song compression is not used (the permutation is within one
leaf of one file, nothing is shared across songs), and the predictor is
unchanged, so D1 non-causal FIR prediction is not used — no future sample
value predicts any sample; only residual magnitudes already produced by
the incumbent predictor are re-represented within the leaf.

## H212 mechanism

**Sorted-magnitude + multiset-permutation coding of residuals within a
leaf, exact-admitted per leaf.**

Title: *H212 — sorted residual-magnitude profile with exact
multiset-permutation order coding.*

Per leaf, the incumbent predictor and the residual values are unchanged.
Only the representation of residual magnitudes changes, in blocks of
B consecutive residuals inside the leaf (B in {16, 32}, selected on
validation only, see protocol; a final partial block uses its true
length, charged through the leaf length already in the format):

1. **Sorted profile.** The block's residual magnitudes |r| are sorted
   non-decreasing, m(1) <= m(2) <= ... <= m(B), and coded as gaps
   g(1) = m(1), g(i) = m(i) - m(i-1) >= 0 for i > 1, with a frozen
   gap-probability model fitted on train-244 only (model order in
   {order-0, position-binned} is validation-selected). Gaps use an
   escape symbol for values above the model's preregistered alphabet
   cap, with the escaped value coded by the incumbent exact integer
   coding, so every magnitude sequence is codable.
2. **Permutation order.** The original ordering of the magnitudes is
   coded exactly as a random permutation of a multiset: sequentially,
   for each original position, the encoder arithmetic-codes which
   remaining distinct magnitude value occurs next, with probability
   proportional to its remaining multiplicity. The ideal cost is
   log2(B! / prod_i mult_i!) bits — duplicates are charged once in the
   sorted profile and correctly reduce the permutation cost. No
   factorial rank and no per-sample division is used.
3. **Signs.** Residual signs are coded by the incumbent sign coding in
   original position order, conditioned exactly as at present on the
   (now reconstructed) magnitudes; zero magnitudes carry no sign, as at
   present. There is no separate low-bit stream: magnitudes are coded
   in full by steps 1–2.

The decoder reads the leaf selector, decodes the sorted profile and the
permutation choices into a leaf-sized magnitude buffer, reconstructs
magnitudes in original order, then decodes signs as at present. This is
leaf-local buffering of magnitudes, not non-causal prediction.

## Hypothesis (unmeasured)

The incumbent stack codes each residual magnitude in time order through
adaptive contexts, paying adaptation and context-dilution costs on every
sample. H212 separates magnitude information into (a) the leaf's
magnitude *multiset*, whose sorted gap profile is strongly constrained
(non-decreasing, gaps concentrated near zero where magnitudes cluster)
and can be coded with a static train-fitted model with no adaptation
lag, and (b) the *ordering*, coded at its exact combinatorial cost for
the observed multiplicities instead of through per-sample adaptive
contexts. The honest prior is weak: for an ideal coder the two parts
sum to the same joint entropy as time-order coding, so any gain can
only come from incumbent coder inefficiency (adaptation lag, context
quantisation, duplicate magnitudes re-paid per occurrence), and may be
zero or negative once selector and extra flush overhead is charged —
which is what the kill gate below is for. Any gain must come from
measured exact bytes on real data, not from this argument.

## Exact-size admission (all side information charged)

Admission is **per leaf, exact-size, with incumbent fallback**:

- Candidate leaf cost = selector bits (incumbent vs H212, plus block-size
  B and gap-model index when H212, at their true coded size in the leaf
  header, not assumed free) + sorted-gap stream bytes (including escape
  values) + permutation stream bytes + sign stream bytes as actually
  coded under H212 + arithmetic-coder final state / flush bytes for
  every substream + any length fields needed to delimit substreams +
  byte-alignment padding to the leaf boundary.
- Incumbent leaf cost = incumbent coded leaf bytes including its own
  header, flush, and alignment, measured the same way.
- The encoder emits the smaller; **ties go to the incumbent**. No leaf
  can grow.
- Frozen gap-model tables cost 0 bytes per file (decoder constants);
  their size (entries x precision) is disclosed as decoder footprint in
  any future run report. A transmitted-table variant is explicitly out
  of scope for H212, so no table bytes can be hidden. If a future
  variant transmits tables, it needs a new preregistration charging
  every table byte.
- Whole-file accounting in any future run must additionally charge
  file/frame headers unchanged, and report selector, sorted-gap,
  permutation, sign, flush/state, length-field, and padding bytes as
  separate line items so overhead cannot hide inside a substream.

## Decoder cost cap

Cap: **<= 8 added MACs/sample** (hard cap, not a target), counted over
the whole leaf decode including sorted-profile, permutation-choice, and
sign decoding beyond the incumbent path. Permutation decoding maintains
remaining-multiplicity counts and arithmetic-decodes one choice per
sample; it must not use per-sample division or a factorial/rank
computation. Added memory: one leaf-sized magnitude buffer plus the
frozen gap tables. If a future implementation exceeds the cap, needs
per-sample division, or is not bit-exact on every sample, H212 is killed
regardless of size.

## Selection protocol (train-244 / validation-87, heldout-118 untouched)

- **Train-244 only**: fit the frozen gap-probability tables (order-0 and
  position-binned variants; deterministic fitting procedure, alphabet
  cap, escape rule, probability floor, and quantisation precision
  recorded before fitting). No validation or held-out data in fitting.
  Real, licence-verified corpus audio only; no synthetic data is used
  for fitting, selection, or any gain evidence.
- **Validation-87 only**: select block size B in {16, 32} and gap-model
  order in {order-0, position-binned} by exact total coded bytes under
  per-leaf admission. The full 4-cell grid is reported, not just the
  winner, to expose selection noise. One selection decision, frozen
  before any held-out access; no re-selection after seeing held-out
  numbers.
- **Controls/ablations (mandatory, same validation-87 leaves)**:
  1. Incumbent control: identical leaves coded by the incumbent stack
     (the admission baseline; saving is measured against this).
  2. Uniform-model ablation: identical H212 machinery with the fitted
     gap probabilities replaced by a uniform distribution over the
     preregistered gap alphabet including escape — isolates sorted-
     profile model matching from the representation itself.
  3. Random-selector ablation: H212-vs-incumbent and block-size choices
     made uniformly at random per leaf (selector still charged) —
     isolates the value of exact-size admission.
  4. Shuffled-magnitude sanity control: magnitudes within each block
     permuted under a fixed seed, signs moving with their magnitudes.
     The sorted profile is invariant by construction and the
     permutation stream should absorb the shuffle, so total H212 bytes
     should be near-invariant; a large change signals an accounting or
     duplicate-handling bug, not a gain. This control can invalidate a
     run; it cannot support one.
- **Heldout-118 is untouched** by fitting, selection, and controls. No
  held-out-33 reading either, until/unless the validation result clears
  the advance bar below and a separate single-shot held-out protocol is
  preregistered.

## Kill / advance thresholds

On the carried frozen held-out 33 total of **90,411,667 B** (carried
from prior waves, **not re-measured** in this lane):

- **Kill: saving <= 18,082 B** (18,082 / 90,411,667 = 0.0199996…%,
  the series 0.02% bar; 0.02% of the carried total is 18,082.3334 B).
- **Advance: saving >= 45,206 B** (45,206 / 90,411,667 = 0.0500002…%,
  the series 0.05% bar; 0.05% of the carried total is 45,205.8335 B).
- Between kill and advance: undecided; no integration, no held-out
  shot, revisit only under the conditions below.
- Validation-stage analogue: the same percentages (0.02% kill, 0.05%
  advance) applied to validation-87 incumbent bytes gate whether a
  held-out shot may even be proposed; percentages, not absolute proxy
  bytes, transfer between corpora.

## Falsification criteria

H212 is falsified / killed if any of the following holds in a future
run conducted under this preregistration:

- Validation-87 exact saving <= 0.02% of validation incumbent bytes.
- The uniform-model or random-selector control matches or beats the
  selected configuration, showing the claimed mechanism contributes
  nothing beyond machinery/admission artefacts.
- The shuffled-magnitude control changes total H212 bytes by more than
  0.01% of validation incumbent bytes, indicating accounting or
  duplicate-handling error that cannot be fixed without changing the
  preregistered design.
- Selector + flush/state + length-field + padding overhead alone
  exceeds the gross substream saving on validation-87 (the mechanism
  cannot pay for its own side information).
- Decoder cost exceeds 8 added MACs/sample, needs per-sample division,
  or reconstruction is not bit-exact on every sample of real validation
  audio.
- Any side information (selector, state, flush, tables, length fields,
  padding) is found uncharged; the run is invalid, not merely adjusted.

## Risks / licence and patent caution

- **Licence/patent caution**: sorted-order/permutation representation is
  generic combinatorics, but H212 still relies on arithmetic coding and
  on probability-model machinery in a field with historical patent
  claims and licence-encumbered reference implementations. No existing
  code or tables may be copied; implementation must be original. This
  preregistration asserts nothing about patent status. Before any
  implementation lands — and before any release consideration — a
  patent/licence review of the specific coder variant is required and
  Greg's explicit decision obtained.
- Weak-prior risk: an ideal incumbent is already at joint entropy, so
  the plausible gain is small and overhead (selector plus up to three
  substream flushes per leaf) can easily exceed it on short leaves.
- Buffering/latency: leaf-local magnitude buffering delays sign decode
  within the leaf; acceptable only if player latency budgets (checked
  separately) allow it. No streaming claim is made here.
- Selection overfit: the 4-cell grid on validation-87 can overfit;
  full-grid reporting and the random-selector ablation are the
  mitigations. Table mismatch on unseen material is bounded by per-leaf
  incumbent fallback (zero loss per leaf by construction), which also
  caps upside.

## Revisit / kill conditions

- Kill permanently if any falsification criterion above triggers, or if
  patent/licence review finds the variant encumbered without an
  acceptable licence.
- Advance only if validation-87 saving >= 0.05% with all controls
  behaving (uniform-model and random-selector strictly worse than the
  selected configuration, shuffled control near-invariant), followed by
  a separately preregistered single held-out-33 shot judged against
  kill <= 18,082 B / advance >= 45,206 B on the carried 90,411,667 B
  total, with heldout-118 still untouched unless that separate protocol
  says otherwise.
- Revisit (without held-out access) only if a materially different
  block size, leaf size, or gap-model family changes the overhead
  balance, recorded as a new preregistration amendment before any run.
  Real data only in any future run; no synthetic-data gain claims.

**Status: PREREGISTERED NOT RUN. No gain claimed.**
