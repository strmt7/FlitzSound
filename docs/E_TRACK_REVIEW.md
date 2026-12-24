# E-track review (brainstorm round 4, E1–E15)

> Status (wave-103 audit): historical wave-8 review. Queue
> positions, rankings and sequencing below are superseded by
> docs/PLAN.md "Ranked queue from here" (held-out e8 -> form-2
> -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1 -> E2 as item 6;
> E3/E10/E11-E13 deferred/unscheduled; no other compression
> experiment unblocked sooner). The -0.179% all-leaf-bits figure
> cited below is not a gate quantity or expected gain (PLAN.md).
> A future E2 pass cannot be folded into the current held-out
> re-measure (pin 2c671d4 pre-h48, 26/33 verified at wave-103
> audit, partial); it would need its own measurement.

Wave-8 light review, 2026-12-21. Repo read-only at `b56528d` (main);
round-4 commit `754d087`. Sources: `docs/EXTREME.md` "Brainstorm
round 4" + "E1 + E2 + E5 prototype result" + D-series deeper results
(same file, landed after round 4 in `b56528d`), `docs/PLAN.md`
"Planning synthesis update (2026-12-21)", `tools/brainstorm4_probe.py`,
and the prior-negative records cited inline (`docs/CODEC.md`,
`docs/NEURAL.md`, `docs/POOL.md`, `docs/FORMAT.md`). No builds,
encodes, or training were run for this review; every number below is
copied from those files, and every forward-looking range is labelled
as a planning judgement, not a measurement.

## 1. What E1/E2/E5 actually measured

### Scope (identical for all three; this bounds every claim)

From `docs/EXTREME.md` (E1+E2+E5 result) and
`tools/brainstorm4_probe.py`:

- **Screening only, weak baseline.** OLS-16 + optimal Rice on the
  **mid channel only** (`(L+R)//2`), versus the shipped generalized
  decorrelation + OLS/NLMS/sign-sign cascade + bitplane/Mode-3 stack.
  The docs declare the percentages upper-bound headroom, not codec
  claims. No side stream, no cascade, no entropy model, no
  segmentation search, no coefficient quantization (float OLS,
  coefficients charged a flat 12 bits each).
- **Population:** held-out performers only (frozen extra3+extra4
  split), **1 track per performer × 6 performers**
  (Andy/Czech/Komiku/Kimiko/Cullah/Jesse), **3 s crops at 2 s
  offset**, 4096-sample blocks at **stride 2**, **118 blocks**,
  baseline **4,652,533 bits**. Scored positions per block are
  4080 of 4096 (`SCORE = BLOCK - OWN` in the probe).
- **Admission:** per block, `min(baseline, variant) + 1 flag bit`;
  coefficients charged 12 bits each for every variant (equal count,
  16). Light-compute by design under a RAM-critical VM.
- The probe's `--self-test` verifies Rice exactness and planted
  sparse-lag / backward-map / trend recovery — machinery only, no
  synthetic numbers in the results (declared in both files).

### Exact numbers

| Variant | Forced | Admitted | Block wins | Gate (pre-committed) | Verdict in repo |
| --- | ---: | ---: | ---: | --- | --- |
| E1 reversed leaf (OLS-16 reading x[i+1..i+16]) | +0.057% | **−0.025%** | 42/118 | ≥0.05% admitted screening | Below gate; do not build standalone |
| E2 Fibonacci lags (1,2,3,5,…,1597) | +5.604% | −0.102% | 35/118 | ≥0.1% admitted screening | Adds nothing over hybrid once charged |
| E2 dense+dyadic hybrid (1–8, 12, 16, 24, 32, 48, 64, 128, 256) | +0.114% | **−0.160%** | 57/118 | ≥0.1% admitted screening | **Passes; queued for exact trial** |
| E2 menu of both geometries (+3 menu bits) | — | −0.158% | — | — | Fibonacci adds nothing over hybrid |
| E5 quadratic detrend (+48 bits charged) | +0.119% | **+0.003%** (flag tax) | **0/118** | ≥0.05% admitted screening | Dead as formulated |

Per-performer admitted (from `docs/EXTREME.md`):

- E1: every performer negative — Czech −0.061%, Andy −0.032%,
  Kimiko −0.025%, Cullah −0.022%, Jesse −0.012%, Komiku −0.001%.
  Broad but shallow.
- E2 hybrid: every performer negative — **Kimiko −0.481%**,
  Komiku −0.037%, Jesse −0.034%, Andy −0.031%, Cullah −0.010%,
  Czech −0.008%. Kimiko-led (solo piano, long periodic structure);
  the docs flag that transfer could be much smaller and
  slice-concentrated, and that the shipped long sign-sign stage may
  already absorb part of the long-lag value.
- E2 Fibonacci admitted wins are "almost all Kimiko −0.349%".
- E5: no per-performer wins to report; 0/118 blocks.

Commit `754d087` message and `docs/PLAN.md` queue item 3 record the
same verdicts: E2 hybrid exact trial at effort ≥6, admitted against
the final incumbent (D1 lesson), kill below 0.02% whole-file exact.
Docs + probe only; no codec/format change in that commit.

### Calibration: how screening numbers have shrunk before

The repo's own calibration case is D1 (non-causal cross-FIR),
`docs/EXTREME.md` "D1 + D2 prototype result" and "D1 exact trial
result (2026-12-21): REJECTED":

- Screening: admitted **−0.177% of side-stream bits** (323/920
  blocks), ≈ −0.08% whole-file screening bound (side ≈47% of the
  mid+side screening total).
- Leaf-level exact vs shipped stack: −0.2441% (13/33 tracks) — the
  leaf gate passed.
- Whole-file exact (final-incumbent admission, 32768-sample crops,
  13 tracks): **−130 B / 984,354 = −0.0132%**, below the 0.02% kill
  gate; lane reverted unshipped. Wins concentrated in few leaves
  and mostly did not survive frame-level search; an earlier
  pre-final-incumbent admission form actually regressed a track
  (+156 B) — the origin of the final-incumbent rule.

So the documented shrink from whole-file screening bound to
whole-file exact is roughly 6× for D1 (−0.08% → −0.0132%), and the
leaf-to-file step is where most of it died. Applying that factor
mechanically to E2 is not a measurement, but it sets the honest
prior: E2's −0.160% is mid-stream screening bits; even before
shipped-stack absorption, the whole-file screening bound is smaller
(mid is one of two streams; the probe does not report the mid share,
so no exact conversion is possible from repo files), and a
D1-like shrink would land near or below the 0.02% kill gate. E2 has
two advantages over D1 — equal coefficient count (no 8 extra
coefficients to charge) and broader wins (57/118 blocks, every
performer) — and one disadvantage: Kimiko concentration. The exact
trial is genuinely undecided; that is why it is worth running and
why the gate must be pre-committed (section 4).

Other documented shrink/absorption precedents used in the ranking:

- **Pooled archive:** charged negative at every pool size
  N=50–141, leave-one-out ≤0.009% (`docs/POOL.md`, `docs/PLAN.md`).
  Shared-structure ideas must beat an other-artist control, not
  just standalone. Directly relevant to any E-idea whose value
  needs pool/shared assets (none of E1–E15 does, except E15's
  pool link and E13's shared ratio — both must be charged).
- **Bias correction:** −0.205% admitted on capped small-leaf dumps
  became **+0.038%** on fresh long-frame residuals; stacking
  destroyed part of the local-max gain (`docs/CODEC.md` "Bias +
  local-max stack"). Residual-shaping stages measured against a
  weaker/older stack do not transfer by default. Relevant to E8.
- **Level-regime prediction (D2/D11):** dual predictor −0.015%
  mid-only, soft mixture −0.023% total, Komiku niche only; "real
  level changes are mostly gain changes (scale), which entropy
  adaptation prices" (`docs/EXTREME.md`). C2 scale-envelope
  warm-start closed at −0.0049%/−0.0061% oracle admission.
  Relevant to E9 (and E5's already-dead trend).
- **Rotation/decorrelation:** per-segment rotation negative in
  exact trial despite OptimFROG's published 0.23% average
  (`docs/CODEC.md` "Per-segment rotation preprocessing").
  Relevant to E10/E4 stereo/phase geometry claims.
- **Classifier/adapter/GRU:** classifier does not transfer,
  per-track/pool adapters ≈0 to negative, tiny GRU −0.001%
  held-out (`docs/NEURAL.md`). Mode-3 gains now come from data
  scale and width (−0.3203% exact held-out leaf-admission bits, e5 hybrid crops, 111/111, whole-file unmeasured,
  wave-6 mlp48+bundle), with richer keys +0.092 pp below gate and
  feature pruning losing half the gain. Relevant to E7/E14.
- **Sparse long sign-sign:** ~128 sparse taps captured only ~1/3
  of dense long-stage pop gain, best oracle −0.092% weighted,
  4–5× below its gate (`docs/CODEC.md`). Long-lag value in the
  shipped stack is real but geometry-sensitive and slice-bound.
  Relevant to E2/E3 transfer.
- **B5 fractal / B7 interpolation:** cross-scale fracX −0.018%
  screening, +0.001% vs stronger proxy — killed; depth-1/2 cubic
  interpolation −0.116% screening, −0.015% vs strong proxy,
  ambient niche only (`docs/EXTREME.md`). Relevant to E4/E15.
- **Sparse-PCM forensics:** exact large wins on grid/companding/
  decimation slices, but MP3/AAC/Opus/ADPCM-decoded material
  admitted **0%** (dense PCM, no grid; AAC grid +0.05%, ADPCM
  gcd +0.04% screening) (`docs/CODEC.md`). Relevant to E6/E12/E13:
  the forensic structure that exists is already partly harvested,
  and lossy-decoded material specifically resisted it.
- **D-series deeper (landed after round 4, `b56528d`):** D7 sparse
  echo taps admitted **−0.209%** screening (4 taps, 1240/1768
  wins, every performer; honest within-track transfer −0.140%),
  D4 4-phase future context −0.099%, D5 pitch-neighbour taps
  −0.134% over pitch-1. The recorded exact-trial order is
  **D7 first (subsumes E3, syntax shared with E2), D4, D5, then
  E2 hybrid**, all final-incumbent, all killed below 0.02%
  whole-file. Any E-track plan that ignores D7 would duplicate
  the strongest current lead.

## 2. Correctness issues in the prototype code

`tools/brainstorm4_probe.py` (237 lines). No issue found that
reverses the E2-pass / E5-dead verdicts; one issue materially
overstates E1, and several bound how far any of the three numbers
can be extrapolated.

### Material

1. **E1 does not charge for its tail anchors (overstates E1).**
   `block_bits` scores positions 0..4079 for every variant
   (`SCORE = 4080`). For the forward baseline the remaining 16
   samples are simply unscored (they would be coded by the next
   block/leaf in a real stream). For reversed coding, positions
   4080..4095 are the *seeds* the reversed predictor reads
   (`x[i+1..i+16]`); a real reversed leaf must transmit them
   (verbatim at effective width, or via an out-of-order decode
   dependency the idea does not specify). That cost is absent.
   Scale check from repo numbers: E1's admitted saving is
   0.025% of 4,652,533 bits ≈ 1,163 bits over 118 blocks
   ≈ 10 bits/block, while 16 anchor samples at even ~10
   bits/sample is ~160 bits/block. Unless anchors are shared
   with neighbouring leaves by a mechanism not in the probe or
   the E1 text, the true admitted E1 number is very likely
   positive, not −0.025%. The below-gate verdict stands and
   strengthens; the −0.025% figure should not be quoted as an
   achievable bound.
2. **Unquantized float OLS with flat 12-bit coefficient charge.**
   All variants fit float64 OLS in-sample on the scored positions
   and charge 12 bits/coefficient. The shipped format
   (`docs/FORMAT.md`) transmits Exp-Golomb quantized coefficients
   with a shift (8–20) and an L1 bound
   (`sum |q_i| <= min(64 * 2^shift, 2^22)`). Sparse/hybrid
   geometries have more collinear regressors (lags 128/256
   against a dense head on tonal material); if the float solution
   has large cancelling coefficients, quantization + L1 bound
   will cost more than the flat charge, disproportionately on
   exactly the Kimiko-type blocks where E2 wins. The probe does
   not report coefficient magnitudes, so this cannot be checked
   from repo files. This is the largest single transfer risk for
   E2 and must be priced in the exact trial (section 4).
3. **Frame-start history is free in the probe.** E2 hybrid reads
   lags to 256 and Fibonacci to 1597 from pre-block crop history
   at no charge. In-frame that is legitimate (history is decoded
   samples), but a leaf at a frame start would need warm-up
   verbatim samples (`need` = max lag; `docs/FORMAT.md` warm-up
   rule) — 256 vs 16 samples for hybrid. With long frames
   (131072–262144 at e6–e9 per `docs/EXTREME.md`/`PLAN.md`) this
   touches at most one leaf per frame per stream, so the effect
   is small, but the syntax must declare it (the E2 text does:
   "frame-start leaves refuse or clip, syntax must say which" —
   refusing hybrid at frame-start leaves is the cheaper rule and
   is what section 4 specifies).

### Minor / reporting

4. **Win counts ignore the admission flag.** `wins[v]` counts
   `b[v] < b["base"]` without the +1 flag bit (and without +3
   menu bits for `e2_menu`). Admitted percentages are correct;
   win counts (42/57/35/0 of 118) are slight overcounts of
   *admitted* wins. E5's 0/118 is unaffected in kind.
5. **Individual E2 geometries are charged only the 1-bit flag,**
   not menu bits — correct if exactly one geometry (hybrid) is
   added as a binary option, which is the queued trial; the
   −0.102% Fibonacci figure is not achievable simultaneously
   with hybrid at that price (menu figure −0.158% is the honest
   joint number, and it shows Fibonacci adds nothing).
6. **Docstring/population mismatch.** The probe docstring says
   "2 tracks per performer (first listed)"; `main()` iterates
   `TRACKS[::2]`, i.e. 1 track per performer, matching
   `docs/EXTREME.md`. The docstring is stale; the measured
   population is the 6-track/118-block one. (The unused second
   track per performer in `TRACKS` is a ready-made replication
   set — see section 4.)
7. **Mid construction and format assumptions.** `read_mid` uses
   `(L+R)//2` (floor; loses the LSB and is not the shipped
   decorrelation), takes channels 0/1 silently if more exist,
   and interprets 4-byte samples as int32 (a float WAV would be
   misread silently). No assertion on sample rate/bit depth, no
   per-track block counts printed, and a short crop would
   silently yield fewer blocks. For the declared corpus excerpts
   this is presumably benign, but nothing in the probe proves
   it, and per-performer base bits are printed only in probe
   output, not in `docs/EXTREME.md` — so Kimiko's exact share of
   the −0.160% cannot be recomputed from the docs alone.
8. **Normal-equations OLS.** `ols()` solves `X^T X` with ridge
   `1e-10 * trace/n` — condition number is squared versus a QR
   solve; on near-periodic piano blocks the float solution may
   be numerically extreme (see issue 2). Screening-grade, but
   another reason the exact trial must use the shipped
   quantization path, not this solver's coefficients.
9. **E5 specifics (verdict robust anyway).** Trend is float,
   fitted on all 4096 samples while 4080 are scored, extrapolated
   over history; integer trend reconstruction is unspecified.
   With 0/118 wins at a generous 48-bit charge, none of this
   rescues E5.
10. **No real-data regression values.** The self-test is
    synthetic-only; there is no pinned expected output on a
    corpus crop, so a future probe edit could silently change
    the screening numbers. Worth pinning if the probe is rerun
    for the replication set.

## 3. Ranking E1–E15

Criterion: expected **exact whole-file** gain (general held-out
material, both streams, complete bytes) discounted by
implementation risk and decode cost. Ranges are planning
judgements calibrated by section 1's precedents, not measurements;
"screening" figures are repo-measured. Cheap offline hunts
(E11–E13, E6, E7) can run in parallel regardless of rank — rank
here is about expected shipped value, not test order.

| Rank | Idea | Expected exact whole-file gain (judgement) | Risk / decode | Grounding |
| ---: | --- | --- | --- | --- |
| 1 | **E2 hybrid sparse geometry** | ~0.00–0.04%, undecided vs 0.02% gate | Medium syntax (geometry escape, warm-up, inheritance state); decode same 16 MACs/sample, wider history | Only E-idea with a screening pass: −0.160% admitted, 57/118, every performer (`EXTREME.md`). D1 shrink says it may still die; equal coefficient count and breadth say it may not. Overlaps D7 (ranked ahead of E2 in D-series order) — shared syntax, see §4. |
| 2 | **E7 predictor-disagreement context** | ~0.005–0.03% | Low-medium: offline feature test on existing dumps; if it wins, Mode-3 retrain + table change (pre-release), small feature cost at decode, model MACs unchanged if inputs replace rather than add | Mode-3 slope is data/width (−0.3203% exact held-out leaf-admission bits, e5 hybrid crops, 111/111, whole-file unmeasured); richer keys +0.092 pp below gate, component-probability disagreement already in the 64-feature set (`NEURAL.md`). Stage-output spread is a genuinely untested feature, but the surface is saturating — expect small. Gate already stated: ≥0.01 pp validation. |
| 3 | **E3 one free long tap** | ~0.01–0.04% standalone; mostly subsumed by D7 | Medium-high encoder search (lag to ~65536); decode 1 MAC/sample + long history; syntax shared with D7/E2 | D7 4-tap form measured −0.209% screening / −0.140% transfer and "subsumes E3" (`EXTREME.md` D-series). E3 alone is the weaker form of a measured lead; build only as D7's syntax, not separately. |
| 4 | **E10 shared-coefficient mid→side** | ~0.00–0.02% | Low: dump-priced exact test; decode *lower* (fewer coefficient reads); syntax = gain + optional delta taps | Side-information saving is bounded by coefficient bits/leaf, and inheritance already harvests same-stream redundancy (−0.199% same-track subset, codebook −0.179% of all-leaf bits, `EXTREME.md` C-series). Cross-stream sharing is orthogonal but rotation/cross-FIR negatives say stereo structure is already well priced. Cheap to kill or confirm on dumps. |
| 5 | **E6 modular-residue context** | ~0.00–0.02%, slice-bound | Low: prequential dump test; decode one modulo/residual | Grid structure that exists is already harvested by wasted-bits/sparse-PCM (exact slice wins, clean controls byte-identical); residue classes on *cascade residuals* are untested, but Mode-3 features likely absorb much of it. Gate ≥0.05% on held-out dumps is the right bar. |
| 6 | **E4 polyphase interleaved predictors** | ~0.00–0.02% general; hi-res slice higher | Medium: dual coefficient sets charged, interleaved decode store; same total MACs | D4 parity/4-phase *entropy* context already passed screening (−0.099%) and is queued ahead; B7 interpolation died vs strong proxy except ambient niche. Predictor-domain phase split must beat both the shipped OLS-32-capable portfolio and D4's cheaper form. Emphasis slices (24-bit/high-rate) are where to test, per its own text. |
| 7 | **E15 varispeed section copy** | ~0% general; slice-only, possibly large where it hits | High: ratio search + integer polyphase resampler in decoder, section-history semantics | B12 section copy is exact-proven on near-identical repeats (−9.159% crop, controls byte-identical) and B5's only live signal was near-1 tempo ratios (r=3/4, 4/3 wins) — varispeed is the intersection. But B5 fracX died vs strong proxy (−0.018% → +0.001%), and search/syntax cost is the highest on this list. Slice lane at best. |
| 8 | **E13 SRC kernel predictor** | ~0% general; binary slice value | Medium: detection + fractional-tap decode; false positives must refuse on clean controls | Sparse-PCM `decim` already wins exactly on repeat/interp/zero-stuffed upsampling; E13 covers the non-exact kernel case that lane cannot. Detection-first design is right; value depends entirely on how much such material exists in the corpus, which repo files do not establish. |
| 9 | **E8 rounding error-feedback** | ~0.00–0.015% | Low-medium: stateful decoder change, one strength parameter/leaf; cheap screening | Round-to-nearest already harvested the big rounding term (−0.239% Rice proxy, `CODEC.md`); bias-family stages then failed to replicate on fresh residuals (+0.038%). Error diffusion is distinct from a bias table, but it fishes in the same absorbed pool. Kill fast if optimum strength is 0 on held-out, per its own gate. |
| 10 | **E9 AGC-normalized prediction** | ~0.00–0.01% | Medium: exact integer division spec, level tracker in decoder | D2/D11/C2 all say level structure is scale, already priced by entropy adaptation; D2's Komiku niche (−0.066% mid-only screening) is the ceiling shape. Removing the charged second coefficient set helps, but the mechanism it targets measured near-zero three times. |
| 11 | **E11 dither-seed recovery** | Expected ~0; unbounded on a verified hit | Test is offline-cheap; implementation only on a hit (PRNG/sample on hit tracks) | No repo evidence any corpus track carries a recoverable PRNG dither; pooled/forensic precedents say report the zero honestly. Ranked above E12/E1 only because the test is cheap and the downside is bounded at the search cost. |
| 12 | **E12 lossy-codec frame-grid lane** | ~0% expected | Medium: grid detection, false-positive control, context-reset syntax | Directly contradicted by sparse-PCM exact results: MP3/AAC/Opus/ADPCM-decoded slices admitted 0%, grid lanes +0.05%/+0.04% (`CODEC.md`). The grid structure, if present, did not price. Needs new evidence before syntax work. |
| 13 | **E1 reversed leaf** | ≤0% as costed in §2.1; −0.025% screening is an overstatement | High: leaf latency, scatter store, anchor syntax, entropy/cascade direction all unspecified | Below its 0.05% screening gate even before anchor charging; D1 (the cheaper future-geometry cousin) died at −0.0132% exact. Revisit only bundled with E2 geometry (reversed sparse) or DP-interval direction, as the repo already states. |
| 14 | **E14 pair-LUT waveform predictor** | ~0.00–0.01% | Medium-high: ≤256 KiB shipped table, training/provenance, cache cost at decode | Standalone tiny-MLP prediction lost cross-artist; correction-surface gains saturate ~0.13–0.15% even with rich features (`NEURAL.md`). A zero-MAC table is a different cost shape, but it must beat the cascade it augments, and nonlinear-pair structure is exactly what NLMS/sign-sign adaptation already tracks. |
| 15 | **E5 polynomial detrend** | 0% (measured dead) | — | 0/118 blocks, admitted +0.003% at generous charging. LPC already prices trend. Closed unless a DC/infrasonic-pathology slice is identified (none in this population). |

Notes on the ranking vs the repo's own queue: `docs/PLAN.md`
ranks E2 (item 3) ahead of E7/E6 features (item 4), E3/E10
(item 5), and forensic hunts (item 6) — consistent with ranks
1–5 and 8/11 here. The D-series addendum in `docs/EXTREME.md`
then inserts D7/D4/D5 ahead of E2; that supersedes the PLAN
order for implementation sequencing and is reflected in E3's
rank-3 "build as D7" note. Nothing in E1–E15 displaces the
PLAN queue head: cumulative held-out re-measure (item 1) and
inheritance codebook form (item 2, −0.179% of all-leaf bits
screening) remain larger/prerequisite work.

## 4. Single next E-track prototype step (queue-last per PLAN item 6, wave-39 label fix; implementable detail)

**Step: E2 hybrid geometry exact trial, final-incumbent admission,
whole-file bytes, pre-committed kill gate — built so its syntax
and instrument are shared with the D7 sparse-tap trial that the
D-series order puts first.** If D7 implementation starts first,
this step becomes its second arm at marginal cost; do not build
E2 syntax separately from D7's.

### Form (exactly one geometry, no menu)

- Geometry: lags `[1,2,3,4,5,6,7,8,12,16,24,32,48,64,128,256]`,
  16 coefficients — the screened hybrid, unchanged. Fibonacci is
  not trialled (menu measurement showed it adds nothing).
- Syntax pricing (trial must charge what shipping would charge):
  kind-3 LPC leaf with `u6` order code **33** = hybrid-16 escape
  (orders 33–63 are currently refused, `docs/FORMAT.md`, so old
  decoders fail closed), followed by the usual `u5` shift and 16
  signed Exp-Golomb coefficients under the existing L1 bound.
  No per-leaf flag tax on incumbent leaves. Warm-up `need = 256`;
  encoder refuses the candidate on leaves whose segment offset
  in frame is < 256 (frame-start leaves keep incumbent forms —
  cheaper than 240 extra verbatim samples, declared rule).
- Inheritance interaction: coefficient-inheritance state becomes
  (geometry, shift, coefficients); a form-0 inheriting leaf after
  a hybrid leaf inherits the hybrid geometry. If that state
  change is judged too invasive for the trial, the fallback —
  encoder must not emit inheritance immediately after a hybrid
  leaf, with the loss priced by the whole-file A/B — must be
  declared in the result, since it biases the trial against E2.
- DP mode-6 intervals: candidate disabled inside DP intervals
  for the trial (same precedent as inheritance), declared;
  revisit only if DP admission becomes common.
- Candidate construction per eligible leaf: eligible = kind-3
  (or pitch/template leaf's LPC stage? **No** — kind-3 only for
  the trial, to isolate the geometry effect) final-incumbent
  leaf, len ≥ 4096, segment offset ≥ 256, effort ≥ 6. Refit OLS
  on the hybrid lags over the leaf's scored positions using the
  shipped OLS/quantization path (shift search, Exp-Golomb
  coefficient pricing, L1 bound enforced — this directly tests
  correctness issue §2.2), then offer the candidate the same
  finals the incumbent got (cascade stages, fine-mu, coefficient
  descent, entropy-mode/Mode-3/bundled finals) and admit
  **strictly against the final incumbent leaf payload**, all
  syntax charged. This is the D1 lesson applied literally:
  never admit against a pre-final incumbent.
- Control arm (mandatory, same run): contiguous lags 1..16
  refit through the identical candidate pipeline, priced with
  order code 16 syntax. This isolates geometry from
  refit/order-change effects (incumbent leaves may have chosen
  order ≠ 16). Report hybrid-vs-incumbent (the gate number) and
  hybrid-vs-control (the mechanism number) separately.
- Reconstruction must be integer-exact through the shipped
  prediction equation with lag-indexed history; round-trip
  verify every trial encode (verify-by-readback) and assert
  flag-off encodes are byte-identical to current main.

### Population and measurement

- Primary gate population: frozen held-out 33, effort 6,
  32768-sample single-frame crops at a fixed declared offset
  (the D1 frame-level protocol, `docs/EXTREME.md`: 13 tracks /
  984,354 bytes there; here all 33 for breadth, since E2's
  screening claim is breadth). Complete-file bytes, both
  streams, A/B on the same binary (candidate on/off).
- Secondary diagnostics (not gate substitutes): per-track and
  per-performer deltas, admitted-leaf count/share, coefficient
  magnitude/L1-bound hit rate on winning leaves, Kimiko share
  of total saving, leaf-level admitted delta (to measure the
  leaf→file shrink against D1's).
- Replication guard: the probe's unused second track per
  performer (`TRACKS[1::2]`) is *not* needed for the exact
  trial (held-out 33 supersedes it); do not spend compute
  re-screening.
- Checkpoint per track (durable JSONL), 1 worker, staggered
  behind the live heavy runners; partial results reported as
  partial, no gate verdict until the population completes.

### Kill gate (committed in advance)

- **Kill** if aggregate whole-file admitted delta over the
  held-out-33 crops is **> −0.02%** (i.e. saving smaller than
  0.02% of incumbent bytes) — the standing D1/PLAN gate for
  additive lanes. Lane, syntax, and tests reverted unshipped,
  as D1 was; result recorded in `docs/EXTREME.md` either way.
- **Slice reclassification** if the aggregate passes but one
  performer contributes >70% of the saving: ship only as an
  effort ≥8 slice lane with the concentration declared, not as
  a general gain (Kimiko-led screening makes this a live
  possibility).
- **Pass** (aggregate ≤ −0.02%, breadth ok) earns: full
  held-out-33 20 s excerpt measurement at e8 folded into the
  cumulative re-measure (PLAN item 1), conformance vectors,
  Python-decoder update, crafted-frame fuzz for order code 33,
  and only then integration. No ratio claim from crops alone.

### Compute estimate

Budget cap, not a prediction (VM contention makes wall-time
unquotable; repo precedent: e8 frame pairs are hundreds of
CPU-seconds, section slice ≈100 core-hours at contended share,
`docs/CODEC.md`). The trial adds one OLS refit + finals pass
per eligible kind-3 leaf to an e6 encode — planning estimate
1.2–2× the incumbent e6 crop encode cost per arm, three arms
(off / hybrid / control) over 33 × 32768-sample crops
(≈1.08M samples/channel total). Cap the run at **4 core-hours**
checkpointed; if the cap is hit incomplete, report the partial
population with no gate verdict rather than shrinking the
population silently. Implementation is encoder-side plus a
decoder branch for order 33; no training, no corpus work.

### What this step deliberately does not do

No Fibonacci/menu, no reversed-sparse bundle (E1), no
per-leaf lag-subset search (E2 deeper variant / D7 territory),
no NLMS-stage geometry, no format version bump beyond the
refused-order escape, and no claim beyond the crop population
until the e8 held-out re-measure. Each is a named follow-up
only if the gate passes.

## 5. Summary

E2 hybrid is the only round-4 idea with a measured screening
pass (−0.160% admitted, broad, Kimiko-led) and remains worth
exactly one disciplined exact trial — sequenced behind/with
D7 per the D-series order, admitted against the final
incumbent, killed below 0.02% whole-file. E1's −0.025%
screening figure overstates even its below-gate result because
tail anchors are uncharged; E5 is dead (0/118). E7/E10/E6 are
cheap dump-priced tests with small expected value; E3 should
only exist as D7's syntax; E12 is contradicted by sparse-PCM
exact results; the rest are slice/binary/dead. The largest
risks to E2 transfer are coefficient quantization under the
L1 bound (unmeasured in the probe), shipped-stack absorption
(long sign-sign/cascade), and Kimiko concentration — all three
are priced or reported by the trial specified in section 4.
