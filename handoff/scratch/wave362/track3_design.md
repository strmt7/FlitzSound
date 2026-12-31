# Wave362 track3 — H207 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound` READ-ONLY; freeze F2
`bf0b415`; nothing lands, no commits/branches/PRs/tags/releases from this
lane. No training, no dumps, no held-out reads, no gate readings, no
encode run. **No compression gain is claimed or measured.**
Pending Greg decisions are not foreclosed: pin-mechanics confirmation
(unrecorded), F7/F1, G3, H13, RAM/host — this design changes no frame/
leaf length (not G3), appends no nonlinear feature taps to the OLS leaf
(not H13), implements no F7/F1 syntax, and touches no pin or RAM floor.
Real licence-verified data only in any future run.

## Choice justification: (a) preregister, not (b) ai449/core patch review

Checked wave350–361 `SUMMARY.md` headlines plus H titles (light grep /
title extraction only). Form-2/ai449 readiness and fail-open audits recur
in essentially every recent wave (wave350–361 summaries; e.g. ai449
manifest audit wave355, readiness 6/6 PASS waves355–359, claim/readiness
audit wave360, wrapper/validator audit wave361), so another ai449/core
scratch review this wave would duplicate that lane. The H-series instead
advances exactly one number per wave (H200 wave355 … H206 wave361), so
the non-duplicated light track is the next preregistration.

Numbering verified this wave: registry
`wave328/track-b/registry_h1_h138.tsv` (H1–H138) plus `## H<n>` headings
grepped from `wave3*/**/*.md` (wave362 excluded) gives **206 unique
titles, H1–H206, none missing**. `H207` occurs in wave353–361 only once,
as generic successor wording in wave361's H206 file (line 208,
"(H207+), never a rerun"), never as a preregistered lane.
**H207 is the next free number.** Candidate keywords `tensor`,
`matrix product`, `born machine`: 0 title hits in H1–H206; body grep
over wave353–361 markdown: 0 hits. (Rejected during selection because
already used: syndrome/LDPC-style binning H57, GARCH H36, changepoint
H39, damped sinusoid H65, grammar dictionary H140, segment copy H156.)

Standing proxy (carried, not re-measured): frozen held-out 33 total
**90,411,667 B**; series gates **kill ≤ 18,082 B** (0.02%) /
**advance ≥ 45,206 B** (0.05%).

## H207 — Frozen matrix-product-state (tensor-train) autoregressive probability model over the residual magnitude-tier sequence, exact-admitted per leaf

### Hypothesis

The incumbent predictor's residual magnitude-tier sequence
`t_i = min(bit_length(|r_i|), 19)` (alphabet size A = 20, tier 19 =
escape for bit_length ≥ 19) carries long-range, non-Markovian dependence
(onset/decay envelopes, vibrato/beat periodicity, phrase-level dynamics)
that the incumbent's local bitplane contexts capture only partially. A
frozen matrix-product state (MPS) with small bond dimension D — a
compressed, learned summary of the entire decoded tier history within a
leaf — predicts the next tier better than local contexts, by enough that
coding tiers under the MPS (detail bits still incumbent-coded, below)
saves ≥ 45,206 B on the held-out-33 proxy after all charged syntax.
This is a hypothesis to be killed or advanced by the protocol below,
not an expectation; the incumbent stack is strong and a kill is a
plausible outcome.

### Distinctness from closest priors

- **H197** (transmitted HMM regime path): H207 transmits no state/path;
  the MPS state is decoder-derivable from already-decoded tiers, and the
  model is a continuous tensor contraction, not a K=4 discrete regime.
- **H202** (echo-state reservoir predictor correction): random frozen
  recurrent state correcting the *predictor output*; H207 is a *trained*
  tensor model of the *tier probability*, predictor unchanged.
- **H194** (transmitted hyperprior latent): no per-leaf latent is sent.
- **H17/H96** (nibble / pair two-bit symbol lanes): fixed small-symbol
  coding without a learned long-history state.
- **H125/H145** (Laplace-mixture weight / GGD shape predictors): predict
  a scale/shape parameter; H207 predicts the full tier distribution.
- **H199/H206** (isotonic / copula recalibration): recalibrate incumbent
  probabilities; H207 replaces only the tier substream's probability
  model and leaves detail-bit probabilities to the incumbent.
- Not a reopening of closed CTW/PPM (no context tree, fixed bond
  dimension) and not a per-sample transformer (linear scan, capped
  MACs/sample below).

### Exact protocol (future run only, post-freeze)

Preconditions: form-2 sequence completed and freeze lifted by the
coordinator/Greg; corpus-449 manifest re-verified licence-clean before
any audio is read; incumbent predictor/entropy stack frozen and recorded
by commit SHA at run time. If any precondition fails, do not run.

1. **Lane definition (per leaf, independently decodable).** Predictor
   unchanged, producing residuals `r_i` as incumbent. Lane codes, in
   order: (i) 1 selector bit (charged, see accounting); (ii) tier
   stream `t_i` arithmetic-coded under MPS conditional probabilities;
   (iii) detail stream: for `0 < t_i < 19`, sign bit plus `t_i − 1`
   offset bits; for `t_i = 0` no detail; for escape `t_i = 19`, sign
   plus full magnitude via the incumbent detail path. Detail bits use
   incumbent final probabilities evaluated with the tier-implied prefix
   known (leading 1 at plane `t_i − 1`, zeros above). MPS state resets
   at every leaf boundary (seek/independent decodability preserved);
   channels coded independently as incumbent leaves (no cross-channel
   model). If the incumbent stack cannot expose detail-bit probabilities
   conditioned on a known tier prefix without changing incumbent
   behaviour, the lane is **not implementable as preregistered: stop**,
   do not substitute a different detail model under this number.
2. **MPS parametrisation.** Nonnegative tensors `A[t]` (D×D,
   `A[t] = C[t] ⊙ C[t]`), left boundary vector `v_0`, right vector `u`.
   Precompute `M[t] = A[t]·u`. Conditional
   `p(t | history) ∝ v · M[t]`, normalised over the 20 tiers;
   state update `v ← normalize(vᵀ A[t])` (L1). Fixed-point contract:
   `v` int16 L1-normalised each step with specified rounding, `p`
   quantised to 15-bit arithmetic-coder frequencies (minimum 1,
   deterministic renormalisation); encoder and decoder bit-identical.
   D menu frozen now: **D ∈ {4, 8} only** — no post-hoc D escalation.
3. **Training/selection data (real, licence-verified only).** Tensors
   trained by tier-sequence negative log-likelihood on corpus-449
   **train-244 only**; D, quantisation width, and early stopping
   selected on **validation-87 only**; corpus **heldout-118 not read**
   (reserved for a separately preregistered confirmation if H207
   advances). Synthetic data permitted only for unit tests
   (normalisation, roundtrip), never for training, selection, or gain.
   Record performer-disjointness of the split as found; if not disjoint,
   disclose it with any result. Training recipe/flags recorded verbatim
   at run time under whatever frozen ai449 recipe then applies.
4. **Controls (validation-87, before any held-out evaluation):**
   (i) incumbent exact size; (ii) order-1 Markov tier model, same
   alphabet/detail path; (iii) order-2 Markov tier model;
   (iv) MPS D=1 (independent tiers); (v) shuffled-tier MPS sanity —
   must show no gain, else the harness is buggy and the run stops.
   Proceed to step 5 only if MPS (selected D) beats the best Markov
   control on validation-87 exact bytes; otherwise record a validation
   kill and do not touch held-out.
5. **Single held-out evaluation.** One exact-size evaluation on the
   frozen held-out-33 proxy, lane exact-admitted per leaf against the
   incumbent leaf. No re-runs with tweaked D/hyperparameters on
   held-out-33 (that would be held-out peeking); any variant is a new
   H number.
6. **Accounting.** Charged against the lane: every selector bit, tier
   and detail stream bytes, arithmetic flush/alignment per leaf.
   Frozen model size disclosed separately, capped at 64 KiB, with a
   secondary "model charged once per file" total reported alongside
   (primary gate is file bytes, as for the series). Exact admission
   bounds per-leaf regression to selector+flush; verify this bound
   per file and report worst file.
7. **Exactness checks.** Bit-exact PCM roundtrip (SHA-256) on every
   evaluated file; crafted cases: all-zero leaf, escape-tier residuals,
   maximum-magnitude residual, leaf length 1, tier sequence saturating
   one tier; decoder state-reset/seek test at leaf boundaries.

### Gates

- **Kill:** held-out-33 saving ≤ **18,082 B** → H207 killed, no
  integration, result recorded with controls.
- **Advance:** saving ≥ **45,206 B** → advance to a separately
  preregistered confirmation (corpus heldout-118 design) and
  integration proposal; advance is not itself integration or landing.
- **Between:** undecided; no integration, no held-out re-run; revisit
  only under the conditions below.
- Validation kill (step 4) counts as a kill without a held-out reading.

### MACs/sample estimate (decoder, tier model only)

Per sample: candidate scores `A·D = 20D` MACs plus state update
`D²` MACs. D=4: 80 + 16 = **96 MACs/sample**; D=8: 160 + 64 =
**224 MACs/sample** (cap 300; detail-bit incumbent cost unchanged and
excluded, stated as such). Encoder: same plus exact-size trial of both
lanes per leaf (≈2× leaf encode), consistent with extreme-effort
encoding; decode cost is the binding number and is reported per D.
Memory: tensors `20·D²` values (≤1,280 at D=8) plus state D — trivial.

### Risks

Incumbent contexts may already capture tier dependence (most likely
kill cause); detail bits conditioned on known tier may code worse than
under the incumbent bitplane order, eating tier gains; escape-tier
frequency on 24-bit material may blunt the alphabet cap; MPS training
may overfit train-244 genres/performers; fixed-point state drift if
rounding contract is implemented loosely; per-leaf flush overhead on
short leaves; model-size accounting dispute (mitigated by dual
reporting in step 6).

### Revisit conditions

If killed: revisit only if (a) the incumbent predictor changes enough
to alter tier statistics materially, (b) Greg raises the MACs/sample or
D cap, or (c) a cross-channel MPS variant is preregistered as a new
number — never by re-running H207 variants on held-out-33. If
undecided: confirmation design on corpus heldout-118 as a new
preregistration, with H207's held-out-33 number carried as-is. If
advanced: integration still requires post-freeze landing process and
does not pre-empt pin-mechanics, F7/F1, G3, H13, or RAM/host decisions.

**Status: PREREGISTERED NOT RUN. No gain claimed. Nothing landed.**
