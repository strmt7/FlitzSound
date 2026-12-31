# Wave288 Track2 — H83 preregistration: decoder-derivable trailing residual exceedance-count dispersion (Fano) context lane

Scratch only (`~/workspace/flitzsound-work/wave288/track2/`). Repo
`~/workspace/flitzsound-work/FlitzSound` read-only at freeze F
`ed230ad`; no repo edits/commits/pushes/builds/encodes/downloads/
training this track, and the experiment below is **NOT run**.
Standing: frozen held-out 33/33 e8 total **90,411,667 B**
(90411667B), −5.36% vs FLAC-8, −0.99% vs Monkey's, +1.15% vs
OptimFROG-max, NOT SOTA. **No gain claimed; nothing measured on
real audio; preregistration only.** Every outcome statement is
modal: H83 might help, might not, and only the §5 gates applied
to a future exact measurement would decide. Checker: `check.py`,
output in `check.log`; its synthetic illustrations are arithmetic
checks only, labelled synthetic, and are **not evidence** of any
compression effect.

Family: **one extra decoder-known binary context key, derived
from the dispersion across 16 subblocks of the count of
"exceedances" — trailing residuals whose magnitude exceeds the
trailing mean absolute residual — in the preceding 256
already-decoded residuals of the same leaf: samples in a
32-sample block whose preceding window had its large residuals
concentrated into a few subblocks (clustered transients /
bursty innovation) are priced in a split context state for
their significance and refinement bits; all other samples, and
every sign bit, keep the incumbent key un-split.** Only the
subblock distribution of above-mean magnitudes enters: no sign,
exact magnitude beyond the mean comparison, moment, rank order,
or spacing of individual exceedances is used. Predictor,
coefficients, scan order, residual values, arithmetic coder and
every other context would be incumbent; the only format addition
would be a 1-bit selector per offered leaf (§3), charged inside
exact-size admission. No model would be learned or trained, no
parameter fitted or transmitted, and nothing would cross a leaf,
channel, track, or pool boundary.

## 0. Numbering and duplication / distinctness check

Bounded evidence (checker-asserted, re-runnable): prior preregs
were scanned by explicit wave number **≤287 only**
(`for n in range(1, 288)` over `wave{n}/track*/*.md`, enumerated,
not an unbounded glob), plus repo `docs/*.md` and top-level `*.md`
read-only. No unbounded `wave*` glob is used anywhere, so wave288
itself (this file, and any sibling track) cannot break checker
re-runs: the bound is frozen at 287 (anti-rot). Wave287 track6
is the **H82** preregistration (sign-sequence phrase count), read
in full for this track; its §0 registry lists H1–H81 and its §5
states the gates re-derived in §5 below. A heading scan over
waves ≤287 finds no H-number above 82. The next number is
**H83**. (Disclosure: H82's §7 mentions "a successor lane
(H83+)" generically for sign-grammar successors; it registers no
H83 mechanism, and H83 is not a sign-grammar successor — it keys
on subblock dispersion of above-mean magnitudes, not sign
parseability. The AI width experiment also called "h64" in repo
docs is a different namespace from H64 below.)

Recovered prior titles: H1 predictive coding of leaf
side-information, H2 causal mixture-of-experts, H3
backward-adaptive LPC refinement, H4 sparse long-lag taps, H5
entropy-state inheritance + flush carry, H6 range truncation +
predicted-value context, H7 monotone warp predictor, H8
inter-channel long/fractional delay, H9 exact-pattern segment
modes (killed), H10 entropy-objective (IRLS) LPC (overlaps
queued F1), H11 arithmetic-payload tail truncation (killed),
H12 lag-windowed autocorrelation LPC (killed, r1 = 0.00593%),
H13 nonlinear feature taps, H14 time-reversed causal leaf, H15
fused sign pass on predictor trajectory, H16 frozen population
priors, H17 nibble-symbol arithmetic, H18 mixer-weight menu, H19
residual intercept menu, H20 cascade stage-order permutation,
H21 bitplane adaptation-rate menu, H22 context-granularity menu,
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
trailing residual ordinal-pattern Simpson concentration context,
H82 trailing residual sign-sequence phrase-count complexity
context.

Bounded keyword scan (checker-asserted): "fano", "exceedance",
"dispersion index", "clustered exceedance", "subblock count"
and "h83 preregistration" have **zero hits** in all prior
`track*/*.md` at waves ≤287 and in repo docs. Honest near-hits,
inspected not hidden: the generic word "burstiness" appears in
H27 (zero-run hazard discussion) and H47 (visit-gap discussion)
as a motivating phenomenon, and "point-process" appears in H37
(distance-transform geometry); none registers a subblock
exceedance-count dispersion statistic, a mean-absolute
exceedance threshold, or anything equivalent to §2. The nearest
prior lanes are H36 (GARCH variance), H39 (changepoint age),
H40/H73/H76/H79/H80 (value-distribution statistics), H47
(visit-gap), H75 (energy slope), H82 (sign grammar) and H27
(zero-run): H83 dissociates from each (§0 table, checker
illustrates on synthetic vectors).

| Neighbour | Why H83 is not it |
|---|---|
| H40 top-share; H73 kurtosis; H76 skewness; H79 distinct-value; H80 mode share; H72 median; H41 mass-asymmetry | Value-distribution statistics: permutation-invariant (or level-based). Checker: one fixed multiset (32×10, 224×1) arranged dispersed (2 large per subblock, D = 0, k = 0), clustered at the start (D = 7168, k = 1) and clustered in the centre (D = 7168, k = 1) — identical distinct count, mode, every moment, top-share and median, opposite k |
| H75 energy-slope; H39 changepoint segment-age | First-vs-second-half level / time since a break. Centre-clustered and dispersed arrangements above have identical half-window energies (1712 = 1712) yet opposite k; start-clustered vs centre-clustered have opposite slopes yet the same k = 1. D is not a function of slope or segment age |
| H36 GARCH conditional variance; H63 gain ramp | A level estimate of current conditional variance/gain. D is scale-invariant (checker: ×7 rescaling leaves counts, D and k unchanged) and measures *where in the window* large residuals fell, not how large the current variance is: a loud-but-even window and a quiet-but-even window both give k = 0 |
| H74 lag-1 rho1; H77 turning-point; H81 ordinal Simpson; H52 streak; H71 sign-concordance; H82 sign phrase-count | Serial/shape/sign statistics of values or signs. D is sign-blind (checker: global sign flip and alternating-sign relabelling leave k unchanged) and spacing-blind within a subblock; sign grammar, rank order and turning structure can move freely at fixed subblock counts |
| H27 zero-run token; H47 visit-gap; H37 distance-transform | Run lengths, context recency, or per-plane distance to nearest significant sample. H83 counts no runs, visits, or distances; a window with no zeros at all can fire k = 1, and exceedance spacing inside/across subblocks beyond the 16 counts is discarded |
| H49 excess-over-neighbourhood-max; H42 own-magnitude-tier; H45 magnitude mirror; H6 predicted-value context | Per-sample magnitude comparisons. H83's threshold is the window mean absolute value and its statistic is a whole-window count dispersion; no single sample's magnitude determines k |
| H35 Burrows–Wheeler; H66 move-to-front; H59 sorted-gap + permutation-rank; H9 exact-pattern (killed); H56 delay-embedding nearest-neighbour | Recodings/reuse of which values occur, in what sorted or matched order. H83 transmits no rank, gap, pattern match or codebook entry, recodes and reorders nothing, searches no neighbours |
| H67 2-adic valuation; H69 diagonal bit; H70 popcount; H44 same-plane previous-bit; H48 parent-bit; H50 Gray-coded; H62 low-plane bypass; H57 coset-syndrome; H58 signed-digit; H60 wrap-around; H55 sign-pair deferral; H17 nibble-symbol; H38 set-partitioning | Bit-level keys/representations or sign-bit scheduling. k is a whole-window count statistic: magnitude recodings preserving the above/below-mean pattern leave it unchanged, and H83 deliberately does not split the sign bit's key |
| H78 coefficient interpolation; H26 decorrelation trajectory; H3/H4/H10/H12 LPC variants; H13 nonlinear taps; H24 harmonic correction; H30 ARMA; H31 Hilbert; H32 modulated delay; H34 envelope-centre pull; H53 bias cancellation; H19 intercept menu; H2 mixture-of-experts; H18 mixer-weight menu; H15 fused sign pass; H7 monotone warp; H8 fractional delay; H28 frequency-warped LPC; H29 median-clamped LPC; H33 fractional-difference taps | Alternative predictors/coefficients/corrections/weightings. H83 predicts nothing, corrects nothing, leaves residuals bit-identical; k only splits an entropy context key |
| H14 time-reversed leaf; H68 Haar lifting; H20 stage-order; H25 two-phase scan; H65 damped-sinusoid atoms; H5 entropy-state inheritance; H54 context-state reset; H16 population priors; H21 adaptation-rate menu; H22 context-granularity menu; H23 max-plane elision; H43 leaf-position quartile; H46 model-surprise; H51 temperature recalibration; H61 partial pooling; H1 side-information; H11 tail truncation (killed) | Recodings, reorderings, transforms, atoms, menus, priors or other context keys. H83 recodes, reorders and transforms nothing; sample order, residual alphabet as coded, and coder are incumbent — k merely *measures* how unevenly above-mean residuals are distributed over subblocks |
| D1 non-causal FIR (rejected below kill gate); D4 parity future context (queued) | Future-sample prediction/context. H83 is strictly causal (already-decoded residuals only, window ends at the block anchor) |
| Pool/component/pattern-library (closed negative at scale) | Cross-track/segment reuse. H83 state resets every leaf and reuses nothing |
| Standalone MLP/GRU/CTW, h64 wider MLP (failed guarded gate), Mode-3/h48 mixer (integrated) | Learned/trained models. H83 has no weights, no training, one frozen integer threshold; it would be measured against the incumbent including Mode-3/h48, never summed with them |

## 1. Hypothesis — why it could help

Magnitude, moment, median, support-size, mode-share,
serial-correlation, energy-slope, trajectory-shape,
ordinal-pattern and sign-grammar contexts price a residual by
how large recent residuals *are*, how their values are
distributed, how their order ranks, or how regular their signs
are; none records whether the recent *large* residuals arrived
evenly or in bursts. In real audio, prediction failures are
plausibly clustered: onsets, transients, consonants, bow/pluck
attacks and other locally non-stationary events produce runs of
above-average innovations separated by stretches the predictor
tracks well, while sustained stationary texture spreads its
large residuals more evenly. At fixed incumbent context
(magnitude tier, parent bits, plane, mixer state), the next
residual's magnitude distribution plausibly differs between a
recently-bursty regime (still inside or just after an event:
wider, heavier-tailed) and an even regime (tighter), so a binary
clustered/even split on significance and refinement bits might
let the arithmetic coder price each regime closer to its own
conditional entropy. The statistic is deliberately coarse —
above/below the window's own mean absolute value, counted per
16-sample subblock — so it is scale-invariant and sign-blind,
carrying event-clustering information that is, by construction,
not a function of level, moments, support size, mode share,
rank order, or sign grammar, while, unlike H79/H80, it is
sensitive to the temporal arrangement those statistics discard.
The sign bit is deliberately excluded: k is invariant under
`r → −r`, so it contains no polarity information, which is
coherent for magnitude bits but would mix opposite sign
distributions. If the incumbent magnitude/parent/mixer contexts
already absorb burstiness implicitly (the mixer plausibly sees
recent magnitude history — see §4), H83 would gain nothing and
exact-size admission (§3) would reject it leaf by leaf — the
expected failure mode, not a protocol defect.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Per leaf and channel, samples are grouped in blocks of 32 from
the leaf start. For sample `i` let the block anchor be
`a = 32·floor(i/32)`. If `a < 256`, `k = 0` (warm-up).
Otherwise let the window be the 256 already-decoded residuals
`r[a−256 .. a−1]` of this leaf (same channel; reset at every
leaf boundary), partitioned into 16 consecutive subblocks of 16.
Let `A = Σ|r|` over the window. A residual is an *exceedance*
iff `256·|r| > A` (strictly above the mean absolute value;
integer comparison, no division). Let `c_j` (j = 0..15) be the
exceedance count in subblock `j`, `C = Σc_j`, and

    D = 16·Σc_j² − C²        (= 16·Σ(c_j − C/16)²)

Then, held constant for the whole block `a .. a+31` (truncated
at leaf end):

    k = 1  iff  a ≥ 256  and  C ≥ 16  and  D ≥ 24·C
    k = 0  otherwise (including warm-up a < 256)

`D/(16C)` is the Fano factor (variance/mean) of the subblock
counts, so `D ≥ 24C` is exactly Fano ≥ 1.5; the integer form
above is normative and no floating point is used anywhere.
Threshold placement, frozen here before any measurement: on
synthetic reference windows (arithmetic anchors only, not
evidence) perfectly even counts give D = 0; mild unevenness
(counts 4,4,4,4,2,2,2,2,1×8; C = 32) gives D = 384 = 12C;
counts 3×8/1×8 give D = 256 = 8C; half the subblocks at 4 and
half at 0 (C = 32) gives D = 1024 = 32C and fires; fully
clustered counts give D = 7168 = 224C; seeded iid-like synthetic
windows give D/C ≈ 4–13, below threshold (checker illustrates).
Fano ≥ 1.5 therefore requires clustering clearly beyond
independent-arrival dispersion (Fano ≈ 1 − C/256 < 1 for
independent exceedances) without requiring extreme
concentration. The `C ≥ 16` guard (mean ≥ 1 exceedance per
subblock) prevents a handful of outliers from firing the key on
count noise alone: checker illustrates 15 huge clustered
residuals (D = 225C) held at k = 0 by the guard, where 16 fire.
There is no distribution-free reference for D/C on real
residuals (it depends on the predictor's error dynamics), so
this threshold is an admitted frozen guess; real k prevalence
is unknown and unmeasured, and no claim is made from the
placement. Window 256, subblocks 16×16, warm-up 256, block 32,
mean-absolute exceedance rule, guard C ≥ 16 and threshold
D ≥ 24C are frozen here; changing any of them after seeing data
would be a new lane (H84+), not a re-roll of H83.

Frozen properties (checker-asserted on synthetic vectors):
`0 ≤ D ≤ 16384` (D = 0 iff all counts equal; maximum at counts
16×8/0×8, C = 128); k is invariant under the global sign flip,
under any per-sample sign relabelling, and under any positive
rescaling of the whole window; k is *not* invariant under
permutation of the window, *not* invariant under adding a
constant, and *not* determined by distinct count, mode share,
moments, top-share, median, half-window energies, or slope
(dissociations in §0). Silence/constant behaviour, stated
honestly: a constant-magnitude or silent window has C = 0 and
k = 0 — no saturation into the split state where bits are
already near-free, the opposite failure shape from H82.
Block-hold behaviour: k changes only at block anchors and is
computed from a window ending at the anchor, so it is up to 31
samples stale by block end, and the 256-sample window means the
statistic lags regime changes by up to a full window; checker
asserts block constancy and warm-up on a synthetic stream.
Overflow: `A` and `256·|r|` need 64-bit integers at any
plausible residual magnitude (256·2³¹ = 2³⁹); D, C and 24C fit
in 32 bits. No divides, no floating point.

Where `k` applies: `k` would be appended as one extra bit to the
incumbent primary context key for the significance and
refinement bits of sample `i` (not the sign bit, per §1), but
only in leaves where the §3 selector admits the lane. Nothing
else changes: same predictor, same residuals, same scan order,
same coder, same flush rules. The decoder reproduces `k` exactly
from already-decoded residuals; no side information beyond the
selector is transmitted.

## 3. Exact-size admission and full bit-cost accounting

A leaf is *offered* H83 iff its length `L > 256` samples
(decoder-derivable from the leaf header: at `L ≤ 256` no block
anchor reaches `a ≥ 256` with samples remaining, so `k` could
never fire and no selector is carried). Each offered leaf would
carry a 1-bit selector (H83 on/off), coded in the incumbent
leaf-header syntax and charged at its exact coded size. The
encoder would compute, for each offered leaf, the exact total
coded size in bytes (payload + selector + any flush/alignment
the incumbent syntax imposes) with H83 off and with H83 on, and
admit H83 for that leaf **iff on-size < off-size strictly**;
ties reject (incumbent wins). Admission is therefore never
lossy per leaf by construction, and any future aggregate gain
would be net of selector, dilution, and flush — no estimated,
modelled, or entropy-proxy size may substitute for the exact
byte count at admission or at the §5 gates.

Complete accounting of every cost H83 could impose:

| Cost item | Charged how |
|---|---|
| Selector | 1 bit per offered leaf (`L > 256`), exact coded size in leaf header, inside the admission comparison and both §5 totals — including on leaves that reject H83. Non-offered leaves (`L ≤ 256`) carry no selector (offered-ness is decoder-derivable, §3) |
| Transmitted parameters / tables | **Zero.** Window, subblock partition, warm-up, block, exceedance rule, guard and threshold are frozen format constants (§2); no per-leaf, per-track or global table or initial context counts are transmitted (split states start from the incumbent's own initialisation, so their adaptation cost is paid in payload bits and captured by exact size) |
| Context dilution / adaptation | Splitting doubles the primary-context state count for significance/refinement bits in admitted leaves; the extra adaptation bits are inside the exact on-size, never estimated separately or waived |
| Flush / alignment | Whatever the incumbent leaf syntax imposes, identical accounting on both sides of the admission comparison |
| Encoder compute | One extra entropy-coding pass over offered leaves (coding each both ways), as incumbent exact-size trials already do; plus one 256-sample count pass per 32 samples. No extra predictor search. Not a bit cost; stated for honesty |
| Decoder compute/state | Once per 32 samples: 256 absolute values, one 64-bit sum, 256 integer compares, 16 counters — O(256) simple ops per block (8/sample amortised), **0 neural MACs**, no divides; state per channel is a 256-entry residual ring (or magnitudes only) plus 16 counters. Cheaper than H82's parse; still needs hardware measurement before any ship decision (out of scope for the compression gate) |
| Format/version cost | The selector bit itself is the only syntax addition; if a future format revision needed a version bump to carry it, that is a one-time container decision for Greg, not a per-file bit cost, and is not hidden inside the §5 numbers |

## 4. Risks and confounds (stated before any run)

- **Redundancy with mixer/magnitude history (principal risk):**
  D is not determined by moments, slope, or level (§0), but the
  incumbent mixer plausibly already conditions on recent
  magnitude history, and recent burstiness is plausibly
  correlated with whatever trajectory information it exploits;
  the orthogonal component may be too small to pay for dilution.
- **Prevalence unknown:** if real residual exceedances are near
  independent given the incumbent contexts, D/C sits near its
  independent-arrival reference (< 16 in D/C units, Fano < 1)
  and k = 1 may be rare; if material is mostly bursty, k may be
  near-always 1. Either extreme caps any gain below the advance
  gate no matter how clean the regime separation is.
- **Mean-threshold sensitivity:** the exceedance bar is the
  window's own mean absolute value, so a few huge outliers raise
  the bar and can *reduce* C and reshape counts non-monotonically;
  k is partly a tail-shape statistic in disguise despite being
  arrangement-based in intent, and tail shape is what H40/H73
  already price.
- **Subblock phase arbitrariness:** subblock boundaries are
  fixed relative to the leaf start; a burst straddling a boundary
  is split across two counts and dilutes D, while the same burst
  aligned inside one subblock fires. k therefore has an arbitrary
  phase sensitivity that real event timing does not respect.
- **Window lag / block-hold staleness:** the 256-sample window
  plus 32-sample hold means k describes clustering that may have
  ended up to ~288 samples ago; a transient regime may be priced
  with the previous regime's key, and the 256-sample warm-up
  means short leaves never offer the lane and the first 256
  samples of every offered leaf are un-split.
- **Coarseness:** above/below-mean binarisation discards how far
  above the mean an exceedance is and where inside a subblock it
  fell; if the useful signal is in exceedance size or fine
  spacing (H37/H47 territory), H83 as frozen cannot see it.
- **Dilution:** splitting every primary context in an admitted
  leaf doubles its state count; if the clustered regime is too
  rare (or too common) after a good predictor, adaptation cost
  might exceed the conditional-information gain. Exact admission
  bounds damage to the selector bit on rejected leaves but cannot
  create a gain that is not there.
- **Interaction:** gains, if any, might not stack with
  H36/H39/H40/H47/H72/H73/H75/H79/H80/H81/H82-style lanes; H83
  must be measured against the incumbent alone, never summed with
  other lanes.
- **Falsifiers:** selector-off output not byte-identical to
  incumbent, or any round-trip failure, invalidates the
  implementation (not a lane result); Stage A below its bar kills
  H83 without touching held-out data; a held-out saving that
  exists only with the selector uncharged is not a saving; k
  prevalence on validation outside 1%–99% of offered samples
  falsifies the threshold placement as registered (report it, do
  not re-roll the threshold). The §5 protocol also requires
  reporting, on validation only, the C distribution and D/C
  percentiles (diagnostics for guard/threshold behaviour, never
  tuning inputs).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits
and the frozen held-out 33); **no synthetic audio** at any stage,
no downloads beyond the already-verified corpus, and synthetic
vectors appear only in `check.py` arithmetic illustrations, never
as measurement input. Held-out data stays untouched unless and
until Stage A passes.

1. **Stage A (screen, validation only):** implement H83 behind a
   flag in scratch (post-freeze, only when authorised); verify
   bit-exact round-trip and that selector-off output is
   byte-identical to incumbent. Replay on validation-87 excerpts
   only, exact bytes, selector charged, offered/admitted leaf
   prevalence, k prevalence, C distribution and D/C percentiles
   (§4 diagnostics) reported. Proceed to Stage B only if the
   exact net saving rate on validation-87 is ≥ 0.02% of the
   validation-87 incumbent total; otherwise stop — H83 is dead
   without touching held-out data.
2. **Stage B (one held-out shot):** only if Stage A passes, run
   the frozen configuration once on the frozen held-out 33
   (20 s excerpts, e8 settings otherwise), exact bytes, selector
   charged, per-track table published either way.
3. **Gates on held-out total 90411667B** (verified against H82
   §5, wave287/track6, and re-derived here): kill if saving
   **≤ 18082B**; advance (to integration discussion, not
   automatic landing) only if saving **≥ 45206B**. Arithmetic:
   0.02% of 90411667 = 90411667 × 0.0002 = 18082.3334, floored
   to **18082**; 0.05% of 90411667 = 90411667 × 0.0005 =
   45205.8335, ceiled to **45206**. Between the gates:
   inconclusive, lane parked, no threshold/window/subblock
   re-roll, no second held-out shot.
4. No parameter (window 256, subblocks 16×16, warm-up 256, block
   32, exceedance rule, guard C ≥ 16, threshold D ≥ 24C, offered
   rule `L > 256`) may be tuned on validation or held-out data at
   any stage; any change is a new preregistration. Report honest
   measured numbers including negative results; claim no gain
   from Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely outcome, in my judgement: **kill** — perhaps ~87%
kill (≤18082B), ~9% inconclusive band, ~4% advance (≥45206B),
so **P(advance) ≈ 4%**, with a median saving guess around
0–0.005% of held-out (≈0–4520B) if admitted anywhere at all.
These are judgement priors for planning only, not measurements;
they claim no gain and would be replaced, not confirmed, by any
future §5 measurement. Reasoning: single binary context splits
in this H-series repeatedly face dilution plus redundancy
against an already rich magnitude/parent/mixer context stack,
and H83 has structural handicaps — the mean-absolute bar makes
k partly a tail-shape proxy, subblock phase is arbitrary, and
the 256+32 lag blurs the regime boundary. The reason to rate
advance as high as ~4% is that event clustering is physically
real in audio innovation processes and the statistic is
arrangement-sensitive where every value-distribution neighbour
(H40/H72/H73/H76/H79/H80) is permutation-invariant, level-blind
where H36/H63/H75 are level-based, and sign-blind where
H71/H82 are sign-based — *when* the large residuals fell,
relative to each other, is information none of those contains.

## 7. Revisit conditions

H83 as registered is not to be re-rolled. A successor lane
(H84+) revisiting exceedance clustering would be justified only
if at least one of these holds, and would need its own
preregistration with its own gates before any measurement:

- An authorised §5 Stage A run reports k prevalence inside
  1%–99% but a saving below the Stage A bar, *and* the C/D/C
  diagnostics show the guard and threshold are not the binding
  limitation — i.e. the statistic is live but the frozen
  window/subblock/mean-bar form is (a successor might use a
  median-absolute bar, overlapping subblocks, or a shorter
  window, which H83 deliberately does not).
- The incumbent context stack changes materially (e.g. a future
  lane lands that removes or weakens mixer magnitude-history
  conditioning), so the redundancy argument in §4 no longer
  applies as stated.
- A licence-verified corpus with substantially more
  transient/onset-dense material becomes the measurement basis,
  changing the prevalence regime the threshold was guessed for.
- Exact-size leaf admission becomes cheaper in syntax (e.g. a
  future format revision carries leaf selectors at lower charged
  cost), changing the dilution/selector balance in §3.

Absent one of those, a kill or inconclusive result closes the
exceedance-count dispersion direction at this window/subblock/
threshold family, and no threshold, window, subblock, bar or
guard variant is to be tried on validation or held-out data
under H83's name.
