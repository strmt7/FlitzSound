# Pooled archive: many songs, one shared model

Status (2026-12-23, wave-45 banner, reaffirmed wave 47/48/49/50/51/52/53/54/55/57/58/59/60/61/62/63/64/65/66/67/68/69/70/71/72/73/74/75/76/77/78/79/80/81/82/83/84/85/86/87/88/89/90/91/92/93/94/95/96/97/98/99/100/101/102/103/104/105/106/107/108/109/110/111/112/113/114/115 incl. condition (c) closure): closed negative at
excerpt scale, charged negative through N=141 (see the
N=50-141 scaling verdict below); revisit only as carrier
for a passing asset or on same-album/full-track
evidence (excerpt same-album charged-negative;
full-track same-album unmeasured). Design/
workflow sections below are retained as the carrier
contract, not a live queue item.

Owner direction (2026-12-16): pooling many songs should compress
better and better as the pool grows. Deleting songs from a pool means
uncompressing the pool and recompressing the remaining songs, at a
slightly worse overall ratio. This document is the design, the
workflow contract, and the first measured scaling numbers. It builds
on docs/LIBRARY_MODEL.md; where that document measured held-out
generalization, a pool is different in one decisive way: **the shared
model is trained on the pooled songs themselves**. Memorization is
not cheating here — it is the mechanism — provided every model,
template and dictionary byte is charged to the pool total.

## Why a pool can win where held-out library models did not

LIBRARY_MODEL.md prototypes 1–3 measured a model trained on *other*
tracks predicting a held-out track: shared tables 0.00%, small MLP
worse, exact history 0 hits. A pool archive instead stores:

- one shared model/templates/dictionary, charged once;
- each track encoded *against that shared state*, which was derived
  from all pooled tracks including itself.

As the pool grows, the shared state's cost per track falls as 1/N,
and the state can afford to grow (more templates, larger tables,
more experts) while still amortizing. The open empirical question is
the shape of that curve: how much per-track saving the shared state
buys at N = 1, 5, 10, 25, same-artist vs cross-artist, with all
bytes charged. That is what the probe below measures, on a proxy
residual representation, before any format commitment.

## Pool format (core profile design, not implemented in core; container prototype below;
pool profile mode TBD, not method-3 mode 3)

A pool is a single archive file (working extension `.flpool`),
containing:

1. **Pool header**: magic, format version, pool ID (random 128-bit),
   creation/modification counters, codec version.
2. **Shared state block(s)**, each with type, length, CRC-32C and
   SHA-256:
   - context/correction tables trained on the pool;
   - pattern/template library (clustered residual/waveform
     templates, component templates);
   - small integer AI model(s) (quantized, deterministic decode,
     per docs/NEURAL.md rules);
   - deduplicated artwork/tags.
   Shared state is versioned; a track records the exact shared-state
   hash it was encoded against, and the decoder refuses a mismatch
   rather than decoding wrong.
3. **Track index**: per track — ID, tags, duration, rate/channels/
   bits, canonical PCM SHA-256, offset/length of its payload,
   standalone size (for admission accounting), profile flag
   (pool-encoded or stored standalone inside the pool).
4. **Track payloads**: `.fls`-frame-structured payloads that may
   reference shared state (template IDs, table/model version).
   Frames remain independently decodable given the shared state, so
   seek within a track never requires decoding other tracks.
5. **Footer**: index offset/length, whole-archive SHA-256 over
   header+shared state+index (payloads carry their own CRC/SHA).

Integrity rules inherit the codec's: CRC-32C per frame, SHA-256 of
canonical PCM per track, fail closed on any mismatch, bounded
allocations before trusting any length, verify-by-readback on every
write of the archive.

## Exact-size admission and standalone fallback

- A track is pool-encoded only if its complete charged size —
  payload plus its share of shared-state growth — is strictly
  smaller than standalone `.fls`. Otherwise it is stored standalone
  inside the pool (still one file to manage) or left outside.
- Any track can be exported to standalone `.fls`/FLAC/WAV losslessly
  at any time. The pool never traps the user; it is an archival
  profile, and the player labels it as such.
- If shared state is corrupt or missing, pool-encoded tracks refuse
  to decode (fail closed); standalone-stored tracks still play.

## Add / remove / recompress workflow

- **Add**: decode-check the new track, retrain/extend shared state
  on the enlarged pool, re-encode affected tracks, admit per track
  by exact size, write new archive to a temporary file,
  verify-by-readback (every track's PCM SHA-256), then atomically
  replace. The old archive is kept until verification passes.
- **Remove** (owner-specified semantics): uncompress the pool,
  drop the deleted songs, recompress the remaining pool from
  scratch — shared state is retrained on the remaining songs only,
  so no trace of deleted material remains in templates/model, and
  the ratio is expected to worsen slightly because the shared state
  amortizes over fewer tracks and loses the deleted songs'
  contribution to the pattern library. Same verify-then-replace
  atomicity. This is also the privacy-correct deletion: a model
  trained on deleted songs is itself deleted.
- **Recompress/upgrade**: same path as remove with no deletions —
  used when the codec/model improves. Admitted only if the new
  archive is strictly smaller (or the user forces it).
- Cost honesty: add/remove is O(pool) work. The UI must show
  estimated time, run in background, and never block playback of
  the existing archive. Incremental shared-state updates are an
  optimization only if they preserve exact-size admission and
  deletion semantics; a lazy "tombstone" that keeps deleted-song
  templates is explicitly not the semantics.

## Measured scaling probe (2026-12-16)

`tools/pool_probe.py`: proxy residuals (mid/side, fixed order-2
predictor, zigzag byte planes — deliberately crude, weak-baseline
caveat from LIBRARY_MODEL.md applies in full; percentages do not
transfer to the real codec). Mechanisms, all bytes charged:

- **standalone**: zstd -3 per track;
- **pool-dict**: 32 KB zstd dictionary trained on the pool itself,
  charged once, each track compressed with it;
- **pool-concat**: residuals concatenated into one zstd stream with
  a long window — the true-pool upper-bound shape, where deleting
  a track necessarily means recompressing the pool.

Pools are 20 s excerpts: same-artist = Loyalty Freak (only 17
excerpts exist in the corpus, so same-artist 25 is reported at 17),
cross-artist = stride sample of extra3+extra4.

| pool | N | standalone | pool-dict (32 KB charged) | pool-concat |
|---|---:|---:|---:|---:|
| same-artist | 1 | 2,782,740 | 2,818,556 (+1.287%) | 2,782,728 (−0.000%) |
| same-artist | 5 | 13,262,146 | 13,314,690 (+0.396%) | 13,262,458 (+0.002%) |
| same-artist | 10 | 27,511,005 | 27,585,009 (+0.269%) | 27,508,911 (−0.008%) |
| same-artist | 17 (max available) | 46,871,307 | 46,964,829 (+0.200%) | 46,870,069 (−0.003%) |
| cross-artist | 5 | 14,256,189 | 14,295,209 (+0.274%) | 14,256,480 (+0.002%) |
| cross-artist | 10 | 33,731,003 | 33,793,244 (+0.185%) | 33,747,138 (+0.048%) |
| cross-artist | 25 | 80,876,099 | 81,009,685 (+0.165%) | 80,898,274 (+0.027%) |
| cross, delete 5 → recompress 20 | 20 | 66,629,940 | 66,751,190 (+0.182%) | 66,653,995 (+0.036%) |

## Reading of the probe

Negative for byte-level sharing, plainly: a shared zstd dictionary
trained on the pool itself loses at every pool size (the +1.287% at
N=1 amortizes to +0.165% at N=25 cross-artist — the amortization
curve Greg predicted is visible in the *penalty* shrinking, but it
never crosses zero), and concatenation with a long window is
neutral same-artist (−0.003…−0.008%) and slightly negative
cross-artist. Deleting 5 of 25 and recompressing behaves as
specified (ratio worsens slightly: concat +0.027% → +0.036% vs
standalone), but there is no pool gain to lose yet.

Interpretation: rendered mixes share essentially no exact byte
structure across tracks (consistent with LIBRARY_MODEL.md prototype
3: zero exact history hits), so a pool cannot win by byte
dictionary/history. If pooling wins, it must win through shared
*statistical* state — pool-trained context/correction tables,
component/template references with fuzzy matching, small AI
models — where the shared state is a model of the pool, not a
copy of its bytes. Those mechanisms were prototyped
and measured below (shared delta tables, warm-start:
negative through N=141); this document's format/workflow
design is retained as the carrier contract for a future
asset that first shows a charged, exact-size win against
standalone `.fls`. Until then, exact-size admission would
store every track standalone inside the pool, and no pool ratio
claim is made.

## Pooled archive v1 prototype: shared statistical state (2026-12-17)

Implemented and measured, per docs/PLAN.md item 3. Two shared-state
families, a container, and the full workflow contract:

- `tools/pool_archive_v1.cpp` — measurement engine. Shared state =
  one int8 logit-delta table applied as an extra odds-scaling stage
  after the shipped method-3 enhanced (+cross-channel on stream 1)
  probabilities, trained on the pool itself with shrinkage toward
  zero delta (hierarchical shrinkage toward the shipped generic
  tables, which stay underneath). Pool signalling design: the
  pool profile (mode TBD, not method-3 mode 3; refused
  standalone) means "enhanced(+cross) + pool
  delta" inside a pool archive, so exact per-leaf admission against
  every standalone method costs zero extra header bits.
- `tools/pool_warmstart.cpp` — second family: pool-trained initial
  adaptive state (context probabilities, ICM count-state counts,
  ISSE weights; 13,360 B charged), screened against a generic warm
  state that could ship decoder-known at zero marginal bytes.
- `tools/pool_container.py` — `.flpool` v1 container: 64 B header,
  shared-state block (96 B header + table, SHA-256 + CRC-32C,
  training-manifest SHA-256), payloads, index (80 B + name per
  track, payload SHA-256/CRC-32C, shared-state pin, profile flag),
  64 B footer with whole-archive SHA-256. Write = build, verify by
  readback, atomic replace. Standalone payloads export
  byte-identically; pool-profile (mode TBD, not method-3
  mode 3) payloads are stored opaquely and standalone export
  is refused until the core decodes the pool profile — no pretend export. (Terminology,
  2026-12-22: this profile was formerly labelled with the mode
  number since shipped as method-3 mode 3, the probability
  bundle / mlp48 union in docs/FORMAT.md; no mode number is
  allocated to the pool profile, and a new allocation is
  required before any core work.) Removal refuses the old
  shared state and requires a table retrained on exactly the remaining tracks
  (manifest hash checked) or no shared state: delete = rebuild,
  no tombstones. Self-test on real `.fls` payloads passes
  (5 tracks + 12,288 B table: archive 1,919,673 B, overhead
  13,084 B; corruption and wrong-pin refusal exercised).

Population and accounting: effort-5 residual dumps, all leaves
uncapped, 3 s crops of the 78 licence-verified extra3+extra4
excerpts — the same population as the enhanced+cross integration.
The standalone baseline is the current shipped model replicated
exactly; replication check on the frozen split reproduces the
published numbers (held-out 33 tracks, 11,096,073 residuals,
previous model 10.1517 bits/residual, enhanced −0.314%,
enhanced+cross −0.467%, cross vs enhanced −0.154%). Entropy
accounting: ideal arithmetic bits + exact method headers;
predictor/frame/tag bytes are identical pool vs standalone and
excluded. Table bytes and full container overhead are charged
once, with no credit for per-file standalone headers the pool
replaces (conservative against pooling). Percentages below are
saving vs standalone entropy bits; positive = smaller. 3 s crops
overstate the charge vs full tracks by the duration ratio, so
20 s / 210 s projections (gross % held constant, overhead fixed)
are given where they matter and labelled projections. Same-artist
pool = Loyalty Freak Music (14 excerpts in these dumps, nested
prefixes; same performer, not same album). Cross pool =
performer round-robin over all 15 performers, nested prefixes
(25 = 2 tracks × 10 performers + 1 × 5). Pre-committed grid, all
cells reported: keys K1 (p32×plane24×self2, 1,536 cells), K2
(K1×local-max8, 12,288, headline), K3 (K2×stream2, 24,576), K5
(p64×plane24×self2×lm8, 24,576); K2 alpha sweep 10/100/1000/
10000, other keys alpha=100; hierarchical K1-parent/K2-child
stored as one K2 table. Gate: LOO must beat the other-artist
control at equal training size and survive charging; 0.1% to
continue, 0.25% to integrate (docs/PLAN.md).

### Pool-size curve, in-pool (archive accounting)

Trained on the pool itself, exact per-leaf admission, table +
container charged. Gross = before charging.

| pool | N | standalone (B) | K1 gross | K1 charged | K2 gross | K2 charged |
|---|---:|---:|---:|---:|---:|---:|
| same-artist | 1 | 310,976 | +0.0474% | −0.5569% | +0.0681% | −3.9936% |
| same-artist | 5 | 1,520,138 | +0.0238% | −0.1316% | +0.0450% | −0.8177% |
| same-artist | 10 | 3,086,200 | +0.0186% | −0.0807% | +0.0345% | −0.4131% |
| same-artist | 14 (max) | 4,256,262 | +0.0145% | −0.0690% | +0.0260% | −0.3101% |
| cross-artist | 1 | 217,135 | +0.0349% | −0.8254% | +0.0519% | −5.7602% |
| cross-artist | 5 | 1,619,775 | +0.0254% | −0.1197% | +0.0394% | −0.7695% |
| cross-artist | 10 | 5,270,188 | +0.0162% | −0.0397% | +0.0265% | −0.2334% |
| cross-artist | 25 | 12,253,650 | +0.0121% | −0.0264% | +0.0212% | −0.1051% |

The amortization curve Greg predicted is visible in the *penalty*
shrinking with N, but gross saving also shrinks with N
(memorization dilutes, the pooled distribution broadens), so the
charged total never crosses zero at 3 s. Exact-size admission
therefore stores every track standalone inside the pool at every
measured size — the fallback working as designed, and no pool
ratio claim. Duration projection at cross25 K2: +0.0022% at 20 s
excerpts, +0.0194% at 210 s tracks, in-pool gross held constant.
Variant detail at the largest pools (gross/charged, 3 s):
same14 K2 alpha 10/100/1000/10000 = +0.0308/+0.0260/+0.0204/
+0.0148% gross; K3 +0.0344%, K5 +0.0312%, hierarchical +0.0221%
— finer keys memorize more in-pool, hierarchical shrinkage does
not beat plain K2 alpha=100. cross25: K2 alpha sweep +0.0247/
+0.0212/+0.0168/+0.0118%, K3 +0.0283%, K5 +0.0249%,
hierarchical +0.0187%. Leaf wins at cross25 K2: 232/260 leaves
admit the pool profile; the gain is broad and tiny, not concentrated.

### Leave-one-track-out vs other-artist control

Headline K2 alpha=100, gross saving on the held track. Control =
equal-size training set from other performers (deterministic
stride); generic = all 77 other tracks (maximum training size).

| pool | LOO | control | generic | LOO > control tracks |
|---|---:|---:|---:|---:|
| same10 | +0.0014% | +0.0033% | +0.0099% | 1/10 |
| same14 | +0.0024% | +0.0061% | +0.0088% | 6/14 |
| cross10 | +0.0056% | +0.0062% | +0.0067% | 6/10 |
| cross25 | +0.0090% | +0.0056% | +0.0073% | 17/25 |

Same-artist pooling does not beat the other-artist control at
either size; training-set size (generic) dominates specificity.
Only cross25 LOO beats both control and generic, by +0.0034 pp
over control — an order of magnitude below the 0.1% continue
gate. Charged at 3 s every LOO cell is negative (cross25 K2
−0.1173%); projected to 210 s tracks cross25 LOO charged saving
is +0.0072%. Other variants do not change the reading: K3 LOO
same14/cross25 +0.0027/+0.0081% vs control +0.0050/+0.0055%;
K2 alpha=10000 (strongest shrinkage) same14 +0.0033% vs control
+0.0025%, cross25 +0.0054% vs +0.0047%. The generic column is
itself a small finding: a delta table trained on 77 tracks saves
+0.005–0.011% LOO over the shipped tables, i.e. the shipped
tables are slightly stale relative to this corpus — a generic
retrain lane as the corpus grows, not a pool result.

### Warm-start shared state (screen, gate not met)

Generic warm (train-split initial state) gross: same14 +0.0113%,
cross25 +0.0068%. Pool warm alpha=10000 toward generic: same14
+0.0114% (increment +0.0001 pp), cross25 +0.0060% (increment
−0.0008 pp). Charged (13,360 B state + container) both pools are
negative at 3 s (−0.35%/−0.13%). The pre-committed screen gate
(pool increment ≥0.02% or generic ≥0.05%) is not met, so LOO was
not run; `pool_warmstart loo` remains for revisit. Warm-start is
not the missing pool mechanism either, and generic warm alone is
below any integration gate.

### Delete = rebuild

Cross25 → delete 5 → recompress remaining 20 from scratch:
K2 table SHA-256 changes (c9b2649e… → 75b8a14d…; retrained on
the remaining 20 only), in-pool gross +0.0212% → +0.0220% per
remaining track, charged −0.1051% → −0.1263% (shared state
amortizes over fewer tracks, as specified), LOO gross +0.0090%
→ +0.0071% vs control +0.0057%. Same14 → delete 4 → 10 is the
curve point above. Container-level deletion additionally refuses
the old table by manifest hash (self-test), so no deleted-song
material survives in the model.

### Verdict and revisit

Pooled archive v1 exists as a working prototype — container,
exact admission with standalone fallback, delete=rebuild with
privacy-correct retraining, shared tables charged — and its
measured verdict is negative for integration: shared delta
tables and warm-start state each save ~0.01–0.03% gross in-pool
and ≤0.009% leave-one-out, control-matched same-artist, charged
negative at excerpt scale and ~+0.007% projected at full-track
scale for the best cell. That is below the 0.1% continue gate;
the pool profile (mode TBD, not method-3 mode 3) is not
integrated into the core, no pool ratio is claimed,
and exact admission correctly keeps tracks standalone. This
closes delta-table and warm-start shared state *at this corpus
scale*, not pooling: revisit when (a) pools reach N=50–100 full
tracks (corpus round 6 already adds 22 performers; full-track
dumps, not 3 s crops), (b) a same-album pool exists in the corpus
(current same-artist pool mixes albums/genres), (c) delta+warm
combined is measured exactly rather than assumed additive, or
(d) a template/component/classifier asset passes its own gate
and needs the pool container as its carrier. The container and
admission machinery stand ready for whichever asset first shows
a charged, control-beating win. (Superseded 2026-12-18/22: revisit conditions (a) and
(b) were measured in the scaling section below and closed
negative; condition (c) delta+warm combined is also closed
as a standalone lane -- it may only be measured as part of
a carrier or same-album/full-track revisit under (d). Carrier/full-track
is the only open revisit path, per the banner at the top
of this document.)

## Scaling to N = 50–141, same-album/artist, hierarchy (2026-12-18)

The v1 verdict above left revisit conditions (a) pools of
N = 50–100 and (b) a same-album pool. Both are now measured, on
the largest population the corpus supports:
`tools/pool_scaling.cpp` (exact shipped-model replication reused
from v1; rows grouped losslessly by leaf/probability/bit/context
with counts, so evaluation is still exact per-leaf admission, not
an approximation), `tools/pool_scaling_meta.py` (performer/album
from the licence manifests; album = manifest source item),
`tools/pool_scaling_report.py` (tables, paired differences,
cluster-bootstrap intervals). Population: all 141
licence-verified manifest tracks with effort-5 residual dumps
(extra..extra6, one dump generation, 3 s crops, 55 performers,
43.3M residuals, 50.67 MB standalone entropy). This population is
more diverse than v1's extra3+extra4 (speech, historical,
24-bit/high-rate material included) and the dumps use larger
frames, so gross percentages are **not** comparable to v1's —
only the shape of the curve and the control contrasts carry
over. The grid was pre-committed in the tool header before
measuring this population; all cells are in the JSON output.
Primary charging is v1's raw table bytes + full container
overhead. Secondary charging entropy-codes the table with an
exact adaptive order-0 arithmetic coder (decoder-known counts,
round-trip verified in-tool on every table): a K2 table stores
in 3,253 B at N = 25 growing to 4,936 B at N = 141 (alpha=1000;
alpha=100: 5,195 → 7,051 B; hierarchical tables are *less*
compressible, 8,445 B at N = 100). Coded charging is reported
separately and never mixed with raw.

### In-pool curve: gross falls faster than amortization

Performer round-robin nested prefixes, exact admission, saving
vs standalone (positive = smaller), 3 s crops:

| N | standalone | K1-a1000 gross/charged-raw | K2-a100 gross | K2-a1000 gross/charged-raw/charged-coded | hier-K1+K2 gross |
|---:|---:|---:|---:|---:|---:|
| 1 | 0.36 MB | +0.0536%/−0.4633% | +0.0755% | +0.0609%/−3.4349%/−0.3029% | +0.0710% |
| 5 | 2.38 MB | +0.0811%/−0.0160% | +0.1080% | +0.0987%/−0.4509%/−0.0206% | +0.1034% |
| 10 | 3.93 MB | +0.0541%/−0.0192% | +0.0730% | +0.0658%/−0.2813%/−0.0292% | +0.0694% |
| 25 | 10.71 MB | +0.0368%/−0.0064% | +0.0612% | +0.0508%/−0.0929%/−0.0085% | +0.0573% |
| 50 | 19.73 MB | +0.0285%/−0.0095% | +0.0547% | +0.0443%/−0.0482%/−0.0077% | +0.0503% |
| 75 | 27.05 MB | +0.0214%/−0.0169% | +0.0423% | +0.0343%/−0.0438%/−0.0150% | +0.0388% |
| 100 | 36.16 MB | +0.0176%/−0.0191% | +0.0359% | +0.0292%/−0.0373%/−0.0165% | +0.0329% |
| 141 | 50.67 MB | +0.0144%/−0.0218% | +0.0287% | +0.0238%/−0.0336%/−0.0191% | +0.0265% |

Two hash-shuffled composition replicates agree closely
(K2-a1000 gross +0.0437%/+0.0374% at N = 50, +0.0292%/+0.0291%
at N = 100), so the curve is not one ordering's accident.
Reading: the amortization Greg predicted is visible in the
*penalty* shrinking (K2-a1000 charged-raw −0.45% at N = 5 →
−0.034% at N = 141), but gross saving shrinks with N at almost
the same rate — memorization dilutes and the pooled distribution
broadens — so charged saving at 3 s never crosses zero at any
N up to 141, raw or coded. The closest approach is coded
charging at N = 25–50 (−0.008%); beyond that the coded table
itself grows with pool diversity while gross keeps falling.
Smaller alpha always wins in-pool (memorization: K2-a10 >
a100 > a1000 > a10000 > a100000 at every N) and key hierarchy
sits between a100 and a1000 gross while storing worse; neither
changes the sign. Forced-mode (no per-leaf clipping) gross is
0.003–0.006 pp below admitted, leaf wins 735/959 at N = 100:
admission uplift is real but small.

Duration is the one lever that flips the sign, as a labelled
projection (gross % held constant, overhead fixed): K2-a1000
break-even duration is ≈6–7 s raw / ≈3.5–5 s coded at
N = 25–141, and projected charged saving at 210 s full tracks
is +0.043% (N = 50), +0.028% (N = 100), +0.023% (N = 141) raw,
essentially the same coded. That projection is not a
measurement — a table trained on full tracks sees ~70× the data
per cell and per-track adaptation runs longer, either of which
can move gross — and even taken at face value it is below the
0.1% continue gate. Exact-size admission at excerpt scale
still stores every track standalone; at full-track scale it
would admit the pool table *if* the projection held, for a
~0.03% archive saving.

### Same-artist and same-album pools (in-pool)

Same-artist pools (performers with ≥5 tracks, K2-a1000 gross):
Komiku (6) +0.0577%, Chris Zabriskie (7) +0.0465%,
Soft and Furious (7) +0.0446%, Monplaisir (10) +0.0442%,
Jesse Spillane (6) +0.0375%, Josh Woodward (5) +0.0371%,
Cullah (7) +0.0359%, Kimiko Ishizaka (9) +0.0333%, Czech
National Symphony (Musopen, 5) +0.0278%, Loyalty Freak (17)
+0.0195%. Charged-raw at 3 s is negative for all (−0.18% to
−0.83%); the largest same-artist pool has the *smallest* gross,
the same dilution as the cross-artist curve. Same-album
aggregate (25 single-performer albums with ≥3 tracks, 80
tracks, each album charged its own table+container):
K2-a100 gross +0.0600%, K2-a1000 +0.0446%, hier +0.0508%,
K1-a1000 +0.0284%; charged-raw −1.08%/−1.09%/−1.09%/−0.16%,
charged-coded −0.22%/−0.14%/−0.43%/−0.07%. Per-album
K2-a1000 gross ranges +0.021% to +0.111% (median +0.043%).
Album pools memorize more per track than cross pools of the
same size but amortize over 3–4 tracks, so charging is far
worse; only the small K1 table is within sight of break-even,
and only under duration projection.

### Leave-one-out vs other-artist control

Gross saving on held tracks; control = equal-size other-artist
training set (deterministic hash sample), generic = all 140
other tracks. Paired loo−control with performer-cluster
bootstrap 95% intervals (album-cluster for same-album):

| slice | variant | loo | control | generic | paired loo−control |
|---|---|---:|---:|---:|---:|
| cross50 | K2-a100 | +0.0059% | +0.0081% | +0.0115% | −0.0022 pp [−0.0039, −0.0006], 18/50 |
| cross50 | hier-K1+K2 | +0.0062% | +0.0077% | +0.0114% | −0.0015 pp [−0.0033, +0.0007], 17/50 |
| cross100 | K2-a100 | +0.0128% | +0.0113% | +0.0121% | +0.0015 pp [+0.0002, +0.0031], 55/100 |
| cross100 | K2-a1000 | +0.0110% | +0.0096% | +0.0103% | +0.0014 pp [+0.0003, +0.0026], 55/100 |
| cross100 | hier-K1+K2 | +0.0125% | +0.0110% | +0.0115% | +0.0015 pp [+0.0004, +0.0028], 59/100 |
| same-artist (87 held) | K2-a100 | +0.0158% | +0.0070% | +0.0129% | +0.0088 pp [+0.0007, +0.0186], 53/87 |
| same-artist | hier generic+artist child a1000 | +0.0150% | +0.0074% | — | +0.0076 pp [+0.0011, +0.0164], 53/87 |
| same-album (80 held) | K2-a100 | +0.0136% | +0.0038% other | +0.0136% | +0.0097 pp [+0.0037, +0.0164], 48/80 |
| same-album | hier generic+album child a1000 | +0.0134% | +0.0058% other | — | +0.0075 pp [+0.0023, +0.0132], 48/80 |

Same-album against the stricter same-artist/different-album
control (67/80 held tracks where that control exists, subset
denominator): K2-a100 loo +0.0120% vs control-artist +0.0088%
vs control-other +0.0042% vs generic +0.0141%; paired
loo−control-artist +0.0032 pp, 34/67 tracks. Alpha=100 is the
LOO optimum in every slice (a1000/a10000/a100000 monotone
worse; K1-a1000 worse than K2-a100), so shrinkage tuning is
not hiding a larger effect. Hierarchical shrinkage — key
hierarchy in-pool and LOO, population hierarchy
generic-parent + artist/album child — never beats the best
plain alpha in its slice; it matches it at best and stores
worse. Concentration is high: the top 5 held tracks contribute
26–31% of LOO saving in each slice (Kimiko Ishizaka piano
dominates artist/album; one historical track is 12% of
cross100), so these means rest on a few favourable slices.

### Verdict at N = 50–141

Specificity is now measurable where v1 could not see it —
same-album and same-artist training genuinely beats equal-size
other-artist training (+0.003 to +0.010 pp paired, intervals
excluding zero), and cross100 pool training beats its control
by +0.0015 pp — but every number is one to two orders of
magnitude below the 0.1% continue gate, generic training on
all other tracks matches or beats pool training in the cross
and album slices, and charged saving at excerpt scale is
negative at every pool size up to the whole 141-track population measured.
The scaling curve answers Greg's question directly for this
asset: pooling more songs does not make the shared delta table
win, because gross memorization dilutes as fast as the table
amortizes; the curve's charged optimum is a broad, shallow
minimum around N = 25–50 under coded charging, still negative
at 3 s and only ≈+0.03–0.04% projected at full-track
duration. The pool profile (mode TBD, not method-3 mode 3)
stays unintegrated, no pool ratio is claimed,
and exact admission correctly keeps tracks standalone. This
closes delta-table shared state at corpus scale generally, not
just at N ≤ 25. What remains open is unchanged in kind: a
template/component/classifier asset with a materially larger
gross effect, or a full-track-dump measurement to replace the
duration projection with a number (expected ≈+0.03% if it
holds — a rider on a pool container that exists for another
reason, never a headline). The generic column (+0.012% LOO at
cross100 over the shipped tables) again says the shipped
tables are slightly stale on this corpus; that is a generic
retrain lane, not a pool result.

## What would make this real

1. A shared-state asset that beats the other-artist control
   leave-one-out by ≥0.1% charged — delta tables (now measured
   to N = 141, same-album/artist, hierarchical, coded-table
   charging) and warm-start do not; template/component/
   classifier assets remain candidates if they pass their own
   gates (docs/LIBRARY_MODEL.md).
2. Full-track (not 3 s crop) pool measurement before claiming
   any amortization curve; the duration projection above
   (≈+0.03% at N = 100, 210 s) is not a measurement.
3. Core pool-profile decode (mode TBD, not method-3 mode 3;
   new mode allocation required first) + standalone export
   (decode + re-encode)
   only after (1); decode-cost measurement on phone-class
   hardware, or the pool is labelled archival-only.
