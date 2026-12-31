# Wave221 Track2 — H16 preregistration: frozen population priors for cold-start entropy contexts

Scratch only. Repo read-only at freeze F `ed230ad`; no build/encode/
commit/download this track. Standing: held-out e8 90,411,667 B,
−5.36% vs FLAC-8, +1.15% vs OptimFROG max, NOT SOTA. **No gain
claimed; nothing measured.**

## 0. Duplication check (H1–H15)

Read supervision-log wave213–220 entries + wave211 H1–H9 titles,
wave215–217/220 track2, wave219 H13/H14. H1 side-info predictive
coding (undecided), H2 mixture-of-experts, H3 backward-adaptive LPC,
H4 sparse long-lag taps, H5 entropy-state inheritance across
segments (undecided), H6 residual conditioning, H7 monotone warp,
H8 inter-channel delay, H9 exact-pattern modes (killed), H10 IRLS
LPC, H11 arith tail truncation (killed), H12 lag-windowed LPC
(killed), H13 sign/envelope taps (undecided), H14 time-reversed
leaf, H15 fused sign pass. H16 is none of these (§2).

## 1. Observation in shipped code (read-only)

Enhanced bitplane contexts cold-start uninformed every leaf:
`CountState{c0=0,c1=0}`, `prob()` alpha=0.05 ⇒ p=0.5 at first visit
(core/src/codec.cpp:562–577); `cross[24][17]` AdaptiveProb init
p1=16384=0.5, rate shift 5 (:539, FORMAT.md:762,954). Yet context
identity is highly informative a priori: e.g. (high plane bucket,
self_sig=0, prev_sig=0, next_sig=0) bits are almost always 0, and
(plane 0, self_sig=1) sign bits near-balanced. SSE/ISSE already
cold-start at bucket centre and Mode-3 has warm-start tables —
proof cold-start priors are accepted machinery — but the enhanced
ICM primary/second and cross contexts, which carry mix weights
2/4, 1/4 (mode 1) and 2/6 (mode 2 cross), do not.

## 2. H16 mechanism (original combination)

Per leaf, exact-admitted variant (strictly smaller payload wins,
ties → incumbent; 1 selector bit/leaf charged even on incumbent win):

1. `cs_ctx[24][8]` and `cs_ctx2[24][8]` initialise to frozen
   pseudo-counts `(c0,c1)` per context, fitted **only** on train-244
   dumps (never validation/held-out), quantised to c0+c1 ≤ 32,
   stored as decoder ROM (0 file bytes, like H1's frozen table).
2. `cross[24][17]` initialises p1 to the frozen train-244 rate per
   context (ROM, 0 file bytes). Nothing else changes: same update
   rules, mixer, ISSE, correction/local-max tables, scan order.

Distinctness: not H5 (no state crosses a segment boundary; prior is
population-level, identical for every leaf, so no inheritance/flush
interaction); not H1 (no side-info transmitted at all); not Mode-3
warm-start (different coder, contexts, and state variables — ICM
counts vs MLP); not H6/H13/H15 (no new conditioning input, only
initial values of existing contexts). If landed: new entropy
mode/must-understand value, old decoders must refuse (verify, not
assume); checkpoint manifest binds the trial flag. Decode cost:
table lookup at leaf init only, 0 MAC/sample.

## 3. Gates (exact integers on 90,411,667 B proxy)

Saving = incumbent − variant bytes, selector bits charged.

| gate | fraction | bytes |
|---|---:|---:|
| KILL | saving < 0.02% | ≤ 18,082 B |
| ADVANCE | saving ≥ 0.05% | ≥ 45,206 B |
| UNDECIDED-CLOSE | between | 18,083…45,205 B |

ceil(0.0002·90,411,667)=18,083; ceil(0.0005·90,411,667)=45,206.
Advance authorises only a new exact-trial preregistration (val87
first, frozen-33 one-shot, post form-2 queue); it claims no gain.
No retuned pseudo-count cap, context subset, or slice re-look.

## 4. Cheapest falsifier (stage 1, existing dumps, light Python)

Generous upper bound before any implementation: replay dump leaves'
coded residuals in plane-major order; for each leaf, sum over
**first visits** to each cs_ctx/cs_ctx2/cross context of the
first-bit excess `1 − (−log2 p_oracle(bit))` bits, where p_oracle is
that context's empirical rate **in the same leaf** (oracle, hence
generous), ignoring mixer dilution (weights ≤2/4) and adaptation
after visit 1. Bound B1 = that sum / total coded-residual bits in
the same dumps. **Kill H16 unimplemented if B1 < 0.02%** (bound
below kill scale); proceed to exact-trial preregistration only if
B1 ≥ 0.10% (2× advance, paying for oracle+mixer generosity);
between = undecided-close. Mandatory: per-track B1, max
single-track share, shuffled-context-label control (≈0 or void),
coverage of dump leaves stated. One light slot, nice'd, no encode.

## 5. Modal expectation

**Kill or undecided-close.** Alpha=0.05 ICM adapts within ~1–2
visits (one zero ⇒ p≈0.045), mixer/ISSE/correction tables already
price typical rates, and first-visit excess is diluted by mix
weights; the bound in §4 likely lands near or below 0.02%. Value
is a decisive, implementation-free falsifier of the last
uninformed cold-start in the shipped entropy stack. Revisit only
if leaf length shrinks materially (more cold starts per byte) or
the enhanced coder is replaced. AI (Mode-3/h48 integrated,
corpus-449 gated), pool/component (closed negative) untouched.
