# Wave231 Track2 — H26 preregistration: continuous decorrelation-coefficient trajectory k(t)

Scratch only (`~/workspace/flitzsound-work/wave231/track2/`). Repo
read-only at freeze F `ed230ad`; no edit/commit/build/encode/download/
training this track. Standing: held-out e8 90,411,667 B, −5.36% vs
FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain claimed; nothing
measured; NOT run.** Written before any H26 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind the
H13–H25 queue.

Family: **stereo-transform structure** — the generalized
decorrelation coefficient becomes a smooth function of time inside
one frame, instead of one constant per frame. It is not a
transmitted menu/elision variant (H18–H23), not harmonic generation
(H24), and not a bitplane scan reordering (H25).

## 0. Duplication check (H1–H25 + integrated/closed + B/C/D/E)

Sources read/grepped this track (read-only): `wave220–230/track2/*.md`
titles/§0 lists (H15–H25; H24 wave229 and H25 wave230 DESIGN.md read
directly); repo `docs/FORMAT.md` frame/decorrelation syntax and
Exp-Golomb definitions, `docs/CODEC.md` stereo sections,
`docs/EXTREME.md` B/C/D/E headings.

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
two-phase significance/refinement bitplane scan.

Keyword grep (verified by `check_wave231_track2.py`, novelty globs
bounded to waves ≤230 so later waves cannot rot the check):
"decorrelation-coefficient trajectory", "piecewise-linear
decorrelation", "continuous decorrelation coefficient",
"balance-trajectory decorrelation" — no hit in prior
`wave*/track2/*.md` (≤wave230) or repo `docs/CODEC.md` /
`EXTREME.md` / `FORMAT.md`.

Candidate families considered and rejected as already covered:
frame-boundary state carryover (H5 entropy-state inheritance, C8
state-carryover pricing, adaptation persistence measured negative,
and it would break frame independence/seeking); gain-envelope
side-info joint optimization (C2 explicit scale-envelope side
channel, prototyped/closed; B14 amplitude trend);
silence/noise-floor special modes (constant/verbatim/sparse-PCM
lanes, D10 quantized-state, E11 dither-seed); inter-frame predictor
coefficient delta coding (coefficient inheritance / delta-from-
previous is the gated form-2 territory, measured −0.026%/−0.027%
in EXTREME.md — H26 must not pre-empt it). Channel-energy-ratio /
balance trajectory coding is the uncovered one, and H26 is its
predictor-domain form: the transmitted trajectory is the
decorrelation coefficient itself, not an entropy scale.

Adjacent recorded items, distinguished honestly:

- **Per-segment decorrelation mode switching (CODEC.md, 2026-12-16,
  negative, not integrated):** discrete mode + fitted `k` per fixed
  block (8192–65536), with per-block wasted-bits and segment-tree
  resets; −0.054% total at block 16384 on three 20 s excerpts at e6
  (pop −0.318%, Komiku −0.006%, Haydn 0%), per-file oracle block
  choice −0.074%, verdict below its 0.3% format-change gate, with
  the note that larger blocks helping pop monotonically suggests
  much of the remaining delta is segment-root re-trial rather than
  mode switching. H26 differs in kind, not degree: one mode
  (generalized), one segment tree per stream, one wasted-bits
  count per stream, **no resets anywhere**; only `k` varies, and it
  varies continuously (piecewise-linear, §2) at a 4096-sample knot
  spacing finer than any block tried, so there is no block-boundary
  discontinuity in the transform and no reset tax to pay back. The
  negative result is H26's main calibration against optimism (§5),
  not a measurement of H26.
- **C1 coefficient-trajectory LPC:** interpolates within-stream LPC
  tap sets between two endpoints. H26 interpolates the single
  cross-channel decorrelation coefficient at many knots; LPC taps,
  cascade, and entropy coding are incumbent. Different coefficient,
  different signal, different syntax.
- **E10 shared-coefficient mid-to-side predictor:** side leaf reuses
  mid LPC coefficients scaled by one charged gain. H26 shares no
  LPC coefficients and transmits no gain; it changes the
  sample-domain transform before either stream is predicted.
- **Kind-5 cross-channel FIR / stereo residual cross-prediction
  (negative as replacement):** fixed per-leaf taps reading the other
  stream's samples/residuals. H26 adds no taps and reads no other
  stream at prediction time; the other channel enters only through
  the incumbent decorrelation inverse, with a time-varying `k`.
- **H8 inter-channel delay / C6 fractional delay:** time shift, not
  coefficient trajectory; measured negative, untouched.
- **C2 scale envelope / C3 shape prior:** probability-domain side
  information. H26 transmits no scale/shape; residuals themselves
  change because the transform changes.
- **H18–H23 menus/elision, H24, H25:** no menu index, no elided
  bits, no new predictor input signal, no scan reordering. The only
  new syntax is knot deltas (§3).
- **Form-2 coefficient inheritance:** H26 knots are intra-frame,
  reference no previous frame/leaf, and preserve frame
  independence and seeking exactly.

## 1. Observation

FORMAT.md decorrelation mode 4 is `side = L - floor(k*R/1024)`,
`mid = R + floor(side/2)`, with one Q10 coefficient `k`
(−2048..2048) per frame; mode 1 (mid/side) is the special case
`k = 1024`. Stereo balance/correlation drifts inside a frame
(panning, entries, reverb balance, mastering automation), so a
single `k` is a compromise: samples far from the frame-average
balance carry avoidable side energy. The one measured attempt to
track this (per-segment switching, §0) paid segment-tree and
wasted-bits resets per block and still netted −0.054% on its
three-excerpt slice, concentrated in electronic material with
locally varying stereo correlation. Whether removing the reset tax
and the transform discontinuity — keeping only the drifting
coefficient — is worth ≥0.05% whole-file after exact admission is
unmeasured; the incumbent per-frame `k` search, cross-FIR, and
adaptive cascade already absorb much of the drift, which is the
main calibration against optimism.

## 2. H26 mechanism (frozen as preregistered)

Per offered frame, an exact-admitted candidate against the
**final** incumbent frame payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties → incumbent.

1. **Offered frames (frozen):** stereo frames whose final incumbent
   payload is a plain frame (not sparse-PCM wrapper mode 5, not
   DP-segmented mode 6, not swapped-order mode 7) with
   decorrelation mode 1 or 4, and frame length `n >= 8192` samples.
   All other frames pay nothing. Offered-frame count and offered
   byte share `s` are reported as part of the result.
2. **Transform (frozen):** knots at sample positions
   `0, 4096, 8192, …, n` (final knot at `n`; a 65536-sample frame
   has 17 knots and 16 deltas). Knot values `k_j` are Q10 integers
   in [−2048, 2048]. For sample `t` in segment `j` of length `m_j`
   at phase `p = t - 4096*j` (0 ≤ p < m_j):
   `k(t) = k_j + floor_div((k_{j+1} - k_j) * p, m_j)`, where
   `floor_div` is mathematical floor division (also for negative
   numerators). Then `side[t] = L[t] - floor(k(t)*R[t]/1024)`,
   `mid[t] = R[t] + floor(side[t]/2)` — incumbent mode-4 formulas
   with `k(t)` in place of constant `k`. Stream widths are the
   incumbent mode-4 widths (`bps+1`, `bps+2`); wasted-bits counts
   are recomputed per stream exactly as incumbent.
3. **Knot fitting (frozen encoder procedure):** initialize all
   knots to the incumbent `k` (mode 4) or 1024 (mode 1). Two
   coordinate-descent rounds over knots in order; for each knot,
   try offsets {−64, −32, −16, −8, −4, −2, −1, 0, +1, +2, +4, +8,
   +16, +32, +64} added to the current knot value (clamped to
   [−2048, 2048], duplicates skipped), scoring each by the proxy
   objective `Σ (Δmid[t])² + (Δside[t])²` over first differences
   of the transformed streams (exact int64 accumulation with
   __int128 intermediate; first sample of the frame excluded).
   Keep the offset minimizing the objective; ties keep the smaller
   |offset|, then the smaller offset. No other fitting, no
   per-material tuning. The proxy is a search heuristic only;
   admission (5) is exact, so proxy mismatch can only lose the
   trial, never corrupt the accounting.
4. **Downstream (frozen):** the transformed mid/side streams go
   through the identical incumbent downstream search (same effort,
   segment search, predictor portfolio, cascade, entropy methods,
   winner-only finals) as a mode-4 frame. A **constant-knot control**
   (all knots forced to the initial value, same pipeline) is run
   alongside in the falsifier and must reproduce the incumbent
   frame bits plus exactly the §3 syntax tax; any other difference
   is a re-trial confound and invalidates attribution until
   explained (the per-segment-switching lesson, §0).
5. **Syntax:** 1 selector bit per offered frame, charged even when
   the incumbent wins. Selector 0 = incumbent payload unchanged.
   Selector 1 = `se(k_0)` followed by `se(k_{j+1} - k_j)` for each
   subsequent knot (signed Exp-Golomb per FORMAT.md), then the two
   streams exactly as a mode-4 frame. Decoders must refuse any
   reconstructed `k_j` outside [−2048, 2048] and any knot delta
   outside [−1024, 1024]. No other syntax. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest must bind the trial
   flag.

**Decoder determinism:** integer-only, no floating point; `k(t)`
needs one multiply-add and one floor-division by a segment length
(≤4096) per sample, or incremental update per segment — either is
normatively identical if specified as the closed form above.
Inverse: `R = mid - floor(side/2)`, `L = side + floor(k(t)*R/1024)`,
exact by construction. No new lengths/counts; crafted-stream
surface is the selector plus bounded knot values, refused
fail-closed as in (5). Frame independence, seeking, CRC-32C /
SHA-256 verify-by-readback unchanged. **Decode cost:** ~2 integer
ops/sample above incumbent mode 4; no extra arithmetic-coder steps,
no extra memory beyond the knot list (≤ 17 values at 65536 samples,
scaling as n/4096 + 1). **Encode cost:** proxy fitting is
2 rounds × knots × ≤15 offsets × segment span ≈ 30 transform
evaluations per sample in the worst case if done naively (segment-
local evaluation reduces this to the two segments adjacent to each
knot), plus one extra exact downstream trial per offered frame —
archival-only, wall time reported, not gated.

## 3. Exact side-info accounting

Per offered frame: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning frame: `se(k_0)` + Σ `se(delta_j)`
bits, minus the incumbent's `se(k)` bits when the incumbent was
mode 4 (mode-1 incumbents transmit no coefficient, so the full
knot syntax is charged). `se` lengths (FORMAT.md mapping
0,+1,−1,+2,−2,… → ue(0),ue(1),ue(2),…): se(0)=1 bit, se(±1)=3,
se(±2)=5, se(±4)=7, se(±8)=9, se(±16)=11, se(±32)=13 bits.
Everything else — wasted-bits counts, segment trees, payload
lengths, byte-alignment padding — is charged inside the exact
total-bit comparison. Admission: variant wins iff
`variant_total_frame_bits < incumbent_total_frame_bits` (selector
charged to the file either way, so against a no-H26 file the
variant can lose at most 1 bit per offered frame, by construction).

Illustrative (arithmetic verified by checker; frame counts **not**
asserted): 2,000 offered frames ⇒ selector tax 2,000 bits = 250 B,
i.e. 0.00028% of the denominator. A winning 65536-sample frame with
16 deltas of |delta| ≤ 2 pays ≤ 1 + 16×5 = 81 knot bits ≈ 10 B
before the mode-4 `se(k)` credit — the syntax tax cannot decide
the gate; only whether drifting `k` actually shrinks residuals
can. Dilution: if offered frames are share `s` of the denominator,
advance needs 0.05%/`s` saving on offered bytes: `s = 0.5` ⇒
0.10%, `s = 0.25` ⇒ 0.20%. Advance in bits is 45,206 × 8 =
361,648 bits that must come from balance-drift tracking alone.

## 4. Risks and interactions

(a) **Adjacent negative (modal risk):** per-segment switching
netted only −0.054% on three excerpts and ~0% on two of them; if
that delta was mostly segment-root re-trial (as CODEC.md itself
suggests) rather than balance tracking, H26's true effect is near
zero and the constant-knot control (§2.4) will show it. (b)
**Cascade/cross-FIR absorption:** NLMS/sign-sign adaptation and
kind-5 taps already track slowly varying cross-channel structure
causally; encoder-fitted lookahead knots may add nothing they have
not taken. (c) **Proxy mismatch:** first-difference energy is the
incumbent pre-rank, not exact bits; knots optimal for the proxy
may be neutral or harmful in exact bits, and exact admission then
rejects the frame — safe, but it caps the measured effect below
the mechanism's ceiling. An exact-bits knot search is a different
hypothesis needing its own preregistration. (d) **Offered-share
cap:** mode 6/7 and non-mode-1/4 frames are excluded; wherever DP
segmentation or swapped order wins, `s` shrinks and the required
per-offered-byte saving rises (§3). Reported `s` is part of the
result, not a post-hoc excuse. (e) **Interaction with queue:**
H24/H25 change residuals/entropy pricing on the same frames; H26
must be measured against the incumbent at its queue position, not
stacked silently onto H13–H25 wins. Form-2 inheritance is
intra-frame-orthogonal but changes leaf costs; no stacking in the
falsifier. (f) **Crafted-stream safety:** selector must fail closed
in old decoders; knot reconstruction must refuse out-of-range
values before narrowing (FORMAT.md Exp-Golomb rule); `k(t)`
interpolation must not leak into mode 6/7 inner-mode paths sharing
decorrelation helpers — leakage is a finding against H26 as
registered, not licence to widen scope. (g) Exact admission
guarantees the measured saving is ≥ −1 bit/offered frame even for
a neutral mechanism (selection effect); the kill threshold, not
zero, is therefore the meaningful bar, and per-frame win-rate plus
knot-delta histogram must be reported alongside bytes so a
selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (knot spacing, offset set, proxy, offer rule all frozen); a
  deeper variant needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.005%…+0.060% of denominator (−4,521…+54,247 B);
**P(advance ≥0.05%) ≈ 10%.** For: the one adjacent measurement
(per-segment switching) was already −0.054% on its slice *while
paying* resets and transform discontinuities that H26 structurally
avoids, and −0.318% on the electronic excerpt where balance
actually drifts; knot syntax tax is provably negligible (§3);
exact admission caps loss at 1 bit/offered frame; 4096-sample
knots track drift four times finer than the finest block tried
(8192, which was worse than 16384 under resets — H26 has no reset
reason for that ordering). Against: two of three excerpts gained
~0% from switching, suggesting most held-out material has no
exploitable balance drift beyond per-frame `k` + cross-FIR +
cascade; the −0.054% may be mostly re-trial artefact; proxy-fitted
knots may not convert to exact bits; and the offered share excludes
mode 6/7 frames. 10% rather than H25's 9% because there is a
positive adjacent measurement on real material; not higher because
that measurement's own write-up attributes much of it to a
confound H26's control arm may expose as the whole effect.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders the
   H26 falsifier at its queue position behind H13–H25; RAM/protocol
   floors per standing supervision rules; no stacking with
   H13–H25 variants.
2. Implementation in scratch worktree only: selector + knot syntax
   + `k(t)` transform exactly as §2, offered frames mode 1/4 plain
   stereo `n >= 8192`, admission against final incumbent frame
   payload, all bits charged. Unit checks before any encode:
   (i) constant knots reproduce incumbent mode-4 transform
   bit-exactly on synthetic stereo; (ii) round-trip decode SHA-256
   equality including negative-`side` floor-division cases and
   final partial segment; (iii) selector=0 files byte-identical to
   incumbent; (iv) out-of-range knot/delta refused; (v) old
   decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered frame, constant-knot control arm (§2.4) reported beside
   the variant arm; report total saving bytes vs 18,082 / 45,206
   gates, offered-frame count, offered share `s`, win-rate,
   knot-delta histogram, per-file table, 16-bit/24-bit slices,
   encode/decode wall time. No parameter, scope, or threshold
   changes after seeing any partial number; a crashed/interrupted
   run resumes via checkpoint, never restarts with altered
   settings.
4. Verdict by §5 only. Kill/undecided ⇒ H26 closed as registered,
   negative result recorded with numbers; advance ⇒ landing
   proposal to Greg with format-change/old-decoder-refusal
   evidence, still no release/tag without his permission.
5. Cross-check: independent re-decode of every winning file with a
   second implementation path (Python FORMAT.md decoder extended
   in scratch) before any number is reported as verified.

**No gain claimed. NOT run.**
