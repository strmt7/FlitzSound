# Wave364 track3 — H209 preregistration (scratch only, PREREGISTERED NOT RUN)

Freeze F2: land NOTHING, no commits/branches/PRs/tags/releases from this
lane. Scratch only in `~/workspace/flitzsound-work/wave364/track3_design/`.
No training, no dumps, no held-out reads, no gate readings, no encode run
was performed for this preregistration. **No compression gain is claimed
or measured.** Pending Greg decisions are not foreclosed: pin-mechanics
confirmation (unrecorded), F7/F1, G3, H13, RAM/host — this design changes
no frame/leaf length (not G3), appends no nonlinear feature taps to the
OLS leaf (not H13), implements no F7/F1 syntax, and touches no pin or RAM
floor. Real licence-verified data only in any future run.

## Numbering verification

- Wave363 `SUMMARY.md` records: "H208 preregistered NOT RUN (numbering
  verified, H207 last, no prior H208). Parity-split (even-first) residual
  entropy coding …" and `wave363/track3_design.md` is the H208 design.
- This wave, a light text grep (`.md/.txt/.py/.sh/.tsv`, files < 2 MB)
  over `wave300`–`wave364` scratch found **zero files containing `H209`**
  before this file was written; `check_track3.py` re-verifies this
  mechanically, excluding this wave364 directory itself.
- Therefore **H209 is the next free number**; no H209 lane exists prior
  to this preregistration, so no renumbering is needed.
- Mechanism keywords `coprime`, `residue class`, `primorial`,
  `factorial` had 0 hits in wave300–363 top-level markdown plus the
  H1–H138 registry (`wave328/track-b/registry_h1_h138.tsv`); `chinese`/
  CRT had 1 hit, a keyword-absence note in the H193 preregistration
  (wave348), not a lane. Caveat: distinctness is title/keyword-level
  plus the nearest-prior analysis below; a body audit of nearest priors
  is required before any future run, and a duplicate voids H209.

Standing proxy (carried, not re-measured): frozen held-out 33 total
**90,411,667 B**, −5.36% vs FLAC-8, −0.99% vs Monkey's -c5000, +1.15%
vs OptimFROG max — **NOT SOTA**. Series gates on that carried proxy:
**kill ≤ 18,082 B** (0.02% of 90,411,667 = 18,082.3334 B, floored) /
**advance ≥ 45,206 B** (0.05% of 90,411,667 = 45,205.8335 B, rounded
up). The proxy is not re-measured by this lane.

## H209 — Coprime-modulus (CRT) residual split: zigzag residual factored into quotient plus two small coprime residue symbols, exact-admitted per leaf

### Hypothesis

The incumbent predictor and residuals `r_i` are unchanged. Let
`u_i = zigzag(r_i) ≥ 0`. For a frozen coprime modulus pair
`(m1, m2)` with `M = m1·m2`, write `u_i = M·q_i + d_i`,
`0 ≤ d_i < M`, and factor the offset by the Chinese remainder theorem
into `a_i = d_i mod m1` and `b_i = d_i mod m2`; `(q_i, a_i, b_i)`
determines `u_i` uniquely. The incumbent bitplane stack is a base-2
representation: any structure in the residual distribution at
non-power-of-two periods — e.g. quantization grids, sample-rate-
conversion or dither periodicities, or generator step sizes in the
source material — is fragmented across bitplanes and their contexts.
Coding `a_i` and `b_i` as small symbols (3-ary/5-ary for the primary
pair) under dedicated adaptive contexts keyed by quotient magnitude
tier may expose such period-`m1`/`m2` structure with far fewer
contexts than a joint `M`-ary symbol, saving ≥ 45,206 B on the
held-out-33 proxy after all charged syntax. This is a hypothesis to
be killed or advanced by the protocol below, not an expectation: if
residues are near-uniform given the quotient (the plausible default
for well-modelled audio), the extra streams and flushes make this a
kill, and that outcome is likely.

### Distinctness from closest priors and closed directions

- **H208** (parity-split even-first coding): no coding-order change by
  sample position, no neighbour conditioning; sample order is
  unchanged and the split is over the residual *value* by coprime
  moduli, not over positions.
- **H60** (modular wrap-around / circular-domain remapping) and
  **H168** (modulo-M wrapped residual): those wrap/remap the residual
  into a circular domain; H209 keeps the full magnitude in an exact
  quotient stream and transmits both coprime residues, so nothing is
  wrapped or truncated and reconstruction is by CRT, not unwrapping.
- **H17** (nibble-symbol arithmetic lane): base-16 (power-of-two)
  symbol coding, exactly the representation whose fragmentation H209
  hypothesises against; the base-16 split is a mandatory control
  below, not the lane.
- **H193** (exponent/mantissa split): splits by octave (scale +
  within-octave detail); H209 splits by coprime moduli at fixed
  period `M`, with no scale stream.
- **H192** (previous-residual XOR-delta), **H94** (delta-of-residual):
  no inter-sample transform; each residual is factored independently.
- **H50** (Gray-coded zigzag), **H66** (move-to-front recoding),
  **H59** (sorted-residual gap + permutation rank): no relabelling,
  sorting, or permutation; `a_i`/`b_i` are arithmetic residues.
- **H207** (MPS/tensor-train tier model), **H194/H196/H197**
  (transmitted latent/histogram/HMM path): no learned sequence model
  and nothing per-leaf transmitted beyond the selector bit; residue
  probabilities are online-adaptive from decoder-known symbols plus a
  frozen prior.
- **Pooled / library / component directions** (closed negative at
  scale for pooled; H123/H127/H131/H135 component splits): no pooling
  across songs/files, no shared carrier, no signal component is
  subtracted; the factorisation is per-residual and exact.

### Exact protocol (future run only, post-freeze)

Preconditions: form-2 sequence completed and freeze lifted by the
coordinator/Greg; corpus-449 manifest re-verified licence-clean before
any audio is read; incumbent predictor/entropy stack frozen and
recorded by commit SHA at run time; nearest-prior body audit done. If
any precondition fails, do not run.

1. **Lane definition (per leaf, independently decodable).** Predictor
   unchanged, producing residuals `r_0..r_{n-1}` per channel leaf as
   incumbent (no cross-channel model). Every leaf is eligible
   (eligibility must not depend on residual values, else it would be
   uncharged side info); `q_i ≤ floor(u_max/M) < u_max`, so the
   quotient fits any range the incumbent accepts for `u`. Lane codes,
   in order: (i) 1 selector bit (charged, see accounting); (ii)
   quotient stream `q_0..q_{n-1}` in index order under the incumbent
   bitplane stack with sign forced absent/zero; (iii) residue stream
   A: symbols `a_i ∈ [0, m1)` in index order; (iv) residue stream B:
   symbols `b_i ∈ [0, m2)` in index order. The arithmetic coder is
   flushed/restarted between streams (charged). State resets at every
   leaf boundary; seek/independent decodability preserved. If the
   incumbent stack cannot code a non-negative quotient sequence, or
   small-alphabet symbols, or per-stream flush, without changing
   incumbent behaviour, the lane is **not implementable as
   preregistered: stop**; do not substitute a different split/order
   under this number.
2. **Frozen menu (no post-hoc redesign).** Modulus pair menu:
   `(3,5)` primary, `(3,7)`, `(5,7)`. One pair is selected globally
   (step 3), never per leaf, so no per-leaf pair header exists beyond
   the selector bit. Residue probabilities: online adaptive counts,
   reset per leaf, keyed by (quotient tier of `q_i` by
   bit_length: {0, 1, 2–3, 4–7, 8+}, previous same-stream symbol or
   START); initial counts are a frozen Dirichlet prior fitted on
   train-244 (step 3) scaled by a shrinkage menu {4, 16, 64} total
   pseudo-counts per context. Encoder and decoder use bit-identical
   integer arithmetic for probabilities and for CRT reconstruction
   (`d` from a frozen `M`-entry table indexed by `(a,b)`, then
   `u = M·q + d`, then inverse zigzag).
3. **Training/selection data (real, licence-verified only).** Priors
   fitted on corpus-449 **train-244 only**. Modulus pair and
   shrinkage selected on **validation-87 only**, by exact bytes with
   the controls of step 4. Corpus **heldout-118 not read** (reserved
   for a separately preregistered confirmation if H209 advances);
   frozen **held-out-33 not read** until step 4 controls pass.
   Synthetic data permitted only for unit tests (roundtrip, CRT
   boundary cases), never for training, selection, or gain. Record
   performer-disjointness of the split as found; if not disjoint,
   disclose it with any result. Training recipe/flags recorded
   verbatim at run time under whatever frozen ai449 recipe then
   applies.
4. **Controls/ablations (validation-87, before any held-out
   evaluation):** (i) incumbent exact size; (ii) base-16 split:
   identical three-stream structure with `u = 16·q + d`, `d` coded as
   one 16-ary symbol stream with the same tier/previous-symbol
   contexts — isolates non-power-of-two period structure from mere
   stream-splitting; (iii) joint mod-`M` symbol: `d_i` coded as one
   `M`-ary symbol stream, same contexts — isolates the coprime
   factorisation from joint residue modelling; (iv) uniform-prior
   CRT lane (priors flat, adaptation only) — isolates the fitted
   prior; (v) shuffled-residue sanity: `(a_i,b_i)` pairs permuted
   deterministically within leaf before coding (decoder-inconsistent
   by construction, byte-count only) — must show no gain over (i),
   else the harness is buggy and the run stops; (vi) selected CRT
   lane. Proceed to step 5 only if (vi) beats (i), (ii), and (iii) on
   validation-87 exact bytes; otherwise record a validation kill and
   do not touch heldout-118 or held-out-33.
5. **Single held-out evaluation.** One exact-size evaluation on the
   frozen held-out-33 proxy, lane exact-admitted per leaf against the
   incumbent leaf. No re-runs with tweaked pair/shrinkage/contexts on
   held-out-33 (that would be held-out peeking); any variant is a new
   H number.
6. **Accounting (charged side info).** Charged against the lane:
   every selector bit, all three stream byte counts, and arithmetic
   flush/alignment padding per stream per leaf (three flushes vs the
   incumbent's one; the two extra flushes are charged, not assumed
   free). Admission compares exact coded bytes per leaf including
   selector and flush padding, so per-leaf regression vs the
   incumbent is bounded by selector + extra flushes; verify this
   bound per file and report the worst file. Frozen prior/table size
   disclosed separately, capped at 32 KiB, with a secondary "table
   charged once per file" total reported alongside (primary gate is
   file bytes, as for the series). Decoder must reproduce every
   probability and every residual from the selector, the three
   streams, and the frozen prior/table alone — no other side info.
7. **Exactness checks.** Bit-exact PCM roundtrip (SHA-256) on every
   evaluated file; crafted cases: leaf length 1, all-zero leaf,
   `u = M-1, M, M+1` boundaries, maximum-magnitude residuals of both
   signs, 16-bit and 24-bit extremes; decoder state-reset/seek test
   at leaf boundaries; CRT table verified exhaustive over all
   `(a,b)` pairs for the selected moduli.

### Gates

- **Kill:** held-out-33 saving ≤ **18,082 B** → H209 killed, no
  integration, result recorded with controls.
- **Advance:** saving ≥ **45,206 B** → advance to a separately
  preregistered confirmation (corpus heldout-118 design) and
  integration proposal; advance is not itself integration or landing.
- **Between:** undecided; no integration, no held-out re-run; revisit
  only under the conditions below.
- Validation kill (step 4) counts as a kill without a held-out reading.

### Decoder MACs/sample cap

Per sample: one `M`-entry table lookup for `d`, one multiply-add
`u = M·q + d`, plus context-index computation for two small symbols.
Stated cap for this lane: **≤ 4 MACs/sample** of added decoder work
(expected 1), incumbent cost unchanged and excluded, stated as such.
Encoder: exact-size trial of both lanes per leaf (≈2× leaf encode),
consistent with extreme-effort encoding; decode cost is the binding
number. Memory: prior/table ≤ 32 KiB plus one leaf of quotients
already buffered by the incumbent.

### Failure modes / risks

Residues near-uniform given quotient tier (most likely kill cause;
controls (ii)/(iii) show whether any residue structure exists at
all); two extra arithmetic flushes per leaf may exceed any residue
gain on short leaves; quotient stream coded without sign/low-plane
context the incumbent would have used, possibly costing more than
the residue streams save; context dilution across tier × previous-
symbol keys, worst for `(5,7)`; prior overfit to train-244
genres/performers, mitigated by shrinkage menu + validation-87
selection; 24-bit material may shift quotient-tier occupancy vs
16-bit; small-alphabet symbol coding may be unimplementable in the
incumbent stack without perturbing it (stop rule in step 1); any
apparent gain may be generic stream-splitting (control (ii)) or
joint-residue modelling (control (iii)) rather than coprime
factorisation, in which case H209 as hypothesised is falsified even
if bytes improve.

### Falsification / kill criteria (summary)

H209 is falsified/killed if any of: validation-87 selected lane fails
to beat incumbent, base-16, or joint mod-`M` controls; shuffled-
residue control shows a gain (harness bug, run stops); held-out-33
saving ≤ 18,082 B; exactness/roundtrip fails; or the lane proves
unimplementable as specified. No criterion may be relaxed after
seeing validation or held-out numbers.

### Revisit conditions

If killed: revisit only if (a) the incumbent predictor/entropy stack
changes enough to alter low-order residual structure materially,
(b) a different modulus family (e.g. three coprime moduli) is
preregistered as a new number, or (c) Greg raises the table-size
cap — never by re-running H209 variants on held-out-33. If
undecided: confirmation design on corpus heldout-118 as a new
preregistration, with H209's held-out-33 number carried as-is. If
advanced: integration still requires post-freeze landing process and
does not pre-empt pin-mechanics, F7/F1, G3, H13, or RAM/host
decisions.

**Status: PREREGISTERED NOT RUN. No gain claimed. Nothing landed.**
