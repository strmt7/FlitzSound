# Wave286 Track2 — H81 preregistration: decoder-derivable trailing residual ordinal-pattern Simpson concentration context lane

Scratch only (`~/workspace/flitzsound-work/wave286/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H81 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **one extra decoder-known binary context key, derived
from the Simpson concentration of the ordinal patterns
(Bandt–Pompe triple rank patterns) of the trailing residuals:
samples whose last 64 already-decoded residuals in the same leaf
have their 62 overlapping consecutive triples concentrated in a
few of the six possible rank orders — a locally ordered,
dynamically regular regime — are priced in a split context state
for their significance and refinement bits; all other samples, and
every sign bit, keep the incumbent key un-split.** Only the
relative order inside each triple enters: no residual magnitude,
value identity, moment, or level is used. Predictor, coefficients,
scan order, residual values, arithmetic coder and every other
context would be incumbent; the only format addition would be a
1-bit selector per offered leaf (§3), charged inside exact-size
admission. No model would be learned or trained, no parameter
fitted or transmitted, and nothing would cross a leaf, channel,
track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤285 only**
(`for n in range(1, 286)` over `wave{n}/track2/*.md`, enumerated,
not an unbounded glob), plus repo `docs/*.md` and top-level `*.md`
read-only, plus the supervision log
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`)
lines referencing waves ≤285 only. No unbounded `wave*` glob is
used anywhere, so wave286 itself (this file) cannot break checker
re-runs: the bound is frozen at 285 (anti-rot).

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
remapping, H61 parent-marginal partial pooling, H62 low-plane
raw-bit bypass, H63 prediction-gain ramp, H64 pair coefficient
descent, H65 damped-sinusoid atoms, H66 move-to-front recoding,
H67 previous-residual 2-adic valuation, H68 Haar lifting, H69
diagonal previous-sample higher-plane bit, H70 higher-part
popcount threshold, H71 sign-concordance sign-bit, H72 online
running-median (quantile-tracker) magnitude context, H73
trailing residual excess-kurtosis (fourth-moment tail-heaviness)
context, H74 trailing residual lag-1 serial-correlation rho1
context, H75 trailing half-window energy-slope (rising-energy)
context, H76 trailing residual cubic-asymmetry (third-moment
skewness) context, H77 trailing residual turning-point
(local-extrema count) context, H78 per-leaf LPC
coefficient-vector linear interpolation predictor, H79 trailing
residual distinct-value count (alphabet richness) context, H80
trailing residual mode share (modal concentration) context.
The next number is **H81**. (Numbering disclosure: the AI width
experiment also called "h64" in repo docs — the failed wider
MLP — is a different namespace from H64 pair coefficient descent
above; H81 is neither. H80's preregistration mentions "a new
lane (H81+)" generically for post-hoc changes; it registers no
H81 mechanism, and H81 is not a modal-concentration successor:
it keys on rank order of triples, not value frequencies.)

Bounded keyword scan (checker-asserted): "ordinal pattern",
"ordinal-pattern", "bandt", "simpson concentration",
"triple rank pattern", "rank-order triple" and
"h81 preregistration" have **zero hits** in all prior track2
`*.md` at waves ≤285 and in repo docs, and no H81 lane is
registered in the supervision log at waves ≤285. The nearest
prior lanes are H77 (turning-point count), H74 (lag-1 rho1),
H79 (distinct-value count) and H80 (mode share): H81 dissociates
from each in both directions (§0 table, checker illustrates on
synthetic vectors).

| Neighbour | Why H81 is not it |
|---|---|
| H77 turning-point count | Turning counts only peak/valley middles (4 of 6 patterns lumped); S measures concentration over all six patterns. Alternating `[0,1]*32` and motif `[0,2,1,3]*16` both have 62 turning points, but S = 1922 (k=1) vs S = 962 (k=0). A monotone ramp has 0 turning points and S = 3844 (checker illustrates) |
| H80 mode share; H79 distinct-value count | Value-frequency statistics, permutation-invariant. Ramp `0..63` (mode count 1, distinct 64) has S = 3844, k=1; a shuffle of the same 64 values (identical mode/distinct) has S = 658, k=0. Permuting the window moves S while H79/H80 are frozen (checker illustrates) |
| H74 lag-1 rho1; H75 energy-slope; H71 sign-concordance; H52 streak-length | Serial/level statistics of values. Ramp (rho1 ≈ +0.95) and alternating `[0,1]*32` (rho1 ≈ −0.98) both give k=1; ramp up and ramp down have opposite energy slope and identical S; S is invariant under time reversal and under any strictly monotone remapping, which moves rho1/slope/streaks (checker illustrates) |
| H40 top-share; H41 mass-asymmetry; H42 magnitude-tier; H72 running median; H73 excess-kurtosis; H76 cubic-asymmetry; H36 GARCH | Magnitude/moment/level statistics. S depends only on comparisons inside triples: invariant under `r → r³`, `r → a·r+b` (a≠0, including sign flip), and any strictly monotone map; a shuffle of one multiset keeps every moment/median/top-share identical while S goes 3844 → 658 (checker illustrates) |
| H59 sorted-gap + permutation-rank; H35 Burrows–Wheeler; H66 move-to-front; H9 exact-pattern (killed); H56 delay-embedding nearest-neighbour; H47 visit-gap | Recodings/reuse of which values occur, in what sorted or matched order. H81 transmits no rank, gap, pattern match or codebook entry, recodes and reorders nothing, searches no neighbours; the six rank orders are a fixed alphabet and only their count concentration enters the key |
| H67 2-adic valuation; H69 diagonal bit; H70 popcount; H44 same-plane previous-bit; H48 parent-bit; H50 Gray-coded; H62 low-plane bypass; H57 coset-syndrome; H58 signed-digit; H60 wrap-around; H27 zero-run token | Bit-level keys/representations or a specific-value run. S is a whole-window order statistic: no single residual's bits, value, or zeroness determine it, and value recodings preserving order leave it unchanged |
| H78 coefficient interpolation; H26 decorrelation trajectory; H63 gain ramp; H3/H4/H10/H12 LPC variants; H13 nonlinear taps; H24 harmonic correction; H30 ARMA; H31 Hilbert; H32 modulated delay; H34 envelope-centre pull; H53 bias cancellation; H19 intercept menu; H2 mixture-of-experts; H18 mixer-weight menu; H15 fused sign pass; H7 monotone warp | Alternative predictors/coefficients/corrections/weightings (H7 warps values through a monotone map; H81 is merely invariant under such maps and applies none). H81 predicts nothing, corrects nothing, leaves residuals bit-identical; S only splits an entropy context key, and deliberately not the sign bit's key |
| H14 time-reversed leaf; H68 Haar lifting; H20 stage-order; H25 two-phase scan; H65 damped-sinusoid atoms; H38 set-partitioning; H17 nibble-symbol; H5 entropy-state inheritance; H54 context-state reset; H16 population priors; H21 adaptation-rate menu; H22 context-granularity menu; H23 max-plane elision; H6 range truncation; H37 distance-transform; H39 changepoint; H43 leaf-position quartile; H45 magnitude mirror; H46 model-surprise; H49 excess-over-neighbourhood-max; H51 temperature recalibration; H55 sign-pair deferral; H61 partial pooling; H1 side-information; H8 fractional delay; H28 frequency-warped LPC; H29 median-clamped LPC; H33 fractional-difference taps | Recodings, reorderings, transforms, atoms, menus, priors or other context keys. H81 recodes, reorders and transforms nothing; sample order, residual alphabet as coded, and coder are incumbent — S merely *measures* how concentrated the trailing triple rank orders are |
| D1 non-causal FIR (rejected below kill gate); D4 parity future context (queued) | Future-sample prediction/context. H81 is strictly causal (already-decoded residuals only) |
| Pool/component/pattern-library (closed negative at scale) | Cross-track/segment reuse. H81 state resets every leaf and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H81 has no weights, no training, one frozen integer threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

Magnitude, moment, median, serial-correlation, energy-slope,
trajectory-shape, support-size and mode-share contexts price a
residual by how large recent residuals *are*, how their values
are distributed, or how the trajectory *moves* in level; none
records whether the local up/down *order dynamics* are regular.
Ordinal-pattern concentration is a different regime signal: a
high-S window (the 62 triple rank orders concentrated in a few
of six patterns) is what a smooth tonal glide, a stable periodic
oscillation, or a predictor locked onto a repeating waveform
shape might produce, and there the next residual's magnitude
plausibly follows a tighter conditional distribution than the
incumbent context prices; a low-S window (all six rank orders
near-equally frequent, the iid-like signature) is what
noise-like, richly textured material might produce, where the
next magnitude plausibly spreads wider. At fixed incumbent
context (magnitude tier, parent bits, plane, mixer state), a
binary ordered/disordered split on significance and refinement
bits might therefore let the arithmetic coder price each regime
closer to its own conditional entropy. S is deliberately
comparison-only: invariant under any strictly monotone remapping
of the window values, so it carries order-dynamics information
that is, by construction, not a function of level, moments,
support size, or value frequency — while, unlike H79/H80, it is
sensitive to the sequence order those statistics discard. The
sign bit is deliberately excluded: S is invariant under the
global sign flip `r → −r` (patterns map to their complements,
counts permute, S unchanged), so it contains no polarity
information, which is coherent for magnitude bits but would mix
opposite sign distributions. If the incumbent
magnitude/parent/mixer contexts already absorb order regularity
implicitly (S is coupled to ties and scale — see §4), H81 would
gain nothing and exact-size admission (§3) would reject it leaf
by leaf — the expected failure mode, not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, before coding sample `i`, let the trailing
window be the last 64 already-decoded residuals `r` of this leaf
(same channel; reset at every leaf boundary), in decode order.
For each of the 62 overlapping consecutive triples
`(r[t], r[t+1], r[t+2])` in the window, compute its ordinal
pattern: the rank order of the three values, ties broken by
position (earlier position gets the smaller rank), giving one of
the 6 permutations of `(0,1,2)`. Let `c[0..5]` be the pattern
counts (`sum c = 62`) and `S = sum c[j]²` (Simpson concentration
numerator):

    k = 1  iff  i ≥ 64  and  S ≥ 1024
    k = 0  otherwise (including warm-up i < 64)

Threshold placement, frozen here before any measurement:
`S ≥ 1024` is `sum (c[j]/62)² ≥ 1024/3844 ≈ 0.266`, against
`1/6 ≈ 0.167` for a uniform six-pattern distribution and `1`
for a single-pattern window — clearly concentrated order
dynamics without requiring near-determinism. There is no
distribution-free reference mean for S on real residuals (it
depends on the predictor's error dynamics and tie rate), so this
threshold is an admitted frozen guess; real S prevalence is
unknown and unmeasured, and no claim is made from the placement.
Window 64, warm-up 64, triple length 3, tie-break rule and
threshold S ≥ 1024 are frozen here; changing any of them after
seeing data would be a new lane (H82+), not a re-roll of H81.

Frozen properties (checker-asserted on synthetic vectors):
`642 ≤ S ≤ 3844` (minimum at counts 11,11,10,10,10,10; maximum
`62²` iff all 62 triples share one pattern, e.g. a monotone ramp
or, via the tie-break, a constant window including silence —
S = 3844, k = 1, saturation disclosed); S is always even
(`c² ≡ c mod 2`, `sum c = 62`); S is invariant under any strictly
monotone remapping of the window values, under `r → a·r+b` for
any `a ≠ 0` (including the global sign flip), and under time
reversal; S is *not* invariant under permutation of the window
and *not* determined by magnitude level, moments, support size,
mode share, turning count, or rho1 (dissociations in §0). Tie
behaviour, stated honestly: equal adjacent values are ordered by
position, so heavily tied (quiet/quantised) windows are pushed
toward the `(0,1,2)`-family patterns and S is inflated there —
silence saturates at k = 1 where bits are already near-free.
No multiplication beyond squaring counts ≤ 62, no division, and
no floating point is needed — only integer comparisons and
counting — so there is no overflow surface at any residual
magnitude. Sliding maintenance is exact: when the window slides
by one sample, one triple leaves and one enters; decrementing a
pattern count `c` changes S by `−(2c−1)` and incrementing by
`+(2c+1)`, so S is maintained with two count updates and integer
adds; checker asserts sliding/recompute consistency on a
synthetic stream.

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for the significance and
refinement bits of sample `i` (not the sign bit, per §1), but
only in leaves where the §3 selector admits the lane. Nothing
else changes: same predictor, same residuals, same scan order,
same coder, same flush rules. The decoder reproduces `k` exactly
from already-decoded residuals; no side information beyond the
selector is transmitted.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H81 iff its length `L > 64` samples
(decoder-derivable from the leaf header: at `L ≤ 64` no sample
reaches `i ≥ 64`, so `k` could never fire and no selector is
carried). Each offered leaf would carry a 1-bit selector (H81
on/off), coded in the incumbent leaf-header syntax and charged
at its exact coded size. The encoder would compute, for each
offered leaf, the exact total coded size in bytes (payload +
selector + any flush/alignment the incumbent syntax imposes)
with H81 off and with H81 on, and admit H81 for that leaf
**iff on-size < off-size strictly**; ties reject (incumbent
wins). Admission is therefore never lossy per leaf by
construction, and any future aggregate gain would be net of
selector, dilution, and flush — no estimated, modelled, or
entropy-proxy size may substitute for the exact byte count at
admission or at the §5 gates.

Complete accounting of every cost H81 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf (`L > 64`), exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H81. Non-offered leaves (`L ≤ 64`) carry no selector (offered-ness is decoder-derivable, §3) |
| Transmitted parameters / tables | **Zero.** Window, warm-up, triple length, tie-break and threshold are frozen format constants (§2); no per-leaf, per-track or global table, pattern list, or initial context counts are transmitted (split states start from the incumbent's own initialisation, so their adaptation cost is paid in payload bits and captured by exact size) |
| Context dilution / adaptation | Splitting doubles the primary-context state count for significance/refinement bits in admitted leaves; the extra adaptation bits are inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; no extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Per sample: classify the entering triple (≤3 integer comparisons), two count updates with S adjusted by `±(2c∓1)`, and one compare `S ≥ 1024`; **0 neural MACs**, no divides; state per channel is a 64-entry int32 ring (256 B), six pattern counts in `0..62`, and S itself (`642 ≤ S ≤ 3844`, 12 bits). Decode would need hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks and confounds (stated before any run)

- **Tie-inflation / residual-scale coupling (principal risk):**
  the position tie-break manufactures order in tied windows, so
  quiet or quantised passages (many equal adjacent residuals)
  get inflated S regardless of true dynamics, and silence
  saturates at S = 3844, k = 1, where bits are already near-free
  and the split can only dilute. `k` may therefore be largely a
  quietness proxy in disguise, already priced by the incumbent
  magnitude-tier/parent/mixer contexts, despite being
  comparison-only in principle.
- **Pattern-identity discarded:** concentration on monotone
  patterns `(0,1,2)/(2,1,0)`, on peak/valley patterns, and on a
  single asymmetric pattern all give k = 1, but the next
  residual's magnitude distribution plausibly differs across
  those dynamical regimes; if the incumbent context does not
  already separate them, H81 mixes unlike regimes into one split
  state and could price worse than incumbent (admission then
  rejects, bounding damage to the selector bit).
- **Redundancy with serial statistics:** S is not determined by
  rho1 or turning count (§0), but on real residuals it is
  plausibly strongly correlated with both, and with whatever
  trajectory information the mixer already exploits; the
  orthogonal component may be too small to pay for dilution.
- **Overlapping-triple dependence:** the 62 triples share
  samples, so S has higher variance than 62 independent draws
  would suggest and a single outlier residual perturbs up to 3
  triples; the effective sample size behind the threshold is
  smaller than it looks.
- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; if the ordered regime is too
  rare (or too common) after a good predictor, adaptation cost
  might exceed the conditional-information gain. Exact admission
  bounds damage to the selector bit on rejected leaves but
  cannot create a gain that is not there.
- **Threshold placement:** S ≥ 1024 is a frozen guess anchored
  only to the uniform-pattern reference; the true S distribution
  on real residuals might sit almost entirely below it (k almost
  never fires) or above it (k almost always fires), either of
  which collapses the split.
- **One-sided threshold:** only the concentrated tail is split;
  if the real conditional effect lives in the extreme-disordered
  tail (S near 642) or is non-monotone in S, H81 as frozen would
  miss it, and discovering that would justify a *new*
  preregistration, not a post-hoc change of this one.
- **Warm-up / leaf length:** the 64-sample warm-up means short
  leaves never offer the lane and the first 64 samples of every
  offered leaf are un-split; if most held-out samples live in
  short leaves, prevalence caps any gain below the advance gate.
- **Interaction:** gains, if any, might not stack with
  H66/H59/H72/H73/H74/H75/H76/H77/H79/H80-style lanes; H81 must
  be measured against the incumbent alone, never summed with
  other lanes.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar
  kills H81 without touching held-out data; a held-out saving
  that exists only with the selector uncharged is not a saving;
  k prevalence on validation outside 1%–99% of offered samples
  falsifies the threshold placement as registered (report it,
  do not re-roll the threshold). The §5 protocol also requires
  reporting, on validation only, the fraction of triples
  containing a tie when k = 1 (a diagnostic for tie-inflation,
  never a tuning input).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input.

1. **Stage A (screen, validation only):** implement H81 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, offered/admitted leaf
   prevalence, k prevalence, and the tied-triple fraction when
   k = 1 (§4 diagnostic) reported. Proceed to Stage B only if
   the exact net saving rate on validation-87 is ≥ 0.02% of the
   validation-87 incumbent total; otherwise stop — H81 is dead
   without touching held-out data.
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
4. No parameter (window 64, warm-up 64, triple length 3,
   tie-break, threshold S ≥ 1024, offered rule `L > 64`) may be
   tuned on validation or held-out data at any stage; any change
   is a new preregistration. Report honest measured numbers
   including negative results; claim no gain from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~85%
kill (≤18082B), ~11% inconclusive band, ~4% advance (≥45206B),
so **P(advance) ≈ 4%**, with a median saving guess around
0–0.005% of held-out (≈0–4521B) if admitted anywhere at all.
These are judgement priors for planning only, not measurements;
they claim no gain and would be replaced, not confirmed, by any
future §5 measurement. Reasoning: single binary context splits
in this H-series repeatedly face dilution plus redundancy
against an already rich magnitude/parent/mixer context stack,
and S has structural handicaps — tie-inflation in quiet windows
(silence saturates), pattern identity discarded, and plausible
correlation with rho1/turning statistics the incumbent may
already price implicitly. The reason to rate advance as high as
~4% is that order-dynamics concentration is information no
incumbent level, moment, median, support-size, or mode-share
statistic contains: S is monotone-remap-invariant where every
one of those is magnitude-sensitive, order-sensitive where
H79/H80 are permutation-invariant, and it dissociates from
H77's turning count at fixed turning rate in both directions —
a locally regular up/down grammar is a genuinely different
regime signal from how large, how varied, or how repeated the
recent residuals are.

## 7. Revisit conditions

H81 as registered is not to be re-rolled. A successor lane
(H82+) revisiting ordinal-pattern concentration would be
justified only if at least one of these holds, and would need
its own preregistration with its own gates before any
measurement:

- An authorised §5 Stage A run reports k prevalence inside
  1%–99% but a saving below the Stage A bar, *and* the
  tied-triple diagnostic shows ties are rare when k = 1 — i.e.
  the statistic is live and not a quietness proxy, but the
  frozen threshold/window or the discarded pattern identity is
  the binding limitation (a successor might key on which pattern
  family dominates, which H81 deliberately does not).
- The incumbent context stack changes materially (e.g. a future
  lane lands that removes or weakens magnitude-tier contexts),
  so the redundancy argument in §4 no longer applies as stated.
- A licence-verified corpus with substantially more
  smooth/periodic/tonal material becomes the measurement basis,
  changing the prevalence regime the threshold was guessed for.
- Exact-size leaf admission becomes cheaper in syntax (e.g. a
  future format revision carries leaf selectors at lower charged
  cost), changing the dilution/selector balance in §3.

Absent one of those, a kill or inconclusive result closes the
ordinal-pattern concentration direction at this
window/threshold family, and no threshold, window, triple-length
or tie-break variant is to be tried on validation or held-out
data under H81's name.
