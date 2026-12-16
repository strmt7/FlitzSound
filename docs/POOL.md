# Pooled archive: many songs, one shared model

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

## Pool format (design, not yet implemented)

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
copy of its bytes. Those mechanisms are being prototyped
separately; this document's format/workflow design stands ready
for whichever of them first shows a charged, exact-size win
against standalone `.fls`. Until then, exact-size admission would
store every track standalone inside the pool, and no pool ratio
claim is made.

## What would make this real

1. Shared state that helps the *real* codec's residuals: pool-trained
   correction/context tables and template/component references with
   exact admission per leaf, measured against standalone `.fls`
   totals — not against the proxy.
2. Scaling evidence at N = 100+ (corpus round 5) before claiming
   the amortization curve.
3. Decode-cost measurement: shared-state decode must stay realtime
   on phone-class hardware or the pool is labelled archival-only.
