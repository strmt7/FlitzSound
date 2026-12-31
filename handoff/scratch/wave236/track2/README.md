# Wave236 Track2 — H31 preregistration: Hilbert quadrature cross-channel predictor lane

Scratch only (`~/workspace/flitzsound-work/wave236/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H31 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H30 queue.

Family: **interchannel phase structure** — every shipped or queued
cross-channel mechanism reads the reference stream in phase: the
kind-5 cross-channel FIR (8 free taps on `ref[n-i]`, i = 0..7), the
generalized decorrelation coefficient `k`, H8 inter-channel delay,
C6 fractional-sample delay, H26 decorrelation trajectory k(t). None
can read the reference stream in **phase quadrature** (90°-shifted)
over a long support: an 8-tap FIR spans 0.18 ms at 44.1 kHz and
cannot synthesize a quadrature response at low frequencies, where a
quarter period is tens to hundreds of samples. H31 adds one
transmitted gain on a fixed, long-support, antisymmetric
Hilbert quadrature cross-channel basis signal derived from the
already-decoded reference stream, offered only on kind-5 leaves,
with the 8 cross taps jointly refitted. It is not a transmitted
menu/elision variant (H18–H23), not harmonic generation (H24), not
a bitplane scan reordering (H25), not a decorrelation-coefficient
trajectory (H26), not a zero-run token lane (H27), not a
frequency-warped basis (H28), not a median clamp (H29), and not a
pole-zero/ARMA residual section (H30).

## 0. Duplication check (H1–H30 + integrated/closed + B/C/D/E)

Sources read/grepped this track (read-only): `wave235/track2/
DESIGN.md` (H30, incl. its H1–H29 list and rejected families);
repo `docs/FORMAT.md` decorrelation modes 0–7 and predictor kinds
0–7 (kind-5 cross-channel FIR syntax read directly),
`docs/CODEC.md` / `docs/EXTREME.md` B/C/D/E headings.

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
median-clamped LPC predictor lane, H30 pole-zero (ARMA) predictor
lane.

Candidate families considered first and rejected as already covered
(verified in repo docs / wave235 §0 this track): coefficient-
trajectory LPC = C1 (below gate); reversible lapped transform /
integer MDCT = C9; polyphase interleaved predictors = E4;
reflection-coefficient (PARCOR) coding = ALS package, not to be
adopted; segment-tree magnitude side channels = incumbent segment
tree / H23 flat-group form; subband decorrelation in FIR form =
kind-5 cross FIR itself. None is re-registered.

Keyword grep (verified by `check_wave236_track2.py`, novelty globs
bounded to waves ≤235 so later waves cannot rot the check):
"quadrature cross-channel", "Hilbert quadrature", "antisymmetric
cross-channel", "phase-quadrature predictor" — no hit in prior
`wave*/track2/*.md` (≤wave235) or repo `docs/CODEC.md` /
`EXTREME.md` / `FORMAT.md` / `NEURAL.md`. (Stronger: bare "hilbert"
and "quadrature" also have no hit in those paths.)

Adjacent recorded items, distinguished honestly:

- **Kind-5 cross-channel FIR (integrated) — the closest neighbour,
  stated plainly:** 8 free transmitted taps on `ref[n-i]`, i = 0..7,
  jointly bounded with the LPC coefficients. A free 8-tap FIR can
  approximate a quadrature response at mid/high frequencies, so part
  of H31's signal is already harvested there. What is new is the
  long support (63 samples, antisymmetric about delay 31) at one
  transmitted parameter, reaching quadrature behaviour at low
  frequencies no 8-tap filter can express, with the 8 taps refitted
  jointly so they stop spending themselves approximating it.
  Whether that margin survives exact admission is the falsifier
  question; §4/§5 price redundancy as modal.
- **D1 non-causal cross-channel FIR (rejected below kill gate):**
  free taps including future reference samples. H31's basis is a
  single fixed antisymmetric shape over `ref[n-62..n]` — no future
  sample beyond `ref[n]` (which kind 5 already reads, the reference
  stream being fully decoded first), one gain, no free tap vector.
  D1's rejection is the calibration warning, not a duplicate.
- **H8 inter-channel delay / C6 fractional delay:** shift the whole
  reference by one (fractional) delay — a frequency-proportional
  phase shift. Quadrature is a frequency-independent 90° shift;
  no single delay equals it across a band. **H26 k(t):** in-phase
  coefficient varying over time; H31's gain is constant per leaf
  and multiplies a phase-shifted signal. **E10 shared mid-to-side
  predictor:** coefficient sharing, in phase. **H24 harmonic
  generation:** nonlinear same-stream cross-band terms; H31 is
  linear in the other stream. **Per-segment rotation /
  decorrelation-mode switching (negatives):** in-phase mixing
  angle/mode per segment; no phase-shifted component.
- **H30 pole-zero / cascade / H3:** residual-domain or same-stream
  structures; H31 reads only the reference stream, transmits no
  residual tap, adapts nothing. **Pitch/template/synth kinds 4/6/7,
  D5/D6/D7 long-lag:** same-stream lagged samples. **Pooled/
  component (closed negative):** no sharing across leaves/tracks;
  the gain is per-leaf and charged; the basis table is fixed in
  this spec, not learned or transmitted. **H18–H22 menus:** no
  index into a frozen menu; the gain itself is transmitted (§3).

## 1. Observation

Stereo material routinely carries interchannel phase differences
that are not a pure delay: spaced-microphone geometry, stereo
widening / mid-side processing, reverb decorrelation, and analogue
chain phase response all put part of the side stream's energy in
quadrature with the mid/reference stream, especially at low
frequencies where wavelengths are long. The incumbent can only
reach that component through the side stream's own LPC (modelling
its spectrum, not its coherence with the reference) or through 8
in-phase cross taps too short to phase-shift low frequencies. A
single quadrature gain over a 63-sample antisymmetric basis is the
cheapest possible probe of that coherence. The honest
counter-forces: kind-5 taps plus side LPC may already harvest most
of it (§4a); only kind-5 leaves are offered, so dilution is severe
(§3); and D1's rejection says free cross-channel structure beyond
kind 5 has failed its gate before. Whether one quadrature parameter
wins enough, on enough denominator bytes, after its own bits, is
unmeasured; no quadrature cross-channel trial exists in the docs.

## 2. H31 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves whose final incumbent
   predictor kind is 5 (cross-channel FIR + LPC; second decoded
   stream of a 2-channel frame only). All other kinds pay nothing
   and are not offered. Offered-leaf count, offered residual count,
   and offered byte share `s` are reported as part of the result.
2. **Quadrature basis (frozen, exact integer spec):** with `ref`
   the first decoded stream's wasted-bit-shifted values (exactly
   the signal kind 5 reads; `ref[k] = 0` for `k` before the frame
   start, the incumbent rule), and the fixed table
   `H31_H = [10405, 0, 3402, 0, 1963, 0, 1321, 0, 947, 0, 698, 0, 518, 0, 382, 0, 277, 0, 195, 0, 131, 0, 83, 0, 47, 0, 23, 0, 8, 0, 1]`
   (h[1..31], Q14, nonzero only at odd m; generated once as
   round(16384 · (2/(π·m)) · ½(1+cos(π·m/32))) for odd m, 0 for
   even m — the literal table above is normative, decoders never
   evaluate the formula), define in int64:
   `Q[n] = floor_div(sum_{m=1..31} h[m] · (ref[n-31+m] − ref[n-31−m]), 16384)`,
   an integer approximation of the Hilbert transform of `ref`
   delayed by 31 samples, in sample units. Support is
   `ref[n-62..n]`; no sample after `ref[n]` is read.
3. **Prediction (frozen):** incumbent LPC coefficients, order and
   shift are kept unchanged; the 8 cross coefficients `c_i` are
   jointly refitted (§2.5) on the incumbent grid under the
   incumbent joint L1 bound (own + cross). With `S[n] =
   sum_i a_i·x[n-1-i] + sum_{i=0..7} c_i·ref[n-i]` and transmitted
   gain `G` (Q10, −2048..2048):
   `pred[n] = floor((S[n] + 2^(shift-1)) / 2^shift)`
   `          + floor((G·Q[n] + 512) / 1024)`,
   `r[n] = x[n] − pred[n]`, fed to the cascade/entropy exactly as
   the incumbent primary residual is. With `G = 0` and `c_i` =
   incumbent cross coefficients this is bit-identical to the
   incumbent prediction (unit-checked in the falsifier, §6).
4. **History / warm-up (frozen):** own-stream history and warm-up
   count are exactly the incumbent rule (`need = p`); no extra
   warm-up samples. `Q[n]` uses zero reference history before the
   frame start (§2.2), so the quadrature term ramps in over the
   first 62 samples of a frame — a stated handicap, charged
   naturally inside the exact comparison. No state crosses leaf or
   frame boundaries (not H5); frame independence and seeking are
   intact; the reference stream is decoded before the offered
   stream exactly as for kind 5 today.
5. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = incumbent kind-5 fields in unchanged form (LPC
   fields, then 8 signed Exp-Golomb cross coefficients under the
   incumbent joint L1 bound), then one signed Exp-Golomb gain `G`
   (refused outside −2048..2048), then the incumbent kinds-2–7
   NLMS/cascade flags and entropy header, with prediction per
   §2.3. No other new syntax: no table, no support/delay field, no
   per-sample flag. If ever landed: new must-understand selector
   value, old decoders must refuse (verify, not assume);
   checkpoint manifest must bind the trial flag.
6. **Encoder search (frozen):** exactly one candidate per offered
   leaf. Float64 least squares over the leaf's predicted samples:
   regress the incumbent-LPC residual target `x[n] −
   floor((sum_i a_i·x[n-1-i] + 2^(shift-1))/2^shift)` on the 9
   regressors `[ref[n-i]/2^shift (i = 0..7), Q[n]]`, ridge
   `1e-6 · trace/9` on the normal equations. Quantise once: `c_i`
   rounded to the incumbent `2^shift` grid, `G` rounded to Q10;
   **no** re-iteration after quantisation, no support/delay search,
   no LPC refit, no second candidate. If the fit is non-finite,
   `|G| > 2048`, or the joint L1 bound is violated after
   quantisation, the candidate is absent (selector 0) and counted
   — no clipping rescue. Cascade configuration and entropy method
   are re-trialled by exact size over the incumbent portfolio
   (encoder-only cost), not inherited blindly. Admission by the
   rule above. No parameter may change after seeing any partial
   number.

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; `Q[n]` and `pred[n]` derive from the
already-decoded reference stream, already-decoded own samples, and
transmitted coefficients, so encoder and decoder predictions are
bit-identical by construction. Overflow: `sum |h[m]| = 20,401`, so
`|Q[n]| <= floor(2 · 20,401 · X / 16,384) + 1 <= 2.5·X + 1` for
`|ref| <= X`, and `|G| <= 2048` caps the quadrature term at
`2·|Q[n]| + 1 <= 5·X + 3`; with the incumbent joint L1 bound the
residual stays inside int64 for any legal stream width; the
falsifier must still assert no overflow on crafted extremes (§6).
Crafted-stream surface is the selector bit plus incumbent refusals
and the `G` range refusal, fail-closed before allocation.
**Decode cost:** 16 nonzero table taps (odd m only) multiply-adds
per sample over incumbent kind 5 + cascade; O(62) reference
history, already retained. **Encode cost:** one 9-parameter
least-squares fit plus one exact trial (cascade + entropy
portfolio) per offered leaf; archival-only, wall time reported,
not gated.

**Diagnostic controls (frozen, reported, not gated):** (i) `|G|`
distribution on winning leaves, so a win with near-zero gain
(selection noise / pure cross-tap refit) is visible; (ii) win-rate
and saving split by frame decorrelation mode (0–4, inner mode for
6/7) and by incumbent LPC order; (iii) 16-bit/24-bit slices;
(iv) total `G` bits charged, cross-coefficient bit delta, and
fit-rejection count.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: refitted cross-coefficient
Exp-Golomb bits + `G` Exp-Golomb bits + cascade flags + entropy
payload, minus the incumbent's cross-coefficient bits + cascade
flags + payload (LPC/order/shift fields are identical and cancel;
byte-alignment padding charged inside the exact total-bit
comparison). Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H31 file the
variant can lose at most 1 bit per offered leaf, by construction).
No transmitted tables, menus, parameters, or counts beyond §2.5;
the basis table is fixed in the spec and charged to nobody.

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 10,000 offered leaves ⇒ selector tax 10,000 bits
= 1,250 B, i.e. 0.0014% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 20M, that
is 0.0181 bits/offered residual the quadrature term must save
beyond incumbent LPC + cross FIR + cascade pricing. The gain bits
are small (one Exp-Golomb value per winning leaf); dilution is the
real tax: if offered leaves are share `s` of the denominator,
advance needs 0.05%/`s` saving on offered bytes: `s = 0.30` ⇒
0.167%, `s = 0.15` ⇒ 0.333%.

## 4. Risks and interactions

(a) **Kind-5 redundancy (modal risk):** the 8 free cross taps plus
side-stream LPC may already harvest most interchannel coherence,
leaving the quadrature basis only the low-frequency phase slice;
§3 shows that slice must then save 0.167–0.333% on offered bytes at
illustrative dilution. (b) **D1 calibration:** free non-causal
cross-channel structure was rejected below its kill gate; H31 is
one constrained parameter, not a free tap vector, but the prior
that cross-channel headroom beyond kind 5 is thin stands.
(c) **Dilution:** only kind-5 leaves in stereo frames are offered;
mono files and non-kind-5 leaves contribute denominator but no
opportunity, and exact admission on short leaves shrinks effective
`s` further. (d) **Basis truncation:** 63-sample support with a
Hann-windowed table approximates quadrature only down to a few
hundred Hz and ripples above; true low-frequency phase structure
below that is partially missed — deliberate falsifier handicap, no
support search (§2.6). (e) **Zero reference history (§2.4):** the
quadrature term is partial for the first 62 samples of every
frame; no warm-up extension is bought to fix this. (f) **Frozen
LPC:** own-stream coefficients are not refitted jointly with the
quadrature term, so part of the coherence the LPC already absorbed
cannot be handed back; a joint refit would need its own
preregistration, not a post-hoc rescue. (g) **Interaction with
queue:** H13–H30 change residuals/entropy pricing on the same
leaves; H31 must be measured against the incumbent at its queue
position, not stacked silently onto earlier wins. Form-2
inheritance changes leaf costs and the offered set; no stacking in
the falsifier. (h) **Crafted-stream safety:** selector must fail
closed in old decoders; incumbent and `G`-range refusals precede
allocation; per-sample work is 16 multiply-adds with bounded int64
values (§2), so no crafted payload forces superlinear decode work
or residual blow-up. (i) Exact admission guarantees the measured
saving is ≥ −1 bit/offered leaf even for a neutral mechanism
(selection effect); the kill threshold, not zero, is therefore the
meaningful bar, and the `|G|`/mode win splits (§2 diagnostics)
must be reported so a selection-only, refit-only, or single-file
result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (table, support, delay, grids, bounds, offer rule, zero-history
  rule all frozen); a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.002%…+0.040% of denominator (−1,808…+36,165 B);
**P(advance ≥0.05%) ≈ 3%** — a prior, not a measurement. For: the
quadrature basis is a genuinely unread signal component — no
shipped or queued stage can express a frequency-independent 90°
interchannel phase shift at low frequencies, it costs one
transmitted parameter, exact admission caps loss at 1 bit/offered
leaf, and decode cost is 16 multiply-adds. Against: kind-5 taps +
side LPC plausibly harvest most coherence already (§4a, the
calibration that matters, reinforced by D1's rejection); dilution
to kind-5 stereo leaves demands 0.167–0.333% on offered bytes at
illustrative shares (§3); the truncated basis misses the lowest
frequencies where quadrature is most distinct (§4d); and the LPC
is deliberately not refitted (§4f). 3% rather than higher because
the unique margin is one phase slice of a signal the incumbent
already reads in phase, on a diluted subset of leaves.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H31 falsifier at its queue position behind H13–H30; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H30 variants. Real licence-verified data only: the frozen
   held-out 33 as-is; no synthetic audio, no downloads, no tuning
   on held-out (every parameter above is frozen before the run).
2. Implementation in scratch worktree only: selector + quadrature
   prediction + syntax exactly as §2, offered leaves per §2.1,
   admission against final incumbent leaf payload, all bits
   charged. Unit checks before any encode: (i) `G = 0` with
   incumbent cross coefficients ⇒ residuals bit-identical to
   incumbent; `Q[n]` matches the §2.2 table on a hand-computed
   reference (impulse, DC — `Q` must be 0 for constant `ref` away
   from frame start — and zero-history ramp over the first 62
   samples); (ii) round-trip decode SHA-256 equality on synthetic
   leaves — silence, DC, full-scale alternating, impulse train,
   maximum gain `|G| = 2048`, no int64 overflow and the §2 `|Q|`
   bound on crafted extremes; (iii) selector=0 files byte-identical
   to incumbent; (iv) incumbent-bound- and `G`-range-violating
   payloads refused before allocation; (v) old decoder refuses
   selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, `|G|` distribution, decorrelation-mode /
   order win split, total `G` bits, cross-coefficient bit delta,
   fit-rejection count, per-file table, 16-bit/24-bit slices,
   encode/decode wall time. No parameter, scope, or threshold
   changes after seeing any partial number; a crashed/interrupted
   run resumes via checkpoint, never restarts with altered
   settings.
4. Verdict by §5 only. Kill/undecided ⇒ H31 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
