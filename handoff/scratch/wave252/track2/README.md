# Wave252 Track2 — H47 preregistration: primary-context visit-gap (recency) context lane

Scratch only (`~/workspace/flitzsound-work/wave252/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H47 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H46
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **a context keyed by how long ago the primary context
state itself was last visited** — an added ICM count-state
component keyed by plane bucket and the visit gap
`g = t - visit_t[bucket][cidx]`, where `t` is the coded-bit index
within the leaf in incumbent plane-major order, `cidx` is the
incumbent primary-context index (self/prev/next significance),
and `visit_t[bucket][cidx]` is the `t` at which that exact
primary count state `cs_ctx[bucket][cidx]` was last updated
(never-visited is its own tier), bucketed into 8 log-scale gap
tiers `q` plus the never tier, mixed into `p_mix` at frozen
weight 1 (denominator +1). Every incumbent context keys on data
(significance, magnitudes, bit histories) or on probabilities;
none keys on the *temporal spacing of visits to the state doing
the pricing*. A context revisited after 1–2 bits is in a burst —
the same significance pattern recurring immediately, a sustained
local regime whose bit rate is more extreme than the state's
all-time average; a context revisited after hundreds of bits
carries counts priced for a regime that has had time to drift,
so its probability should regress toward the bucket marginal.
Predictor, cascade, segmentation, residual values/order, plane
order, and every incumbent context/model are untouched; no
existing context is split. No transmitted parameters, no learned
weights, no training, no reordering, no new predictor.

## 0. Duplication check (H1–H46 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤251 (anti-rot scope ≤wave252: this track's own
wave252 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H47/wave252 lines filtered out as anti-rot), the consolidated
H1–H45 list in `wave251/track2/README.md` §0 plus its H46 title,
topic files `~/memory/topics/flitzsound*.md`, and repo
`docs/*.md`. Lane names extracted:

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
- H33 fractional-difference hyperbolic-tap predictor lane.
- H34 causal morphological opening/closing envelope-centre pull lane.
- H35 Burrows–Wheeler suffix-sort residual permutation entropy lane.
- H36 decoder-derivable log-domain GARCH conditional-variance context lane.
- H37 plane-start significance distance-transform context lane.
- H38 dyadic interval set-partitioning significance-tree entropy lane.
- H39 MAP changepoint segment-age significance-density context lane.
- H40 block top-share magnitude-dominance context lane.
- H41 plane-start left/right mass-asymmetry context lane.
- H42 plane-start own-magnitude-tier refinement-bit context lane.
- H43 leaf-position quartile significance-bit context lane.
- H44 same-plane previous-bit context lane.
- H45 next-sample higher-bit magnitude mirror second-model lane.
- H46 previous-bit signed model-surprise context lane.

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤251 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H47/wave252 lines filtered out as anti-rot):
"context recency", "recency context", "last visited",
"last-visit", "visit gap", "context staleness", "stale context",
"count maturity", "context age", "count total", "halving phase",
"since last visit", "gap tier", "visit-gap", "context-gap",
"last update", "bits since", "visit_t", "cs_gap" —
**zero hits in every searched source** (394 source files +
filtered supervision.log). Low-hit neighbours disclosed, not
hidden, with exact bounded counts: "staleness" 7 hits (snapshot/
doc staleness prose, not a context); "recency" 2 hits (ICM/ISSE
anti-dilution prose in EXTREME.md and an anti-recency index-code
probe note — neither keys a state by its visit spacing);
"last[" 9 hits (incumbent `last[24][8]` last-*bit* state, §4a);
"burst" 13 hits (prose); "cold-start" 59 hits and
"cold start" 18 hits (H16 priors / generic — H47's never tier is
one tier of a spacing functional, transmits no priors);
"visit" 349 hits and "gap" 567 hits (generic prose, incl. the
form-2 GAP item). A near-miss rejected during dedup, disclosed:
component-probability disagreement is already in the Mode-3
64-feature set and E7 predictor-disagreement is a named queued
item (`docs/E_TRACK_REVIEW.md`), so no disagreement lane was
registered here.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H47 is not it |
|---|---|
| H46 previous-bit model-surprise | Keys the previous bit's signed prediction error. H47 reads no bit value and no probability: only when this primary state was last touched. A burst of expected bits (H46 tiers 3–4, uninformative there) is exactly H47's q ≤ 1 population |
| Incumbent `last[24][8]` / `hist[24][8]` | Last bit / last-3-bits *values* per context class. H47 is the *time* since the class was visited, independent of what those bits were; two visits with identical histories at gap 2 vs gap 200 are identical to incumbent, opposite tiers here |
| H39 changepoint segment-age / H43 leaf-position quartile | Age/position of the segment/leaf (data-regime or absolute position). H47 is per-state spacing: at one leaf position, different `(bucket,cidx)` states have gaps from 1 to never |
| H37 distance-transform / H41 mass-asymmetry / H40 dominance | Spatial functionals of the significance snapshot. H47 has no snapshot and no spatial extent; it is a property of the coder's own state-visitation process |
| H16 cold-start priors / H5 state inheritance | Transmitted/frozen priors or cross-segment carry. H47 transmits nothing, state fresh per leaf; never-visited is merely tier 8, priced by counts learned within the leaf |
| H21 adaptation-rate menu / H18 mixer-weight menu | Transmitted per-leaf rate/weight choices. H47 changes no rate and no incumbent weight; one added frozen-weight component |
| H44 same-plane previous-bit | Previous bit's value, primary-key split. H47 splits no key and reads no neighbour bit; gap 1 can occur with either previous-bit value |
| E7 predictor-disagreement / Mode-3 component features | Stage/component probability spread, already a Mode-3 feature. H47 uses no stage output and no probability at all |
| D4 parity future context / D1 non-causal FIR (rejected) | No future anything: `visit_t` records only already-coded bits. Exact admission vs final incumbent (D1 lesson) |
| H25/H35/H27 reordering/tokenising; B6 companding, stereo rotation (closed negatives) | Order, values, channels untouched |
| B10 CTW / standalone MLP/GRU/transformer (negatives); pooled/component (closed, charged negative to N=141); h64 (failed guarded gate, not integrated) | No learned model, training, context tree, or cross-leaf/track sharing; one count-state array and one timestamp array within one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3): zigzag residuals
plane by plane MSB-first, samples in order within each plane;
primary `ctx[24][2][2][2]` (plane bucket, own/prev/next
significance), ICM count states `cs_ctx[24][8]`/`cs_ctx2[24][8]`
fresh per leaf, second model on `prev_mag`, enhanced
`p_mix = (2·count_prob(cs_ctx) + count_prob(cs_ctx2) + isse)/4`
(mode 2: `+2·cross`, `/6`), ISSE logit stage keyed by
`hist`/`last`, correction + local-max learned tables, Mode-3/
mlp48 union, exact-size portfolio admission. H47 is one more
exact-admission candidate in that discipline; its only new
inputs, `t` and `visit_t`, are counters the decoder maintains
while decoding in incumbent order.

## 1. Observation

Adaptive count states implicitly assume exchangeability: a
context's counts summarise all its past visits equally (up to
cap-and-halve), whether those visits were clustered in the last
few bits or spread across the leaf. Audio significance patterns
are not exchangeable in time — onsets, sustained tones, and
silences produce bursts of the same `(bucket,cidx)` state, and
between bursts the regime that priced the counts drifts. So the
same count state should be *more* trustworthy (its rate more
extreme than its average) when revisited immediately, and *less*
trustworthy (rate regressed toward the bucket marginal) after a
long gap. Registered expectation: within `(bucket,cidx)` strata,
the absolute calibration gap |bit-1 rate − mean incumbent final
p| is larger for stale/never tiers (`q ≥ 6` or `q = 8`) than for
burst tiers (`q ≤ 1`), and the burst-tier rate lies farther from
the bucket marginal rate, in the direction of the stratum rate,
than the stale-tier rate (§2.7(i)); absent or reversed ordering
falsifies the mechanism story even if bytes pass, and relabelling
tiers after seeing data is prohibited. Counter-forces, honestly:
gap is strongly confounded with context rarity itself — rare
`cidx` classes have large gaps by construction and their counts
are already cold, so `q` may add nothing beyond what cold counts
already price (§4a, modal redundancy); `hist`/`last` already
capture burstiness in bit-value form (§4b); cap-and-halve already
down-weights old visits, partially implementing staleness decay
(§4c); the frozen weight-1 component dilutes the incumbent
mixture on every bit, including mid-gap bits where `q` carries
nothing (§4d — the modal tax); plane-major order means gaps mix
within-plane spacing with plane transitions, a confound the
diagnostics must expose (§4e).

## 2. H47 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method enhanced
   bitplane (mode 1, mode 2, or mode 3 cross/mlp48 union on top),
   excluding bundled C4/C5 escape leaves, `N ≥ 8192` residuals,
   either channel. Others pay nothing, not offered. Offered-leaf
   count, residual count, offered byte share `s` reported.
2. **Visit-gap tier (frozen):** per leaf, coded-bit counter `t`
   starts at 0 and increments by 1 per coded bit in incumbent
   order (plane by plane MSB-first, samples in order within each
   plane, every coded bit including significance and refinement
   bits). Timestamp array `visit_t[24][8]`, all entries
   "never" at leaf start. For a bit whose incumbent primary
   context is `(bucket, cidx)`: if `visit_t[bucket][cidx]` is
   never, `q = 8`; else gap `g = t - visit_t[bucket][cidx]`
   (`g ≥ 1` always) and tier `q`: `g ≤ 2 → 0`; `3 ≤ g ≤ 4 → 1`;
   `5 ≤ g ≤ 8 → 2`; `9 ≤ g ≤ 16 → 3`; `17 ≤ g ≤ 32 → 4`;
   `33 ≤ g ≤ 64 → 5`; `65 ≤ g ≤ 256 → 6`; `g > 256 → 7`.
   After the bit is coded, `visit_t[bucket][cidx] = t` and `t`
   increments, regardless of the bit value. No other state
   (second-model, cross, ISSE) is timestamped; no other gap
   definition (sample-index gap, within-plane-only gap,
   plane-reset) is part of H47.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, exactly one change: a fresh ICM
   count-state array `cs_gap[24][9]` (pairs `(c0,c1)`, both 0,
   per leaf) keyed `[bucket][q]`, and `p_mix` numerator gains
   `+ count_prob(cs_gap[bucket][q])` with denominator +1
   (mode 1 / mode 3 without cross: `/4 → /5`; mode 2 / mode 3
   with cross: `/6 → /7`), for **every coded bit**.
   `cs_gap` updates after each bit exactly as incumbent ICM
   states (increment, cap 256 then halve both). ISSE logit
   stage, correction/local-max tables, cross context, Mode-3/
   mlp48 union and feature definitions unchanged, applied to the
   new `p_mix` as incumbent. No weight search, no tier remapping,
   no cidx-keyed variant (`cs_gap[24][8][9]` is a different,
   unregistered lane).
4. **History / boundaries (frozen):** `t`, `visit_t`, and
   `cs_gap` fresh per leaf, nothing crosses leaf/frame
   boundaries (not H5); frame independence, seeking,
   leaf-granularity streaming intact (plane-major decode already
   buffers the leaf; added state is 192 timestamps + 216 count
   pairs). Predictor/cascade evolution incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when incumbent wins, after the incumbent entropy header fields
   determining offeredness and before payload length. Selector 0
   = incumbent unchanged; 1 = incumbent fields unchanged, then
   §2.3 payload. **0 parameter bits** — all constants frozen. If
   ever landed: new must-understand selector value, old decoders
   must refuse (verify, not assume); checkpoint manifest binds
   the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf (§2.2–2.3 on incumbent residuals). No second
   candidate, no incumbent refit, no parameter change after any
   partial number.
7. **Diagnostics (frozen, reported, not gated):** (i) mechanism
   check: bit-1 rate and mean incumbent final p by `q` within
   `(bucket,cidx)` strata, registered ordering §1; (ii) win/
   saving split by incumbent mode 1 vs 2 vs 3; (iii) 16/24-bit
   slices; (iv) per-file win concentration; (v) win-rate by `N`
   bucket; (vi) share of offered bits in burst/stale tiers
   `q ≤ 1` or `q ≥ 6` or `q = 8` (winnable ceiling); (vii)
   saving split by self-sig; (viii) saving split by whether the
   previous visit to this state was in the same plane or an
   earlier plane (prices the §4e plane-transition confound);
   (ix) gap-tier distribution by `cidx` (prices §4a rarity
   confounding).

**Decoder determinism / cost:** integer-only; `q` is an exact
function of the decoder's own visitation history (checker-
verified on synthetic visit streams: tier thresholds, `g ≥ 1`,
never tier only on first visit per state, `t` strictly
increasing, all tiers 0–8 reachable, identical recomputation).
Per coded bit: one subtract, threshold compares, one timestamp
write, one count-state read/update — O(1), **0 MAC/sample**,
added state 24×8 timestamps plus 24×9 count pairs, no window, no
added latency beyond incumbent leaf buffer, seek unchanged, no
overflow surface (`t` bounded by incumbent leaf bit bound;
counts use incumbent cap/halve). Crafted-stream surface is the
selector bit plus incumbent refusals; work bounded by incumbent
leaf bounds — `q` is decoder-computed, never read from the
stream, so a crafted stream cannot inject a tier. **Encode
cost:** one exact trial per offered leaf; archival-only, wall
time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker verifies the §2.2 tier identities above on synthetic
visit streams. It illustrates the functional only; it says
nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf **0 parameter bits**; variant total = incumbent
header/predictor/cascade bits (identical, cancel) + §2.3 payload,
padding inside the exact total-bit comparison. Variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`; against a
no-H47 file it can lose at most 1 bit per offered leaf. The real
tax is inside the payload: frozen weight-1 dilution of the
incumbent mixture (§4d) and fresh-count cold start of 216 states
per leaf, against a winnable population — burst/stale bits,
`q ≤ 1` or `q ≥ 6` or `q = 8` — measured by §2.7(vi), not
asserted here.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits: if burst/stale bits on offered leaves were 30M, that is
0.0121 bits saved per such bit beyond incumbent pricing, after
dilution; if 15M, 0.0241. If offered share is `s` and winnable
share of offered bytes is `f`, advance needs 0.05%/(`s`·`f`) on
winnable bytes: `s = 0.8, f = 0.5` ⇒ 0.125%; `s = 0.8, f = 0.3`
⇒ 0.208%; `s = 0.5, f = 0.3` ⇒ 0.333%.

## 4. Risks and interactions

(a) **Rarity confounding (modal redundancy):** large gap is
nearly a synonym for a rare `(bucket,cidx)` class, whose counts
are already cold and whose probability already sits near the
prior; `q` may merely re-label coldness the incumbent already
prices. §2.7(ix) exposes this. (b) **`hist`/`last` burstiness:**
recent bit values per class already signal sustained regimes;
the spacing signal beyond bit values may be near zero. (c)
**Cap-and-halve already decays:** ICM halving at cap 256
down-weights old visits, a crude staleness mechanism H47 would
duplicate. (d) **Frozen-weight dilution (modal tax):** unlike a
context split, H47 taxes *every* offered bit — incumbent
components drop from weight 4/4 to 4/5 (6/7 with cross) even
where `q` is uninformative or its counts are cold. Weight 1
mirrors `prev_mag`'s weight, but a spacing signal may deserve
less; searching the weight on held-out is prohibited. (e)
**Plane-transition confound:** plane-major order means a gap can
span a plane boundary, where `bucket` changes and the "same
state" comparison is across significance regimes; §2.7(viii)
splits this, but the frozen functional cannot separate it. (f)
**Frozen scope:** primary state only, log tiers as registered,
weight 1, all bits — retuning is a new preregistration. (g)
**Frozen incumbent:** no joint refit of
predictor/cascade/segmentation. (h) **Queue interaction:**
H13–H46 and form-2 change residuals/pricing/offered set; measure
against incumbent at queue position, no stacking. In particular
if H46 lands first, burst bits after surprising bits are partly
priced there. (i) **Crafted-stream safety:** selector fails
closed in old decoders; tier is decoder-computed, not
stream-supplied; work bounded by incumbent leaf bounds. (j)
Exact admission caps loss at 1 bit/offered leaf, so the kill
threshold, not zero, is the meaningful bar; diagnostics must
expose selection-only or single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged (minimal side-info argues against lowering;
rarity confounding, `hist`/`last` redundancy, and frozen-weight
dilution argue against it too).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (timestamped state, gap definition, tiers, weight, all-bits
  scope frozen); a deeper variant (e.g. cidx-keyed `cs_gap`,
  second-model timestamps, weight 1/2) needs a new
  preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.020%…+0.030% of denominator (−18,082…+27,124 B);
**P(advance ≥0.05%) ≈ 2.0%** — a prior, not a measurement. For:
visit spacing is a genuinely unpriced functional (no incumbent
or queued lane keys on when a state was last touched), it is
decoder-known at 0 parameter bits with no stream-supplied
surface, no existing context is split so there is no
count-dilution of incumbent models, burst/stale populations are
large by construction (every bit has a gap), and exact admission
caps loss at 1 bit/offered leaf. Against: rarity confounding
(§4a), `hist`/`last` burstiness (§4b), cap-and-halve decay
already present (§4c), frozen weight-1 tax on every bit (§4d),
plane-transition confound (§4e). 2.0% rather than higher because
gap is so strongly correlated with quantities already priced
(cold counts, recent bit history); rather than lower because
exchangeability violation in clustered significance patterns is
a real, recurring phenomenon and spacing is its cheapest summary.

**Revisit conditions:** if killed as registered, H47 is closed;
revisit only with (i) a measured diagnostic (§2.7(i)/(ix) style,
real incumbent residuals) showing tier calibration separation at
gate-relevant scale beyond cold-count/`hist`/`last` pricing, or
(ii) a materially different functional under a new
preregistration — never by retuning state/tiers/weight/scope or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H47 falsifier at its queue position behind H13–H46; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 tier + §2.3 mixture
   exactly as specified, offered leaves §2.1, admission vs final
   incumbent payload, all bits charged. Unit checks before any
   encode: (i) tier recomputed from decoder-side `t`/`visit_t`
   equals encoder tier on deterministic/adversarial leaves
   (first visit per state, gap boundaries 2/3, 4/5, 8/9, 16/17,
   32/33, 64/65, 256/257, plane transitions); denominators /5
   and /7 pinned; no other key changed; (ii) round-trip SHA-256
   on synthetic leaves; (iii) selector=0 byte-identical to
   incumbent; (iv) old decoder refuses selector=1 (verify, not
   assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report saving vs 18,082 / 45,206 gates, offered
   counts/share `s`, win-rate, mode split, tier calibration
   diagnostic §2.7(i) with registered ordering, same/earlier-
   plane split §2.7(viii), gap-by-`cidx` §2.7(ix), per-file
   table + top-file concentration, 16/24-bit slices, win-rate
   by `N`, burst/stale bit share §2.7(vi), encode/decode wall
   time. No changes after any partial number; interrupted run
   resumes via checkpoint, never altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ closed as registered,
   negative recorded with numbers; advance ⇒ landing proposal to
   Greg with format-change/old-decoder-refusal evidence and §2
   decode-cost statement, still no release/tag without permission.
5. Cross-check: independent re-decode of every winning file via a
   second path (Python FORMAT.md decoder extended in scratch)
   before any number is reported as verified.

**No gain claimed. NOT run.**
