# Wave287 Track6 — H82 preregistration: decoder-derivable trailing residual sign-sequence Lempel–Ziv phrase-count complexity context lane

Scratch only (`~/workspace/flitzsound-work/wave287/track6/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H82 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

## Queue choice: H82 over P81, and why

Verified from wave286 (not assumed): wave286 track2 is the **H81**
preregistration (ordinal-pattern Simpson concentration) and
wave286 track3 is **P80** (Android add-to-playlist chooser), so
the next numbers are H82 and P81 respectively; both queues are
equally "next". This track picks **H82** because (a) RAM was
tight at track start (~307 MB MemAvailable observed; volatile,
not checker-asserted), and a preregistration is light — no temp
copy of `apps/`, no 80-patch stack apply, no uncompiled Kotlin
surface; (b) compression is the primary mandate and the H queue
is its parallel light track while other wave287 tracks execute
Greg's 2026-12-28 "B2-A, I2-A, recipe-affecting yes — proceed"
decision. P81 remains next in the player queue, untouched and
not foreclosed by anything here.

Family: **one extra decoder-known binary context key, derived
from the greedy dictionary phrase count (LZ78-style production
complexity) of the sign sequence of the trailing residuals:
samples in a 32-sample block whose preceding 128 already-decoded
residuals in the same leaf have a sign sequence (+/0/−) that
parses into few dictionary phrases — a locally regular sign
grammar, as a stable periodic oscillation or a predictor locked
onto a repeating waveform might produce — are priced in a split
context state for their significance and refinement bits; all
other samples, and every sign bit, keep the incumbent key
un-split.** Only residual signs enter: no magnitude, value
identity, moment, level, or rank order is used. Predictor,
coefficients, scan order, residual values, arithmetic coder and
every other context would be incumbent; the only format addition
would be a 1-bit selector per offered leaf (§3), charged inside
exact-size admission. No model would be learned or trained, no
parameter fitted or transmitted, and nothing would cross a leaf,
channel, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤286 only**
(`for n in range(1, 287)` over `wave{n}/track2/*.md`, enumerated,
not an unbounded glob), plus repo `docs/*.md` and top-level `*.md`
read-only. No unbounded `wave*` glob is used anywhere, so wave287
itself (this file, and any sibling track) cannot break checker
re-runs: the bound is frozen at 286 (anti-rot).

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
trailing residual mode share (modal concentration) context, H81
trailing residual ordinal-pattern Simpson concentration context.
The next number is **H82**. (Numbering disclosure: the AI width
experiment also called "h64" in repo docs — the failed wider
MLP — is a different namespace from H64 pair coefficient descent
above; H82 is neither. H81's preregistration mentions "a new
lane (H82+)" generically for post-hoc changes; it registers no
H82 mechanism, and H82 is not an ordinal-pattern successor: it
keys on dictionary parseability of the sign sequence, not rank
order of triples.)

Bounded keyword scan (checker-asserted): "lempel", "lz76",
"lz78", "production complexity", "phrase count" and
"h82 preregistration" have **zero hits** in all prior track2
`*.md` at waves ≤286 and in repo docs. The nearest prior lanes
are H71 (sign concordance), H52 (streak-length), H81 (ordinal
Simpson), H77 (turning-point count), H79/H80 (distinct/mode) and
H35/H66 (BWT / move-to-front recodings): H82 dissociates from
each in both directions (§0 table, checker illustrates on
synthetic vectors).

| Neighbour | Why H82 is not it |
|---|---|
| H71 sign-concordance; H52 streak-length | Adjacent-sign statistics only. Alternating `+−`×64 (127 sign changes) and blocks `+`×64`−`×64 (1 change) both parse to c = 22, k = 1; `++−−`×32 (63 changes, c = 28, k = 1) vs motif `++−+−−−+`×16 (64 changes, c = 34, k = 0): near-identical change count, opposite k (checker illustrates) |
| H81 ordinal-pattern Simpson | Rank order of value triples, magnitude-order-sensitive. H82 sees signs only: an all-positive ramp and a shuffle of the same positive magnitudes both have constant sign sequence, c = 16, k = 1, while their last-64 ordinal Simpson S is 3844 vs 652 (checker illustrates). Conversely ±1 sequences move c (22 vs 35) at fixed magnitude multiset |
| H79 distinct-value; H80 mode share; H40 top-share; H73 kurtosis; H76 skewness; H72 median; H36 GARCH | Value-distribution/magnitude statistics, permutation-invariant or level-based. Alternating ±1 and a seeded shuffle of the same 64×(+1)/64×(−1) multiset (identical distinct = 2, mode = 64, every moment) have c = 22 vs 35, opposite k (checker illustrates) |
| H74 lag-1 rho1; H75 energy-slope; H77 turning-point | Serial/level statistics of values. Alternating (rho1 ≈ −0.99, 126 turning points) and blocks (rho1 ≈ +0.98, 0 turning points) both give k = 1; the motif above (rho1 ≈ −0.01) gives k = 0 — c is not a function of rho1, slope, or turning count (checker illustrates) |
| H35 Burrows–Wheeler; H66 move-to-front; H59 sorted-gap + permutation-rank; H9 exact-pattern (killed); H56 delay-embedding nearest-neighbour; H47 visit-gap | Recodings/reuse of which values occur, in what sorted or matched order. H82 transmits no rank, gap, pattern match, dictionary, or codebook entry, recodes and reorders nothing, searches no neighbours; the dictionary is rebuilt identically by the decoder from decoded signs and only its phrase count enters the key |
| H67 2-adic valuation; H69 diagonal bit; H70 popcount; H44 same-plane previous-bit; H48 parent-bit; H50 Gray-coded; H62 low-plane bypass; H57 coset-syndrome; H58 signed-digit; H60 wrap-around; H27 zero-run token; H55 sign-pair deferral | Bit-level keys/representations, a specific-value run, or sign-bit scheduling. c is a whole-window parse statistic of the sign sequence: no single residual's bits or value determine it, magnitude recodings preserving sign leave it unchanged, and H82 deliberately does not split the sign bit's key |
| H78 coefficient interpolation; H26 decorrelation trajectory; H63 gain ramp; H3/H4/H10/H12 LPC variants; H13 nonlinear taps; H24 harmonic correction; H30 ARMA; H31 Hilbert; H32 modulated delay; H34 envelope-centre pull; H53 bias cancellation; H19 intercept menu; H2 mixture-of-experts; H18 mixer-weight menu; H15 fused sign pass; H7 monotone warp; H8 fractional delay; H28 frequency-warped LPC; H29 median-clamped LPC; H33 fractional-difference taps | Alternative predictors/coefficients/corrections/weightings. H82 predicts nothing, corrects nothing, leaves residuals bit-identical; c only splits an entropy context key |
| H14 time-reversed leaf; H68 Haar lifting; H20 stage-order; H25 two-phase scan; H65 damped-sinusoid atoms; H38 set-partitioning; H17 nibble-symbol; H5 entropy-state inheritance; H54 context-state reset; H16 population priors; H21 adaptation-rate menu; H22 context-granularity menu; H23 max-plane elision; H6 range truncation; H37 distance-transform; H39 changepoint; H43 leaf-position quartile; H45 magnitude mirror; H46 model-surprise; H49 excess-over-neighbourhood-max; H51 temperature recalibration; H61 partial pooling; H1 side-information | Recodings, reorderings, transforms, atoms, menus, priors or other context keys. H82 recodes, reorders and transforms nothing; sample order, residual alphabet as coded, and coder are incumbent — c merely *measures* how parseable the trailing sign grammar is |
| D1 non-causal FIR (rejected below kill gate); D4 parity future context (queued) | Future-sample prediction/context. H82 is strictly causal (already-decoded residuals only, window ends at the block anchor) |
| Pool/component/pattern-library (closed negative at scale) | Cross-track/segment reuse. H82 state resets every leaf and reuses nothing; its dictionary never leaves the 128-sign window |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H82 has no weights, no training, one frozen integer threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

Magnitude, moment, median, serial-correlation, energy-slope,
trajectory-shape, support-size, mode-share and ordinal-pattern
contexts price a residual by how large recent residuals *are*,
how their values are distributed, or how their *order* ranks;
none records whether the recent up/down/zero *sign grammar* is
itself compressible. A low phrase count is what a stable
periodic oscillation, a tonal glide the predictor tracks with a
repeating error sign pattern, or any locally deterministic sign
regime might produce, and there the next residual's magnitude
plausibly follows a tighter conditional distribution than the
incumbent context prices; a high phrase count (near the
iid-sign reference) is what noise-like, richly textured material
might produce, where the next magnitude plausibly spreads wider.
At fixed incumbent context (magnitude tier, parent bits, plane,
mixer state), a binary regular/irregular-sign-grammar split on
significance and refinement bits might therefore let the
arithmetic coder price each regime closer to its own conditional
entropy. c is deliberately sign-only: invariant under any
per-sample positive rescaling and under any magnitude change
preserving sign, so it carries grammar information that is, by
construction, not a function of level, moments, support size,
mode share, or rank order — while, unlike H79/H80, it is
sensitive to the sequence order those statistics discard. The
sign bit is deliberately excluded: c is invariant under the
global sign flip `r → −r` (+/− swap is a symbol relabelling;
phrase equality and hence c are preserved), so it contains no
polarity information, which is coherent for magnitude bits but
would mix opposite sign distributions. If the incumbent
magnitude/parent/mixer contexts already absorb sign regularity
implicitly (the mixer plausibly sees sign history — see §4),
H82 would gain nothing and exact-size admission (§3) would
reject it leaf by leaf — the expected failure mode, not a
protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, samples are grouped in blocks of 32 from
the leaf start. For sample `i` let the block anchor be
`a = 32·floor(i/32)`. If `a < 128`, `k = 0` (warm-up). Otherwise
let the window be the 128 already-decoded residuals
`r[a−128 .. a−1]` of this leaf (same channel; reset at every
leaf boundary), mapped to sign symbols `s ∈ {−1, 0, +1}` by
`s = sign(r)` (zero is its own symbol). Parse `s` left to right
with the greedy dictionary rule: maintain a dictionary `D` of
phrases, initially empty, and a position `p = 0`; repeatedly
take the shortest prefix `s[p .. p+l−1]` (`l ≥ 1`) that is not
in `D`, add it to `D`, count one phrase, and advance `p` by
`l`; if the remaining suffix is already in `D` (every prefix of
it is in `D`), count it as one final phrase and stop. Let `c`
be the total phrase count. Then, held constant for the whole
block `a .. a+31` (truncated at leaf end):

    k = 1  iff  a ≥ 128  and  c ≤ 28
    k = 0  otherwise (including warm-up a < 128)

Threshold placement, frozen here before any measurement: on
synthetic reference sequences (arithmetic anchors only, not
evidence) a constant or silent window parses to c = 16,
alternating `+−` and two-block signs to c = 22, the period-4
motif `++−−` to c = 28, the period-6 motif `+++−−−` to c = 31,
a period-8 motif to c = 34, and seeded iid binary signs to
c ≈ 35 (checker illustrates). `c ≤ 28` therefore admits sign
grammars at least as regular as a period-4 motif and sits
clearly below the iid-binary reference, without requiring
near-constancy. There is no distribution-free reference for c on
real residuals (it depends on the predictor's error dynamics and
zero rate), so this threshold is an admitted frozen guess; real
c prevalence is unknown and unmeasured, and no claim is made
from the placement. Window 128, warm-up 128, block 32, sign
alphabet, parse rule and threshold c ≤ 28 are frozen here;
changing any of them after seeing data would be a new lane
(H83+), not a re-roll of H82.

Frozen properties (checker-asserted on synthetic vectors):
`16 ≤ c ≤ 128` (minimum at a constant window, phrases of length
1..15 covering 120 symbols plus a final repeat phrase; 15
phrases cover at most 120 < 128 symbols, so c ≥ 16; maximum is
the trivial one-phrase-per-symbol bound); c is invariant under
the global sign flip, under any per-sample positive rescaling,
and under any magnitude change preserving every sign; c is
*not* invariant under permutation of the window, *not* invariant
under adding a constant (which moves signs), and *not*
determined by sign-change count, rho1, turning count, distinct
count, mode share, moments, or ordinal Simpson S (dissociations
in §0). Zero behaviour, stated honestly: silence parses to
c = 16, k = 1, saturation disclosed — where bits are already
near-free the split can only dilute; heavily zero (quiet/
quantised) windows are pushed toward low c regardless of true
dynamics. Block-hold behaviour: k changes only at block anchors
and is computed from a window ending at the anchor, so it is up
to 31 samples stale by block end; checker asserts block
constancy and warm-up on a synthetic stream. No floating point
is needed — only sign extraction and phrase equality — so there
is no overflow surface at any residual magnitude.

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for the significance and
refinement bits of sample `i` (not the sign bit, per §1), but
only in leaves where the §3 selector admits the lane. Nothing
else changes: same predictor, same residuals, same scan order,
same coder, same flush rules. The decoder reproduces `k` exactly
from already-decoded residuals; no side information beyond the
selector is transmitted.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H82 iff its length `L > 128` samples
(decoder-derivable from the leaf header: at `L ≤ 128` no block
anchor reaches `a ≥ 128` with samples remaining, so `k` could
never fire and no selector is carried). Each offered leaf would
carry a 1-bit selector (H82 on/off), coded in the incumbent
leaf-header syntax and charged at its exact coded size. The
encoder would compute, for each offered leaf, the exact total
coded size in bytes (payload + selector + any flush/alignment
the incumbent syntax imposes) with H82 off and with H82 on, and
admit H82 for that leaf **iff on-size < off-size strictly**;
ties reject (incumbent wins). Admission is therefore never
lossy per leaf by construction, and any future aggregate gain
would be net of selector, dilution, and flush — no estimated,
modelled, or entropy-proxy size may substitute for the exact
byte count at admission or at the §5 gates.

Complete accounting of every cost H82 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf (`L > 128`), exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H82. Non-offered leaves (`L ≤ 128`) carry no selector (offered-ness is decoder-derivable, §3) |
| Transmitted parameters / tables | **Zero.** Window, warm-up, block, sign alphabet, parse rule and threshold are frozen format constants (§2); the parse dictionary is rebuilt from decoded signs, never transmitted; no per-leaf, per-track or global table or initial context counts are transmitted (split states start from the incumbent's own initialisation, so their adaptation cost is paid in payload bits and captured by exact size) |
| Context dilution / adaptation | Splitting doubles the primary-context state count for significance/refinement bits in admitted leaves; the extra adaptation bits are inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; plus one 128-sign parse per 32 samples. No extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Once per 32 samples: parse 128 ternary signs. A naive dictionary compare is O(128²) = 16,384 symbol compares per block worst case (≤512/sample amortised worst case); a trie implementation is O(128 · max phrase length). This is materially heavier than a sliding-sum key and is stated as a real cost: **0 neural MACs**, no divides; state per channel is a 128-entry sign ring (128 B as int8, 32 B packed) plus dictionary/trie scratch rebuilt per block. Decode would need hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks and confounds (stated before any run)

- **Near-iid sign sequence (principal risk):** after a good
  predictor, residual signs may be close to iid fair coins on
  most material, putting c near its iid reference (~35 binary,
  higher with zeros) and k = 1 rare outside strongly periodic
  passages. If k prevalence is very low, prevalence caps any
  gain below the advance gate no matter how clean the regime
  separation is where it fires.
- **Redundancy with mixer/sign history:** c is not determined by
  sign concordance or streaks (§0), but the incumbent mixer
  plausibly already conditions on recent sign/magnitude history,
  and sign regularity is plausibly correlated with whatever
  trajectory information it exploits; the orthogonal component
  may be too small to pay for dilution.
- **Threshold misses longer-period grammar:** the frozen
  c ≤ 28 admits period-4 regularity but not the period-6 motif
  (c = 31) or period-8 motif (c = 34) on synthetic anchors; if
  real sign regularity lives at longer periods, H82 as frozen
  would miss it, and discovering that would justify a *new*
  preregistration, not a post-hoc change of this one.
- **Zero-inflation / quietness proxy:** zero is a symbol, so
  quiet or quantised windows with many zero residuals parse
  cheaply and silence saturates at c = 16, k = 1, where bits are
  already near-free. k may therefore be partly a quietness proxy
  in disguise, already priced by incumbent magnitude contexts,
  despite being sign-only in principle.
- **Parse instability:** the greedy parse is a global function
  of the window; one sign flip early in the window can reparse
  everything after it and move c discontinuously (checker
  illustrates bounded movement on one synthetic stream, but no
  small Lipschitz constant is claimed). k may therefore flicker
  block to block near the threshold, splitting contexts on
  noise.
- **Block-hold staleness:** k is held for 32 samples from a
  window ending at the block anchor; a regime change mid-block
  is priced with the previous block's key, and the 128-sample
  warm-up means short leaves never offer the lane and the first
  128 samples of every offered leaf are un-split.
- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; if the regular-grammar regime is
  too rare (or too common) after a good predictor, adaptation
  cost might exceed the conditional-information gain. Exact
  admission bounds damage to the selector bit on rejected leaves
  but cannot create a gain that is not there.
- **Decoder cost:** the per-block parse (§3) is the heaviest
  decoder state/compute of the recent binary-context lanes; even
  a passing compression gate would not by itself justify
  shipping without hardware decode measurement.
- **Interaction:** gains, if any, might not stack with
  H66/H59/H71/H72/H73/H74/H75/H76/H77/H79/H80/H81-style lanes;
  H82 must be measured against the incumbent alone, never summed
  with other lanes.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar
  kills H82 without touching held-out data; a held-out saving
  that exists only with the selector uncharged is not a saving;
  k prevalence on validation outside 1%–99% of offered samples
  falsifies the threshold placement as registered (report it,
  do not re-roll the threshold). The §5 protocol also requires
  reporting, on validation only, the zero-symbol fraction of
  windows when k = 1 (a diagnostic for zero-inflation, never a
  tuning input) and the c distribution percentiles (report only).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input.

1. **Stage A (screen, validation only):** implement H82 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, offered/admitted leaf
   prevalence, k prevalence, c percentiles, and the zero-symbol
   fraction when k = 1 (§4 diagnostic) reported. Proceed to
   Stage B only if the exact net saving rate on validation-87 is
   ≥ 0.02% of the validation-87 incumbent total; otherwise stop —
   H82 is dead without touching held-out data.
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
   inconclusive, lane parked, no threshold/window/block re-roll,
   no second held-out shot.
4. No parameter (window 128, warm-up 128, block 32, sign
   alphabet, parse rule, threshold c ≤ 28, offered rule
   `L > 128`) may be tuned on validation or held-out data at any
   stage; any change is a new preregistration. Report honest
   measured numbers including negative results; claim no gain
   from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~88%
kill (≤18082B), ~9% inconclusive band, ~3% advance (≥45206B),
so **P(advance) ≈ 3%**, with a median saving guess around
0–0.004% of held-out (≈0–3616B) if admitted anywhere at all.
These are judgement priors for planning only, not measurements;
they claim no gain and would be replaced, not confirmed, by any
future §5 measurement. Reasoning: single binary context splits
in this H-series repeatedly face dilution plus redundancy
against an already rich magnitude/parent/mixer context stack,
and c has structural handicaps — residual signs after a good
predictor may be near-iid so k fires rarely, the frozen
threshold misses period-6+ sign grammar, zero-inflation makes
k partly a quietness proxy, and parse instability plus
block-hold staleness blur the regime boundary. The reason to
rate advance as high as ~3% is that sign-grammar parseability
is information no incumbent level, moment, median, support-size,
mode-share, concordance, or rank-order statistic contains: c is
magnitude-blind where every one of those is magnitude-sensitive,
order-sensitive where H79/H80 are permutation-invariant, and it
dissociates from sign-change count at fixed change rate in both
directions — a locally deterministic up/down grammar is a
genuinely different regime signal from how large, how varied,
how repeated, or how rank-ordered the recent residuals are.

## 7. Revisit conditions

H82 as registered is not to be re-rolled. A successor lane
(H83+) revisiting sign-grammar complexity would be justified
only if at least one of these holds, and would need its own
preregistration with its own gates before any measurement:

- An authorised §5 Stage A run reports k prevalence inside
  1%–99% but a saving below the Stage A bar, *and* the
  zero-symbol diagnostic shows zeros are rare when k = 1 — i.e.
  the statistic is live and not a quietness proxy, but the
  frozen threshold/window/block or the sign-only alphabet is the
  binding limitation (a successor might parse a sign+magnitude-
  tier alphabet or a longer window, which H82 deliberately does
  not).
- The incumbent context stack changes materially (e.g. a future
  lane lands that removes or weakens mixer sign-history
  conditioning), so the redundancy argument in §4 no longer
  applies as stated.
- A licence-verified corpus with substantially more
  periodic/tonal material becomes the measurement basis,
  changing the prevalence regime the threshold was guessed for.
- Exact-size leaf admission becomes cheaper in syntax (e.g. a
  future format revision carries leaf selectors at lower charged
  cost), changing the dilution/selector balance in §3.

Absent one of those, a kill or inconclusive result closes the
sign-sequence phrase-count direction at this window/block/
threshold family, and no threshold, window, block, alphabet or
parse-rule variant is to be tried on validation or held-out data
under H82's name.
