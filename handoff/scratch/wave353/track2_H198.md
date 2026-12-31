# Wave353 track2 — H198 preregistration (scratch only, PREREGISTERED NOT RUN)

Repo `~/workspace/flitzsound-work/FlitzSound`, HEAD `feda993`, main only,
freeze F2: nothing landed, committed, released, or tagged by this lane.
Scratch only under `~/workspace/flitzsound-work/wave353/`.
**PREREGISTERED NOT RUN. No compression gain claimed or measured.**
No held-out audio was read, nothing was encoded, compiled, or trained.
Light compute only; real licence-verified data only in any future run.

Held-out standing (context only, not re-measured): frozen held-out 33,
total **90,411,667 B**. Incumbent pinned for this lane: repo HEAD
`feda993` with that e8 held-out basis (e8 pin `2c671d4` as recorded in
prior waves); the run amendment must re-pin the exact incumbent binary /
configuration before any scoring and must not silently substitute a
different basis.

## Numbering / distinctness check (done before writing)

Method (light grep, output capped): (1) extracted `## H…` headings from
`~/workspace/flitzsound-work/wave*/track2_*.md` (H192–H197 present there,
H197 = per-file charged transmitted hidden-Markov regime path,
wave352, preregistered NOT RUN); (2) read the H1–H138 title registry
`wave328/track-b/registry_h1_h138.tsv` and the extracted H139–H191
headings; (3) grepped `supervision.log`
(`~/workspace/goals/flitzsound-best-in-class-codec-and-media-player/hidden_files/supervision.log`)
for H19x mentions (latest: wave352 H197 NOTRUN); (4) keyword-grepped
`wave*/track2_*.md` plus `supervision.log` for this mechanism's
vocabulary: `beam` 0 hits, `finite-horizon` 0, `myopic` 0,
`joint exact` / `joint optim` 0, `dynamic programming` 0, `trellis` 0,
`lookahead` only as "no lookahead" disclaimers in causal lanes,
`greedy` only in H65's title (greedy damped-sinusoid atom subtraction,
a signal-subtraction lane, not search), `H198` only as generic
successor wording ("H198+", never a rerun) in the H197 preregistration.
**H198 is the next free number.**

Closest priors, and why H198 differs at title level: H1 (predictive
coding of leaf side-information across segments — transmits/predicts
side info; H198 adds no syntax), H5 (entropy-state inheritance + flush
carry across segments — a state-carry mechanism; H198 assumes no new
carry, it only *searches* over choices whose consequences may already
cross a leaf boundary), H137/H148/H157/H161/H165/H167/H171/H175
(selectors that pick one configuration from decoder-derivable features
or a charged index; H198 picks a *sequence* by exact future cost, with
no feature model and no new index), H154 (charged boundary placement),
H195 (frame-cluster decode order — reorders frames; H198 preserves
order and syntax), H196/H197 (transmitted prior / regime path; H198
transmits nothing new), H65 (greedy atom subtraction, unrelated).

Limitation, stated honestly: this is a title/heading-level check plus
keyword grep, **not** a full-text semantic audit of every H1–H197 body,
and not an audit of the incumbent encoder's existing search. A prior
lane body, or the pinned encoder itself, could already perform
multi-leaf lookahead search under different vocabulary. **A body-level
audit of the closest priors and of the incumbent encoder search at
`feda993` is required before any run**; if either already optimises a
leaf-configuration sequence jointly over a horizon > 1 leaf by exact
coded size, H198 is void as a duplicate, not reinterpreted.

## H198 — Encoder-search: finite-horizon beam joint exact-size optimisation over the incumbent leaf-configuration sequence, no new syntax, decoder unchanged

### Mechanism / hypothesis

Exact-size admission in the incumbent is, as far as the titles record,
per-leaf: each leaf's configuration is chosen to minimise that leaf's
own coded size. That is myopic **iff** a leaf's configuration choice
changes the cost of later leaves — e.g. through entropy-adaptation
state carried across the leaf boundary, arithmetic-coder flush /
byte-alignment state, or any other decoder state that depends on how
the previous leaf was coded (not merely on the reconstructed PCM,
which is identical under every lossless configuration). Where such
coupling exists, a configuration that is a few bytes worse on its own
leaf could leave the entropy state better primed for the next leaves
and win overall; per-leaf greedy admission can never take that trade.

H198 changes only the encoder's search, not the format:

- Enumerate, from the pinned `feda993` syntax, the exact set of
  per-leaf configurations the incumbent encoder may already signal
  (predictor / entropy-lane / menu choices, whatever they are in the
  pinned build). This enumeration is frozen in the run amendment
  before scoring; H198 invents no new configuration and no new field.
- Beam search over the configuration *sequence*: horizon 4 leaves,
  beam width 8 (frozen; see ablations). Each beam state carries the
  full decoder-relevant state at the leaf boundary exactly as the
  pinned decoder would hold it, plus the exact cumulative coded bytes
  so far. Expanding a state encodes the next leaf under each candidate
  configuration and charges its exact bytes (below). States are
  pruned to the 8 lowest cumulative exact totals, with a frozen
  deterministic tie-break (lexicographic configuration sequence).
  The first leaf's configuration is committed only after the horizon
  is filled (receding horizon), so every committed choice was scored
  with up to 3 leaves of lookahead.
- Per-file exact admission: the beam-chosen sequence is used only if
  its exact whole-file total is strictly smaller than the greedy
  incumbent sequence's exact whole-file total on the same file;
  otherwise the incumbent sequence is emitted unchanged. Per file,
  H198 therefore never loses to the incumbent on exact bytes.
- Decoder: unchanged. The emitted bitstream uses only incumbent
  syntax, in incumbent order, with incumbent headers. Any decoder
  that decodes the incumbent decodes H198 output bit-identically.

Falsifiable precondition (checked before any held-out scoring, on
train/validation data only): if the body audit shows **no**
configuration-dependent state crosses a leaf boundary in the pinned
format (entropy state fully reset per leaf, flush/alignment
configuration-independent), then leaf costs are independent, joint
optimisation provably equals greedy, and H198 is killed on paper
without touching held-out data. H198 does not assume coupling exists;
measuring whether it exists, and its size, is step one.

### Exact charged-bit accounting (all side information charged)

H198 adds **zero new side-information bits**: no new flag, header,
selector, table, seed, or container field. That is not "free" — every
existing cost is charged exactly, inside the exact totals being
compared:

```
total(file) = container_bytes
            + sum over leaves [ leaf_header_bytes
                              + selector/menu bits for the chosen
                                configuration, exactly as signalled
                              + entropy-coded payload bytes
                              + flush / byte-alignment padding bytes
                              + per-leaf CRC / integrity bytes ]
gain(file)  = total_incumbent_greedy(file) - total_H198(file)
gain        = sum over the 33 held-out files of gain(file)
```

- All quantities are exact emitted bytes from the pinned encoder, not
  entropy estimates, not `-log2 p` sums, not leaf-payload-only counts.
  Selector bits for a non-default configuration are charged at their
  signalled cost in the leaf that carries them, including when the
  beam deliberately picks a costlier selector for future benefit.
- If implementation turns out to need any new syntax bit (e.g. a
  mode flag) to remain decodable, H198 as worded is void: stop,
  amend the preregistration with that bit charged per file/leaf as
  applicable, and re-register before scoring. No silent syntax.
- Encoder search cost (beam expansions, wall time, memory) is not
  charged to the bitstream — it is not transmitted — but must be
  reported alongside any result (multiplier vs greedy encode time),
  since speed, while not the gate at this phase, is a real cost.
- Frozen shipped assets: none. No trained parameters, no tables, no
  corpus-derived constants are introduced, so nothing needs charging
  as a shipped asset and no training-data leakage channel exists.

### Evaluation protocol (real data only)

- Data: real, licence-verified audio only, from the frozen corpus-449
  splits (train 244 / validation 87 / held-out 118) for development,
  and the frozen held-out 33 (total 90,411,667 B) for the single
  scoring shot. No synthetic audio for any gain number; synthetic
  inputs permitted only for decoder round-trip unit tests, never
  scored. Held-out audio is not read during design or tuning.
- Order of operations, frozen: (1) body-level distinctness +
  incumbent-search audit and coupling precondition check (above);
  (2) greedy-control reproduction on validation-87 (below);
  (3) beam width / horizon selection on validation-87 only, from the
  preregistered grid {width 1, 4, 8} × {horizon 1, 2, 4}, defaulting
  to width 8 / horizon 4 if validation is ambiguous — the selected
  pair is frozen in writing before held-out is touched;
  (4) exactly one held-out-33 scoring run at the frozen settings.
  No re-runs with tweaked settings against held-out; any revival is
  a successor lane (H199+), never a rerun.
- Bit-exactness: every emitted file must decode to PCM bit-identical
  to the source (SHA-256 of canonical PCM, as in the incumbent
  verify-by-readback), checked on every file scored, not sampled.
- Reporting: per-file gain table for all 33 files (including zeros
  where admission fell back), total gain in bytes and percent,
  encode-time multiplier, and the validation numbers that selected
  the settings. Negative and zero results reported as measured.

### Thresholds (kill / advance)

Against the held-out 33 total of 90,411,667 B:

- **Kill: gain <= 18,082 B** (0.02% of 90,411,667 = 18,082.3334 B).
- **Advance: gain >= 45,206 B** (0.05% of 90,411,667 = 45,205.8335 B,
  rounded up).
- Between: undecided; may be revisited only via a successor lane
  with a new preregistration, not by re-running H198 on held-out.

### Control / ablation

- **Control (must pass first):** beam width 1, horizon 1 must
  reproduce the greedy incumbent exactly — same configuration sequence
  and same exact byte total per file — on validation-87. If it does
  not, the harness, not the incumbent, is wrong; stop and fix before
  any H198 number is produced. This also verifies the configuration
  enumeration matches what the incumbent can signal.
- **Ablation A (horizon):** width 8, horizon 1 vs 2 vs 4 on
  validation-87: isolates lookahead depth from beam width. Horizon 1
  at any width should equal greedy if coupling is the mechanism.
- **Ablation B (width):** horizon 4, width 1 (= greedy-with-lookahead
  commitment rule only) vs 4 vs 8 on validation-87: isolates search
  breadth.
- **Ablation C (coupling null):** repeat the validation run with
  cross-leaf state forcibly reset at each boundary in the *scoring
  model only*; predicted gain is exactly 0. A nonzero gain there
  proves an accounting bug (e.g. uncharged selector or flush bytes),
  invalidating the run until explained.

### Decode determinism

Decoding is the incumbent decoder, unchanged: same syntax, same leaf
order, same state evolution. Output PCM is a deterministic function of
the bitstream alone; the beam search exists only at encode time and
its tie-breaking affects only which valid bitstream is emitted, never
how a given bitstream decodes. No floating-point, threading, or
platform dependence is introduced on the decode path. Encoder-side,
the frozen lexicographic tie-break makes the emitted sequence
reproducible for a given pinned encoder build; any encoder
nondeterminism found must be reported, as it would break exact-total
reproducibility (though never losslessness).

### Risks

- **No coupling (most likely kill):** if the pinned format resets all
  configuration-dependent state per leaf, gain is provably 0 and H198
  dies at the precondition check — cheaply, before held-out.
- **Coupling too weak:** state carryover may exist but be worth only
  a few bytes per boundary, far under the 18,082 B kill line
  (~548 B/file average). Exact per-leaf admission already captures
  the first-order win; myopia losses are second-order by construction.
- **Duplicate of existing search:** the incumbent encoder may already
  search jointly (body audit required, above); titles alone cannot
  rule this out.
- **Search blow-up:** configurations-per-leaf × width 8 × horizon 4
  multiplies encode cost; if the configuration set is large, the
  frozen grid may be computationally heavy on the VM. Mitigation is
  reporting cost and, if needed, a successor preregistration with a
  pruned configuration set — not silently narrowing H198 mid-run.
- **Validation overfitting:** selecting width/horizon on validation-87
  then scoring once on held-out-33 bounds, but does not eliminate,
  selection bias; the advance threshold (0.05%) is the guard.
- **Accounting slip:** flush/alignment/selector bytes are exactly
  where a spurious "gain" would hide; ablation C and the width-1
  control are the designed traps for it.

### Prior probability estimate

Subjective, before the coupling precondition is checked:
P(kill, gain <= 18,082 B) ≈ 78%, P(undecided) ≈ 14%,
P(advance, gain >= 45,206 B) ≈ 8%. Reasoning: the mechanism is real
only if configuration-dependent cross-leaf coupling exists in the
pinned format, which is unknown at title level; conditional on
coupling existing, myopia losses of a strong exact-admission encoder
are usually small relative to 0.05% of total, but the search is exact
and per-file admission floors the downside at zero, so a genuine
advance is more plausible than for a typical new-model lane. If the
precondition check shows no coupling, P(advance) collapses to 0 and
H198 is killed on paper; if it shows strong coupling on validation,
the advance prior should be revised upward in the run amendment —
before, not after, held-out scoring.

## Status

**PREREGISTERED NOT RUN.** No gain claimed, no gain measured, no
held-out audio read, nothing landed (freeze F2). Next step, only
under separate authorization for a heavy run and after form-2 / RAM
gates clear: body-level distinctness and incumbent-search audit,
coupling precondition check, greedy-control reproduction on
validation-87, frozen settings, then one held-out-33 shot.
