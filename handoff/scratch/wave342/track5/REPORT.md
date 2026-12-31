# Wave342 Track5 — NEW defect class: quadratic front-erase in streaming buffers (scratch only)

Repo `~/workspace/flitzsound-work/FlitzSound` read-only HEAD `feda993`;
nothing modified/landed/compiled (static grep/read only, RAM-tight).
Distinct from waves231–341 core audits (Exp-Golomb/AdaptiveProb/BitReader
overflow, non-terminal `finish()`, checkpoint/WAV/tags/picture/C-ABI
surfaces, form-2/ai449): this is **algorithmic complexity** — both
streaming classes consume their input buffer by erasing each completed
frame from the front of a `std::vector`, shifting everything buffered
after it. No prior wave report covers quadratic buffer management
(checker greps the wave231–341 reports). No compression gain claimed;
output bytes are unchanged by the proposed fix.

## Defect (evidence at feda993, `core/src/codec.cpp`)

- `StreamDecoder::feed` (`:12191` header erase, `:12248` per-frame
  erase): the header contract is "feed file bytes in any chunking"
  (`core/include/flitzsound/codec.hpp`, StreamDecoder comment). Feeding
  a whole file in one chunk — a documented, legitimate chunking, and
  what a player/transcoder slurping a file does — erases frame *k* by
  memmoving all bytes of frames *k+1..F*. Total shifted bytes
  ≈ `N·F/2` for file size `N` and `F` frames. Analytic model (checker,
  exact sum, not a timing claim): a 100 MiB file of 32,780-byte frame
  records (3,198 frames) shifts **≈167.7 GB** of memmove inside one
  `feed()` call, ~1,600× the file size, before any decoding cost.
  Small-chunk feeding hides it (remainder < 1 frame), which is why
  player-style tests pass.
- `StreamEncoder::feed`/`Impl::emit_frame` (`:12068` per-frame erase of
  `pending[ch]`): symmetric. One large `feed()` (whole-song transcode)
  shifts the un-emitted remainder per emitted frame: model 10M
  samples/channel, frame 16,384, stereo → **≈6.1 G sample moves**
  (~24 GB) vs 20M samples actually fed.
- Both are pure waste: consumption is strictly front-to-back, so an
  offset cursor is O(1) per frame. The defect is worst exactly at the
  archival/long-file end (more frames per chunk) and is a CPU/energy
  DoS-shaped cost on untrusted-length input for the decoder, though
  bounded by input size squared over frame size, not unbounded.

## Scratch patch (apply-checked, uncompiled, NOT landed)

`stream-buffer-quadratic.patch` (136 lines, 1 file
`core/src/codec.cpp`), `git apply --check` at HEAD rc0:

- Decoder: consume by local offset `pos` (header and frame records),
  compact the buffer **once** before returning; the remainder after
  compaction is < 1 incomplete frame record, as today. Error paths
  skip compaction — sound because the documented contract is "after a
  throw the decoder must not be reused" (`codec.hpp`). `finish()`
  semantics unchanged (buffer still holds exactly the unconsumed
  remainder).
- Encoder: `pending_offset` cursor in `Impl`; `emit_frame` reads from
  the cursor and advances it only after the record is built and
  verified (a throw leaves pending intact, strictly better than
  today); compaction only when consumed ≥ remaining and ≥ 64K samples
  (amortized linear: each compaction shifts ≤ samples consumed since
  the last), clear when fully consumed. `feed`/`finish` remaining-count
  arithmetic updated accordingly.
- No format, search, or output-byte change: same frames emitted in
  same order from same samples; only buffer bookkeeping moves.
  Landing belongs post-form-2 with the other core scratch patches
  (touches `core/src/codec.cpp`, would move the pin), with a
  chunking-equivalence test (whole-file feed vs byte-wise feed, both
  directions) run in a RAM-safe slot — not compiled here per task
  constraints, so equivalence is argued statically, not measured.

## Residual (stated, not closed)

`SectionHistoryStorage::append_frame` (`:8678`) also front-erases, but
its buffer is capped at `kMaxSectionLag+64` samples/channel, so the
cost is a bounded ~8.4M-sample shift per frame on section-history
files — linear in duration with a large constant, not quadratic.
Left untouched to keep the patch minimal; same cursor treatment
applies if profiling ever indicts it. Whole-file `decode()`/`encode()`
do not use these buffers and are unaffected.

## Checker

`python3 check.py` → exit 0: HEAD/untracked state, defect sites and
chunking contract present verbatim in source, no prior-wave coverage
of the class, exact analytic move counts above thresholds, patch
apply-checks and contains offset consumption with no per-frame
front-erase remaining in either streaming path.
