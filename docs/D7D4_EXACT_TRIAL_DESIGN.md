# D7 + D4 exact whole-file trial: implementable design note

> Status (2026-12-24, wave113, docs/WAVE113_AUDIT.md; not a
> protocol amendment): design/screening only, still pre-S0,
> nothing integrated, no exact-admission win measured, no
> number in this note is a codec claim. D7 form 1 and the D4
> `has_c5=0,has_c4=0` bundled combination remain refused by
> current decoders (forms allocated 1=D7, 2=inheritance
> codebook, 3=D5; docs/D7D4_CHECKLIST.md governs S0-S6,
> incl. S0 baseline recapture at the actual S0 HEAD). Kill
> gate unchanged: >=0.02% paired whole-file on primary
> heldout-12, no per-track regression, confirmation-20 not
> negative, else revert unshipped. Current queue
> (docs/PLAN.md item 4): held-out e8 re-measure to 33/33
> (26/33 verified at wave-113 audit, pin `2c671d4` pre-h48,
> partial, not a total, runner stopped, remaining 7 blocked (BENCHMARKS)) -> form-2
> inheritance -> AI corpus-449 -> D7+D4 (D4 stage-0 at S3
> exit) -> D5 -> F7/F1 screen -> E2, gated on
> RAM/heavy-work slot. The wave-26-30 supersession banner
> and 2026-12-21 `b56528d` status below are scoped
> historical.

Supersession banner (wave-26): where this note conflicts with
`docs/D7D4_CHECKLIST.md` / `docs/D5_DESIGN.md` §12, those win:
stage 2 = confirmation-20 (not 21; 33-12-1, the 1 = track
76), G3 plumbing
(EncodeOptions+CLI, no mutable global), form allocation
1=D7, 2=inheritance codebook, 3=D5, D7 S10 waits for D5
verdict incl. diagnostic arm. Wave-27, corrected wave-28:
canonical finals sequence at E2 S7 is E2_DESIGN §8
items 10-11 (D7->D5 sequential, E2/control from
snapshot); item 11 supersedes item 10's D7/D5
construction. S7 is plumbing + pin/state +
done-flag/DP recording, and S10 deferrals remain; S7
waits for the F7/F1 screen verdict, not the import
(landed wave 30; sequencing: item 11 -> F7 import ->
F7/F1 verdict -> S7 -> S8 -> S9 -> S10). This
note has no F7/D5/E2 slot and must not be followed for
order beyond D7+D4.

Status: design only, written 2026-12-21 against FlitzSound `main`
`b56528d` ("D-series deeper: D4/D5/D6/D7/D9 (+D3/D10/D11) held-out
prototypes, D7+D4 pass screening"). Nothing below is integrated, no
exact-admission win has been measured for either lane, and no number
below is a codec claim. Screening source: `docs/EXTREME.md`,
"D-series deeper prototype results (2026-12-21)" (added by `b56528d`),
probe `tools/brainstorm3_dseries_probe.py`. Kill-gate precedent:
`14fb553` / `docs/EXTREME.md` "D1 exact trial result (2026-12-21):
REJECTED, below kill gate".

Decision summary (details and justifications below):

- **D7** (sparse echo taps): build as a kind-3 order-0 escape, form 1
  (forms 1-3 are currently reserved/refused), dense LPC + exactly 4
  fixed-width sparse taps, effort >= 6, terminal-leaf final trial
  admitted strictly against the final incumbent after all winner-only
  finals (the D1 lesson), with mode-3/bundled/phase-4 entropy offered
  to the candidate in the same exact trial.
- **D4** (4-phase future context): build as the currently refused
  bundled-escape flag combination `has_c5=0, has_c4=0` under method 3 /
  max-plane 63, enhanced (+cross) bitplane only in v1, coding order
  0,2,1,3 (mod 4) inside each plane, live neighbour significance,
  effort >= 6, final-leaf trial only. Price it on residual dumps /
  leaf exact trials first; kill if dump-level transfer < 0.02%
  (`docs/EXTREME.md` D4 verdict), then whole-file gate as below.
- **Kill gate, stated in advance for both lanes independently:**
  integrate only if the paired whole-file aggregate on the primary
  heldout-12 crop set (Section 6) improves by **>= 0.02%** with no
  per-track regression, and the confirmation set (remaining 20 of the
  frozen held-out 33 = 33 - primary-12 - 76_komiku, wave29) is not negative in aggregate. Below that, revert
  the lane unshipped and record the negative, exactly as D1 was
  handled at -0.0132%.

## 1. What D7 and D4 are, precisely

### 1.1 Screening setup (shared)

From `docs/EXTREME.md` (b56528d section) and the probe header
(`tools/brainstorm3_dseries_probe.py:1-86`): held-out performers only
(frozen extra3+extra4 split), 2 tracks x 6 performers
(Andy/Czech/Komiku/Kimiko/Cullah/Jesse; the 12 files in `TRACKS`,
probe lines 74-86), 6 s crops at 2 s offset, 4096-sample blocks,
mid+side streams, 1,768 stream-blocks, base OLS-16 + optimal Rice
70,860,291 bits (~40,079 bits/stream-block). Every coefficient charged
12 bits, lags 10-12 bits, exact admission `min(base, variant) + 1`
flag bit per stream-block. The shipped cascade + bitplane/Mode-3 stack
is far stronger than this baseline; percentages are upper-bound
screening numbers. D1's shrink (-0.177% screening side bits to
-0.0132% whole-file exact) is the stated calibration.

### 1.2 D7 sparse echo taps

Hypothesis (`docs/EXTREME.md` "D7. Sparse room-echo tap predictor"):
discrete early reflections at fixed long lags, constant across a
track; a sparse FIR at encoder-searched lags subtracts the room where
per-segment predictors cannot reach.

Probe form (`stream_blocks`, probe lines ~405-440; `d7_track`,
lines 484-533):

- Per-block oracle: top-|correlation| lags in 64..4410 between the
  base OLS-16 residual and the lagged stream, minimum separation 16,
  lags + coefficients charged (12 + 12 bits/tap), joint OLS refit of
  dense-16 + taps, optimal Rice. 4 taps forced **-0.186%**, admitted
  **-0.209%** (1,240/1,768 stream-blocks win; every performer
  negative, Andy -0.549% to Kimiko -0.069%); 8 taps admitted -0.139%.
  Against a pitch-1 control on voiced blocks oracle-4 still admits
  -0.200% (pairwise), so it is not periodicity in disguise.
- Honest within-track transfer (`d7_track`): taps selected on the
  first half of each crop, applied to second-half blocks, lags charged
  once per track-stream, coefficients refit per block, per-stream
  admission: 8 taps to lag 4410 **-0.140%**, 16 taps to lag 882
  -0.157%, 4 taps -0.112%. (The probe labels 882/4410 "20 ms/100 ms";
  that is exact only at 44.1 kHz - see review, Section 7.)
- Gate (net positive after charging at track scale): pass by a wide
  margin. Exact-trial form named in EXTREME.md: additive sparse-tap
  leaf variant, 4 taps, lag range and frame-start history rule
  declared in syntax, effort >= 6, admitted against the final
  incumbent; per-frame shared tap set as the deeper form. Decode cost
  4 MACs/sample. It subsumes E3's single free tap.

### 1.3 D4 parity / 4-phase future context

Hypothesis (`docs/EXTREME.md` "D4. Parity two-pass residual entropy
coding"): coding residuals in an order where later positions see both
neighbours gives a future context at zero side bits.

Probe form (`d4_block`, probe lines 205-248; `bucket_bits`, 183-202):
residual magnitude-bucket context model on base OLS-16 residuals,
prequential-exact via the Polya-urn/Dirichlet-multinomial closed
form, 18 contexts throughout, contexts reset per 4096-block. The
causal bucket model is -0.053% vs the Rice base, so comparisons are
against a real coder, and D4 percentages are relative to that causal
bucket total (~70,822,735 bits implied), not to the Rice base.

- Parity (evens first, odds see both neighbours): mean context
  admitted -0.058%, max context **-0.080%** (1,622/1,768 wins), min
  -0.002%. Controls: left-only -0.012%, right-only -0.011%, causal
  lag-2 -0.016% - neither neighbour alone explains it.
- 4-phase lattice (order 0,2,1,3 mod 4; context = rounded mean of the
  already-coded neighbours' buckets: phase 0 sees lag-4, phase 2 sees
  +/-2, phases 1/3 see +/-1): admitted **-0.099%** (1,562/1,768;
  -0.032% over parity-max pairwise), every performer negative
  (Komiku shallowest -0.037%, forced +0.107% there).
- Gate >= 0.05% held-out: pass. Exact-trial form named in EXTREME.md:
  4-phase ordering inside the bitplane significance contexts (not a
  new coder), priced against the shipped incumbent on residual dumps
  first; kill if dump-level transfer < 0.02%. Decode cost: scatter
  store, four passes over the leaf.

### 1.4 The D1 precedent (why admission placement is normative here)

D1 (non-causal cross-channel FIR) passed screening (-0.177% admitted
side bits vs -0.084% equal-tap causal control) and even the leaf-level
exact gate (effort 6, frozen held-out 33, incumbent 10,319,494 bits:
wide admitted 10,294,306 = -0.2441%), but at frame level (effort 6,
32768-sample single-frame crops, whole-file bytes) the first
admission form - trial priced against the pre-final incumbent,
winner-only finals after - regressed `75_komiku` by +156 B and netted
-0.0006% over held-out 12. Root cause: the candidate was admitted
against the pre-final incumbent, then gain-trend was skipped for it
and fine-mu / coefficient-descent / mode-3 / bundled / inherit finals
priced only the winner, so a pre-final win could lose to
incumbent-plus-finals. The fix - defer the trial until after all
finals, admit strictly against the final incumbent, then offer
mode-3 + bundled finals to a winning candidate - removed the
regression by construction and measured **-130 B / 984,354 =
-0.0132%** over 13 tracks, **-85 B / 926,914 = -0.0092%** over
held-out 12, no regressions. Below the 0.02% whole-file kill gate, so
lane, syntax and tests were reverted unshipped (`14fb553`).

Standing lesson, quoted from EXTREME.md: "any future additive trial
must be admitted against the final incumbent (after winner-only
finals), never the pre-final one, or exact admission does not imply
file-level monotonicity." Both designs below obey it structurally.

## 2. Shipped structure the lanes must plug into

All references `core/src/codec.cpp` at b56528d unless noted.

- Leaf syntax: `u1` split flag, `u3` predictor kind 0-7 (all
  assigned: constant, verbatim, fixed, LPC, pitch+LPC, cross-FIR+LPC,
  synth, bar/section template; `PredictorSpec`, ~line 2491;
  `write_leaf`, ~4159; `decode_segment`, ~8692; `docs/FORMAT.md`
  "Frame payload bitstream"). Reserved/refused syntax available for
  fail-closed extension: kind-3 order-0 escape forms 1-3 (form 0 =
  coefficient inheritance, wave-6 C12), bundled C4/C5 escape flag
  combination `has_c5=0, has_c4=0`, synth block code 3, NLMS order
  code 7, sparse lane 7. Format is 0.1 pre-release; the established
  pattern is to assign meaning only to previously refused codes so
  older decoders refuse instead of misdecoding (FORMAT.md passim;
  `tests/conformance/README.md`).
- Warm-up: `warmup_count` (~2821): need = order (kinds 2/3/5/6) or
  lag+order (kinds 4/7), frame-relative except section-history kind 7.
  Kind-5 cross reference samples before the frame start are zero on
  both sides (`cross_predict`, ~2896) - the precedent for a
  zero-history rule.
- Entropy: `write_residuals` (~2068) exact-trials Rice, partitioned
  Rice, method-1 arithmetic, method-3 bitplane modes 0/1/2, mode-3
  bundle/mlp48 union (submode 0 at entropy effort >= 5, submode 1 at
  >= 8), and bundled C4/C5 (`trial_bundled`, ~1865) when
  `try_bundled` is set; admission is by complete charged encoding,
  strictly smaller. Bitplane contexts already read future information
  at higher planes: `next_sig` (next sample's higher-plane
  significance) and a +/-8 local-max window over higher-bit widths
  (`encode_residuals_bitplane` ~678, `WindowMax` ~480; mode-3 loop
  ~1198 precomputes `lm8/lm2/lm32`, significance density +/-8/32, and
  mlp features including next higher value). This is the main D4
  transfer risk (Section 7).
- Finals order in `encode_segment_search` (~7183): portfolio exact
  trials (mode-3/bundled withheld), kind-6 extras, DDS passes,
  template trials (effort >= 8), split exploration (children recurse;
  parent gets `run_mode3_final` before the split comparison; effort-9
  close-split path runs the full finals), then terminal path:
  DDS, fine-mu, coefficient descent, `run_gain_trend` (B14, effort
  >= 6), `run_mode3_final`, `run_bundled` (C4/C5, effort >= 5),
  `run_inherit` (effort >= 5), return. `try_exact` (~7337) replaces
  the incumbent only on strictly smaller complete leaf bits.
- Frame level: `encode_frame_plain` (~9126) exact-trials up to 2
  decorrelation modes at effort 6 (3 at >= 8), plus a swapped-order
  (mode 7) trial at effort >= 5, DP-segmented (mode 6) trial at
  effort >= 8 with reduced `dp_params` (template/DDS/synth/pitch/
  gain-trend/inherit off), and sparse-PCM (mode 5) wrapped candidates
  in `encode_frame` (~10157). Any per-leaf final trial is therefore
  paid in every frame-mode trial encode, not only the winner; cost
  accounting in Section 6 includes this.
- Section-measure instrument: `SegmentMeasureCache` (~5227) reuses
  node results across the with/without-section encodes; a lane omitted
  from one A/B variant breaks the measured delta (the 2026-12-20
  section_measure CI failure, fixed `fc91bfd`). New lanes must run
  identically in both variants, like `run_bundled`/`run_inherit` do.

## 3. D7 design: sparse echo leaf (kind-3 order-0 form 1)

### 3.1 Syntax (normative proposal)

A leaf with kind 3, `u6` order = 0, `u2` form = 1 is an echo leaf.
Forms 2-3 remain reserved/refused; decoders predating this refuse
form 1 (they refuse every non-zero form today, `decode_segment`
~8788), failing closed. After the form:

- `u6` dense order `o` (1..32; 0 and 33-63 refused), `u5` shift
  (8..20, as kind 3), `o` signed Exp-Golomb dense coefficients under
  the usual L1 bound `sum |q_i| <= min(64 * 2^shift, 2^22)`,
  individual coefficients outside +/-2^22 refused before narrowing.
- Exactly 4 echo taps, each: `u13` lag code (lag = 64 + code, so
  64..8255; every code is legal, no refusal path) and a signed 12-bit
  two's-complement gain `g` in Q10 (-2048..2047). Encoder emits taps
  sorted by ascending lag with minimum separation 16 and searched
  lags <= 4410 in v1 (screening fidelity); the decoder accepts any
  order, duplicates included (gains simply add), and any lag in
  range - the headroom to 8255 lets a later deeper variant widen the
  search without a format change.
- Then exactly as kinds 2-7 today: `u1` NLMS flag and cascade fields
  if set, warm-up samples (need = dense order `o`, frame-relative;
  the echo taps do **not** extend warm-up, see history rule), and the
  entropy-coded residuals (`len - warm` of them, header always
  present).

Fixed-width tap fields are deliberate: 4 x (13 + 12) = 100 bits +
8 escape bits (order-0 + form) = 108 bits over a plain kind-3 leaf of
the same order, close to the screening charge of 4 x (12 + 12) + 1 =
97 bits/block. The obvious alternative - `ue(lag-64)` + `se(gain)` at
the dense shift - costs materially more (ue alone is 19 bits at lag
882 and 25 bits at lag 4410; `se` of a Q14 gain of 0.1 is 23 bits),
i.e. roughly 150+ bits/leaf, which at an 8192-sample leaf is a
~0.1%-of-leaf hurdle before any residual saving. Q10 gain resolution
matches the shipped pitch/template gain (`pitch_gain_q10`,
-2048..2048); the s12 field loses only the +2048 endpoint.

### 3.2 Reconstruction and history rule (normative)

For coded sample `n` (frame-relative), with `x` the stream's
already-decoded wasted-bit-shifted values in this frame:

```
pred = floor((sum_i q_i * x[n-1-i] + 2^(shift-1)) / 2^shift)
     + floor((sum_j g_j * x0[n-lag_j] + 512) / 1024)
x0[m] = x[m] if m >= 0, else 0
```

Primary residual = `x[n] - pred`, then the optional NLMS/sign-sign
cascade exactly as today. The zero-before-frame rule (kind-5 cross
precedent) keeps frames independently decodable, needs no
must-understand flag, and does not interact with section history:
echo taps never reference PCM before the frame, even in
section-history files, and sparse-PCM inner frames use the same
frame-local rule in transformed coordinates. It differs from the
screening setup, where every block had >= 16384 samples of real
history (probe `START0`); only the first <= 4410 samples of a frame
are affected, and the encoder fits/selects with the same zero rule,
so the exact trial prices it honestly. The alternative (warm-up
verbatim up to max lag + order, kind-4/7 style) would store up to
~4442 verbatim samples for a frame-start leaf and is rejected.

Overflow: dense part bounded as kind 3 today. Echo part: |g_j| <=
2048, |x| <= 2^33 (stream width at most bps+2 = 34 bits before
wasted-bits removal), so |sum| <= 4 * 2^44 = 2^46, exact in int64 on
every platform. Reconstructed values are checked against the
effective stream width per sample as today; coded residuals keep the
2^62 magnitude cap. No allocation is sized by any echo field.

An echo leaf is LPC-bearing for coefficient inheritance: the
inheritance predecessor state after it is its dense order/shift/
coefficients only (taps are not inherited). `EntropyMeta` for the
leaf is pred_kind 3, order = dense order (mode-3 feature parity with
a plain LPC leaf; any retraining implication is out of scope for v1).

### 3.3 Encoder candidate construction (encoder freedom)

Gate: `EffortParams.try_echo = effort >= 6`; terminal leaves only;
`8192 <= len <= 65536`; incumbent kind >= 2. (Screening blocks were
4096; the 8192 floor amortizes the 108-bit syntax and matches the
gain-trend/D1 leaf floor. The 65536 cap bounds FFT/workspace size;
longer leaves are normally split, and the cap can be revisited with
measurements.) In DP-segmented frames `dp_params.try_echo = false`
in v1, like gain-trend/inherit.

Construction, once per terminal leaf, from the final incumbent spec
(after inherit; Section 5):

1. Tap selection, screening-faithful: correlate the incumbent's
   primary residuals (pre-cascade, `compute_residuals` on the
   incumbent spec; for pitch/template/synth incumbents this is their
   primary residual sequence) against lagged stream values over the
   coded rows, lags 64..4410, zero feature before the frame,
   mean-subtracted as in the probe. Take top 4 by |correlation|,
   minimum separation 16. Implement the correlation by FFT
   (`fft_inplace`/`synth_fft` already exist) and unit-test it against
   a direct sum and a planted echo (probe self-test analogue: planted
   lag-500 echo must be recovered). Selection is encoder-only; any
   deviation from the probe changes search quality, never
   decodability - but v1 should replicate the probe so the trial
   measures the screened idea, not a new search.
2. Joint refit: OLS over dense lags 1..o plus the 4 echo lags, rows =
   coded positions `[offset+warm, offset+len)`, features exactly as
   the decoder computes them (zero echo history before frame).
   `o` and shift from the incumbent if it is kind 3, else o = 16,
   shift = 14. Ridge and solver as `ols_coefficients` /
   `joint_ols_coefficients` (lambda = trace/p * 1e-7 + 1,
   `solve_linear`). Quantize dense coefficients with
   `quantize_coefficients` (candidate dropped if it fails the L1
   bound - note the kind-5 lesson in `candidate_specs`: validate the
   combined bound the decoder checks, here dense-only since echo
   gains are field-bounded); gains `clamp(llround(g*1024), -2048,
   2047)`.
3. Cascade fields copied from the incumbent unchanged. All other
   spec fields cleared (pitch/cross/synth/section/inherit), echo
   fields set, residual cache reset.
4. Screen with `estimate_leaf_bits` (extended to charge the 108-bit
   echo syntax and to compute echo residuals); exact-trial only if
   estimate <= best_bits + best_bits/12 (the existing exact-trial
   screen shape in `encode_segment_search`).
5. Exact admission: `try_exact(echo_spec, with_mode3=true,
   bundled=true, phase4=true)` - one complete `write_leaf` whose
   entropy section itself exact-trials every method/mode including
   bundled and phase-4, admitted only if strictly smaller than the
   final incumbent's complete bits. No other finals run on the echo
   candidate in v1 (it forgoes gain-trend/fine-mu/coefficient-descent
   upside, as D1's deferred form did; admission against the final
   incumbent is the honest price).

`PredictorSpec` gains `bool use_echo`, `int echo_lags[4]`,
`int32_t echo_gains_q10[4]`. Touch points: `write_leaf` (escape
branch before the inherit branch), `compute_residuals` (echo branch),
`decode_segment` (form-1 parse + reconstruction branch),
`validate_spec` (lag/gain ranges, dense bounds), `warmup_count`
(need = order; assert echo does not change it), `estimate_leaf_bits`
(header +108 vs plain kind 3), `same_spec` (echo fields),
`run_inherit` (clear echo fields on the inherit variant; an echo
incumbent's dense coefficients are the predecessor),
`gain_trend_variants`/`run_coeff_descent`/DDS (must not silently
derive from an echo spec - they run before the echo final, so the
only requirement is that a winning echo spec passed as warm-start /
winning spec to a sibling segment has `use_echo` cleared wherever
`inherit_coeffs` is cleared today, and DDS neighbour refits reset it),
residual dump record (add `echo_lags`/`echo_gains_q10` fields so
dumps prove lane emission, as bundled/swap-inherit tests use dumps),
and `SegmentMeasureCache` (lane on in both A/B variants; cache key
unchanged - the candidate depends only on node-local state plus the
already-keyed predecessor coefficients, and cross-residual reuse
eligibility already checks stream-0 residual equality).

## 4. D4 design: 4-phase bitplane order (bundled-escape form)

### 4.1 Syntax (normative proposal)

Method 3, `u6` max plane = 63 (bundled escape), `u6` actual max
plane (<= 62, else refuse), `u1` has_c5 = 0, `u1` has_c4 = 0, `u1`
use_cross, `ue` payload length (<= 2^28 and <= bits remaining / 8,
as today), payload. This flag combination is refused today in both
decoders (`read_residuals_inner` ~2314, `tools/pydecoder.py`
`decode_entropy` ~3481), so older decoders fail closed. `use_cross`
is valid only where cross residuals are retained (second decoded
stream of a stereo frame); refuse elsewhere, exactly as bundled
C5/use_cross today. Header charge is 2+6+6+3+ue(len) = 17+ue(len)
bits, i.e. +6 bits vs a mode-3 leaf (11+ue) and +7 vs enhanced
(10+ue); admission charges it exactly (screening charged only +1
bit/block - see Section 7).

The payload is the enhanced bitplane model (mode 1 form; mode 2 form
with cross context and cross local-max table when use_cross is set)
with the coding order of Section 4.2. No other model changes: same
contexts, count states, ISSE, logit stage, correction and local-max
tables, same adaptation rates, all state fresh per leaf. Mode-3
bundle/mlp48 and masked (C4) bitplane are **not** reordered in v1:
their features (coding-order history, run/EMA state, significance
density, plane-ones fraction in `mode3_bitplane_loop`) are
order-semantics the tables/MLP were trained under, and reordering
them is a retraining project, not a trial. The phase-4 candidate must
therefore beat the mode-3/bundled incumbent exact, which is the
honest transfer test EXTREME.md asks for ("priced against the shipped
incumbent on residual dumps first").

### 4.2 Coding order and context definitions (normative)

Planes descend from max plane to 0 as today. Within each plane,
samples are coded in phase order 0, 2, 1, 3 where phase = index mod 4,
ascending index within a phase. For sample `i` at plane `p`:

- `self_sig` = significance of `i` from higher planes (unchanged;
  `i` has not been coded in this plane yet).
- `prev_sig` / `next_sig` = **live** significance of `i-1` / `i+1` at
  coding time: includes the current-plane bit if that neighbour has
  already been coded in this plane, higher planes only otherwise.
  Out-of-leaf neighbours are 0. Concretely, phases 1 and 3 see both
  neighbours' current-plane significance; phases 0 and 2 see neither
  neighbour's (their +/-1 neighbours belong to later phases) - the
  bitplane analogue of the probe's phase structure, where phase 2's
  +/-2 information reaches the model only through adaptation and the
  local-max window, since the enhanced context keys on +/-1 only.
- `pmb` (previous higher-bit magnitude bucket) from the partial
  zigzag value of `i-1`: `min(7, bit_width(z[i-1] >> (p+1)))`,
  identical whether or not `i-1` has been coded in this plane.
- Local-max bucket from the plane-start snapshot
  `hb[j] = min(7, bit_width(z[j] >> (p+1)))` over
  `j in [i-8, i+8] \ {i}`, bucket = max hb (0 if empty). This must be
  proven equal to the sequential `WindowMax` bucket (it is:
  WindowMax tracks max bit-width in the same window excluding `i`,
  and bucket = clamp(max_bw - p - 1, 0, 7) = max_j min(7,
  max(0, bw_j - p - 1)) = max_j hb[j]); the phase-4 path precomputes
  it per plane like `mode3_window_max_excl`, the sequential path is
  not refactored.
- Cross bucket as mode 2 today (order-independent).
- Context updates (adaptive probs, count states, ISSE hist/last,
  logit weights, cross context) happen immediately after each bit,
  in coding order. Significance/bit-width of `i` update on a 1 bit
  before the next coded sample.

Decoding is the identical loop with the range decoder; residuals
scatter into `z[i]` by index (already random-access today). Decode
cost: four strided passes per plane instead of one sequential pass;
no extra state beyond the per-plane `hb`/local-max arrays the mode-3
loop already allocates. Encoder byte-limit abandonment checks per
plane as in `encode_residuals_bitplane` (payload bytes are monotonic
in coding order, so the existing abandon logic is unchanged).

### 4.3 Encoder admission

Gate: `EffortParams.try_phase4 = effort >= 6`; final leaf only;
residual count >= 256 (bitplane floor today). Inside
`write_residuals`, when the caller passes `try_phase4`, compute the
phase-4 encoding (enhanced, plus cross variant when cross residuals
exist - trial both, keep smaller, `use_cross` charged in the same
header either way) with a byte limit derived from the incumbent
bits, and admit it only if its complete charged size (17 + ue(len) +
8*len) is strictly smaller than the actual complete size of every
other method/mode **including bundled** - i.e. phase-4 and bundled
must be compared against each other and against the same
`incumbent_bits` accounting the bundled trial already uses
(`write_residuals` ~2215), not sequentially against stale bounds.
`mode_out` needs a new value (5 = phase-4) for dump/test proof of
emission. In DP frames `dp_params.try_phase4 = false` in v1.


## 5. Admission placement and monotonicity (both lanes)

Terminal-leaf finals order becomes:

```
... DDS / fine-mu / coefficient descent
run_gain_trend(); run_mode3_final(); run_bundled(); run_inherit();
run_phase4_final();   // try_exact(best_spec, mode3, bundled, phase4)
run_echo_final();     // candidate construction + try_exact(echo, mode3, bundled, phase4)
return best_leaf;
```

Each `run_*_final` is once-only per node (done-flag, as
gain-trend/bundled/inherit today), gated, and replaces the incumbent
only via `try_exact`'s strict complete-bits comparison. Phase-4 runs
before echo so the incumbent gets its phase-4 pricing and the echo
candidate is priced with phase-4 offered; the reverse order would
forgo phase-4 on the pre-echo incumbent when echo wins.

Split path: children recurse and get their own finals; the parent
leaf keeps today's `run_mode3_final`-only pricing before the split
comparison (echo/phase-4 not offered at internal nodes in v1 - cost
bound and D1 precedent). The effort-9 close-split path, which already
runs the full finals before comparing, gets `run_phase4_final()` +
`run_echo_final()` after `run_inherit()` there too, so a split never
wins against a parent denied the new finals in the one path that
prices parents fully.

Monotonicity claim, scoped exactly: with lanes on, every node's
result is <= the same node's lanes-off result, provided (a) candidate
construction does not mutate incumbent state, (b) screens only skip
trials, never replace, and (c) sibling-visible state derived from a
winning lane leaf (inheritance predecessor = dense coefficients,
warm-start spec with echo cleared, cross-residual capture = actual
coded residuals) is exactly what the decoder derives. Split and
frame-mode choices are then minima of monotonic options, as in the
D1 fix. Residual path dependence that already exists (warm starts,
DDS starts, decorrelation pre-rank) is unchanged in kind; any
per-track regression in the trial is therefore a bug to diagnose,
not a result to average away - stop and fix before reading the gate.

Fallback byte-identity: material where neither lane wins encodes
byte-identically to the lanes-off encoder at the same effort/frame
size, because both lanes only assign meaning to refused syntax and
are admitted strictly. This must be asserted in tests (encode with
lanes forced off vs on over material where dumps prove no lane leaf
was emitted; and lanes-off output identical to pre-change encoder on
the conformance PCM cases).

Trial on/off control: `EffortParams.try_echo/try_phase4` set from
effort in `effort_params`, plus a documented probe override (the D1
trial used a mutable global written only by the probe,
single-threaded; threading through `EncodeOptions` is the cleaner
production form if the lanes ship, but the trial should not grow
public API before the gate). The override must reach
`encode_frame_plain`'s params and the section-measure instrument
identically in both variants.

## 6. Trial protocol

### 6.1 Stages

Stage 0 (D4 dump/leaf pricing, cheap, before whole-file): encode the
primary crop set (below) lanes-off at effort 6 with
`--dump-residuals`; price phase-4-enhanced exact per leaf against
the leaf's actual incumbent entropy encoding. Because dumps do not
carry cross residuals or leaf byte sizes, the practical form is a
C++ probe including `core/src/codec.cpp` (existing probe pattern,
e.g. `tools/brainstorm2_c45_probe.cpp`) that replays final leaves
through `write_residuals` with/without `try_phase4`, or simply the
stage-1 whole-file run read at leaf granularity via `mode_out`/dump
emission counts. Kill D4 here if admitted phase-4 saving < 0.02% of
incumbent leaf bits (EXTREME.md D4 verdict). D7 has no dump stage;
its candidate needs the incumbent spec and stream, so it goes
straight to stage 1, with leaf-level admission counts reported.

Stage 1 (primary whole-file gate): paired lanes-off vs lanes-on
(D7-only, D4-only, and both - three on-variants, since the lanes
interact through the echo candidate's entropy trial and through
split/mode choices; report each lane's independent gate from its
single-lane variant, and the combined number as information only,
never pooled into a lane's gate).

Stage 2 (confirmation, only for a lane passing stage 1): same paired
protocol on the remaining 20 tracks of the frozen held-out 33
(file list minus primary-12 minus 76_komiku; wave29 correction,
was "21 ... plus 76"). Rationale: D7/D4 were
*selected* on the primary 12 performers' tracks, so stage 1 alone is
selection-biased; the other 20 are same-performer held-out tracks the
screening never touched. Integration requires stage-1 >= 0.02% and
stage-2 aggregate >= 0 (not negative); a lane passing stage 1 but
negative on stage 2 is recorded as a selection artefact and reverted.

### 6.2 Crop set, effort, framing

Primary set = the 12 screening tracks (probe `TRACKS`: 100/98 Andy,
101/104 Czech, 44/75 Komiku, 53/57 Kimiko, 81/86 Cullah, 88/92
Jesse) + `76_komiku_we_need_a_plan` as a named extra (D1's largest
win and the electronic slice where geometry gains concentrate).
Primary gate aggregate is the 12; the 13-track aggregate is reported
secondarily for D1 comparability (D1: -85 B / 926,914 held-out 12,
-130 B / 984,354 with 76). A gate that passes only because of 76 does
not pass.

Crop: single frame, `frame_samples = 32768`, effort 6, tagless,
starting at sample `floor(2.0 * sample_rate)` (aligns with the
screening crop material and avoids intro silence; D1 used
32768-sample single-frame crops at effort 6 - EXTREME.md does not
record its offset, so exact incumbent-byte comparability with D1's
926,914 is not claimed, only protocol comparability). Whole-file
bytes including header; decode SHA-256 of canonical PCM verified per
file; per-track off/on bytes, delta, lane leaf counts (dump-proven),
and win/loss/identical classification reported. No pooling across
efforts, frame sizes, or stacks; binary pinned to one commit for the
whole stage, recorded in the results file.

Effort 6 is the trial effort because both lanes gate at >= 6 and D1's
frame trial ran at 6; effort 8 adds DDS/template/DP/synth interactions
that would confound attribution and multiply cost. If a lane passes
at 6, an effort-8 spot check on the primary set is a follow-up
measurement, not part of the gate. Note the crop is one frame: at
production effort-6 auto framing (131072 samples, `auto_frame_samples`)
echo history and leaf lengths differ; the gate is a transfer test,
not a production ratio claim (crop-scope warning as in
`docs/BENCHMARKS.md` effort-9/10 section).

### 6.3 Compute estimate (from existing recorded data)

Per track, stage 1 = 4 encodes of a 32768-sample crop at effort 6
(off, D7, D4, both), each encode internally trialling 2 decorrelation
modes + swapped order. Anchors from the repo: effort-8 encodes of
16384-sample held-out crops cost 28-61 CPU-s each (rusage, contended
VM, `docs/BENCHMARKS.md` effort-9/10 section); effort-6 full 20 s
held-out excerpts averaged ~284 wall-s/track under heavy contention
in the 2026-12-15 head-to-head (9,378 s / 33, older stack). A
32768-sample effort-6 crop encode is therefore order tens of CPU-s
uncontended; budget **~1-4 CPU-min per track for all four variants**,
i.e. ~15-50 CPU-min for the 13-track stage 1, plus one codec build.
Under swarm contention at nice 19, wall time will be far larger (D1's
12-track frame trial took hours of wall time alongside other
runners); run resumable, one worker, results appended per track, and
do not start until RAM allows a build. Added lane cost per encode:
D7 = one FFT correlation + one joint OLS + at most one extra exact
leaf encode per terminal leaf >= 8192 (times frame-mode trials);
D4 = one extra enhanced bitplane encode per final leaf (abandoned
early past the incumbent byte limit). Both are small next to the
portfolio/DDS search they follow; measure and report the on/off
encode-time ratio per track anyway.

### 6.4 Kill gate justification

0.02% is kept, not lowered, for three reasons. (1) Precedent: it is
the gate D1 was killed at (-0.0132% whole-file, -0.0092% on the
primary-12 analogue), and moving it after seeing screening numbers
would be gate-shopping. (2) Cost side: each lane is permanent format
surface - syntax, C++ decoder, Python decoder, FORMAT.md normative
text, conformance vector, crafted-frame tests, decode cost (D7
4 MACs/sample, D4 four strided passes) - bought with ceil(926914/5000) = 186 B on a
926,914 B primary set at the gate value (185 B =
0.019959% would fail; wave-30/32 correction); below that, crop-selection
noise dominates any real effect. (3) Calibration: naive shrink
arithmetic brackets the gate for both lanes, so the trial is
genuinely decisive rather than ceremonial. D1 shrank from ~-0.083%
whole-file-equivalent screening (-0.177% side bits, side ~47% of
total) to -0.0132% exact, a factor ~0.16; applying 0.16 to D7's
-0.209% gives ~-0.033% (pass) and to D4's -0.099% gives ~-0.016%
(fail), while D1's leaf-to-frame shrink factor (~0.054) would fail
both. Counterweights: D7's screening denominator is a weak OLS+Rice
base but its syntax charge is honestly replicated (Section 3.1) and
its transfer form (-0.140% with lags fixed across ~3 s) suggests the
tap set is a real track property; D4 applies to every leaf (1,562/
1,768 screening wins) rather than a kind-5 subset, so its frame-level
shrink mechanism is weaker than D1's, but its model must beat
mode-3, which already reads future higher-plane context. Secondary
integration criteria, predeclared: at least 4 of 12 primary tracks
win, and no single track contributes > 50% of the total saving;
otherwise stage 2 decides and the concentration is reported plainly.

## 7. Prototype-code review: risks and bugs to check

Reviewed `tools/brainstorm3_dseries_probe.py` at b56528d. No bug was
found that invalidates the screening direction, but the following
must not be carried into the exact trial, and several inflate the
screening percentages:

1. **D4 bucket code is incomplete for large residuals.** `buck` is
   clipped at 17 (line 211) while `const` charges `buck-1` offset
   bits (line 212); for |r| >= 2^17 the offset cannot represent the
   magnitude, so D4 totals understate a complete code. The causal vs
   phase-4 *delta* is still a valid context-model delta (shared
   const), but the percentage denominator is understated. Exact
   trial uses the real bitplane coder, so this only affects how the
   -0.099% is quoted.
2. **D4 contexts reset per 4096-block and adapt from a Dirichlet(0.5)
   prior**; shipped bitplane contexts persist per leaf (leaves are
   usually much longer) with trained correction/local-max tables and
   mode-3 features that already include next-sample higher value,
   +/-2 significance, significance density and local-max windows.
   The screening gain may already be absorbed; that is the stage-0
   question. Also `bucket_bits`' closed form is valid only because
   each symbol's context is determined by already-coded symbols in
   the stated order - verified for parity and 4-phase dependencies
   (phase 2's +/-2 and phases 1/3's +/-1 are coded in earlier
   phases; phase 0's lag-4 is earlier in its phase). The exact
   implementation must preserve that property (Section 4.2 does).
3. **D4 boundary contexts are fake zeros** (right neighbour past the
   block = bucket 0, lines 221-222; same at phase boundaries). The
   exact design declares out-of-leaf neighbours 0 significance;
   screening blocks are 4096, shipped leaves longer, so boundary
   effects shrink - a rare favourable direction, noted for honesty.
4. **D7 `lag_design` clips indices** to `[0, len-1]` (line 138),
   replicating edge samples. Never triggered in screening
   (blocks start at 16384, lags <= 4410), but copying it would be a
   decoder mismatch. Exact design: zero before frame, declared.
5. **D7 streams are not shipped streams.** `read_stereo` uses
   mid = (L+R)//2, side = L-mid (lines 108-109), no wasted-bits
   shift, no generalized/left/right decorrelation choice. Shipped
   streams differ per frame mode; transfer is measured, not assumed.
6. **D7 tap selection is unnormalized top-|corr|** with no greedy
   refit between taps (lines ~405-440): lags with large signal energy
   are favoured, and jointly-redundant taps are only mitigated by
   min-separation 16. It is a legitimate encoder search (in-sample
   selection with lags/coefficients charged is not overfitting in
   file-size terms), but it is not optimal search. Deeper variant if
   v1 is marginal: normalized correlation or greedy forward selection
   with refit (FFT per round), declared as a revisit, not a post-hoc
   gate change.
7. **D7 float OLS + rounded Rice residuals** (lines 116-133,
   `np.rint` ties-to-even) vs shipped integer prediction with
   round-to-nearest shift, quantized coefficients, cascade and
   bitplane entropy. Quantization loss is unmeasured in screening;
   the exact candidate quantizes first and prices exact bits.
   Screening also charges 12 bits/coefficient flat; Section 3.1's
   fixed-width syntax replicates that charge, Exp-Golomb would not.
8. **D7 block/leaf length mismatch.** Screening adapts taps per
   4096-block (oracle) or refits coefficients per 4096-block with
   shared lags (transfer). Exact v1 fixes lags+coefficients per leaf
   (8192-65536). Longer leaves amortize syntax better but fit
   stationarity worse; per-frame shared lags with per-leaf
   coefficients is the named deeper form if leaf transfer is
   positive but below gate.
9. **Lag ranges are fixed samples, not time.** 64..4410 and the
   882/4410 "20/100 ms" tags assume 44.1 kHz; at 96 kHz (Kimiko
   tracks in the set) 4410 is ~46 ms. The exact syntax is likewise
   sample-based (declared as such); a sample-rate-scaled search range
   is a deeper variant, not v1.
10. **Cascade absorption.** Screening base has no NLMS/sign-sign
    cascade; shipped sign-sign orders reach 256 (1024 archival),
    covering part of the lag range 64..4410 adaptively, and pitch
    covers periodic long lags. The pitch-1 control (-0.200%
    pairwise) bounds only the pitch part. Exact admission against
    the cascade incumbent is the measurement.
11. **Admission flag undercharge.** Screening charges +1 bit/block;
    exact D7 syntax is 108 bits/leaf over plain kind 3 and D4 header
    is +6/+7 bits/leaf over mode-3/enhanced. Both are charged exactly
    in the trial; screening percentages are optimistic by roughly
    the difference divided by leaf bits.
12. **Selection bias.** Both lanes were chosen because they won on
    these 12 tracks. Stage-2 confirmation on the other 20 held-out
    tracks (Section 6.1) is part of the gate, not optional.

Implementation risks specific to the shipped code:

- `compute_residuals` caching: echo spec copies share
  `cached_residuals` keyed by offset/len only; every derived spec
  must reset the cache (existing pattern) and `same_spec` must
  include echo fields, or a plain spec could reuse echo residuals.
- `estimate_leaf_bits` prefix-Rice ranking for NLMS variants uses
  `compute_residuals`; echo header must be in the estimate or the
  screen in Section 3.3 step 4 misprices.
- Gain-trend/coefficient-descent/DDS derivations from an echo spec
  (warm-start into sibling segment, e9 joint starts) must clear echo
  fields or handle them explicitly; silently dropping taps while
  keeping dense coefficients is safe (exact admission) but must be
  deliberate and commented.
- `run_inherit` variant construction copies `best_spec` and clears
  pitch/cross/synth/section fields explicitly; echo fields must be
  added to that clearing list, and the decoder's inheritance
  predecessor after an echo leaf is dense-only (Section 3.2).
- Bundled vs phase-4 admission inside `write_residuals` must compare
  complete actual bits of both against one incumbent bound
  (Section 4.3); sequential admission against stale bounds is the
  D1 bug shape at entropy level.
- Phase-4 local-max snapshot vs `WindowMax`: prove bucket equality
  in a unit test over random significance patterns before trusting
  byte-identity of the sequential path (which must not be refactored).
- FFT correlation sign/indexing: unit-test against direct sums;
  an off-by-one lag still decodes (lags are transmitted) but silently
  destroys the gain - the planted-echo test is the guard.

## 8. Format, decoder, pydecoder and test requirements

If a lane passes the gate and integrates (if it fails, none of this
ships and EXTREME.md records the negative instead):

- `docs/FORMAT.md`: normative syntax + reconstruction for echo form 1
  (leaf section) and/or phase-4 escape (residual entropy section,
  including the full coding-order/context definition of Section 4.2
  in the method-3 pseudocode), refusal rules, history rule,
  inheritance interaction, encoder emission gates (effort >= 6,
  exact admission, byte-identical fallback). Note in the header
  parity paragraph that pydecoder covers the new vectors.
- `tools/pydecoder.py`: `_decode_segment` form-1 branch (dense LPC +
  echo prediction, zero history, predecessor state dense-only);
  `decode_entropy` phase-4 branch + `_decode_method3` phase-order
  variant (live significance, snapshot local-max). Parity is
  bit-exact PCM on conformance vectors plus rejection of invalid
  forms; pydecoder is written from FORMAT.md, so FORMAT.md must be
  sufficient alone.
- Conformance: one new valid vector per shipped lane, generated from
  deterministic PCM where the dump proves the lane was emitted
  (pattern: `bundled-c45-16`, `swap-inherit-16`), manifest +
  README entries; existing vectors byte-identical (assert, do not
  regenerate). Currently 17 valid / 6 invalid in
  `tests/conformance/manifest.json`.
- `tests/test_codec.cpp`: new group(s) (e.g. `echo_phase4`) added to
  every CI shard matrix that enumerates groups (core-linux,
  sanitizers, Windows in `.github/workflows/ci.yml`), with group-count
  comments updated - the D1 trial found stale counts there. Tests:
  round-trip at effort 6 with dump-proven emission for each lane;
  lanes-off vs lanes-on byte-identity where no lane leaf is emitted;
  crafted CRC-valid frames: echo form 2/3 refused, dense order 0/33
  refused, shift out of range refused, echo leaf at frame start
  (zero history) decodes, duplicate/unsorted lags decode, gain
  extremes bounded; phase-4 with use_cross but no cross stream
  refused, actual max plane 63 refused, phase-4 payload truncation
  refused; inheritance after an echo leaf; swapped-order frame with
  phase-4 use_cross; section-history file containing echo leaves
  (frame-local rule). Fuzz smoke must cover the new parse paths
  (CRC-valid crafted-frame campaign precedent).
- Decode-cost statement in FORMAT.md/CODEC.md: D7 +4 MACs/sample on
  echo leaves; D4 four strided passes per plane on phase-4 leaves.
  No speed claim without measurement on named hardware.

## 9. Revisit conditions if killed

- D7 below gate but positive: per-frame shared lag set with per-leaf
  coefficients (transfer form, -0.140% screening), greedy/normalized
  tap selection, 8 taps with shared lags, sample-rate-scaled lag
  range, echo taps on pitch/template correction signal instead of
  plain stream. Kill again below 0.02% whole-file exact on the same
  protocol.
- D4 below gate but positive vs sequential enhanced: phase order
  inside mode-3 with retrained order-aware features, or phase-2
  context widened to +/-2 significance (the probe's actual phase-2
  input). Either is a new trial with its own gate, not a continuation.
- Either lane negative or regressing: bug or dead; record and stop.

## 10. Sources

- `b56528d` commit message and diff (`docs/EXTREME.md` D-series
  deeper section; `tools/brainstorm3_dseries_probe.py`).
- `14fb553` commit message and diff (D1 exact rejection, deferred
  admission lesson).
- `docs/EXTREME.md`: D4/D7 hypotheses, D1+D2 prototype results,
  brainstorm round 4 queue context.
- `core/src/codec.cpp`: `PredictorSpec`, `write_leaf`,
  `compute_residuals`, `warmup_count`, `write_residuals`,
  `encode_residuals_bitplane`, `mode3_bitplane_loop`,
  `trial_bundled`, `encode_segment_search` finals,
  `encode_frame_plain`, `decode_segment`, `validate_spec`,
  `SegmentMeasureCache`.
- `docs/FORMAT.md`: leaf syntax, inheritance escape, bundled escape,
  warm-up and section-history rules, entropy methods.
- `tools/pydecoder.py`: `decode_entropy`, `_decode_method3`,
  `_decode_segment`.
- `docs/BENCHMARKS.md`: held-out 33 protocol, effort-6/8 encode-time
  anchors, crop-scope warning.
- `tests/conformance/README.md`, `tests/conformance/manifest.json`,
  `.github/workflows/ci.yml` shard matrices.
