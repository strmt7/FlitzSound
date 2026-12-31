# Wave237 Track2 — H32 preregistration: triangular-LFO modulated-delay predictor lane

Scratch only (`~/workspace/flitzsound-work/wave237/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H32 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H31 queue.

Family: **effect-structure prediction** — a chorus/flanger/ensemble
effect (and tape wow/flutter, Leslie, modulated reverb pre-delay)
embeds in the signal a copy of itself at a *periodically time-varying
lag*, typically 64–2048 samples with LFO depth of tens to hundreds of
samples. Every shipped or queued same-stream mechanism reads history
at fixed lags: LPC taps (short), pitch/template lags (one fixed lag
per leaf/segment), sparse long-lag taps (H4, fixed positions),
sign-sign/NLMS cascade (fixed geometry), frequency-warped LPC (H28,
fixed basis), pole-zero (H30, fixed coefficients). None can track a
lag that *moves* within the leaf: a fixed-lag tap is aligned with
the modulated copy only for the fraction of the LFO cycle where the
moving lag passes it. H32 adds one transmitted gain on a basis signal
read from the already-decoded own stream at a triangular-LFO
modulated delay, with the four LFO parameters transmitted and
charged. It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a bitplane scan reordering (H25), not
a decorrelation trajectory (H26), not a zero-run token lane (H27),
not a frequency-warped basis (H28), not a median clamp (H29), not a
pole-zero/ARMA section (H30), and not a quadrature cross-channel
basis (H31).

## 0. Duplication check (H1–H31 + integrated/closed + B/C/D/E)

Dedup method (light grep, this track): first lines / H-number titles
of every prior `wave*/track2/*.md` under
`~/workspace/flitzsound-work/` (waves 208–236; only wave236 has a
`README.md`, earlier waves use `REPORT.md`/`PREREG.md`/`H*.md`/
`DESIGN.md` — all were listed, not just READMEs), plus the H1–H30
lane list inside wave236/track2/README.md §0. Titles found:

- wave208–212 track2: ai449 bundle/B2 reports (no H lane).
- wave213/214: H1 side-info predictive coding (extension/recoding).
- wave215: H10 IRLS LPC. wave216: H11 arithmetic tail truncation
  (killed). wave217: H12 lag-windowed LPC (killed).
- wave218: P12 player playlist report (no H lane).
- wave219: H13 nonlinear sign/envelope taps. wave220: H15 fused
  sign pass. wave221: H16 frozen population priors. wave222: H17
  nibble-symbol arithmetic. wave223: H18 transmitted mixer-weight
  menu. wave224: H19 transmitted residual intercept. wave225: H20
  transmitted cascade stage-order permutation. wave226: H21
  transmitted bitplane adaptation-rate menu. wave227: H22
  transmitted context-granularity menu. wave228: H23 per-group
  max-plane elision. wave229: H24 cross-band nonlinear
  (harmonic-generation) correction. wave230: H25 two-phase
  significance/refinement bitplane scan. wave231: H26 decorrelation
  trajectory k(t). wave232: H27 zero-run token entropy lane.
  wave233: H28 frequency-warped LPC. wave234: H29 median-clamped
  LPC. wave235: H30 pole-zero (ARMA). wave236: H31 Hilbert
  quadrature cross-channel.
- From wave236 §0's consolidated list, additionally: H2
  mixture-of-experts, H3 backward-adaptive LPC, H4 sparse long-lag
  taps, H5 entropy-state inheritance, H6 residual conditioning, H7
  monotone warp, H8 inter-channel delay, H9 exact patterns
  (killed), H14 time-reversed leaf.

Keyword grep (verified by `check_wave237_track2.py`, scan bounded
to prior `wave*/track2/*.md`, waves ≤236, so later waves cannot rot
the check): "modulated-delay", "delay-modulation", "triangular-LFO",
"chorus-effect predictor" — no hit in any prior track2 markdown.
(Repo docs were also grepped this track for chorus/modulated-delay/
vibrato/flanger/tremolo: hits are section-repeat "chorus" structure
and a generic vibrato-drift remark in EXTREME.md, no modulated-delay
predictor lane; fractional-part rounding bias, modular-residue
context E6, and zero-crossing phase features are already named
untested items in repo docs and are deliberately NOT re-registered
here.)

Adjacent recorded items, distinguished honestly:

- **Pitch/template kinds + D5/D6/D7 long-lag (integrated/queued) —
  closest neighbour:** one fixed lag (plus fixed tap geometry)
  per leaf/segment. H32's lag moves continuously over a range of
  ±A samples within the leaf; no fixed lag equals it except
  instantaneously. Pitch also targets periodicity of the source;
  H32 targets an effect copy whose lag is unrelated to pitch.
- **H4 sparse long-lag taps:** a set of fixed long lags with free
  coefficients could in principle tile the LFO lag range, at one
  transmitted coefficient per tile position and with each tap
  aligned only part-cycle. H32 spends 4 small integers + 1 gain to
  move one tap continuously. Whether tiling already harvests this
  in practice is a falsifier question (§4).
- **H8 inter-channel delay / C6 fractional delay:** fixed delay of
  the *other* stream. H32 is own-stream, integer lag, time-varying.
  **H31 quadrature:** cross-channel phase basis, fixed shape.
  **H26 k(t):** in-phase mixing coefficient varying over time; the
  lag itself is fixed there, the coefficient is what moves — H32 is
  the dual (gain fixed per leaf, lag moves).
- **D1 non-causal FIR (rejected below kill gate):** free taps
  including future samples. H32 reads only `x[n-d]`, d ≥ 1 (§2),
  strictly causal, one gain, no free tap vector. D1's rejection is
  the calibration warning that extra predictor structure beyond the
  incumbent has failed its gate before.
- **Pooled/component (closed negative):** no sharing across
  leaves/tracks, no dictionary, no template library; parameters are
  per-leaf and charged, basis is the leaf's own decoded history.
  **Standalone MLP/GRU/CTW/fractal/companding (closed):** no learned
  model, no context tree, no warp. **H18–H22 menus:** parameters
  themselves are transmitted (§3), no index into a frozen menu
  (the encoder search grid in §2.6 is encoder-only; the decoder
  accepts any in-range transmitted values).

## 1. Observation

Chorus, flanger, ensemble, modulated delay/reverb, Leslie and tape
wow/flutter are routine in produced music, and each embeds a
delayed copy whose lag oscillates. The incumbent can only reach
that copy through fixed-lag structures (LPC short taps, one pitch
lag, sparse fixed taps, cascade geometry), each aligned with the
moving copy only part of the LFO cycle, or through the entropy
model pricing the leftover as noise. A single gain on a
triangular-LFO modulated-delay basis is the cheapest possible probe
of that structure: 5 small transmitted integers per winning leaf.
The honest counter-forces: only material actually carrying a
modulated-delay effect can win, and its share of the held-out 33 is
unknown and plausibly small (§4 dilution); real chorus LFOs are
usually sinusoidal, not triangular, and often stereo with opposite
phase per channel (§4 basis mismatch); pitch/sparse-tap/cascade
stages may already harvest much of the copy (§4 redundancy); and
the encoder grid (§2.6) is coarse. Whether enough leaves win
enough, after their own parameter bits, is unmeasured; no
modulated-delay trial exists in the docs.

## 2. H32 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves with ≥ 8192 predicted
   samples, any incumbent predictor kind, either channel. Shorter
   leaves pay nothing and are not offered (parameter amortisation).
   Offered-leaf count, offered residual count, and offered byte
   share `s` are reported as part of the result.
2. **Modulated-delay basis (frozen, exact integer spec):** with
   `x` the leaf's own decoded stream in wasted-bit-shifted units
   (exactly the signal the incumbent predictor reads; `x[k] = 0`
   for `k` before the frame start, the incumbent rule), leaf-local
   sample index `n` (0-based over predicted samples), and
   transmitted integers `d0` (64..4096), `A` (1..512), `P`
   (1024..262144), `phi` (0..P-1): let `t = (n + phi) mod P`,
   `u = t if 2t < P else P - t` (triangular phase, 0..P/2), and
   `off[n] = floor_div(A * (4u - P), P)` ∈ [-A, A]. Lag
   `d[n] = d0 + off[n]`, refused unless `1 <= d[n] <= 4608` for all
   n (equivalently d0-A ≥ 1 and d0+A ≤ 4608; checked from the
   transmitted values before allocation). Basis `B[n] = x[n-d[n]]`
   (0 if n-d[n] precedes the frame start). No sample at or after
   `x[n]` is read: strictly causal.
3. **Prediction (frozen):** incumbent predictor (kind, coefficients,
   order, shift, cross taps, pitch/template state) is kept
   unchanged, producing incumbent prediction `pred0[n]` exactly as
   today. With transmitted gain `G` (Q10, -1024..1024):
   `pred[n] = pred0[n] + floor((G*B[n] + 512) / 1024)`,
   `r[n] = x[n] - pred[n]`, fed to the cascade/entropy exactly as
   the incumbent primary residual is. With `G = 0` this is
   bit-identical to the incumbent prediction (unit-checked in the
   falsifier, §6).
4. **History / warm-up (frozen):** incumbent warm-up count
   unchanged; no extra warm-up samples are bought. `B[n]` uses zero
   history before the frame start (§2.2), so the basis is partial
   for the first d0+A samples of a frame — a stated handicap,
   charged naturally inside the exact comparison. No state crosses
   leaf or frame boundaries (not H5); frame independence and
   seeking are intact; `phi` is leaf-local so no cross-leaf phase
   state exists.
5. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = incumbent predictor fields in unchanged form, then
   unsigned Exp-Golomb `d0-64`, `A-1`, `P-1024`, `phi`, then signed
   Exp-Golomb `G` (each refused outside its §2.2/§2.3 range,
   including the d0±A lag bounds, before allocation), then the
   incumbent cascade flags and entropy header, with prediction per
   §2.3. No other new syntax: no table, no waveform selector, no
   per-sample flag. If ever landed: new must-understand selector
   value, old decoders must refuse (verify, not assume); checkpoint
   manifest must bind the trial flag.
6. **Encoder search (frozen):** exactly one candidate per offered
   leaf. Coarse grid: d0 ∈ {128, 256, 512, 1024}, A ∈ {16, 64,
   192}, P ∈ {4096, 16384, 65536}, phi ∈ {0, P/4, P/2, 3P/4} —
   144 parameter tuples. For each, float64 least squares of the
   incumbent residual target `x[n] - pred0[n]` on `B[n]` over the
   leaf's predicted samples gives gain g; score = residual SSE
   with g quantised to Q10 (clamped search-side to ±1024; a tuple
   whose unclamped |g| > 1 is scored with the clamped gain, not
   rescued by other means). Best-SSE tuple (ties → lexicographically
   smallest (d0,A,P,phi)) is the single candidate; **no** grid
   refinement, no second candidate, no incumbent refit. Cascade
   configuration and entropy method are re-trialled by exact size
   over the incumbent portfolio (encoder-only cost), not inherited
   blindly. Admission by the rule above. No parameter may change
   after seeing any partial number.

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; `B[n]` and `pred[n]` derive from already-decoded
own samples and transmitted integers, so encoder and decoder
predictions are bit-identical by construction. Overflow:
`|B[n]| <= X` for `|x| <= X` and `|G| <= 1024` caps the correction
at `X + 1`; with incumbent bounds the residual stays inside int64
for any legal stream width; the falsifier must still assert no
overflow on crafted extremes (§6). Crafted-stream surface is the
selector bit plus incumbent refusals and the §2.2/§2.3 range
refusals, fail-closed before allocation; per-sample decode work is
one triangular-phase update, one history read, one multiply-add —
O(4608) history, already retained for pitch kinds. **Encode cost:**
144 basis evaluations + least squares per offered leaf plus one
exact trial; archival-only, wall time reported, not gated.

**Diagnostic controls (frozen, reported, not gated):** (i) winning
(d0,A,P,phi,G) distribution, so wins at grid corners / near-zero
gain (selection noise) are visible; (ii) win-rate and saving split
by incumbent predictor kind and by channel; (iii) 16-bit/24-bit
slices; (iv) total parameter bits charged and per-file win
concentration (top-file share of total saving).

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: Exp-Golomb bits for
(d0-64, A-1, P-1024, phi, G) + cascade flags + entropy payload,
minus the incumbent's cascade flags + payload (predictor fields are
identical and cancel; byte-alignment padding charged inside the
exact total-bit comparison). Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H32 file the
variant can lose at most 1 bit per offered leaf, by construction).
No transmitted tables, menus, or counts beyond §2.5.

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 10,000 offered leaves ⇒ selector tax 10,000 bits
= 1,250 B, i.e. 0.0014% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 20M, that
is 0.0181 bits/offered residual the modulated-delay term must save
beyond incumbent prediction + cascade pricing, *after* parameter
bits on winning leaves (order 40–70 bits per winning leaf at
Exp-Golomb prices for the §2.6 grid values — small against an
≥8192-sample leaf, but charged exactly). Dilution is the real tax:
if offered leaves are share `s` of the denominator and only share
`w` of offered bytes carries a winnable effect, advance needs
0.05%/(`s`·`w`) saving on winnable bytes: `s = 0.8, w = 0.25` ⇒
0.25%; `s = 0.8, w = 0.1` ⇒ 0.625%.

## 4. Risks and interactions

(a) **Effect prevalence (modal risk):** the held-out 33 may carry
little modulated-delay material, or carry it mixed under other
sources so the copy is a small fraction of leaf energy; §3 shows
the winnable slice must then save 0.25–0.625% on its bytes at
illustrative shares. (b) **Redundancy:** pitch lag, sparse taps,
NLMS/sign-sign cascade and LPC jointly may already harvest much of
a delayed copy even at a moving lag, leaving only the
part-cycle misalignment margin. (c) **Basis mismatch:** real LFOs
are usually sinusoidal (triangular is a deliberate falsifier
handicap, no waveform search), depth/rate may drift, stereo chorus
is often antiphase per channel (per-leaf phi can absorb a fixed
phase offset but not independent per-channel rates), and flanger
feedback creates multiple copies, not one. (d) **Grid coarseness:**
144 tuples, no refinement; a true (d0,A,P,phi) between grid points
is partially missed — frozen, no post-hoc rescue. (e) **Zero
history (§2.4):** basis partial for the first d0+A samples of every
frame; long frames mitigate, short frames are handicapped. (f)
**Frozen incumbent:** predictor coefficients are not refitted
jointly with the basis, so coherence the incumbent already absorbed
cannot be handed back; a joint refit needs its own preregistration.
(g) **Interaction with queue:** H13–H31 change residuals/entropy
pricing on the same leaves; H32 must be measured against the
incumbent at its queue position, not stacked silently onto earlier
wins. Form-2 inheritance changes leaf costs and the offered set; no
stacking in the falsifier. (h) **Crafted-stream safety:** selector
must fail closed in old decoders; range/lag refusals precede
allocation; per-sample work is O(1) with bounded int64 values (§2),
so no crafted payload forces superlinear decode work or residual
blow-up. (i) Exact admission guarantees the measured saving is
≥ −1 bit/offered leaf even for a neutral mechanism (selection
effect over a 144-tuple search makes this sharper, not weaker);
the kill threshold, not zero, is therefore the meaningful bar, and
the parameter/per-file diagnostics (§2) must be reported so a
selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (grid, waveform, ranges, offer rule, zero-history rule all
  frozen); a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.002%…+0.030% of denominator (−1,808…+27,124 B);
**P(advance ≥0.05%) ≈ 2%** — a prior, not a measurement. For: the
moving-lag copy is a genuinely unread signal component — no
shipped or queued stage can track a lag that moves within the
leaf, the probe costs 5 small integers per winning leaf, exact
admission caps loss at 1 bit/offered leaf, and decode cost is O(1)
per sample. Against: effect prevalence in the held-out 33 is
unknown and plausibly the binding constraint (§4a); fixed-lag
stages may already harvest much of the copy (§4b); triangular-LFO
and coarse-grid mismatch (§4c/d); and the incumbent is deliberately
not refitted (§4f). 2% rather than higher because the unique margin
exists only on the subset of material carrying the effect, at
0.25–0.625% required saving on that subset (§3).

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H32 falsifier at its queue position behind H13–H31; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H31 variants. Real licence-verified data only: the frozen
   held-out 33 as-is; no synthetic audio, no downloads, no tuning
   on held-out (every parameter above is frozen before the run).
2. Implementation in scratch worktree only: selector +
   modulated-delay prediction + syntax exactly as §2, offered
   leaves per §2.1, admission against final incumbent leaf payload,
   all bits charged. Unit checks before any encode: (i) `G = 0` ⇒
   residuals bit-identical to incumbent; `off[n]`/`d[n]` match §2.2
   on hand-computed cases (phi=0, phi=P/2, odd P, A at bounds,
   zero-history ramp over the first d0+A samples); (ii) round-trip
   decode SHA-256 equality on synthetic leaves — silence, DC,
   full-scale alternating, impulse train, maximum gain
   `|G| = 1024`, lag bounds d0-A=1 and d0+A=4608, no int64 overflow
   on crafted extremes; (iii) selector=0 files byte-identical to
   incumbent; (iv) range/lag-violating payloads refused before
   allocation; (v) old decoder refuses selector=1 (verify, not
   assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, winning parameter distribution,
   kind/channel win split, total parameter bits, per-file table
   with top-file concentration, 16-bit/24-bit slices, encode/decode
   wall time. No parameter, scope, or threshold changes after
   seeing any partial number; a crashed/interrupted run resumes via
   checkpoint, never restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H32 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
