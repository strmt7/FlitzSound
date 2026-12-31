# Wave233 Track2 — H28 preregistration: frequency-warped LPC predictor lane

Scratch only (`~/workspace/flitzsound-work/wave233/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H28 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H27 queue.

Family: **predictor structure** — the unit delays of the LPC FIR are
replaced by a chain of first-order allpass sections, so the predictor
basis is a frequency-warped (dispersive) delay line that resolves low
frequencies more finely than high frequencies at the same order. It is
not a transmitted menu/elision variant (H18–H23), not harmonic
generation (H24), not a bitplane scan reordering (H25), not a
decorrelation-coefficient trajectory (H26), and not a zero-run token
lane (H27).

## 0. Duplication check (H1–H27 + integrated/closed + known negatives)

Sources read/grepped this track (read-only): `wave220–232/track2/*.md`
titles/§0 lists (H15–H27; H27 wave232 DESIGN.md read directly);
repo `docs/FORMAT.md` predictor-kind syntax (kinds 0–7, LPC fields,
coefficient inheritance), `docs/CODEC.md` / `docs/EXTREME.md` /
`docs/NEURAL.md` headings and keyword greps below.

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
entropy lane.

Keyword grep (verified by `check_wave233_track2.py`, novelty globs
bounded to waves ≤232 so later waves cannot rot the check):
"frequency-warped", "warped LPC", "warped linear prediction",
"allpass chain", "dispersive delay", "warp factor" — no hit in prior
`wave*/track2/*.md` (≤wave232) or repo `docs/CODEC.md` /
`EXTREME.md` / `FORMAT.md` / `NEURAL.md`. ("warped" alone hits only
B4's beat-grid *time*-warped bar template and "allpass" only C6's
fractional-delay interpolation in EXTREME.md; neither is this
mechanism.)

Adjacent recorded items, distinguished honestly:

- **H7 monotone warp:** an amplitude-domain monotone bijection on
  values. H28 warps the *frequency axis of the delay operator*; no
  value bijection anywhere. (The related Gray/inverse-Gray bijection
  family was already measured negative in NEURAL.md and is untouched.)
- **C6 fractional-sample interchannel delay:** one allpass
  interpolator realising a fractional delay of the *other* channel.
  H28 is a same-stream chain of allpass sections forming the whole
  predictor basis; no interchannel signal, no fractional lag.
- **E2 sparse tap-geometry menu / E3 one free long sparse tap / H4
  sparse long-lag taps / D6 harmonic-comb sparse FIR:** tap *positions*
  in an ordinary unit-delay line. H28 keeps dense taps 1..p but
  changes what a "delay" is; its basis functions are IIR (each tap
  has an exponentially decaying tail over all past samples), which no
  sparse FIR tap set can express.
- **C1 coefficient-trajectory LPC:** coefficients vary over the leaf
  on a unit-delay basis. H28 coefficients are constant per leaf; the
  basis itself is warped. (H26 is the same distinction for the
  decorrelation coefficient.)
- **H3 backward-adaptive LPC / H10 IRLS LPC / H12 lag-windowed LPC
  (killed):** adaptation rule, estimation criterion, and estimation
  window respectively, all on the unit-delay basis. H28 keeps
  forward OLS estimation on the exact decoder basis (§2.3); only the
  basis changes.
- **H13 nonlinear sign/envelope taps / D3 quadratic Volterra / H24
  harmonic generation:** nonlinear functions of past samples added to
  a linear predictor. H28 is purely linear in past samples; the
  novelty is the linear basis, not a new nonlinear input.
- **C9 reversible lapped transform / E4 polyphase predictors / C10
  cross-band prediction:** block transform / interleaved substreams /
  band-split prediction. H28 is a single causal recursive basis at
  the original sample rate, no blocks, no bands, no interleaving.
- **Integrated OLS LPC + DDS (incumbent):** order/shift/coefficient
  search on unit delays, exact-size admitted. H28 is a competing
  leaf lane admitted by exact size against the final incumbent leaf;
  DDS search space is unchanged. Coefficient inheritance / form-2
  territory is untouched (inheritance leaves are not offered, §2.1).
- **Pooled/component compression (closed negative), D1 non-causal
  FIR (rejected below kill gate), standalone MLP/GRU/CTW/fractal/
  companding (negative):** H28 is intra-leaf, strictly causal
  (taps depend only on samples before `n`, §2.2), no cross-song
  sharing, no learned model, no self-similarity assumption.
- **H18–H22 menus:** H28 transmits no index into a frozen menu of
  entropy/mixer parameters and retunes nothing downstream. The
  transmitted λ code (§2.4) is a predictor parameter of the same
  status as the incumbent order/shift fields, fitted per leaf and
  charged in full; cascade flags and entropy method stay incumbent.

## 1. Observation

Music spectra are strongly low-frequency-weighted, yet the incumbent
LPC basis spends its ≤32 taps uniformly over frequency: unit delays
give the same frequency resolution at 15 kHz as at 150 Hz. A warped
delay line with warp factor λ > 0 concentrates basis resolution at
low frequencies (where most energy and most predictable structure
live) at the price of coarser high-frequency resolution, so at equal
order the warped basis spans a different — for 1/f-like spectra,
better-aligned — subspace than the polynomial (unit-delay) basis, and
may also reach equal residual entropy at lower order, saving
coefficient bits. Whether that alignment survives the incumbent
stack (OLS order-32 + NLMS/sign-sign cascade with orders to 1024,
which already supplies long adaptive memory) is exactly what the
falsifier measures. Exact per-leaf admission caps the downside at
the selector tax (§3).

## 2. H28 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the **final**
incumbent leaf payload (after all winner-only finals; the D1
lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** leaves whose final incumbent
   predictor kind is 3 (LPC) with order ≥ 1. Kind 4/5/7 leaves
   (LPC on a pitch/cross/template-transformed sequence), kind 6,
   fixed/constant/verbatim, and kind-3 order-0 coefficient-
   inheritance leaves pay nothing and are not offered. Offered-leaf
   count, offered residual count, and offered byte share `s` are
   reported as part of the result.
2. **Warped basis (frozen, exact integer spec):** warp factor
   `λ = L/256` with `L ∈ {32, 64, 96, 128, 160}`, i.e.
   λ ∈ {0.125, 0.25, 0.375, 0.5, 0.625}. Chain states
   `s_0[n] = x[n]` (the wasted-bit-shifted stream values the
   incumbent LPC sees) and for `k = 1..p-1`
   `s_k[n] = s_{k-1}[n-1] − λ·s_{k-1}[n] + λ·s_k[n-1]`
   (the allpass section `A(z) = (z^-1 − λ)/(1 − λ·z^-1)` applied
   `k` times). Predictor taps at sample `n` are
   `t_k[n] = s_{k-1}[n-1]` for `k = 1..p`, so every tap depends
   only on samples before `n` (strictly causal; at λ = 0 this
   reduces exactly to incumbent taps `x[n-k]`, a built-in sanity
   identity). States are Q16 fixed point in int64:
   `S_0[n] = x[n] << 16`, and
   `S_k[n] = S_{k-1}[n-1] − ((L·S_{k-1}[n]) >> 8) + ((L·S_k[n-1]) >> 8)`
   with arithmetic (floor) shifts. Taps are rounded to sample scale:
   `t_k[n] = (S_{k-1}[n-1] + 32768) >> 16` (arithmetic shift).
   Prediction is then the incumbent form
   `floor((sum q_k·t_k[n] + 2^(shift-1)) / 2^shift)`, so the
   incumbent coefficient L1 bound
   `sum |q_k| <= min(64·2^shift, 2^22)` keeps accumulation inside
   int64 exactly as shipped. State magnitude: |S_k| stays within
   ~2^16·max|x| (allpass, |λ| < 1; feedback rounding error decays
   with pole λ), so `L·S_k` fits int64 with wide margin for any
   legal stream width; the falsifier must still assert no overflow
   on crafted extremes (§6).
3. **Chain initialisation (frozen):** leaf-local. States start at
   zero and are pre-rolled over the `W = 2048` stream samples
   immediately before the leaf (fewer at frame start; samples before
   the frame are zero, as in incumbent warm-up). Encoder and decoder
   run the identical pre-roll over identical decoded samples, so
   taps are bit-identical; frame independence and seeking are
   intact, and no state crosses leaf or frame boundaries (not H5).
4. **Syntax:** 1 selector bit per offered leaf, charged even when
   the incumbent wins. Selector 0 = incumbent leaf unchanged.
   Selector 1 = `u3` λ code (0–4 for the grid above; codes 5–7
   must be refused), `u6` order `p` (1–32; 0 and 33–63 refused —
   no inheritance form), `u5` shift (8–20, as incumbent), then `p`
   signed Exp-Golomb coefficients `q_k` under the incumbent L1
   bound and per-coefficient refusal, then the incumbent kinds-2–7
   NLMS/cascade flags and entropy header, unchanged in form. The
   candidate replaces the incumbent kind field + LPC fields in the
   exact comparison; cascade configuration and entropy method are
   re-trialled by exact size over the incumbent portfolio (encoder-
   only cost), not inherited blindly. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest must bind the trial
   flag.
5. **Encoder search (frozen):** λ grid above (5) × order
   `p ∈ {12, 16, 24, 32}` × shift ∈ {12, 15, 18} = 60 candidates
   per offered leaf. Coefficients: OLS (float64 normal equations,
   diagonal loading `1e-6 · trace/p`; singular system ⇒ candidate
   skipped) fitted on the **exact integer taps** `t_k[n]` the
   decoder will use, then `q_k = round(a_k · 2^shift)`; candidates
   violating the L1 bound are discarded, not clipped. Screening:
   rank by exact coefficient-field bits + `n · H0` where `H0` is
   the empirical order-0 entropy of the candidate residual
   sequence; exact-trial the best 2 (full cascade + entropy
   portfolio) and admit by §2's rule. No other λ, order, shift, or
   screening variant may be tried after seeing any partial number.

**Decoder determinism:** integer-only, no floating point, no
cross-leaf state; pre-roll is over already-decoded samples.
Crafted-stream surface is the selector, λ-code/order/shift
refusals, and the incumbent L1 bound, all fail-closed before
allocation. **Decode cost:** O(p) state updates per sample
(p ≤ 32) plus the 2048-sample pre-roll per winning leaf —
comparable to incumbent LPC + cascade, no extra memory beyond
32 int64 states. **Encode cost:** 60 OLS fits + 2 exact trials per
offered leaf; archival-only, wall time reported, not gated.

**Diagnostic controls (frozen, reported, not gated):** (i) win-rate
and saving split by chosen λ and order, so a λ→smallest-grid
collapse (basis ≈ incumbent, wins = selection noise) is visible;
(ii) 16-bit/24-bit slices; (iii) coefficient-bits delta vs incumbent
on winning leaves, separating basis gain from order-reduction gain.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or not
the variant wins. Per winning leaf: 3 bits (λ code) + 6 bits
(order) + 5 bits (shift) + coefficient Exp-Golomb bits + cascade
flags + entropy payload, minus the incumbent's kind field + LPC
fields + cascade flags + payload (credited inside the exact
total-bit comparison; byte-alignment padding likewise charged
inside it). Admission: variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits` (selector
charged to the file either way, so against a no-H28 file the
variant can lose at most 1 bit per offered leaf, by construction).
No transmitted tables, menus, or counts beyond §2.4.

Illustrative (arithmetic verified by checker; leaf/residual counts
**not** asserted): 20,000 offered leaves ⇒ selector tax 20,000 bits
= 2,500 B, i.e. 0.0028% of the denominator. Advance is
45,206 × 8 = 361,648 net bits. If offered residuals were 40M, that
is 0.0090 bits/offered residual that the warped basis must save
beyond incumbent OLS-LPC + cascade pricing. Dilution: if offered
leaves are share `s` of the denominator, advance needs 0.05%/`s`
saving on offered bytes: `s = 0.5` ⇒ 0.10%, `s = 0.25` ⇒ 0.20%.
The selector tax cannot decide the gate; only whether the warped
basis actually beats the unit-delay basis after the cascade can.

## 4. Risks and interactions

(a) **Cascade dilution (modal risk):** the NLMS/sign-sign cascade
behind the LPC stage already adapts orders to 256/1024 over the
residual; whatever long-memory low-frequency structure warped taps
capture, the cascade may already be capturing from unit-delay
residuals, leaving H28 only selection noise below the kill gate.
(b) **High-frequency price:** λ > 0 coarsens high-frequency basis
resolution; bright/percussive leaves should lose and be rejected by
exact admission — but if most denominator bytes are such leaves,
`s` effectively shrinks to the tonal subset and dilution (§3)
decides. (c) **Tap quantisation:** rounding taps to sample scale
(§2.2) injects ~0.5 LSB tap noise the OLS fit sees exactly (it fits
the integer taps), so this is priced, not hidden — but it does cap
how finely the basis can express small high-frequency components.
(d) **Pre-roll transient:** 2048 pre-roll samples at λ ≤ 0.625 make
the zero-init transient negligible (pole λ, decay λ^2048 ≈ 0), but
leaves near frame start get a shorter pre-roll and a genuinely
different (still decoder-identical) basis; wins there are reported
in the per-file table, not pooled silently. (e) **Interaction with
queue:** H13–H27 change residuals/entropy pricing on the same
leaves; H28 must be measured against the incumbent at its queue
position, not stacked silently onto earlier wins. Form-2
inheritance changes leaf costs and the offered set; no stacking in
the falsifier. (f) **Crafted-stream safety:** selector must fail
closed in old decoders; λ/order/shift/L1 refusals (§2.4) must
precede allocation; state recursion is O(p) per sample with
bounded int64 states, so no crafted payload forces superlinear
decode work. (g) Exact admission guarantees the measured saving is
≥ −1 bit/offered leaf even for a neutral mechanism (selection
effect); the kill threshold, not zero, is therefore the meaningful
bar, and the λ/order win split (§2 diagnostics) must be reported so
a selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (λ grid, orders, shifts, pre-roll, screening, offer rule all
  frozen); a deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.006%…+0.055% of denominator (−5,425…+49,726 B);
**P(advance ≥0.05%) ≈ 5%.** For: the warped basis is a genuinely
different subspace, not a retune — no shipped stage can express IIR
allpass-chain taps, and the low-frequency concentration matches
where musical energy/predictability actually is; syntax tax is
provably negligible (§3); exact admission caps loss at 1 bit/offered
leaf; lower-order wins would additionally save coefficient bits.
Against: incumbent OLS at order 32 is already a strong in-sample
fit, and the adaptive cascade behind it (orders to 1024) is
precisely a long-memory low-frequency learner, so the residual
structure H28 targets may already be harvested; warped-LPC's known
wins in the literature are mostly at low order and under perceptual
weighting, neither of which holds here; and the frozen λ grid tops
out at 0.625, so strongly tonal material wanting larger λ is
unserved by design. 5% rather than H27's 7% because H27 priced a
statistic no context could express at all, whereas H28 competes
head-on with the strongest incumbent stage (OLS-LPC + cascade) on
its own turf.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H28 falsifier at its queue position behind H13–H27; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H27 variants. Real licence-verified data only: the frozen
   held-out 33 as-is; no synthetic audio, no downloads.
2. Implementation in scratch worktree only: selector + warped basis
   + syntax exactly as §2, offered leaves per §2.1, admission
   against final incumbent leaf payload, all bits charged. Unit
   checks before any encode: (i) λ = 0 identity — warped taps equal
   incumbent taps `x[n-k]` exactly on synthetic sequences;
   (ii) round-trip decode SHA-256 equality on synthetic leaves —
   silence, DC, full-scale alternating, impulse train, leaf at
   frame start (short pre-roll), `p = 32`, λ = 0.625 extremes, no
   int64 overflow; (iii) selector=0 files byte-identical to
   incumbent; (iv) λ codes 5–7, order 0/33–63, shift outside
   8–20, and L1-violating payloads refused; (v) old decoder refuses
   selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206 gates,
   offered-leaf count, offered residual count, offered share `s`,
   win-rate, λ/order win split, coefficient-bits delta, per-file
   table, 16-bit/24-bit slices, encode/decode wall time. No
   parameter, scope, or threshold changes after seeing any partial
   number; a crashed/interrupted run resumes via checkpoint, never
   restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H28 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
