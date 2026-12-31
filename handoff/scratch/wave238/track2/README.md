# Wave238 Track2 — H33 preregistration: fractional-difference hyperbolic-tap predictor lane

Scratch only (`~/workspace/flitzsound-work/wave238/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H33 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H32 queue.

Family: **long-memory prediction with a hyperbolic-tap kernel** — one
transmitted shape parameter `d` generates a dense, strictly causal
correction basis whose tap weights decay as a power law
(`w_k ~ k^(-d-1)`, lags 1..4096), i.e. the predictor half of a
fractional-difference (Grunwald-Letnikov) operator `(1-B)^d`. Every
shipped or queued same-stream mechanism has either finite support
(LPC taps, pitch/template lag, H4 sparse taps, H28 warped-LPC basis,
H30 ARMA MA taps on past residuals), exponential decay (any rational/
pole section, leaky states), adaptive free weights (NLMS/sign-sign
cascade, orders to 1024), or a moving geometry (H32 modulated delay).
None prices a *dense hyperbolic tail*: weight mass spread over
thousands of lags with no characteristic timescale, controlled by a
single shape parameter and charged as two small integers per winning
leaf. H33 adds one transmitted gain on that basis, exact-admitted
against the final incumbent leaf. It is not a transmitted
menu/elision variant (H18–H23), not harmonic generation (H24), not a
bitplane scan reordering (H25), not a decorrelation trajectory
(H26), not a zero-run token lane (H27), not a frequency-warped basis
(H28), not a median clamp (H29), not a pole-zero/ARMA section (H30),
not a quadrature cross-channel basis (H31), and not a modulated
delay (H32).

## 0. Duplication check (H1–H32 + integrated/closed negatives)

Dedup method (light grep, this track): `supervision.log` H-number
mentions (waves 211–237) plus the round-7 report
(`wave211/track5/REPORT.md`, source of H1–H9 names, which the log
only cites as a range), plus keyword grep over prior
`wave*/track2/*.md` (waves 200–237, bounded so later waves cannot
rot the check) and repo `docs/*.md`. Lane names extracted:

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

Keyword grep (verified by `check_wave238_track2.py`, bounded to
prior `wave*/track2/*.md` waves ≤237 plus repo `docs/*.md`):
"fractional-difference", "hyperbolic-tap", "grunwald" — no hit in
any prior track2 markdown or repo doc. (Generic "long-memory" does
occur — sparse/strided sign-sign geometry and pitch-comb teeth in
`docs/CODEC.md`/`docs/EXTREME.md`, and cascade-dilution remarks in
the H28 design; none is a fractional-difference kernel. H33 is
registered on the kernel shape, not on the words "long memory".)

Adjacent recorded items, distinguished honestly:

- **NLMS/sign-sign cascade + sparse/strided long-memory sign-sign
  (shipped / closed negative):** adaptive free weights over residual
  history, dense orders to 1024, sparse/strided variants measured
  net-negative and closed. H33's weights are *fixed by one shape
  parameter*, non-adaptive, over the sample stream (not residuals),
  dense to lag 4096. Whether the cascade already harvests the
  hyperbolic tail is the modal falsifier risk (§4), not a
  duplication: no cascade stage can represent a fixed power-law
  kernel it was never given, and its adaptation noise is exactly
  what a 2-parameter fixed kernel avoids paying.
- **H4 sparse long-lag taps:** free coefficients at ≤16 chosen
  fixed lags. Tiling a hyperbolic tail with free taps costs one
  transmitted coefficient per tile and still truncates between
  tiles; H33 spends one shape integer for all 4096 taps.
- **H28 warped LPC / H30 ARMA:** finite tap sets in a warped basis /
  finite MA section on residuals; both have exponential-or-finite
  impulse responses. A fractional kernel has no finite rational
  representation — that non-rationality is the lane.
- **H3 backward-adaptive LPC:** coefficients move over time; H33's
  kernel is time-invariant within the leaf. **H32:** the lag moves;
  H33 reads all lags at once with fixed weights. **H26 k(t):** a
  mixing coefficient moves; nothing moves in H33.
- **D1 non-causal FIR (rejected below kill gate, −0.0132%
  whole-file):** free taps including future samples. H33 reads only
  `x[n-k]`, k ≥ 1 (§2), strictly causal, no free tap vector. D1's
  rejection is the calibration warning that extra predictor
  structure beyond the incumbent has failed its gate before, and
  its admission lesson (against the *final* incumbent, after
  winner-only finals) is adopted in §2.
- **Pooled/component (closed negative, charged negative through
  N=141):** no sharing across leaves/tracks, no dictionary, no
  template library; parameters are per-leaf and charged, basis is
  the leaf's own decoded history. **Standalone MLP/GRU/CTW/fractal/
  companding, stereo rotation, per-segment decorrelation switching,
  interchannel delay, multi-tap pitch, adaptation persistence,
  coefficient coordinate-descent refinement (all recorded
  negatives):** no learned model, no context tree, no warp, no
  rotation, no cross-channel term, no state carried across leaves.
  **h64 (failed guarded gate, mlp48 kept):** no neural component.
  **H18–H22 menus:** parameters themselves are transmitted (§3),
  no index into a frozen menu (the encoder grid in §2.6 is
  encoder-only; the decoder accepts any in-range transmitted
  values).

Incumbent grounding (skimmed this track, `docs/CODEC.md`): OLS LPC,
backward-adaptive NLMS/sign-sign cascade, generalized joint stereo
with cross-FIR, pitch/long-term prediction, wasted-bits, Rice +
bitplane entropy (ICM/ISSE/local-max/cross stack, Mode-3/mlp48
union), exact-size portfolio admission with header bits included.
H33 is one more exact-admission candidate inside that portfolio
discipline; it changes neither entropy coding nor segmentation.

## 1. Observation

Produced music is full of processes with no single decay timescale:
reverb tails, room modes at many frequencies, sustained pads,
tape/console saturation memory, ensemble smearing. Their
autocorrelation tails are heavier than any finite LPC order or
exponential section represents, which is precisely the regime
fractional-difference models were built for in time-series work.
The incumbent reaches that tail only through the adaptive cascade
(free sign/NLMS weights, adaptation noise, support ≤1024) or not
at all. A fixed hyperbolic kernel is the cheapest possible probe:
two small transmitted integers per winning leaf, exact admission
capping the loss. The honest counter-forces: OLS LPC at shipped
orders plus the cascade may already whiten everything the kernel
would add (§4 redundancy — the modal risk); the kernel is a
smoothing (all-positive weights summing below 1), so as a
correction basis it mostly offers a long-timescale level estimate
the incumbent may already track; truncation at lag 4096 and Q20
weight underflow (§2.2) cut the very tail that motivates the lane;
and the encoder grid (§2.6) is coarse. Whether enough leaves win
enough, after their own parameter bits, is unmeasured; no
fractional-difference trial exists in the docs.

## 2. H33 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves with ≥ 8192 predicted
   samples, any incumbent predictor kind, either channel. Shorter
   leaves pay nothing and are not offered (parameter amortisation).
   Offered-leaf count, offered residual count, and offered byte
   share `s` are reported as part of the result.
2. **Hyperbolic-tap basis (frozen, exact integer spec):** with
   `x` the leaf's own decoded stream in wasted-bit-shifted units
   (exactly the signal the incumbent predictor reads; `x[k] = 0`
   for `k` before the frame start, the incumbent rule), leaf-local
   sample index `n`, transmitted `d_code` (0..14), and
   `d_num = d_code + 1` (so `d = d_num/16` ∈ [1/16, 15/16]):
   integer Q20 kernel weights by exact recurrence
   `W_1 = d_num * 65536` (i.e. `d * 2^20`), and for `k = 2..4096`,
   `W_k = floor(W_{k-1} * (16*(k-1) - d_num) / (16*k))`.
   This is the Grunwald-Letnikov weight sequence
   `w_1 = d`, `w_k = w_{k-1} * (k-1-d)/k` (all `w_k > 0`,
   `sum_{k>=1} w_k = 1`, `w_k ~ k^(-d-1)`), floored at each step;
   weights may underflow to 0 at large `k` for large `d`, after
   which they stay 0 (effective tap count is a reported
   diagnostic, §2.7). Basis
   `B[n] = floor_div(sum_{k=1..4096} W_k * x[n-k], 2^20)`,
   with `x[n-k] = 0` before the frame start. No sample at or after
   `x[n]` is read: strictly causal. Kernel weights are generated
   by the decoder from `d_code` alone — no transmitted table.
3. **Prediction (frozen):** incumbent predictor (kind, coefficients,
   order, shift, cross taps, pitch/template state) is kept
   unchanged, producing incumbent prediction `pred0[n]` exactly as
   today. With transmitted gain `G` (Q12, −2048..2048):
   `pred[n] = pred0[n] + floor((G*B[n] + 2048) / 4096)`,
   `r[n] = x[n] - pred[n]`, fed to the cascade/entropy exactly as
   the incumbent primary residual is. With `G = 0` this is
   bit-identical to the incumbent prediction (unit-checked in the
   falsifier, §6).
4. **History / warm-up (frozen):** incumbent warm-up count
   unchanged; no extra warm-up samples are bought. `B[n]` uses zero
   history before the frame start (§2.2), so the basis is partial
   for the first 4096 samples of a frame — a stated handicap,
   charged naturally inside the exact comparison. No state crosses
   leaf or frame boundaries (not H5); frame independence and
   seeking are intact.
5. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = incumbent predictor fields in unchanged form, then
   unsigned Exp-Golomb `d_code`, then signed Exp-Golomb `G`
   (mapping: codeNum `2G-1` if `G > 0`, `-2G` if `G <= 0`; both
   refused outside their §2.2/§2.3 ranges before allocation),
   then the incumbent cascade flags and entropy header, with
   prediction per §2.3. No other new syntax: no table, no kernel
   selector, no per-sample flag. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest must bind the trial
   flag.
6. **Encoder search (frozen):** exactly one candidate per offered
   leaf. Grid: all 15 `d_code` values. For each, float64 least
   squares of the incumbent residual target `x[n] - pred0[n]` on
   `B[n]` over the leaf's predicted samples gives gain `g`; score
   = residual SSE with `g` quantised to Q12 (clamped search-side
   to ±2048; a `d_code` whose unclamped `|g| > 0.5` is scored with
   the clamped gain, not rescued by other means). Best-SSE
   `d_code` (ties → smallest `d_code`) is the single candidate;
   **no** grid refinement, no second candidate, no incumbent
   refit. Cascade configuration and entropy method are re-trialled
   by exact size over the incumbent portfolio (encoder-only cost),
   not inherited blindly. Admission by the rule above. No
   parameter may change after seeing any partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   winning (`d_code`, `G`) distribution and effective tap count
   (largest `k` with `W_k > 0`) per winning `d_code`, so wins at
   grid corners / near-zero gain (selection noise) are visible;
   (ii) win-rate and saving split by incumbent predictor kind and
   by channel; (iii) 16-bit/24-bit slices; (iv) total parameter
   bits charged and per-file win concentration (top-file share of
   total saving).

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; `W_k`, `B[n]` and `pred[n]` derive from
already-decoded own samples and transmitted integers, so encoder
and decoder predictions are bit-identical by construction.
Overflow: `sum W_k <= 2^20` for every legal `d_code` (checker-
verified arithmetic), so `|B[n]| <= max|x|` and with `|G| <= 2048`
the correction is at most `|B[n]|/2 + 1`; with incumbent bounds the
residual stays inside int64 for any legal stream width; the
falsifier must still assert no overflow on crafted extremes (§6).
Crafted-stream surface is the selector bit plus incumbent refusals
and the §2.2/§2.3 range refusals, fail-closed before allocation.
**Decode cost, stated plainly:** naive evaluation is up to 4096
MACs/sample plus a 4096-sample history — far above the player
budget. H33 as registered is an archival falsifier probe of
whether hyperbolic-tail structure exists at gate scale at all;
any landing would need a separate decode-cost decision (and any
approximate fast evaluation — exponential-sum, block-sum — is a
different mechanism needing its own preregistration, never a
silent substitution). **Encode cost:** 15 basis evaluations +
least squares per offered leaf plus one exact trial; archival-only,
wall time reported, not gated.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: Exp-Golomb bits for
(`d_code`, `G`) + cascade flags + entropy payload, minus the
incumbent's cascade flags + payload (predictor fields are
identical and cancel; byte-alignment padding charged inside the
exact total-bit comparison). Parameter-bit ceiling (checker-
verified): unsigned Exp-Golomb `d_code <= 14` costs ≤ 7 bits;
signed Exp-Golomb `|G| <= 2048` costs ≤ 25 bits; total ≤ 32
parameter bits per winning leaf plus the 1 selector bit. No
transmitted tables, menus, or counts beyond §2.5; the 4096 kernel
weights are decoder-generated from `d_code` and cost 0 file bits
(their cost is decode compute, §2, not side information).
Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H33 file the
variant can lose at most 1 bit per offered leaf, by construction).

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 10,000 offered leaves ⇒ selector tax 10,000 bits
= 1,250 B, i.e. 0.0014% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 20M, that
is 0.0181 bits/offered residual the hyperbolic-tap term must save
beyond incumbent prediction + cascade pricing, *after* parameter
bits on winning leaves (≤ 32 bits per winning leaf — small against
an ≥8192-sample leaf, but charged exactly). Dilution is the real
tax: if offered leaves are share `s` of the denominator and only
share `w` of offered bytes carries winnable hyperbolic-tail
structure, advance needs 0.05%/(`s`·`w`) saving on winnable bytes:
`s = 0.8, w = 0.25` ⇒ 0.25%; `s = 0.8, w = 0.1` ⇒ 0.625%.

## 4. Risks and interactions

(a) **Cascade/LPC redundancy (modal risk):** OLS LPC plus the
NLMS/sign-sign cascade (dense orders to 1024) is precisely a
long-memory learner; whatever hyperbolic-tail structure exists may
already be harvested, leaving H33 only selection noise below the
kill gate — the same dilution warning recorded for H28, stronger
here because the kernel is a pure smoothing basis. (b) **Basis
shape:** all-positive weights summing below 1 make `B[n]` a
long-timescale level estimate; on material whose tail is
oscillatory (modal reverb) rather than monotone-decaying, the
kernel is the wrong shape and exact admission should simply
refuse it leaf by leaf. (c) **Truncation/underflow:** lag-4096
truncation plus Q20 flooring (effective taps shrink as `d` grows)
cut the tail that motivates the lane — frozen, no post-hoc rescue
by widening `K` or the weight precision. (d) **Grid coarseness:**
15 `d` values, no refinement; a true `d` between grid points is
partially missed. (e) **Zero history (§2.4):** basis partial for
the first 4096 samples of every frame; long frames mitigate, short
frames are handicapped. (f) **Frozen incumbent:** predictor
coefficients are not refitted jointly with the basis, so coherence
the incumbent already absorbed cannot be handed back; a joint
refit needs its own preregistration. (g) **Decode cost (§2):**
even an advance verdict does not make H33 shippable as specified;
it would only prove gate-scale structure exists and force a
decode-cost decision. (h) **Interaction with queue:** H13–H32
change residuals/entropy pricing on the same leaves; H33 must be
measured against the incumbent at its queue position, not stacked
silently onto earlier wins. Form-2 inheritance changes leaf costs
and the offered set; no stacking in the falsifier. (i)
**Crafted-stream safety:** selector must fail closed in old
decoders; range refusals precede allocation; per-sample work is
bounded (≤4096 MACs, int64 values), so no crafted payload forces
superlinear decode work or residual blow-up beyond the stated
per-sample bound. (j) Exact admission guarantees the measured
saving is ≥ −1 bit/offered leaf even for a neutral mechanism
(selection effect over a 15-point grid makes this sharper, not
weaker); the kill threshold, not zero, is therefore the
meaningful bar, and the parameter/per-file diagnostics (§2.7) must
be reported so a selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (grid, kernel length, weight precision, offer rule, zero-history
  rule all frozen); a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.002%…+0.025% of denominator (−1,808…+22,603 B);
**P(advance ≥0.05%) ≈ 3%** — a prior, not a measurement. For: the
dense hyperbolic tail is a genuinely unrepresented kernel shape —
no shipped or queued stage has non-rational, timescale-free decay,
the probe costs two small integers per winning leaf, exact
admission caps loss at 1 bit/offered leaf, and the shape parameter
is exactly the degree of freedom long-memory processes vary along.
Against: cascade/LPC redundancy is the modal outcome (§4a), the
smoothing basis shape may simply be wrong for oscillatory tails
(§4b), truncation/underflow cut the motivating tail (§4c), and
the incumbent is deliberately not refitted (§4f). 3% rather than
higher because the unique margin exists only where a monotone
hyperbolic tail survives OLS+cascade whitening, at 0.25–0.625%
required saving on that subset (§3); rather than lower because,
unlike effect-prevalence lanes (H32), long-memory tails are
generic in produced music rather than slice-bound.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H33 falsifier at its queue position behind H13–H32; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H32 variants. Real licence-verified data only: the frozen
   held-out 33 as-is; no synthetic audio, no downloads, no tuning
   on held-out (every parameter above is frozen before the run).
2. Implementation in scratch worktree only: selector +
   hyperbolic-tap prediction + syntax exactly as §2, offered
   leaves per §2.1, admission against final incumbent leaf payload,
   all bits charged. Unit checks before any encode: (i) `G = 0` ⇒
   residuals bit-identical to incumbent; `W_k` recurrence matches
   §2.2 on hand-computed cases (`d_code` 0, 7, 14; `W_1`, `W_2`,
   underflow point, weight sum ≤ 2^20); (ii) round-trip decode
   SHA-256 equality on synthetic leaves — silence, DC, full-scale
   alternating, impulse train, maximum gain `|G| = 2048`,
   `d_code` bounds 0 and 14, zero-history ramp over the first
   4096 samples, no int64 overflow on crafted extremes; (iii)
   selector=0 files byte-identical to incumbent; (iv)
   range-violating payloads refused before allocation; (v) old
   decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, winning (`d_code`, `G`) distribution and
   effective tap counts, kind/channel win split, total parameter
   bits, per-file table with top-file concentration, 16-bit/24-bit
   slices, encode/decode wall time. No parameter, scope, or
   threshold changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never restarts
   with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H33 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence and the §2 decode-cost decision stated explicitly,
   still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
