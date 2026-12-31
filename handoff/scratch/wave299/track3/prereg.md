# Wave299 Track3 — H93 preregistration: decoder-derivable backward-adaptive Rice parameter (per-sample EMA scale tracking), exact-admitted per leaf

Scratch only (`~/workspace/flitzsound-work/wave299/track3/`). Repo not
modified; no repo edits/commits/pushes/builds/encodes/training this
track, and the experiment below is **NOT run**. Standing: frozen
held-out 33/33 e8 total **90,411,667 B** (90411667B), −5.36% vs
FLAC-8, −0.99% vs Monkey's, +1.15% vs OptimFROG-max, NOT SOTA.
**No gain claimed; nothing measured on real audio; preregistration
only.** Checker: `check.py` (stdlib); its synthetic vectors are
arithmetic/codeword checks only, labelled synthetic, and are **not
evidence** of any compression effect. Real data only at any future
stage; no synthetic audio (§5).

Family: **for a leaf already coded with Rice (method 0) or partitioned
Rice (method 2), additionally trial coding the identical zigzag
residual sequence with a single Rice parameter `k_n` derived
backward-adaptively from the already-decoded residuals of the same
leaf** (integer EMA scale tracker, §2), transmitting only a 5-bit
initial parameter instead of any per-partition parameters, and admit
per leaf by exact coded size with a charged 1-bit selector.
Prediction, residuals, segmentation, decorrelation and cascade are
bit-identical either way; only how the Rice parameter is obtained
changes. This is an entropy-parameter-derivation lane for Rice leaves,
not a prediction, context, scan-order or distribution-model lane.

## 0. Numbering and duplication / distinctness check

Prior H-lane titles were grepped over
`~/workspace/flitzsound-work/wave*/track*/*.md` (headings matching
`H<number>`): H1–H92 are registered, latest H92 mirrored
(reverse-sample-order) bitplane entropy scan (wave298/track3), before
it H91 geometric difference-ratio pull (wave297/track3) and H90
exact-repeat plateau pull (wave295/track4). No H93 lane exists; the
next number is therefore **H93**, and H93 was not taken. Keyword grep
over the same corpus: "adaptive Rice" and "adaptive Golomb" have
**zero hits** (checker-asserted in `check.py`, excluding wave299
itself); no prior H title registers a backward-adaptive Rice/Golomb
parameter. `check.py` re-runs this non-duplication grep.

Nearest prior lanes / incumbent mechanisms, and why H93 is not them:

| Neighbour | Why H93 is not it |
|---|---|
| Incumbent Rice (0) / partitioned Rice (2) — **nearest neighbour** | Incumbent transmits the Rice parameter(s): one `k`, or one `k` per partition, piecewise-constant over the leaf/partition. H93 transmits no partition parameters; `k_n` moves every sample as a deterministic function of decoded residuals. The incumbent is the baseline H93 is exact-admitted against, not the mechanism |
| H62 low-plane raw-bit bypass | Hybrid bitplane coding: context arithmetic above plane 1, raw bits below, inside method 3. H93 touches no bitplane leaf and bypasses no plane; it re-derives the parameter of an existing Rice leaf |
| H27 zero-run token lane; H17 nibble-symbol lane | Token/symbol recodings of the residual sequence. H93 keeps one Rice codeword per residual, same order, same alphabet; only `k` derivation changes |
| H21 per-leaf transmitted bitplane adaptation-rate menu; H18 mixer-weight menu; H22 context-granularity menu | Transmitted per-leaf menu choices inside method 3. H93 transmits no rate/weight/granularity choice; the EMA rate is a frozen format constant and the scope is Rice leaves |
| H3 backward-adaptive refinement of transmitted LPC; H53 per-context prediction-bias cancellation | Backward adaptation of *prediction* (coefficients / predictor output). H93 adapts no prediction and changes no residual; adaptation is confined to the entropy parameter |
| H36 GARCH conditional-variance context; H72 running-median magnitude context; H16 cold-start priors; H5 entropy-state inheritance | Context/prior/state mechanisms inside bitplane arithmetic coding. H93 adds no context, prior or cross-leaf state; its tracker state is born and dies inside one Rice leaf and prices nothing except through `k_n` |
| H51 per-leaf temperature recalibration; C3 residual distribution-shape prior; G1 distribution-parameter MLP | Probability/distribution-shape modelling for arithmetic-coded leaves. H93 fits no distribution and trains nothing; Rice codeword form is unchanged |
| H92 mirrored bitplane scan; H25 two-phase scan; D4 parity scan | Scan-order permutations of bitplane coding. H93 permutes nothing; Rice coding is already sample-sequential and stays so |
| Pool/component decomposition (closed negative at scale) | Cross-song pattern reuse. H93 reuses nothing across leaves or tracks |

Queued-lane duplication check (explicit): F1/F7 (LPC refit), D5
(pitch), E2 (sparse geometry), G1 (distribution MLP), G3
(variable-length frame DP), H13 (nonlinear taps) all change
prediction, segmentation or learned parameters — H93 changes none
and trains nothing. Form-2 is untouched; this lane is queued behind
it and claims no priority.

## 1. Hypothesis — why it could help

Partitioned Rice prices a leaf with a piecewise-constant parameter:
within a partition, `k` cannot follow the residual scale as it rises
into an onset or decays through a tail, and finer partitions cost
transmitted parameter bits. A backward-adaptive `k_n` is the classic
third point of that trade-off, currently not offered: parameter
tracking at per-sample granularity with (almost) zero transmitted
parameters, because the decoder derives `k_n` from residuals it has
already decoded. Three gain sources are hypothesised, and §5 controls
separate them:

1. **Finer scale tracking.** Residual scale within a partition is not
   constant in real material (attacks, decays, vibrato/tremolo
   envelopes, note transitions inside a leaf). Rice codelength is
   sensitive to parameter mismatch: for a geometric-like residual
   distribution, coding with `k` one step from optimal costs on the
   order of a tenth of a bit per symbol (arithmetic anchor, not a
   prevalence claim). Per-sample tracking can in principle recover
   part of the within-partition mismatch that piecewise-constant `k`
   cannot, at any partition count.
2. **Parameter-bit saving.** The alternative transmits 5 bits
   (initial `k0`) plus the 1-bit selector, instead of the incumbent
   per-partition parameter field. On leaves where the incumbent chose
   many partitions, that saving is exact and immediate; on
   single-`k` leaves it is a small exact cost the tracking must repay.
3. **Exact-admission portfolio tail.** Even where tracking is neutral
   on average, per-leaf `min(incumbent, adaptive)` by exact size
   captures the favourable tail on the actual file, minus the charged
   selector — the incumbent portfolio philosophy applied to parameter
   derivation. This is a real per-file saving, not a fitted parameter.

Scale plausibility (arithmetic anchors, not prevalence claims):
advance needs 45206B net = 0.05% of the held-out total. If
Rice-method leaves carry a fraction `f` of held-out bytes, H93 must
save 0.05%/`f` on that mass: `f` = 0.5 → 0.10%, `f` = 0.2 → 0.25%,
`f` = 0.1 → 0.50%, `f` = 0.05 → 1.00% (checker-asserted). Whether
Rice leaves carry enough mass at e8, and whether tracking gains reach
the required rate on that mass, is exactly what Stage A measures; no
prevalence or magnitude claim is made here. The coverage fraction `f`
on validation is a required Stage A diagnostic precisely because a
small `f` bounds H93 below advance regardless of tracking quality.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Scope (frozen): a leaf is *offered* H93 iff (a) its incumbent entropy
method is 0 (Rice) or 2 (partitioned Rice), and (b) it has
`count >= 256` coded residuals. Both conditions are decoder-derivable
from the leaf header. Non-offered leaves carry no selector and decode
exactly as incumbent. The incumbent predictor, segmentation,
decorrelation, cascade and entropy-method choice are *not* re-run
under H93 as registered (all held fixed; only Rice parameter
derivation is trialled), so the measurement isolates H93. In
particular H93 as registered cannot make Rice win on a leaf where
method 3 or method 1 won; that interaction would need its own
preregistration.

Syntax (frozen): each offered leaf carries a 1-bit selector
immediately after the leaf entropy-method field and before any Rice
partition parameters or payload. Selector 0 = incumbent Rice /
partitioned Rice, payload bit-identical to incumbent. Selector 1 =
backward-adaptive Rice:

- Let `u[0..count-1]` be the leaf's zigzag residuals
  (`r >= 0 ? 2r : -2r-1`) in sample order, identical to incumbent.
- A 5-bit unsigned initial parameter `k0 ∈ [0,31]` follows the
  selector. The encoder chooses `k0` to minimise the exact adaptive
  leaf size; ties take the smallest `k0` (deterministic encoder rule;
  any `k0` is decodable, so this rule affects size only, never
  correctness).
- Tracker state is a single integer `A` (EMA of `u`, scaled by 32),
  initialised `A = 32 * 2^k0`. Before coding `u[n]`, with
  `m = floor(A / 32)`, the Rice parameter is
  `k_n = 0` if `m <= 1`, else `k_n = bit_length(m) - 1`, clamped to
  at most 31. (At `n = 0` this returns `k_0 = k0` for every `k0`.)
- Codeword for `u` at parameter `k`: let `q = u >> k`. If `q < 16`,
  emit `q` one-bits, then a zero-bit, then the low `k` bits of `u`
  most-significant-bit first. If `q >= 16` (escape), emit sixteen
  one-bits, then a one-bit, then `u` as a 32-bit unsigned integer,
  most-significant-bit first. No other codeword form exists; the
  escape bounds every codeword at 49 bits regardless of `k_n` lag.
- After coding `u[n]`, update
  `A := A + floor_div(32*u[n] - A, 32)`, where `floor_div` is
  mathematical floor division (defined for negative numerators;
  implementations must not rely on truncating division or arithmetic
  shift of negative values). EMA rate is therefore 1/32 per sample,
  frozen.
- No partition parameters, no per-sample side information, and no
  other fields are transmitted in the adaptive form. Incumbent
  flush/alignment accounting applies identically to both forms.

Decoder derivability (proof sketch): selector, `count` and method are
in the leaf header before the payload; `k0` precedes the payload;
`k_n` is a function of `A`, which is a function of `k0` and
`u[0..n-1]` only, all known to the decoder when coding `u[n]`, by
induction on `n`. The codeword prefix is unambiguous (a run of
sixteen ones followed by a one is the escape; any shorter run ends in
zero), and the escape carries `u` verbatim, so every `u` is recovered
exactly and reconstruction proceeds exactly as incumbent.
Selector-off decoding is incumbent decoding bit for bit. Integer-only
arithmetic, O(1) decoder state beyond the incumbent leaf handling,
**0 MACs/sample** (non-AI lane).

Frozen placement, before any measurement: EMA rate 1/32, scale factor
32, `k_n` formula and clamp 31, escape threshold `q >= 16` with
32-bit raw escape, 5-bit `k0`, scope methods {0,2} with
`count >= 256` (below this, cold-start and selector costs dominate
any tracking gain), selector position as above, incumbent method
choice held fixed. Changing the rate, formula, escape, scope floor,
or re-trialling method choice under adaptation after seeing data is a
new lane (H94+), not a re-roll.

Frozen properties (checker-asserted on synthetic vectors): `k_0 = k0`
for all `k0 ∈ [0,31]`; `k_n` is monotone non-decreasing in `A`;
`A` converges toward `32*u` on a constant synthetic sequence and
decays to 0 on an all-zero sequence; every synthetic codeword
round-trips (including escape values) under the frozen prefix rule;
codeword length is `q+1+k` for `q < 16` and 49 for escape;
selector-off is identity by construction.

## 3. Exact-size admission and full bit-cost accounting

The encoder computes exact total coded bytes (payload + selector +
`k0` field where present + incumbent flush/alignment) with H93 off
and on for each offered leaf, admitting the adaptive form **iff
on-size < off-size strictly**; ties reject. No estimated or
entropy-proxy size may substitute at admission or at the §5 gates.

| Cost item | Charged how |
|---|---|
| Selector / side-information | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including on leaves that reject adaptation |
| Transmitted parameters | 5-bit `k0` on admitted leaves only (inside on-size). Incumbent per-partition parameter bits are absent from on-size, so their saving is counted exactly, not estimated. **No other transmitted parameters**; EMA rate, formula, escape and scope floor are frozen format constants |
| Context dilution / adaptation lag | No contexts exist in Rice leaves to dilute. Tracker lag (onsets coded with stale small `k`, escapes, tails coded with stale large `k`) is inside exact on-size |
| Flush / alignment | Incumbent syntax, identical accounting both sides |
| Encoder compute | One extra sequential Rice pass per offered leaf per trialled `k0` (naively 32 passes; a smarter exact search is an implementation choice, the chosen `k0` rule in §2 is not). Not a bit cost; stated for honesty |
| Decoder compute/state | Sequential per-sample decode exactly as incumbent Rice, plus one integer EMA update and `bit_length` per sample; O(1) extra state, 0 MACs/sample. Hardware timing still needed before any ship decision (out of scope for compression gate) |
| Format/version cost | Selector bit + `k0` field are the only syntax additions; any version bump to carry them is a one-time container decision for Greg, not a per-file bit cost, not hidden in §5 numbers |

Overlap discipline: measured **alone, on top of full incumbent
including NLMS cascade and Mode-3/h48**, against the incumbent total;
never summed with H62, H27, H17, H21, H36, H72, H92, C3, G1 or
F1/F7/D5/E2/G3/H13 (overlapping entropy/queued-lane mass). Stacking
would need its own preregistration and measurement.

## 4. Risks, failure modes and confounds (before any run)

- **Rice-mass coverage (principal risk):** at e8 the method-3/h48
  bundle may carry most bytes, leaving Rice-method leaves too small a
  fraction `f` for any plausible tracking rate to reach advance
  (§1 anchors: `f` = 0.05 needs 1.00% on Rice mass). This is the
  single most likely reason for a kill, and §5 requires the coverage
  diagnostic before any held-out shot. Widening scope to method-3
  leaves is explicitly not registered (that would be a different
  lane).
- **Partitioned Rice already tracks well:** if incumbent partition
  granularity is fine and parameter bits are cheap, within-partition
  mismatch may be far below the §1 anchor and adaptation may add
  nothing beyond the portfolio tail. Expected failure mode, not a
  protocol defect.
- **EMA lag and rate mismatch:** rate 1/32 has a ~32-sample time
  constant; faster scale changes (hard onsets) are coded with stale
  `k` and may hit escapes, slower drifts are tracked with lag error.
  The frozen rate may simply be the wrong timescale for the leaf
  lengths and material; §5 placebo-rate diagnostics expose this
  without allowing a re-roll.
- **`k_n` formula bias:** `k_n = floor(log2(m))` sits above the
  geometric-optimal parameter (which is nearer `log2(m·ln2)`), so the
  adaptive form may run systematically ~half a step hot. Frozen as
  registered; a biased-but-admitted result must be reported as such,
  and correcting the formula is a new lane.
- **Cold start:** the first ~32 samples code at near-`k0` regardless
  of local scale; on short offered leaves (just above the 256 floor)
  this tax is proportionally largest. Leaf-size split is a required
  diagnostic.
- **Attribution confound:** admitted savings may be pure
  parameter-bit saving plus portfolio tail with no tracking component.
  That would still be a real exact-size saving, but it would falsify
  the tracking hypothesis; the §5 fixed-`k` control exists to detect
  exactly this, and the result must be reported accordingly.
- **Escape interaction:** if escapes are frequent (heavy-tailed
  leaves where Rice was marginal), the 49-bit escape may dominate
  on-size and admission will simply reject; escape frequency is a
  required diagnostic, not a tuning opportunity.
- **Crudeness:** one EMA rate, one `k` formula, no per-leaf rate or
  formula menu, no re-trial of method choice, no adaptation of the
  escape threshold.
- **Falsifiers:** selector-off output not byte-identical to incumbent,
  or any round-trip failure, invalidates the implementation (not a
  lane result); Stage A below bar kills H93 without touching
  held-out; a saving existing only with selector/`k0` uncharged is not
  a saving; admitted fraction on validation outside 0.1%–99% of
  offered leaves falsifies the scope placement as registered (report
  it, do not re-roll).

## 5. Protocol and gates (frozen; not run here)

Data rule: licence-verified real audio only (corpus-449 splits: train
244 / validation 87 / heldout 118, and frozen held-out 33); **no
synthetic audio** at any stage, no downloads beyond the
already-verified corpus; synthetic vectors appear only in `check.py`
arithmetic/codeword illustrations, never as measurement input.
Held-out untouched unless Stage A passes — no held-out peeking beyond
the single registered Stage B shot. Real data only.

1. **Stage A (screen, validation only):** implement H93 behind a flag
   in scratch (post-form-2, only when authorised); verify bit-exact
   round-trip and selector-off byte-identity to incumbent. Replay on
   validation-87 excerpts only, exact bytes, selector and `k0`
   charged; report §4 diagnostics (offered leaf count and Rice-mass
   coverage fraction `f` of validation bytes, admitted fraction,
   incumbent−adaptive size-difference distribution, method 0 vs 2 and
   leaf-size splits, 16/24-bit slices, escape frequency, chosen-`k0`
   distribution, largest per-leaf losses under forced adaptation).
   Proceed only if exact net saving rate on validation-87 is ≥ 0.02%
   of the validation-87 incumbent total; otherwise stop — H93 dead
   without touching held-out data.
2. **Controls / ablations (Stage A, validation only, diagnostic,
   never selectable):** (a) selector-charged no-adaptation control
   (isolates selector cost; must equal incumbent + selector bytes);
   (b) forced adaptation (adapt every offered leaf, no admission) —
   measures the tracking mean: forced ≈ incumbent with admitted gains
   implies portfolio-tail attribution, forced ≪ incumbent implies
   real tracking mass; (c) fixed-`k` control: single transmitted `k`
   per leaf (5 bits, exact-chosen, no partitions, no adaptation),
   exact-admitted the same way — fixed-`k` saving comparable to H93's
   falsifies tracking attribution (parameter saving only);
   (d) placebo EMA rates 1/8 and 1/128 (diagnostic only) — separates
   timescale sensitivity from the frozen 1/32 claim; (e) coverage
   bound: report the maximum advance-compatible saving rate implied
   by measured `f` (§1 anchors). Ablations are reported, never
   promoted; any variant winning would be a new preregistration
   (H94+), and no ablation result may alter H93's frozen rate,
   formula, escape or scope.
3. **Stage B (one held-out shot):** only if Stage A passes, run the
   frozen configuration once on frozen held-out 33 (20 s excerpts, e8
   settings otherwise), exact bytes, selector and `k0` charged,
   per-track table published either way.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   landing) only if saving **≥ 45206B**. Arithmetic: 0.02% of
   90411667 = 90411667 × 0.0002 = 18082.3334, floored to **18082**;
   0.05% of 90411667 = 90411667 × 0.0005 = 45205.8335, ceiled to
   **45206**. Between gates: inconclusive, lane parked, no
   rate/formula/scope re-roll, no second held-out shot.
5. No parameter may be tuned on validation or held-out data; report
   honest measured numbers including negatives; claim no gain from
   Stage A alone.

## 6. Modal outcome estimate (reasoning, not a measurement)

Most likely: **kill** — perhaps ~89% kill (≤18082B), ~8%
inconclusive band, ~3% advance (≥45206B), so **P(advance) ≈ 3%**,
median saving guess ~0.004% of held-out (≈3,600B). Judgement priors
for planning only, not measurements, claiming no gain. Reasoning:
advance needs 45206B net from Rice-method leaves alone; the §1
anchors show that is a modest 0.10–0.25% on Rice mass if that mass is
20–50% of held-out, and parameter saving plus exact-admission tail
are real, bounded-below-by-selector effects — but if method-3/h48
carries the great majority of e8 bytes, coverage alone caps H93
below advance, partitioned Rice already captures much of the
scale-tracking value piecewise-constantly, and the frozen EMA rate
plus hot `k_n` formula may waste part of what tracking remains.
Advance is rated at the low end of H-lane priors (~1–4%) because the
mechanism is sound and exact-admitted, but its reachable mass is
scope-limited by construction.

## 7. Revisit conditions

H93 as registered is not to be re-rolled. A successor (H94+) would be
justified only if: an authorised Stage A shows admitted saving below
bar *and* diagnostics show a specific binding limitation (e.g.
healthy tracking rate on Rice mass but coverage `f` too small,
suggesting a method-choice interaction lane; or fixed-`k` ≈ adaptive
with large parameter saving, suggesting a parameter-syntax lane; or
placebo rates ≫ frozen rate, suggesting a rate-menu lane with charged
selector); or the incumbent changes materially (Rice share grows,
partition syntax changes, leaf sizes shrink so the 256 floor binds);
or leaf selectors become cheaper in syntax. Absent one of those, a
kill or inconclusive result closes the backward-adaptive Rice
parameter direction at this rate/formula/scope family. Queue
position: behind form-2 and the already-queued F1/F7/D5/E2/G1/G3/H13
work; this preregistration claims no priority over them.
