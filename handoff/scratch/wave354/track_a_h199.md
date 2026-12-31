# Wave354 track (a) — H199 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, head
`feda993dc2e9fc0e1ce8a2272715bea4aaf4f616`, freeze F2: nothing lands,
no commits/pushes/branches/PRs/tags from this lane. Light compute
only (title extraction and keyword grep; no encode, no training, no
compile). Real data only in any future run. **No compression gain is
claimed or measured. H199 is PREREGISTERED NOT RUN.**

Standing proxy (context, not re-measured): frozen held-out 33/33
total **90,411,667 B**. H-series thresholds on that proxy:
**kill <= 18,082 B**, **advance >= 45,206 B** (0.02% / 0.05% of
90,411,667 B, as established for the series).

## H199 — Online decoder-derivable isotonic (pool-adjacent-violators) recalibration of the final bit probability, exact-admitted per leaf

### Distinctness check (done before writing, with counts)

Sources checked, exactly:

1. `~/workspace/flitzsound-work/wave353/SUMMARY.md` (wave353
   preregistered H198) and `wave353/track2_H198.md` read in full for
   format/location conventions (per-wave scratch `track*_H<n>.md`,
   kill/advance on 90,411,667 B, body-audit caveat).
2. Title registry `wave328/track-b/registry_h1_h138.tsv` (H1–H138)
   plus `## H<n>` headings extracted by grep from
   `wave32*/ wave33*/ wave34*/ wave35*/` `*.md` files, deduplicated
   by H-number: **198 unique titles, H1–H198, none missing**
   (H139–H191 from headings, H192–H198 from `wave3*/track*.md`
   headings). H199 is the next free number.
3. Candidate key terms grepped (case-insensitive) against those 198
   titles: `isotonic` **0 hits**, `pool-adjacent` **0**, `PAV` **0**,
   `monotone` 1 (H7 monotone warp predictor — a predictor warp, not
   probability recalibration), `recalibration` 3 (H51, H99, H194),
   `affine` 3 (H99, H100, H101), `temperature` 1 (H51),
   `shrinkage` 2 (H84, H101), `logit` 20.
4. `isotonic|pool-adjacent` also grepped over bodies of
   `wave3*/**/*.md` (bounded, `*.md` only): exactly **1 file**,
   `wave305/track2/REPORT.md` (H99), where the word appears only in
   a distinctness note recording that "platt"/"isotonic" had no
   prior hits at H51 time — i.e. mentioned as absent, not
   implemented or preregistered there.

Closest priors and why H199 differs at title/keyword level: H51
(per-leaf transmitted temperature/logit-slope menu — one parametric
slope, transmitted, uniform over the leaf; H199 transmits no
parameter and learns a nonparametric monotone map online), H99
(online per-bucket *affine* logit recalibration — two parameters per
bucket, can only express a straight line in logit space; H199's map
is piecewise-constant monotone in probability space and can express
saturation/S-shaped miscalibration no affine map can), H100/H101
(learning-rate / shrinkage variants of the incumbent affine stage),
H194 (transmitted latent expanded into a recalibration field —
transmitted side information; H199 is decoder-derivable from
already-decoded bits), H7 (monotone warp of the predictor, residual
domain, not the final bit probability).

**Body-audit caveat: this keyword check is not a full body audit.**
What was checked is exactly items 1–4 above: 198 titles, the H198
body in full, the H99 body's isotonic mention in context, and
keyword presence in `wave3*` markdown bodies. The bodies of
H1–H197 were **not** read in full, non-markdown scratch was not
searched, and the incumbent encoder at `feda993` was not audited
for an existing nonparametric recalibration stage under other
vocabulary. A body-level audit of the closest priors (H51, H99,
H100, H101, H194) and of the incumbent final-probability path is
required before any run; if any of them already applies an online
monotone/isotonic recalibration of the final bit probability, H199
is void as a duplicate, not reinterpreted.

### Hypothesis / mechanism

The incumbent bitplane stack ends in a final bit probability `p`
(after mixer, correction/local-max, and the integrated affine logit
stage, per prior-wave records). H51/H99/H100/H101 all attack
miscalibration of `p` with parametric (slope / affine) maps. The
hypothesis is that residual miscalibration, if any remains, is
*non-affine*: e.g. overconfidence only near `p` close to 0 or 1
(saturation), or a plateau in the mid-range — shapes a monotone
step function can correct and no slope/intercept pair can.

Mechanism (frozen design; any change needs a run amendment before
scoring):

- Placement: after every incumbent stage, immediately before the
  arithmetic coder consumes the final bit probability. Predictor,
  contexts, scan order, residual values, and all incumbent state
  evolution are untouched; only the probability handed to the coder
  for each bit may change.
- State: per leaf, reset at leaf start (cold start = identity).
  16 frozen equal-width bins over the logit of `p`, bin edges fixed
  in the run amendment in exact fixed-point arithmetic. For each
  bin, integer counts `(n, k)` of bits already coded in this leaf
  whose `p` fell in the bin and of those equal to 1 — all
  decoder-known at decode time, updated causally after each bit.
- Recalibration map: isotonic regression (pool-adjacent-violators
  algorithm, PAV) over the 16 bins' empirical frequencies `k/n`,
  with a frozen pseudocount prior pulling each bin toward its bin
  centre probability (prior strength frozen in the amendment,
  selected on validation only from {8, 32, 128}); bins with no data
  contribute only their prior. The recalibrated probability `p'`
  for a bit is the PAV block value of its bin, clamped to the
  arithmetic coder's representable probability range exactly as the
  incumbent clamps `p`.
- Determinism: all binning, counting, PAV pooling (rational
  comparisons by integer cross-multiplication), and clamping in
  integer/fixed-point arithmetic specified in the amendment, so
  encoder and decoder derive bit-identical `p'` on every platform.
  No floating point on the decode path.
- Admission: exact-size admission per leaf. The encoder codes the
  leaf both ways (incumbent `p`, H199 `p'`) and emits the smaller;
  a **1-bit selector per leaf is charged** in the exact total
  whether or not H199 wins that leaf (new syntax bit, charged, not
  hidden). Per leaf, H199 therefore loses at most the selector bit
  plus any header/alignment delta, all charged below.
- Nothing is transmitted besides that selector bit: no parameters,
  tables, seeds, or trained assets; no training occurs at all, so
  there is no training-data leakage channel and no shipped asset to
  charge.

### Why it could plausibly clear advance — or why it is exploratory

Advance is 45,206 B = 361,648 bits over 90,411,667 B, i.e. an
average saving of only ~0.0005 bits per coded bit if spread over
the whole stream. A systematic non-affine calibration error of that
order is not implausible in principle, and exact per-leaf admission
floors the downside at the charged selector bits. Against that:
H51/H99-style parametric recalibration and the integrated affine
stage already capture first-order miscalibration, online counts
within one leaf are noisy (16 bins share one leaf's bits), and the
pseudocount prior deliberately shrinks the map toward identity, so
the realistic expectation is a small effect. This lane is therefore
**exploratory with a high prior probability of kill**:
P(kill, gain <= 18,082 B) ≈ 80%, P(undecided) ≈ 13%,
P(advance, gain >= 45,206 B) ≈ 7%, subjective, before the body
audit and any validation measurement. No gain is claimed.

### Exact measurement protocol (future run, post-freeze only)

- Data: real, licence-verified audio only. Development and all
  parameter selection on validation-87 (from the frozen corpus-449
  splits train 244 / validation 87 / held-out 118); exactly **one**
  scoring shot on the frozen held-out 33 (proxy total 90,411,667 B)
  at settings frozen in writing beforehand. No synthetic audio for
  any gain number (synthetic inputs only for decoder round-trip
  unit tests, never scored). Held-out audio is not read during
  design or tuning.
- Order of operations, frozen: (1) body-level distinctness audit
  (caveat above) and incumbent final-probability-path audit;
  (2) identity control on validation-87 (below); (3) select bin
  count from {8, 16, 32} and prior strength from {8, 32, 128} on
  validation-87 only, defaulting to 16 bins / prior 32 if ambiguous;
  freeze in writing; (4) one held-out-33 scoring run. No re-runs
  with tweaked settings against held-out; any revival is a successor
  lane (H200+), never a rerun.
- Exact charged accounting, all side information charged:

  ```
  total(file) = container_bytes
              + sum over leaves [ leaf_header_bytes
                                + 1 selector bit (charged always)
                                + entropy-coded payload bytes
                                + flush / byte-alignment padding
                                + per-leaf CRC / integrity bytes ]
  gain(file)  = total_incumbent(file) - total_H199(file)
  gain        = sum over the 33 held-out files of gain(file)
  ```

  All quantities are exact emitted bytes from the pinned encoder,
  not entropy estimates or `-log2 p` sums. If implementation needs
  any further syntax bit, H199 as worded is void until amended and
  re-registered with that bit charged.
- Bit-exact decode requirement: every emitted file must decode to
  PCM bit-identical to the source (SHA-256 of canonical PCM, as in
  the incumbent verify-by-readback), checked on **every** file
  scored, not sampled. A single mismatch invalidates the run.
- Reporting: per-file gain table for all 33 files (including leaves
  where admission fell back), total gain in bytes and percent,
  selector-bit overhead total, encode/decode time multiplier vs
  incumbent, and the validation numbers that selected the settings.
  Negative and zero results reported as measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B.**
- **Advance: gain >= 45,206 B.**
- Between: undecided; revisit only via a successor lane with a new
  preregistration, not by re-running H199 on held-out.

### Falsification / kill conditions and controls

- **Duplicate kill:** body audit finds online monotone/isotonic
  final-probability recalibration already in a prior lane or the
  incumbent — H199 void on paper, no scoring.
- **Calibration precondition (validation only):** if the binned
  calibration curve of incumbent `p` on validation-87 is already
  affine within noise (pre-registered check in the amendment:
  isotonic fit's validation log-loss improvement over the best
  affine fit below the selector-bit cost rate), H199 is killed on
  paper without touching held-out.
- **Identity control (must pass first):** H199 with the map forced
  to identity must reproduce the incumbent exactly per file on
  validation-87 apart from the charged selector bits; otherwise the
  harness is wrong and no H199 number may be produced.
- **Placebo ablation:** PAV map fitted on bin counts with outcomes
  deterministically permuted (validation only) must not gain; a
  placebo gain proves an accounting or leakage bug.
- **Ablations (validation only):** bin count {8, 16, 32}, prior
  strength {8, 32, 128}, and per-plane-bucket state vs single pooled
  state (pooled is the preregistered default; per-bucket is
  ablation only, to bound the H99-overlap question empirically).

### Cost / RAM notes

Runtime state is 16 bins × 2 integer counters per leaf plus a PAV
pass over ≤32 blocks; recomputing PAV per bit is O(bins) with tiny
constants, or incrementally on bin-count change — either is
negligible RAM (well under 1 KiB of state) and modest CPU. The real
cost is encoder-side exact admission: coding each leaf twice
(incumbent and H199) roughly doubles leaf encode work in the
affected path; this multiplier must be measured and reported, not
charged to the bitstream. No training, no corpus dumps, no large
tables. A future run is nevertheless a heavy encode over
validation-87 + held-out-33 and must wait for form-2 completion and
RAM/host gates; it is **not** authorised by this preregistration.

### What is needed post-freeze to run it

1. Freeze F2 lifted for this lane / separate authorisation for a
   heavy run, after form-2 and RAM gates clear.
2. Body-level distinctness audit (H51/H99/H100/H101/H194 bodies +
   incumbent final-probability path at the then-pinned head) and a
   run amendment pinning the exact incumbent binary/configuration,
   bin edges, fixed-point formats, pseudocount rule, and selector
   syntax placement — before any scoring. The incumbent for the run
   must be re-pinned in that amendment; this preregistration does
   not silently substitute a different basis for 90,411,667 B.
3. Implementation in scratch, identity control + placebo passing on
   validation-87, settings frozen, then the single held-out-33 shot
   under the protocol above.

## Status

**PREREGISTERED NOT RUN.** No gain claimed, no gain measured, no
held-out audio read, nothing landed (freeze F2). Distinctness is
title/keyword-level with the body-audit caveat stated above.
