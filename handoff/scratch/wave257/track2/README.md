# Wave257 Track2 — H52 preregistration: same-plane current-bit streak-length (semi-Markov duration) context lane

Scratch only (`~/workspace/flitzsound-work/wave257/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H52 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H51 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **the duration of the current run of identical bits in
the plane being coded — semi-Markov duration dependence of the
coded bit stream itself — as an entropy context, and nothing
else.** The incumbent codes zigzag residuals plane by plane
MSB-first, samples in order within each plane, so when sample
`i` is coded in plane `j` the decoder knows the whole prefix of
plane `j`: in particular the previous bit `b = bit(z[i−1], j)`
and the streak length `L`, the number of consecutive bits equal
to `b` ending at `i−1`. H52 adds one fresh ICM count-state array
keyed by plane bucket and a 13-class encoding of
(plane-start sentinel | `b`, bucket(`L`)) as one extra `p_mix`
component (§2). Predictor, cascade, segmentation, residuals,
values, order, plane order, and every incumbent context/model
definition are untouched; no value is relabelled, no symbol is
tokenised or reordered, no probability is transformed, nothing
is learned or trained, and no parameter is transmitted — the
only transmitted data are the 1 selector bit, charged (§3).

## 0. Duplication check (H1–H51 + integrated/closed negatives)

Scan method (light grep, this track, checker-verified with bounds
that cannot rot: track READMEs in waves ≤256, own directory
excluded): highest H number used is **H51** (wave256 track2,
per-leaf temperature recalibration), so this lane is **H52**,
unused elsewhere (checker-asserted: zero `\bH52\b` hits in the
bounded corpus). Lane names H1–H51 (wave256 track2 §0
consolidated list plus H51 title):

- H1 side-info predictive coding; H2 mixture-of-experts gating;
  H3 backward-adaptive LPC; H4 sparse long-lag taps; H5
  entropy-state inheritance; H6 range truncation + predicted-
  value context; H7 monotone warp predictor; H8 inter-channel
  fractional delay; H9 exact-pattern modes (killed); H10
  entropy-objective IRLS LPC; H11 arithmetic tail truncation
  (killed); H12 lag-windowed autocorrelation LPC (killed); H13
  nonlinear sign/envelope taps; H14 time-reversed leaf; H15
  fused sign pass; H16 population priors; H17 nibble-symbol
  lane; H18 mixer-weight menu; H19 intercept menu; H20 cascade
  stage-order menu; H21 adaptation-rate menu; H22 context-
  granularity menu; H23 max-plane elision; H24 cross-band
  harmonic correction; H25 two-phase scan; H26 decorrelation
  trajectory k(t); H27 zero-run tokens; H28 frequency-warped
  LPC; H29 median-clamped LPC; H30 pole-zero ARMA; H31 Hilbert
  quadrature; H32 modulated-delay; H33 fractional-difference;
  H34 morphological envelope pull; H35 BWT permutation; H36
  GARCH variance context; H37 distance-transform context; H38
  set-partitioning tree; H39 changepoint segment-age context;
  H40 top-share dominance; H41 mass-asymmetry; H42 own-
  magnitude-tier refinement; H43 leaf-position quartile; H44
  same-plane previous-bit; H45 next-sample magnitude mirror;
  H46 model-surprise; H47 visit-gap recency; H48 own parent-bit
  refinement; H49 own-excess-over-neighbourhood-max refinement;
  H50 Gray-coded zigzag residual bitplane; H51 per-leaf
  temperature (logit-scaling) recalibration.

Keyword grep over the bounded corpus above (checker-verified):
"streak", "semi-Markov", "duration dependence", "streak-length",
"streak bucket", "run-length context", "persistence context" —
**zero hits**. Disclosed low-hit neighbours, not hidden:
"run-length"/"run length" occur only as H35's explicit
no-run-length-stage statement and diagnostic, H38's "no
run-length field" distinction from H27, and H39's run-length
*posterior* novelty grep (regime-age, §0 table) — none is a
context keyed by the current bit-run's duration.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H52 is not it |
|---|---|
| H44 same-plane previous-bit (closest) | Keys the primary context on `b` alone: a first-order Markov split in which `L=1` and `L=20` after the same `b` are pooled. H52's whole claim is the duration refinement H44 pools away — six streak buckets per `b`, in a separate ICM component, primary key untouched. The §2.7(ii) collapsed prev-bit-only control exists precisely to attribute any gain to duration beyond H44's bit; if the control matches H52, the mechanism is falsified (§5) |
| mlp48 `prev_bits[16]` / incumbent `hist`/`last` (integrated) | Modal redundancy, disclosed: on mode-3 submode-1 leaves the last 16 coded bits are learned logit features, from which a streak ≤16 is in principle recoverable (except across plane starts, where H52 resets and `prev_bits` does not). Mode-1/2 leaves and the primary/`p_mix` stage on every leaf have no such input; H52 is a fixed 13-class count state, no learned weights, no training. §2.7(iii) mode split prices the redundancy |
| H47 visit-gap recency; H39 changepoint segment-age | Age/recency of a *context key's last visit* / posterior regime age of the residual process. H52 reads neither: it is the run length of the *bit values themselves* in the current plane pass, reset at every plane start, with no posterior, hazard model, or key-visit state |
| H27 zero-run tokens; H38 set-partitioning tree; H35 BWT | Tokenise zero *residuals* / prune all-zero dyadic intervals / permute symbols — alphabet, symbol count, or order changes. H52 codes every incumbent bit individually in incumbent order; a long zero streak is still coded bit by bit, only its price is duration-aware. No run token, no run-length field is transmitted |
| H37/H40/H41/H42/H45/H46/H48/H49 context lanes; H36 GARCH; H43 position quartile | Plane-start higher-bit snapshot functionals, next-sample mirror, model surprise, parent bit, neighbourhood max, conditional variance, index fraction. H52 reads no snapshot and no magnitude: only the equality pattern of already-decoded current-plane bits |
| H50 Gray bitplane; H51 temperature; H7 warp; B6 companding (closed) | Relabel residual values / transform the final probability / warp the predictor. H52 relabels nothing, transforms no probability pointwise, predicts nothing; residuals and bits are bit-identical, one context component is added |
| H18–H23 transmitted menus; H16 population priors; H5 state inheritance; H21 adaptation-rate menu | Transmitted parameter choices / frozen cold-start counts / cross-segment carry / learning-rate choice. H52 transmits no parameter, seeds no prior, carries nothing across plane/leaf/frame, and adapts at the incumbent ICM rate |
| Pooled/component (closed, charged negative to N=141); D1 non-causal FIR (rejected); h64 (failed gate); standalone MLP/GRU, B10 CTW (negatives); C9 integer MDCT / transform lanes | No cross-leaf/track sharing, no future sample (streak is a function of the decoded prefix only), no learned model or training, no context tree, no transform. One 13-class count array inside one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3, as recorded
wave249–256): zigzag residuals plane by plane MSB-first,
primary `ctx[24][2][2][2]`, ICM count states, second model on
`prev_mag`, enhanced `p_mix` (mode 2 adds cross), ISSE logit
stage, correction + local-max learned tables, Mode-3/mlp48
union, exact-size portfolio admission. H52 sits beside the
existing ICM components of `p_mix` as one more exact-admission
candidate in that discipline.

## 1. Observation / why it could help beyond the existing stack

Every incumbent context is either a plane-start snapshot
functional (significance, magnitudes, local max), a per-context
adaptive count (which pools all positions sharing a key), or a
learned feature (mlp48, mode 3 only). None of the non-learned
components can express "this plane has just produced 13 zeros in
a row, so the next bit is likelier zero than after a single
zero" — duration dependence. Bit-plane significance patterns
are clustered (quiet stretches, tonal partials, silence), so run
continuation probability plausibly rises with streak length
beyond what order-1 (`b` alone, H44) or snapshot magnitudes
price; a memoryless/geometric run model is the null. Advance
needs 361,648 net bits (§3); illustratively over 6×10^8 offered
coded bits that is ≈0.0006 bit/bit of recovered duration KL.
Registered expectation: within (plane-bucket, `b`) strata,
P(current bit = `b`) increases with streak bucket (§2.7(i));
if the ordering is absent or reversed, the mechanism story is
wrong even if bytes pass, and relabelling buckets after seeing
data is prohibited.

Counter-forces, honestly: (a) mlp48 `prev_bits` already encodes
streaks ≤16 on mode-3 leaves (modal redundancy); (b) snapshot
contexts (`prev_sig`, local-max, prev-magnitude) plus in-plane
adaptation may already price the clustering a streak proxies —
the streak may be a redundant summary of causes already keyed;
(c) where streaks are longest (high planes, zero runs) the
incumbent price is already near-deterministic, leaving little
KL to recover, while at low planes bits are dense and runs are
near-geometric; (d) 24×13 = 312 fresh count states dilute:
rare classes (long 1-streaks at high planes) may never learn
within a leaf and merely add a noisy `p_mix` component, which
exact admission must then reject leaf by leaf.

## 2. H52 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method
   enhanced bitplane (mode 1, mode 2, or mode 3), excluding
   bundled C4/C5 escape leaves, `N ≥ 8192` residuals, either
   channel (same offered set as H50/H51, for comparability).
   Others pay nothing, not offered. Offered-leaf count, residual
   count, offered byte share `s` reported.
2. **Streak class (frozen):** for sample `i` coded in plane
   `j`: if `i = 0`, class 0 (plane-start sentinel). Else
   `b = bit(z[i−1], j)`, `L` = length of the maximal run of
   bits equal to `b` ending at `i−1` within plane `j`
   (`L ≥ 1`), bucket(`L`) ∈ {0:`L=1`, 1:`L=2`, 2:`L=3`,
   3:`4≤L≤6`, 4:`7≤L≤12`, 5:`L≥13`}, and
   class = `1 + 6b + bucket(L)` ∈ 1..12. The streak register
   resets at every plane start (the last bit of plane `j+1`
   never leaks into plane `j` — a deliberate difference from
   mlp48 `prev_bits`). No other functional (no two-back pattern,
   no diagonal, no cross-plane streak, no magnitude) is H52.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, exactly one change: a fresh ICM
   count-state array `cs_streak[24][13]` (pairs `(c0,c1)`, both
   0, per leaf) keyed `[bucket][class]` with
   `bucket = min(plane, 23)`, and for **every coded bit**
   (significance and refinement alike) `p_mix` numerator gains
   `+ count_prob(cs_streak[bucket][class])` with denominator
   +1 (mode 1 / mode 3 without cross: `/4 → /5`; mode 2 /
   mode 3 with cross: `/6 → /7`, as H48). `cs_streak` updates
   after each coded bit exactly as incumbent ICM states
   (increment, cap 256 then halve both). ISSE logit stage,
   correction/local-max tables, cross context, Mode-3/mlp48
   union and feature definitions unchanged, applied to the new
   `p_mix` as incumbent. The falsifier must pin the exact
   `count_prob`/`p_mix` construction against the shipped coder
   before any encode and report any inability to separate it as
   a spec defect, not silently substitute another coder. No
   weight search, no bucket remapping, no significance-only or
   refinement-only variant (those are different, unregistered
   lanes).
4. **History / boundaries (frozen):** streak register and
   `cs_streak` fresh per leaf, register reset per plane;
   nothing crosses leaf/frame boundaries (not H5); frame
   independence, seeking, leaf-granularity streaming intact.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when incumbent wins, after the incumbent entropy header
   fields determining offeredness and before payload length.
   Selector 0 = incumbent unchanged. Selector 1 = incumbent
   header fields unchanged, then §2.3 payload. **0 parameter
   bits** — all constants frozen. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest binds the trial
   flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf (§2.2–2.3 on incumbent residuals). No second
   candidate, no incumbent refit, no parameter change after any
   partial number.
7. **Diagnostics (frozen, reported, not gated):** (i) mechanism
   check: P(bit = `b`) and mean incumbent final `p` by streak
   bucket within (plane-bucket, `b`) strata, registered
   monotone-increasing expectation (§1); (ii) collapsed
   prev-bit-only control: identical construction with
   `cs[24][2]` keyed by `b` only (sentinel folded into `b=0`),
   exact total reported as diagnostic only, never a candidate —
   H52 must beat it for the duration story to stand; (iii)
   win/saving split by incumbent mode 1 vs 2 vs 3 (prices the
   mlp48 redundancy); (iv) 16/24-bit slices; (v) per-file win
   concentration; (vi) win-rate by `N` bucket; (vii) class
   occupancy and share of offered bits with `L ≥ 7` (winnable
   ceiling); (viii) significance vs refinement saving split;
   (ix) saving split by channel/stream.

**Decoder determinism / cost:** integer-only; class sequence is
an exact function of bits already decoded in the current plane
pass (checker-verified on synthetic leaves). Per coded bit:
compare decoded bit with register, increment or reset one
counter (saturating at 13 suffices for bucketing), one array
lookup — O(1), **0 MAC/sample**, added state 312 count pairs
plus two registers, no added latency beyond the incumbent leaf
buffer, seek unchanged. Crafted-stream surface is the selector
bit plus incumbent refusals; class work is bounded by the
already-bounded residual count, streak counter saturates, no
new allocation. **Encode cost:** one exact trial per offered
leaf; archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker verifies on synthetic bit planes that `i=0` gives
class 0 at every plane, classes recomputed from the decoded
prefix alone reproduce every class, bucket boundaries are
exactly as §2.2, all 13 classes are reachable, the streak
increments on equal bits and resets to `L=1` on a flip, and
the §2.7(ii) collapsed control is a strict coarsening of the
13-class key. It illustrates the functional only; it says
nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf **0 parameter bits**; variant total =
incumbent header/predictor/cascade bits (identical, cancel) +
§2.3 payload, padding inside the exact total-bit comparison.
Variant wins iff `variant_total_leaf_bits <
incumbent_total_leaf_bits`; against a no-H52 file it can lose
at most 1 bit per offered leaf. The real tax is inside the
payload: the added `p_mix` component dilutes every price on
the leaf, and if duration carries no signal beyond incumbent
pricing, exact admission rejects it — the lane then earns
exactly the selector tax and nothing else.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits. If offered share is `s`, advance needs 0.05%/`s` on
offered bytes: `s = 0.8` ⇒ 0.0625%; `s = 0.5` ⇒ 0.100%;
`s = 0.3` ⇒ 0.167%.

## 4. Risks and interactions

(a) **mlp48 redundancy (modal risk):** `prev_bits[16]` may
already harvest duration signal on mode-3 leaves; §2.7(iii)
must expose it. (b) **Proxy redundancy:** snapshot contexts
and adaptation may already price clustering (§1b). (c)
**Near-deterministic long streaks:** little KL remains where
`L` is large (§1c); §2.7(vii) bounds the winnable share.
(d) **Dilution:** 312 fresh states, rare classes add noise to
`p_mix` on every bit of a winning leaf. (e) **Frozen scope:**
13-class key, all-bits scope, unit `p_mix` weight only —
per-plane-class merges, weighted components, significance-only
scope, or cross-plane streaks are new preregistrations.
(f) **Frozen incumbent:** no joint refit of
predictor/cascade/segmentation, no retraining tables under
H52. (g) **Queue interaction:** H13–H51 (notably H44, whose
bit H52 refines, and H51) change residuals/pricing/offered
set; measure against incumbent at queue position, no stacking;
if H44 has landed by then, §2.7(ii) control is re-read against
that incumbent and the duration attribution restated, not
assumed. (h) **Crafted-stream safety:** selector fails closed
in old decoders; saturating streak counter; bounded state.
Exact admission caps loss at 1 bit/offered leaf, so the kill
threshold, not zero, is the meaningful bar; diagnostics must
expose control-explained or single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged.

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (buckets, offered set, weight frozen); a deeper variant
  (e.g. weighted component, merged classes) needs a new
  preregistration.

**Exact falsifier:** the §6 single run's charged saving against
the gates above; additionally the mechanism story is falsified
if §2.7(i) shows no monotone duration ordering within strata,
or §2.7(ii) shows the collapsed prev-bit-only control matching
or beating H52 (gain attributable to H44's bit, not duration),
or §2.7(iii) shows wins only where mlp48 already reads the
streak — even if bytes pass, that outcome is reported as
mechanism-falsified and does not advance without a new
preregistration explaining it.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.005%…+0.030% of denominator (−4,521…+27,124 B; lower bound
set by selector-tax cap, §3); **P(advance ≥0.05%) ≈ 2%** — a
prior, not a measurement. For: duration dependence is a degree
of freedom no non-learned incumbent component expresses (§1),
side-info is 1 bit/leaf, and exact admission caps loss at
1 bit/offered leaf. Against: mlp48 `prev_bits` redundancy,
snapshot-context proxy pricing, near-deterministic long
streaks, and 312-state dilution. 2% rather than higher because
(a)+(b) shrink the expressible component; rather than lower
because the functional is genuinely absent from the
non-learned stack today and the candidate is free to lose.

**Revisit conditions:** if killed as registered, H52 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style,
real incumbent probabilities) showing duration KL at
gate-relevant scale net of snapshot contexts and mlp48, or
(ii) a materially different duration functional under a new
preregistration — never by retuning buckets/offered-set/weight
or re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H52 falsifier at its queue position behind H13–H51; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 class + §2.3 ICM
   component exactly as specified, offered leaves §2.1, one
   candidate per leaf, exact admission vs final incumbent,
   selector tax charged win or lose; §2.7 diagnostics including
   the collapsed control computed in the same run.
3. Report: charged saving vs §5 gates, offered share `s`,
   §2.7(i)–(ix) in full, wall time, exact-head/worktree
   identity; mechanism verdict stated separately from byte
   verdict. No landing, release, or tag without Greg's explicit
   permission, whatever the result.

No gain claimed. NOT run.
