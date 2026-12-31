# Wave229 Track2 — H24 preregistration: cross-band nonlinear (harmonic-generation) correction lane

Scratch only (`~/workspace/flitzsound-work/wave229/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured.** Written before any H24 measurement. Gated: falsifier runs
only post-form-2 / as coordinator orders, behind the H13–H23 queue.

Family steer compliance: this is a **residual-modelling / nonlinear
predictor-structure** mechanism. It is not a per-leaf menu, not a
granularity/context/elision variant, and not an entropy-coder retune:
it adds a new decoder-derivable input signal (nonlinear functions of a
lowpass state of the same stream) to the predictor, a signal no
shipped stage reads.

## 0. Duplication check (H1–H23 + integrated/closed + B/C/D/E)

From `wave220–228/track2/*.md` titles/§0 lists read directly and repo
docs B/C/D/E brainstorm headings (read-only grep at `ed230ad`):
H1 side-info predictive coding, H2 mixture-of-experts, H3
backward-adaptive LPC, H4 sparse long-lag taps, H5 entropy-state
inheritance, H6 residual conditioning, H7 monotone warp, H8
inter-channel delay, H9 exact patterns (killed), H10 IRLS LPC, H11
arithmetic tail truncation (killed), H12 lag-windowed LPC (killed),
H13 nonlinear sign/envelope taps, H14 time-reversed leaf, H15 fused
sign pass, H16 frozen population priors, H17 nibble-symbol
arithmetic, H18 transmitted mixer-weight menu, H19 transmitted
residual intercept, H20 transmitted cascade stage-order permutation,
H21 transmitted bitplane adaptation-rate menu, H22 transmitted
context-granularity menu, H23 per-group max-plane elision.
Integrated/closed: OLS LPC + DDS, stereo decorrelation, cross-channel
FIR (kind 5), NLMS/sign-sign cascade, pitch+LPC, wasted-bits,
Rice/partitioned Rice, enhanced bitplane ICM/ISSE/local-max/cross,
Mode-3/h48, B12 section-copy, C4/C5/C8, D4 parity, pooled/component
(closed negative), D1 non-causal FIR (rejected below kill gate),
per-segment rotation (negative), B10 CTW (below gate), B7
interpolation / C9 lapped transform / E4 polyphase (closed or queued
ahead in their own forms).

**Ancestry, stated plainly:** the idea family was brainstormed once as
**C10 "Cross-band prediction (high band from low band)"**
(`docs/EXTREME.md:1179`) and never prototyped: grep at `ed230ad` finds
C10 only at that heading and in D3's distinctness line
(`docs/EXTREME.md:1538`); no C10 result, code, or prior track2
preregistration exists (verified by `check_wave229_track2.py`, novelty
globs scoped to waves ≤228 so later waves cannot rot the check). H24
is the first frozen, falsifiable form. Keyword grep:
"harmonic-generation correction", "lowpass-state" — no hit in prior
`wave*/track2/*.md` (≤wave228) or repo `docs/*.md`.

Adjacent recorded items, distinguished honestly:

- **Not a transmitted-menu variant (H18–H22) and not elision (H23):**
  H24 transmits no index into a frozen menu, retunes no entropy
  parameter (weights, intercept, stage order, adaptation rate, context
  keys, coded-bit set all stay incumbent), and removes no bits from
  the stream. It changes the *predictor input*: a correction term
  computed from nonlinear functions of a causal lowpass state, with
  eight transmitted coefficients fitted per leaf. The menu series
  re-prices a fixed residual sequence; H24 produces a different
  residual sequence.
- **D3 quadratic Volterra (below gate, admitted −0.008% total in
  screening):** D3's features are squares/products of the last ~4
  *full-band* samples — memory 4 samples, high band included. H24's
  features are squares/cubes/products of a *lowpass state* (one-pole,
  time constant ≈7.5 samples, §2) sampled at delays 1/2/4/8, so the
  effective memory is tens of samples and the high band is excluded
  by construction. That is exactly the C10-vs-D3 distinction recorded
  in EXTREME.md. D3's magnitude is H24's main calibration against
  optimism (§5), not a measurement of H24.
- **H13 sign/envelope taps:** H13 adds `Σ s_j·sign(x[t−j])` — a
  bounded, amplitude-free function of full-band history. H24's
  correction is amplitude-quadratic/cubic in the lowpass state and
  can represent harmonic generation (a fundamental at f producing
  deterministic content at 2f/3f through even/odd nonlinearities),
  which sign taps cannot express at any coefficient values.
- **Pitch+LPC / D5 multi-pitch / D6 comb:** these copy waveform at a
  period lag; they capture harmonic structure only insofar as the
  signal is periodic at one lag. H24 is a memoryless-nonlinearity
  model: it applies when the high band is a distorted function of the
  low band even under pitch drift or polyphony where no single lag
  is exact. Conversely it cannot copy a waveform; the mechanisms are
  not substitutes.
- **Kind-5 cross-channel FIR / D1 / rotation / H8:** all cross-stream
  or stereo-geometry mechanisms, all measured negative or below gate
  in their forms. H24 is same-stream, per-stream independent, and
  applies to mono. **C5 joint stereo pair / cross contexts** are
  entropy-domain same-sample conditioning; H24 is predictor-domain.
  **B10 CTW, H17 nibble, H15 sign pass, H16 priors** change how
  residuals are priced; H24 changes the residuals. **Mode-3/h48**
  models residual *probability* from decoder-causal features; H24
  subtracts a fitted deterministic correction before the cascade, so
  a winning H24 leaf's residuals are smaller for every downstream
  coder, including Rice. **Kind-6 MDL synth** fits oscillator
  partials; H24 fits no frequencies. **Pooled/component** closed
  negative and untouched.

## 1. Observation

Distortion, tape saturation, exciters, amp modelling and much
electronic production generate high-band content as a nonlinear
function of the low band: if the low band carries a fundamental, even
nonlinearities produce its second harmonic, odd nonlinearities its
third, with phase locked to the fundamental. Every shipped predictor
stage is linear in past samples (OLS LPC, cross-FIR, pitch gain) or
sign-only (sign-sign cascade, H13 taps if landed), and every entropy
stage only prices the resulting residual. A linear predictor can
represent a harmonic only by exploiting periodicity (pitch lag, or
LPC poles at the harmonic frequency fitted per leaf); when pitch
drifts, vibrato/wow is present, or several fundamentals sound at
once, no single linear model is exact, while the generating
nonlinearity is still a fixed function of the lowpass state. Whether
that structure survives the shipped cascade + Mode-3 pricing at
≥0.05% whole-file is unmeasured; C10 was never prototyped.

## 2. H24 mechanism (frozen as preregistered)

Per leaf offered the variant, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals; the
D1 lesson — admission against a pre-final incumbent does not imply
file-level monotonicity). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** final incumbent predictor kind in
   {3 LPC, 4 pitch+LPC, 5 cross-channel FIR+LPC, 7 bar-template+LPC},
   length `n >= 2048` samples, any stream (mono included). Constant/
   verbatim/fixed/synth leaves are not offered and pay nothing.
2. **Lowpass state (frozen, decoder-derivable):** per stream, per
   frame, `l[0] = 0`; before decoding stream sample `x[n]` the state
   is `l[n]`, updated as `l[n+1] = l[n] + floor((x[n] − l[n]) / 8)`
   (one-pole, time constant `−1/ln(7/8) ≈ 7.49` samples). The state
   depends only on decoded stream samples within the frame — not on
   leaf boundaries, predictor kinds, or portfolio choices — so frame
   independence and seeking are preserved. Decoder keeps a ring of
   the last 8 `l` values.
3. **Features (frozen, 8):** with `E` = effective stream bit width
   from the frame header, `s = max(0, E − 12)`, and
   `u_d[n] = floor(l[n+1−d] / 2^s)` for `d ∈ {1,2,4,8}` (`l[k] = 0`
   for `k <= 0`), so `|u_d| <= 2048` for any legal `E`:
   `f = [u_1², u_2², u_4², u_8², floor(u_1³/4096), floor(u_4³/4096),
   u_1·u_2, u_1·u_4]`. No other features; no feature subset choice,
   no transmitted pole/shift/scale.
4. **Correction (frozen):** `corr[n] = floor((Σ_i c_i·f_i[n] + 2048)
   / 4096)`, coefficients `c_i` transmitted as signed Exp-Golomb
   `se(c_i)` (FORMAT.md mapping). Decoder must refuse
   `Σ|c_i| > 8192` (crafted-stream bound, §3). Primary residual
   `e[n] = x[n] − pred_incumbent[n] − corr[n]`, where
   `pred_incumbent` is exactly the incumbent leaf's predictor
   (same kind, order, coefficients, pitch/cross/template fields);
   the NLMS/sign-sign cascade flags and the entropy method/mode are
   exactly the final incumbent leaf's, applied to `e`. LPC
   coefficients are **not** jointly refit under this registration
   (that confounds H24 with coefficient re-optimisation; a joint
   refit is a different hypothesis).
5. **Encoder fit (frozen for the falsifier):** ordinary least squares
   of the incumbent primary residuals on `f_i` over the leaf,
   coefficients rounded to nearest integer, then clipped into the
   `Σ|c_i| <= 8192` bound; singular system ⇒ all-zero coefficients.
   No search over feature sets, delays, pole, or shift after seeing
   any stage-A number; any such variant needs a new preregistration.
6. **Syntax:** 1 selector bit per offered leaf, charged even when the
   incumbent wins. Selector 0 = incumbent payload unchanged.
   Selector 1 = incumbent payload structure with the 8 `se(c_i)`
   inserted before the residual payload and residuals computed as in
   (4). No other syntax. If ever landed: new must-understand selector
   value, old decoders must refuse (verify, not assume); checkpoint
   manifest must bind the trial flag.

**Decoder determinism:** integer-only; `l`, `u_d`, `f_i`, `corr` are
exact integer functions of already-decoded stream samples and the
transmitted `c_i`; floor divisions are mathematical floor (negative
operands included), specified here so C++/Python/ARM implementations
cannot diverge on shift-of-negative semantics. No floating point, no
extra buffering beyond the 8-value `l` ring, CRC-32C/SHA-256
verify-by-readback unchanged. **Decode cost:** 8 MAC + ~6 multiplies
for features + one LP update per sample on winning leaves only;
0 elsewhere. **Encode cost:** one OLS fit (8×8 normal equations over
the leaf) plus one exact cascade+entropy re-trial per offered leaf;
archival-only, wall time reported, not gated.

## 3. Exact side-info accounting

Per offered leaf: 1 bit (selector). Per winning leaf additionally
`Σ_i se_len(c_i)` bits, where `se_len(d) = 2·floor(log2(n+1)) + 1`,
`n = 2|d| − (d > 0)` (0→1 bit, ±1→3, ±41→13). Nothing else is
transmitted: pole, delays, feature set, shift 12 and scale `s` are
frozen/header-derived. Admission comparison, all bits charged:
variant wins iff `variant_residual_bits + Σ_i se_len(c_i) <
incumbent_residual_bits` (all other leaf fields identical; the
selector bit is charged to the file either way, so the variant can
lose at most 1 bit per offered leaf against a no-H24 file, by
construction). Overflow: `|u_d| <= 2048` ⇒ `|f_i| <= 2048² =
4,194,304` (cube terms `<= 2048³/4096 = 2,097,152`); with the refusal
bound `Σ|c_i| <= 8192`, `|Σ c_i·f_i| <= 8192 × 4,194,304 = 2^35`,
`|corr| <= 2^35 / 4096 = 2^23 = 8,388,608` — int64-safe with wide
margin, residual stays in int32 range for legal stream widths.

Illustrative (arithmetic verified by checker; leaf counts **not**
asserted): mean `se_len(c_i) = 12` bits ⇒ winning charge
`1 + 8×12 = 97` bits/leaf. Break-even residual saving is therefore
97 bits: `97/8192 ≈ 0.01184` bits/sample on an 8192-sample leaf,
`97/2048 ≈ 0.04736` bits/sample at the 2048 minimum length — the
reason for the length floor. Reaching advance on the §5 denominator
requires gross (pre-charge) saving `>= 45,206 B + (total charged
bits)/8 B`. The falsifier must report offered/winning leaf counts
`L`/`W`, total charged bits, `se_len` histogram, coefficient
magnitude distribution, win split by incumbent kind and by
material slice (electronic/rock/distorted vs classical/ambient —
§1 predicts concentration in the former; uniform wins would
indicate an artefact, a different hypothesis), and the addressable
share `s` (fraction of incumbent bytes in offered leaves), since
excluded leaves dilute H24: within-offered saving needed for 0.05%
overall is `0.05%/s` (0.10% at `s=0.5`, 0.20% at `s=0.25`).

## 4. Evaluation protocol (post-form-2 / scratch; no encode now)

Real licence-verified data only; no synthetic scoring; **no tuning on
held-out** (pole, delays, features, shift, offer rule frozen above).

- **Stage A (exact, gating):** corpus-449 validation-87 excerpts,
  effort 8, incumbent binary vs H24-flag binary, same build except
  flag. Flag-off total `D` and scaled gate integers (kill
  `floor(0.0002·D)`, advance `ceil(0.0005·D)`) published **before**
  the flag-on total is read. Frozen-33 and heldout-118 untouched in
  stage A. No parameter change after seeing stage-A numbers.
- **Stage B (only if A advances):** one-shot frozen held-out-33 e8,
  same binary/flags; gates in §5 apply exactly.
- **Mandatory reporting:** per-slice (16/24-bit, mono/stereo,
  incumbent kind 3/4/5/7, material class, leaf-length band) deltas,
  `L`/`W`/`s`, charged-bit total, `se_len` histogram, encode/decode
  wall time, byte-identical decode SHA-256 verification of every
  output. **Vetoes regardless of total:** any single track >50% of
  saving; any decode SHA-256 mismatch; charging audit failure.
  No proxy (Rice-only, ideal-bits, residual-variance) may kill or
  advance H24: the gate reads exact admitted file bytes only. D3's
  screening numbers are calibration context, not a proxy gate.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil). Advance authorises only stage B / a landing
  proposal, not a gain claim beyond the measured population.
- Between: undecided, queue behind form-2/ai449/D7+D4 and H13–H23
  falsifiers as coordinator orders; no re-look with retuned pole,
  delays, or features under this registration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.01%…+0.03% of denominator (−9,041…+27,124 B); **P(advance
≥0.05%) ≈ 5%.** For: the generating-nonlinearity structure is real
in distorted/electronic material and no shipped stage can express it;
exact admission caps loss at 1 bit/offered leaf; the correction
shrinks residuals for every downstream coder, so wins are not
hostage to one entropy mode. Against: the nearest measured cousin,
D3 full-band Volterra, admitted only −0.008% in screening against a
weaker baseline, and the shipped cascade + Mode-3/h48 stack absorbs
part of any residual structure D3-style features expose; pitch+LPC
already captures harmonic content on the periodic material where it
is strongest; ~97 bits/leaf coefficient tax needs ≈0.012–0.047
bits/sample of true residual saving on winning leaves; excluded
leaf kinds and short leaves dilute via `s`. Worth registering
because C10 is a genuinely unpriced predictor geometry — the only
B/C/D/E nonlinear-prediction family never prototyped — and the
falsifier is one flag with no proxy; but nobody should expect 0.05%.

## 6. Risks, falsification, revisit conditions

What would falsify H24 as registered: (a) stage-A saving at or below
the scaled kill gate — the mechanism, at this frozen geometry, does
not pay against the shipped stack; (b) wins distributed uniformly
across material classes with no concentration in
electronic/rock/distorted slices — the §1 harmonic-generation story
is wrong even if the aggregate is positive, and the result must be
reported as an unexplained artefact, not as H24 confirming; (c)
fitted coefficients concentrated near zero / `se_len` histogram
dominated by 1–3-bit values with wins explained by selector-level
noise; (d) any veto in §4 fires. Risks: cascade absorption (modal),
coefficient tax on short leaves, LP pole mismatched to material
whose fundamental sits above the lowpass band, crafted-stream safety
(`Σ|c_i|` bound and `se` overlong codes must fail closed; correction
must not leak into non-offered kinds sharing predictor helpers —
leakage is a finding against H24 as registered, not licence to widen
scope).

Revisit only if: (a) H13 lands (new incumbent, re-register — sign
taps and H24 interact); (b) stage-A slice data shows
mechanism-shaped concentration but coefficient-tax-bound totals,
motivating a separate preregistration for delta/inherited
coefficients, not a retune of H24; (c) a corpus with materially more
distorted/electronic share is frozen. Joint LPC refit, other poles/
delays/feature sets, per-band entropy contexts, and cross-stream
lowpass features are different hypotheses needing new
preregistrations. AI Mode-3/h48 and pool/component status unchanged;
nothing implemented under freeze F.
