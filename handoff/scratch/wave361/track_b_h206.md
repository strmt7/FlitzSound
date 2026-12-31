# Wave361 track B — H206 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, HEAD `feda993`, freeze F2:
nothing lands, no commits/pushes/branches/PRs/tags/releases from this lane,
scratch only under `~/workspace/flitzsound-work/wave361/`. RAM-light
text-only work (title extraction and keyword grep; no encode, no training,
no dumps, no compile). Real licence-verified data only in any future run.
**No compression gain is claimed or measured. H206 is PREREGISTERED NOT RUN.**

Standing proxy (context, carried, not re-measured): frozen held-out 33/33
total **90,411,667 B**. H-series thresholds on that proxy:
**kill <= 18,082 B**, **advance >= 45,206 B** (0.02% / 0.05% of
90,411,667 B, as established for the series).

## Numbering / recent titles checked

Checked `wave353/`–`wave360/` track files. Latest H per wave:
H198 (wave353), H199 (wave354), H200 (wave355), H201 (wave356),
H202 (wave357), H203 (wave358), H204 (wave359), H205 (wave360).
Title extraction as in waves 355–360 (registry
`wave328/track-b/registry_h1_h138.tsv` H1–H138 plus `## H<n>` headings
grepped from `wave3*/*.md` and `wave3*/*/*.md`, wave361 excluded):
**205 unique titles, H1–H205, none missing, none >= H206**.
`H206` occurs in wave353–360 only as generic successor wording
("successor lane (H206+)", wave360 H205 preregistration), never as a
preregistered lane. **H206 is the next free number.**

Recent titles checked in full (headings) before choosing this mechanism:

- H198 — Encoder-search: finite-horizon beam joint exact-size optimisation
  over the incumbent leaf-configuration sequence, no new syntax
- H199 — Online decoder-derivable isotonic (pool-adjacent-violators)
  recalibration of the final bit probability, exact-admitted per leaf
- H200 — Online decoder-derivable kernel-LMS (KLMS) predictor correction
  with novelty-admitted dictionary, exact-admitted per leaf
- H201 — Frozen gradient-boosted regression-tree predictor correction from
  decoder-derivable lagged-difference features, exact-admitted per leaf
- H202 — Online decoder-derivable echo-state reservoir predictor correction
  with frozen random recurrent state and NLMS-trained linear readout
- H203 — Frozen symbolic-regression expression-tree predictor correction
  evolved offline on train-244, exact-admitted per leaf
- H204 — Frozen integer normalizing-flow (additive affine-coupling)
  residual-block transform trained offline on train-244, exact-admitted
- H205 — Decoder-derivable Kalman-filter coefficient tracking of the
  transmitted leaf predictor, exact-admitted per leaf

## H206 — Online decoder-derivable empirical-copula conditional-CDF recalibration of the residual from the previous residual's probability-integral-transform rank, exact-admitted per leaf

### Distinctness check (title/keyword level, with counts)

Candidate key terms grepped (case-insensitive) against the 205 titles:
`copula` **0 hits**, `probability integral` **0**, `PIT` **0**,
`rank` 1 (H59), `conditional` 1 (H36), `recalibration` 3 (H51, H99,
H194 — per prior waves' counts, plus H199 by title). Body grep
`\bcopula\b|karhunen|eigenbasis` over `wave3[0-9][0-9]` markdown:
exactly **1 hit**, `wave355/track_a_h200.md:49`, the word "copula" inside
H200's own keyword-search list — mentioned as absent, not a mechanism,
design, or result. The same grep over repo `docs/`/`src/` at `feda993`:
0 hits. (Alternatives rejected during selection: Burrows–Wheeler is H35;
CTW is a closed direction (B10) and PPM would reopen it; 8-point KLT
codebook is too close to H155's pair-rotation principal components;
particle filter is too close to H205 Kalman tracking.)

Closest priors and why H206 differs at title/keyword level:

- **H199** (isotonic recalibration of the final bit probability): a
  marginal, monotone map of one scalar probability, conditioned on
  nothing. H206 conditions on the previous residual's rank and reweights
  the whole residual CDF by a joint-dependence density ratio; it is not
  a function of the incumbent bit probability alone.
- **H51/H99/H100/H101** (temperature / affine logit recalibration,
  adaptive learning rate, posterior-variance shrinkage): parametric
  corrections in logit space. H206 is nonparametric in rank space and
  separates dependence from marginals by construction (PIT ranks are
  uniform under a calibrated incumbent regardless of residual scale).
- **H74** (trailing lag-1 serial-correlation context): one scalar linear
  correlation bucketed as context. H206's 16x16 rank-dependence surface
  can express nonlinear, asymmetric, and tail dependence (e.g. large
  residuals following large residuals of either sign, sign persistence
  only in the tails) that no scalar correlation determines.
- **H36** (GARCH conditional-variance context): volatility clustering
  only. H206 also prices sign/rank dependence at fixed volatility.
- **H44/H46/H67/H69** (previous-bit / previous-residual 2-adic /
  diagonal-bit contexts): discrete buckets fed into the incumbent
  context machinery. H206 adds no context bucket; it multiplies the
  incumbent's implied residual distribution by a copula density ratio.
- **H59** (sorted-residual gap + permutation-rank entropy lane): rank
  within the leaf's sorted order, a non-causal permutation. H206's rank
  is causal, per-sample, against the incumbent's own conditional CDF.
- **H198–H205** (beam search; isotonic recalibration; kernel-LMS /
  boosted-tree / reservoir / symbolic predictor corrections; normalizing
  flow; Kalman coefficient tracking): H206 changes no prediction, no
  residual, no coefficient, and no transform — only the conditional
  probability law under which the unchanged residual is entropy-coded,
  conditioned on the previous residual's PIT rank.
- Closed directions not reopened: no context tree / suffix contexts
  (CTW/PPM), no channel mixing or stereo rotation (single-channel
  temporal dependence only), no pooling, no component decomposition,
  no trained model.

**Body-audit caveat: this is a title/keyword check, not a full body
audit.** The bodies of H1–H205 were not read in full for this lane
(H198–H205 headings and H205's protocol sections were read; closest
priors above are title-level), non-markdown scratch was not searched,
and the incumbent at `feda993` was checked only by the docs/src keyword
grep above. A body-level audit of the closest priors (H36, H44, H46,
H59, H67, H69, H74, H99, H199) and of the incumbent entropy stack is
required before any run; if any of them already reweights the residual
distribution by a rank-dependence (copula) density ratio conditioned on
a previous residual's PIT rank, H206 is void as a duplicate, not
reinterpreted.

### Hypothesis / mechanism

If the incumbent's conditional residual distribution `F_t` were
perfectly calibrated and residuals were independent given its contexts,
the PIT ranks `u_t = F_t(r_t)` would be i.i.d. uniform and there would
be nothing to gain. The H206 hypothesis is that real residuals retain
serial dependence in rank space — tail clustering, sign persistence,
asymmetric follow-through after large residuals — that the incumbent's
bitplane contexts price only coarsely, and that an online empirical
copula over `(u_{t-1}, u_t)` captures part of it at negligible side
information. This is a hypothesis to test, not a measured result.

Mechanism (frozen design; any change needs a run amendment before
scoring):

- Placement: entropy domain only, per leaf, exact-admitted against the
  incumbent arm. Predictor, residuals, leaf boundaries, and container
  are unchanged.
- PIT rank: after residual `r_t` is decoded, both sides compute the
  midpoint PIT `u_t = F_t(r_t - 1) + 0.5 * p_t(r_t)`, where `F_t` /
  `p_t` are the incumbent model's implied conditional CDF / mass for
  `r_t` given its contexts at time `t` (frozen choice: incumbent
  marginal, not the copula-reweighted law, so ranks keep a fixed
  meaning). Rank bins: `a_t = min(15, floor(16 * u_t))`.
- Copula state (decoder-derivable, resets per leaf): count matrix
  `N[a][b]`, 16x16, incremented by `(a_{t-1}, a_t)` after each decoded
  residual. Conditional density over the current rank bin given
  previous bin `a`: `c_hat[b|a] = (N[a][b] + 1) / (sum_b N[a][b] + 16)`
  (frozen pseudocount 1/cell), shrunk toward independence:
  `c[b|a] = (1 - lambda) * 1 + lambda * 16 * c_hat[b|a]` with frozen
  `lambda = n / (n + 256)`, `n` = updates so far in the leaf. The
  conditional CDF over rank `v` is `G_a(v) = integral_0^v c / integral_0^1 c`,
  piecewise linear on the 16-bin grid. First sample of a leaf has no
  `a_{t-1}` and uses `c = 1` (incumbent probabilities exactly).
- Bit probabilities: for a bitplane prefix consistent with residual
  set `S` (a numeric interval, or two symmetric intervals if sign is
  coded after magnitude), the H206 probability of each bit value is the
  `G_a`-mass of the corresponding subset's image under `F_t`, normalised
  over the prefix set: `p(bit) = G_a-mass(F_t(S_bit)) / G_a-mass(F_t(S))`,
  where the `G_a`-mass of a numeric interval `[lo, hi]` is
  `G_a(F_t(hi)) - G_a(F_t(lo - 1))`. With `c = 1` this reduces exactly
  to the incumbent probabilities (identity control below).
- Interface requirement: the pinned incumbent must expose `F_t(x)` for
  arbitrary residual values `x` (equivalently, interval masses for
  prefix-consistent sets) identically on encoder and decoder, in
  deterministic fixed-point. If it does not, or a prefix set is not a
  union of at most two numeric intervals, or `F_t` assigns zero mass to
  a prefix set containing the true residual, the leaf is forced to the
  incumbent arm and counted — H206 as worded does not substitute an
  approximate CDF. Fixed-point formats, rounding, and clamping are
  pinned in the run amendment; no floating point on the decode path.
- Admission and charged side information: exact-size admission per
  leaf. The encoder codes the leaf both ways and emits the smaller; a
  **1-bit selector per leaf is charged** in the exact total whether or
  not H206 wins that leaf. That bit is the **only** new side
  information: grid size, pseudocount, and shrinkage are frozen format
  constants; counts and ranks are decoder-derived from decoded
  residuals. Seek and independent decodability are unchanged (state
  resets per leaf).

### Why it could plausibly clear advance — or why it is exploratory

Advance is 45,206 B over 90,411,667 B (0.05%). Exact per-leaf admission
floors the downside at the charged selector bits, so H206 needs rank
dependence to pay materially on a subset of leaves — plausibly leaves
with strong tail/sign clustering (percussive, tonal-with-transient, or
reverberant material) where dependence is nonlinear and a scalar
correlation or volatility context under-prices it. Against it: the
incumbent context/mixer/MLP stack already conditions on previous
residual bits in several ways (absorption — the main risk); PIT ranks
inherit any incumbent miscalibration, so apparent dependence may be
marginal error in disguise; leaves may be too short to populate 256
cells even with shrinkage; and the CDF-query interface may not exist.
This lane is therefore **exploratory with a high prior probability of
kill**: P(kill) ≈ 87% (gain <= 18,082 B), P(undecided) ≈ 7%,
P(advance, gain >= 45,206 B) ≈ 6%, subjective, before the body audit
and any validation measurement. No gain is claimed.

### Exact preregistered run protocol (future run, post-freeze only; NOT RUN)

- Data: real, licence-verified audio only. Controls/ablations on
  **validation-87 only**; exactly **one** scoring shot on the frozen
  held-out 33 (proxy total 90,411,667 B). No training set is used (all
  constants frozen a priori, nothing fitted); train-244 is not read, so
  no fitted constant can leak. No synthetic audio for any gain number
  (synthetic inputs only for decoder round-trip unit tests, never
  scored). Held-out audio is not read during design or control checks.
  Nothing runs before the form-2 freeze lifts and the RAM gate for the
  gated queue is satisfied; this lane queues behind that work.
- Order of operations, frozen: (1) body-level distinctness audit
  (caveat above) and incumbent entropy-stack / CDF-interface audit;
  (2) identity control on validation-87; (3) placebo and ablations on
  validation-87, reported regardless of outcome; (4) one held-out-33
  scoring run. No re-runs with tweaked grid, pseudocount, shrinkage, or
  PIT definition against held-out; any revival is a successor lane
  (H207+), never a rerun.
- Exact charged accounting, all side information charged:

  ```text
  total(file) = container_bytes
              + sum over leaves [ leaf_header_bytes
                                + incumbent coefficient bytes
                                + 1 selector bit (charged always)
                                + entropy-coded payload bytes
                                + flush / byte-alignment padding
                                + per-leaf CRC / integrity bytes ]
  gain(file)  = total_incumbent(file) - total_H206(file)
  gain        = sum over the 33 held-out files of gain(file)
  ```

  All quantities are exact emitted bytes from the pinned encoder, not
  entropy estimates or `-log2 p` sums. Forced-incumbent leaves
  (interface, zero-mass, non-interval prefix) are included with their
  selector bit charged and reported as a count with reasons.
- Bit-exact decode requirement: every emitted file must decode to PCM
  bit-identical to the source (SHA-256 of canonical PCM, as in the
  incumbent verify-by-readback), checked on **every** file scored, not
  sampled. A single mismatch invalidates the run.
- Reporting: per-file gain table for all 33 files, total gain in bytes
  and percent, selector overhead total, admission win-rate per leaf,
  forced-incumbent count and reasons, copula-state occupancy (mean
  updates per leaf, mean lambda), encode/decode time multiplier vs
  incumbent (measured, not charged to the bitstream), and the
  validation control numbers. Negative and zero results reported as
  measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B.**
- **Advance: gain >= 45,206 B.**
- Between: undecided; revisit only via a successor lane with a new
  preregistration, not by re-running H206 on held-out.

### Falsification / kill conditions and controls

- **Duplicate kill:** body audit finds a copula / PIT-rank density-ratio
  reweighting already in a prior lane or the incumbent — H206 void on
  paper, no scoring.
- **Interface kill:** the pinned incumbent exposes no deterministic
  `F_t(x)` interval-mass query, or prefix sets are not unions of at
  most two numeric intervals — H206 void as worded, no scoring under a
  reinterpretation (in particular, no substituting an empirical
  residual CDF for `F_t`; that would be a different lane).
- **Identity control (must pass first):** H206 with `lambda` forced to
  0 (`c = 1` identically) must reproduce the incumbent exactly per file
  on validation-87 apart from the charged selector bits; otherwise the
  harness is wrong and no H206 number may be produced.
- **Placebo ablation:** conditioning bin `a` taken from the PIT rank
  1024 samples later in the same leaf (validation only; carries no
  information about the current residual beyond slow marginal
  statistics) must not gain on validation-87; a placebo gain proves an
  accounting or leakage bug. A second placebo, `a` replaced by a
  frozen-seed within-leaf shuffle of the true `a` sequence, is reported
  alongside.
- **Ablations (validation only, never scored on held-out):**
  extremeness-only copula (`a` collapsed to `|a - 7.5|` classes —
  volatility/tail clustering without sign-rank structure; if this
  matches full H206 on validation, the rank-dependence mechanism
  specifically is not supported even if conditioning helps), and
  sign-half-only copula (`a` collapsed to its top bit — sign
  persistence only).

### Cost / MACs-per-sample and risks

- **Decode cost:** per sample, precompute the 17 conditional-CDF grid
  edges `G_a(k/16)` (~16 fixed-point MACs plus normalisation); per
  coded bit, two piecewise-linear interpolations (~4 MACs/bit); PIT
  computation reuses incumbent bit probabilities via the CDF interface;
  count update is one increment. At ~12 coded bits/sample this is
  roughly **60–70 MACs/sample** on top of the incumbent stack — not
  negligible against the binding MACs/sample constraint, and stated as
  a real cost an advance result would have to justify (e.g. by a
  coarser grid successor lane). State: 256 counters (512 B at 16-bit)
  reset per leaf. Encode cost: leaf coded both ways for admission,
  ~2x incumbent plus the above; measured and reported, not charged.
- **Absorption risk (main):** incumbent contexts already condition on
  previous residual information; exact gain may be near zero even if
  rank dependence exists in isolation. Exact per-leaf admission is the
  guard, and the held-out shot is single.
- **Miscalibration-masquerade risk:** if `F_t` is miscalibrated, PIT
  ranks are non-uniform and the copula can absorb marginal error,
  confounding attribution; the identity/placebo controls and the
  extremeness ablation bound this, and any gain is still exact bytes —
  but a gain driven by marginal error would argue for a recalibration
  successor (H199 family), not for copula structure.
- **Sparsity risk:** short leaves leave most of the 256 cells at prior;
  shrinkage `lambda = n/(n+256)` keeps early-leaf behaviour near
  incumbent, at the price of slow onset within a leaf.
- **Numerical risk:** encoder/decoder must agree bit-exactly on `u_t`,
  bins, and `G_a` edges on every platform; integer/fixed-point only,
  formats pinned in the amendment, per-file bit-exact verification
  required.
- **Leakage risk:** none by construction if the protocol is followed —
  constants frozen a priori, state decoder-derived from past decoded
  residuals only; any constant tuned on validation/held-out voids the
  run.
