# Wave365 track3 — H210 preregistration (scratch only, PREREGISTERED NOT RUN)

Freeze F2: land NOTHING, no commits/branches/PRs/tags/releases from this
lane. Repo `~/workspace/flitzsound-work/FlitzSound` read-only. Scratch
only in `~/workspace/flitzsound-work/wave365/track3_design/`. LIGHT
text-only: no compute/training/audio reads were performed for this
preregistration, and no encode run was performed. **No compression gain
is claimed or measured.** Pending Greg decisions are not foreclosed:
pin-mechanics confirmation (unrecorded), F7/F1, G3, H13, RAM/host — this
design changes no frame/leaf length (not G3), adds no nonlinear feature
taps (not H13), implements no F7/F1 syntax, and touches no pin or RAM
floor. Real licence-verified data only in any future run.

## Numbering verification

- Wave364 `SUMMARY.md` records: "H209 preregistered NOT RUN (numbering
  verified, H208 last, no prior H209). Coprime-modulus (CRT) residual
  split … kill ≤18,082 B / advance ≥45,206 B on carried 90,411,667 B
  proxy (not re-measured)."
- Light grep this wave: wave353–wave364 `SUMMARY.md` files contain
  H200–H209 and **no H210**; `~/memory/topics/flitzsound*.md` contain
  H1–H197 references and **no H209/H210** (memory lags the wave
  summaries, which are the later record). `check_track3.py` re-verifies
  the no-prior-H210 claim mechanically, excluding this wave365
  directory itself.
- Therefore **H210 is the next free number**; no prior H210 exists, so
  no renumbering is needed.

Standing proxy (carried, not re-measured): frozen held-out 33 total
**90,411,667 B**, −5.36% vs FLAC-8, −0.99% vs Monkey's -c5000, +1.15%
vs OptimFROG max — **NOT SOTA**. Series gates on that carried proxy:
**kill ≤ 18,082 B** (0.02% of 90,411,667 = 18,082.3334 B, floored) /
**advance ≥ 45,206 B** (0.05% of 90,411,667 = 45,205.8335 B, rounded
up). The proxy is not re-measured by this lane.

## H210 — Encoder-transmitted future log-scale knot trajectory as entropy context (context-only, residual values unchanged), exact-admitted per leaf

### Hypothesis

The incumbent predictor and residuals `r_i` are unchanged, and no
residual value is scaled, factored, or transformed. Per channel leaf,
the encoder additionally transmits a coarse trajectory of the residual
scale: one knot `k_j` per sub-block of `L` samples, where `k_j` is the
sub-block mean absolute residual in quarter-log2 units (exact formula
below). The decoder derives a scale bucket `b_i ∈ {0..7}` for every
sample from the transmitted knots — including knots for sub-blocks that
have not been decoded yet, i.e. genuinely future-informed scale — and
the leaf entropy coder's context key becomes `(incumbent context, b_i)`,
everything else identical. Causal scale estimates (trailing MAD/EMA,
local-max contexts) necessarily lag at onsets and decays: they price
the first samples after a transient with the previous regime's scale
and keep pricing a decayed tail with the transient's scale. A
transmitted trajectory removes that lag at a side-information cost of
roughly one delta-coded knot per `L` samples. Whether the lag costs
more than the knots plus the 8× context dilution is exactly what this
preregistration tests; the plausible default is that the incumbent
scale contexts already capture most of it and H210 is killed. That is a
hypothesis to be killed or advanced by the protocol below, not an
expectation.

### Distinctness from closest priors and closed directions

- **H93** (decoder-derivable backward-adaptive Rice parameter,
  per-sample EMA scale tracking): causal and decoder-derived, no side
  information, and it sets a Rice parameter. H210 transmits future
  scale explicitly and changes only the entropy context key; the
  causal variant is a mandatory control below, so any H210 gain must
  beat causal scale tracking, not merely exist.
- **H132** (learned gain-envelope shape library, residual factored by
  one of 16 frozen envelope shapes with charged scale): H210 learns no
  shape library, factors/divides nothing, and transmits the actual
  per-leaf trajectory rather than a shape index.
- **H125** (tiny trained two-scale Laplace-mixture weight predictor
  from decoder-derivable features): no trained model, no mixture
  weights, features are encoder-transmitted, not decoder-derived.
- **H18/H21/H22** (per-leaf transmitted mixer-weight / adaptation-rate
  / context-granularity menus): those transmit one menu index per leaf
  selecting a global coding configuration. H210 transmits a
  time-varying per-sub-block quantity; no menu index is transmitted
  per leaf (configuration is selected globally on validation-87).
- **H194/H196/H197** (transmitted latent/histogram/HMM path, per
  wave364 summary) and **H209** (CRT split) / **H208** (parity split):
  no latent sequence model, no histogram, no value split, no coding
  order change; sample order and residual values are untouched.
- **Closed negatives** — pooled archive (closed at scale), standalone
  MLP, tiny GRU, CTW, companding, rotation: none is used. In
  particular this is not companding (no value is rescaled; the knots
  never enter reconstruction, only context selection) and not pooling
  (knots are per-leaf, inside the leaf, fully charged).
- Caveat: distinctness is title/keyword-level plus the nearest-prior
  analysis above; a body audit of nearest priors (at minimum H93,
  H125, H132, H194/H196/H197) is required before any future run, and a
  duplicate voids H210.

### Exact protocol (future run only, post-freeze)

Preconditions: form-2 sequence completed and freeze lifted by the
coordinator/Greg; corpus-449 manifest re-verified licence-clean before
any audio is read; incumbent predictor/entropy stack frozen and
recorded by commit SHA at run time; nearest-prior body audit done. If
any precondition fails, do not run.

1. **Lane definition (per leaf, independently decodable).** Predictor
   unchanged, producing residuals `r_0..r_{n-1}` per channel leaf as
   incumbent (no cross-channel model). Every leaf is eligible
   (eligibility must not depend on residual values, else it would be
   uncharged side info; the single exception is the knot-stream length
   cap in step 6, which is encoder-side fallback to selector=0 and
   therefore decoder-visible). Lane syntax, in order: (i) 1 selector
   bit; (ii) if selector=1, a knot stream: uint16 little-endian byte
   length prefix, then the arithmetic-coded knot sequence (step 2),
   flushed to a byte boundary; (iii) the residual stream coded by the
   incumbent entropy stack with context key `(incumbent context, b_i)`
   and flushed as incumbent. State resets at every leaf boundary;
   seek/independent decodability preserved (knots live inside the
   leaf). If the incumbent stack cannot accept an augmented context
   key, or a preceding side stream, without changing incumbent
   behaviour when selector=0, the lane is **not implementable as
   preregistered: stop**; do not substitute a different mechanism
   under this number.
2. **Knots (frozen definition, no per-knot search).** Sub-block length
   `L` from the menu in step 3; sub-block `j` covers samples
   `[jL, min((j+1)L, n))`, `S = ceil(n/L)` sub-blocks (deterministic
   from `n`, not transmitted). Encoder computes
   `MAD_j = (Σ|r_i|) / len_j` over the sub-block and
   `k_j = clamp(floor(4·log2(1 + MAD_j) + 0.5), 0, 104)`, in
   quarter-log2 units. The encoder must not optimise `k_j` against
   coded size; the MAD rule is the lane. (Float use is encoder-only:
   the decoder receives `k_j` as integers and never recomputes MAD, so
   float determinism cannot affect decoding.) Knot coding: `k_0` as a
   raw 7-bit value (0..104 < 128); each subsequent delta
   `Δ_j = k_j − k_{j−1}` as one symbol from a 34-symbol alphabet
   (`Δ ∈ [−16, 16]`, plus ESCAPE followed by raw 7-bit `k_j`),
   arithmetic-coded with online adaptive counts reset per leaf,
   initialised from the frozen train-244 prior (step 3).
3. **Bucket derivation (decoder, exact integer arithmetic).** Two
   frozen variants, one selected globally (step 4), never per leaf:
   (a) piecewise-constant: `k(i) = k_{floor(i/L)}`;
   (b) linear interpolation between sub-block centres
   `c_j = jL + (L−1)/2`, computed in doubled coordinates to stay
   integral: for `2i` between `2c_j` and `2c_{j+1}`,
   `k(i) = floor( ((2c_{j+1} − 2i)·k_j + (2i − 2c_j)·k_{j+1}) / (2L) )`;
   outside the end centres, the nearest knot is held constant.
   Bucket: `b_i = min(7, k(i) // 14)` via a frozen 105-entry lookup
   table indexed by `k(i) ∈ [0, 104]` — 8 buckets, each spanning
   3.5 log2 units of scale (14 quarter-log2 units; 8·14 = 112 > 104,
   so every bucket is reachable and the top bucket is not saturated
   by construction). Decoder arithmetic is integer-only and
   bit-identical across platforms; an incremental fixed-point
   accumulator per sub-block is permitted only if it reproduces the
   formula above exactly for every `i` (unit-tested).
4. **Frozen menu, training, selection.** Menu: `L ∈ {128, 256, 512}` ×
   {piecewise-constant, linear} = 6 configurations. Knot-delta priors
   (one per `L`, 34 counts each) fitted on corpus-449 **train-244
   only**: empirical delta frequencies `p_a` (ESCAPE frequency
   included) scaled to 128 pseudo-counts by largest remainder with a
   floor of 1: every count starts at 1 (34 total), the remaining 94
   are distributed as `floor(94·p_a)` plus one each to the largest
   fractional remainders of `94·p_a` (ties: lowest index), so counts
   sum to exactly 128 and none is below 1. Configuration
   selected on **validation-87 only**, by exact bytes, subject to the
   controls of step 5. Corpus **heldout-118 not read** (reserved for a
   separately preregistered confirmation if H210 advances); frozen
   **held-out-33 not read** until step 5 controls pass. Synthetic data
   permitted only for unit tests (roundtrip, bucket/interpolation
   boundaries, prior-rounding), never for training, selection, or
   gain. Record performer-disjointness of the split as found; if not
   disjoint, disclose it with any result.
5. **Controls/ablations (validation-87, before any held-out
   evaluation):** (i) incumbent exact size; (ii) causal-scale control:
   same `(context, b_i)` augmentation, but `b_i` derived decoder-side
   from the previous sub-block's decoded residuals using the same
   MAD→k→bucket formulas (first sub-block bucket = train-244 median
   bucket, frozen and recorded), no knot stream, selector bit still
   charged — isolates future information from mere scale context;
   (iii) constant-knot control: all knots equal to the leaf median
   `k`, transmitted with identical syntax and charged identically —
   isolates trajectory shape from leaf-level scale; (iv) shuffled-knot
   null control: the leaf's knot sequence permuted deterministically
   (Fisher–Yates driven by xorshift32 seeded with
   `leaf_index XOR 0x9E3779B9`, frozen) and transmitted with identical
   syntax, actual bytes charged, plus an equal-cost variant padded to
   the true lane's knot-stream length when shorter — must show no gain
   over (i), else the harness is buggy and the run stops; (v)
   random-knot null control: knots drawn i.i.d. from the train-244
   marginal knot distribution (same PRNG, seed XOR `0x85EBCA6B`),
   identical syntax/charging — must show no gain over (i); (vi)
   selected H210 lane; (vii) oracle diagnostic only: true knots with
   knot-stream cost charged as zero — an upper bound, never admitted,
   never gated, labelled diagnostic in any report. Proceed to step 6
   only if (vi) beats (i), (ii), (iii), and (iv) on validation-87
   exact bytes; otherwise record a validation kill and do not touch
   heldout-118 or held-out-33.
6. **Single held-out evaluation.** One exact-size evaluation on the
   frozen held-out-33 proxy, lane exact-admitted per leaf against the
   incumbent leaf. No re-runs with tweaked `L`/variant/contexts on
   held-out-33 (that would be held-out peeking); any variant is a new
   H number.
7. **Accounting (all side info charged).** Charged against the lane:
   every selector bit (as it lands in actual leaf byte length,
   including any byte-alignment padding it causes), the 2-byte knot
   length prefix, the full knot-stream payload, knot-stream flush
   padding, and the residual stream including its flush. Admission
   compares exact coded bytes per leaf: admit iff lane leaf bytes
   **<** incumbent leaf bytes (strict; tie rejects), so an admitted
   leaf saves ≥ 1 B by construction and a rejected leaf costs only
   its selector bit; verify this bound per file and report the worst
   file. If the knot payload would exceed 65,535 B the leaf falls
   back to selector=0 (charged as such). Frozen tables
   (3 × 34 prior counts = 102 B as uint8, plus the 105 B bucket
   table = 207 B total) disclosed separately, capped at
   32 KiB, with a secondary "table charged once per file" total
   reported alongside (primary gate is file bytes, as for the series).
   Decoder must reproduce every bucket and every residual from the
   selector, knot stream, residual stream, and frozen prior alone —
   no other side info.

### Gates

- **Kill:** held-out-33 saving ≤ **18,082 B** → H210 killed, no
  integration, result recorded with controls.
- **Advance:** saving ≥ **45,206 B** → advance to a separately
  preregistered confirmation (corpus heldout-118 design) and
  integration proposal; advance is not itself integration or landing.
- **Between:** undecided; no integration, no held-out re-run; revisit
  only under the conditions below.
- Validation kill (step 5) counts as a kill without a held-out reading.

### Decoder cost cap

Per sample added decoder work: one fixed-point accumulator add (linear
variant; zero for piecewise-constant), one 105-entry table lookup for the
bucket, one context-key OR — **≤ 2 MACs/sample** stated cap (expected
0 MACs + ≤ 3 integer ops), incumbent cost unchanged and excluded,
stated as such. Per sub-block: one slope division (linear variant),
amortised over `L ≥ 128` samples. Knot delta decoding is O(S) per
leaf. Memory: context-count state multiplies by the 8 buckets;
added decoder state capped at **8 MiB** — if the incumbent context
state makes the augmented state exceed the cap, the lane is
ineligible as preregistered (stop, do not shrink buckets post hoc).
Encoder: exact-size trial of incumbent + selected lane per leaf
(≈2× leaf encode; 6-configuration search only on validation-87),
consistent with extreme-effort encoding; decode cost is the binding
number.

### Failure modes / risks

Redundancy with incumbent local-max/ISSE scale contexts (most likely
kill cause; control (ii) shows whether future scale adds anything over
causal scale at all); 8× context dilution with per-leaf count reset,
worst on short leaves and rare buckets; knot overhead — at `L=128`
even ~3 bits/knot is 0.0029 B/sample before selector/prefix/flush,
material against a 0.05% advance gate; MAD is a frozen, possibly
suboptimal scale statistic (no per-knot search permitted, by design);
transients shorter than `L` are smeared across the sub-block, and
linear interpolation smears them further; silence/near-silence leaves
(`MAD_j = 0`, `k_j = 0`) waste knot bytes for a bucket the incumbent
already knows; 24-bit material shifts bucket occupancy vs 16-bit, so a
configuration selected on mixed validation may transfer poorly;
augmented context key may be unimplementable in the incumbent stack
without perturbing selector=0 behaviour (stop rule in step 1); any
apparent gain may be leaf-level scale (control (iii)) or generic
context-splitting luck (controls (iv)/(v)) rather than trajectory
information, in which case H210 as hypothesised is falsified even if
bytes improve.

### Falsification / kill criteria (summary)

H210 is falsified/killed if any of: validation-87 selected lane fails
to beat incumbent, causal-scale, constant-knot, or shuffled-knot
controls; shuffled/random null controls show a gain (harness bug, run
stops); held-out-33 saving ≤ 18,082 B; exactness/roundtrip fails;
decoder cap (≤ 2 MACs/sample, ≤ 8 MiB added state) is exceeded; or the
lane proves unimplementable as specified. No criterion may be relaxed
after seeing validation or held-out numbers.

### Exactness checks (future run)

Bit-exact PCM roundtrip (SHA-256) on every evaluated file; crafted
cases: leaf length 1, leaf shorter than `L`, all-zero leaf, single
full-scale impulse in silence, maximum-magnitude residuals of both
signs, 16-bit and 24-bit extremes, knot delta exactly ±16 and ±17
(ESCAPE boundary), `k_j` at clamps 0 and 104; decoder state-reset/seek
test at leaf boundaries; bucket derivation verified exhaustive over
`k ∈ [0, 104]` and interpolation verified against the closed formula
for all positions in a sub-block at each menu `L`.

### Revisit conditions

If killed: revisit only if (a) the incumbent entropy stack loses or
materially changes its scale contexts, (b) leaf length grows enough
that knot overhead and context dilution shrink materially (a G3-class
change, Greg's decision), or (c) a different transmitted quantity
(e.g. scale of a specific cascade stage rather than final residual)
is preregistered under a new H number. No silent re-runs.
