# H222 preregistration — wave377 track-b — PREREGISTERED NOT RUN

## H222 title

**H222 — Per-leaf exact-admitted binary interpolative coding of the
1-positions (or, per plane, 0-positions) of incumbent residual
sign/magnitude bitplanes, with a charged raw-plane fallback mode per
plane and no cross-leaf state**

Repo `~/workspace/flitzsound-work/FlitzSound` was READ-ONLY in this
lane; HEAD observed `feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`,
working tree only the two known untracked form-2 files
(`docs/corpus/.inherit-form2-parent.lock`, `inherit-form2-bf0b415`),
both left untouched. Freeze F2: nothing lands, no edit/commit/push,
no branch/PR/tag/release, no calib3/gate, no heavy compile/training.
**Status: NOT RUN. No compression gain is claimed or measured.
No audio was read** (no corpus, validation, or held-out read; no
encoding or training). This is preregistration only. Any future run
requires, in order: freeze F2 / form-2 sequencing resolved, a Greg
decision authorising a gated re-encode, and the RAM protocol then in
force satisfied in full; if protocol or RAM does not allow, H222
stays NOT RUN and no floor is lowered to run it. Pending Greg
decisions (RAM/host, pin-mechanics, F7/F1, G3, H13) are not decided
or foreclosed by anything here.

Context carried in (not re-measured here): frozen held-out-33
incumbent total 90,411,667 B, −5.36% vs FLAC-8, −0.99% vs
Monkey's −c5000, +1.15% vs OptimFROG max — NOT SOTA. Pooled/component
directions are closed negative at scale and are not reopened (H222
carries no state, dictionary, prototype, or library within or
between leaves/files). D1 non-causal FIR was rejected below its kill
gate. AI Mode 3 and h48 are integrated previously; corpus-449
(244/87/118) remains gated/untrained; H222 adds no model, no
predictor, and no training (0 MACs/sample; integer ops only).
Scratch state inspected this wave: wave372–wave376 SUMMARY.md
(H217–H221 preregistered NOT RUN; player scratch P156–P160
uncompiled, not landed), wave376 T2 H221 report in full, and the
keyword/title greps below. Deliverable chosen: one new
preregistration (option ii), because H221 was the latest H number
and no H222 existed.

## Distinctness / non-duplication check (performed before writing)

Method: read the H221 report (wave376 T2) including its
non-duplication list, and ran keyword greps over the 558 markdown
files under `~/workspace/flitzsound-work/wave3*/**/*.md` (count and
hits recomputed in this lane, before this file existed). Titles
checked against, H211–H221 (exactly as found in the H221 report,
line wrapping removed, plus H221 itself):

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
- H221 — Per-leaf exact-admitted LSB-first reduced ordered binary decision diagram (ROBDD) coding of incumbent residual sign/magnitude bitplanes, with fully charged node tables and no cross-leaf state

Keyword evidence over those 558 files (files containing the term,
case-insensitive substring): "interpolative" 0, "binary
interpolative" 0, "elias-fano" 0, "elias fano" 0, "subset coding"
0, "sparse bitplane" 0, "H222" 0 before this file. ("position
coding" occurs in 1 file, wave325 track_b, as generic prose —
"position coding taxes every outlier" — in a different lane, not
this mechanism; no broader claim is made from that phrase.)

**Caveat (binding):** for H1–H210 distinctness is established at
title/keyword level only, via the H211–H221 reports' harvested
title lists, their cited nearest priors, and the keyword counts
above — not by a full body audit of H1–H210. A body audit of the
nearest priors (at minimum H23 max-plane elision, H27 zero-run
tokens, H35 BWT permutation, H62 low-plane bypass, H66
move-to-front recoding, H82 sign grammar, H140 Re-Pair grammar
dictionary, H150 sign-run + magnitude split, H212, H217, H219,
H221 as listed, and the incumbent entropy-stack syntax) is required
before any future run; a duplicate found there voids H222 rather
than reinterpreting it.

### Why H222 is a different mechanism, not a parameter tweak

- vs H217 (quadtree time × bitplane) and H221 (ROBDD): H222 never
  partitions a 2-D rectangle and never merges Boolean subfunctions.
  Each plane is coded independently as a *set of positions*; the
  only structure exploited is that the sorted position list's
  median, recursively, sits in a narrower feasible range when
  positions cluster. No node table, no rectangle, no raw sign
  stream (sign is one plane among B+1, charged identically).
- vs H212 (sorted profile + permutation rank) and H219 (L1
  enumerative composition): H222 sorts no values, codes no
  multiset, norm, composition, or permutation rank. The coded
  object is the position subset of each plane, and the code is
  recursive median-position (interpolative), whose length depends
  on gap clustering — not a single combinadic rank of the whole
  set (that popcount-only enumerative length is control (c)'s
  territory, below).
- vs H27 (zero-run tokens), H150 (sign-run split), H23/H62 (plane
  elision/bypass): no runs are tokenised, no plane is elided or
  bypassed; every plane is fully reconstructed from its coded
  position set or its raw bits, and the mode choice is charged
  per plane.
- vs H213/H140 and the closed pool/component directions: nothing
  is fitted or carried; no prototype, dictionary, grammar, or
  library exists. Position sets are built from this leaf alone
  and charged in full in this leaf.
- vs H214/H218/H220 (transform / lattice / recurrence) and all
  predictor/AI lanes: no transform, coefficients, lattice,
  recurrence, prediction, model, or training. Inside an admitted
  H222 leaf the incumbent entropy stack is not used at all.

## Hypothesis (unmeasured)

High magnitude bitplanes of incumbent residuals are sparse (few
1-positions) and those positions cluster in bursts (transients,
onsets), while some low planes are dense enough that their
0-positions are the sparse clustered set. Binary interpolative
coding prices a clustered position set below the popcount-only
subset entropy `log2 C(L,k)` — recursively, a median position in a
tight cluster has a narrow feasible range — and far below raw
plane bits, without any context model. The incumbent entropy
stack, coding sample-by-sample with local contexts, may already
capture much of this; that is exactly what the controls test.
Honest prior: weak. The incumbent's adaptive contexts already
price long zero stretches cheaply, sign/low planes are near-dense
(raw mode wins there, paying the 2-bit mode tax), and per-plane
mode + count fields plus the leaf selector/B fields are charged
on every admitted leaf. Exact-size admission bounds the loss to
the charged selector bit per leaf. The controls below decide
whether any win is really position clustering.

## Exact mechanism (frozen; no grid, no fitted parameters)

Per leaf, per channel, exact-admitted against the incumbent.
Leaf boundaries, predictor, and all common leaf-header fields are
unchanged; `r[0..L-1]` are the leaf's incumbent residuals, `L`
known to the decoder from existing syntax.

1. Eligibility: encoder rejects the leaf (incumbent emitted) if
   `L < 64`, if `L > 1,048,576` (= 2^20), or if `B > 31`
   (step 2). No padding positions exist; positions are exactly
   `[0, L)`.
2. Planes: `B = 0` if all `r_i = 0`, else
   `B = floor(log2 max_i |r_i|) + 1`. There are `B+1` planes:
   plane 0 is the sign plane (`1` iff `r_i < 0`); planes
   `1..B` are magnitude bitplanes (`bit (p−1)` of `|r_i|` for
   plane `p`). No zigzag, Gray code, or other value remap.
3. Per-plane mode (2 bits, charged on every plane of an admitted
   leaf): `00` raw (the `L` plane bits verbatim, in position
   order); `01` interpolative coding of the sorted 1-positions;
   `10` interpolative coding of the sorted 0-positions (plane =
   complement of the decoded set); `11` reserved — encoder never
   emits it, decoder fails closed on it. The encoder picks the
   mode with the smallest exact bit count for that plane; ties
   resolve raw, then 1-positions, then 0-positions. This choice
   rule is frozen; no other menu exists under this number.
4. Interpolative coding of a sorted position set `S`, `|S| = k`,
   within `[lo, hi)` (initially `lo = 0`, `hi = L`), recursive:
   - if `k = 0` or `k = hi − lo`: no bits (set is empty or full);
   - else let `m = floor(k/2)` and `s = S[m]` (the median
     element, 0-based). Feasibly `lo + m ≤ s ≤ hi − k + m`, a
     range of size `R = (hi − lo) − k + 1 ≥ 2`. Write the offset
     `s − (lo + m)` in `ceil(log2 R)` bits, unsigned, MSB-first.
     Then recurse on `S[0..m−1]` within `[lo, s)` and on
     `S[m+1..k−1]` within `[s+1, hi)`, in that order.
   The decoder mirrors this exactly: it knows `k`, `lo`, `hi`,
   hence `m` and `R` and the field width, reads the offset,
   recovers `s`, and recurses left then right. Recursion depth
   is at most `ceil(log2(k+1)) + 1 ≤ 21` under the `L ≤ 2^20`
   eligibility cap (median split by count). Total interpolative
   bits for a plane are the sum of the field widths actually
   written; there is no other syntax.
5. Charged syntax, all counted, bit-packed in this order:
   - 1-bit per-leaf selector (charged on every leaf, admitted
     or not; if the format's actual selector cost is larger, the
     larger actual cost is charged and recorded);
   - if selector = 1: `B` in 6 bits; then for each plane
     `p = 0..B` in order: mode in 2 bits; if mode is `01`/`10`,
     the set size `k` in `w = ceil(log2(L+1))` bits
     (`0 ≤ k ≤ L`), followed by the interpolative field bits of
     step 4; if mode is `00`, the `L` raw plane bits;
   - zero padding bits to the next byte boundary at leaf end,
     charged. No other side information exists: `w`, field
     widths, and plane definitions are protocol constants or
     derived from `L`, the transmitted `B`, mode, and `k`.
   Payload bits =
   `6 + Σ_p [ 2 + (L if raw else w + interp_bits_p) ]`,
   plus selector and padding as stated. Common header bytes
   identical in both alternatives are counted in both totals in
   any run audit. Every syntax, side-information, and table cost
   is charged; there is no model or table outside this
   accounting.
6. Exact-size admission: candidate leaf total bytes =
   `ceil((selector_bits + payload_bits)/8)` (+ any container
   overhead if the format imposes it, charged identically);
   incumbent leaf total is its exact coded bytes including its
   own padding. Emit the smaller; **ties go to the incumbent**.
   Only admitted if exact coded size strictly improves. No
   per-block escape, no variant menu under this number.
7. Decoder cost (arithmetic estimate, not measured): per plane,
   initialise an `L`-bit plane (all-0 for mode `01`, all-1 for
   mode `10`, verbatim copy for mode `00`) and mark `k` decoded
   positions; recursion nodes ≤ `k`, each O(1) integer ops.
   Total ≤ `(B+1)·L` bit writes + `Σ_p k_p` position marks per
   leaf, i.e. at most 32 plane-bit writes per sample
   (`B ≤ 31`), integer operations only, 0 MACs/sample, no
   floating point, one `L`-bit buffer (≤ 128 KiB at the
   eligibility cap) plus a ≤ 21-deep recursion stack. The
   decoder must validate before trusting output: mode ≠ `11`,
   `k ≤ L`, every decoded position in `[0, L)` and strictly
   increasing (guaranteed by construction if fields are in
   range; an out-of-range offset `≥ R` fails closed), and total
   bits consumed within the leaf payload with only zero padding
   (< 8 bits) remaining — else fail closed, no partial output
   trusted.

Worked example (arithmetic only, verified by `check.py` in this
directory implementing steps 4–5 on synthetic sets — a decoder
unit test, not gain evidence): `L = 16`, `S = {1, 2, 3, 14}`,
`k = 4`, `m = 2`, `s = 3`, feasible range `[2, 14]`, `R = 13`,
4 bits, offset 1; left `{1, 2}` in `[0, 3)`: 1 bit; then `{1}` in
`[0, 2)`: 1 bit; right `{14}` in `[4, 16)`: `R = 12`, 4 bits,
offset 10. Interpolative bits = 4 + 1 + 1 + 4 = 10; with mode
(2) + `k` field (`w = ceil(log2 17) = 5`) the plane costs 17
bits vs 18 bits raw (2 + 16). Round-trip of this and five other
synthetic sets (empty, full, singletons at both ends, a clustered
set at `L = 64`) is asserted by `check.py`.

### Exact reversible decoding argument

The decoder knows `L`, hence `w`; reads the selector, and if 1
reads `B` (6 bits), then per plane the 2-bit mode, which fixes
whether the next field is `L` raw bits or a `w`-bit `k` followed
by interpolative fields whose widths are determined recursively
by `(k, lo, hi)` alone — so the bit position after each plane is
known exactly and planes are parsed in order. Interpolative
decoding recovers `S` exactly: the median element is recovered
from its offset within its feasible range, and the left/right
subsets lie in disjoint intervals `[lo, s)` / `[s+1, hi)` with
known sizes `m` / `k−m−1`, so induction on `k` gives the whole
sorted set; mode `10` complements it. Sign and magnitude planes
then give `|r_i|` and its sign, hence `r_i` exactly (sign plane
is 0 wherever `r_i = 0` by construction; even a crafted sign=1,
magnitude=0 decodes to 0, so no negative-zero ambiguity).
Exactness depends on nothing about the hypothesis: every eligible
leaf round-trips bit-exactly, clustered or not; only the byte
total depends on how much position clustering exists. Decoding
is decoder-reproducible and lossless bit-exact by construction,
and any future run must still prove it by readback (below).

## Data

- Real, licence-verified corpus audio only. Splits are referred
  to generically here — a validation split for the
  mechanism/control check and a frozen held-out split for the
  byte gate — and neither was read for this preregistration.
- No synthetic data for selection or gain evidence (synthetic
  sequences may be used only as decoder unit tests, as in
  `check.py`, never counted). Nothing is fitted, so no training
  split is used and none may be used to add variants, modes, or
  syntax tweaks. Corpus-449 is not touched by this
  preregistration; using it would need its own authorisation
  under the decisions already pending with Greg.
- The frozen held-out split stays untouched unless validation
  passes all controls and a separate authorisation is given.
  One held-out evaluation under this preregistration.
- Under freeze F2 nothing here authorises any run or data read.

## Evaluation protocol (future, gated; not executed here)

1. Body-audit nearest priors (listed in the caveat above) and
   incumbent syntax for duplication; a duplicate voids H222.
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
   malformed-syntax fuzz (mode `11`, `k > L`, offset `≥ R`,
   payload overrun, nonzero padding) failing closed. Any
   mismatch voids the run.
4. Validation split: exact coded bytes, full charging as in
   steps 5–6. Mandatory controls, identical accounting and
   admission:
   - (a) **Shuffled-position null**: residuals within each leaf
     permuted by a fixed deterministic pseudo-random permutation
     (splitmix64 seeded by leaf index, frozen in the run
     protocol) before plane construction and coding, inverse
     permutation at decode, no extra signalling. Preserves each
     plane's popcount and the leaf's residual multiset, destroys
     position clustering.
   - (b) **No-complement ablation**: mode `10` forbidden (encoder
     chooses only raw vs 1-positions; the 2-bit mode field is
     still charged identically): isolates whether the
     dense-plane complement carries any win.
   - (c) **Popcount-only (Elias–Fano) ablation**: same modes,
     selector, `B`, and `k` fields, but the position set is
     coded by Elias–Fano instead of interpolative coding —
     frozen syntax: `l = max(0, floor(log2(L/k)))` for `k ≥ 1`
     (derived, not transmitted; `k = 0` costs no further bits);
     high parts `h_i = floor(s_i / 2^l)` written as unary gaps
     (`h_0` zero bits then a 1 bit, then `h_i − h_{i−1}` zero
     bits then a 1 bit, for each `i`), then the `k·l` low bits
     `s_i mod 2^l` in order. Its length depends on `k` and the
     largest position, not on clustering. Control only; it is
     not a variant that may be promoted under this number.
   - (d) **Raw-plane floor**: every plane raw (`(B+1)·(2+L)` bits
     plus the same selector/`B`/padding accounting): a sanity
     floor — any admitted H222 leaf losing to (d) indicates
     accounting leakage, since per-plane mode choice already
     includes raw.
   If (a) matches or beats H222 on validation, the
   position-clustering hypothesis is falsified even if bytes
   improve over the incumbent; if (c) matches or beats it, the
   interpolative/clustering claim is falsified likewise
   (sparsity alone would explain the win, and a popcount-only
   mechanism would need its own preregistration); if (b)
   matches or beats it, the complement claim is falsified.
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

- Saving <= 18,082 B → H222 killed, no retuning, no neighbouring
  variant (other median rule, gap coding, Elias–Fano promotion,
  cross-plane position sharing, cheaper mode syntax) under this
  number.
- Saving >= 45,206 B → H222 may proceed only to a separately
  preregistered confirmation and a Greg decision; advance is not
  integration, landing, or a release claim.
- Between 18,083 B and 45,205 B: inconclusive — neither killed
  nor advanced; no further held-out reads under this
  preregistration.

## Modal outcome and P(advance) (honest estimate)

Modal outcome: **killed**. Expected picture if ever run: H222 is
admitted on a minority of leaves (sparse high planes, quiet or
tonal leaves already cheap for the incumbent), rejected
elsewhere, and the net held-out saving lands at or below the
18,082 B kill threshold — plausibly near zero or slightly
negative once selector bits on every leaf are charged.
Reasoning: interpolative coding is within a small additive term
of the subset entropy `log2 C(L,k)` for unclustered sets and
below it only insofar as positions cluster beyond what popcount
implies; the incumbent's adaptive bitplane contexts already
exploit exactly that clustering (a 1-bit is predictable after
neighbouring 1-bits and in burst regions), so H222 must beat a
context model with a context-free set code on the planes that
carry most bytes — the dense low planes, where raw mode wins
and only the mode tax is paid. The sparse high planes where
H222 can win carry few absolute bytes against a 45,206 B
advance bar. **P(advance) ≈ 4%** (rough range 2–7%): the tail
case is held-out material with many leaves whose high planes are
sparse and tightly clustered in ways the incumbent's local
contexts price poorly. P(inconclusive band) ≈ 11%;
P(killed) ≈ 85%. These are priors, not measurements; no gain is
claimed.

## Failure modes

- Incumbent contexts already capture clustering: validation
  saving ≈ 0, admission rare, only selector bits are paid (the
  expected outcome on most material).
- Sparse but unclustered high planes (noise-like residuals):
  interpolative length ≈ subset entropy, no better than control
  (c); clustering claim falsified even if sparsity helps.
- Dense low/sign planes: raw mode chosen, 2-bit mode tax per
  plane eats sparse-plane wins on the same leaf; complement
  mode helps only if 0-positions are both sparse and clustered.
- Mode/`k`/selector/`B` overhead on small leaves: eligibility
  floor `L ≥ 64` does not guarantee the overhead is amortised;
  admission rejects, but selector bits remain charged.
- Accounting leakage: selector, mode, `k`, or padding costs
  undercharged would fake a win — controls (c)/(d) and the
  full-charging audit exist to catch exactly this.
- Implementation risk: recursion/width bugs, accepting offset
  `≥ R` or mode `11`, or payload overrun break exactness or
  hang the decoder; the SHA-256 gate and validation rules void
  such a run rather than letting it report bytes.

## Falsification / kill conditions

H222 as hypothesised is falsified/killed if any of: validation
fails to beat the incumbent; shuffled null (a) matches or beats
the real mechanism on validation; popcount-only ablation (c)
matches or beats it; the held-out saving is <= 18,082 B;
exactness fails anywhere; or the decoder-cost cap is breached.
No reinterpretation under this number after any of these.

## Revisit conditions

Revisit only if: (i) a future incumbent change leaves residuals
whose plane position sets are demonstrably more clustered beyond
popcount (measured, on validation, before any new
preregistration); (ii) position-set syntax can be coded
materially cheaper by a mechanism that is itself preregistered
and charged (that would be a new H number, not a retune of
H222); or (iii) Greg directs a transient/burst-heavy corpus
where the prior is stronger. Absent one of these, a killed H222
stays killed.

## What was NOT verified

- H222 was NOT RUN: no encoder/decoder implementation in the
  repo, nothing compiled, no audio/corpus/validation/held-out
  read, no bytes measured, no gain claimed. The only execution
  was `check.py` in this directory: threshold arithmetic, string
  presence, and synthetic-set round-trips of the step-4 recursion
  (unit tests only).
- Distinctness vs H1–H210 is title/keyword-level only (caveat
  above); no full body audit was performed.
- Decoder cost is an arithmetic estimate, not a measurement; no
  hardware, speed, or memory claim is made.
- Carried numbers (90,411,667 B denominator, FLAC/Monkey's/
  OptimFROG percentages, corpus-449 split) were not re-measured
  in this lane.
- AI449 and player P1–P160 scratch were inspected only at
  SUMMARY level (wave372–wave376); no patch was apply-checked
  and no AI449 artefact was audited in this lane.

**NOT RUN. No compression gain claimed. No audio read. Nothing
landed.**
