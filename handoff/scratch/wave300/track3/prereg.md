# Wave300 Track3 — H94 preregistration: per-leaf exact-admitted residual first-difference (delta-of-residual) entropy lane

Scratch only (`~/workspace/flitzsound-work/wave300/track3/`). Repo
`~/workspace/flitzsound-work/FlitzSound` READ-ONLY at `bf0b415`
(freeze F2); nothing landed, nothing run, no gain claimed. This lane is
**not executed** here: execution is gated behind form-2 / explicit
authorisation, exactly as for H35–H93.

## 0. Numbering (verified, not assumed)

- Highest prior H lane found by scanning prior waves: **H93**
  (wave299/track3, backward-adaptive Rice parameter). H90 wave295/track4,
  H91 wave297/track3, H92 wave298/track3.
- `H94` occurs in prior waves **only** as a successor placeholder inside
  H93's preregistration ("new lane (H94+)", "A successor (H94+) would
  be…") and its checker — no H94 lane, mechanism, or measurement exists.
  No H95+ occurs at all. Therefore this lane is **H94**. `check.py`
  re-asserts this by grep.

## 1. Idea in one paragraph

For each offered leaf (enhanced-bitplane residual leaves only; Rice
leaves are excluded — that is H93's territory and the two lanes must not
interact in a first measurement), the encoder may code the
**first difference of the residual stream** instead of the residual
stream itself: `d_0 = r_0`, `d_n = r_n - r_{n-1}` for `n >= 1`, fed
through the *unchanged* incumbent entropy stack (same contexts, mixer,
adaptation; contexts now evolve over decoded `d` history). The decoder
recovers `r_n = r_{n-1} + d_n` by exact integer cumulative summation,
then reconstructs exactly as incumbent. Admission is **per leaf by
exact coded size** with a charged 1-bit selector on every offered leaf,
including leaves that reject the transform. No other side information
exists: the transform has no parameters, no menu, no threshold.

Why it might help at all: incumbent LPC + NLMS whitens well but not
perfectly; where the residual retains positive lag-1 correlation
(under-modelled periodicity, sustained tones the predictor order cannot
reach, slow envelope error), differencing shrinks residual variance.
For a Gaussian approximation, `Var(d) = 2·Var(r)·(1−ρ₁)`, so the
per-sample entropy change is `−½·log2(2(1−ρ₁))` bits: zero at
`ρ₁ = 0.5`, ≈0.161 bits at `ρ₁ = 0.6`, ≈0.368 at `0.7`, ≈0.661 at
`0.8`. Per-leaf exact admission keeps only leaves where this is real
and repays the selector plus the wider dynamic range of `d`
(`|d|` can reach `2·max|r|`, i.e. potentially one extra bitplane,
charged inside exact on-size). Where `ρ₁ ≤ 0.5` the transform loses
and is rejected leaf-by-leaf at a cost of exactly the 1 selector bit.

Honest counterweight, stated up front: differencing the residual is
algebraically close to shifting one predictor tap
(`r_n − r_{n-1}` = signal minus a modified predictor), so the
incumbent encoder's coefficient search already covers *part* of this
space. The non-covered part is (a) leaves whose coefficient
quantisation / stability constraints / search budget keep them off
that point, and (b) the entropy stack's context dynamics, which see a
differently-distributed stream than any coefficient choice produces.
That is a thin wedge, and §6 prices it accordingly. The §5
anti-difference control exists to detect a spurious "any transform
helps" artefact.

## 2. Mechanism (exact, decoder-reproducible, integer-only)

Frozen for H94; any change is a new lane (H95+), not a re-roll:

1. **Scope.** Offered leaves = leaves coded with the enhanced bitplane
   entropy stack at the measurement head. Rice leaves, raw/fallback
   leaves, and leaves with fewer than 2 samples are not offered and
   carry no selector bit.
2. **Selector.** 1 bit per offered leaf, charged in exact coded size
   in both arms and in both §5 totals, including on rejecting leaves.
   Selector `0` = incumbent residual stream, bit-identical to today
   apart from the selector bit itself. Selector `1` = differenced
   stream as below.
3. **Transform.** `d_0 = r_0`; `d_n = r_n − r_{n-1}` (`n ≥ 1`), exact
   signed integer arithmetic. `d` is coded by the incumbent entropy
   stack with identical context derivation, mixer, and adaptation
   rules, applied to the `d` stream and its decoded history. No
   parameter, coefficient, alpha, or menu is transmitted; there is
   exactly one differencing rule.
4. **Inverse.** Decoder: `r_0 = d_0`; `r_n = r_{n-1} + d_n`, exact
   integer cumulative sum (64-bit accumulator; see §3 bound), then
   incumbent reconstruction unchanged. Bit-exactness is verified by
   the existing per-frame CRC-32C and whole-file SHA-256 of canonical
   PCM on every encode, as today.
5. **Admission.** Encoder computes exact total coded bytes for both
   arms (payload + selector; on-arm includes any extra bitplane from
   the doubled range, context-adaptation differences, and flush/
   padding exactly as the format charges them) and emits the smaller.
   Ties resolve to selector `0` (incumbent), frozen.

## 3. Charging and bounds (no uncharged side information)

| Item | Charge |
|---|---|
| Selector | 1 bit per offered leaf, exact coded size, inside admission and both §5 totals, including rejecting leaves |
| Transmitted parameters | **None.** No alpha, threshold, or menu; the differencing rule is a frozen format constant |
| First residual | `d_0 = r_0` coded inside the on-arm stream exactly as incumbent codes `r_0`; no separate field |
| Range growth | `|d_n| ≤ |r_n| + |r_{n-1}| ≤ 2·max|r|`; any extra bitplane / max-plane signalling the format requires is inside exact on-size, counted, not estimated |
| Context dilution / adaptation | Contexts adapt over `d` history instead of `r` history; the full effect (good or bad) is inside exact on-size |
| Overflow | Residuals are bounded by the format's sample/coefficient ranges; `d` needs at most one more bit than `r`, and the cumulative sum reconstructs `r` exactly, so a 64-bit accumulator is provably sufficient for any legal leaf length. Implementation must assert the bound, not assume it |
| Encoder compute | One extra entropy pass per offered leaf. Not a bit cost; stated for honesty |
| Decoder compute/state | One integer add per sample plus the previous residual held in a register; O(1) extra state, 0 MACs/sample. Hardware timing still needed before any ship decision (out of scope for the compression gate) |

## 4. Diagnostics to report (whatever the outcome)

- Offered-leaf count and offered-leaf byte mass as a fraction `f` of
  the measured total (bounds the maximum reachable saving).
- Admission rate (leaves and bytes), and saving concentration
  (top-1% of admitted leaves' share of total saving).
- Lag-1 residual correlation `ρ₁` distribution over offered leaves,
  and admission/saving conditioned on `ρ₁` buckets
  (`≤0.5`, `0.5–0.6`, `0.6–0.7`, `>0.7`). The mechanism predicts
  essentially all saving comes from `ρ₁ > 0.5` leaves; saving
  concentrated at `ρ₁ ≤ 0.5` falsifies the stated mechanism even if
  the total is positive, and must be reported as such.
- Selector overhead total (bits) and extra-bitplane incidence on
  admitted leaves.

## 5. Protocol and gates (frozen before any measurement)

Basis: frozen held-out 33, e8 total **90,411,667 B** (90411667B).
Kill ≤ **18,082 B** = floor(0.02% × 90411667) = floor(18082.3334).
Advance ≥ **45,206 B** = ceil(0.05% × 90411667) = ceil(45205.8335).
Between kill and advance is neither: report and stop, no re-roll.

1. **Stage A (validation-87 only, post-form-2, only when authorised).**
   Implement in scratch; verify bit-exact round-trip (CRC + SHA-256)
   before any size is read. Measure exact bytes, selector charged;
   report §4 diagnostics. Proceed to Stage B only if exact net saving
   rate on validation-87 is ≥ 0.02% of the validation-87 incumbent
   total. Below that, H94 is killed without touching held-out.
2. **Controls (diagnostic only, never selectable):**
   (a) selector-charged no-transform control — must measure as pure
   overhead (validates charging);
   (b) anti-difference control `d_n = r_n + r_{n-1}` (same charging,
   exact-admitted the same way) — if it saves comparably to H94, the
   effect is an artefact of transform freedom, not of residual
   correlation, and H94's mechanism claim is falsified regardless of
   the headline number.
3. **Stage B (held-out 33, one shot).** Only if Stage A passes.
   Identical frozen mechanism and settings; exact bytes, selector
   charged; no setting may change between Stage A and B.
4. **Gates on held-out total 90411667B:** kill if saving
   **≤ 18082B**; advance (to integration discussion, not automatic
   integration) only if saving **≥ 45206B**. A saving that exists
   only with the selector uncharged is not a saving.
5. H94 as registered is not to be re-rolled: no alpha menu
   (`r_n − α·r_{n-1}`), no per-plane or partial-leaf differencing,
   no scope change after seeing Stage A/B numbers. Any of those is a
   successor lane (H95+) with its own preregistration.

## 6. Honest prior

Most likely: **kill**. P(advance ≥ 45206B) ≈ **3%**;
P(between kill and advance) ≈ 12%; P(kill ≤ 18082B) ≈ 85%.
Reasoning: the incumbent predictor search already covers much of the
algebraically-equivalent space (§1 counterweight); residual `ρ₁ > 0.5`
on a large byte mass would indicate a predictor deficiency the
existing lanes would likely have surfaced; and the selector bit plus
range growth tax every offered/admitted leaf. The 3% is for
sustained-tonal / under-modelled-periodicity material where `ρ₁` is
genuinely high on enough mass that per-leaf admission harvests the
tail. No gain is claimed; nothing has been run.

## 7. Overlap check (non-duplication)

Nearest neighbours, and why H94 is not them:

| Prior lane / direction | Difference |
|---|---|
| H74 trailing residual lag-1 serial-correlation **context** lane | H74 adds a context derived from lag-1 correlation; the residual stream is unchanged. H94 transforms the stream itself and adds no context. H74's premise (residual lag-1 structure exists) is H94's motivation, not its mechanism |
| H33 fractional-difference hyperbolic-tap **predictor** | Signal-domain predictor taps approximating fractional differencing of the *signal*. H94 differences the *residual* after the incumbent predictor, integer-exact, parameter-free, admitted per leaf against the incumbent entropy stack |
| H89 alternating-difference (period-2) prediction pull; H85–H91 prediction pulls generally | Predictor-output adjustments conditioned on decoder-derivable signal features. H94 does not touch the predictor; it recodes the residual stream |
| H53 per-context prediction-bias cancellation | Error-feedback correction of predictor output. Different object (predictor vs residual stream), different state |
| H92 mirrored (reverse-order) bitplane scan; H35 BWT permutation; H59 sorted-residual gap+permutation; H66 move-to-front recoding | Scan-order / permutation / recoding lanes: the multiset of coded values is preserved or relabelled. H94 changes the values (differences), preserving only the cumulative sum |
| H93 backward-adaptive Rice parameter | Rice leaves, parameter tracking. H94 excludes Rice leaves entirely and has no parameter |
| H18–H22 per-leaf transmitted menus (mixer weights, intercept, stage order, adaptation rate, context granularity) | Transmitted-parameter menus. H94 transmits nothing beyond the 1-bit selector; there is no menu to tune |
| H50 Gray-coded zigzag; H60 modular wrap-around; H57 coset-syndrome sign binning | Per-value remappings of each residual independently. H94 is a cross-sample transform (`d_n` depends on `r_{n-1}`) |
| H27 zero-run tokens; H62 low-plane bypass; H23 max-plane elision | Sub-stream elision/tokenisation. H94 codes every sample through the full incumbent stack |
| Incumbent LPC/NLMS coefficient search | Partial algebraic overlap, explicitly conceded in §1 and priced into §6; the lane tests the part coefficient search cannot reach (quantisation/stability/search limits + entropy-context dynamics), exact-admitted so it can only win where it actually wins |
| Closed: pooled/library compression, component decomposition, standalone MLP / tiny GRU / classifier-federation / adapters, fractal/companding/CTW, stereo rotation/decorrelation, D1 non-causal FIR (per `~/memory/topics/flitzsound.md`) | H94 is single-file, causal, per-leaf, no pool, no components, no learned model, no companding, no channel mixing, no non-causal taps. None of the closed directions is reopened |

Keyword greps backing the table (run by `check.py` over prior-wave
preregistration documents): "residual first-difference" and "first
difference of the residual" occur in **no** prior preregistration.
"delta-of-residual" occurs exactly **once** before, in
wave266/track2's H61 README, as one name in a brainstorm family list
("…pitch/period context, delta-of-residual/Givens") — it was never
preregistered, specified, or measured as a lane there or anywhere
else (C9, the transform lane that list rejects as already recorded,
is the integer MDCT / lapped transform, a different mechanism).
H94 is therefore the first preregistration of this mechanism, with
that prior mention disclosed rather than hidden.

## 8. What this document is not

Not a measurement, not an implementation, not a landing proposal.
Freeze F2 stands; the repo is untouched. If Stage A is ever
authorised, it happens in scratch post-form-2 under §5 exactly as
written.
