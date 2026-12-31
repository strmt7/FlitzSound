# Wave250 Track2 — H45 preregistration: next-sample higher-bit magnitude mirror second-model lane

Scratch only (`~/workspace/flitzsound-work/wave250/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H45 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H44
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **a mirror of the incumbent second model on the other
side** — an added ICM count-state context keyed by plane bucket
and the *next* sample's higher-bit magnitude tier,
`next_mag = min(7, bit_length(z[i+1] >> (plane+1)))`
(`next_mag = 0` at `i = N-1`), mixed into `p_mix` at frozen
weight 1 (denominator +1). The incumbent second model keys
exactly this functional of the *previous* sample
(`prev_mag`, `cs_ctx2[24][8]`, FORMAT.md method 3); the next
sample's higher planes are equally decoder-known at that moment
(planes decode MSB-first, so `significant[i+1]` and `bw[i+1]`
already reflect them — the incumbent primary key already reads
the binary `next_sig`), yet no incumbent non-learned context
keys on how far above the current plane the next sample's
magnitude reaches: `next_sig` pools tiers 1–7 into one bit, and
the local-max bucket pools `bw[i+1]` into a max over ±8
neighbours, masking it whenever another neighbour is larger.
Predictor, cascade, segmentation, residual values/order, plane
order, and every incumbent context/model are untouched; no
existing context is split. No transmitted parameters, no learned
weights, no training, no reordering, no new predictor.

## 0. Duplication check (H1–H44 + integrated/closed negatives)

Dedup method (light grep, this track): prior `wave*/track*/*.md`
bounded to waves ≤249 (anti-rot scope ≤wave250: this track's own
wave250 files and any future wave are excluded), `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H45/wave250 lines filtered out as anti-rot), the consolidated
H1–H43 list in `wave249/track2/README.md` §0 plus its H44 title,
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

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤249 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H45/wave250 lines filtered out as anti-rot):
"next-sample higher-bit magnitude", "next higher-bit magnitude",
"mirror second-model", "third model", "ctx3", "next-mag",
"successor higher-bit", "following-sample magnitude",
"right-neighbour magnitude", "right-neighbor magnitude",
"next-sample magnitude bucket", "next magnitude bucket" —
**zero hits in every searched source** (382 source files +
filtered supervision.log). Low-hit neighbours disclosed, not
hidden, with exact bounded counts: "higher(i+1)" 2 hits and
"mag7(higher(i+1))" 1 hits (mlp48 features 11/57 in FORMAT.md —
a learned logit input on mode-3 submode-1 leaves only, §4a);
"next_sig" 23 hits (incumbent binary next significance, the
pooling H45 refines); "prev_mag" 17 hits (the incumbent
previous-side second model H45 mirrors); "local-max" 244 hits
(±8 max bucket masking `bw[i+1]`, §4b); "second model" 21 hits
(the previous-side model itself).

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H45 is not it |
|---|---|
| Incumbent second model (`prev_mag`) | Previous sample only. H45 is the un-keyed mirror side; it adds a model, splits nothing, and `prev_mag`/`cs_ctx2` are unchanged |
| Incumbent primary `next_sig` | Binary: `next_sig = 1` pools `next_mag` tiers 1–7. That pooling is exactly H45's refinement (checker: `next_sig = 1` iff `next_mag ≥ 1`) |
| Local-max table (`lm`, ±8) | Max over 16 neighbours: `bw[i+1]` is visible only when it is (tied for) the window maximum; otherwise masked. H45 keys the specific adjacent tier regardless of other neighbours, as an adaptive count state, not a learned correction |
| mlp48 features 11/57 (`mag7(higher(i+1))`, log form) | Modal redundancy (§4a): on mode-3 submode-1 leaves this exact quantity is already a learned input. Mode-1/2 leaves and the enhanced mixture on every leaf have no such input; H45 is a fixed-weight count model, no learned weights/training; mode-split diagnostic §2.7(ii) prices it |
| H37–H42 plane-start snapshot contexts | Distance / interval-tree / regime-age / top-share / mass-asymmetry / own-tier functionals. H45 is none of those functionals: it is the single adjacent sample's magnitude tier, the direct mirror of an incumbent model, not an aggregate/snapshot statistic. (It is computable from the plane-start snapshot — disclosed; distinctness is the functional, not the timing) |
| H44 same-plane previous-bit | Current-plane decoded bit of sample `i−1`, primary-key split. H45 reads higher planes of sample `i+1`, adds a mixture component, splits no key |
| H41 left/right mass asymmetry | Aggregate mass comparison over a window. H45 has no left side, no aggregate, no comparison |
| D4 parity future context / D1 non-causal FIR (rejected) | No future sample value, current-plane bit, or prediction: only higher planes of `i+1`, already decoded and already read by `next_sig`/`lm`/mlp48 in incumbent order. Exact admission vs final incumbent (D1 lesson) |
| H18–H23 transmitted menus/elision, H16 priors, H5 inheritance, H21 rate menu | Nothing transmitted beyond 1 selector bit; fresh per-leaf state, incumbent priors/rates |
| H25/H35/H27 reordering/tokenising; B6 companding, stereo rotation (closed negatives) | Order, values, channels untouched |
| B10 CTW / standalone MLP/GRU/transformer (negatives); pooled/component (closed, charged negative to N=141) | No learned model, training, context tree, or cross-leaf/track sharing; one count-state array within one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3): zigzag residuals
plane by plane MSB-first, samples in order within each plane;
primary `ctx[24][2][2][2]` (plane bucket, own/prev/next
significance), second model `ctx2[24][8]`/`cs_ctx2` on
`prev_mag = min(7, bit_length(z[i-1] >> (plane+1)))`, enhanced
`p_mix = (2·count_prob(cs_ctx) + count_prob(cs_ctx2) + isse)/4`
(mode 2: `+2·cross`, `/6`), ISSE logit stage, correction +
local-max learned tables, Mode-3/mlp48 union (features 11/57 read
`higher(i+1)`), exact-size portfolio admission. H45 is one more
exact-admission candidate in that discipline.

## 1. Observation

Residual magnitude is locally correlated on both sides of a
sample — the incumbent already bets on this with `prev_mag`,
`prev_sig`/`next_sig`, and local-max. The bet is asymmetric for
no structural reason: the previous side gets an 8-tier adaptive
model, the next side gets one binary bit in the primary key plus
a masked contribution to a window max. Conditional on plane
bucket and own/prev/next significance, a sample whose successor's
magnitude reaches several planes above the current one sits in a
louder neighbourhood than one whose successor barely became
significant, so its current bit should be 1 more often.
Registered expectation: within (plane-bucket, self-sig, prev-sig)
strata restricted to `next_sig = 1`, bit-1 rate increases with
`next_mag` tier — at minimum rate(`next_mag ≥ 2`) >
rate(`next_mag = 1`) beyond binomial noise (§2.7(i)); absent or
reversed ordering falsifies the mechanism story even if bytes
pass, and relabelling tiers after seeing data is prohibited.
Counter-forces, honestly: mlp48 already reads this quantity
(§4a); local-max + `next_sig` + adaptation may already price it
(§4b); the frozen weight-1 mixture component dilutes the
incumbent mixture on every bit, including bits where `next_mag`
carries nothing (§4c — the modal tax); tiers ≥2 require
`next_sig = 1` with headroom, concentrating the winnable
population at lower planes where bits are denser (§4d).

## 2. H45 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method enhanced
   bitplane (mode 1, mode 2, or mode 3 cross/mlp48 union on top),
   excluding bundled C4/C5 escape leaves, `N ≥ 8192` residuals,
   either channel. Others pay nothing, not offered. Offered-leaf
   count, residual count, offered byte share `s` reported.
2. **Next-magnitude tier (frozen):** for sample `i` in plane
   `plane`, `next_mag = min(7, bit_length(z[i+1] >> (plane+1)))`
   for `i + 1 < N`, else 0 — equivalently
   `clamp(bw[i+1] - plane - 1, 0, 7)` from decoder partial bit
   widths (checker-verified equivalence; only higher planes of
   `i+1` are read, current/lower bits cannot affect it). No
   other neighbour, offset, or tier cap is part of H45.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, exactly one change: a fresh ICM
   count-state array `cs_ctx3[24][8]` (pairs `(c0,c1)`, both 0,
   per leaf) keyed `[bucket][next_mag]`, and `p_mix` numerator
   gains `+ count_prob(cs_ctx3[bucket][next_mag])` with
   denominator +1 (mode 1 / mode 3 without cross: `/4 → /5`;
   mode 2 / mode 3 with cross: `/6 → /7`), for **every coded
   bit**. `cs_ctx3` updates after each bit exactly as incumbent
   ICM states (increment, cap 256 then halve both). ISSE logit
   stage, correction/local-max tables, cross context, Mode-3/
   mlp48 union and feature definitions unchanged, applied to the
   new `p_mix` as incumbent. The falsifier must pin the exact
   `p_mix` construction against the shipped coder before any
   encode and report inability to separate it as a spec defect,
   not silently substitute another coder. No weight search, no
   tier remapping, no significance-only variant.
4. **History / boundaries (frozen):** state fresh per leaf,
   nothing crosses leaf/frame boundaries (not H5); frame
   independence, seeking, leaf-granularity streaming intact
   (plane-major decode already buffers the leaf; `bw[i+1]` is
   already maintained for local-max). Predictor/cascade
   evolution incumbent.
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
   check: bit-1 rate by `next_mag` tier within (bucket, self-sig,
   prev-sig) strata, `next_sig = 1`, registered ordering §1;
   (ii) win/saving split by incumbent mode 1 vs 2 vs 3 (prices
   mlp48 redundancy); (iii) 16/24-bit slices; (iv) per-file win
   concentration; (v) win-rate by `N` bucket; (vi) share of
   offered bits with `next_mag ≥ 2` (winnable ceiling); (vii)
   saving split by self-sig; (viii) saving where `bw[i+1]` is /
   is not the local-max argmax (prices §4b masking argument).

**Decoder determinism / cost:** integer-only; tier is an exact
function of already-decoded higher planes (checker-verified on
synthetic leaves: shift/bw equivalence, `next_sig` equivalence,
boundary `i = N-1`, invariance to current/lower bits of `i+1`,
all tiers 0–7 reachable). Per coded bit: one clamp/subtract from
maintained `bw[i+1]`, one count-state read/update — O(1),
**0 MAC/sample**, added state 24×8 count pairs, no window, no
added latency beyond incumbent leaf buffer, seek unchanged, no
overflow surface (tier bounded 0–7 by construction; counts use
incumbent cap/halve). Crafted-stream surface is the selector bit
plus incumbent refusals; work bounded by incumbent leaf bounds.
**Encode cost:** one exact trial per offered leaf; archival-only,
wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker verifies the §2.2 tier identities above on synthetic
zigzag arrays. It illustrates the functional only; it says
nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf **0 parameter bits**; variant total = incumbent
header/predictor/cascade bits (identical, cancel) + §2.3 payload,
padding inside the exact total-bit comparison. Variant wins iff
`variant_total_leaf_bits < incumbent_total_leaf_bits`; against a
no-H45 file it can lose at most 1 bit per offered leaf. The real
tax is inside the payload: frozen weight-1 dilution of the
incumbent mixture (§4c) and fresh-count cold start of 192 states
per leaf, against a winnable population — bits with
`next_mag ≥ 2` — measured by §2.7(vi), not asserted here.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits: if `next_mag ≥ 2` bits on offered leaves were 30M, that is
0.0121 bits saved per such bit beyond incumbent pricing, after
dilution; if 15M, 0.0241. If offered share is `s` and winnable
share of offered bytes is `f`, advance needs 0.05%/(`s`·`f`) on
winnable bytes: `s = 0.8, f = 0.6` ⇒ 0.104%; `s = 0.8, f = 0.4`
⇒ 0.156%; `s = 0.5, f = 0.4` ⇒ 0.250%.

## 4. Risks and interactions

(a) **mlp48 already reads this quantity (modal redundancy):**
features 11/57 are `mag7(higher(i+1))` and its log form, so on
mode-3 submode-1 leaves the tier is already a learned input and
H45 may add only dilution there; §2.7(ii) makes this visible, and
if the offered share is mostly mlp48 leaves H45 is dead on
arrival and must be reported as such. (b) **Local-max /
`next_sig` already price it:** when `bw[i+1]` is the ±8 maximum,
`lm` encodes its tier; §2.7(viii) splits exactly this. Residual
separation beyond lm + next_sig + adaptation may be near zero.
(c) **Frozen-weight dilution (modal tax):** unlike a context
split, H45 taxes *every* offered bit — incumbent components drop
from weight 4/4 to 4/5 (6/7 with cross) even where `next_mag`
is uninformative or its counts are cold. Weight 1 mirrors
`prev_mag`'s weight, but the next side may deserve less; searching
the weight on held-out is prohibited. (d) **Winnable-population
concentration:** tiers ≥2 need a loud successor, rarer at high
planes; at low planes bits are dense/near-uniform. (e) **Frozen
scope:** one neighbour, cap 7, weight 1, all bits — retuning is a
new preregistration. (f) **Frozen incumbent:** no joint refit of
predictor/cascade/segmentation. (g) **Queue interaction:**
H13–H44 and form-2 change residuals/pricing/offered set; measure
against incumbent at queue position, no stacking. (h)
**Crafted-stream safety:** selector fails closed in old decoders;
work bounded by incumbent leaf bounds. (i) Exact admission caps
loss at 1 bit/offered leaf, so the kill threshold, not zero, is
the meaningful bar; diagnostics must expose selection-only or
single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged (minimal side-info argues against lowering;
mlp48 redundancy + frozen-weight dilution argue against it too).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (neighbour, cap, weight, all-bits scope frozen); a deeper
  variant (e.g. weight 1/2, joint prev/next tier key) needs a new
  preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.015%…+0.040% of denominator (−13,562…+36,165 B);
**P(advance ≥0.05%) ≈ 3.0%** — a prior, not a measurement. For:
the asymmetry is exact (8-tier adaptive model one side, 1 bit the
other), the tier is decoder-known at 0 parameter bits, no
existing context is split so there is no count-dilution of
incumbent models, and exact admission caps loss at 1 bit/offered
leaf. Against: mlp48 features 11/57 (§4a), local-max masking
being only partial (§4b), frozen weight-1 tax on every bit
(§4c), winnable-population concentration (§4d). 3.0% rather than
higher because three incumbent mechanisms already touch this
quantity; rather than lower because none of them keys the
specific adjacent tier adaptively outside mlp48 leaves, and the
mirror of a shipped model is a stronger prior than a novel
functional.

**Revisit conditions:** if killed as registered, H45 is closed;
revisit only with (i) a measured diagnostic (§2.7(i)/(viii) style,
real incumbent residuals) showing tier rate separation at
gate-relevant scale beyond lm/mlp48 pricing, split by mode, or
(ii) a materially different functional under a new
preregistration — never by retuning weight/cap/scope or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H45 falsifier at its queue position behind H13–H44; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 tier + §2.3 mixture
   exactly as specified, offered leaves §2.1, admission vs final
   incumbent payload, all bits charged. Unit checks before any
   encode: (i) tier recomputed from decoded higher planes equals
   encoder tier on deterministic/adversarial leaves (boundary,
   cap 7, current/lower-bit invariance); denominators /5 and /7
   pinned; no other key changed; (ii) round-trip SHA-256 on
   synthetic leaves; (iii) selector=0 byte-identical to incumbent;
   (iv) old decoder refuses selector=1 (verify, not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report saving vs 18,082 / 45,206 gates, offered
   counts/share `s`, win-rate, mode split, tier-rate diagnostic
   §2.7(i) with registered ordering, local-max-argmax split
   §2.7(viii), per-file table + top-file concentration, 16/24-bit
   slices, win-rate by `N`, `next_mag ≥ 2` bit share §2.7(vi),
   encode/decode wall time. No changes after any partial number;
   interrupted run resumes via checkpoint, never altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ closed as registered,
   negative recorded with numbers; advance ⇒ landing proposal to
   Greg with format-change/old-decoder-refusal evidence and §2
   decode-cost statement, still no release/tag without permission.
5. Cross-check: independent re-decode of every winning file via a
   second path (Python FORMAT.md decoder extended in scratch)
   before any number is reported as verified.

**No gain claimed. NOT run.**
