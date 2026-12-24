# Library-level compression: shared model, dictionary and history

> Status (2026-12-24, reaffirmed wave111 (prev. wave110), docs/WAVE111_AUDIT.md): library/pool/component mechanisms below are measured negative at excerpt scale (pool charged negative through N=141, docs/POOL.md; component templates/VQ/NMF negative). Revisit only as carrier for a passing asset or on same-album/full-track evidence (excerpt same-album already charged-negative; full-track same-album unmeasured). Bar-template (kind 7) + B12 section-copy lanes shipped e>=8 exact-admission; B12 is the exception: Komiku crop -9.159% only, full-track measurement owed, population/effort/gate not pre-registered, no full-track ratio claimed, no queue position until pre-registered (docs/PLAN.md item 7). Owner-direction framing below is historical; library pack/profile/player UI below is design retained as carrier contract, not implemented; M1.5 closed negative.

Owner direction (2026-12-14): do not stop at per-track compression.
Compress the whole music library with a small local AI model, in the
spirit of the experimental shared-model/dictionary work in FlitzFS and
FlitzZip. A model that has learned *this* library — its artists,
recording chains, genres, mastering and dither fingerprints, repeated
choruses, loops, intros and silence — can predict residuals better
than any per-track codec that starts from zero on every file. The
model is stored once and amortized over the whole library, so savings
that are impossible per file become possible per library.

This document is the design and the measurement contract. Nothing here
is a claim until measured under docs/BENCHMARKS.md rules, with the
model/dictionary bytes charged to the total.

## Why this can beat per-track limits

Per-track lossless codecs (FLAC, TAK, Monkey's, OptimFROG, and
FlitzSound's own core) are bounded by the conditional entropy of one
track given only itself. A library model conditions on far more:

- **Same artist/album/session:** identical microphones, room, console,
  mastering chain and dither/noise-shaping fingerprint across tracks.
  The residual distribution is measurably narrower once the model
  knows the chain.
- **Repeated material:** choruses, loops, samples, intros/outros,
  applause, silence and even whole near-duplicate takes recur within
  and across tracks. History references (FlitzZip) and coherence
  sketches (FlitzFS) find them; a per-track codec cannot reference
  another file at all.
- **Genre/instrument priors:** a model fine-tuned on the library
  predicts piano, strings or distorted guitar residuals with sharper
  context probabilities than a generic model. Published evidence:
  a generalist neural model merely matches FLAC-8 on unseen music,
  while a per-dataset model was ~6.5% smaller (see docs/CODEC.md).
  A personal library is the extreme per-dataset case.
- **Metadata/artwork deduplication:** identical cover art, tags and
  embedded lyrics stored once (small, but free).

Amortization arithmetic: a 5 MB model over a 100-track library
(~3 GB FLAC) breaks even at 0.17% saving; over 10,000 tracks at
0.002%. Model size is therefore not the constraint it is for
single-file neural codecs — decode speed, determinism and honest
held-out measurement are.

## Architecture: three layers, exact-size admission

1. **Standalone track (always available).** Current `.fls`:
   independently decodable, seekable, shareable. This is the fallback
   and the export format; library compression never traps the user.
2. **Library pack (`.fls` library profile).** Tracks encoded
   against a shared, versioned **library model pack** stored once:
   - shared residual-context probability tables / small integer
     neural context model, fine-tuned locally on the library;
   - shared dictionary and cross-track history references for
     repeated sections (exact-match and near-duplicate via sketches);
   - deduplicated artwork/tags.
   Each track header records the model pack ID and SHA-256; the
   decoder refuses a mismatched pack rather than decoding wrong.
3. **Exact-size admission (inherited Flitz discipline).** A track is
   stored in library form only if its complete charged size —
   including its share of model/dictionary growth — is strictly
   smaller than standalone. Otherwise it stays standalone. Losing
   candidates are retained in benchmark receipts, never silently
   dropped.

## The small local AI model

- **Trained locally, never uploaded.** Training runs on the user's
  machine (GPU-accelerated search/training per docs/GPU.md; CPU
  fallback complete). The model can memorize library content, so it
  is treated as private user data: local only, exportable only by
  explicit user action, deletable with the library.
- **Integer-only deterministic inference.** The normative decode path
  stays integer (AGENTS.md): quantized weights, fixed-point
  activations, specified rounding. The same pack decodes bit-exactly
  on Windows, Android, CPU and GPU. Floating-point training may
  propose weights; only the quantized integer model is stored.
- **Small by design.** Target ≤ 8 MB pack (context tables + quantized
  delta over a shipped generic prior, LoRA-style), so it fits phone
  storage and syncs cheaply. Size is a measured tradeoff, not a goal:
  admission accounting decides.
- **Context model, not waveform generator.** The model predicts
  residual symbol probabilities (sign/magnitude/bitplane contexts,
  conditioned on predictor state, channel, local energy, and
  track/album embedding) for the existing arithmetic coder. It does
  not replace the LPC/NLMS predictors; it sharpens the entropy coding
  of their residuals, which is where the remaining bits are.
- **Seekability preserved.** Model state resets at frame boundaries
  exactly like predictor history; seeking never requires decoding
  earlier tracks. Cross-track references are resolved through the
  pack index, bounded and CRC/SHA-256 verified like everything else.
- **Versioning.** Pack format versioned; old packs remain decodable
  or are transcoded with verify-by-readback. Adding tracks may
  retrain/extend the pack; tracks pin the pack version they were
  encoded against, and re-encoding is admitted only on exact-size win.

## Measurement contract (before any claim)

- **Held-out discipline:** train the model on part of a library,
  measure on tracks the model never saw (same artist/album and
  different-artist splits reported separately). Training-set savings
  are memorization, not compression, and are reported only as such.
- **Charge everything:** model pack, dictionary, index, artwork
  dedup and per-track headers in the total; compare against the same
  library as standalone FlitzSound and as FLAC-8.
- **Report decode cost:** ×realtime on named Windows/Android
  hardware, battery-relevant; a library profile that cannot play in
  realtime on a phone is an archival profile and labelled so.
- **Profiles:** Standalone (shareable), Library (balanced, realtime
  phone decode), Library Archival (largest model/search, still
  integer-deterministic). The player shows which profile a track is
  in and can export any track to standalone/FLAC/WAV losslessly.

## Roadmap placement

New milestone **M1.5 — Library model prototype** (docs/ROADMAP.md):
offline residual-context experiment first (does a cross-track-trained
context model beat per-track adaptation on held-out tracks, and by how
much?), then dictionary/history references, then the pack format.
The prototype result decides the model size and whether the neural
context model or plain shared tables carry the gain.

## First redundancy probe (2026-12-14, not a claim)

Leave-one-out shared-dictionary test on the 9 real-music excerpts:
mid/side streams, fixed order-2 predictor residuals, zigzag byte
planes, zstd level 3 with a 110 KB dictionary trained on the other
8 excerpts vs no dictionary. Held-out track improved on every file,
−0.86% to −13.27%, total **−4.86%** with the dictionary amortized
over only 9 excerpts.

Caveats, plainly: the baseline is deliberately crude (32.65 MB total
vs FlitzSound's 23.84 MB on the same excerpts), so −4.86% on that
baseline does **not** transfer to the real codec; much of what the
dictionary captures, per-track LPC/arithmetic coding already
captures. What the probe does establish is that cross-track shared
statistics exist even across different artists/ensembles, which
justifies the proper prototype: a cross-track-trained residual
context model measured against per-track adaptation on the real
codec's residuals, held-out, model bytes charged.

## Prototype 1: shared context tables (2026-12-14, negative result)

OLS-16 mid/side residuals for the 9 excerpts, context model
(stream × local-scale bucket × zero/sign/length/suffix contexts,
6,144 contexts ≈ 6 KB at 1 byte/context), cross-entropy measured
leave-one-out:

- Per-track adaptive from uniform: 11.221 bits/residual
  (partitioned-Rice baseline 11.282).
- Tables trained on the other 8 excerpts, then adapting:
  11.226 bits/residual (**+0.05% worse** than self-adaptive).
- Same-orchestra split (tracks 01–03, Czech National Symphony):
  +0.01% — still no gain.
- Fixed trained tables without adaptation are much worse
  (12.157), dominated by the 16-bit excerpt whose residual scale
  the 24-bit-trained tables mispredict.

Conclusion: static shared probability tables do **not** carry the
library gain — within-track adaptation learns the same statistics
within seconds. If the library model wins, it must win through
richer conditioning than scale buckets (longer context, spectral/
instrument state, album embedding — i.e. the small neural model),
through cross-track history references for repeated material, or
on cold-start/short tracks where adaptation has not converged.
Prototype 2 must test those mechanisms specifically, with a
same-album corpus; the current corpus has no same-album pair, which
is itself a corpus gap to fix.

## Prototype 1b: same-album split (2026-12-14)

Same-album corpus added to the manifest: Goldberg Variations 1–3
(Kimiko Ishizaka, CC0, same album/session as track 07). Leave-one-out
over the 4 same-album excerpts, same context model as prototype 1:
self-adaptive 11.445 bits/residual, cross-track trained + adapting
11.445 (**−0.00%**). Even same piano, same session, same mastering:
static tables gain nothing. The crude shared-dictionary probe on
fixed-predictor residuals gave −6.56% held-out on the same album
(vs −4.86% mixed artists), with the same weak-baseline caveat —
dictionary/history structure exists, but whether it survives against
the real codec's LPC + arithmetic coding is exactly what prototype 2
must measure, alongside a genuinely neural context model.

## Prototype 2a: small neural context model (2026-12-14, negative)

A small MLP (11 features: stream, local scale EMA, lagged residual
log-magnitudes/signs; 128 hidden units; ~7.7k parameters) trained on
Goldberg Variations 1–3 residuals, tested held-out on Variation 4:
length/sign/zero cross-entropy 3.92 bits + 7.95 suffix bits ≈
**11.87 bits/residual vs 11.504 for per-track adaptive tables**.
The small MLP with hand features does not beat adaptive tables.
This does not refute large autoregressive models (published
per-dataset gains used 90M+ parameter transformers, impractical for
phone decode), but it does refute the hope that a tiny context MLP
trained on a few tracks wins easily. Remaining library mechanisms
worth one more test: cross-track history references against the real
codec, and per-album predictor/coefficient priors. If those also
show ~zero, library compression should be deprioritized in favour
of the per-track codec and players, and this document updated to
say so.

## Prototype 2b: coefficient priors + history references (2026-12-14)

- **Coefficient priors:** encoding Var 4's per-block OLS-16
  coefficients as deltas from the album median (Var 1–3) saves
  ~24 bits/block/stream over absolute Exp-Golomb — at 16,384-sample
  blocks that is ~0.0015 bits/sample, negligible.
- **History references:** exact 32-sample residual windows from
  Var 4 found in Var 1–3: 190 of 119,998 windows (0.16%, mostly
  near-silence). Classical same-album material has essentially no
  exact repeated residual structure to reference.

## Verdict: deprioritized, with one named exception

Four mechanisms tested held-out — shared tables (0.00%), small
neural context (worse), coefficient priors (negligible), exact
history references (0.16% coverage) — none carries a library gain
against the real codec on this corpus. Library compression is
therefore **deprioritized** in favour of the per-track codec and
the players. The one untested exception is loop/sample-based
material (pop, electronic, hip-hop), where repeated sections are
literal and history references could pay; revisiting requires a
legally clean corpus of that material and a held-out measurement,
not enthusiasm. The design above remains valid if that evidence
ever appears.

## Prototype 3: loop/sample exception retest (2026-12-15)

The named exception above is now tested on the loop/sample-adjacent
extra3 catalogues: 26 excerpts (Komiku 6 chiptune, Loyalty Freak 14
disco/metal/hip-hop/spooky, Soft & Furious 6 pop/electronic),
leave-one-out same-artist, with an other-artist control.

**Shared context tables.** Stronger residual proxy than prototypes
1–2: autocorrelation LPC-32 per 16,384 frame on mid/side streams
(no NLMS cascade, cross-channel FIR, segmentation or generalized
stereo, so still not the codec's own residuals: proxy self-adaptive
10.306 bits/residual vs 9.222 bits/residual actually achieved by
effort-5 `.fls` on the same excerpts). Context = stream ×
previous-block scale bucket, symbol = zero/(sign,length), suffix
bits raw, block-adaptive counts:

- Self-adaptive from uniform: 10.306 bits/residual.
- Initialized from same-artist other tracks: **−0.51%**
  (pseudo-count 16,384/context; −0.50% at 1,024).
- Initialized from *other* artists (control): **−0.56%** — the
  control beats the same-artist tables for every artist.
- By position: −2.98% in the first 2 s, **−0.06% thereafter**.
  The apparent gain is cold-start against a uniform prior in the
  proxy model, not library knowledge; within-track adaptation
  again learns the statistics in seconds. (Whether a shipped
  generic prior helps the real codec's per-segment context reset
  is a per-track codec question, not a library-model result, and
  is untested.)

**Exact history references.** Fraction of held-out positions
(stride-sampled, near-silence excluded) whose exact stereo PCM
window occurs in other same-artist tracks: **0 of 354,754**
(W=256 frames), **0 of 177,254** (W=1,024), **0 of 44,177**
(W=4,096); other-artist control also 0. Within-track exact
repeats are likewise 0 even at W=32: in rendered mixes, loops are
not bit-exact (reverb tails, noise, dither and automation differ
every iteration), so the literal-repeat assumption behind the
exception is false for this material. Even 6-bit-quantized
(>>10) within-track windows match only 0.084% at W=64.

**Updated verdict:** the exception is closed for shared tables and
exact history references on loop/sample material too. What remains
untested is fuzzy/near-duplicate history (reference + correction
residual) and a genuinely large neural context model; neither has
evidence in its favour here, and library compression stays
deprioritized.

## Sibling re-mine 2026-12-16: pool / pattern / AI transfer (ranked)

Provenance: read-only review of FlitzZip (c18ce21), FlitzFS (5f55c7e)
and FlitzRAM (deb8b51) public trees/docs on 2026-12-16, per owner
direction to keep taking ideas from the siblings without touching
them. No sibling code copied; adaptations below are original to
FlitzSound. Local sibling checkouts had empty worktrees at review
time, so the review used the public GitHub trees; nothing in the
siblings was modified. Ranked by expected value for the pooled /
pattern-library / small-AI direction, with the earlier negatives in
this document kept in force (shared tables 0.00%, exact history
0 hits, small MLP worse): each item states what is *different*
from what already failed.

1. **Packed-group pool with independent fallback (FlitzZip
   `--cpu-packed`).** FlitzZip packs related small files into shared
   groups while retaining independent fallback and bounded verified
   selective recovery. Original adaptation: the song pool is a set
   of *groups* (album/artist/genre clusters), each group sharing
   one model/dictionary, every track retaining a standalone `.fls`
   fallback recipe, and selective recovery = decode one track
   without decoding the pool. This directly answers the owner's
   delete/recompress requirement: removing a track re-packs only
   its group, not the whole library, and the ratio loss is bounded
   by group size. Admission stays exact-size per group, model
   bytes charged to the group. Different from failed prototypes:
   grouping + fallback + selective recovery were never tested;
   only monolithic shared tables were.

2. **History references with exact ordinary fallback (FlitzZip
   `--cpu-history`).** Bounded earlier-original references, original
   paths preserved, exact ordinary archive as fallback, plus a
   fast lower-effort variant. Adaptation: cross-track *fuzzy*
   history — reference a segment in an earlier pooled track plus
   an exact correction residual, admitted only when reference +
   correction + index share beats standalone segment bytes.
   Different from the closed exact-history test (0 hits): fuzzy
   reference + correction is the untested mechanism, and the
   fallback bounds worst case at standalone size.

3. **Collective background re-optimization (FlitzFS).** Fast
   compression on write, then related files analyzed together in
   the background for smaller representations; minimum total
   stored size with practical access. Adaptation: import tracks
   standalone immediately (playable at once), background pool
   optimizer re-packs groups when idle/charging, publishes only
   on exact total-size win with verify-by-readback, keeps the
   previous representation until the new one is verified.
   Transactional publish + rollback is the transferable discipline,
   not any filesystem code.

4. **Coherence catalog: banded fingerprints + posting lists
   (FlitzFS indexed coherence).** Banded fingerprint catalog with
   schema-versioned postings to find related extents without
   pairwise comparison. Adaptation: audio coherence sketch —
   per-segment banded fingerprints (spectral/onset/residual-scale
   bands) indexed across the pool so pattern-library and fuzzy
   history candidate search is sublinear in pool size. This is
   the scaling mechanism that makes "better as pool grows"
   computationally feasible; candidate generation only, exact
   admission decides. GPU similarity search (docs/GPU.md) is the
   batch version of the same idea.

5. **Structured transforms with channel lag (FlitzZip structured
   subtypes 2-7, 12).** Byte/bit-plane permutation, zigzag modular
   delta, XOR predictor, palette token stream + original-order
   residual, and a channel-lag delta frame. Adaptation candidates
   for residual streams, exact-admission trials only: palette
   tokens for repeated residual motifs, channel-lag delta as an
   alternative decorrelation trial, bit-plane permutation order
   variants. Note overlap with existing bitplane coder — trial
   must beat it exactly, per segment, or be rejected.

6. **Extent mechanism portfolio, closed composition (FlitzFS
   extent codecs).** Raw/fill, repeated motifs, sparse motifs,
   segmented static/adaptive prefix, dictionary segments,
   byte-plane contexts, closed two-stage composition (no
   recursion), missing-dictionary = explicit failure. Adaptation:
   pool segment portfolio gains motif/sparse-motif candidates for
   repeated drum/synth events (component decomposition output),
   composition depth capped at two, dictionary dependency
   explicit in the track header with fail-closed decode.

7. **Dictionary lifecycle as a first-class decision (FlitzFS).**
   Dictionary choice, versioning and recovery decided before
   connecting mechanisms to records; generic lossless path
   preserved for unknown data. Adaptation: pool dictionary/model
   pack lifecycle spec — train, version, pin per track, retire,
   rebuild on delete, export standalone — written before pool
   format freeze, with the measurement contract above unchanged.

8. **Pool admission tickets + generation invalidation (FlitzRAM
   owned pool).** Replacement rejected before publication if the
   pool would exceed an explicit byte limit; tickets carry
   generation, old tickets invalidated and checked after refusal;
   retained-byte accounting separated from resident-memory claims.
   Adaptation: pool repack transactions — a proposed repack is
   admitted only under a byte budget, track handles carry pool
   generation, stale handles after delete/repack fail closed
   instead of decoding against the wrong model, and reports
   separate stored bytes from decode memory. Small, cheap, and
   prevents the worst pool-format bug class.

9. **Strict complete-cost admission + exact-restore harness
   (FlitzRAM discipline, already inherited).** Net saved after
   metadata, peak memory, CPU, median/tail restore latency,
   environment recorded. Adaptation: pool claims must quote
   ratio vs pool size with model/index/fallback bytes charged,
   decode xrealtime and seek latency on named hardware, and
   delete/repack wall time — the pool analogue of the existing
   benchmark contract.

Not transferable: HIP-only GPU paths (Vulkan boundary already
chosen), Windows filesystem/archive surfaces, XPRESS/LZ4 baselines,
PPMd text density (residuals are not text; context modelling is
already covered by the bitplane/correction-table line), and any
sibling format bytes. Next experiments in rank order: packed-group
pool prototype with group-local delete/repack measurement;
fuzzy history + correction on electronic/pop; coherence-sketch
candidate recall vs brute force on the corpus. (Superseded; not in live queue — see banner/PLAN item 7.)

## Prototype 4a: transform-domain pattern reuse (2026-12-16, negative)

Greg's pattern-library direction tested in the transform domain:
spectral templates / drum-loop-sample fingerprints reused across
songs, fuzzy near-duplicate search, correction residual charged.
Tool: `tools/transform_pattern_probe.py`. Material: 13 loop/sample
excerpts (Komiku/Loyalty Freak/Soft & Furious, every second track of
the 26 in prototype 3), 44.1 kHz/16-bit, mono mid. Segments of
4,096 samples (689 sampled segments) fingerprinted by 64-band
log-magnitude spectrum (normalized); nearest neighbour by cosine
similarity, cross-track and within-track separately; best time
alignment by FFT cross-correlation (±2,048), optimal gain, then
correction residual coded with a fixed order-2 predictor + optimal
Rice, compared against the same predictor on the original segment
(weak baseline, median 10.0–11.2 bits/sample vs the real codec's
~9.2 on this material — generous to pattern reuse).

- **Fingerprints match timbre, not waveform.** Cross-track spectral
  similarity >0.90 for 18.0% of segments, >0.95 for 0.0%; yet the
  median waveform correlation of the best spectral match is
  **−0.17**. Within-track: similarity >0.95 for 20.6%, median
  correlation 0.51. At 512-sample drum-hit scale similarity
  saturates (>0.95 cross-track for 69%) while median correlation
  stays −0.15: short spectra identify instrument/genre, not the
  actual samples, and phase is unconstrained by magnitude templates.
- **Correction does not pay.** Median correction cost 11.87
  bits/sample cross-track vs 11.16 for coding the segment itself;
  exact-admission saving vs the weak baseline is 0.000005
  bits/sample cross-track (0.29% of segments win at all) and
  0.041 bits/sample within-track (5.8% win) — before charging the
  reference (≥32 bits/segment = 0.008 bits/sample at 4,096, and
  0.0625 at 512), the template/index storage, or gain/shift side
  information. Against the real codec's ~9.2 bits/sample the
  cross-track coverage of segments whose correction beats the bar
  is 1.45%, gross 0.16% on a weak-baseline accounting that does
  not survive exact admission.
- **Charging the library makes it worse.** Referencing segments of
  other pooled songs avoids template storage but still pays the
  per-segment reference + index; a standalone template library
  additionally pays ~9 bits/sample × template length per template,
  amortized only over reuses that measurement shows do not occur
  at waveform fidelity.

Conclusion: MDCT/spectral templates and fuzzy fingerprints are
useful for *classification* (which instrument/genre/section — a
conditioning signal for a context model) but not for waveform
reuse: magnitude similarity does not imply a cheap correction
residual, because phase, exact timing, reverb/noise and mix
balance differ. This closes transform-domain pattern reuse as a
direct compression mechanism on this corpus, alongside exact
history (prototype 3). The surviving library mechanisms are
conditioning/priors learned by a model (prototypes 1–2 negative
for tables/tiny MLP; larger trained models untested) and
within-track fuzzy references at long segment scale (0.041
bits/sample upper bound here, before charges, on loop material).

## Component decomposition prototype (2026-12-16, negative at file scale)

Owner direction: decompose sounds into components; repeated sounds in
electronic music (drum hits, synth notes) should compress by template
reuse. Probe: `tools/component_decomp_probe.py`. Spectral-flux onset
segmentation (also a fixed-grid control), within-track repeated-event
clustering by normalized downsampled-waveform correlation (>0.7),
template + exact residual with gain/alignment search, reference
charged 32 bits/event, LPC coefficients charged both sides, exact
admission per event against an LPC-16 + optimal-Rice baseline for
the same window (screening proxy for the real entropy coder; the
real codec's NLMS/sign-sign cascade + bitplane coder is stronger
than this baseline, so savings here are an upper bound). Band-limited
component subtraction also tried: subtract only a high-passed
(>2 kHz) or low-passed (<500 Hz) template so accompaniment change
outside the band is not paid for in the residual.

20 s excerpts, onset windows L=4096, threshold 0.7:

| excerpt | onsets | repeats | admitted | saving |
|---|---:|---:|---:|---:|
| Soft & Furious pop/electronic | 36 | 4 | 2 | 532 B |
| Komiku chiptune | 91 | 25 | 22 (band) | 985 B |
| Loyalty Freak dance/electronic | 87 | 5 | 5 (band) | 32 B |

Against whole-file effort-5 `.fls` sizes (pop 874,356 B, Komiku
1,813,095 B) that is **~0.06% and ~0.05%** — and the proxy baseline
flatters it. Shorter windows (L=1024/2048) and L=8192 saved less;
the fixed-grid control admitted **zero** events on every track
(template residual always lost to LPC despite correlation >0.7).
Band subtraction raised admissions (Komiku 3→22) but not file-scale
saving: repeated events exist, yet each recurrence sits under
different accompaniment/reverb/automation, and the exact residual
must pay for every difference, while LPC+NLMS already predicts most
of the repeated waveform's structure from local history.

Verdict: whole-mix event templates do not carry a meaningful gain
on this material. A component system would need true source
separation (isolated stem estimation, not window templates) before
template reuse could pay; that is a research programme with its own
exactness problem (separation errors enter the residual), not a
codec feature. Revisit only with stem-isolated evidence.

## Genre/artist-conditioned tables + coefficient priors (2026-12-16, negative)

Owner direction: combining many songs should compress better; test
conditioning on the pool. The shipped bitplane correction table is
already a multi-song model (trained on 45 tracks, held-out -0.360%,
docs/NEURAL.md), so the question here is incremental: does an
artist- or genre-conditioned table beat that generic table on a
track it never saw, model bytes charged?

Protocol (`tools/library_conditioned_probe.py`): leave-one-track-out
over all 78 extra3+extra4 excerpts, effort-5 residual dumps (3 s
crops), exact integer replication of the current coder, per leaf
min(other entropy methods, uncorrected bitplane, corrected
bitplane). Candidates trained only on other tracks: all-other
(generic control), same performer (avg 6.6 tracks), same genre
family other performers (avg 6.1, 50 eligible tracks), cross-genre
control (avg 69.2). Alpha=100 shrinkage as shipped. Caveat: the
75k bit-row cap selects roughly one leaf per track, so this is a
screening measurement (base 8,903,772 bits over 78 tracks), not a
corpus total.

| candidate | gain vs shipped table | per track |
|---|---:|---:|
| all-other (generic retrain) | +0.000% | +1 bit |
| artist-conditioned | -0.045% | -54 bits |
| genre-conditioned | -0.121% | -215 bits |
| cross-genre control | -0.021% | -24 bits |

Conditioning loses before charging the 1,536-byte table (which
would need a positive gain of ~12,288 bits per table to break
even; amortized over a 7-track artist group that is still ~1,750
bits/track). Per family, artist conditioning is positive only for
piano (+63 bits/track, n=13) and metal (+13, n=3); genre
conditioning is positive only for choral (+434, n=2) and strongly
negative for piano (-715, n=13, where the other-performer genre
pool is ambient/piano material unlike solo Bach). The generic
table's advantage is training-set size: 45 tracks of cell statistics
beat 6 tracks of better-matched statistics, because the correction
cells mostly encode coder bias, not genre.

Coefficient priors, same groups: median LPC coefficient vector per
(order, shift, stream), signed Exp-Golomb delta bits vs absolute.
Artist prior saves +12 bits/track over the screened leaves against
~87 bytes of prior storage per artist group; genre prior loses
13 bits/track; all-other saves +7 bits/track. Negligible and
net-negative once storage is charged, consistent with prototype 2b.

Verdict: multi-song pooling already pays through the generic
trained table; narrowing the pool by artist/genre destroys more
statistical strength than the match gains. If conditioning is
revisited, it must be hierarchical shrinkage *toward* the generic
table (a small learned delta, not a replacement table) trained on
a much larger pool, or conditioning signals the generic table
cannot see (docs/NEURAL.md local-scale/cross-channel probe was
also below gate). Pooling gains, if they exist at library scale,
must come from mechanisms other than conditioned context tables
and coefficient priors.

## Prototype 4b: cross-song pattern library (2026-12-16)

Owner direction: a library of most-common patterns reused across many
songs. Tested as gain-shape vector quantization of residuals
(`tools/pattern_library_probe.py`): autocorrelation LPC-16 residuals,
blocks of B samples clustered by k-means (12,000 training blocks,
6 iterations, fixed seed) into K unit-shape templates stored int8;
a held-out block fuzzy-matches by maximum correlation, transmits
template index + 8-bit quantized gain, and the exact correction
residual is coded with per-block optimal Rice (5-bit k header).
Per-block oracle admission (min of baseline/template + 1 flag bit)
is the generous upper bound. Performer-disjoint: train 35 tracks
(Loyalty Freak, Monplaisir, Soft & Furious, Josh Woodward, Chris
Zabriskie), held out 13 tracks (Komiku 6, Cullah 7), 44.1 kHz/16-bit
stereo, 6 s crops, every 4th block scored (~1.72M residuals at
B=64). Model bytes charged amortized over N tracks of assumed
210 s; "net" below is saving per track after that charge.

| config | always-template | oracle-admit | model | net oracle N=10 | N=100 | N=1000 |
|---|---:|---:|---:|---:|---:|---:|
| B=64 K=256 | +0.273% | **−0.424%** | 16,384 B | +0.417% | +0.423% | +0.424% |
| B=64 K=1024 | +0.252% | **−0.447%** | 65,536 B | +0.421% | +0.444% | +0.447% |
| B=256 K=1024 | −0.029% | **−0.232%** | 262,144 B | +0.128% | +0.221% | +0.231% |

(Baseline 10.9600 bits/residual at B=64, 10.9329 at B=256; the
difference is Rice-header amortization and block subsampling.)

Reading, plainly:

- **Amortization is not the blocker.** Even at N=10 the model charge
  costs only ~0.003–0.10 pp; at N=1000 it is negligible. If a
  pattern library works at all, it works for a small library too —
  pooling more songs mainly buys a better codebook, not amortization.
- **Always-template loses** at B=64 (+0.25–0.27%): index+gain
  overhead (0.25 bits/sample at K=256) exceeds the correction saving
  on most blocks. The entire gain is in exact per-block admission —
  templates help a minority of blocks a lot, the rest not at all.
- **Codebook size saturates fast:** K=256→1024 buys only +0.023 pp
  oracle for 4× model bytes. Longer blocks (B=256) halve the oracle
  gain; residual patterns that repeat across songs are short.
- **The baseline is weak, and that is the caveat that matters.**
  10.96 bits/residual is LPC-16 + Rice; the real codec's
  NLMS/sign-sign cascade + bitplane context model achieves roughly
  8–9 bits/residual on this material and already exploits much of
  the structure a template captures. The −0.42% oracle figure is a
  screening upper bound against a weak baseline, **not** evidence of
  −0.42% against FlitzSound. Every previous library mechanism
  (prototypes 1–3) shrank to ~0 when moved from a proxy to stronger
  residuals.

Verdict: fuzzy pattern templates are the first library mechanism
with a positive held-out screening result, but it is not yet
evidence against the real codec. The decisive next test is a
template stage on the codec's own coded residuals
(`--dump-residuals`) with exact admission against current entropy
bits, same performer-disjoint split, gate ≥0.25% held-out before
any format work. Index/gain entropy coding (skewed index
distribution, gain predictable from local scale) is untested
headroom in the template's favour; stronger-baseline shrinkage is
the force against it.

### Prototype 4 decisive follow-up: template VQ on real coded residuals

Ran the decisive test named above (`tools/template_vq_real_probe.cpp`):
same gain-shape templates (B=64, K=256/1024, int8, k-means on training
performers), now as an extra stage on the codec's own chosen-leaf
coded residuals (`--dump-residuals`), performer-disjoint split
(train 38 tracks Loyalty Freak/Monplaisir/Soft & Furious/Josh
Woodward/Chris Zabriskie, held out 13 Komiku/Cullah, 44.1 kHz/16-bit
stereo, 3 s crops). Current entropy bits replicated exactly
(bitplane incl. shipped correction table, arith ideal, Rice/
partitioned exact); per-block flag + index + 8-bit gain charged;
per-block oracle admission by local Rice proxy (generous), leaf
admission exact min(current, template); model bytes charged
amortized over N tracks of assumed 210 s.

| residuals | current bits/res | oracle-admit | net N=10 | N=100 | N=1000 |
|---|---:|---:|---:|---:|---:|
| e5, pre-long-frame dumps | 9.8395 | −0.031% (K=256 and K=1024) | +0.024% / +0.002% | +0.031% / +0.028% | +0.031% / +0.030% |
| e5, current codec (fresh dumps) | 9.8253 | **+0.0000%** | −0.007% | −0.001% | −0.000% |
| e6, current codec, 2-track Komiku spot check | 10.8583 | **+0.0000%** | −0.007% | −0.001% | −0.000% |

Always-template also +0.0000% after exact leaf admission (never
wins a leaf). On fresh residuals 810/53,685 blocks (1.5%) pass the
Rice-proxy admission, yet no leaf's exact entropy bits improve —
the correction sequence disrupts bitplane context adaptation by at
least as much as the template saves. The e6 row is a 2-track spot
check only (full e6 held-out dump generation was not completed
under VM contention; codebook trained on fresh e5 train residuals,
the shipped-model configuration); it agrees with e5.

Verdict: **negative, decisively below the ≥0.25% gate.** The
prototype-4 screening gain (−0.42% vs LPC-16+Rice) shrank to
−0.031% on older real residuals and to exactly zero on the current
codec's residuals — the stronger-baseline shrinkage the screening
caveat predicted, in full. No format work. Revisit only if a
template stage is co-designed with the entropy coder (e.g.
templates in the probability model rather than as a residual
transform), not as a post-cascade VQ stage.

## Prototype 5: section graph + edit script (B12) and same-source genealogy (B15) (2026-12-18)

Tracks B12/B15 of docs/EXTREME.md, tested together because they
share one mechanism: a repeated section, within a track (B12) or
across pooled tracks (B15), encoded as an edit script over the
earlier section plus an exact correction residual. This is the
long-lag generalization the shipped kind-7 bar template
(docs/BEAT_GRID.md) cannot reach: kind 7 is frame-bound
(lag < 262,144 samples, template inside the same frame), while a
chorus repeat sits 10–200 s after its first occurrence. Full-length
tracks are essential here — the 20 s excerpts used by earlier
prototypes contain at most one chorus — so this probe runs on the
full FLACs in the corpus, not excerpts.

Tool: `tools/section_graph_probe.py`. Material, selected a priori
by manifest slice tags (44.1 kHz/16-bit/stereo, ≥100 s, evenly
spaced cap 3 per performer): primary pool 13 structured tracks,
41.0 min (Komiku 3, Soft and Furious 3, Loyalty Freak Music 3,
Cullah 2, EVA 2; pop/electronic, chiptune/game, disco/funk,
hip-hop, synthwave slices); control pool 6 ambient tracks,
27.0 min (Chris Zabriskie ambient/piano 3, Monplaisir
ambient/electronic 3). Pool order is round-robin across performers.

Method (exact charged admission): unit block 32,768 stereo samples
(0.74 s). Baseline per block is LPC-16 (autocorrelation,
coefficients quantized to 1/4096, true history) + optimal Rice per
channel — the beat-grid screening baseline, weaker than the shipped
cascade+bitplane stack, so percentages are upper bounds, not codec
claims. Candidate generation is the section graph: each block is
fingerprinted by four quarter-block spectral-band vectors; source
windows start every quarter (8,192 samples) in every pool track;
per target block the top spectral-cosine candidates (sim ≥ 0.82,
diversity-suppressed, ≤6) are screened by shift-refined waveform
correlation, and ≤4 per block (category-diverse) are exact-scored:
prediction `round(gain_ch · source)`, gain on a 1/256 grid charged
10 bits/channel, integer shift charged 13 bits, correction coded
through the target block's LPC-16 (coefficient bits sunk in both
modes, zero correction history at block start) + optimal Rice.
Legal sources: same track strictly earlier (causal, no overlap
after shift); cross-track only from earlier pool tracks, so pool
references are acyclic. An edit-script DP over blocks then chooses
fresh (INSERT) vs copy options, charging op headers on transitions
(COPY start 64 bits, same-track jump/DELETE 32, INSERT start 16,
contiguous COPY continuation 0) plus a 64-bit per-track graph
header; reported totals are `min(baseline, DP)`, never worse. The
fingerprint catalogue is encoder-side search state, not stored
format state; its stored size is reported as a sensitivity below.

### B12 result: long-lag section repeats pay, concentrated

Primary baseline 2,206,925,576 bits (10.180 bits/sample):

| variant | bits | vs baseline |
|---|---:|---:|
| within-track, long lag only (>262,144 samples) | 2,118,953,358 | **−3.986%** |
| within-track, all lags | 2,114,951,260 | −4.168% |
| pool (within + cross-track) | 2,114,950,113 | −4.168% |
| pool, cross-performer sources only | 2,114,950,929 | −4.168% |
| cross-track only | 2,206,924,605 | −0.000% |
| per-block oracle (no op headers) | 2,114,915,206 | −4.169% |

Control pool: −0.0002% (3,123 bits, 1 admitted copy block of
2,182) — specificity is ~4 orders of magnitude; the mechanism is
section repetition, not a generic win. The edit-script DP captures
essentially all of the per-block oracle (gap 0.0016 pp): op-header
signalling is negligible at section scale, and diagonal continuity
is the right abstraction. In the pool DP path 968/3,308 blocks
(29.3%) are copies (823 within-long, 141 within-short, 4
cross-track), in 338 runs, longest 45 blocks (33 s).

Long lag is where the money is: restricting to lag > 262,144
samples (beyond kind-7/frame reach) keeps −3.986% of the −4.168%
all-lag total. Per slice (within-long): hip-hop/R&B beats −16.60%
(1 track), chiptune/game −7.85% (4), pop/electronic −3.38% (3),
hip-hop full mix −1.01% (2), synthwave/electronic −0.01% (2),
disco/funk −0.01% (1). Median track −2.04%. Concentration is real
and stated plainly: the top 3 tracks (Loyalty Freak dirty_shoes
−16.60%, Komiku boss_6 −13.60%, Komiku we_need_a_plan −18.55%)
supply 68% of the within-long saving; excluding them the remaining
10 tracks still save −1.54%. Several structured tracks save ~0
(EVA both, Cullah microphone_city, Loyalty roller_fever) despite
abundant detected diagonals — detection is not saving: at waveform
correlation 0.5–0.8 the correction residual does not beat LPC.

How much survives the stronger shipped stack? Gross within-long
saving by copy-block |correlation| bucket (before op headers):
|corr| ≥ 0.95: 378 blocks, 3.179% of baseline bits; 0.80–0.95:
277 blocks, 0.632%; 0.50–0.80: 167 blocks, 0.160%; <0.50:
40 blocks, 0.017%. Four fifths of the saving comes from
near-identical repeats whose correction residual is near zero —
structure the local cascade cannot already price, because no
causal predictor reaches 30 s back. The moderate-correlation tail
is where beat-grid-style shrinkage should be expected. This
passes the EXTREME.md B12 gate (≥0.3% on structured material)
against the screening baseline by an order of magnitude, with a
robust core; it is not yet a codec claim.

### B15 result: no cross-track section genealogy in this pool

Cross-track sources add **1,147 bits** over within-track alone
(0.00005 pp); cross-performer-only sources add 331 bits; cross-only
encoding saves 971 bits total. Four cross-track copy blocks are
admitted in the whole pool DP (2 same-performer, 2
cross-performer). The candidate graph says the same thing before
exact scoring: diagonal runs (consecutive target blocks copying
consecutive source blocks, sim ≥ 0.90, |corr| ≥ 0.5) number 907
within-long and 336 within-short (53 and 7 of length ≥8 blocks),
versus **0 same-performer and 1 cross-performer** run of length ≥2
blocks, none ≥8. At section scale (≥1.5 s) pooled songs in this
corpus do not share waveform-identical material, even within one
performer's catalogue. If shared sources exist (same sample pack,
drum machine, preset), they live below block scale or are not
waveform-identical once mixed — consistent with the component and
transform-domain negatives above. The B15 gate (any cross-performer
collision class with admitted saving) is not met: two admitted
blocks are not a class. Caveats: 13 tracks is a small pool for
genealogy, sources were restricted to earlier pool tracks, and
candidate recall is bounded (top-6 by spectral cosine, exact-scored
top-4); a much larger same-label pool could differ, but there is
no positive evidence to build on. Charging the fingerprint
catalogue as stored state (527,720 B int8, 0.191% of baseline bits)
would erase the cross-track increment ~3,700× over, while leaving
the B12 within-track saving intact — another reason the catalogue
must stay encoder-side and cross-track references, if ever used,
must pay only their reference bits.

### Verdict and next step

B12 is the first library-adjacent mechanism with a large,
specific, exact-charged win, and it is really a per-track codec
mechanism (long-lag section template), not a library one: the pool
contributes nothing measurable. The decisive next step is an
in-codec exact trial — a section-template lane generalizing kind 7
beyond the frame (history buffer reaching back over the whole
track, 32,768-sample segments, shift+gain, exact admission against
the full stack at effort ≥8) on these 13 tracks plus control;
kill if the admitted saving on the structured slice is <0.3%.
Format consequences to spec before integration: cross-frame
references break frame independence, so seek/streaming semantics
(decode-from-section-start, bounded history, archival profile
labelling) and the interaction with the DDS/portfolio search must
be designed, not assumed. B15 section genealogy is closed for this
pool; revisit only with a large same-label pool or sub-block
source fingerprints with admitted-saving evidence.

Reproduce: `python3 tools/section_graph_probe.py --corpus <corpus>
--pool both --cap 3` (add `--cache-dir DIR` to cache per-track
prep and `--json rows.json` for per-track rows incl. diagonal runs
and correlation buckets; rerunning with the same `--json` resumes
from checkpointed rows).

Update 2026-12-19: the in-codec lane is implemented (kind 7
generalized across frames, must-understand bit 0, exact per-leaf
admission at effort >= 8; docs/CODEC.md "Section template lane",
docs/FORMAT.md "Section history"). Exact crop receipts so far:
Komiku 76 blocks 10-41 -9.159% complete-file bytes vs
`--no-section-history`; Loyalty Freak 41 blocks 0-31 exactly 0
(byte-identical, unflagged) at moderate correlation. The full
13-track + control slice measurement is still outstanding --
full-track effort-8 encodes repeatedly died to VM OOM/restarts
under swarm contention -- so the >=0.3% structured-slice gate is
supported by the crop evidence and the probe, not yet by the
full slice itself. Cross-track references remain unimplemented
(B15 closed above). Wave-5 update (2026-12-19): the exact
full-track instrument (`flitzsound section-measure`, per-frame
with/without payload bytes, candidate-frame identity proof and
effort-8 segment memoization; docs/CODEC.md "Section template
lane") is in-tree and test-asserted against `encode()` file
sizes, graph density over the slice is primary 397/422 candidate
frames / 2484/3321 gated blocks vs control 165/277 / 539/2188,
and seek semantics on the flagged crop verify exactly as
specified (forward decode, fail-closed tamper/corruption,
unflagged independence). The checkpointed per-frame slice run
remains outstanding under VM contention; no full-track
percentage is claimed until it completes. Wave-6 update
(2026-12-20): the slice run restarted on the current stack
(2c671d4, 1 worker, staggered, durable per-frame JSONL,
resumable); Komiku 76 graph verified exact (21 frames, 20
candidate, gated 150/161), but current-stack effort-8 frame
pairs exceed 600 CPU-seconds, putting the 699-frame slice at
~100 core-hours -- still outstanding, no percentage claimed. Superseded as queue item by PLAN item 7: 13+6 slice/e8 shape is historical, not pre-registered population/effort/gate; no queue position until pre-registered.
Effort 6 delta is exactly 0 by construction (graph built only
at effort >= 8).

## Prototype 6: stem-atom NMF dictionary (B3, 2026-12-18, negative)

Owner direction (EXTREME.md B3): a pool shares component atoms (kick,
snare, bass note, string swell) as a learned non-negative spectral
dictionary with sparse activations; sparse-code held-out spectrograms,
subtract the integer-rounded reconstruction, code the exact residual,
charge everything. Gate: >= 0.25% held-out charged. Tool:
`tools/stem_atom_nmf_probe.py` (+ `tools/stem_atom_gl_probe.py` for
the Griffin-Lim deeper variant below).

The specification gap, stated plainly: a magnitude dictionary has no
phase, so "the reconstruction" is undefined until phase is supplied.
Four supplies are measured separately and never pooled: **oracle**
(true held-out phase; not decodable, a magnitude ceiling only),
**zero** (zero-phase atoms; decodable as-is), **if1** (1-frame
instantaneous-frequency propagation; diagnostic, overlaps the block),
and **iflag4** (IF propagation anchored 4 frames back, the minimum
lag whose anchor frame ends before the current frame's first sample,
so the anchor is exact past the decoder already has: zero phase bits,
strictly causal, the realistic candidate). Peak-bin transmitted phase
corrections and Griffin-Lim phase recovery are tested as deeper
variants. Exact-magnitude + predicted-phase and dense-activation
(uncharged) rows isolate phase error from magnitude error.

Protocol: B2 slices (Komiku 6 / electronic 7 / pop 6 tracks, mid
channel, 5 s crops at 5 s offset), three performer-disjoint folds
(dictionary for a slice trained on the other two slices only).
STFT 2048/512 Hann; NMF by HALS, Frobenius on magnitude, K=256 (spec)
and K=64, 12 iterations on stride-6 training frames; atoms quantized
8-bit log (60 dB floor), dictionary charged K*1025 B amortized over
N=10/100/1000 assumed 210 s tracks. Sparse coding matching-pursuit +
NNLS refit, s atoms/frame; activations quantized 8-bit log rel. frame
max (48 dB floor), charged combinatorial index + 8 bits/value +
12-bit frame scale + 5-bit count. Residual LPC-16 (autocorr, 16384
frames, coefficients uncharged both sides -- same count, cancels in
delta) + optimal Rice per 4096 block; per-block exact admission
min(baseline, lane + allocated activation charge) + 1 flag bit.
Screening proxy as in B2/B4: LPC-16+Rice is weaker than the shipped
cascade+bitplane coder, so savings are an upper bound. Baseline
10.51/9.02/8.30 bits/sample (Komiku/electronic/pop).

Admitted % vs baseline (negative = saving; activation charged,
dictionary not yet), forced % and block coverage in parentheses:

| config | Komiku | electronic | pop | total |
|---|---:|---:|---:|---:|
| K256 s4 oracle | -1.381 (f+6.8 c54%) | -0.534 (f+16.6 c24%) | -0.228 (f+25.8 c7%) | **-0.751** (f+15.7 c28%) |
| K256 s4 zero | +0.002 (f+3.9 c0%) | +0.003 (f+6.3 c0%) | +0.003 (f+9.8 c0%) | +0.003 (f+6.5 c0%) |
| K256 s4 if1 | -0.415 (f+6.5 c44%) | -0.156 (f+14.2 c15%) | -0.122 (f+21.3 c5%) | -0.239 (f+13.4 c21%) |
| K256 s4 iflag4 | +0.002 (f+9.3 c0%) | +0.003 (f+17.0 c0%) | -0.021 (f+23.3 c1%) | -0.004 (f+16.0 c0%) |
| K64 s4 oracle | -2.273 (f+5.1 c60%) | -1.229 (f+15.3 c36%) | -0.267 (f+22.2 c8%) | **-1.331** (f+13.6 c35%) |
| K64 s4 if1 | -0.706 (f+5.5 c54%) | -0.491 (f+13.2 c31%) | -0.144 (f+18.1 c7%) | -0.470 (f+11.8 c31%) |
| K64 s4 iflag4 | +0.002 (f+8.6 c0%) | +0.003 (f+16.0 c0%) | -0.017 (f+20.5 c1%) | -0.003 (f+14.6 c0%) |
| K256 dense oracle (act uncharged) | -4.706 (c63%) | -2.337 (c42%) | -0.884 (c15%) | -2.775 (f+11.6 c40%) |
| K256 dense iflag4 (act uncharged) | +0.002 (c0%) | +0.003 (c0%) | -0.052 (c1%) | -0.013 (f+14.7 c0%) |
| exactmag iflag4 (no dict/act) | -0.261 (f+1.3 c15%) | -0.725 (f+0.7 c23%) | -3.285 (f-2.3 c46%) | -1.283 (f+0.1 c28%) |
| exactmag zero | -0.073 (c8%) | -0.090 (c18%) | -0.494 (c26%) | -0.198 (f+0.3 c18%) |

s=8 and s=16 are worse than s=4 admitted at both K (oracle total
K256 -0.824/-0.609, K64 -1.138/-0.844; activation charge grows
faster than magnitude accuracy). Transmitted peak-phase corrections
on iflag4 (top 8/16/32 bins/frame, 4 bits/bin, indices
decoder-derived from the reconstructed magnitude, +-2-bin width
variants) admit -0.005..+0.001% total and worsen forced cost:
correcting peak bins against an inconsistent surrounding phase
field does not reconstruct the partial. Griffin-Lim phase recovery (whole-crop, float, both favouring GL
as a ceiling test; s4, 1/5/15/30 iterations) admits -0.001..-0.002%
total at coverage 0% with forced cost worse than iflag4
(K256 gl30 f+22.5%, K64 f+20.8%): STFT-consistency projection
toward an approximate magnitude moves phase away from the signal,
not toward it. Exact-magnitude GL30 admits -1.159% total, still
below exact-magnitude iflag4 (-1.283%). Dictionary amortization is not the blocker:
K256 adds +0.22..+0.27% at N=10 tracks, +0.022..+0.027% at N=100,
negligible at N=1000 (full dictionary charged against the mid
channel only); K64 a quarter of that. Activation charge at s4 is
1.3-1.8% of baseline bits -- material, but an order below the
forced-cost gap.

Diagnostics: the dictionary does learn shared spectral structure
(train relFrob K256 0.074-0.087, K64 0.153-0.160; held-out dense
magnitude relFrob K256 0.16-0.21, sparse s8 0.31-0.35; K64 s8
0.33-0.39). Support persistence frame-to-frame is 0.51-0.62 (K256
s8) / 0.70-0.76 (K64), so predictive activation coding has some
headroom against the independent charge used here. Direct-Rice
residual coding (no LPC) admits -12..-15% oracle and -1.4..-4.9%
iflag4 against the direct baseline, but that baseline is
1.36/1.54/1.66x the LPC baseline and the direct lane forced against
LPC is +19..+59%: subtraction destroys exactly the tonal
predictability LPC exploits, and LPC on the residual recovers only
part of it. Admission wins concentrate where LPC is already weak.

Reading, developed not dismissed: (1) oracle-phase admission passes
the 0.25% gate (K64 s4 -1.331% total, Komiku -2.273%), so shared
magnitude atoms are real; K64 beats K256 admitted through lower
activation charge and broader, better-generalizing atoms. (2) Every
decodable phase supply fails the gate by two orders of magnitude
(best iflag4 total -0.004%, coverage ~0%): B3 as specified is not a
codec, because the specification never supplied phase. (3) The
bracket rows locate the failure jointly, not in one place:
exact magnitude + causal phase admits -1.283% (pop -3.285%, forced
-2.3% -- phase extrapolation works on sustained material when the
magnitude is exact), while dense activations + causal phase admit
-0.013% even with activations uncharged. Sparse/dense magnitude
error at relFrob 0.16-0.35, multiplied by extrapolated phase,
produces a waveform whose subtraction is anti-predictive on most
blocks; neither better sparsity, cheaper activations, peak-phase
side information, nor dictionary amortization can close a
forced-cost gap of +14..+17%. Caveats in the hypothesis's favour:
HALS was still improving at iteration 12 and training frames were
stride-6 subsampled, so a better-trained or pool-conditioned
(per-album) dictionary would improve magnitude accuracy; the
dense/exactmag bracket bounds how far that can go for causal
phase -- magnitude must approach exactness, not merely improve.

Verdict: **negative for B3 as a subtraction lane; no format work.**
Named deeper variants, in order: complex-valued / convolutional
waveform atoms (phase carried in the atom, alignment position
charged -- a different mechanism from magnitude NMF, closer to
component templates but polyphonic and learned); causal NMF
activations derived from exact past frames as an entropy-coder
context (no subtraction, no phase needed, zero activation bits);
log-frequency / pitch-shifted atoms (magnitude accuracy only,
capped by the bracket above). Pool retraining on delete remains
valid for whichever variant survives; it cannot rescue this one.
