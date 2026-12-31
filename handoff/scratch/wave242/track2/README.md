# Wave242 Track2 — H37 preregistration: plane-start significance distance-transform context lane

Scratch only (`~/workspace/flitzsound-work/wave242/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H37 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H36
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **two-sided distance-to-nearest-already-significant-sample
as an entropy context** — in the incumbent plane-major bitplane
order, at the start of plane `j` the decoder already knows, for
every sample in the leaf, whether a higher plane bit was 1 (the
plane-start significance snapshot). H37 computes, per plane, the
exact integer distance transform of that snapshot: for each
not-yet-significant sample `i`, `d(i)` = distance in samples to
the nearest snapshot-significant sample on either side (capped,
§2), and augments the incumbent primary bitplane context key
with a frozen log-bucket class of `d(i)`. Predictor, cascade,
segmentation, residual values, residual order, plane order, and
every other context/model are untouched. No transmitted
parameters, no learned weights, no training, no reordering, no
new predictor. The signal is plane-major-native: it uses only
higher-plane information the decoder legitimately holds before
the plane starts — no future sample values, no full previous
residual, no reconstructed-signal feature.

It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a bitplane scan reordering (H25),
not a decorrelation trajectory (H26), not a zero-run token lane
(H27), not a frequency-warped basis (H28), not a median clamp
(H29), not a pole-zero/ARMA section (H30), not a quadrature
cross-channel basis (H31), not a modulated delay (H32), not a
fractional-difference kernel (H33), not a morphological
envelope-centre pull (H34), not a suffix-sort residual
permutation (H35), and not a recursive conditional-variance
state (H36).

## 0. Duplication check (H1–H36 + integrated/closed negatives)

Dedup method (light grep, this track): `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
H37 absent before this track), the consolidated H1–H35 list in
`wave241/track2/README.md` §0 plus its H36 title, topic files
`~/memory/topics/flitzsound*.md`, repo `docs/*.md` (incl. the
B/C/D/E brainstorm headings in `docs/EXTREME.md` and the
plane-major context specification in `docs/FORMAT.md`), and
keyword grep over prior `wave*/track*/*.md` bounded to waves
≤241 so later waves cannot rot the check. Lane names extracted:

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

Keyword grep (verified by `check.py`, bounded to prior
`wave*/track*/*.md` waves ≤241 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H37/wave242-and-later lines filtered out as anti-rot):
"distance transform", "nearest significant",
"nearest-significant", "significance distance",
"significance gap", "distance to significant",
"distance to nearest", "chamfer", "gap length",
"insignificant run" — **zero hits in every searched source**.
Low-hit neighbours disclosed, not hidden: "since_sig" 4 hits,
all in `docs/FORMAT.md` (the mlp48 feature: samples since a
current-plane significant bit was coded, one-sided, coding-order
— §4a redundancy risk, not this lane); "density" 41 hits and
"local-max" 168 hits (incumbent significance-density features
and neighbourhood higher-magnitude bucket — table below);
"significance" in generic/incumbent senses throughout
`docs/FORMAT.md` (the incumbent `significant[]` state H37 reads,
not a proposed distance functional).

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H37 is not it |
|---|---|---|
| Incumbent primary context `ctx[plane][self_sig][prev_sig][next_sig]` | Significance of self / previous sample (incl. current-plane bit) / next sample (higher planes) — radius-1 only | H37 adds the exact two-sided distance to the nearest plane-start-significant sample, radius unbounded (capped class at 18+); samples 2, 5, or 15 away from any significant sample are indistinguishable to the incumbent key beyond prev/next = 0, and distinct under H37 |
| Incumbent local-max table | Learned correction keyed by neighbourhood higher-bit **magnitude** bucket (max over a window) | A magnitude maximum, not a distance: a leaf region can have identical local-max bucket with the nearest significant sample adjacent or far away. H37 is magnitude-blind (snapshot significance only) and enters the adaptive primary key, not a learned correction table |
| Mode-3 / mlp48 union (integrated; h64 failed guarded gate) | Learned logit correction; features include significance density W=8/32, `since_sig`, neighbour significance at ±1/±2, local-max buckets | No learned weights, no training, no logit correction. Density is a count in a fixed window and `since_sig` is one-sided coding-order distance within the current plane; neither is the two-sided plane-start nearest distance. Feature-family overlap is H37's main redundancy risk (§4a), not a duplication; H37 also applies to mode-1/2 leaves where the union is absent |
| H36 GARCH variance context | Recursive per-sample scale state from past squared residuals, sample-causal | No recursion, no residual magnitudes, no timescale: a per-plane spatial functional of the significance snapshot, recomputed from scratch each plane, two-sided within the leaf. Also plane-major-derivable by construction, where a sample-causal state is not known at high planes |
| H27 zero-run tokens / H23 max-plane elision / H17 nibble alphabet | Tokenise zero-residual runs / elide planes / change alphabet | Nothing tokenised or elided; every incumbent bit is still coded in incumbent order. A significance gap at plane `j` is not a zero-residual run (samples in the gap may become significant at lower planes) |
| H25 two-phase scan / H35 BWT permutation / H20 stage-order permutation | Reorder bitplane phases / residual order / cascade stages | Order of residuals, planes, and stages all incumbent; only the primary context key gains a dimension |
| H5 entropy-state inheritance / H16 frozen priors | Carry state across segments / fixed cold-start counts | State is derived afresh per plane from the leaf's own higher planes; nothing crosses leaf/frame boundaries; context initialisation incumbent |
| H21 adaptation-rate menu / H22 context-granularity menu | Transmitted per-leaf choice of adaptation rate / granularity | Nothing transmitted per winning leaf (§3); the distance classes are frozen constants governing a new key dimension, not a menu over incumbent parameters |
| C11 decoder-derivable residual reordering / C4 outlier separation | Reorder residuals by predicted scale / sparse outlier list + remainder | No reordering, no separation; all residuals coded in place. C4's gap-coded outlier positions are a transmitted sparse list, not a context class |
| D1 non-causal FIR (rejected below kill gate) / D4 parity future context | Future samples in prediction / future-neighbour entropy contexts | No future sample **values** anywhere: the snapshot is higher planes of the same leaf, already decoded before the plane starts under the incumbent plane-major order (the same legitimacy as incumbent `next_sig`). Exact admission is against the **final** incumbent (the D1 lesson) |
| B8 sign-from-phase / C13 metrical-position contexts / E4 polyphase predictors | Phase-of-partial sign prediction / bar-phase contexts / phase-split predictors | No phase, period, or musical-time quantity; distance is in samples to a data-derived significance event, not position in any cycle |
| E6 modular-residue context / E7 predictor-disagreement context | Previous-residual residue class / stage-spread uncertainty (both named, queued) | No residue, no stage outputs; H37 reads only the significance snapshot. (E7's exact form was also recorded as not decoder-causal under plane-major decode; H37 is.) |
| B10 CTW (below gate) / standalone MLP/GRU (negatives) | Learned/context-tree probability models | No learned model, no context tree, no training; probability model is the incumbent adaptive bitplane coder with an augmented key |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; snapshot is within one leaf |
| Fractal/companding, stereo rotation, multi-tap pitch, adaptation persistence (recorded negatives) | Warps / rotations / cross-channel state | None present; no cross-channel term (cross stack, where incumbent, is unchanged underneath) |

Incumbent grounding (from `docs/FORMAT.md` plane-major
specification read this track + prior track2 designs): zigzag
residuals coded plane by plane MSB-first, samples in order
within each plane; primary contexts key on plane bucket,
self/prev/next significance; second model on previous sample's
higher-bit magnitude bucket; SSE/ISSE, ICM count states,
correction + local-max learned tables, cross context (mode 2),
Mode-3/mlp48 union; exact-size portfolio admission with header
bits included. H37 is one more exact-admission candidate inside
that portfolio discipline; it changes neither prediction,
segmentation, nor order.

## 1. Observation

Residual significance is spatially clustered: at a given plane,
samples that have already become significant at higher planes
mark bursts (attacks, tonal partials, formant energy), and a
not-yet-significant sample's probability of becoming significant
at this plane should decay with its distance from the nearest
such marker — a sample adjacent to a burst is far more likely to
join it at this plane than a sample in the middle of a long
insignificant gap, even when both have prev_sig = next_sig = 0
and the same local-max magnitude bucket. The incumbent primary
key sees significance only at radius 1; the local-max table sees
neighbourhood magnitude, not geometry; the mlp48 features see
window density and one-sided coding-order distance, only on
mode-3 leaves, only through a learned correction. H37's claim is
only that the exact two-sided nearest-significant distance — a
point-process geometry statistic, magnitude-blind, recomputed
per plane from information the decoder already holds — carries
significance-probability information those statistics do not,
in particular distinguishing gap interiors from gap edges at
radii 2–17 where the incumbent key is blind. The honest
counter-forces are context dilution (§4b), the mlp48/local-max
redundancy (§4a), and the fact that only significance bits of
not-yet-significant samples can gain at all (§2.3): refinement
bits are provably unaffected. No distance-transform context
trial exists in the docs.

## 2. H37 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** leaves whose incumbent entropy
   method is enhanced bitplane (mode 1, 2, or 3) with
   `N ≥ 8192` residuals, either channel. Shorter leaves and
   Rice/arithmetic leaves pay nothing and are not offered
   (context-dilution amortisation / no bitplane key to augment).
   Offered-leaf count, offered residual count, and offered byte
   share `s` are reported as part of the result.
2. **Distance transform (frozen, exact integer spec):** coding
   order, planes, and zigzag mapping are incumbent. At the
   start of each plane `j` (before any bit of plane `j` is
   coded), let `S[i] ∈ {0,1}` be the plane-start significance
   snapshot: `S[i] = 1` iff some plane `> j` bit of `z[i]` was
   1 — exactly the incumbent `significant[]` array at that
   moment, identical at encoder and decoder. For each `i`:
   `d(i) = 0` if `S[i] = 1`; else `d(i) = min |i − m|` over
   `m` with `S[m] = 1`, or `INF` if no such `m` exists in the
   leaf. Distance class `g(i)` (frozen): `d = 0 → g = 0`;
   `d = 1 → 1`; `d = 2 → 2`; `d = 3 → 3`; `d ∈ 4..5 → 4`;
   `d ∈ 6..9 → 5`; `d ∈ 10..17 → 6`; `d ≥ 18` or `INF → 7`.
   Eight classes; `g` is computed once per plane from the
   snapshot and held fixed for the whole plane (current-plane
   bits coded earlier in the plane do **not** update `d` — that
   one-sided coding-order quantity is the mlp48 `since_sig`
   feature, deliberately not this lane). Two-pass exact
   computation (forward/backward sweep, cap 18) is
   checker-verified against brute force (§6).
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: the
   primary context key `(plane_bucket, self_sig, prev_sig,
   next_sig)` is augmented to `(plane_bucket, self_sig,
   prev_sig, next_sig, g(i))`. Second model, SSE/ISSE, ICM
   count-state selection, correction/local-max tables, cross
   context, and Mode-3/mlp48 union, where the incumbent leaf
   used them, are unchanged and sit on top as incumbent; the
   augmentation applies to the primary context only (including
   the ICM count state and `hist`/`last` arrays indexed by the
   primary key, which gain the same `g` dimension so their
   semantics are preserved). Note the built-in bound:
   `self_sig = 1 ⇒ g = 0`, so refinement bits keep exactly the
   incumbent partition — no dilution and no possible gain
   there; only significance bits (`self_sig = 0`) are
   re-partitioned, into at most 7 classes, several of which are
   empty or near-empty given prev/next significance (e.g.
   `next_sig = 1 ⇒ d = 1`). At the maximum plane the snapshot
   is all-zero, `g = 7` for every sample, and the partition is
   again incumbent-equivalent. The falsifier must pin the exact
   primary-key construction against the shipped coder before
   any encode and report any inability to separate it as a spec
   defect, not silently substitute another coder. No other
   change: no adaptation-rate change, no prior change, no plane
   elision.
4. **History / boundaries (frozen):** snapshot and distance are
   per leaf, per plane; nothing crosses leaf or frame
   boundaries (not H5); frame independence, seeking, and
   streaming decode at leaf granularity are intact (plane-major
   decode already buffers the leaf). Predictor history, warm-up
   counts, and cascade state evolution are incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when the incumbent wins. Selector 0 = incumbent leaf
   unchanged. Selector 1 = incumbent predictor fields, cascade
   flags, and entropy header in unchanged form, then the §2.3
   entropy payload. **No transmitted parameters at all** — no
   class table, no cap, no radius; every constant in §2.2–2.3
   is frozen in the format. If ever landed: new must-understand
   selector value, old decoders must refuse (verify, not
   assume); checkpoint manifest must bind the trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.3 applied to the incumbent residuals.
   No class-boundary variants, no cap variants, no
   snapshot-update variants, no incumbent refit, no second
   candidate. Admission by the rule above. No parameter may
   change after seeing any partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: empirical `P(bit = 1 | g, self_sig = 0)` by
   plane bucket on offered leaves (if it does not decrease with
   `g`, the mechanism story is wrong even if the number
   passes); (ii) win-rate and saving split by incumbent mode
   (1/2 vs 3 — the §4a redundancy population); (iii) 16-bit/
   24-bit slices; (iv) per-file win concentration (top-file
   share of total saving); (v) win-rate by `N` bucket
   (context-dilution check: wins should concentrate at large
   `N`); (vi) `g`-class occupancy and the share of coded bits
   with `self_sig = 0` (the winnable-bit ceiling, §3).

**Decoder determinism:** integer-only, no floating point;
`S`, `d`, `g` are exact functions of already-decoded higher
planes (checker-verified on synthetic snapshots, §6, including
empty snapshot, full snapshot, single marker at each edge, and
alternating markers). **Decode cost, stated plainly:** **0
MAC/sample**; per plane, two linear sweeps over the leaf
(≈2 compare/increment ops per sample per plane, so ≈2×planes
simple ops per residual total, planes ≤ max_plane+1) plus one
key combine per coded bit; one reused `uint8` distance array of
length `N` (cap 18 fits a byte; `g` derivable from it), no added
latency beyond the incumbent leaf buffer, seek granularity
unchanged. Crafted-stream surface is the selector bit plus
incumbent refusals; distance is capped by construction and the
array is sized by the already-bounded residual count, so no new
allocation or work bound is needed beyond incumbent leaf
bounds. **Encode cost:** one exact trial per offered leaf;
archival-only, wall time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker takes the synthetic snapshot with significant samples at
positions 10 and 30 in a 41-sample leaf and verifies `d`/`g` at
every position against brute force (gap interior at position 20
has `d = 10, g = 6`; edges beyond the markers grow to the cap
class), that an empty snapshot gives `g = 7` everywhere, and
that recomputing from the snapshot alone reproduces every `g`
exactly. This illustrates the geometry only; it says nothing
about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: **0 parameter bits** —
§2.5 transmits nothing beyond the selector; the variant total
is incumbent predictor/cascade/header bits (identical, cancel)
plus the §2.3 entropy payload, byte-alignment padding charged
inside the exact total-bit comparison. Admission: variant wins
iff `variant_total_leaf_bits < incumbent_total_leaf_bits`
(selector charged to the file either way, so against a no-H37
file the variant can lose at most 1 bit per offered leaf, by
construction). The real tax is not side-info but context
dilution: augmenting the primary key by up to 7 significance
classes multiplies the adaptive primary-context count for
`self_sig = 0` by up to 7 (less in practice: several
`(prev_sig, next_sig, g)` combinations are impossible or rare,
§2.3), so each such context sees fewer training symbols; that
cost is inside the exact payload comparison, not charged
separately, and is why the offer floor is `N ≥ 8192`.
Refinement contexts are not diluted at all (`g = 0` forced).

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If offered residuals were
20M, that is 0.0181 bits/offered residual the distance-class
augmentation must save beyond incumbent entropy pricing, after
dilution. The winnable ceiling matters more: if offered leaves
are share `s` of the denominator and only share `f` of offered
bytes are significance bits of not-yet-significant samples
carrying distance structure not already priced by
prev/next/local-max/mlp48, advance needs 0.05%/(`s`·`f`) saving
on winnable bytes: `s = 0.8, f = 0.4` ⇒ 0.156%; `s = 0.8,
f = 0.2` ⇒ 0.313%; `s = 0.8, f = 0.1` ⇒ 0.625%.

## 4. Risks and interactions

(a) **mlp48/local-max redundancy (modal risk):** significance
density W=8/32, `since_sig`, neighbour significance, and the
local-max magnitude bucket may jointly price nearly all of what
nearest-distance knows, especially on mode-3 leaves; H37 then
pays dilution for nothing and lands below the kill gate by
selection noise only. Diagnostic §2.7(ii) makes the mode split
visible. (b) **Context dilution:** up to ×7 primary contexts for
significance bits at fixed leaf length; rare classes (large
`g` at low planes, where most samples are already significant)
adapt slowly, and the frozen `N ≥ 8192` floor may still be too
short. (c) **Winnable-bit ceiling:** refinement bits cannot
gain (§2.3); if significance bits are a small share of offered
payload, advance is arithmetically out of reach regardless of
mechanism quality (§3, diagnostic §2.7(vi)). (d) **Frozen class
geometry:** one log-bucket ladder (1,2,3,4–5,6–9,10–17,18+) for
all planes, sample rates, and material; clustering length scale
at 96/192 kHz or in dense mixes is mismatched by construction,
and retuning on held-out is prohibited — a different ladder is
a new preregistration. (e) **Magnitude blindness:** distance
ignores how significant the nearest marker is (a barely-
significant neighbour vs a transient peak); local-max already
carries magnitude, but the interaction term is absent by
design. (f) **Snapshot staleness within a plane:** `g` is fixed
at plane start; samples that become significant early in the
plane do not attract their neighbours until the next plane —
the price of two-sided plane-major legitimacy. (g) **Top-plane
degeneracy:** at and near the maximum plane the snapshot is
empty or sparse, `g` is near-constant, and no gain is possible
there; gain must come from mid/low planes. (h) **Frozen
incumbent:** predictor/cascade are not refitted jointly with
the context change; structure the incumbent absorbed cannot be
handed back. (i) **Queue interaction:** H13–H36 change
residuals/entropy pricing on the same leaves; form-2
inheritance changes leaf costs and the offered set; no stacking
in the falsifier. (j) **Crafted-stream safety:** selector must
fail closed in old decoders; distance capped, array sized by
incumbent-bounded count. (k) Exact admission guarantees the
measured saving is ≥ −1 bit/offered leaf even for a neutral
mechanism; the kill threshold, not zero, is therefore the
meaningful bar, and the §2.7 diagnostics must be reported so a
selection-only or single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H37's side-info is minimal —
1 selector bit, 0 parameter bits — but its dilution tax,
redundancy risks, and winnable-bit ceiling argue for keeping,
not lowering, the bar a landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (class ladder, cap 18, snapshot rule, offer floor, primary-
  only augmentation all frozen); a deeper variant (e.g.
  magnitude-weighted distance or current-plane-updated distance)
  needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.005%…+0.025% of denominator (−4,521…+22,603 B);
**P(advance ≥0.05%) ≈ 2%** — a prior, not a measurement. For:
significance clustering is a real spatial property of residual
bursts; the statistic is exact, magnitude-blind geometry the
radius-1 primary key provably cannot represent; it is
decoder-derivable at 0 parameter bits and 0 MAC/sample with
plane-major legitimacy by construction; exact admission caps
loss at 1 bit/offered leaf; refinement contexts pay no
dilution. Against: mlp48 density/`since_sig`/neighbour features
and the local-max table may already price the same geometry
(§4a, the modal failure), up-to-×7 significance-context dilution
is a real tax (§4b), and only the significance-bit share of the
payload can gain at all (§4c). 2% rather than higher because
two incumbent mechanisms already target significance geometry;
rather than lower because neither is the exact two-sided
nearest distance, mode-1/2 leaves lack the mlp48 features
entirely, and the probe costs almost nothing to admit exactly.

**Revisit conditions:** if killed as registered, H37 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, on
real incumbent residuals) showing `P(bit = 1 | g, self_sig = 0)`
varies with `g` beyond prev/next/local-max/mlp48 pricing at
gate-relevant scale, or (ii) a materially different functional
(e.g. magnitude-weighted distance, gap-length class, anisotropic
left/right distance pair) under a new preregistration with its
own distinctness check — never by retuning the class ladder,
cap, or offer floor, or re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H37 falsifier at its queue position behind H13–H36;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H36 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data
   only: the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   distance transform + §2.3 key augmentation exactly as
   specified, offered leaves per §2.1, admission against final
   incumbent leaf payload, all bits charged. Unit checks before
   any encode: (i) two-pass distance equals brute-force distance
   on deterministic pseudo-random and adversarial snapshots
   (empty, full, single marker at each edge, alternating
   markers, marker-free leaf at maximum plane, `N` at the 8192
   offer floor); `g` class boundaries pinned against §2.2
   (d = 0,1,2,3,4,5,6,9,10,17,18, INF); snapshot recomputed
   from higher planes alone reproduces encoder `g` exactly for
   every plane; (ii) round-trip decode SHA-256 equality on
   synthetic leaves; (iii) selector=0 files byte-identical to
   incumbent; (iv) old decoder refuses selector=1 (verify, not
   assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, mode win split, `g`-class
   `P(bit = 1)` diagnostic §2.7(i), per-file table with
   top-file concentration, 16-bit/24-bit slices, win-rate by
   `N` bucket, `g` occupancy and `self_sig = 0` bit share,
   encode/decode wall time. No parameter, scope, or threshold
   changes after seeing any partial number; a
   crashed/interrupted run resumes via checkpoint, never
   restarts with altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ H37 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
