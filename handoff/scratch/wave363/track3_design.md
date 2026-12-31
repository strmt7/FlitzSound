# Wave363 track3 — H208 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` READ-ONLY; freeze F2:
land NOTHING, no commits/branches/PRs/tags/releases from this lane.
Scratch only in `~/workspace/flitzsound-work/wave363/`.
No training, no dumps, no held-out reads, no gate readings, no encode
run. **No compression gain is claimed or measured.**
Pending Greg decisions are not foreclosed: pin-mechanics confirmation
(unrecorded), F7/F1, G3, H13, RAM/host — this design changes no frame/
leaf length (not G3), appends no nonlinear feature taps to the OLS leaf
(not H13), implements no F7/F1 syntax, and touches no pin or RAM floor.
Real licence-verified data only in any future run.

## Numbering verification

- `wave362/track3_design.md` (read this wave) verified H1–H206 unique
  (registry `wave328/track-b/registry_h1_h138.tsv` H1–H138 plus
  `## H<n>` headings) and preregistered **H207** (frozen MPS/tensor-train
  tier model) as the next free number.
- This wave, light grep of `## H<n>` headings in wave353–362 markdown
  re-found H198–H207 exactly once each as headings, and `H208` had
  **zero hits** in wave353–363 scratch before this file was written.
- Therefore **H208 is the next free number**; no H208 lane exists prior
  to this preregistration. `check_track3.py` in this directory re-verifies
  numbering uniqueness and required fields mechanically.
- Candidate keywords `checkerboard`, `parity-split`, `even-first`,
  `bipartite` (residual-coding sense): no H1–H207 title hits in the
  registry/headings checked; `parity` hits found were player-parity and
  zigzag-parity wording, not a residual parity-split lane.

Standing proxy (carried, not re-measured): frozen held-out 33 total
**90,411,667 B**; series gates **kill ≤ 18,082 B** (0.02%) /
**advance ≥ 45,206 B** (0.05%) on that carried proxy.

## H208 — Parity-split (even-first) residual entropy coding: odd residuals conditioned on both already-decoded even neighbours, exact-admitted per leaf

### Hypothesis

The incumbent predictor and residuals `r_i` are unchanged. Within a
leaf, residual magnitudes/signs are locally correlated at lag 1, so an
odd-position residual `r_{2k+1}` is better predicted *probabilistically*
when both flanking even residuals `r_{2k}` and `r_{2k+2}` are already
known to the decoder than from causal history alone. Coding all even
residuals first (phase A), then all odd residuals (phase B) with a
frozen neighbour-context logit offset, may save ≥ 45,206 B on the
held-out-33 proxy after all charged syntax, despite phase-A context
starvation and a second arithmetic flush. This is a hypothesis to be
killed or advanced by the protocol below, not an expectation; the
incumbent causal contexts may already capture lag-1 dependence, and a
kill is a plausible outcome.

### Distinctness from closest priors

- **H207** (MPS/tensor-train tier model): no learned sequence model, no
  tier substream; H208 is a coding-order change plus a small frozen
  neighbour-context table over the incumbent bit probabilities.
- **D1 non-causal FIR** (rejected below kill gate): D1 changed the
  *sample predictor* using future PCM. H208 changes neither predictor
  nor residuals; it only reorders residual entropy coding inside an
  already-buffered, independently decodable leaf and conditions odd
  residuals on decoded residuals from the same leaf. No future PCM, no
  added latency beyond the leaf.
- **H68/H104/H118/H143/H163** (Haar/Walsh/cosine/wavelet-packet/MDCT
  transforms): no transform of residual values; values coded are the
  incumbent residuals verbatim, only order and probabilities change.
- **H25** (two-phase significance/refinement scan): phases there split
  by bitplane significance, not by sample-position parity, and no
  both-side neighbour context is used.
- **H92/H116/H189/H191** (mirrored/bit-reversed/stride/boustrophedon
  scans): fixed permutations without neighbour-conditioned
  probabilities; H208's claimed mechanism is the conditioning, and the
  reorder-only control (below) must be beaten, not merely the incumbent.
- **H44/H69/H95** (previous-bit / diagonal / lag-2 neighbour contexts):
  causal contexts only; none codes a later sample before an earlier
  one to make a right neighbour decoder-known.
- **H194/H196/H197** (transmitted latent/histogram/HMM path): nothing
  per-leaf is transmitted beyond the selector bit; the neighbour
  context is decoder-derivable from phase-A residuals.

### Exact protocol (future run only, post-freeze)

Preconditions: form-2 sequence completed and freeze lifted by the
coordinator/Greg; corpus-449 manifest re-verified licence-clean before
any audio is read; incumbent predictor/entropy stack frozen and
recorded by commit SHA at run time. If any precondition fails, do not
run.

1. **Lane definition (per leaf, independently decodable).** Predictor
   unchanged, producing residuals `r_0..r_{n-1}` as incumbent, per
   channel leaf as incumbent (no cross-channel model). Lane codes, in
   order: (i) 1 selector bit (charged, see accounting); (ii) phase A:
   even-index residuals `r_0, r_2, ...` in index order under incumbent
   bit probabilities, with any incumbent context feature that would
   reference a not-yet-decoded odd residual set to that feature's
   pre-specified neutral/absent state (the exact neutral-state mapping
   is frozen in code before any validation run and recorded); (iii)
   phase B: odd-index residuals `r_1, r_3, ...` in index order under
   incumbent bit probabilities plus the frozen neighbour logit offset
   of step 2. Arithmetic coder is flushed/restarted between phases
   (charged). State resets at every leaf boundary; seek/independent
   decodability preserved. If the incumbent stack cannot expose
   neutral-state masking of odd-referencing contexts, or per-phase
   flush, without changing incumbent behaviour, the lane is **not
   implementable as preregistered: stop**, do not substitute a
   different masking/order under this number.
2. **Neighbour-context offset.** For odd residual `r_{2k+1}`, context
   key = (magnitude-tier class of left even `r_{2k}`, magnitude-tier
   class of right even `r_{2k+2}` or ABSENT at leaf end, sign-agreement
   class of the two evens or ABSENT, bitplane class of the bit being
   coded: sign / top-significance / refinement / low). Tier classes are
   frozen now as {0, 1, 2–3, 4–7, 8+} by bit_length(|r|); bitplane
   classes as listed. Offset = frozen int8 logit table entry for the
   key, added to the incumbent final logit with the incumbent's own
   clamping; encoder and decoder use bit-identical integer arithmetic
   (table lookup + integer add, specified rounding). Table size menu
   frozen now: **coarse** (tier classes merged to {0, 1–3, 4+}) or
   **fine** (as above) — no post-hoc key redesign.
3. **Training/selection data (real, licence-verified only).** Offset
   table fitted on corpus-449 **train-244 only** (per-key empirical
   logit correction of incumbent bit outcomes, with shrinkage toward 0
   by key count; shrinkage strength from a frozen menu {16, 64, 256}
   pseudo-counts). Coarse/fine choice and shrinkage selected on
   **validation-87 only**. Corpus **heldout-118 not read** (reserved
   for a separately preregistered confirmation if H208 advances);
   frozen **held-out-33 not read** until step 4 controls pass.
   Synthetic data permitted only for unit tests (roundtrip, boundary
   cases), never for training, selection, or gain. Record
   performer-disjointness of the split as found; if not disjoint,
   disclose it with any result. Training recipe/flags recorded
   verbatim at run time under whatever frozen ai449 recipe then applies.
4. **Controls/ablations (validation-87, before any held-out
   evaluation):** (i) incumbent exact size; (ii) reorder-only: phases
   A/B exactly as lane but offset table identically zero — isolates
   reorder + extra-flush + phase-A starvation cost; (iii) left-only
   neighbour context (right-even key forced ABSENT) — isolates the
   both-side contribution; (iv) shuffled-neighbour sanity: neighbour
   keys permuted deterministically within leaf — must show no gain
   over reorder-only, else the harness is buggy and the run stops;
   (v) selected-table lane. Proceed to step 5 only if (v) beats (i),
   (ii), and (iii) on validation-87 exact bytes; otherwise record a
   validation kill and do not touch held-out-118 or held-out-33.
5. **Single held-out evaluation.** One exact-size evaluation on the
   frozen held-out-33 proxy, lane exact-admitted per leaf against the
   incumbent leaf. No re-runs with tweaked table/shrinkage/keys on
   held-out-33 (that would be held-out peeking); any variant is a new
   H number.
6. **Accounting (charged side info).** Charged against the lane: every
   selector bit, phase-A and phase-B stream bytes, arithmetic
   flush/alignment per phase per leaf. Frozen table size disclosed
   separately, capped at 32 KiB, with a secondary "table charged once
   per file" total reported alongside (primary gate is file bytes, as
   for the series). Exact admission bounds per-leaf regression to
   selector+extra flush; verify this bound per file and report worst
   file. Decoder must reproduce every probability from the selector,
   phase-A residuals, and the frozen table alone — no other side info.
7. **Exactness checks.** Bit-exact PCM roundtrip (SHA-256) on every
   evaluated file; crafted cases: leaf length 1 (no odd residual),
   leaf length 2, odd residual at leaf end (right neighbour ABSENT),
   all-zero leaf, maximum-magnitude residuals in both phases;
   decoder state-reset/seek test at leaf boundaries.

### Gates

- **Kill:** held-out-33 saving ≤ **18,082 B** → H208 killed, no
  integration, result recorded with controls.
- **Advance:** saving ≥ **45,206 B** → advance to a separately
  preregistered confirmation (corpus heldout-118 design) and
  integration proposal; advance is not itself integration or landing.
- **Between:** undecided; no integration, no held-out re-run; revisit
  only under the conditions below.
- Validation kill (step 4) counts as a kill without a held-out reading.

### Decoder MACs/sample cap

Per coded bit: one table lookup + one integer add (phase B only);
per sample this is bounded by the incumbent's own bit count and adds
**0 MACs/sample** of new multiply-accumulate work. Stated cap for this
lane: **≤ 8 MACs/sample** of added decoder work (expected 0; cap
covers key computation amortised per sample), incumbent cost unchanged
and excluded, stated as such. Encoder: exact-size trial of both lanes
per leaf (≈2× leaf encode), consistent with extreme-effort encoding;
decode cost is the binding number. Memory: table ≤ 32 KiB plus one
leaf of residuals already buffered by the incumbent.

### Failure modes / risks

Phase-A context starvation (even residuals coded without odd-neighbour
context features) may cost more than phase-B conditioning gains —
the most likely kill cause, isolated by control (ii); incumbent causal
contexts may already capture lag-1 residual dependence, leaving the
right neighbour redundant (control (iii) tests this); double arithmetic
flush overhead on short leaves; neutral-state masking may be
unimplementable without perturbing incumbent behaviour (stop rule in
step 1); table overfit to train-244 genres/performers, mitigated by
shrinkage menu + validation-87 selection; boundary ABSENT keys dilute
the table; 24-bit material may shift tier-class occupancy vs 16-bit;
sign-agreement key may be near-useless where signs are already
well-modelled.

### Revisit conditions

If killed: revisit only if (a) the incumbent predictor/entropy stack
changes enough to alter lag-1 residual dependence materially, (b) a
stride-3/stride-4 generalisation (code every s-th residual first, then
condition the rest on decoded neighbours) is preregistered as a new
number, or (c) Greg raises the table-size cap — never by re-running
H208 variants on held-out-33. If undecided: confirmation design on
corpus heldout-118 as a new preregistration, with H208's held-out-33
number carried as-is. If advanced: integration still requires
post-freeze landing process and does not pre-empt pin-mechanics, F7/F1,
G3, H13, or RAM/host decisions.

**Status: PREREGISTERED NOT RUN. No gain claimed. Nothing landed.**
