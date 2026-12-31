# Wave239 Track2 — H34 preregistration: causal morphological opening/closing envelope-centre pull lane

Scratch only (`~/workspace/flitzsound-work/wave239/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H34 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H33
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **nonlinear order-statistic envelope prediction** — a
two-stage causal morphological opening/closing of the already
decoded own stream. Erosion (sliding minimum) followed by dilation
(sliding maximum) gives a lower envelope `o[n]`; dilation followed
by erosion gives an upper envelope `c[n]`; their midpoint `M[n]`
is an envelope centre that (a) is bounded by the recent sample
range, so it cannot overshoot the way a linear predictor can, and
(b) ignores excursions narrower than the structuring-element width
`W`, unlike a one-stage min/max midrange, which a single transient
spike poisons for `W` samples. H34 pulls the incumbent prediction
a transmitted fraction `G ∈ [0, 0.5]` of the way toward `M[n]`,
exact-admitted per leaf against the final incumbent leaf. Two
small transmitted integers per winning leaf (`w_code`, `g_code`),
1 selector bit per offered leaf, ~1 MAC/sample decode (§2).

It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a bitplane scan reordering (H25),
not a decorrelation trajectory (H26), not a zero-run token lane
(H27), not a frequency-warped basis (H28), not a median clamp
(H29), not a pole-zero/ARMA section (H30), not a quadrature
cross-channel basis (H31), not a modulated delay (H32), and not a
fractional-difference kernel (H33).

## 0. Duplication check (H1–H33 + integrated/closed negatives)

Dedup method (light grep, this track): `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`)
H-number mentions, the consolidated H1–H32 list in
`wave238/track2/README.md` §0 (itself sourced from the round-7
report for H1–H9, which the log cites only as a range), first
lines/titles of `wave230`–`wave238/track2` markdown read directly,
plus keyword grep over prior `wave*/track2/*.md` (waves 200–238,
bounded so later waves cannot rot the check) and repo `docs/*.md`.
Lane names extracted:

- H1 side-info predictive coding across segments (undecided).
- H2 causal mixture-of-experts per-sample gating.
- H3 backward-adaptive LPC refinement (time-varying predictor).
- H4 sparse long-lag taps (early-reflection/delay taps).
- H5 entropy-state inheritance + flush carry across segments.
- H6 residual conditioning: range truncation + predicted-value context.
- H7 monotone warp predictor (limiter/saturation-aware).
- H8 inter-channel long/fractional delay alignment leaf.
- H9 exact-pattern segment modes (killed: bound 0 bits, longest run 85 < 256).
- H10 entropy-objective IRLS LPC (not light-feasible; overlaps queued F1).
- H11 arithmetic-payload tail truncation (killed, TierA 55 B exact).
- H12 lag-windowed autocorrelation LPC (killed, r1 = 0.00593%).
- H13 nonlinear sign/envelope taps (undecided, r1 = 0.0767% proxy).
- H14 time-reversed causal leaf.
- H15 fused sign pass conditioned on predictor trajectory.
- H16 frozen population priors cold-start entropy contexts.
- H17 nibble-symbol arithmetic residual lane.
- H18 transmitted mixer-weight menu.
- H19 per-leaf transmitted residual intercept menu.
- H20 per-leaf transmitted cascade stage-order permutation.
- H21 per-leaf transmitted bitplane adaptation-rate menu.
- H22 per-leaf transmitted context-granularity menu.
- H23 per-group max-plane elision in enhanced bitplane leaves.
- H24 cross-band nonlinear harmonic-generation correction.
- H25 two-phase significance/refinement bitplane scan.
- H26 continuous decorrelation-coefficient trajectory k(t).
- H27 zero-run token entropy lane.
- H28 frequency-warped LPC allpass-delay lane.
- H29 median-clamped LPC predictor lane.
- H30 pole-zero ARMA predictor lane (MA taps on past residuals).
- H31 Hilbert quadrature cross-channel predictor lane.
- H32 triangular-LFO modulated-delay predictor lane.
- H33 fractional-difference hyperbolic-tap predictor lane.

Keyword grep (verified by `check_wave239_track2.py`, bounded to
prior `wave*/track2/*.md` waves ≤238 plus repo `docs/*.md`):
"morpholog", "erosion", "dilation", "min-filter", "max-filter",
"peak-hold" — no hit in any prior track2 markdown or repo doc.
(Generic "opening"/"closing" do occur in unrelated senses —
file opening, protocol closing — and "order-statistic" occurs once
in the H29 design for its median-of-three; none is a morphological
opening/closing envelope. H34 is registered on the two-stage
erosion-dilation mechanism, not on those words.)

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H34 is not it |
|---|---|---|
| H29 median-clamped LPC | Per-sample median of LPC / hold / extrapolation predictions; clamp into a 2-sample bracket; no fitted parameter | H34 constructs a new signal `M[n]` from two-stage sliding min/max over up to 511 past samples and pulls toward it by a transmitted gain; it can move the prediction even when LPC is inside H29's bracket, and its memory is the envelope width `W`, not 2 samples |
| H13 sign/envelope taps | Additive fitted taps on `sign(x[t-j])`, j=1..8, jointly refit | No sign taps, no additive fitted coefficient vector, no refit; one gain on a parameter-free (given `W`) envelope centre |
| H7 monotone warp / B6 companding | Value bijection applied to prediction/residual | No bijection; `M[n]` is a history-derived signal, prediction stays in original units |
| C15 censoring-aware prediction | Detected limiter ceiling, one-sided residual pricing near ceiling | No ceiling detection, no one-sided pricing, entropy unchanged; envelopes are decoder-derived from history at every sample, ceiling or not |
| C2 scale-envelope side channel | Transmitted lookahead probability-domain scale per sub-block | Nothing lookahead, nothing transmitted per sub-block, probability model untouched; signal-domain, causal |
| B14 reverb/decay model | Parametric exponential decay + spectral shape predicts tail envelope | No decay parameter, no spectral shape, no tail model; flat structuring element, exact min/max |
| D2 amplitude-gated dual predictor | Two coefficient sets gated by causal RMS level | One incumbent coefficient set, no gate statistic, no second set; pull strength is constant within the leaf |
| H24 harmonic generation | Nonlinear correction from cross-band harmonic terms | No bands, no harmonics, no polynomial/nonlinear term generation |
| H26 k(t) / H32 modulated delay / H33 hyperbolic kernel | Moving mixing coefficient / moving lag / fixed dense linear kernel over 4096 lags | Nothing moves and nothing is linear: `M[n]` is a nonlinear (min/max) functional; support ≤511, weights do not exist |
| NLMS/sign-sign cascade (shipped) | Adaptive free weights over residual history | Non-adaptive, no weights, operates on the sample stream before the residual exists; whether the cascade already harvests this structure is the modal falsifier risk (§4), not a duplication |
| D1 non-causal FIR (rejected below kill gate) | Free taps including future samples | Strictly causal: only `x[n-k]`, k ≥ 1 (§2); no free tap vector. D1's admission lesson (against the **final** incumbent) is adopted |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks, no dictionary/template; parameters per-leaf and charged, basis is the leaf's own decoded history |
| h64 (failed guarded gate, mlp48 kept); standalone MLP/GRU/CTW/fractal/companding, stereo rotation, multi-tap pitch, adaptation persistence (recorded negatives) | Learned models / context trees / warps / rotations / cross-channel state | No learned model, no context tree, no warp, no rotation, no cross-channel term, no state carried across leaves or frames |

Incumbent grounding (from prior track2 designs + `docs/CODEC.md`
headings skimmed this track): OLS LPC, backward-adaptive
NLMS/sign-sign cascade, generalized joint stereo with cross-FIR,
pitch/long-term prediction, wasted-bits, Rice + bitplane entropy
(ICM/ISSE/local-max/cross stack, Mode-3/mlp48 union), exact-size
portfolio admission with header bits included. H34 is one more
exact-admission candidate inside that portfolio discipline; it
changes neither entropy coding nor segmentation.

## 1. Observation

A linear predictor is an unbounded extrapolation: after attacks,
on sustained/clipped/limited material, and on square-ish synth
content, it can predict outside the range the signal has recently
occupied, and the residual pays for the overshoot. The incumbent's
only bounded-prediction structure is queued H29's 2-sample bracket.
A morphological envelope centre is the cheapest wider-support
bounded reference: opening/closing with a flat structuring element
of width `W` deletes bright/dark excursions narrower than `W`
(transient spikes, single-cycle excursions at high frequency)
while following sustained plateaus, so `M[n]` tracks the local
level band of sustained content rather than its instantaneous
phase. Pulling the prediction partway toward `M[n]` is a
regulariser whose strength the encoder prices exactly, leaf by
leaf. The honest counter-forces: `M[n]` is phase-blind — on a
symmetric tonal waveform it sits near the local mean, and pulling
toward it is pulling toward DC, which LPC already knows (§4);
the cascade may already absorb overshoot corrections adaptively;
`W` is restricted to powers of two; and zero-history at frame
start (§2.4) contaminates the envelope with the artificial value
0 for the first `2W-1` samples. Whether enough leaves win enough,
after their own parameter bits, is unmeasured; no morphological
trial exists in the docs.

## 2. H34 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves with ≥ 8192 predicted
   samples, any incumbent predictor kind, either channel. Shorter
   leaves pay nothing and are not offered (parameter amortisation).
   Offered-leaf count, offered residual count, and offered byte
   share `s` are reported as part of the result.
2. **Envelope centre (frozen, exact integer spec):** with `x` the
   leaf's own decoded stream in wasted-bit-shifted units (exactly
   the signal the incumbent predictor reads; `x[k] = 0` for `k`
   before the frame start, the incumbent rule), leaf-local sample
   index `n`, transmitted `w_code` (0..6), and `W = 2^(w_code+2)`
   ∈ {4, 8, 16, 32, 64, 128, 256}:
   - erosion `e[m] = min_{k=1..W} x[m-k]`,
     dilation `d[m] = max_{k=1..W} x[m-k]`, for every `m`
     (defined from frame history, including `m` before the leaf);
   - opening `o[n] = max_{j=0..W-1} e[n-j]`,
     closing `c[n] = min_{j=0..W-1} d[n-j]`;
   - centre `M[n] = floor_div(o[n] + c[n], 2)` (floor toward
     −∞, matching incumbent integer conventions; the falsifier
     must pin this against the FORMAT.md rounding rule before any
     encode and report any discrepancy as a spec defect, not
     silently change it).
   Support is `x[n-1] .. x[n-(2W-1)]`: no sample at or after
   `x[n]` is read, strictly causal. `o[n]` and `c[n]` are each
   equal to some past sample value or the zero pad, so `M[n]` lies
   within the recent sample range including 0 — bounded by
   construction (checker-verified on synthetic data, §6).
3. **Prediction (frozen):** incumbent predictor (kind,
   coefficients, order, shift, cross taps, pitch/template state)
   kept unchanged, producing `pred0[n]` exactly as today. With
   transmitted `g_code` (0..128) and gain `G = 16 * g_code`
   (Q12, so `G/4096 ∈ [0, 0.5]` in steps of 1/256):
   `pred[n] = pred0[n] + floor((G*(M[n]-pred0[n]) + 2048) / 4096)`,
   `r[n] = x[n] - pred[n]`, fed to the cascade/entropy exactly as
   the incumbent primary residual is. With `g_code = 0` this is
   bit-identical to the incumbent prediction (unit-checked in the
   falsifier, §6). Gain is restricted to `[0, 0.5]`: pulling past
   the centre, or away from it, is a different mechanism needing
   its own preregistration.
4. **History / warm-up (frozen):** incumbent warm-up count
   unchanged; no extra warm-up samples are bought. Zero history
   before the frame start (§2.2) enters the envelopes, so `M[n]`
   is partial/contaminated for the first `2W-1` samples of a
   frame — a stated handicap, charged naturally inside the exact
   comparison. No state crosses leaf or frame boundaries (not H5);
   frame independence and seeking are intact. Within a frame,
   `e/d` for `m` before the leaf are computed from the frame's
   already-decoded samples, which the decoder has; no extra
   syntax.
5. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = incumbent predictor fields in unchanged form, then
   unsigned Exp-Golomb `w_code`, then unsigned Exp-Golomb
   `g_code` (both refused outside their §2.2/§2.3 ranges before
   allocation), then the incumbent cascade flags and entropy
   header, with prediction per §2.3. No other new syntax: no
   table, no per-sample flag, no envelope side channel. If ever
   landed: new must-understand selector value,
   old decoders must refuse (verify, not assume);
   checkpoint manifest must bind the
   trial flag.
6. **Encoder search (frozen):** exactly one candidate per offered
   leaf. Grid: all 7 `w_code` values. For each, float64 least
   squares of the incumbent residual target `x[n] - pred0[n]` on
   the pull direction `M[n] - pred0[n]` over the leaf's predicted
   samples gives gain `g` (if the pull-direction energy is 0,
   `g = 0`); `g` is clamped to `[0, 0.5]`, quantised to the
   nearest `g_code` (ties → smaller `g_code`), and scored by
   residual SSE at the quantised gain. Best-SSE `w_code` (ties →
   smallest `w_code`) is the single candidate; **no** grid
   refinement, no second candidate, no incumbent refit, no
   per-sample gain. Cascade configuration and entropy method are
   re-trialled by exact size over the incumbent portfolio
   (encoder-only cost), not inherited blindly. Admission by the
   rule above. No parameter may change after seeing any partial
   number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   winning (`w_code`, `g_code`) distribution, so wins at grid
   corners (`W=256`, `g_code=128`) or near-zero gain (selection
   noise) are visible; (ii) win-rate and saving split by incumbent
   predictor kind and by channel; (iii) 16-bit/24-bit slices;
   (iv) total parameter bits charged and per-file win
   concentration (top-file share of total saving); (v) fraction
   of winning-leaf samples where `pred0[n]` lies outside
   `[min(o,c), max(o,c)]` (the overshoot population the lane
   claims to serve — if wins do not concentrate there, the
   mechanism story is wrong even if the number passes).

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; `o[n]`, `c[n]`, `M[n]`, `pred[n]` derive from
already-decoded own samples and transmitted integers, so encoder
and decoder predictions are bit-identical by construction.
Overflow: `|M[n]| ≤ max|x|` over the support including the zero
pad; the correction is at most `|M[n]-pred0[n]|/2 + 1`; with
incumbent bounds the residual stays inside int64 for any legal
stream width; the falsifier must still assert no overflow on
crafted extremes (§6). Crafted-stream surface is the selector bit
plus incumbent refusals and the §2.2/§2.3 range refusals,
fail-closed before allocation.
**Decode cost, stated plainly:** naive evaluation is up to
`4W ≤ 1024` comparisons/sample, but sliding min/max with four
monotonic deques is amortised O(1): ~≤20 simple integer ops and
exactly 1 multiply (the gain correction) per sample, i.e.
**≈1 MAC/sample**, plus a ≤511-sample history ring and four
deques of ≤256 entries. That is inside the player budget class,
unlike H33's 4096 MACs/sample — but the deque implementation must
reproduce the naive §2.2 definition bit-exactly including ties
(unit-checked, §6; checker illustrates deque≡naive on synthetic
data). **Encode cost:** 7 envelope evaluations (each O(N) via
deques) + least squares per offered leaf plus one exact trial;
archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker constructs a constant-100 history with a single −1000
spike inside the past `W=16` samples and verifies `M[n] = 100`
(the spike, narrower than `W`, is deleted by opening/closing)
while the one-stage min/max midrange of the same window is −450.
This illustrates the spike-deletion property only; it says
nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: Exp-Golomb bits for
(`w_code`, `g_code`) + cascade flags + entropy payload, minus the
incumbent's cascade flags + payload (predictor fields are
identical and cancel; byte-alignment padding charged inside the
exact total-bit comparison). Parameter-bit ceiling
(checker-verified): unsigned Exp-Golomb `w_code ≤ 6` costs ≤ 5
bits; unsigned Exp-Golomb `g_code ≤ 128` costs ≤ 15 bits; total
≤ 20 parameter bits per winning leaf plus the 1 selector bit. No
transmitted tables, menus, or counts beyond §2.5. Admission:
variant wins iff `variant_total_leaf_bits <
incumbent_total_leaf_bits` (selector charged to the file either
way, so against a no-H34 file the variant can lose at most 1 bit
per offered leaf, by construction).

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 10,000 offered leaves ⇒ selector tax 10,000
bits = 1,250 B, i.e. 0.0014% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 20M,
that is 0.0181 bits/offered residual the envelope-centre pull must
save beyond incumbent prediction + cascade pricing, *after*
parameter bits on winning leaves (≤ 20 bits per winning leaf —
small against an ≥8192-sample leaf, but charged exactly).
Dilution is the real tax: if offered leaves are share `s` of the
denominator and only share `w` of offered bytes carries winnable
envelope-centre structure (sustained/clipped/gated content where
overshoot is real), advance needs 0.05%/(`s`·`w`) saving on
winnable bytes: `s = 0.8, w = 0.15` ⇒ 0.417%; `s = 0.8, w = 0.05`
⇒ 1.25%.

## 4. Risks and interactions

(a) **Cascade/LPC/H29 redundancy (modal risk):** OLS LPC plus the
NLMS/sign-sign cascade already chases overshoot adaptively, and
queued H29 (if it advances and lands first) clamps the worst
2-sample overshoots; whatever envelope-centre structure exists may
already be harvested, leaving H34 only selection noise below the
kill gate. H34 must be measured against the incumbent at its queue
position — if H29 is in that incumbent, that is the comparison,
no stacking credit. (b) **Phase blindness:** `M[n]` tracks the
sustained level band, not instantaneous phase; on symmetric tonal
content it sits near the local mean and the pull is toward DC,
which the incumbent already models — the least-squares gain should
then choose near-zero and exact admission refuse, but grid
selection noise over 7 `W` values can still manufacture small
wins (§4j). (c) **Winnable-slice size:** the motivating content
(sustained, clipped, gated, square-ish) may be a small share `w`
of held-out bytes; §3 shows `w = 0.05` needs 1.25% on that slice,
which no queued predictor lane has approached on its slice.
(d) **Grid coarseness:** `W` powers of two only, gain steps of
1/256 capped at 0.5; a true envelope width between grid points is
partially missed — frozen, no post-hoc refinement. (e) **Zero
history (§2.4):** envelope contaminated by the artificial 0 for
the first `2W-1` samples of every frame; long frames mitigate,
short frames are handicapped, and `W=256` pays this on 511
samples. (f) **Frozen incumbent:** predictor coefficients are not
refitted jointly with the pull, so coherence the incumbent already
absorbed cannot be handed back; a joint refit needs its own
preregistration. (g) **Interaction with queue:** H13–H33 change
residuals/entropy pricing on the same leaves; form-2 inheritance
changes leaf costs and the offered set; no stacking in the
falsifier. (h) **Crafted-stream safety:** selector must fail
closed in old decoders; range refusals precede allocation;
per-sample decode work is bounded (amortised O(1), §2), so no
crafted payload forces superlinear decode work; deque state is
bounded by `W ≤ 256` per deque regardless of payload.
(i) **Rounding pin:** `floor_div` in §2.2/§2.3 must match the
implemented convention exactly or encoder/decoder predictions
diverge on negative odd sums — a correctness gate in §6, not a
tuning knob. (j) Exact admission guarantees the measured saving is
≥ −1 bit/offered leaf even for a neutral mechanism (selection
effect over a 7-point grid makes this sharper, not weaker); the
kill threshold, not zero, is therefore the meaningful bar, and
the parameter/per-file/overshoot diagnostics (§2.7) must be
reported so a selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic justification
for different ones: H34's side-info ceiling, ≤20 bits/winning
leaf, is in the same class as H18–H33, and its decode cost is
lower, which argues for keeping — not lowering — the bar a
landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (grid, gain cap/step, offer rule, zero-history rule, rounding
  all frozen); a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.002%…+0.018% of denominator (−1,808…+16,274 B);
**P(advance ≥0.05%) ≈ 2%** — a prior, not a measurement. For: the
two-stage envelope centre is a genuinely unrepresented signal (no
shipped or queued stage computes a sliding min/max functional),
the probe costs two small integers per winning leaf and ~1
MAC/sample decode, exact admission caps loss at 1 bit/offered
leaf, and overshoot on sustained/clipped material is a real,
named incumbent weakness (the same observation that motivates
H29, at wider support). Against: phase blindness (§4b) makes the
centre a crude reference on most tonal content, cascade/H29
redundancy is the modal outcome (§4a), and the winnable slice may
be too small (§4c: 0.417–1.25% needed on it). 2% rather than
higher because the unique margin exists only where sustained-band
structure survives LPC+cascade whitening; rather than lower
because, unlike H33, the mechanism is cheap enough to ship if it
did advance, so the falsifier is worth its queue slot.

**Revisit conditions:** if killed as registered, H34 is closed;
revisit only with (i) a measured overshoot population (§2.7(v)
style diagnostic on real residuals) showing gate-scale energy
outside the envelope band that H29/cascade do not already price,
or (ii) a materially different envelope functional (e.g.
asymmetric opening-only/closing-only pull, or per-sample gain
from a decoder-derivable statistic) under a new preregistration
with its own distinctness check — never by widening the `W` grid,
raising the gain cap, or re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H34 falsifier at its queue position behind H13–H33; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H33 variants beyond whatever is in the incumbent at that
   position. Real licence-verified data only: the frozen held-out
   33 as-is; no synthetic audio, no downloads, no tuning on
   held-out (every parameter above is frozen before the run).
2. Implementation in scratch worktree only: selector +
   envelope-centre pull + syntax exactly as §2, offered leaves
   per §2.1, admission against final incumbent leaf payload, all
   bits charged. Unit checks before any encode: (i) `g_code = 0`
   ⇒ residuals bit-identical to incumbent; deque implementation
   of `o[n]/c[n]` bit-identical to the naive §2.2 definition on
   deterministic pseudo-random and adversarial sequences (ties,
   plateaus, monotone ramps, alternating extremes) for every
   `w_code`; `floor_div` rounding pinned on negative odd sums;
   (ii) round-trip decode SHA-256 equality on synthetic leaves —
   silence, DC, full-scale alternating, impulse train, maximum
   gain `g_code = 128`, `w_code` bounds 0 and 6, zero-history ramp
   over the first 511 samples, no int64 overflow on crafted
   extremes; (iii) selector=0 files byte-identical to incumbent;
   (iv) range-violating payloads refused before allocation; (v)
   old decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, winning (`w_code`, `g_code`) distribution,
   kind/channel win split, total parameter bits, per-file table
   with top-file concentration, 16-bit/24-bit slices, overshoot
   diagnostic §2.7(v), encode/decode wall time. No parameter,
   scope, or threshold changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never restarts
   with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H34 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
