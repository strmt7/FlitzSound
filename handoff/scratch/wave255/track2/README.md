# Wave255 Track2 — H50 preregistration: Gray-coded zigzag residual bitplane lane

Scratch only (`~/workspace/flitzsound-work/wave255/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track.
Standing: held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs
OptimFROG max, NOT SOTA. **No gain claimed; nothing measured on
real audio; NOT run.** Written before any H50 measurement. Gated:
falsifier runs only post-form-2 / as coordinator orders, behind
the H13–H49 queue. The only computation this track is the
deterministic checker, whose synthetic illustrations are labelled
synthetic and are **not evidence** of any compression effect.

Family: **a per-leaf exact-admitted bijection of the coded
residual values before the incumbent bitplane entropy coder** —
code `g = z XOR (z >> 1)` (binary reflected Gray code of the
zigzag residual `z`) with the incumbent enhanced bitplane stack
unchanged, contexts/models computed on `g` exactly as incumbent
code computes them on `z`; decoder inverse-transforms
`z = prefix-XOR(g)` then un-zigzags. Predictor, cascade,
segmentation, residual values/order, plane order (MSB-first),
sample order, and every incumbent context/model definition are
untouched; only the integer labelling of residual values changes.
No transmitted parameters, no learned weights, no training, no
reordering, no new predictor, no context added or split.

## 0. Duplication check (H1–H49 + integrated/closed negatives)

Scan method (light grep, this track): titles/mentions in
`wave*/track*/README.md` — highest H number used is **H49**
(wave254 track2), so this lane is **H50**, unused elsewhere
(checker-verified, own directory excluded). Lane names H1–H49
(from wave254 track2 §0 consolidated list plus H49 title):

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
  refinement; H49 own-excess-over-neighbourhood-max refinement.

Keyword grep over prior track2 H-lane READMEs (waves ≤254,
checker-verified): "gray", "grey code", "reflected binary",
"hamming" — **zero hits**. No prior H lane relabels residual
values by a value bijection before bitplane coding.

### Distinctness vs nearest prior lanes / recorded items

| Neighbour | Why H50 is not it |
|---|---|
| H7 monotone warp / B6 companding (closed) | Warp/companding change the predictor's effective residual distribution (nonlinear amplitude mapping in prediction). H50 is prediction-blind: residuals are computed exactly as incumbent, then relabelled by a fixed bijection; it is not monotone and changes no predicted value |
| H17 nibble-symbol lane | Symbol alphabet/grouping change. H50 keeps bit-by-bit plane coding, same planes, same contexts; only the bit labelling of each value changes |
| H25 two-phase scan / H35 BWT permutation | Reorder *positions*. H50 keeps position and plane order exactly; it permutes the *value labels* |
| H18–H23 transmitted menus | Transmitted per-leaf parameter choices. H50 transmits nothing beyond the 1 selector bit; the transform is a frozen constant |
| H37–H49 context lanes | Each adds/splits a context keyed on a decoder-known functional. H50 adds no context; it changes what every existing context sees, which is exactly its risk (§4a) |
| D4 parity future context | No future anything: `g[i]` depends only on `z[i]`; decoder inverts per sample after the leaf decodes. Exact admission vs final incumbent (D1 lesson) |
| C4 outlier escape (incumbent) | Removes outliers, codes excesses separately; bundled-escape leaves excluded from offered set (§2.1). H50 removes nothing |
| mlp48/Mode-3, B10 CTW, standalone MLP/GRU (negatives); pooled/component (closed, charged negative to N=141); h64 (failed gate) | No learned model, training, context tree, or cross-leaf/track sharing; one fixed integer bijection inside one leaf |

Incumbent grounding (`docs/FORMAT.md` method 3): zigzag
residuals plane by plane MSB-first, samples in order; primary
`ctx[24][2][2][2]`, ICM count states, second model on
`prev_mag`, enhanced `p_mix` (mode 2 adds cross), ISSE logit
stage, correction + local-max learned tables, Mode-3/mlp48
union, exact-size portfolio admission. H50 is one more
exact-admission candidate in that discipline.

## 1. Observation / why it could help beyond the existing stack

Binary labelling has carry boundaries: adjacent zigzag values
`z` and `z+1` can differ in many bits (7→8 flips four), so two
neighbouring residuals of nearly equal magnitude can present
completely different significance/refinement patterns across
several planes, and the incumbent contexts — which key on
significance patterns, previous magnitude bucket, and
neighbourhood maximum — must price that labelling artefact as
if it were signal. Under Gray labelling, adjacent values differ
in exactly one bit (checker-verified identity), so a locally
smooth magnitude drift changes the coded pattern in exactly one
plane; plane-bit patterns of similar-magnitude neighbours agree
everywhere else, which is precisely the agreement structure the
prev/next-significance, second-model, and local-max contexts
are built to exploit. The leading bit is preserved
(`bit_length(g) = bit_length(z)`), so max plane, significance
onset plane, and leaf size bounds are unchanged. Registered
expectation: if H50 wins anywhere, wins concentrate on leaves
whose residuals cluster near carry boundaries (diagnostic
§2.7(i): share of residuals within ±1 of a multiple of
`2^k`, k≥3) and in refinement planes, not uniformly.
Counter-forces, honestly: Gray refinement bits are XORs of
adjacent binary bits, so own-significance in `g` no longer
means "magnitude above threshold" — the semantic the correction
and local-max learned tables and mlp48 features were trained
under is scrambled (§4a, modal risk); Gray bit marginals may
sit closer to 1/2 than binary refinement bits (steeper density
⇒ binary refinement bit biased low; Gray bit is a parity-like
quantity), raising raw plane entropy even where neighbour
agreement improves. The incumbent stack may already price
carry-boundary patterns adequately via `prev_mag`/local-max.
This is a genuinely two-sided bet, which is why it is
exact-admitted per leaf and gated, not asserted.

## 2. H50 mechanism (frozen as preregistered)

Per offered leaf, exact-admitted candidate against the **final**
incumbent leaf payload (after winner-only finals; D1 lesson).
Strictly smaller total bits wins, ties → incumbent.

1. **Offered leaves (frozen):** incumbent entropy method
   enhanced bitplane (mode 1, mode 2, or mode 3), excluding
   bundled C4/C5 escape leaves, `N ≥ 8192` residuals, either
   channel. Others pay nothing, not offered. Offered-leaf
   count, residual count, offered byte share `s` reported.
2. **Transform (frozen):** `g[i] = z[i] XOR (z[i] >> 1)` for
   every residual in the leaf. No other bijection, no per-leaf
   choice of transform, no partial-leaf application, no
   magnitude-only/sign-split variant (those are different,
   unregistered lanes).
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order on values `g[i]`, with every
   context/model/feature computed from `g` exactly as incumbent
   computes it from `z` (primary significance, `prev_mag`,
   local-max window, ISSE, correction/local-max tables, Mode-3
   features). One exception, frozen: the mode-2/3 cross bucket
   still reads the partner stream's true zigzag `cross_z`
   (decoder reconstructs it regardless of how that leaf was
   coded), so cross semantics are unchanged. Max plane is
   `bit_length(max g) − 1 = bit_length(max z) − 1` (leading bit
   preserved); header fields otherwise incumbent.
4. **History / boundaries (frozen):** nothing crosses
   leaf/frame boundaries (not H5); frame independence, seeking,
   leaf-granularity streaming intact. Predictor/cascade
   evolution incumbent; retained cross residuals are true `z`.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when incumbent wins, after the incumbent entropy header
   fields determining offeredness and before payload length.
   Selector 0 = incumbent unchanged; 1 = incumbent fields
   unchanged, then §2.3 payload. **0 parameter bits** — the
   transform is a frozen constant. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest binds the trial
   flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf (§2.2–2.3 on incumbent residuals). No second
   candidate, no incumbent refit, no transform change after any
   partial number.
7. **Diagnostics (frozen, reported, not gated):** (i)
   carry-boundary residual share (within ±1 of a multiple of
   `2^k`, k≥3) on winning vs losing offered leaves, registered
   concentration expectation §1; (ii) plane-bucket bit-1 rates
   for `g` vs `z` over offered leaves (marginal-entropy
   counter-force); (iii) win/saving split by incumbent mode
   1 vs 2 vs 3; (iv) 16/24-bit slices; (v) per-file win
   concentration; (vi) win-rate by `N` bucket; (vii) offered
   share `s` and selector tax; (viii) saving split by channel/
   stream.

**Decoder determinism / cost:** integer-only; inverse is
prefix-XOR (`z = g; z ^= z>>1; z ^= z>>2; …` or bit-serial),
exact for all `z ≥ 0` (checker-verified on synthetic values:
bijection, inverse round-trip, leading-bit preservation,
adjacent-value Hamming distance exactly 1, `g = 0 iff z = 0`).
Per sample O(bit length) worst case, O(log bit length) with
parallel shifts; **0 MAC/sample**, no added state, no added
latency beyond incumbent leaf buffer, seek unchanged. Crafted-
stream surface is the selector bit plus incumbent refusals:
`g` is bounded by the same max plane as `z`, inverse `z` stays
below `2^(max_plane+1)`, so incumbent magnitude caps apply
unchanged; work bounded by incumbent leaf bounds. **Encode
cost:** one exact trial per offered leaf; archival-only, wall
time reported, not gated.

**Synthetic sanity illustration (synthetic, not evidence):**
the checker verifies the §2.2 identities above on synthetic
integer values. It illustrates the transform only; it says
nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf exactly 1 selector bit, charged win or lose;
per winning leaf **0 parameter bits**; variant total = incumbent
header/predictor/cascade bits (identical, cancel) + §2.3
payload, padding inside the exact total-bit comparison. Variant
wins iff `variant_total_leaf_bits < incumbent_total_leaf_bits`;
against a no-H50 file it can lose at most 1 bit per offered
leaf. The real tax is inside the payload: scrambled context
semantics for learned tables/mlp48 (§4a) and possibly flatter
Gray bit marginals (§1), against the carry-boundary agreement
gain — measured by §2.7, not asserted here.

Illustrative (arithmetic checker-verified; counts **not**
asserted): 10,000 offered leaves ⇒ selector tax 1,250 B =
0.0014% of denominator. Advance is 45,206 × 8 = 361,648 net
bits. If offered share is `s`, advance needs 0.05%/`s` on
offered bytes: `s = 0.8` ⇒ 0.0625%; `s = 0.5` ⇒ 0.100%;
`s = 0.3` ⇒ 0.167%.

## 4. Risks and interactions

(a) **Context-semantics scrambling (modal risk):** correction
table, local-max table, and mlp48 features were trained on
binary-labelling semantics (own-significance = magnitude
threshold crossed; local-max = neighbourhood magnitude height).
Under `g`, significance patterns are XOR patterns; learned
deltas may misprice systematically, and mode-3 leaves may
almost never win. §2.7(iii) must expose the mode split.
(b) **Flatter marginals:** Gray refinement bits are parity-like
and may have higher marginal entropy than binary refinement
bits under a steep residual density; neighbour agreement must
overcome this on every plane, not just at carries. §2.7(ii).
(c) **Carry population rarity:** residuals within ±1 of a
`2^k` boundary (k≥3) may be too small a share for the
agreement gain to carry the gate while all offered leaves pay
(a)/(b). §2.7(i) measures the ceiling. (d) **Frozen scope:**
full-`z` Gray only — magnitude-only Gray with separate sign,
per-plane XOR masks, or reflected variants are new
preregistrations. (e) **Frozen incumbent:** no joint refit of
predictor/cascade/segmentation, no retraining tables on `g`
(that would be a different, learned lane). (f) **Queue
interaction:** H13–H49 and form-2 change residuals/pricing/
offered set; measure against incumbent at queue position, no
stacking. (g) **Crafted-stream safety:** selector fails closed
in old decoders; transform is decoder-computed, not
stream-supplied; bounds unchanged (§2). (h) Exact admission
caps loss at 1 bit/offered leaf, so the kill threshold, not
zero, is the meaningful bar; diagnostics must expose
selection-only or single-file results.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Standing H-lane
thresholds unchanged.

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (transform, offered set, cross exception frozen); a deeper
  variant (e.g. magnitude-only Gray, tables retrained on `g`)
  needs a new preregistration.

**Exact falsifier:** the §6 single run's charged saving against
the gates above; additionally the mechanism story is falsified
if §2.7(i) shows no carry-boundary concentration on winning
leaves or §2.7(ii) shows Gray marginals uniformly flatter with
wins explained by selection noise — even if bytes pass, that
outcome is reported as mechanism-falsified and does not advance
without a new preregistration explaining it.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.005%…+0.030% of denominator (−4,521…+27,124 B; lower bound
set by selector-tax cap, §3); **P(advance ≥0.05%) ≈ 2%** — a
prior, not a measurement. For: carry-boundary disagreement is a
real labelling artefact no incumbent context can remove (contexts
price patterns, they cannot relabel values), the transform is
decoder-known at 0 parameter bits with unchanged bounds, and
exact admission caps loss at 1 bit/offered leaf. Against:
semantics scrambling of every learned component (§4a), flatter
Gray marginals (§4b), carry-population rarity (§4c). 2% rather
than higher because (a) taxes every offered leaf; rather than
lower because the artefact is exact and the candidate is free
to lose.

**Revisit conditions:** if killed as registered, H50 is closed;
revisit only with (i) a measured diagnostic (§2.7(i)/(ii) style,
real incumbent residuals) showing carry-boundary agreement gain
at gate-relevant scale net of marginal flattening, or (ii) a
materially different labelling under a new preregistration —
never by retuning transform/offered-set/cross exception or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved, coordinator orders the
   H50 falsifier at its queue position behind H13–H49; RAM/
   protocol floors per standing supervision; no stacking beyond
   incumbent at that position. Real licence-verified data only:
   frozen held-out 33 as-is; no synthetic audio, downloads, or
   tuning on held-out (all parameters frozen above).
2. Scratch worktree only: selector + §2.2 transform + §2.3
   coding exactly as specified, offered leaves §2.1, admission
   vs final incumbent payload, all bits charged. Unit checks
   before any encode: (i) inverse round-trip and leading-bit
   preservation on deterministic/adversarial leaves (all-zero,
   single peak, carry-boundary values 2^k−1/2^k/2^k+1, leaf
   edges, bucket cap at plane ≥ 23, cross bucket still reads
   true `cross_z`); no other key changed; (ii) round-trip
   SHA-256 on synthetic leaves; (iii) selector=0 byte-identical
   to incumbent; (iv) old decoder refuses selector=1 (verify,
   not assume).
3. Single falsifier run: held-out 33, e8, exact whole-file
   measurement per offered leaf; report saving vs 18,082 /
   45,206 gates, offered counts/share `s`, win-rate, mode split,
   carry-boundary diagnostic §2.7(i), marginal diagnostic
   §2.7(ii), per-file table + top-file concentration, 16/24-bit
   slices, win-rate by `N`, stream split §2.7(viii),
   encode/decode wall time. No changes after any partial
   number; interrupted run resumes via checkpoint, never
   altered settings.
4. Verdict by §5 only. Kill/undecided ⇒ closed as registered,
   negative recorded with numbers; advance ⇒ landing proposal
   to Greg with format-change/old-decoder-refusal evidence and
   §2 decode-cost statement, still no release/tag without
   permission.
5. Cross-check: independent re-decode of every winning file via
   a second path (Python FORMAT.md decoder extended in scratch)
   before any number is reported as verified.

**No gain claimed. NOT run.**
