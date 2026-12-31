# Wave351 track2 — H196 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` is READ-ONLY for this
lane: no repo file edited, nothing landed/committed/released/tagged,
nothing compiled, encoded, trained, or measured.
**No compression gain claimed or measured. The experiment was not
run in this wave.** Status: **PREREGISTERED NOT RUN**, gated behind
form-2 / RAM and explicit authorization for a heavy exact run.
Freeze F2 stands; nothing landed.

Held-out standing (unchanged, context only, not re-measured):
frozen held-out 33/33, total **90,411,667 B**, −5.36% vs FLAC-8,
−0.99% vs Monkey's, +1.15% vs OptimFROG, **NOT SOTA**.
Compression only; real licence-verified data only.

## Numbering / duplication check (done before writing)

Method: (1) read `wave350/track2_h195_preregistration.md` in full
(H195 = charged frame-cluster decode order) for format, thresholds,
and mechanism; (2) read the full H1–H138 title registry
`wave328/track-b/registry_h1_h138.tsv`; (3) extracted `## H139`–
`## H195` headings from the wave directories, giving one title per
number H139–H195 with no gaps and no H196 heading; (4) keyword-
scanned the registry and the H139–H195 titles for this mechanism's
vocabulary: `histogram` 0 hits, `Huffman` 0, `Fibonacci`/`Elias` 0,
`crest` 0. **H196 is the next free number.**

Limits of the check (stated honestly): it is title/heading-level
plus keyword scan, not a full-text semantic read of every H1–H195
body; a prior lane could in principle contain a transmitted-
histogram aside under different vocabulary that titles and these
keywords miss. The run amendment must therefore re-audit the named
incumbent and the closest priors below at body level before any
scoring, and if a prior lane is found to already transmit a
file-level residual-magnitude histogram (or equivalent whole-file
distribution summary) to condition entropy probabilities, H196 is
void as a duplicate, not reinterpreted.

## H196 — Per-file charged transmitted residual log-magnitude histogram prior: 16 four-bit log-count bin codes over incumbent residual bit-lengths, decoded into a frozen plane-significance logit offset blended against a train-244 population prior, exact-admitted per file

- **Hypothesis / mechanism:** Online entropy adaptation is causal:
  at every cold start (file start, and any per-frame/per-leaf reset
  the incumbent performs) it must re-learn this file's residual
  magnitude distribution from scratch, and it can never use the
  file's future to know that, say, this recording is unusually
  quiet, loud, sparse, or heavy-tailed for its genre. A whole-file
  distribution summary is tiny, so H196 buys it explicitly and
  charges it in full:
  - The encoder first runs the named incumbent exactly as shipped
    and collects its residuals for the whole file (both channels
    pooled; predictor, residuals, leaf/frame structure, contexts,
    scan order, and adaptation rules are bit-for-bit the
    incumbent's — nothing is transformed, reordered, split, or
    re-predicted). Each residual falls in bin
    `b = 0` if `r = 0`, else `b = floor(log2|r|) + 1`, capped at
    bin 15 (so bins 0–15 cover zero plus bit-lengths 1–15+; the
    cap/bin-edge rule for wider residuals, e.g. 24-bit, is frozen
    in the run amendment before validation scoring and may not
    change afterwards).
  - The file header carries **16 bin codes of 4 bits each = 8
    bytes**, where code `c_b = clamp(round(log2(1 + count_b)), 0,
    15)` for the exact whole-file bin count `count_b`. There is
    no encoder search: the codes are a deterministic function of
    the incumbent residuals, never optimised against exact coded
    size (that would be a successor lane). The decoder
    reconstructs weights `w_b = 2^{c_b} − 1` and derives a
    plane-significance prior `s_p` for each bitplane `p` by the
    frozen formula in the run amendment (candidate, to be frozen
    verbatim or replaced before validation: `s_p` = share of
    total weight in bins above `p`, with a frozen epsilon floor).
  - The prior enters only as a logit offset on significance-bit
    probabilities: `logit p' = logit p_inc + beta × (logit s_p −
    logit s_p,pop)`, where `s_p,pop` is the same quantity computed
    from a frozen population histogram fitted on corpus-449
    **train-244 only** (real licence-verified audio) and `beta`
    is selected from the frozen menu {0.25, 0.5, 1.0} on
    validation-87 only, then frozen. Sign bits, refinement bits,
    contexts, and adaptation are untouched; the offset is
    constant over the file for a given plane.
  - Worked example (definition check only, no audio, no gate
    number): bin counts [0, 1, 3, 7] for bins 0–3 give codes
    [0, 1, 2, 3] and reconstructed weights [0, 1, 3, 7] exactly.
    The full header is 16 codes × 4 bits = 64 bits = 8 bytes
    before selector/flags/padding, all charged below.
  - Rationale, strongest form: 8 charged bytes per file is
    negligible against multi-megabyte files, yet the summary is
    exactly the information causal adaptation lacks at cold
    starts and under slow regime drift — the file's own global
    magnitude shape, including its future. Conversely, adaptation
    may converge within a small fraction of the file (or state
    may already carry across leaves), 4-bit log quantisation is
    coarse, a single global histogram mismatches every local
    regime of a non-stationary file, and the incumbent's contexts
    may already encode magnitude shape so well that a plane-level
    offset adds nothing — so the modal outcome is kill (below),
    and admission is exact-size.

## Why distinct (distinctness)

- **H195** (charged frame-cluster decode order) reorders whole
  frames and changes which predecessor's entropy state each frame
  inherits, paying a cluster label per frame. H196 reorders
  nothing, changes no state inheritance, and pays one 8-byte
  histogram per file; frames/leaves decode in original order with
  the incumbent's exact state rules. The mechanisms share only
  "charged side information", which is the admission discipline,
  not the mechanism.
- **H194** (transmitted latent hyperprior) sends a per-leaf latent
  chosen by analysis-by-synthesis search and expands it through a
  frozen trained tiny decoder into a per-subblock probability
  field. H196 sends one explicit, human-readable histogram per
  file, computed deterministically with no search, no trained
  decoder, and no per-subblock field — a single plane-level logit
  offset. **H16** (population cold-start priors) is one frozen
  shared prior for all files; H196's whole point is the
  file-specific deviation from that population prior, transmitted
  and charged. **H128 / H148** (warm-start snapshot library /
  selector) initialise adaptation state from shipped snapshots;
  H196 ships no snapshot and copies no counts — it offsets
  probabilities by a decoded distribution summary while adaptation
  state evolves exactly as the incumbent's.
- **H36** (GARCH conditional-variance context) and the trailing-
  statistic context family (H73/H76/H79/H80 etc.) are
  decoder-derivable from the causal past and transmit nothing;
  H196 is non-causal whole-file information that exists at the
  decoder only because it was transmitted and charged. **H51**
  (temperature recalibration) and **H99** (affine logit
  recalibration) rescale the incumbent's own logits with per-leaf
  parameters; H196 adds an externally-sourced, plane-indexed
  offset derived from a transmitted distribution, with one global
  blend weight. **H132** (gain-envelope shape library) factors the
  residual by a shipped shape; **H145** (generalized-Gaussian
  shape menu) selects a parametric shape class; H196 factors
  nothing, selects no shape class, and leaves every residual
  bit-for-bit unchanged. **H66** (move-to-front recoding) and
  **H59** (sorted residual + permutation rank) recode/reorder
  residual values; H196 recodes no value.
- Closed negatives are not reopened: not pooled/library
  compression (closed at scale, charged negative; the histogram
  is computed from, transmitted with, and charged to one file
  only, with the per-file standalone incumbent as fallback), not
  component decomposition (nothing is split or subtracted), not
  segment copy / pattern library (no waveform referenced), not a
  standalone MLP/GRU/transformer or any trained network in the
  decode path (only a population histogram and one scalar beta
  are fitted offline), not CTW/PPM (no context-tree or
  escape-symbol model; the incumbent coder is unchanged), not
  companding/fractal/rotation (no transform), not h64 (failed
  guarded gate; unrelated mechanism).

- **Eligibility / coverage:** every file is eligible; eligibility
  needs no signalling. Coverage reported three ways on every
  population scored — admitted files / all files, admitted-file
  frames / all frames, admitted incumbent bytes / total incumbent
  bytes. No per-admitted-file rate may be extrapolated to the
  held-out total without the measured coverage fraction; the
  decision quantity is exact whole-file bytes only, so coverage
  is already priced in.

- **Selector / side-info, fully charged:** one binary selector per
  file over {incumbent, histogram-prior variant}, arithmetic-coded
  at frozen uniform p = 1/2, charged for every file whether
  admitted or not. For admitted files the 8-byte histogram is
  charged at its **actual coded byte cost** including any
  flush/restart and byte-alignment padding — never free, never
  charged at a nominal estimate if the implementation codes it
  differently. Also charged: 1 byte/file lane-present flag and
  any header/version bytes the variant adds. The shipped
  population histogram (16 codes) and beta are disclosed with
  exact size and hash in the run amendment; not charged per file
  (consistent with shipped incumbent model weights), but a
  secondary ledger adding those bytes once to the variant total
  must be reported, and an advance that survives only without
  that line must be flagged as such. Any extra side-info an
  implementation adds enters the ledger or the run is void.
  Admission is exact-size per file: the variant is admitted only
  if its exact total file bytes (payload + histogram + selector
  allocation + flags/headers + padding) is strictly smaller than
  the incumbent's exact total for the same file; ties keep the
  incumbent. Headline saving = incumbent exact total bytes −
  variant exact total bytes over the whole population, with an
  itemised ledger (payload, histogram, selector, flags/headers,
  flush/padding, population-prior secondary line) reconciling to
  that difference exactly; the headline governs the verdict.

- **Model / training (frozen before scoring):** population
  histogram fitted on corpus-449 **train-244 only**, real
  licence-verified audio, no synthetic training data (synthetic
  signals solely for round-trip/unit tests, never for any gate
  number or fitting). Bin edges/cap, code quantisation, the
  `s_p` formula and epsilon floor, and the logit-offset rule are
  frozen in the run amendment before validation scoring.
  Validation-87 is used only to select beta from {0.25, 0.5, 1.0}
  and for implementation sanity; then **one** guarded held-out-33
  shot. No held-out track, excerpt, or statistic may influence
  bins, population prior, beta, or any file's histogram (each
  file's histogram comes from that file's incumbent residuals
  only, which is the mechanism, and is charged).
- **Matched control (mandatory):** identical machinery, charging,
  beta, population prior, offset rule, and admission, but the 16
  bin codes are cyclically rotated by 8 bins before decoding
  (bin `b` receives the code of bin `b − 8 mod 16`), preserving
  the exact code multiset, header bytes, and offset magnitudes
  while destroying the alignment between histogram mass and
  magnitude plane. H196 must beat the control by > 18,082 B on
  held-out-33 **in addition to** clearing the headline gate;
  beating the incumbent but not the control is a kill of the
  claimed mechanism (a generic logit perturbation / beta
  recalibration effect, i.e. H51/H99 territory, would be the
  explanation). Secondary diagnostics only (no gate): saving by
  position within file (first leaf/frame vs later, to show
  whether wins concentrate at cold starts as hypothesised),
  admitted-file fraction, and histogram-code distribution.

## Exact measurement protocol / thresholds (frozen)

- **Population / basis:** frozen held-out 33, incumbent exact
  total **90,411,667 B** (e8 pin `2c671d4`). Real
  licence-verified audio only. Heldout-118 secondary must be
  same-sign for advance. Per-track savings, max single-track
  share, 16/24-bit and mono/stereo slices, admitted-file
  fraction: diagnostics only — no slice gates, no slice rescue.
- **Kill ≤ 18,082 B** charged exact saving
  (= floor(90,411,667 × 0.0002) = floor(18,082.3334), i.e.
  0.02%); **advance ≥ 45,206 B**
  (= ceil(90,411,667 × 0.0005) = ceil(45,205.8335), i.e.
  0.05%); strictly between is undecided. Thresholds are
  absolute bytes, never recomputed as a percentage of a
  different total.
- **Incumbent naming:** the shipped stack additionally
  includes Mode3/h48 (whole-file total unmeasured); the run
  amendment must name exactly one incumbent — (a) frozen e8
  at `2c671d4` (90,411,667 B), or (b) the then-current stack
  whose exact held-out-33 total is measured first in a
  separately gated heavy run — before H196 runs, and must audit
  the named incumbent for any existing transmitted histogram,
  whole-file distribution summary, file-level prior, or
  equivalent stage, plus its exact cold-start/reset behaviour
  (where adaptation state resets determines where a global prior
  could help). No saving may be claimed against an unnamed
  incumbent.
- Changing bins/cap, quantisation, the `s_p` formula, beta menu,
  population prior, charging, control, or thresholds after seeing
  held-out numbers creates a successor lane (H197+), never a
  rerun.

- **Decode determinism / cost:** bin codes, weights, and the
  offset table are exact integer/fixed-point operations frozen in
  the amendment; encoder and decoder must agree on the offset for
  every plane, and a shipped decoder must reject a histogram
  header whose length disagrees with the frozen 16-code format
  (fuzz required before any landing, not part of the trial
  verdict). Round-trip must be bit-exact PCM on every scored
  file, verified before any byte total is accepted. Decode cost:
  one 16-entry offset table computed per file, then one logit
  addition per significance bit — no added per-sample MACs, no
  seeking or streaming regression (decode order and state rules
  are the incumbent's; the histogram sits in the header).
  Encoder cost: one incumbent residual pass to build the
  histogram (already required for exact admission) plus exact
  codings of incumbent, variant, and control in the trial only.

- **Risks / confounds (stated pre-run):** (i) Online adaptation
  may converge so fast, or state may carry so effectively across
  leaves/frames, that the global prior is redundant after a
  negligible prefix — the position-within-file diagnostic exists
  to expose exactly this. (ii) A single global histogram
  mismatches local regimes in non-stationary files and can hurt
  later sections even if it helps cold starts; exact per-file
  admission bounds the loss to the charged selector. (iii) 4-bit
  log quantisation plus the bin-15 cap may erase precisely the
  tail-shape information that distinguishes files, especially at
  24-bit. (iv) Beta selected on validation-87 and a population
  prior from train-244 can overfit corpus idiosyncrasies; the
  one-shot held-out-33 and same-sign heldout-118 requirements are
  the guard, and a lone advance among 196 lanes is weak evidence
  until independently reproduced. (v) The rotated-bin control
  preserves offset magnitudes but its offsets are actively wrong
  rather than neutral, so beating it is necessary but not
  sufficient evidence of the claimed mechanism; it is a mechanism
  discriminator, not an exact null, and is disclosed as such.
  (vi) If the named incumbent already transmits any file-level
  summary or warm-starts from file-derived state, the headroom
  may already be taken and H196 reduces to a duplicate — the
  incumbent audit is the guard.

- **Modal outcome: kill.** The histogram tax is tiny, but so,
  most likely, is the prize: a mature online stack's adaptation
  probably recovers the file's magnitude shape within a small
  fraction of the file, its contexts already condition on
  magnitude structure the plane-level offset cannot see, and
  global-shape mismatch on non-stationary material eats the
  remainder; the most likely result is a small positive
  admitted-file effect that does not clear 18,082 B charged on
  held-out-33, or clears the incumbent but not the rotated-bin
  control. The lane is still worth its one exact shot because a
  charged whole-file distribution summary is absent from H1–H195
  as worded, it is the cheapest possible form of Greg's
  whole-file/pattern direction (no library, no copy, no trained
  network, no decode-order or seek regression), and the matched
  control makes the verdict attributable to histogram alignment
  specifically.

- **Status / revisit:** PREREGISTERED NOT RUN. No gain
  claimed, no verdict. Revisit only via the gated exact
  protocol above, once form-2 / RAM gating clears and a heavy
  exact run is explicitly authorized, with the incumbent named
  and the bin/quantisation/offset specification frozen in a
  run amendment first. A kill closes H196 as worded; any
  revival (per-leaf or per-frame histograms, finer quantisation,
  encoder-searched codes, sign/refinement offsets, two histograms
  per channel, regime-segmented histograms) is a successor
  lane (H197+), never a rerun. An undecided result may be
  revisited only with a pre-registered larger-population exact
  run on licence-verified data not used for the first shot, at
  the same frozen gates.

## Checker

`python3 check_track2.py` (this directory) — must exit 0. It
verifies: this file exists; baseline 90,411,667 B and gates
18,082 B (0.02%) / 45,206 B (0.05%) present with correct
arithmetic; NOT RUN status and no-gain-claimed wording
present; H196 heading and distinctness section present; and
the worked-example histogram quantisation and 8-byte header
arithmetic hold. It runs no experiment, trains nothing, and
measures no audio.
