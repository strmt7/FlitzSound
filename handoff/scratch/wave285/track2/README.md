# Wave285 Track2 — H80 preregistration: decoder-derivable trailing residual mode share (modal concentration) context lane

Scratch only (`~/workspace/flitzsound-work/wave285/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H80 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **one extra decoder-known binary context key, derived
from the mode share (modal concentration) of the trailing
residuals: samples whose last 64 already-decoded residuals in
the same leaf contain some single residual value at least 16
times — a concentrated, one-value-dominant regime — are priced
in a split context state for their significance and refinement
bits; all other samples, and every sign bit, keep the incumbent
key un-split.** The identity of the modal value is deliberately
discarded: only how concentrated the trailing histogram is at
its peak enters the key. Predictor, coefficients, scan order,
residual values, arithmetic coder and every other context would
be incumbent; the only format addition would be a 1-bit selector
per offered leaf (§3), charged inside exact-size admission. No
model would be learned or trained, no parameter fitted or
transmitted, and nothing would cross a leaf, channel, track, or
pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤284 only**
(`for n in range(1, 285)` over `wave{n}/track2/*.md`), plus repo
`docs/*.md` and top-level `*.md` read-only, plus the supervision
log (`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`)
lines referencing waves ≤284 only. No unbounded `wave*` glob is
used anywhere, so wave285 itself (this file) cannot break
checker re-runs: the bound is frozen at 284 (anti-rot).

Recovered prior titles: H1 predictive coding of leaf
side-information, H2 causal mixture-of-experts, H3
backward-adaptive LPC refinement, H4 sparse long-lag taps, H5
entropy-state inheritance + flush carry, H6 range truncation +
predicted-value context, H7 monotone warp predictor, H8
inter-channel long/fractional delay, H9 exact-pattern segment
modes, H10 entropy-objective (IRLS) LPC, H11 arithmetic-payload
tail truncation, H12 lag-windowed autocorrelation LPC, H13
nonlinear feature taps, H14 time-reversed causal leaf, H15 fused
sign pass on predictor trajectory, H16 frozen population priors,
H17 nibble-symbol arithmetic, H18 mixer-weight menu, H19 residual
intercept menu, H20 cascade stage-order permutation, H21
bitplane adaptation-rate menu, H22 context-granularity menu,
H23 max-plane elision, H24 cross-band harmonic correction, H25
two-phase significance/refinement scan, H26 decorrelation
trajectory k(t), H27 zero-run token, H28 frequency-warped LPC,
H29 median-clamped LPC, H30 pole-zero ARMA, H31 Hilbert
quadrature, H32 triangular-LFO modulated delay, H33
fractional-difference hyperbolic taps, H34 morphological
envelope-centre pull, H35 Burrows–Wheeler permutation, H36
log-domain GARCH conditional-variance context, H37
distance-transform context, H38 set-partitioning significance
tree, H39 changepoint segment-age context, H40 top-share
magnitude-dominance, H41 left/right mass-asymmetry, H42
own-magnitude-tier refinement, H43 leaf-position quartile, H44
same-plane previous-bit, H45 next-sample magnitude mirror, H46
previous-bit model-surprise, H47 context visit-gap, H48
parent-bit refinement, H49 excess-over-neighbourhood-max, H50
Gray-coded zigzag, H51 temperature recalibration, H52
streak-length, H53 prediction-bias cancellation, H54
entropy-context-state reset, H55 sign-pair deferral, H56
delay-embedding nearest-neighbour, H57 coset-syndrome sign
binning, H58 signed-digit redundant representation, H59
sorted-gap + permutation-rank, H60 modular wrap-around
remapping, H61 parent-marginal partial pooling,
H62 low-plane raw-bit bypass, H63 prediction-gain ramp,
H64 pair coefficient descent, H65 damped-sinusoid atoms,
H66 move-to-front recoding, H67 previous-residual 2-adic
valuation, H68 Haar lifting, H69 diagonal previous-sample
higher-plane bit, H70 higher-part popcount threshold, H71
sign-concordance sign-bit, H72 online running-median
(quantile-tracker) magnitude context, H73 trailing residual
excess-kurtosis (fourth-moment tail-heaviness) context, H74
trailing residual lag-1 serial-correlation rho1 context, H75
trailing half-window energy-slope (rising-energy) context, H76
trailing residual cubic-asymmetry (third-moment skewness)
context, H77 trailing residual turning-point (local-extrema
count) context, H78 per-leaf LPC
coefficient-vector linear interpolation predictor, H79 trailing
residual distinct-value
count (alphabet richness) context.
The next number is **H80**. (Numbering disclosure: the AI width
experiment also called "h64" in repo docs — the failed wider
MLP — is a different namespace from H64 pair coefficient descent
above; H80 is neither. H79's preregistration mentions "a new
lane (H80+)" generically for post-hoc changes; it registers no
H80 mechanism.)

Bounded keyword scan (checker-asserted): "mode share",
"modal share", "mode frequency", "most frequent residual",
"modal concentration", "maximum frequency", "max frequency",
"modal count", "mode-share", "modal-concentration" and
"h80 preregistration" have **zero hits** in all prior track2
`*.md` at waves ≤284 and in repo docs, and no H80 lane is
registered in the supervision log at waves ≤284. The nearest
prior lane is H79 (distinct-value count): H80 is its
concentration dual, not a re-roll — support size and peak
frequency dissociate in both directions (§0 table, checker
illustrates on synthetic vectors).

| Neighbour | Why H80 is not it |
|---|---|
| H79 distinct-value count (support size D) | D counts how many values occur; M counts how often the single commonest occurs. `[0]*32+[1..32]`: D = 33 (H79 k=0), M = 32 (H80 k=1). `range(40)+range(24)`: D = 40 (H79 k=1), M = 2 (H80 k=0). Same M, different D: `[0,1,2,3]*16` M = 16, D = 4 vs `[0]*16+[1..48]` M = 16, D = 49 (checker illustrates) |
| H40 top-share magnitude-dominance; H73 excess-kurtosis; H76 cubic-asymmetry; H36 GARCH; H72 running median; H41 mass-asymmetry; H42 magnitude-tier | Energy/moment/level statistics of the values. M depends only on the equality relation, not magnitudes: invariant under any injective remapping (e.g. `r → 3r+100`, `r → r³`), which moves every moment/median/top-share. `[10000]+[1]*63` (M = 63) and `[10000]+[1..63]` (M = 1) both have top-share > 0.99 yet sit on opposite sides of the M threshold (checker illustrates) |
| H27 zero-run token; zero-density-style keys (not an H lane) | A run token / zero count cares about the specific value 0 and its contiguity. M is value-blind and contiguity-blind: `[7]*32+[100..131]` has M = 32 with zero zeros; `[0]*8+[1..56]` has 8 zeros with M = 8 (checker illustrates) |
| H52 streak-length; H77 turning-point count; H74 lag-1 rho1; H75 energy-slope; H71 sign-concordance | Order-sensitive trajectory/serial statistics. M is invariant under any permutation of the window: `[0,1]*32` and `[0]*32+[1]*32` both have M = 32 while adjacent-equal pairs go 0 → 62 and turning points 62 → 0 (checker illustrates) |
| H66 move-to-front recoding; H59 sorted-gap + permutation-rank; H9 exact-pattern (killed); H56 nearest-neighbour; H47 context visit-gap | Recodings/reuse/order statistics that transmit or exploit *which* values recur and in what order. H80 transmits no rank, gap, pattern or codebook entry, recodes nothing, and discards even the modal value's identity; M ignores recency and gap sizes entirely |
| H67 2-adic valuation; H69 diagonal bit; H70 popcount; H44 same-plane previous-bit; H48 parent-bit; H50 Gray-coded; H62 low-plane bypass; H57 coset-syndrome; H58 signed-digit; H60 wrap-around | Bit-level keys/representations of individual residuals. M is a whole-window histogram peak, unchanged by bit-level recodings that preserve equality, and no single residual's bits determine it |
| H78 coefficient interpolation; H26 decorrelation trajectory; H63 gain ramp; H3/H4/H10/H12 LPC variants; H13 nonlinear taps; H24 harmonic correction; H30 ARMA; H31 Hilbert; H32 modulated delay; H34 envelope-centre pull; H53 bias cancellation; H19 intercept menu; H2 mixture-of-experts; H18 mixer-weight menu; H15 fused sign pass | Alternative predictors/coefficients/corrections/weightings. H80 predicts nothing, corrects nothing, leaves residuals bit-identical; M only splits an entropy context key, and deliberately not the sign bit's key |
| H14 time-reversed leaf; H68 Haar lifting; H35 Burrows–Wheeler; H20 stage-order; H25 two-phase scan; H65 damped-sinusoid atoms; H38 set-partitioning; H17 nibble-symbol; H5 entropy-state inheritance; H54 context-state reset; H16 population priors; H21 adaptation-rate menu; H22 context-granularity menu; H23 max-plane elision; H6 range truncation; H37 distance-transform; H39 changepoint; H43 leaf-position quartile; H45 magnitude mirror; H46 model-surprise; H49 excess-over-neighbourhood-max; H51 temperature recalibration; H55 sign-pair deferral; H61 partial pooling; H1 side-information; H8 fractional delay; H28 frequency-warped LPC; H29 median-clamped LPC; H33 fractional-difference taps; H7 monotone warp | Recodings, reorderings, transforms, atoms, menus, priors or other context keys. H80 recodes, reorders and transforms nothing; sample order, residual alphabet as coded, and coder are incumbent — M merely *measures* how concentrated the trailing histogram is at its peak |
| D1 non-causal FIR (rejected below kill gate); D4 parity future context (queued) | Future-sample prediction/context. H80 is strictly causal (already-decoded residuals only) |
| Pool/component/pattern-library (closed negative at scale) | Cross-track/segment reuse. H80 state resets every leaf and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H80 has no weights, no training, one frozen integer threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

Magnitude, moment, median, serial-correlation, energy-slope,
trajectory-shape and support-size contexts price a residual by
how large recent residuals *are*, how their distribution is
shaped, how the trajectory *moves*, or how many different
values occurred; none records whether the recent past was
dominated by one repeatedly-made error. That modal concentration
is a different regime signal: a high-M window (one residual
value recurring at least a quarter of the time) is what a
strongly periodic/tonal segment with a stable predictor bias, a
held/quantised passage, or a predictor locked onto a repeating
waveform might produce, and there the next residual plausibly
concentrates near the modal magnitude, so its significance and
refinement bits plausibly have lower conditional entropy than
the incumbent context prices; a low-M window (no value recurring
often) is what noise-like, richly textured material might
produce, where the next magnitude plausibly spreads wider. At
fixed incumbent context (magnitude tier, parent bits, plane,
mixer state), a binary concentrated/diffuse split on
significance and refinement bits might therefore let the
arithmetic coder price each regime closer to its own conditional
entropy. M is deliberately equality-only: invariant under any
injective remapping of the window values and under permutation,
so it carries repeat-concentration information that is, by
construction, not a function of level, moments, support size,
or order. The sign bit is deliberately excluded: M is invariant
under the global sign flip `r → −r` and discards the modal
value's identity, so it contains no polarity information, which
is coherent for magnitude bits but would mix opposite sign
distributions. If the incumbent magnitude/parent/mixer contexts
already absorb repeat concentration implicitly (M is coupled to
residual scale — see §4), H80 would gain nothing and exact-size
admission (§3) would reject it leaf by leaf — the expected
failure mode, not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, before coding sample `i`, let the trailing
window be the last 64 already-decoded residuals `r` of this leaf
(same channel; reset at every leaf boundary), in decode order.
Let `M` be the largest frequency of any single residual value in
that window (the mode share numerator), `1 ≤ M ≤ 64` for a full
window:

    k = 1  iff  i ≥ 64  and  M ≥ 16
    k = 0  otherwise (including warm-up i < 64)

Threshold placement, frozen here before any measurement:
M ≥ 16 is 25% of the window — one value accounting for at
least a quarter of recent residuals, a clearly concentrated
histogram without requiring majority dominance. There is no
distribution-free reference mean for M (it depends on the
residual scale and repeat rate), so this threshold is an
admitted frozen guess; real M prevalence is unknown and
unmeasured, and no claim is made from the placement. Window 64,
warm-up 64 and threshold M ≥ 16 are frozen here; changing any of
them after seeing data would be a new lane (H81+), not a re-roll
of H80.

Frozen properties (checker-asserted on synthetic vectors):
`M = 64` iff the window is constant (including silence, M = 64,
k = 1); `M = 1` iff all 64 window values are pairwise distinct;
M is invariant under any permutation of the window, under any
injective remapping of its values (including `r → a·r+b` for
`a ≠ 0` and the global sign flip), and under time reversal; M is
*not* determined by magnitude level, moments, support size, or
order (dissociations in §0). Two hard coupling bounds, stated
honestly: with D distinct values, `ceil(64/D) ≤ M ≤ 64−D+1`, so
`M ≥ 16` requires `D ≤ 49` and any window with `D ≥ 50` has
`M ≤ 15`, hence `k = 0` forced; and if all `|r| ≤ 1` (three
possible values) then `M ≥ 22`, hence `k = 1` forced — quiet
windows saturate the split (checker asserts both). No
multiplication, division, or floating point is needed — only
integer equality and counting — so there is no overflow surface
at any residual magnitude (counts are bounded by 64). Sliding
maintenance is exact: maintain per-value counts plus a
frequency-of-frequencies array `F[c]` = number of values whose
count is exactly `c` (`0 ≤ c ≤ 64`); when the window slides,
decrement the leaving value's count and increment the entering
value's count, updating `F` at each step, and `M` is the largest
`c` with `F[c] > 0` (a downward scan of at most 64 entries after
a decrement that empties the top level); checker asserts
sliding/recompute consistency on a synthetic stream.

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for the significance and
refinement bits of sample `i` (not the sign bit, per §1), but
only in leaves where the §3 selector admits the lane. Nothing
else changes: same predictor, same residuals, same scan order,
same coder, same flush rules. The decoder reproduces `k` exactly
from already-decoded residuals; no side information beyond the
selector is transmitted.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H80 iff its length `L > 64` samples
(decoder-derivable from the leaf header: at `L ≤ 64` no sample
reaches `i ≥ 64`, so `k` could never fire and no selector is
carried). Each offered leaf would carry a 1-bit selector (H80
on/off), coded in the incumbent leaf-header syntax and charged
at its exact coded size. The encoder would compute, for each
offered leaf, the exact total coded size in bytes (payload +
selector + any flush/alignment the incumbent syntax imposes)
with H80 off and with H80 on, and admit H80 for that leaf
**iff on-size < off-size strictly**; ties reject (incumbent
wins). Admission is therefore never lossy per leaf by
construction, and any future aggregate gain would be net of
selector, dilution, and flush — no estimated, modelled, or
entropy-proxy size may substitute for the exact byte count at
admission or at the §5 gates.

Complete accounting of every cost H80 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf (`L > 64`), exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H80. Non-offered leaves (`L ≤ 64`) carry no selector (offered-ness is decoder-derivable, §3) |
| Transmitted parameters / tables | **Zero.** Window, warm-up and threshold are frozen format constants (§2); no per-leaf, per-track or global table, value list, modal value, or initial context counts are transmitted (split states start from the incumbent's own initialisation, so their adaptation cost is paid in payload bits and captured by exact size) |
| Context dilution / adaptation | Splitting doubles the primary-context state count for significance/refinement bits in admitted leaves; the extra adaptation bits are inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; no extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per sample two count updates (leaving/entering value) plus `F` updates and one compare `M ≥ 16`; **0 neural MACs**, no multiplies; state per channel is a 64-entry int32 ring (256 B), a frequency map of at most 64 distinct int32 keys with counts in `1..64`, the 65-entry `F` array, and `M` itself (7 bits, `0 ≤ M ≤ 64`). A deterministic bounded implementation (e.g. sorted array, O(64) worst case per update) must reproduce the §2 definition bit-exactly; hash-map internals are not format. Decode would need hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks and confounds (stated before any run)

- **Residual-scale coupling (principal risk):** M is forced high
  where residuals are tiny (all `|r| ≤ 1` forces `M ≥ 22`,
  §2) and forced low where residuals spread over ≥ 50 distinct
  values, so `k` may be largely a magnitude/support proxy in
  disguise, already priced by the incumbent
  magnitude-tier/parent/mixer contexts, despite being
  equality-only in principle. Silence saturates at `M = 64`,
  `k = 1`, where bits are already near-free and the split can
  only dilute.
- **Modal-value identity discarded:** concentration on `0`,
  on `+5`, and on `+10000` all give the same `k = 1`, but the
  next residual's magnitude distribution plausibly differs
  sharply across those cases; if the incumbent context does not
  already separate them, H80 mixes unlike regimes into one
  split state and could price worse than incumbent (admission
  then rejects, bounding damage to the selector bit).
- **Mode-is-usually-zero confound:** if on real residuals the
  modal value is almost always 0 or ±1, M collapses to a
  near-zero-density statistic and any measured effect could not
  be attributed to modal concentration in general; the §5
  protocol therefore requires reporting, on validation only, how
  often the modal value is 0 when `k = 1` (a diagnostic, never a
  tuning input).
- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; if the concentrated regime is
  too rare (or too common) after a good predictor, adaptation
  cost might exceed the conditional-information gain. Exact
  admission bounds damage to the selector bit on rejected leaves
  but cannot create a gain that is not there.
- **Threshold placement:** M ≥ 16 is a frozen guess with no
  distribution-free anchor; the true M distribution on real
  residuals might sit almost entirely below it (k almost never
  fires) or above it (k almost always fires), either of which
  collapses the split.
- **One-sided threshold:** only the concentrated tail is split;
  if the real conditional effect lives in the extreme-diffuse
  tail (`M = 1`–2) or is non-monotone in M, H80 as frozen would
  miss it, and discovering that would justify a *new*
  preregistration, not a post-hoc change of this one.
- **Warm-up / leaf length:** the 64-sample warm-up means short
  leaves never offer the lane and the first 64 samples of every
  offered leaf are un-split; if most held-out samples live in
  short leaves, prevalence caps any gain below the advance gate.
- **Interaction:** gains, if any, might not stack with
  H66/H59/H72/H73/H74/H75/H76/H77/H79-style lanes; H80 must be
  measured against the incumbent alone, never summed with other
  lanes.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar
  kills H80 without touching held-out data; a held-out saving
  that exists only with the selector uncharged is not a saving;
  k prevalence on validation outside 1%–99% of offered samples
  falsifies the threshold placement as registered (report it,
  do not re-roll the threshold).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input.

1. **Stage A (screen, validation only):** implement H80 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, offered/admitted leaf
   prevalence, k prevalence, and the modal-value-is-zero rate
   when `k = 1` (§4 diagnostic) reported. Proceed to Stage B
   only if the exact net saving rate on validation-87 is
   ≥ 0.02% of the validation-87 incumbent total; otherwise
   stop — H80 is dead without touching held-out data.
2. **Stage B (one held-out shot):** only if Stage A passes, run
   the frozen configuration once on the frozen held-out 33
   (20 s excerpts, e8 settings otherwise), exact bytes, selector
   charged, per-track table published either way.
3. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not
   automatic landing) only if saving **≥ 45206B**. Arithmetic:
   0.02% of 90411667 = 90411667 × 0.0002 = 18082.3334, floored
   to **18082**; 0.05% of 90411667 = 90411667 × 0.0005 =
   45205.8335, ceiled to **45206**. Between the gates:
   inconclusive, lane parked, no threshold/window re-roll, no
   second held-out shot.
4. No parameter (window 64, warm-up 64, threshold M ≥ 16,
   offered rule `L > 64`) may be tuned on validation or held-out
   data at any stage; any change is a new preregistration.
   Report honest measured numbers including negative results;
   claim no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~84%
kill (≤18082B), ~12% inconclusive band, ~4% advance (≥45206B),
so **P(advance) ≈ 4%**, with a median saving guess around
0–0.005% of held-out (≈0–4521B) if admitted anywhere at all.
These are judgement priors for planning only, not measurements;
they claim no gain and would be replaced, not confirmed, by any
future §5 measurement. Reasoning: single binary context splits
in this H-series repeatedly face dilution plus redundancy
against an already rich magnitude/parent/mixer context stack,
and M has structural handicaps — forced saturation in quiet
windows, forced absence in diffuse windows, and a modal value
that may usually be 0, collapsing it toward a near-zero-density
proxy the incumbent plausibly already prices. The one reason to
rate advance as high as ~4% (a point above H79's prior) is that
peak concentration is closer to conditional entropy than support
size is: a histogram with a quarter of its mass on one value is
directly a low-entropy regime for the next symbol's magnitude,
and that peakedness is information no incumbent level, moment,
median, serial, slope, trajectory-shape, or support-size
statistic contains — M is permutation- and
injective-remap-invariant where every one of those is either
order-sensitive or magnitude-sensitive, and it dissociates from
H79 in both directions.

## 7. Revisit conditions

H80 as registered is not to be re-rolled. A successor lane
(H81+) revisiting modal concentration would be justified only
if at least one of these holds, and would need its own
preregistration with its own gates before any measurement:

- An authorised §5 Stage A run reports k prevalence inside
  1%–99% but a saving below the Stage A bar, *and* the
  modal-value-is-zero diagnostic shows the mode is usually
  non-zero when `k = 1` — i.e. the statistic is live and not a
  zero-density proxy, but the frozen threshold/window or the
  discarded modal identity is the binding limitation (a
  successor might key on modal magnitude tier, which H80
  deliberately does not).
- The incumbent context stack changes materially (e.g. a
  future lane lands that removes or weakens magnitude-tier
  contexts), so the redundancy argument in §4 no longer
  applies as stated.
- A licence-verified corpus with substantially more
  held/quantised/tonal material becomes the measurement basis,
  changing the prevalence regime the threshold was guessed for.
- Exact-size leaf admission becomes cheaper in syntax (e.g. a
  future format revision carries leaf selectors at lower charged
  cost), changing the dilution/selector balance in §3.

Absent one of those, a kill or inconclusive result closes the
modal-concentration direction at this window/threshold family,
and no threshold, window, or warm-up variant is to be tried on
validation or held-out data under H80's name.
