# Wave241 Track2 — H36 preregistration: decoder-derivable log-domain GARCH conditional-variance context lane

Scratch only (`~/workspace/flitzsound-work/wave241/track2/`). Repo
read-only at freeze F `ed230ad` (verified clean before writing);
no edit/commit/build/encode/download/training this track. Standing:
held-out e8 90,411,667 B, −5.36% vs FLAC-8, +1.15% vs OptimFROG
max, NOT SOTA. **No gain claimed; nothing measured on real audio;
NOT run.** Written before any H36 measurement. Gated: falsifier
runs only post-form-2 / as coordinator orders, behind the H13–H35
queue. The only computation this track is the deterministic
checker, whose synthetic illustrations are labelled synthetic and
are **not evidence** of any compression effect.

Family: **recursive conditional-variance (volatility) state as an
entropy context** — a fixed-coefficient, integer, log-domain
GARCH/EWMA state `S_t` tracking the recent squared magnitude of
the incumbent residuals themselves, decoder-derivable from
already-decoded residuals at zero transmitted parameter bits.
Predictor, cascade, segmentation, residual values, and residual
order are untouched; the only change is that the incumbent
enhanced-bitplane context key for a magnitude bit at plane `j`
of residual `e_t` is augmented with the scale-relative offset
class `r = clamp(j − p_t, −3, 3)`, where `p_t` is the predicted
magnitude octave derived from `S_t` (§2). No transmitted menu, no
learned weights, no training, no reordering, no new predictor.

It is not a transmitted menu/elision variant (H18–H23), not
harmonic generation (H24), not a bitplane scan reordering (H25),
not a decorrelation trajectory (H26), not a zero-run token lane
(H27), not a frequency-warped basis (H28), not a median clamp
(H29), not a pole-zero/ARMA section (H30), not a quadrature
cross-channel basis (H31), not a modulated delay (H32), not a
fractional-difference kernel (H33), not a morphological
envelope-centre pull (H34), and not a suffix-sort residual
permutation (H35).

## 0. Duplication check (H1–H35 + integrated/closed negatives)

Dedup method (light grep, this track): `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`,
tail read; H36 absent, 0 hits), the consolidated H1–H34 list in
`wave240/track2/README.md` §0 plus its H35 title, topic files
`~/memory/topics/flitzsound*.md`, repo `docs/*.md`, and keyword
grep over prior `wave*/track2/*.md` (waves 200–240, bounded so
later waves cannot rot the check). Lane names extracted:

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

Keyword grep (verified by `check_wave241_track2.py`, bounded to
prior `wave*/track2/*.md` waves ≤240 plus repo `docs/*.md` plus
`~/memory/topics/flitzsound*.md` plus `supervision.log` with
H36/wave241-and-later lines filtered out as anti-rot): "garch",
"egarch", "volatility", "heterosked", "ewma",
"exponentially weighted", "conditional variance", "log-variance",
"variance state", "recursive variance", "squared residual",
"variance forecast", "variance context", "energy context",
"envelope context" — **zero hits in every searched source**.
Low-hit neighbours disclosed, not hidden: "scale context" 1 hit
(wave232/track2, H27's phrase "local-scale contexts" for the
incumbent, not a proposed state), "magnitude context" 4 hits and
"predicted scale" 5 hits (incumbent/C11 descriptions, table
below), "variance" 31 hits in generic senses, "relative plane"
3 hits and "EMA bit density" in `docs/NEURAL.md` (Mode-3/h48
learned-union features — H36's main redundancy risk, §4, not a
duplication: no recursive squared-residual variance state, and
H36 augments the base adaptive context key with no learned
weights), "crest factor" 1 hit (a gating idea in EXTREME.md,
not an entropy variance state).

### Distinctness table vs nearest prior lanes / recorded items

| Neighbour | What it does | Why H36 is not it |
|---|---|---|
| Incumbent local-max / ISSE / ICM stack | Bitplane contexts keyed on recent maximum magnitude / secondary-state estimates / context mixing | H36's state is a recursive exponentially-weighted mean of log squared residuals — a typical-scale (RMS-like) forecast with persistence 15/16 — not a window maximum (an extreme order statistic) and not a probability mixer; it enters as an added context-key dimension `r`, leaving the incumbent stack in place underneath. Whether it adds anything beyond local-max is the modal risk (§4a), not a duplication |
| Mode-3 / h48 union (integrated; h64 failed guarded gate) | Learned MLP logit correction; features include relative plane, local-max, EMA bit density | No learned weights, no training, no logit correction; the state is a fixed-coefficient variance recursion on squared residuals (not bit density, not max), applied to the base adaptive bitplane contexts of every offered leaf, including leaves where the union is not the incumbent winner. Feature-family overlap is disclosed as redundancy risk (§4b) |
| C11 decoder-derivable residual reordering | Reorders residuals by predicted scale to front-load adaptation | No reordering; residuals coded in incumbent order, scale forecast used only as a context class. C11 has no recursive variance state |
| H6 residual conditioning | Range truncation + predicted-value (signal-domain) context | No truncation; conditioning variable is the residual stream's own conditional variance, not the predicted sample value |
| H16 frozen population priors | Fixed initial context counts from population statistics | Initial state `S_0` is one frozen constant, but the lane's mechanism is the per-sample data-driven recursion thereafter, not cold-start counts; contexts themselves keep incumbent initialisation |
| H21 adaptation-rate menu / H22 context-granularity menu | Transmitted per-leaf choice of bitplane adaptation rate / context granularity | Nothing is transmitted per winning leaf (§3); the variance-state rate 1/16 and the 7-class offset are frozen constants, not a menu, and they govern a new state variable, not the incumbent adaptation rate or granularity |
| H5 entropy-state inheritance | Carries entropy state across segment boundaries | State resets at every leaf boundary (§2.4); nothing crosses leaves/frames |
| H13 nonlinear sign/envelope taps / H34 morphological envelope pull | Predictor-domain corrections from signal envelope | Predictor untouched; envelope-like quantity here is residual variance in the entropy domain only |
| H25 two-phase scan / H35 BWT permutation / H20 stage-order permutation | Reorder bitplane phases / residual order / cascade stages | Order of residuals, planes, and stages all incumbent; only the context key gains a dimension |
| H27 zero-run tokens / H23 max-plane elision / H17 nibble alphabet | Tokenise zero runs / elide planes / change alphabet | Alphabet, tokenisation, and coded plane set incumbent; zero residuals merely drive `S_t` down through the same recursion |
| D1 non-causal FIR (rejected below kill gate) / D4 parity future context | Future samples in prediction / future-neighbour entropy contexts | Strictly causal: `p_t` depends only on `e_{<t}`; no future information anywhere. Exact admission is against the **final** incumbent (the D1 lesson) |
| B10 CTW (below gate) / standalone MLP/GRU (negatives) | Learned/context-tree probability models | No learned model, no context tree, no training; probability model is the incumbent adaptive bitplane coder with an augmented key |
| Pooled/component (closed negative, charged negative through N=141) | Cross-track dictionary / component sharing | No sharing across leaves/tracks; state is within one leaf and reset per leaf |
| Fractal/companding, stereo rotation, multi-tap pitch, adaptation persistence (recorded negatives) | Warps / rotations / cross-channel state | None present; no cross-channel term, no state crosses leaf or frame boundaries |

Incumbent grounding (from prior track2 designs + `docs/CODEC.md`
headings skimmed in prior tracks): OLS LPC, backward-adaptive
NLMS/sign-sign cascade, generalized joint stereo with cross-FIR,
pitch/long-term prediction, wasted-bits, Rice + bitplane entropy
(ICM/ISSE/local-max/cross stack, Mode-3/mlp48 union), exact-size
portfolio admission with header bits included. H36 is one more
exact-admission candidate inside that portfolio discipline; it
changes neither prediction, segmentation, nor order.

## 1. Observation

LPC + cascade whiten the residual *mean*, but audio residual
*magnitude* is strongly clustered in time — attacks, decays,
sustained vs silent stretches — i.e. the residual stream is
heteroskedastic: its conditional variance varies slowly and
predictably even when its conditional mean is ~0. A bitplane
coder prices the significance bit at plane `j` far better if it
knows the current residual scale σ_t: for a scale-family residual
distribution, that probability is approximately a function of
the single variable `j − log2 σ_t`, invariant across loud and
quiet passages. Absolute-plane contexts must relearn the same
transition curve at every level a leaf visits; a
scale-relative offset class shares one transition curve across
levels. The incumbent already prices part of this through
local-max contexts and the Mode-3/h48 features (relative plane,
EMA bit density), which is exactly why the incremental value is
uncertain: H36's claim is only that a *typical-scale* recursive
variance forecast (persistence 15/16, half-life ≈10.7 samples,
driven by squared residuals rather than extremes or bit counts)
carries scale information those statistics do not — in
particular when the ratio of typical magnitude to recent
maximum (crest-like behaviour) itself varies within a leaf,
between tonal and noise-like material. The honest counter-forces
are context dilution (×7 context keys, §4c), the frozen single
timescale, and shape change with level (dither floor at low
level, saturation at high level break scale invariance). No
conditional-variance context trial exists in the docs.

## 2. H36 mechanism (frozen as preregistered)

Per offered leaf, an exact-admitted candidate against the
**final** incumbent leaf payload (after all winner-only finals;
the D1 lesson). Strictly smaller total bits wins, ties →
incumbent.

1. **Offered leaves (frozen):** leaves whose incumbent entropy
   method is enhanced bitplane (with or without cross/Mode-3
   union on top, §2.3) and with `N ≥ 8192` predicted samples,
   either channel, where `N` is the leaf's residual count. No
   upper bound (state is O(1), streaming preserved, §2.6).
   Shorter leaves and Rice leaves pay nothing and are not
   offered (context-dilution amortisation / no bitplane key to
   augment). Offered-leaf count, offered residual count, and
   offered byte share `s` are reported as part of the result.
2. **Variance state (frozen, exact integer spec):** let
   `e[0..N-1]` be the exact final residual sequence the
   incumbent entropy coder codes for the winning leaf
   (post-cascade; predictor and cascade configuration inherited
   unchanged). State `S_t` is an integer in Q6 units of
   log2-variance, `S_0 = 1024` (log2-variance 16, predicted
   σ ≈ 256) for every offered leaf. For each `t`, before coding
   `e_t`: predicted magnitude octave `p_t = clamp(S_t >> 7, 0, 31)`
   (`S_t/64` is log2-variance; halving gives log2 σ). After
   `e_t` is coded/decoded: `b_t = min(bit_length(|e_t|), 32)`
   (0 for `e_t = 0`), target `m_t = max(0, 2*b_t − 1)`, and
   `S_{t+1} = S_t + floor_div(64*m_t − S_t, 16)` — a
   log-domain GARCH/EWMA update with innovation weight 1/16,
   persistence 15/16, half-life ≈10.7 samples. `floor_div` is
   mathematical floor division (pinned for negative numerators;
   no floating point anywhere). `S_t` is bounded in [0, 4032]
   by construction (checker-verified, §6), so `p_t ∈ [0, 31]`
   with no saturation handling beyond the clamp. The state is
   a function of `e_{<t}` only: strictly causal,
   decoder-derivable, identical at encoder and decoder.
3. **Entropy coding (frozen):** incumbent enhanced bitplane
   coding in incumbent order, with exactly one change: for
   every magnitude bit (significance and refinement) at plane
   `j` of residual `e_t`, the incumbent context key `K` is
   augmented to `(K, r)` with `r = clamp(j − p_t, −3, 3) + 3`
   ∈ 0..6 (7 offset classes). Sign bits keep incumbent
   contexts unchanged. Cross-channel stack and Mode-3/h48
   union, where the incumbent leaf used them, are unchanged
   and sit on top as incumbent (order is unchanged, unlike
   H35, so their position-aligned contexts remain valid); the
   augmentation applies to the underlying bitplane context
   key. The falsifier must pin the exact context-key
   construction against the shipped coder before any encode
   and report any inability to separate it as a spec defect,
   not silently substitute another coder. No other change: no
   adaptation-rate change, no prior change, no plane elision.
4. **History / boundaries (frozen):** `S` resets to `S_0` at
   every offered leaf; no state crosses leaf or frame
   boundaries (not H5); frame independence, seeking, and
   streaming decode are intact. Predictor history, warm-up
   counts, and cascade state evolution are incumbent.
5. **Syntax:** 1 selector bit per offered leaf, charged even
   when the incumbent wins. Selector 0 = incumbent leaf
   unchanged. Selector 1 = incumbent predictor fields, cascade
   flags, and entropy header in unchanged form, then the §2.3
   entropy payload. **No transmitted parameters at all** — no
   rate, no initial state, no class table; every constant in
   §2.2–2.3 is frozen in the format. If ever landed: new
   must-understand selector value, old decoders must refuse
   (verify, not assume); checkpoint manifest must bind the
   trial flag.
6. **Encoder search (frozen):** exactly one candidate per
   offered leaf — §2.2–2.3 applied to the incumbent `e`. No
   rate variants, no clamp variants, no initial-state variants,
   no incumbent refit, no second candidate. Admission by the
   rule above. No parameter may change after seeing any
   partial number.
7. **Diagnostic controls (frozen, reported, not gated):** (i)
   mechanism check: mean `|e_t|` and mean `b_t` by `p_t` class
   on offered leaves (if `p_t` does not monotonically predict
   residual magnitude, the mechanism story is wrong even if
   the number passes); (ii) win-rate and saving split by
   incumbent entropy kind (plain enhanced bitplane vs
   cross/Mode-3 leaves — the §4b redundancy population);
   (iii) 16-bit/24-bit slices; (iv) per-file win concentration
   (top-file share of total saving); (v) win-rate by `N`
   bucket (context-dilution check: wins should concentrate at
   large `N` if dilution is the tax §4c claims); (vi) fraction
   of residuals with `p_t` at the 0/31 bounds and zero-residual
   fraction.

**Decoder determinism:** integer-only, no floating point, O(1)
state, strictly causal; `S_t`/`p_t`/`r` are exact functions of
already-decoded residuals (checker-verified on synthetic data,
§6, including silence, full-scale, and alternating-extreme
sequences). **Decode cost, stated plainly:** **0 MAC/sample**
(the 1/16 update is a shift; per residual ≈6 integer ops —
bit-length, compare, subtract, shift, add — plus one
add/clamp per coded magnitude bit to form `r`); no leaf buffer,
no added latency, seek granularity unchanged. Crafted-stream
surface is the selector bit plus incumbent refusals; `S_t` is
bounded by construction regardless of payload, so no new
allocation or work bound is needed. **Encode cost:** one exact
trial per offered leaf; archival-only, wall time reported, not
gated.

**Synthetic sanity illustration (synthetic, not evidence):** the
checker feeds the synthetic sequence of 200 residuals of ±1
followed by 200 residuals of ±4096 and verifies `p_t` falls
toward 0 in the quiet stretch and rises to ≈12 in the loud
stretch (σ ≈ 4096 = 2^12), that `S_t` stays in [0, 4032], and
that recomputing the state from the residual sequence alone
reproduces every `p_t` exactly. This illustrates the state
dynamics only; it says nothing about real-audio compression.

## 3. Exact side-info accounting

Per offered leaf: exactly 1 bit (selector), charged whether or
not the variant wins. Per winning leaf: **0 parameter bits** —
§2.5 transmits nothing beyond the selector; the variant total
is incumbent predictor/cascade/header bits (identical, cancel)
plus the §2.3 entropy payload, byte-alignment padding charged
inside the exact total-bit comparison. Admission: variant wins
iff `variant_total_leaf_bits < incumbent_total_leaf_bits`
(selector charged to the file either way, so against a no-H36
file the variant can lose at most 1 bit per offered leaf, by
construction). The real tax is not side-info but context
dilution: augmenting the key by 7 offset classes multiplies
the adaptive context count by up to 7, so each context sees
~1/7 the training symbols; that cost is inside the exact
payload comparison, not charged separately, and is why the
offer floor is `N ≥ 8192`.

Illustrative (arithmetic verified by checker; leaf/residual
counts **not** asserted): 10,000 offered leaves ⇒ selector tax
10,000 bits = 1,250 B, i.e. 0.0014% of the denominator. Advance
is 45,206 × 8 = 361,648 net bits. If offered residuals were
20M, that is 0.0181 bits/offered residual the variance-context
augmentation must save beyond incumbent entropy pricing, after
dilution. Dilution is the real tax in the other sense too: if
offered leaves are share `s` of the denominator and only share
`w` of offered bytes carries winnable scale-clustering
structure not already priced by local-max/Mode-3, advance needs
0.05%/(`s`·`w`) saving on winnable bytes: `s = 0.8, w = 0.5`
⇒ 0.125%; `s = 0.8, w = 0.2` ⇒ 0.313%; `s = 0.8, w = 0.05`
⇒ 1.25%.

## 4. Risks and interactions

(a) **Local-max redundancy (modal risk):** the incumbent
already keys contexts on recent maximum magnitude; if typical
scale is a near-deterministic function of recent max within a
leaf, `p_t` adds no information and H36 pays dilution for
nothing, landing below the kill gate by selection noise only.
(b) **Mode-3/h48 redundancy:** the learned union's features
already include relative plane and EMA bit density; on leaves
where the union is incumbent, H36 may be re-deriving a feature
the union already prices, shrinking `w` to plain-bitplane
leaves (diagnostic §2.7(ii) makes this visible). (c) **Context
dilution:** ×7 keys at fixed leaf length; short offered leaves
and rare offset classes (`r = ±3` tails) adapt slowly, and the
frozen `N ≥ 8192` floor may still be too short. (d) **Frozen
timescale:** one persistence (15/16, half-life ≈10.7 samples)
for all content and sample rates; volatility clustering at
beat/bar timescale or at 96/192 kHz is mismatched by
construction, and retuning on held-out is prohibited — a
different rate is a new preregistration. (e) **Coarse target:**
`m_t` uses only `bit_length(|e_t|)`, discarding within-octave
magnitude; the state forecasts octave, not scale, and `r`
inherits that coarseness. (f) **Scale-invariance failure:**
residual distribution shape changes with level (quantisation/
dither floor, saturation, wasted-bits regimes), so one shared
transition curve may fit no level well. (g) **Cold start:**
fixed `S_0` (σ ≈ 256) is wrong for very quiet/loud leaves for
the first ~tens of samples; charged exactly, but a
header-derived initial state would need its own
preregistration. (h) **Frozen incumbent:** predictor/cascade
are not refitted jointly with the context change; structure
the incumbent absorbed cannot be handed back. (i) **Queue
interaction:** H13–H35 change residuals/entropy pricing on the
same leaves; form-2 inheritance changes leaf costs and the
offered set; no stacking in the falsifier. (j) **Crafted-stream
safety:** selector must fail closed in old decoders; state
bounded by construction, no payload-dependent allocation.
(k) Exact admission guarantees the measured saving is ≥ −1
bit/offered leaf even for a neutral mechanism; the kill
threshold, not zero, is therefore the meaningful bar, and the
§2.7 diagnostics must be reported so a selection-only or
single-file result is visible.

## 5. Gates and modal expectation

Denominator: held-out e8 **90,411,667 B**. Saving = incumbent −
variant bytes, all side-info charged (§3). Thresholds are the
standing H-lane thresholds, unchanged (no arithmetic
justification for different ones: H36's side-info is minimal —
1 selector bit, 0 parameter bits — but its context-dilution
tax and redundancy risks argue for keeping, not lowering, the
bar a landing must clear).

- **KILL if saving ≤ 18,082 B** (≤0.02%: 90,411,667 × 0.0002 =
  18,082.3334, floor).
- **ADVANCE if saving ≥ 45,206 B** (≥0.05%: 90,411,667 × 0.0005 =
  45,205.8335, ceil).
- Between: kill/undecided — no landing, no variant-shopping
  (rate 1/16, `S_0`, clamp ±3, offer floor, sign exclusion all
  frozen); a deeper variant (e.g. two-timescale state or
  transmitted rate) needs a new preregistration.

**Modal expectation, honestly: kill/undecided.** Prior range
−0.005%…+0.030% of denominator (−4,521…+27,124 B);
**P(advance ≥0.05%) ≈ 3%** — a prior, not a measurement. For:
residual magnitude clustering is a real, named property the
mean-whitening predictor does not remove; the state is
decoder-derivable at 0 parameter bits and 0 MAC/sample with
streaming intact; exact admission caps loss at 1 bit/offered
leaf; scale-relative classes share statistical strength across
levels within a leaf. Against: local-max and Mode-3/h48
features may already price the same scale information (§4a/b,
the modal failure), ×7 context dilution is a real tax (§4c),
and the single frozen timescale/coarse octave target may miss
the structure that exists (§4d/e). 3% rather than higher
because two incumbent mechanisms already target this
information; rather than lower because neither is a
typical-scale variance forecast and the probe costs almost
nothing to admit exactly.

**Revisit conditions:** if killed as registered, H36 is closed;
revisit only with (i) a measured diagnostic (§2.7(i) style, on
real incumbent residuals) showing `p_t` predicts residual
magnitude beyond local-max at gate-relevant scale, or (ii) a
materially different state functional (e.g. two-timescale
variance, linear-domain GARCH, transmitted rate/initial state)
under a new preregistration with its own distinctness check —
never by retuning the rate, clamp, or offer floor, or
re-running with altered settings.

## 6. Exact future test protocol (NOT run)

1. Preconditions: form-2 gate resolved and coordinator orders
   the H36 falsifier at its queue position behind H13–H35;
   RAM/protocol floors per standing supervision rules; no
   stacking with H13–H35 variants beyond whatever is in the
   incumbent at that position. Real licence-verified data
   only: the frozen held-out 33 as-is; no synthetic audio, no
   downloads, no tuning on held-out (every parameter above is
   frozen before the run).
2. Implementation in scratch worktree only: selector + §2.2
   state + §2.3 key augmentation exactly as specified, offered
   leaves per §2.1, admission against final incumbent leaf
   payload, all bits charged. Unit checks before any encode:
   (i) state recomputed from residuals alone reproduces
   encoder `p_t`/`r` exactly on deterministic pseudo-random
   and adversarial sequences (silence, DC, full-scale
   alternating, impulse train, `e_t` at int32 extremes,
   `N` at the 8192 offer floor); `S_t ∈ [0, 4032]` asserted
   throughout; `floor_div` negative-numerator cases pinned
   against §2.2; (ii) round-trip decode SHA-256 equality on
   synthetic leaves; (iii) selector=0 files byte-identical to
   incumbent; (iv) old decoder refuses selector=1 (verify,
   not assume).
3. Single falsifier run: held-out 33, e8, exact admission per
   offered leaf; report total saving bytes vs 18,082 / 45,206
   gates, offered-leaf count, offered residual count, offered
   share `s`, win-rate, entropy-kind win split, `p_t`-class
   magnitude diagnostic §2.7(i), per-file table with top-file
   concentration, 16-bit/24-bit slices, win-rate by `N`
   bucket, bound-saturation fractions, encode/decode wall
   time. No parameter, scope, or threshold changes after
   seeing any partial number; a crashed/interrupted run
   resumes via checkpoint, never restarts with altered
   settings.
4. Verdict by §5 only. Kill/undecided ⇒ H36 closed as
   registered, negative result recorded with numbers; advance
   ⇒ landing proposal to Greg with format-change/old-decoder-
   refusal evidence and the §2 decode-cost statement, still no
   release/tag without his permission.
5. Cross-check: independent re-decode of every winning file
   with a second implementation path (Python FORMAT.md decoder
   extended in scratch) before any number is reported as
   verified.

**No gain claimed. NOT run.**
