# Wave235 Track2 — H30 preregistration: pole-zero (ARMA) predictor lane

Scratch only (`~/workspace/flitzsound-work/wave235/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H30 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H29 queue.

Family: **predictor structure (whitening-filter shape)** — the
incumbent kind-3 LPC predictor is an all-pole model: its prediction
error filter has zeros only at the origin, so it cannot place a
spectral zero (a notch) at any nonzero frequency. H30 adds a short
transmitted moving-average section: the prediction also subtracts a
fixed linear combination of the leaf's own past primary residuals,
with the autoregressive and moving-average coefficients jointly
fitted at encode time. It is not a transmitted menu/elision variant
(H18–H23), not harmonic generation (H24), not a bitplane scan
reordering (H25), not a decorrelation-coefficient trajectory (H26),
not a zero-run token lane (H27), not a frequency-warped basis (H28),
and not a median clamp (H29).

## 0. Duplication check (H1–H29 + integrated/closed + B/C/D/E)

Sources read/grepped this track (read-only): `wave229–234/track2/
DESIGN.md` (H24–H29 read directly, incl. H29 median-clamped LPC);
repo `docs/FORMAT.md` predictor-kind syntax (kinds 0–7, LPC fields,
adaptive-cascade definition), `docs/CODEC.md` / `docs/EXTREME.md`
B/C/D/E headings and keyword greps below.

Prior lanes: H1 side-info predictive coding, H2 mixture-of-experts,
H3 backward-adaptive LPC, H4 sparse long-lag taps, H5 entropy-state
inheritance, H6 residual conditioning, H7 monotone warp, H8
inter-channel delay, H9 exact patterns (killed), H10 IRLS LPC, H11
arithmetic tail truncation (killed), H12 lag-windowed LPC (killed),
H13 nonlinear sign/envelope taps, H14 time-reversed leaf, H15 fused
sign pass, H16 frozen population priors, H17 nibble-symbol
arithmetic, H18 transmitted mixer-weight menu, H19 transmitted
residual intercept, H20 transmitted cascade stage-order permutation,
H21 transmitted bitplane adaptation-rate menu, H22 transmitted
context-granularity menu, H23 per-group max-plane elision, H24
cross-band nonlinear (harmonic-generation) correction, H25
two-phase significance/refinement bitplane scan, H26 continuous
decorrelation-coefficient trajectory k(t), H27 zero-run token
entropy lane, H28 frequency-warped LPC predictor lane, H29
median-clamped LPC predictor lane.

Candidate families considered first and rejected as already covered
(verified in repo docs this track): LPC coefficient trajectory =
C1 coefficient-trajectory LPC (prototyped, below gate); reversible
lapped transform / integer MDCT = C9 (closed/queued, patent-flagged);
even/odd polyphase prediction = E4 polyphase interleaved predictors;
reflection-coefficient (PARCOR) LPC coding = ALS PARCOR, explicitly
not to be adopted as a package in EXTREME.md. None of those four is
re-registered.

Keyword grep (verified by `check_wave235_track2.py`, novelty globs
bounded to waves ≤234 so later waves cannot rot the check):
"pole-zero predictor", "ARMA predictor", "moving-average taps",
"spectral-zero" — no hit in prior `wave*/track2/*.md` (≤wave234) or
repo `docs/CODEC.md` / `EXTREME.md` / `FORMAT.md` / `NEURAL.md`.

Adjacent recorded items, distinguished honestly:

- **NLMS/sign-sign adaptive cascade (integrated) — the closest
  neighbour, stated plainly:** each cascade stage is a
  backward-adaptive FIR over its own past input residuals, weights
  `w[0..order-1]` all zero at leaf start (FORMAT.md), adapting
  causally with a step-size rule, never transmitted, and fitted
  *after* the LPC coefficients are frozen. H30's moving-average taps
  read the same signal (past primary residuals) — that much is not
  new. What is new is the combination: taps are forward-transmitted,
  active at full strength from the first predicted sample, and
  *jointly* fitted with the autoregressive coefficients as one
  pole-zero model (§2.5), so the autoregressive part is free to move
  off the all-pole optimum. Whether that combination beats what the
  cascade already harvests adaptively is exactly the falsifier
  question, and §4b/§5 price the redundancy risk as modal.
- **E8 rounding error-feedback state (proposed):** feeds back the
  sub-LSB fractional rounding error of the integer predictor, one
  charged strength parameter. H30 feeds back the full integer
  primary residual through up to four fitted taps; different signal
  (magnitude ~ residual, not <1 LSB), different parameterisation.
- **H3 backward-adaptive LPC / H20 stage-order permutation:** H3
  adapts autoregressive coefficients causally and transmits nothing;
  H20 reorders existing cascade stages. H30 transmits fixed taps and
  reorders nothing; the cascade still runs behind it unchanged.
- **H13 sign/envelope taps / D3 quadratic Volterra / H24 harmonic
  generation:** nonlinear functions of past samples. H30 is linear
  in past samples *and* past residuals; no nonlinear term.
- **Pitch/cross/template/synth kinds 4–7, E3 sparse long tap, D5/D6/
  D7 long-lag structures:** taps on past *samples* (same stream at a
  lag, other channel, template). H30's extra taps are on past
  *residuals* of the same leaf at lags 1–4 only. Kinds 4–7 leaves
  are not offered (§2.1). **D1 non-causal FIR (rejected below kill
  gate):** H30 is strictly causal — only `x[n-1-i]` and `r[n-1-j]`,
  all before `n`. **Pooled/component (closed negative):** no
  sharing across leaves, tracks, or pool; every tap is per-leaf and
  charged. **H18–H22 menus:** no index into a frozen menu; the taps
  themselves are transmitted and charged (§3).
- **H28 frequency-warped LPC / H29 median clamp:** H28 changes the
  autoregressive basis, H29 post-processes the scalar prediction.
  H30 keeps the unit-delay autoregressive basis and adds a second,
  residual-domain section to the filter.

## 1. Observation

An all-pole predictor whitens by placing poles; a spectrum with a
genuine zero — a notch from comb-like room/microphone geometry,
stereo-side cancellation structure, sample-rate-conversion kernels,
or a mastering EQ cut — can only be approximated by high-order
all-pole fits that ring around the notch, leaving correlated
residual structure at the notch frequency. A pole-zero model places
the zero directly with a few moving-average taps. The honest
counter-force is redundancy: the adaptive cascade behind the LPC
stage already fits an FIR over past residuals online, so part of
the notch structure may already be harvested by the time residuals
are entropy-coded, and the transmitted taps must additionally pay
their own Exp-Golomb bits (§3) before any saving counts. Whether
joint pole-zero fitting wins enough, on enough denominator bytes,
after the cascade and after tap bits, is unmeasured; no pole-zero
predictor trial exists in the docs.

## 2. H30 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves whose final incumbent
   predictor kind is 3 (LPC) with order ≥ 1. Kind 4/5/6/7 leaves,
   fixed/constant/verbatim, and kind-3 order-0 coefficient-
   inheritance leaves pay nothing and are not offered. Offered-leaf
   count, offered residual count, and offered byte share `s` are
   reported as part of the result.
2. **Prediction (frozen, exact integer spec):** with `x` the
   wasted-bit-shifted stream values the incumbent LPC sees, `p` the
   incumbent order, `shift` the incumbent shift (8–20), `a_i` the
   jointly refitted autoregressive coefficients on the incumbent
   grid, `q = min(4, p)` moving-average taps `c_j` on a fixed
   1/256 grid, all arithmetic in int64:
   `pred[n] = floor((sum_i a_i·x[n-1-i]`
   `                 − 2^(shift-8) · sum_j c_j·r[n-1-j]`
   `                 + 2^(shift-1)) / 2^shift)`,
   `r[n] = x[n] − pred[n]`, fed to the cascade/entropy exactly as
   the incumbent primary residual is. With all `c_j = 0` and
   `a_i` = incumbent coefficients this is bit-identical to the
   incumbent prediction (unit-checked in the falsifier, §6).
3. **History / warm-up (frozen):** autoregressive history and
   warm-up count are exactly the incumbent rule (`need = p`); no
   extra warm-up samples. Residual history `r[k]` for `k` before
   the leaf's first predicted sample is defined as 0 (encoder and
   decoder identically), so the moving-average section ramps in
   over the first `q` predicted samples — a stated handicap,
   charged naturally inside the exact comparison. No state crosses
   leaf or frame boundaries (not H5); frame independence and
   seeking are intact.
4. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = incumbent kind-3 fields in unchanged form (`u6`
   order 1–32, `u5` shift 8–20, signed Exp-Golomb `a_i` under the
   incumbent L1 bound `sum |a_i| <= min(64·2^shift, 2^22)`), then
   `q = min(4, p)` signed Exp-Golomb `c_j` (q itself is derived
   from `p`, not transmitted) under the new bound
   `sum |c_j| <= 128`, then the incumbent kinds-2–7 NLMS/cascade
   flags and entropy header, with prediction per §2.2. No other new
   syntax: no q field, no moving-average shift field, no per-sample
   flag. If ever landed: new must-understand selector value, old
   decoders must refuse (verify, not assume); checkpoint manifest
   must bind the trial flag.
5. **Encoder search (frozen):** exactly one candidate per offered
   leaf, produced by extended least squares in float64: initialise
   `a` = incumbent coefficients dequantised, `c = 0`; repeat
   exactly 16 iterations of (i) recompute residuals `r` over the
   leaf with current `(a, c)`, (ii) least-squares regress `x[n]` on
   `[x[n-1..n-p], −r[n-1..n-q]]` over predicted samples with ridge
   `1e-6 · trace/p` on the normal equations. Then quantise once:
   `a_i` rounded to the incumbent `2^shift` grid, `c_j` rounded to
   the 1/256 grid; **no** re-iteration after quantisation, no q
   search, no shift/order search, no second candidate. If the fit
   is non-finite or either L1 bound (§2.4) is violated after
   quantisation, the candidate is absent (selector 0) and counted —
   no clipping rescue. Cascade configuration and entropy method are
   re-trialled by exact size over the incumbent portfolio
   (encoder-only cost), not inherited blindly. Admission by the
   rule above. No parameter may change after seeing any partial
   number.

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; `pred[n]` derives from already-decoded samples,
already-computed residuals, and transmitted coefficients, so
encoder and decoder predictions are bit-identical by construction.
Overflow: `sum |c_j| <= 128` caps the moving-average gain at 0.5, so
with `|x| <= X` and the incumbent autoregressive L1 bound,
`sup|r| <= 130·X + 2` (from `sup|r| <= X + 64·X + 0.5·sup|r| + 1`),
inside int64 for any legal stream width; the falsifier must still
assert no overflow on crafted extremes (§6). Crafted-stream surface
is the selector bit plus incumbent refusals and the `sum |c_j|`
refusal, fail-closed before allocation. **Decode cost:** O(q) ≤ 4
extra multiply-adds per sample over incumbent LPC + cascade; O(q)
extra state. **Encode cost:** 16 least-squares iterations plus one
exact trial (cascade + entropy portfolio) per offered leaf;
archival-only, wall time reported, not gated.

**Diagnostic controls (frozen, reported, not gated):** (i)
moving-average strength `sum |c_j| / 256` distribution on winning
leaves, so a win with near-zero taps (selection noise / pure
autoregressive refit) is visible; (ii) win-rate and saving split by
incumbent order and by q; (iii) 16-bit/24-bit slices; (iv) total
`c_j` bits charged and extended-least-squares rejection count.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: `a_i` Exp-Golomb bits (refit
values, may differ in length from incumbent) + `c_j` Exp-Golomb
bits + cascade flags + entropy payload, minus the incumbent's
coefficient bits + cascade flags + payload (order/shift fields are
identical and cancel; byte-alignment padding charged inside the
exact total-bit comparison). Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H30 file the variant
can lose at most 1 bit per offered leaf, by construction). No
transmitted tables, menus, parameters, or counts beyond §2.4.

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 20,000 offered leaves ⇒ selector tax 20,000 bits
= 2,500 B, i.e. 0.0028% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 40M, that
is 0.0090 bits/offered residual the pole-zero model must save beyond
incumbent LPC + cascade pricing. The tap bits are the real tax:
5,000 winning leaves × 4 taps × 9 bits/tap = 180,000 bits
= 22,500 B that gross saving must first repay. Dilution: if offered
leaves are share `s` of the denominator, advance needs 0.05%/`s`
saving on offered bytes: `s = 0.5` ⇒ 0.10%, `s = 0.25` ⇒ 0.20%.

## 4. Risks and interactions

(a) **Cascade redundancy (modal risk):** the NLMS/sign-sign cascade
already fits an adaptive FIR over past residuals behind every LPC
leaf; if it harvests notch structure within a few dozen samples,
the transmitted taps only win the leaf head and the joint-refit
margin, which §3 shows must also repay ~22,500 B of tap bits at
illustrative scale. (b) **Tap-bit tax on short leaves:** four
Exp-Golomb taps are a fixed per-winning-leaf cost; on short leaves
the exact admission simply rejects, shrinking effective `s` to
long leaves. (c) **Fitting fragility:** extended least squares is
non-convex; 16 frozen iterations from the incumbent start can land
in a worse local optimum than the incumbent, and quantise-once
(§2.5) can spoil a good float fit. Both are deliberate falsifier
handicaps: a kill closes H30 *as registered*, and a better fitter
would need its own preregistration, not a post-hoc rescue.
(d) **Zero-init residual history (§2.3):** the moving-average
section is inactive-to-partial for the first `q` predicted samples
of every leaf, exactly where the cascade is also cold; no warm-up
extension is bought to fix this. (e) **Bound cap:** `sum |c_j| <=
128` (gain ≤ 0.5) excludes deep-notch fits whose true taps exceed
it; those leaves are rejected, not clipped (§2.5), and the
rejection count is reported so the cap's bite is visible.
(f) **Interaction with queue:** H13–H29 change residuals/entropy
pricing on the same leaves; H30 must be measured against the
incumbent at its queue position, not stacked silently onto earlier
wins. Form-2 inheritance changes leaf costs and the offered set; no
stacking in the falsifier. (g) **Crafted-stream safety:** selector
must fail closed in old decoders; incumbent order/shift/L1 and new
`sum |c_j|` refusals precede allocation; per-sample work is O(q)
with bounded int64 values (§2), so no crafted payload forces
superlinear decode work or residual blow-up. (h) Exact admission
guarantees the measured saving is ≥ −1 bit/offered leaf even for a
neutral mechanism (selection effect); the kill threshold, not zero,
is therefore the meaningful bar, and the tap-strength/order win
splits (§2 diagnostics) must be reported so a selection-only,
refit-only, or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (q rule, grids, bounds, iteration count, offer rule, zero-init
  history all frozen); a deeper variant needs a new
  preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.003%…+0.045% of denominator (−2,712…+40,685 B);
**P(advance ≥0.05%) ≈ 4%.** For: pole-zero is a genuinely different
whitening-filter shape — no shipped or queued stage can place a
spectral zero, taps are active from the first predicted sample
where the cascade is still cold, and the joint refit frees the
autoregressive part from compensating for notches; exact admission
caps loss at 1 bit/offered leaf; decode cost is O(q) ≤ 4. Against:
the cascade plausibly harvests most residual-domain structure
already (§4a, the calibration that matters — adjacent
residual-domain mechanisms D9/E8-family and the cascade's own
measured wins say this signal is already worked); tap bits tax
every winning leaf (§3); q ≤ 4 and the gain cap exclude the deepest
notches; and the frozen fitter is deliberately handicapped (§4c).
4% rather than higher because the mechanism's unique margin is only
the joint-fit-plus-cold-start slice of a signal the incumbent
already reads, not a new signal.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H30 falsifier at its queue position behind H13–H29; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H29 variants. Real licence-verified data only: the frozen
   held-out 33 as-is; no synthetic audio, no downloads, no tuning
   on held-out (every parameter above is frozen before the run).
2. Implementation in scratch worktree only: selector + pole-zero
   prediction + syntax exactly as §2, offered leaves per §2.1,
   admission against final incumbent leaf payload, all bits charged.
   Unit checks before any encode: (i) all `c_j = 0` with incumbent
   `a_i` ⇒ residuals bit-identical to incumbent; zero-init history
   ramp over first `q` samples matches spec on a hand-computed
   leaf; (ii) round-trip decode SHA-256 equality on synthetic
   leaves — silence, DC, full-scale alternating, impulse train,
   maximum-gain taps `sum |c_j| = 128`, no int64 overflow and
   `|r| <= 130·X + 2` on crafted extremes; (iii) selector=0 files
   byte-identical to incumbent; (iv) incumbent order/shift/L1- and
   `sum |c_j|`-violating payloads refused before allocation;
   (v) old decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206 gates,
   offered-leaf count, offered residual count, offered share `s`,
   win-rate, tap-strength distribution, order/q win split, total
   `c_j` bits, fit rejection count, per-file table, 16-bit/24-bit
   slices, encode/decode wall time. No parameter, scope, or
   threshold changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never restarts
   with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H30 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
