# The .fls format, version 0.1

> Status (2026-12-24, wave115, docs/WAVE115_AUDIT.md; live
> status only, normative text below governs): format 0.1
> pre-release, may still change, 1.0 freeze not done
> (blockers: docs/ROADMAP.md M5, incl. decoder-leniency
> decisions and conformance regeneration at freeze).
> Implemented in 0.1 incl. section history, sparse-PCM,
> synth, bundled C4/C5, swap-order, coefficient-inheritance
> form 0 only, and method-3 mode-3 bundle/mlp48 union
> (whole-file effect unmeasured; scoped leaf-bits
> measurement in docs/NEURAL.md). Forms 1-3 (allocated D7 /
> inheritance codebook / D5) and the D4 bundled-flag
> combination are refused by current decoders.
> tools/pydecoder.py parity is CI-checked on 17 valid / 13
> invalid conformance vectors; the 2026-12-15 cross-check
> and 2026-12-16 independent-decoder proof in the intro are
> scoped historical (format additions since are specified
> in their sections). PCM SHA-256 is absent (all-zero) in
> streaming encodes and unverified by range decoding.
> Current queue (docs/PLAN.md items 1-6): held-out e8
> re-measure to 33/33 (26/33 verified at wave-115 audit, pin
> `2c671d4` pre-h48, partial, not a total, runner stopped, remaining 7 blocked (BENCHMARKS);
> measures that pin only, not current main/h48) -> form-2
> inheritance -> AI corpus-449 -> D7+D4 -> D5 -> F7/F1
> screen -> E2, gated on RAM/heavy-work slot.

Normative specification of the FlitzSound lossless audio format as
implemented by the reference codec in `core/`. Version 0.x is pre-release:
the format may still change, and files written by 0.x encoders are not
guaranteed to be readable by 1.0 decoders. From 1.0 on, this document is
the contract and the reference decoder is its executable form.

This document was cross-checked field by field against
`core/src/codec.cpp` / `core/src/flitzsound_c.cpp` on 2026-12-15 for
freeze readiness, and the entropy context models, binary range coder
and adaptive cascade are specified below by self-contained normative
pseudocode (including the normative appendix tables:
bitplane correction, and the bitplane local-max and
cross local-max tables added 2026-12-16/17),
sufficient to write an independent decoder from this document alone.
That was proven on 2026-12-16 by `tools/pydecoder.py`, a pure-Python
decoder written from this document without consulting the reference
codec source, and it is kept in parity since: it decodes all 17
valid conformance vectors bit-exactly (including the sparse-PCM
mode-5 lanes, the kind-6 synth program added 2026-12-17, the
section-history vector added 2026-12-19, the method-3 mode-3
vectors added 2026-12-19, and the bundled C4/C5 escape and swap-inherit
vectors added 2026-12-20),
rejects all invalid ones, and matches the reference CLI's PCM
byte-for-byte on real-music effort-6 encodes (pop, Komiku, Haydn).
Ambiguities that exercise exposed (signed-value encoding, stream
order and decorrelation inverses, predictor reconstruction, pitch
residual sequence, entropy-header presence, bitstream underflow,
seek-entry bounds, correction-factor rounding) are now stated
explicitly below. Remaining freeze blockers are listed in
docs/ROADMAP.md (M5).

Design rules, learned from FLAC (RFC 9639), Ogg/Opus (RFC 7845) and
Matroska (RFC 9559):

- Explicit versioning with must-understand vs may-ignore feature flags.
- Frames are independently decodable and self-describing, except in
  section-history files (must-understand bit 0, "Section history"
  below), whose kind-7 leaves may reference decoded PCM before their
  frame; the seek table is an optimization, never the sole key to
  the audio.
- Integer-only, fully specified decoding: bit-exact PCM on every platform.
- Fail closed: corruption is detected (CRC-32C per frame; SHA-256 of
  the canonical PCM on whole-file encodes -- streaming encodes
  carry an all-zero/unknown hash and range decoding does not
  verify the whole-file hash) and reported, never silently
  decoded into wrong samples.
- Bounded everything: a decoder can cap allocations before trusting any
  length field.

## File layout

```
header (header_len bytes)
frame record 0
frame record 1
...
```

There are no trailing bytes: a decoder must refuse bytes after the
final frame record (for known-total files, after the frames covering
`total_samples`; for unknown-total files, any trailing partial record).

### Header

All integers are little-endian. Bitstreams inside frame payloads are
MSB-first: the first bit written is the most significant bit of the
first payload byte. A signed value stored in `w` bits in a frame
payload (constant, verbatim and warm-up values) is two's complement
in exactly `w` bits. A frame payload is zero-padded to a byte boundary
at the end. Leniency pinned for 0.1: encoders must write zero padding
bits; decoders do not verify padding bits and ignore any unconsumed
bits at the end of a payload (arithmetic payloads inherently end
with ambiguous trailing bits, and payload CRC + PCM hash already
bind the meaningful content). A payload that ends before every
field, segment and residual it declares has been read is refused
(bitstream underflow).

Exp-Golomb codes used in frame payloads: unsigned `ue(v)` is
`floor(log2(v+1))` zero bits followed by `v+1` in binary (so
`ue(0) = 1`, `ue(1) = 010`, `ue(2) = 011`). Signed `se(v)` maps
`0, +1, -1, +2, -2, ...` to `ue(0), ue(1), ue(2), ue(3), ue(4), ...`.
Decoders must refuse `ue` codes with more than 63 leading zeros, and
must range-check the 64-bit decoded value before narrowing it to a
smaller integer type (crafted values must not wrap into range).

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 8 | Magic: `46 4C 53 4E 44 00 00 01` ("FLSND\0\0\1") |
| 8 | 2 | Format major version (0) |
| 10 | 2 | Format minor version (1) |
| 12 | 4 | Must-understand feature flags (bit 0 = section history, below; unknown bits = refuse) |
| 16 | 4 | May-ignore feature flags (encoders write 0 until a bit is allocated; decoders ignore unknown bits) |
| 20 | 4 | Header length in bytes, including this fixed part |
| 24 | ... | Metadata blocks (TLV) up to header length |

Decoders refuse any major version other than 0 and any unknown
must-understand flag bits. Bit 0 is section history (below): a
decoder that does not implement it must refuse the file at the
header, before decoding any frame.

Version semantics, pinned for the 0.1 preview: in the 0.x series a
minor-version bump may change decode semantics, including the
learned tables below, so a decoder must refuse a file whose minor
version is newer than the newest minor it implements, rather than
guess. Files of an older or equal minor parse normally (metadata
inspection works), but decoding additionally requires the
TableVersion block to match the decoder's own learned tables
("Table version" below). May-ignore flag bits are ignored by
definition; a may-ignore bit may only ever be allocated to a
feature whose absence still yields correct PCM. Anything
decode-affecting must instead use a must-understand bit, a critical
metadata block, or a minor-version bump. Encoders write may-ignore
as 0 until a bit is allocated in this document. Header length must be
at least 24 and at most 64 MiB; decoders must refuse larger headers
before allocating (the reference streaming decoder applies the same
cap while the header is still arriving).

Metadata block: `u32 type`, `u32 length`, payload. Types with the high bit
set are critical: an unknown critical block must be refused; unknown
optional blocks are skipped. Blocks must exactly tile the header after
the fixed part: a truncated block header or a block overrunning the
header length is refused. StreamInfo is required and must be the first
block. StreamInfo, Tags, SeekTable, Picture and TableVersion are
singletons: a
second block of any of those types must be refused. Padding may
repeat.

| Type | Name | Payload |
| --- | --- | --- |
| `0x80000001` | StreamInfo (required, first) | see below |
| `0x00000002` | Tags | `u32 count`, then per tag `u32 length` + UTF-8 `NAME=value` |
| `0x00000003` | SeekTable | `u32 count`, then per entry `u64 sample_offset`, `u64 byte_offset` (relative to first frame record), `u32 frame_samples` |
| `0x00000004` | Padding | ignored; allows in-place tag edits |
| `0x00000005` | Picture | `u32 mime_length`, MIME bytes, then image bytes (see below) |
| `0x80000006` | TableVersion (critical, required for decoding) | `u32 table_version`, 32-byte SHA-256 table hash (see "Table version") |

### Table version

Several entropy stages use decoder-known learned constants (the
bitplane correction table, the enhanced/local-max and cross
local-max tables, and the method-3 bundle/mlp48 tables, in the
appendices below). Changing any of those values changes what a
given payload decodes to, so the tables are part of the format and
every file must name the table set it was coded with. The critical
TableVersion block does so: `u32 table_version` (monotonic, starts
at 1) plus the 32-byte SHA-256 of the canonical table identity
(comment-stripped, whitespace-collapsed table headers in a fixed
order; `tools/learned_table_id.py` in the reference repository is
the normative generator/checker).

Decoder rules: a decoder must refuse to decode a file that has no
TableVersion block (pre-preview files, whose tables are unknowable),
and must refuse a file whose table version or hash differs from
its own tables, naming both versions where possible. Refusal
happens at the header, before any frame is decoded, on every decode
surface (whole-file, range and streaming); metadata inspection
(probe/info) may still read such files. Because the block is
critical, decoders predating it refuse preview files at the header
instead of decoding them with whatever tables they carry.

Encoder/change rules: any change to a learned-table value, or to
any other decoder-known constant or decode arithmetic, is a format
change requiring a table-version increment, a minor-version bump,
regeneration of the conformance vectors, and a note in this
document. The table hash is regenerated by the checker script and
verified in CI, so a table change that forgets the bump fails the
build rather than silently breaking existing files. A future
decoder may retain older table sets and select by table version;
the 0.1 preview decoder implements exactly one.

Tags: each tag must contain `=` with a non-empty name before it, and
the block must end exactly after the last tag; violations are
refused. Leniency pinned for 0.1: name and value must be valid
UTF-8 (overlong forms, surrogates and code points above U+10FFFF
refused) because tag bytes are handed to player UIs and other
metadata consumers; encoders must refuse invalid UTF-8 and names
containing `=`. Name case is preserved as written and compared
case-insensitively (Vorbis-comment semantics).

SeekTable: the block length must be exactly `4 + 20 * count`. A
non-empty table describes *every* frame record, in order: the first
entry is at sample offset 0 and byte offset 0, sample offsets are
contiguous (`next.sample_offset = prev.sample_offset +
prev.frame_samples`, each `frame_samples` in 1..2^20), byte offsets
increase by at least 13 (a 12-byte record header plus a non-empty
payload), and when `total_samples` is known the last entry ends
exactly at it. An empty or absent table means "no table": decoders
scan frame records instead. Contiguity is validated when the header
is parsed, and every decode surface (full, range and streaming)
additionally verifies that a non-empty table agrees *exactly* with
the frame-record chain -- entry count, sample offsets, byte offsets
and frame lengths -- refusing the file otherwise. The table is
untrusted metadata and must never steer a decoder to wrong audio;
range decoding in particular must not trust an entry it has not
verified against the record chain, and must not allocate its output
from the header total before the frames covering the range have
been located, CRC-verified and decoded.

Picture block: at most one per file. `mime_length` must be 1..64.
The image must be JPEG, PNG or WebP, identified by magic bytes
(`FF D8 FF`; the 8-byte PNG signature `89 50 4E 47 0D 0A 1A 0A`;
`RIFF....WEBP`); the stored
MIME string must be present and exactly the matching `image/jpeg`,
`image/png` or `image/webp`, and the image must be at most 2 MiB and
non-empty. Decoders must refuse a picture block that violates any of
these (bad magic, missing/mismatched MIME, oversize, duplicate block)
rather than handing untrusted bytes to an image decoder. Image
dimensions are not parsed by the reference decoder. Pinned rule:
the codec never decodes the image; any consumer that does must
apply its own dimension/pixel-count caps before handing the bytes
to an image decoder (a 2 MiB compressed image can still declare
extreme dimensions). Adding encoder/decoder dimension refusal is a
tracked preview blocker, not yet implemented. There is no URL form:
pictures are always inline, and decoders never fetch network
resources named by file metadata.

StreamInfo payload (exactly 54 bytes): `u32 sample_rate`
(1..768000), `u8 channels` (1-8), `u8 bits_per_sample` (8/16/24/32),
`u32 channel_mask` (WAVEFORMATEXTENSIBLE assignments, 0 = unset;
leniency pinned for 0.1: a set mask may use only the 18 defined
speaker positions and must name exactly `channels` positions,
otherwise the file is refused; encoders must refuse an inconsistent
mask, and WAV importers should drop an inconsistent source mask to
unset rather than propagate it), `u64 total_samples`
(per channel; 0 = unknown length, for streaming encodes. Decision,
2026-12-18: an empty file also has total 0 and the two are
indistinguishable by design — no separate empty marker in 0.1, and
1.0 keeps this unless a must-understand flag is allocated for it.
Decoders therefore read frame records to end of input when total is
0, and range decoding, which needs a known total to bound the
request, accepts only the empty range at sample 0 for such files),
`u32 frame_samples` (1..2^20; the encoder's nominal frame size —
individual frame records may differ from it, e.g. the final frame or
an effort-10 archival epoch trial partition, and decoders accept any
record size in 1..2^20; a non-empty seek table declares every
record's exact size), 32-byte SHA-256 of the
canonical PCM (all zero = unknown, for streaming encodes; a present
hash is verified after full decoding, and by streaming decoders at
end of stream, even when total is 0).

Canonical PCM: interleaved, little-endian, signed, exactly
`bits_per_sample/8` bytes per sample. 8-bit samples are signed in the
canonical form even though WAV stores them unsigned. SHA-256 is
FIPS 180-4.

Tags use Vorbis-comment semantics: UTF-8, case-insensitive names, repeated
fields allowed. Core field names are defined normatively in
[ARCHITECTURE.md](ARCHITECTURE.md#metadata).

### Frame records

| Size | Field |
| --- | --- |
| 4 | Samples per channel in this frame (1 .. 2^20) |
| 4 | Payload length in bytes |
| 4 | CRC-32C of the payload |
| ... | Payload bitstream (MSB-first) |

CRC-32C is the Castagnoli CRC: reflected polynomial `0x82F63B78`,
initial value `0xFFFFFFFF`, final XOR `0xFFFFFFFF`, computed over the
payload bytes only. Decoders must verify it before decoding the
frame. A payload length that overruns the file is refused; a
zero-length payload cannot decode and is refused. Payload length is
also capped, normatively, at
`channels * record_samples * ((bits_per_sample + 8) / 8) + 65536`
where `record_samples` is the samples per channel in this frame
record (not StreamInfo's nominal `frame_samples`)
bytes (PCM bytes plus one byte per sample per channel of expansion
headroom plus 64 KiB of header slack; the reference encoder's
exact-size portfolio includes verbatim leaves and never approaches
it). Decoders must refuse a record claiming more as soon as its
12-byte header is read — a streaming decoder in particular must
never buffer toward an untrusted payload length. When
`total_samples` is known, frame records must cover it exactly:
a frame overrunning the total, or end of file before the total is
covered, is refused.

Frames are independently decodable: prediction history never crosses a
frame boundary, so seeking is decode-from-frame-start and discard, and a
damaged frame never poisons its neighbours. Frame size is therefore the
seek granularity and error-containment unit. The one exception is a
section-history file (must-understand bit 0): its kind-7 leaves may
reference decoded PCM up to 2^23 samples before their frame, so frames
decode in order with a bounded retained history, seeking decodes
forward from the start of the file, and a damaged frame can poison
later section references. Encoders set the flag only when a winning
leaf actually references history, so ordinary files keep the
independent-frame guarantee byte-for-byte. The reference encoder's
auto policy (non-normative; explicit sizes always override) targets
~0.37 s frames at effort 0-4, ~1.5 s at effort 5, ~3 s at effort 6-7
and ~6 s at effort 8-9, scaled with sample rate (65536 / 131072 /
262144 samples at 44.1-48 kHz for efforts 5 / 6-7 / 8-9); effort 10
whole-file encodes exact-trial frame partitions per ~24 s archival
epoch (nominal 1048576 at 44.1-48 kHz, records varying within the
file) and effort 10 streaming uses ~12 s frames. The nominal size is
declared in StreamInfo; whole-file encodes also write a seek
table with per-frame offsets (empty for zero samples), while
streaming encodes write no SeekTable block.

### Frame payload bitstream

- `u3` decorrelation mode (modes 1-4 are valid only for
  2-channel streams and must be refused otherwise; mode 5 is the
  sparse-PCM pre-transform wrapper specified in "Sparse-PCM
  pre-transform" below, whose inner payload is a complete plain
  frame payload with mode 0-4; mode 6 is the DP-segmented frame
  and mode 7 the swapped-order frame, both specified below, whose
  inner decorrelation mode 0-4 follows immediately):
  - 0: independent channels
  - 1: mid/side — `side = L-R`, `mid = R + floor(side/2)`
  - 2: left/side — `left = L`, `side = L-R`
  - 3: right/side — `right = R`, `side = L-R`
  - 4: generalized — signed Exp-Golomb coefficient `k` (Q10, -2048..2048;
    out-of-range values must be refused) follows; `side = L - floor(k*R/1024)`, `mid = R + floor(side/2)`
  - 5: sparse-PCM pre-transform wrapper (see below); the rest of
    this section describes the plain payload it wraps, and plain
    frames (modes 0-4) are byte-identical to the pre-wrapper format
  - 6: DP-segmented frame (see below); a `u3` inner decorrelation
    mode 0-4 follows (with the generalized coefficient when the
    inner mode is 4), then per stream the wasted-bits count and a
    list of segment-tree intervals tiling the frame
  - 7: swapped-order frame (see below); a `u3` inner decorrelation
    mode 0-4 follows (with the generalized coefficient when the
    inner mode is 4), then stream 1's wasted-bits count and
    segment tree, then stream 0's. Valid only for 2-channel
    streams; decoders must refuse it otherwise, and refuse an
    inner mode above 4

  Streams are stored sequentially, each stream's segment tree
  complete before the next stream begins. In mode 0 the streams are
  the channels in channel order. In modes 1 and 4 the first stream
  is `mid` and the second is `side`; in mode 2 the first is `left`
  and the second is `side`; in mode 3 the first is `right` and the
  second is `side`. After wasted-bits shift-back (below), the
  inverse transforms are: mode 1, `R = mid - floor(side/2)`,
  `L = R + side`; mode 2, `R = left - side`; mode 3,
  `L = right + side`; mode 4, `R = mid - floor(side/2)`,
  `L = side + floor(k*R/1024)`. (All divisions here are floor
  divisions, including for negative `side`.)
- Then, per stream (2 for stereo modes, `channels` for mode 0):
  `u5` wasted-bits count `w` (`w` < stream bit width; decoders must
  refuse `w` >= stream bit width), followed by one segment tree coding
  the stream values arithmetic-shifted right by `w` (in a mode-6
  frame, by the interval list below instead of a single tree). The encoder sets
  `w` to the common trailing-zero-bit count of the stream (e.g. 8 for
  16-bit content padded to 24-bit), capped at both `width-1` and 31
  (the u5 field cannot represent the 32/33 that a silent 32-bit
  stereo stream would otherwise produce); decoding shifts left by `w`.
  Stream bit widths before wasted-bits removal: mode 0 `bps`; mode 1
  `bps+1, bps+1`; modes 2/3 `bps, bps+1`; mode 4 `bps+1, bps+2`.
  Every signed value inside the segment tree (constant, verbatim,
  warm-up) is stored in the effective width `width - w`, and every
  reconstructed stream value must fit that signed width; decoders
  must refuse values outside it (this also bounds predictor history
  for crafted files).

### DP-segmented frame (mode 6)

Added 2026-12-20 (C8, docs/EXTREME.md; decoders predating it
refuse mode 6, failing closed). Layout: `u3` mode = 6, `u3` inner
decorrelation mode 0-4 (refused above 4, and modes 1-4 refused
for non-stereo frames, exactly as plain frames), the generalized
coefficient `se(k)` when the inner mode is 4, then per stream:
`u5` wasted-bits count as in plain frames, unsigned Exp-Golomb
`interval_count - 1`, and for each interval in order unsigned
Exp-Golomb `interval_len - 1` followed by one segment tree (below)
coding exactly `interval_len` stream values at that interval's
offset. Intervals tile the frame exactly: `interval_count` must
be at most `frame_samples`, every `interval_len` at least 1, and
their sum must equal `frame_samples`; decoders must refuse any
violation (overrun or shortfall) before trusting later fields.
Predictor history, warm-up, cross-residual retention and
section-history rules are exactly as in plain frames, with
segment offsets frame-relative: an interval boundary is a segment
boundary, not a frame boundary, so history crosses it as it does
a dyadic split boundary. Encoders emit mode 6 only at effort >= 8
for frames of at least 131072 samples, admitted per frame by
exact coded size against the plain payload (all mode/count/length
syntax charged), so material where DP segmentation does not win
encodes byte-identically to the plain format.

### Swapped-order frame (mode 7)

Added 2026-12-20 (wave-6 C5 reverse, docs/EXTREME.md "C-series
deeper (wave 6)"; decoders predating it refuse mode 7, failing
closed). Layout: `u3` mode = 7, `u3` inner decorrelation mode
0-4 (refused above 4; the frame is refused for non-stereo
streams), the generalized coefficient `se(k)` when the inner
mode is 4, then the two streams in swapped order: stream 1's
`u5` wasted-bits count and segment tree first, then stream 0's.
Stream identities, bit widths, entropy metadata and
section-history stream indices are unchanged; only the decode
order changes. Consequently the cross-residual context, the
kind-5 cross-channel FIR reference and the bundled-C5 partner
for stream 0 are taken from stream 1 (the first decoded
stream), and stream 1 has no partner: a kind-5 leaf or a
bundled-C5 leaf in the first decoded stream must be refused,
exactly as in stream 0 of a plain frame. Wasted-bits shift-back
of the first decoded stream is deferred until both streams are
decoded, as in plain frames. Encoders emit mode 7 only at
effort >= 5 for stereo frames of at least 8192 samples, admitted
per frame by exact coded size against the plain payload, so
material where swapping does not win encodes byte-identically
to the plain format. Mode 7 does not nest: the sparse-PCM
wrapper's inner payload remains modes 0-4, and a mode-7 inner
payload must be refused there.

### Sparse-PCM pre-transform (mode 5)

Added 2026-12-17 (format 0.1 is pre-release; decoders predating it
refuse mode 5, failing closed). A mode-5 frame payload codes PCM
that an exactly invertible pre-transform has moved into the
coordinates its quantization history left it in — block-quantized,
companded, or upsampled material, where plain LPC prediction wastes
bits on grid noise (measured slice wins and the exact-admission
rule are in docs/CODEC.md, "Sparse-PCM lane"). Layout:

- `u3` mode = 5, then `u3` lane (value 7 must be refused;
  lanes 4-6 added 2026-12-18, decoders predating them refuse
  lanes above 3, failing closed):
  - 0: block grid. `ceil(frame_samples / 512)` `u4` values `w[b]`,
    one per consecutive 512-sample block (the last block may be
    short). The inner payload codes quotients `q = x / 2^w[b]` for
    every channel jointly (the same `w` for all channels in a
    block); decoding reconstructs `x = q * 2^w[b]`. `w[b]` is at
    most 15 by construction of the field. Encoders set `w[b]` to
    the block's common trailing-zero-bit count across channels,
    capped at 15 (a silent block has `w = 15`); decoders do not
    verify that choice, only that reconstructed samples fit the
    declared bit depth (below).
  - 1: mu-law index, 2: A-law index. No parameters. Valid only
    for 16-bit streams; decoders must refuse these lanes at other
    bit depths. The inner payload codes `q = index - floor(N/2)`,
    where `index` is the sample's position in the sorted G.711
    decode level table and `N` is the table size (255 mu-law —
    zero has two codes, one unique level — so the offset is 127;
    256 A-law, offset 128). Decoding reconstructs
    `x = levels[q + floor(N/2)]` and must refuse `q` values whose
    index falls outside the table. Level tables are generated by
    the G.711 decode formulas: for mu-law code `c` in 0..255,
    `u = ~c & 0xFF`,
    `level = sign * (((((u & 0x0F) << 3) + 0x84) << ((u >> 4) & 7)) - 0x84)`
    with `sign = -1` if `u & 0x80` else `+1`; for A-law code `c`,
    `u = c ^ 0x55`, `exp = (u >> 4) & 7`, `mant = u & 0x0F`,
    magnitude `(mant << 4) + 8` if `exp = 0`, `(mant << 4) + 0x108`
    if `exp = 1`, else `((mant << 4) + 0x108) << (exp - 1)`, with
    the same sign rule. The table is the sorted set of levels over
    all 256 codes.
  - 4: mu-law index scaled, 5: A-law index scaled. As lanes 1/2
    but valid only for bit depths above 16 (decoders must refuse
    these lanes at 16 bits or below); decoding reconstructs
    `x = levels[q + floor(N/2)] * 2^(bits-16)` — a companded
    source stored in a 24/32-bit container.
  - 6: block grid, 256-sample blocks. As lane 0 with
    `ceil(frame_samples / 256)` `u4` values, one per consecutive
    256-sample block, for material quantized on a finer block
    period than 512.
  - 3: decimation. `u2` mode (all four values are valid):
    0 = repeat-by-2 (`x[2j] = x[2j+1] = q[j]`), 1 = repeat-by-4
    (`x[4j..4j+3] = q[j]`), 2 = zero-stuffed-by-2 (`x[2j] = q[j]`,
    `x[2j+1] = 0`), 3 = linear-interpolation-by-2 (`x[2j] = q[j]`,
    `x[2j+1] = floor((q[j] + q[j+1]) / 2)` for `j + 1 < tlen`,
    and the frame-final odd sample `x[frame_samples-1] = q[tlen]`,
    stored explicitly as one extra inner sample because in
    globally interpolated material it is the midpoint toward the
    next frame's first even sample). The inner payload codes `q`,
    of length `tlen = frame_samples / factor` (factor 4 for
    mode 1, else 2), plus the extra sample for mode 3; decoders
    must refuse a frame length not divisible by the factor.
- Then zero padding to the next byte boundary (padding bits are
  not verified, as elsewhere), then the inner payload: a complete
  plain frame payload (mode 0-4) coding the transformed PCM at the
  same channel count and bit depth, with `frame_samples` samples
  for lanes 0-2 and 4-6 and `tlen` (plus the extra final-odd sample for
  decimation mode 3) for lane 3. A nested mode 5 inside the
  inner payload must be refused (it is not a plain mode). An empty
  inner payload must be refused. Unconsumed bits at the end of the
  inner payload are ignored, as for plain payloads.
- Every reconstructed sample must fit the declared signed bit
  depth; decoders must refuse the frame otherwise (this bounds
  grid shift-back and interpolation for crafted files).

Encoder admission is exact and non-normative in effect: a lane is
emitted only when the complete wrapped payload is strictly smaller
than the plain payload for the same frame, so material no lane
applies to — or where a lane does not win — encodes byte-identically
to the pre-wrapper format.

Segment tree node: `u1` split flag. If 1, two child nodes follow covering
the first `floor(len/2)` and remaining samples. Splitting a segment
of length < 2 is invalid, and decoders must refuse trees deeper than
32 levels, counting the root segment as depth 0 (so a leaf at depth
33 or more is refused; the reference encoder splits to depth at
most 10, for a 2^20-sample frame split to 1024-sample leaves at
effort >= 8). If 0, a leaf:

- `u3` predictor kind: 0 constant, 1 verbatim, 2 fixed, 3 LPC, 4 pitch+LPC,
  5 cross-channel FIR + LPC (second decoded stream of a 2-channel
  frame only, including mode 0 and swapped mode 7, where it is
  stream 0; kind 5 anywhere else is invalid and must be
  refused), 6 MDL synth program + LPC/cascade on the model residual
  (below), 7 bar template + LPC (below).
- Constant: one signed value in effective stream bit width.
- Verbatim: `len` signed values in effective stream bit width.
- Fixed: `u2` order-1 (orders 1-4; coefficients are the binomial
  predictors `[1]`, `[2,-1]`, `[3,-3,1]`, `[4,-6,4,-1]`).
- LPC: `u6` order (1-32, or 0 for the coefficient-inheritance
  escape below; 33-63 must be refused), `u5` shift
  (8-20; other values must be refused), then `order` signed
  Exp-Golomb quantized coefficients. Prediction is
  `floor((sum q_i * x[n-1-i] + 2^(shift-1)) / 2^shift)`.
  Coefficient L1 norm must satisfy `sum |q_i| <= min(64 * 2^shift, 2^22)`,
  which bounds decoder accumulation inside int64 for any legal input;
  individual coefficients outside ±2^22 must be refused before
  narrowing.
- Coefficient inheritance (kind 3, order 0; added 2026-12-20,
  wave-6 C12, docs/EXTREME.md "C-series deeper (wave 6)";
  decoders predating it refuse order 0, failing closed): `u6`
  order = 0, then `u2` form. Form 0 inherits the order, shift
  and coefficients of the most recent LPC-bearing leaf (kind 3,
  4, 5 or 7, including an inheriting leaf) earlier in decode
  order in the same stream and the same frame; the state resets
  at each stream and each frame, and persists across DP-mode-6
  interval boundaries within a stream. No shift or coefficient
  fields follow; NLMS flags, warm-up (need = inherited order)
  and residuals are exactly as in a kind-3 leaf with those
  coefficients. Form 0 with no predecessor in the stream, and
  forms 1-3 (reserved), must be refused. Encoders emit form 0
  only at effort >= 5, admitted per leaf by exact coded size.
- Pitch+LPC: unsigned Exp-Golomb `lag-16` (lag 16-4096; larger lags
  must be refused), signed Exp-Golomb gain (Q10, -2048..2048), then
  LPC fields as above. The pitch residual
  `e[n] = x[n] - floor((gain * x[n-lag] + 512) / 1024)` is LPC-predicted.
- Bar/section template + LPC (kind 7): unsigned Exp-Golomb
  `lag-4097`, signed Exp-Golomb gain (Q10, -2048..2048), then LPC
  fields as above. Identical reconstruction to kind 4 with the
  longer lag. Without the section-history flag the lag is
  4097-1048576 (larger lags must be refused) and the template sample
  `x[n-lag]` is already-decoded history in the same frame (the
  warm-up rule below covers segments whose history would reach
  before the frame start), so frames remain independently decodable.
  With the flag the lag may reach 8388608 (2^23) and the template
  sample is the stream-coordinate value at absolute position
  `n-lag` as defined under "Section history" below, which may lie
  in an earlier frame. Encoders emit kind 7 only at effort >= 8,
  admitted per leaf by exact coded size; decoders must accept it at
  any position the warm-up rule makes well-defined.
- Cross-channel FIR + LPC (kind 5): LPC fields as above, then 8 signed
  Exp-Golomb cross coefficients. Prediction adds
  `sum c_i * ref[n-i]` (i = 0..7) inside the same shifted sum, where
  `ref` is the first decoded stream's wasted-bit-shifted values;
  reference samples before the frame start are zero. The L1 bound applies to own
  plus cross coefficients together.
- Synth program (kind 6, added 2026-12-17; decoders predating it
  refuse kind 6, failing closed): `u2` sub-block size code
  (0/1/2 = 1024/2048/4096 samples; code 3 must be refused). The
  segment is partitioned into consecutive sub-blocks of that size
  (the last may be short); for each, in order: `u1` admission flag.
  If set: `u4` partial count minus 1 (1-16 partials), `u5`
  coefficient shift plus 6 (shift -6..25; shift above 24 must be
  refused), then per partial a frequency code in `log2(B*64)` bits
  (16/17/18 for B = 1024/2048/4096; code 0 and codes >= B*64 must
  be refused) and 6 coefficients, each `u12` value minus 2048
  (signed 12-bit, order a0,a1,a2,b0,b1,b2). After the sub-blocks:
  `u6` LPC order (0-32; above 32 must be refused); if order > 0,
  `u5` shift (8-20) and `order` signed Exp-Golomb coefficients
  under the same L1 bound as kind 3. The model and reconstruction
  are defined under "Synth model" below; the coded sequence is
  `e[n] = x[n] - model[n]`, LPC-predicted when order > 0 and fed
  to the cascade directly when order = 0.
- For kinds 2-7: `u1` NLMS flag. If set: one NLMS stage, then
  `u1` second-stage flag; if that is set, a second cascaded NLMS
  stage over the first stage's errors. Each stage is either classic
  — `u3` order code 0-5 (orders 8/16/32/64/128/256) and `u3`
  step-size code (mu Q14 values 512/1024/2048/4096/6144/8192/12288/
  16384) — or the fine-mu escape: order code 6, then a `u3` classic
  order code (0-5; 6-7 must be refused, so the escape cannot nest)
  and a `u4` fine-mu code for mu Q14 values 256/384/512/768/1024/
  1536/2048/3072/4096/5120/6144/7168/8192/10240/12288/14336.
  Order code 7 must be refused. Encoders emit the escape only for
  mus outside the classic table (16384 is classic-only), admitted
  per leaf by exact coded size including the escape's 4 extra
  header bits; decoders must accept either encoding of a mu that
  appears in both tables. Decoders predating the escape refuse
  escape leaves instead of misdecoding them. Then — whether or not the second
  stage is present — `u1` sign-sign third-stage flag; if set, `u3`
  order code and `u3` step code for a sign-sign adaptive stage
  (`w += step * sign(error) * sign(past)`, Q14 weights, clamped to
  ±2^17 scaled down for orders above 32) over the previous stage's
  errors. Order codes 0-5 are the classic orders 8/16/32/64/128/256
  with step codes for steps 2/4/8/16/32/64/128/256. Order codes 6
  and 7 are the archival long sign-sign stage (orders 512 and 1024;
  encoders emit it only at effort >= 9, admitted per leaf by
  exact coded size): there the step code is reinterpreted — codes
  0-3 are dense steps 1/2/4/8 for a single 512/1024-tap filter, and
  codes 4-6 are combiner base steps 2/4/8 for a sign-sign combiner
  over sub-filters of orders {order/16, order/4, order} (see
  "Adaptive cascade" below); step code 7 with order code 6/7 must be
  refused. The backward-adaptive cascade over primary residuals is
  integer-only and decoder-mirrored; its exact update equations are
  the normative pseudocode in "Adaptive cascade" below.
- Warm-up samples: leading segment samples whose predictor history would
  reach before the frame start are stored verbatim (signed, effective
  stream bit width). Count is `max(0, min(len, need - segment_offset))` where `need`
  is the predictor order (kinds 2/3/5/6) or `lag + order` (kinds 4/7). Segments
  not at the frame start normally store no warm-up: history comes from
  already-decoded samples in the same frame. The one exception is a
  kind-7 leaf in a section-history file: its count is
  `max(0, min(len, need - segment_absolute_position))`, because its
  history reaches back to absolute position 0, not to the frame
  start. All other kinds keep the frame-relative rule even in
  section-history files.
- Residuals for the remaining samples, entropy coded (below). The
  entropy header is present even when warm-up covers the whole
  segment and zero residuals remain. (Constant and verbatim leaves
  have no entropy header; kinds 2-7 always do, coding exactly
  `len - warm` residuals.)

Reconstruction for kinds 2, 3 and 5: coefficients apply most-recent
first (`q_0` multiplies `x[n-1]`, `q_1` multiplies `x[n-2]`, and so
on, where `x` is this stream's already-decoded wasted-bit-shifted
values in this frame), the primary residual recovered from the
cascade (or the coded residual directly, when no cascade is
present) is added to the prediction, and the result must fit the
effective stream width. Fixed prediction is the unshifted
coefficient sum; LPC prediction is the shifted sum given above;
kind 5 adds `sum c_i * ref[n-i]` to that same shifted sum before
the rounding shift, i.e.
`floor((sum q_i*x[n-1-i] + sum c_i*ref[n-i] + 2^(shift-1)) / 2^shift)`,
where `ref` is the first stream's wasted-bit-shifted values (before
its shift-back) and `ref` samples before the frame start are zero.
For kinds 4 and 7, the pitch/template-residual sequence
`e[n] = x[n] - floor((gain*x[n-lag] + 512) / 1024)` is what the LPC
predictor and cascade operate on: the decoder first derives `e`
for the `order` positions before the first coded sample from the
already-decoded `x` (the warm-up rule guarantees those positions
are at or after `lag`), then for each coded sample reconstructs
`e[n]` as LPC prediction plus primary residual and
`x[n] = floor((gain*x[n-lag] + 512) / 1024) + e[n]`, checking `x[n]`
against the effective width as above. In a section-history file,
positions in these formulas are absolute file positions and `x[p]`
for a position `p` before the current frame is the
stream-coordinate value defined below; the warm-up rule then
guarantees every referenced position is at or after 0.

#### Section history (must-understand bit 0)

Added 2026-12-19 (B12 section graph, docs/LIBRARY_MODEL.md
prototype 5): verse/chorus sections repeat tens of seconds apart,
beyond any frame, so kind 7 generalizes from a bar template inside
one frame to a section template over the whole track. When
must-understand bit 0 is set:

- A kind-7 lag may be up to 2^23 samples. The template sample for
  absolute position `p = n - lag`, and the `x[m]` samples seeding
  the `e` history, are stream-coordinate values: if `p` lies inside
  the current frame, the already-decoded wasted-bit-shifted stream
  value; if `p` lies before the frame, the value the current
  frame's decorrelation mode (and generalized coefficient `k`, for
  mode 4) would produce from the decoded PCM at `p`, arithmetic-
  shifted right by the current stream's wasted-bits count
  (`floor(coord / 2^w)`). The two cases agree on the boundary: for
  in-frame positions the coordinate is a multiple of `2^w` by the
  wasted-bits definition, so the shifted coordinate is exactly the
  stream value. Defining the template in the current frame's
  coordinates is what makes the reference meaningful when the
  source frame chose a different decorrelation mode.
- Decoders retain decoded PCM history of at least the last
  `2^23 + 32` samples per channel (the lag cap plus the maximum
  LPC order, for `e`-history seeding) and decode frames in order.
  A reference reaching before the retained history or before
  absolute position 0 must be refused; the warm-up rule already
  excludes the latter for any leaf with coded residuals.
- Seeking/range decoding decodes forward from the first frame
  through the end of the requested range (every earlier frame is a
  potential dependency and is CRC-verified and decoded); streaming
  decoders retain the same bounded history. A non-empty seek table still
  describes the record chain exactly, but it no longer makes
  frames independently decodable.
- Sparse-PCM (mode 5) inner frames are frame-local even in
  section-history files: their kind-7 leaves use the frame-relative
  warm-up rule and the 2^20 lag cap, because transformed-domain
  history is not defined across frames.
- Encoders set the flag only when an admitted leaf actually
  references positions before its frame, and emit section
  references only at effort >= 8 in whole-file encodes (streaming
  encodes never set it). Material with no admitted section
  reference therefore keeps the independent-frame guarantee (and
  material with no section candidate at all encodes
  byte-identically to the pre-section format), and decoders
  predating the flag refuse flagged files at the header instead of
  misdecoding them.

#### Synth model (kind 6)

Synthesis is integer-only; every rounding below is normative.
Within an admitted sub-block of length `Lb` (the nominal size `B`,
or shorter for a segment-final sub-block), sample `i` (0-based) has
envelope coordinate `u = floor((2i - (Lb-1)) * 32768 / (Lb-1))` in
Q15 (`u = 0` when `Lb = 1`), and `u2 = floor(u*u / 32768)`. Each
partial has frequency `freq_code / (B*128)` cycles/sample. Its
oscillator starts at `(c, s) = (2^30, 0)` at `i = 0` and rotates
after every sample by the angle `theta = 2*pi*freq_code/(B*128)`:
`c' = floor((c*cos_t - s*sin_t + 2^29) / 2^30)`,
`s' = floor((s*cos_t + c*sin_t + 2^29) / 2^30)` using the old
`(c, s)` on both right-hand sides, where `(cos_t, sin_t)` is
`(cos theta, sin theta)` in Q30 from integer CORDIC: with
`inc = freq_code * 2^(25 - log2 B)` (theta in turns, Q32), if
`inc > 2^30` replace `inc` by `2^31 - inc` and negate the resulting
cosine; start `(x, y, z) = (652032874, 0, inc)` and for
`i = 0..30` apply `x, y = x -/+ floor(y / 2^i), y +/- floor(x / 2^i)`
(simultaneous update; upper signs when `z >= 0`, lower when
`z < 0`) and `z -=/+ atan_table[i]` with the same sign choice,
where `atan_table` is `atan(2^-i)` in turns Q32:
536870912, 316933406, 167458907, 85004756, 42667331, 21354465,
10679838, 5340245, 2670163, 1335087, 667544, 333772, 166886,
83443, 41722, 20861, 10430, 5215, 2608, 1304, 652, 326, 163, 81,
41, 20, 10, 5, 3, 1, 1. (652032874 is the reciprocal CORDIC gain
in Q30.) The partial contributes, in coefficient units,
`floor((env_a*c + env_b*s + 2^29) / 2^30)` per sample, where
`env_a = a0 + floor(a1*u/32768) + floor(a2*u2/32768)` and
`env_b = b0 + floor(b1*u/32768) + floor(b2*u2/32768)`. Contributions
sum over partials into `acc[i]`; the model sample is
`acc[i] * 2^shift` when `shift >= 0`, else
`floor((acc[i] + 2^(-shift-1)) / 2^(-shift))`. Non-admitted
sub-blocks have model 0. Reconstruction: `e` history for the
`order` positions before the first coded sample is
`x[m] - model[m]` inside the segment and `x[m]` before it (the
model is defined as 0 before the segment); each coded sample
reconstructs `e[n]` as LPC prediction (0 when order = 0) plus
primary residual, then `x[n] = e[n] + model[n]`, checked against
the effective width. Let `begin = offset + warm` (segment offset
plus warm-up length): the history check covers frame positions
`max(0, begin-order) .. begin-1` whether or not any coded
residuals remain; in particular, if warm-up covers the whole
segment, refuse if any `m` in `[0, offset+len)` has
`|x[m] - (model[m-offset] if m >= offset else 0)|` above the
bound below. Decoders must refuse any `e` value (history
or reconstructed) with magnitude above `2^min(eff_width+1, 40)`:
the model magnitude is attacker-controlled via the coefficient
shift, and the bound keeps LPC accumulation inside int64 for
crafted files (legitimate encoders keep `e` within it).

### Residual entropy coding

Coded residual magnitude is capped at 2^62: decoders must refuse
larger residuals from any method (legitimate residuals are bounded by
stream width plus predictor gain, far below the cap; it keeps
reconstruction arithmetic inside int64 for crafted files).

`u2` method:

- 0 = Rice: `u5` parameter `k` (0-31), then each residual mapped
  `r >= 0 ? 2r : -2r-1`, quotient in unary (zeros then a one), `k`
  remainder bits. Decoders must bound the quotient before shifting
  so the mapped value cannot wrap.
- 1 = context-adaptive binary arithmetic coding: unsigned Exp-Golomb
  payload length (at most 2^28 bytes; larger must be refused), then
  that many payload bytes copied bit by bit (segments start at
  arbitrary bit offsets, so no byte alignment is assumed). The
  arithmetic coder (15-bit probabilities, Witten-Neal-Cleary
  renormalization) and the context model (28 local-scale buckets
  from an integer EMA of |residual|, zero/sign/Exp-Golomb-length/
  suffix contexts, adaptation rate shift 5) are the normative
  pseudocode in "Binary range coder" and "Method 1" below.
  Leniency pinned for 0.1: a zero-length arithmetic or bitplane
  payload for a non-empty residual count, and a non-empty payload
  for an empty count, must be refused (the encoder never writes
  either; decoding from zero padding is not a valid file). The same
  rule applies to bundled C4/C5 and outlier-excess payloads.
- 2 = partitioned Rice: `u3` partition order `o` (0-7), then
  `2^o` partitions. Partition `p` covers residuals
  `[p * floor(count / 2^o), (p+1) * floor(count / 2^o))`, except the
  last partition, which extends to `count`. Each partition stores
  `u5` Rice parameter `k` followed by its Rice-coded residuals.
  `count` must be at least `2^o`; smaller counts must be refused.
  (The reference encoder only emits orders 1-6 and only for at
  least 256 residuals.)

- 3 = bitplane context arithmetic: `u6` maximum plane. If it is
  63, the bundled C4/C5 escape below follows instead of the
  mode/submode fields: the actual `u6` maximum plane (above 62
  invalid, must be refused), then `u1` has_c5, `u1` has_c4 and
  `u1` use_cross. Otherwise `u2` mode and, if mode is 3, a `u1`
  submode follow. Then unsigned
  Exp-Golomb payload length (at most 2^28
  bytes), payload bytes bit by bit. Zigzag residuals (`r >= 0 ? 2r : -2r-1`) are coded plane
  by plane MSB first, samples in order within each plane. Contexts
  key on plane bucket `min(plane, 23)`, own significance (a higher
  plane bit of the same sample was 1), previous-sample significance
  (including its bit in the current plane, already coded) and
  next-sample significance (higher planes only). A second model keys
  on plane bucket and the previous sample's higher-bit magnitude
  bucket (bit length of `prev_z >> (plane+1)`, capped at 7). SSE
  contexts key on plane bucket and primary probability bucket
  `min(15, p1 >> 11)` and initialise to their bucket centre
  `pb*2048 + 1024`, not 0.5; ISSE contexts (mode 1/2/3) also
  initialise to their bucket centre, not 0.5; primary,
  second-model and cross contexts initialise to 0.5 (mode-3
  warm-start contexts use the tables specified below).
  - Mode 0 (plain): mixed probability
    `(2*primary + second + SSE) / 4` in integer arithmetic, all
    contexts adapt with rate shift 5.
  - Mode 1 (enhanced): primary and second probabilities come from
    ICM count states instead of the adaptive contexts (which still
    adapt, rate shift 6, and select the SSE/ISSE bucket), the SSE
    term is an ISSE table additionally keyed by the primary
    context's last 3 coded bits, the mix passes through an integer
    ISSE logit stage whose two Q16 weights are selected by the
    primary count state, then through two decoder-known learned
    corrections (int8 logit deltas, step 1/64, integer odds
    scaling): the correction table keyed by (mixer-probability
    bucket `p_mix >> 10` x32, plane bucket x24, own significance)
    and the local-max table additionally keyed by the local-max
    bucket (neighbourhood higher-bit magnitude, x8). Both tables
    are reproduced normatively in the appendices (they are also the
    constants in `core/include/flitzsound/correction_table.hpp` and
    `core/include/flitzsound/enhanced_tables.hpp`); changing either
    is a format change. Enhanced contexts adapt with rate shift 6
    (ISSE table contexts rate shift 5).
  - Mode 2 (enhanced + cross, second decoded stream of a stereo
    frame only; refused elsewhere): as mode 1, plus an online
    cross-channel context `cross[plane bucket][cross bucket]`
    (adaptive, rate shift 5, init 0.5) mixed in before the ISSE
    logit stage: `p_mix = (2*count_prob(primary) +
    count_prob(second) + ISSE + 2*cross) / 6` (integer division).
    The cross bucket is `min(7, bit_length(cross_z >> (plane+1)))
    * 2 + bit(cross_z, plane)` where `cross_z` is the first decoded
    stream's coded residual (zigzag) at the same sample, retained
    by sample index
    for the whole frame (entropy-coded leaves only), or 16 when
    that sample has no coded residual (warm-up, constant or
    verbatim leaf). The local-max correction uses the
    cross-trained table `CROSS_LOCALMAX` (appendix; constant in
    `core/include/flitzsound/cross_localmax_table.hpp`) instead of
    `LOCALMAX`.
  - Mode 3 (probability bundle / mlp48 union): a `u1` submode
    follows the mode. Submode 0 is a soft-context,
    confidence-weighted probability bundle with warm starts and
    a significance-density delta table; submode 1 is the
    mode-1/2 enhanced probability plus an integer mlp48x2 logit
    delta over 64 integer decoder-causal features. Cross-channel
    information is used exactly in the second decoded stream of
    a stereo frame (as mode 2); elsewhere it is absent. Decoders must
    accept either submode in any stream for any residual count.
    The encoder exact-trials submode 0 at effort >= 5 and
    submode 1 at archival effort >= 8 (mlp48 decode cost),
    charged 28 header bits, against every other method per leaf.
  The full decoding procedure is the normative pseudocode in
  "Method 3" and "Method 3 mode 3" below (the bundled escape
  uses the enhanced branch, with the cross context when
  use_cross is set and masked positions skipped as above). The encoder trials
  every applicable mode per leaf and stores the mode for
  whichever complete payload is smallest (mode charged), so no
  mode can regress a leaf.
  - Bundled C4/C5 escape (added 2026-12-20; decoders predating
    it refuse maximum plane 63, failing closed): maximum plane
    63, then the actual `u6` maximum plane (at most 62), then
    three flags `u1` has_c5, `u1` has_c4, `u1`
    use_cross (at least one of has_c5/has_c4 must be set, else
    refuse; has_c5 and use_cross are valid only in the second
    decoded stream of a stereo frame, where the first decoded
    stream's coded residuals are retained, and must be refused
    elsewhere). If has_c5:
    `u8` alpha + 128 (alpha in -128..127). If has_c4: unsigned
    Exp-Golomb threshold `T` (at most 2^62, else refuse),
    unsigned Exp-Golomb outlier count (1..count, else refuse),
    `u5` gap Rice parameter, then that many unsigned-Rice gaps
    (quotient in unary zeros-then-one, parameter remainder bits;
    gap = position - previous_position - 1, first previous
    position -1; positions must lie inside the residual count,
    else refuse), then the signed excess values in position
    order: `u1` value method, 0 = `u5` Rice parameter plus
    Rice-coded excesses (method 0 mapping), 1 = unsigned
    Exp-Golomb payload length (at most 2^28 bytes) plus a
    method-1 arithmetic payload coding the excesses. Every
    excess must be nonzero (refuse zero). Then, as modes 0-2,
    unsigned Exp-Golomb payload length and the bitplane payload:
    the enhanced model (mode 1 form), plus the cross context
    (mode 2 form, including the cross-trained local-max table)
    when use_cross is set. The bitplane codes the transformed
    residuals defined below; when has_c4 is set, outlier
    positions are known-zero in that coding: their bits are not
    coded and do not update any context, and their significance
    and bit width are zero for neighbour/local-max contexts
    (original positions are preserved). Reconstruction: decode
    the bitplane remainder, scatter each outlier as
    `sign(excess) * (T + |excess|)` (refuse magnitudes above
    2^62), then, when has_c5 is set, add the C5 prediction
    `round(alpha * partner / 128)` (ties away from zero, i.e.
    `trunc_div(alpha * partner + (alpha * partner >= 0 ? 64 :
    -64), 128)`) at every position whose same-sample stream-0
    coded residual `partner` is known (entropy-coded leaves
    only, as for the cross bucket); unknown positions add 0.
    The result is subject to the 2^62 magnitude cap above.
    Encoders emit the escape only at effort >= 5, admitted per
    leaf by exact coded size against every other method and
    mode (all syntax charged), so a leaf where the bundle does
    not win encodes byte-identically to the pre-escape format.
  (Before 2026-12-16 the header was a u1 flag selecting only the
  correction table, then plain vs enhanced; payloads from before
  the u2 mode do not decode with current decoders.)

The encoder trials the methods and keeps the smallest complete
encoding, subject to size gates: arithmetic coding is skipped for
empty residual sets, partitioned Rice and bitplane only for at least
256 residuals. Method choice is encoder freedom; decoders must
accept all four methods for any residual count (subject to the
partitioned-Rice count rule above).

### Normative pseudocode: conventions

The pseudocode in this and the following subsections is normative.
All arithmetic is exact integer arithmetic. Division notation:

- `floor_div_pow2(v, s)` is mathematical floor division by `2^s`
  (rounding toward negative infinity), for any sign of `v`.
- `a / b` and `a // b` on non-negative operands is floor division.
  Where a dividend can be negative the pseudocode writes
  `trunc_div(a, b)`: division truncating toward zero (C++ `/`).
- `clamp(v, lo, hi) = max(lo, min(hi, v))`.
- `sign(v)` is -1, 0 or +1 for `v` negative, zero or positive.
- Probabilities `p1` are integers in 1..32767 representing
  `P(bit = 1) = p1 / 32768`.

Every context model and cascade stage below is created fresh for
each leaf segment (no state crosses a segment, frame or stream
boundary), and contexts are updated immediately after the bit they
coded, before the next bit is coded.

### Binary range coder and adaptive probabilities

Methods 1 and 3 code a sequence of bits with a Witten-Neal-Cleary
binary arithmetic coder over the payload bytes, MSB-first. The
decoder reads payload bits in order and reads zero bits past the
end of the payload (range-coder flush bits; a wholly zero-length
payload for a non-empty count is refused, as noted above). Constants:
`QUARTER = 2^30`, `HALF = 2^31`, `THREE_QUARTER = 3 * 2^30`.
`low`, `high` and `value` are unsigned 32-bit values; shifts are
modulo 2^32 (the renormalization invariants keep every value in
range, so this never actually wraps).

```
# Decoder state: low = 0, high = 2^32 - 1,
# value = first 32 payload bits as an unsigned MSB-first integer
# (zero-padded past the payload end).
decode_bit(p1):                    # 1 <= p1 <= 32767
    range = high - low + 1         # exact, up to 2^32
    split = (range * (32768 - p1)) >> 15
    if split == 0: split = 1
    if split >= range: split = range - 1
    # Bit 1 occupies the upper sub-interval [low+split, high],
    # bit 0 the lower [low, low+split-1].
    if value >= low + split:
        bit = 1
        low = low + split
    else:
        bit = 0
        high = low + split - 1
    loop:
        if high < HALF:
            pass                   # nothing to subtract
        elif low >= HALF:
            low -= HALF; high -= HALF; value -= HALF
        elif low >= QUARTER and high < THREE_QUARTER:
            low -= QUARTER; high -= QUARTER; value -= QUARTER
        else:
            break
        low = (low << 1) mod 2^32
        high = ((high << 1) mod 2^32) | 1
        value = ((value << 1) mod 2^32) | next_payload_bit_or_zero()
    return bit
```

The encoder is the exact mirror (informative; only the decoder is
needed for conformance, but this pins down payload termination):
state `low = 0`, `high = 2^32 - 1`, `pending = 0`; `encode_bit`
computes the same `split`, sets `low += split` for bit 1 or
`high = low + split - 1` for bit 0, then renormalizes with the
same three cases: `high < HALF` emits bit 0 followed by `pending`
one bits and resets `pending` to 0; `low >= HALF` emits bit 1
followed by `pending` zero bits, resets `pending`, and subtracts
`HALF` from `low` and `high`; `low >= QUARTER and
high < THREE_QUARTER` increments `pending` and subtracts `QUARTER`
from `low` and `high`; after each case `low <<= 1` and
`high = (high << 1) | 1` (modulo 2^32), repeating until no case
applies. Finishing increments `pending`, then emits bit 0 (plus
`pending` one bits) if `low < QUARTER`, else bit 1 (plus `pending`
zero bits), then zero-pads to a byte boundary, MSB-first.

An adaptive probability context is a single `p1`, initialised to
16384 (0.5) unless stated otherwise, updated after coding `bit`
with the rate shift specified for that context (5 unless stated
otherwise; enhanced primary/second/SSE contexts use 6, ISSE and
cross contexts use 5):

```
update(ctx, bit, shift = 5):
    if bit == 1:
        ctx.p1 += (32768 - ctx.p1) >> shift
        if ctx.p1 > 32767: ctx.p1 = 32767
    else:
        ctx.p1 -= ctx.p1 >> shift
        if ctx.p1 == 0: ctx.p1 = 1
```

### Method 1: context model (normative pseudocode)

State, fresh per leaf: context arrays `zero[28]`, `sign[28]`,
`length_bit[28][12]` and `suffix_bit[16]`, every context
initialised to `p1 = 16384`; and an integer EMA of the residual
magnitude, `ema_q8 = 256` (the value 1.0 scaled by 256).

For each of the `count` coded residuals, in order:

```
v = (ema_q8 >> 8) + 1              # ema_q8 is never negative
bucket = min(27, floor(log2(v)))   # bit_length(v) - 1, capped
# The bucket is fixed for the whole residual; the EMA is only
# updated after the residual is fully decoded (observe, below).

is_zero = decode_bit(zero[bucket].p1); update(zero[bucket], is_zero)
if is_zero:
    r = 0
else:
    sign_bit = decode_bit(sign[bucket].p1)
    update(sign[bucket], sign_bit)
    # Unary Exp-Golomb length: zeros then a one. The context index
    # is the position in the unary code, capped at 11; note the
    # terminating one uses index min(length, 11), the same context
    # the next zero would have used.
    length = 0
    loop:
        ctx = length_bit[bucket][min(length, 11)]
        bit = decode_bit(ctx.p1); update(ctx, bit)
        if bit == 1: break
        length += 1
        if length > 62: refuse     # magnitude would exceed the cap
    code_num = 2^length
    for j = length - 1 down to 0:
        ctx = suffix_bit[min(j, 15)]
        bit = decode_bit(ctx.p1); update(ctx, bit)
        if bit == 1: code_num += 2^j
    magnitude = code_num           # = |r|, at least 1
    r = -magnitude if sign_bit else magnitude
observe(r)
output r
```

`observe(r)` updates the EMA after every residual, including
zeros:

```
mag = min(|r|, 2^54)
ema_q8 += floor_div_pow2(mag * 256 - ema_q8, 5)
if ema_q8 < 0: ema_q8 = 0
```

(The `2^54` clamp only binds for crafted residuals near the 2^62
cap; the bucket index saturates at 27 far below it, so it never
changes which bucket a legitimate residual uses. The decoded
residual is then subject to the 2^62 magnitude cap above: a
`magnitude` above 2^62 is refused.)

### Method 3: bitplane model (normative pseudocode)

State, fresh per leaf: primary contexts `ctx[24][2][2][2]`,
second-model contexts `ctx2[24][8]` and SSE contexts
`sse[24][16]`, indexed as below. Every `ctx` and `ctx2` context
starts at `p1 = 16384`. SSE contexts start at their
primary-probability bucket centre instead:
`sse[b][pb].p1 = pb * 2048 + 1024` for `b` in 0..23, `pb` in
0..15. Enhanced-mode state (also fresh per leaf): ICM count
states `cs_ctx[24][8]` and `cs_ctx2[24][8]` (pairs `(c0, c1)`,
both 0), ISSE contexts `isse[24][16][8]` starting at bucket
centres like SSE, primary-context bit histories
`hist[24][8] = 0` and last bits `last[24][8] = 0`, and ISSE logit
weights `iw0[s] = 65536`, `iw1[s] = 0` (Q16) for `s` in 0..511.
Mode-2 state: cross contexts `cross[24][17]` starting at
`p1 = 16384`; the first decoded stream's coded residuals are
retained by sample
index for the whole frame (entropy-coded leaves only; warm-up and
constant/verbatim positions unknown). Mode 2 outside the second
decoded stream of a stereo frame must be refused. Mode 3 is specified in the next
subsection.

`update(ctx, bit, shift)` is the adaptive-probability update of
the range-coder section with rate shift `shift` (5 unless stated).

Decoding reconstructs zigzag values `z[i]` (`z = 2r` for
`r >= 0`, `z = -2r - 1` for `r < 0`) plane by plane from
`max_plane` down to 0, samples in order within each plane.
`significant[i]` starts 0 and becomes 1 once any coded bit of
`z[i]` is 1; because planes decode MSB-first and samples in order,
at the moment sample `i` is coded in plane `plane`,
`significant[i]` reflects its higher planes only,
`significant[i-1]` (if `i > 0`) reflects the previous sample's
higher planes plus its bit in the current plane, and
`significant[i+1]` (if `i + 1 < count`) reflects the next sample's
higher planes only. Missing neighbours count as 0. The local-max
bucket uses partial bit widths `bw[j] = bit_length(z[j])` of the
values decoded so far (higher planes only; 0 if none): at plane
`plane` this gives the same bucket as the full values, because
`clamp(bw[j] - plane - 1, 0, 7)` only depends on bits above
`plane`.

```
odds_scale(p, delta):              # delta int8, step 1/64 logit
    if delta == 0: return p
    F = round(exp(delta / 64) * 65536)
    # exact integer constant per delta in -127..127; no value of
    # exp(delta/64)*65536 lies within 0.001 of a .5 rounding tie,
    # so any correctly rounded exp evaluation (float64 or better)
    # gives the same F.
    return clamp((p * F * 32768) // (p * F + (32768 - p) * 65536),
                 1, 32767)

count_prob(c0, c1):                # ICM, alpha = 0.05 exact rational
    return clamp((20 * c1 + 1) * 32768 // (20 * (c0 + c1) + 2),
                 1, 32767)

z = [0] * count
significant = [0] * count
bw = [0] * count
for plane = max_plane down to 0:
    bucket = min(plane, 23)
    for i = 0 .. count - 1:
        self_sig = significant[i]
        prev_sig = significant[i-1] if i > 0 else 0
        next_sig = significant[i+1] if i + 1 < count else 0
        cidx = self_sig * 4 + prev_sig * 2 + next_sig
        primary = ctx[bucket][self_sig][prev_sig][next_sig]

        # Second model: previous sample's higher-bit magnitude.
        prev_z = z[i-1] if i > 0 else 0   # only bits above `plane`
                                          # are read, via the shift
        higher = prev_z >> (plane + 1)
        prev_mag = min(7, bit_length(higher))  # 0 when higher == 0
        second = ctx2[bucket][prev_mag]

        pb = min(15, primary.p1 >> 11)
        sse_ctx = sse[bucket][pb]

        if mode is 0:
            p = (2 * primary.p1 + second.p1 + sse_ctx.p1) // 4
            bit = decode_bit(p)
            update(primary, bit, 5)
            update(second, bit, 5)
            update(sse_ctx, bit, 5)
        else:
            isse_ctx = isse[bucket][pb][hist[bucket][cidx] & 7]
            if mode is 2:
                # cross_z[i]: stream 0 coded residual at this sample
                if cross_z[i] is known:
                    cross_bucket = min(7, bit_length(
                        cross_z[i] >> (plane + 1))) * 2 \
                        + bit(cross_z[i], plane)
                else:
                    cross_bucket = 16
                cross_ctx = cross[bucket][cross_bucket]
                p_mix = (2 * count_prob(cs_ctx[bucket][cidx])
                         + count_prob(cs_ctx2[bucket][prev_mag])
                         + isse_ctx.p1 + 2 * cross_ctx.p1) // 6
            else:
                p_mix = (2 * count_prob(cs_ctx[bucket][cidx])
                         + count_prob(cs_ctx2[bucket][prev_mag])
                         + isse_ctx.p1) // 4
            p_mix = clamp(p_mix, 1, 32767)

            # Integer ISSE logit stage. LOGIT[p] =
            # round(log(p / (32768 - p)) * 4096) (no .5 tie within
            # 6e-10, float64 log reproduces it); SIG[i] =
            # clamp(round(sigmoid((i - 2048) / 256) * 32768), 1,
            # 32767) for i in 0..4096 (tie distance >= 4.7e-5).
            sid = (min(cs_ctx[bucket][cidx].c0, 15) * 16
                   + min(cs_ctx[bucket][cidx].c1, 15)) * 2
                  + last[bucket][cidx]
            ix = LOGIT[p_mix]                    # Q12
            a = clamp(floor_div_pow2(iw0[sid] * ix, 16)
                      + floor_div_pow2(iw1[sid], 4),
                      -32768, 32768)             # Q12
            p_mix = SIG[floor_div_pow2(a, 4) + 2048]

            # Learned corrections: correction table, then
            # local-max table (appendices; int8, step 1/64).
            lm = clamp(max(bw[j] for j != i, |j - i| <= 8,
                           default 0) - plane - 1, 0, 7)
            p = odds_scale(p_mix,
                           CORRECTION[p_mix >> 10][bucket][self_sig])
            table = LOCALMAX if mode is 1 else CROSS_LOCALMAX
            p = odds_scale(p,
                           table[p_mix >> 10][bucket][self_sig][lm])

            bit = decode_bit(p)
            update(primary, bit, 6)
            update(second, bit, 6)
            update(sse_ctx, bit, 6)
            update(isse_ctx, bit, 5)
            if mode is 2:
                update(cross_ctx, bit, 5)
            # ISSE weight adaptation, lr = 0.005, truncating
            # division; p_mix here is the pre-correction value.
            err = floor_div_pow2(p_mix, 3) - (4096 if bit else 0)
            iw1[sid] -= trunc_div(err * 4, 50)
            iw0[sid] -= trunc_div(err * ix, 51200)
            iw0[sid] = clamp(iw0[sid], 0, 262144)
            iw1[sid] = clamp(iw1[sid], -262144, 262144)
            # ICM count updates (cap 256, then halve both counts).
            for cs in (cs_ctx[bucket][cidx], cs_ctx2[bucket][prev_mag]):
                if bit: cs.c1 = min(cs.c1 + 1, 60000)
                else:   cs.c0 = min(cs.c0 + 1, 60000)
                if cs.c0 + cs.c1 > 256:
                    cs.c0 //= 2; cs.c1 //= 2
            last[bucket][cidx] = bit
            hist[bucket][cidx] =
                ((hist[bucket][cidx] << 1) | bit) & 0xFFFF

        if bit == 1:
            z[i] += 2^plane
            if significant[i] == 0: bw[i] = plane + 1
            significant[i] = 1

for each i:
    r = z[i] / 2 if z[i] even else -(z[i] + 1) / 2
    output r        # subject to the 2^62 magnitude cap above
```

Note on the ISSE `a` computation: `iw0[sid] * ix` is exact in
64-bit (`|iw0| <= 262144`, `|ix| <= 42594`).

### Method 3 mode 3: probability bundle / mlp48 union (normative)

Mode 3 is followed by a `u1` submode before the payload length:
submode 0 is the probability bundle, submode 1 is mlp48. Both
decode zigzag residuals plane by plane exactly as modes 1/2,
with fresh state per leaf. Cross-channel information is used
exactly when the leaf is in the second decoded stream of a
stereo frame (the first decoded stream's coded residuals
retained by sample index as for mode 2, unknown positions
marked); in every other stream cross information is absent.
In a mode-7 (swapped-order) frame, therefore, mode-2/mode-3
cross information, bundled `use_cross` and the bundled-C5
partner are available to stream 0 from stream 1, and are
unavailable in stream 1 (the first decoded stream). The
encoder exact-trials submode 0 at
effort >= 5 and submode 1 at effort >= 8 against all other
methods per leaf (28 header bits charged) and keeps the
smallest complete payload; decoders must accept either submode
for any residual count and any stream.

Decoder-known tables (format constants; changing any value is a
format change) are packed in the canonical little-endian blob
below, SHA-256
`a405af7a9aade36fdf2f1dc49abe0cb3f586c2c04c9250dfb69997382857b9c0`, reproduced in
`core/include/flitzsound/mode3_tables.hpp` and embedded in
`tools/pydecoder.py`; `tools/gen_mode3_tables.py` regenerates
both from the fitted tables. Layout, in order:
`warm_ctx u16[24][8]`, `warm_isse u16[24][16][8]`,
`warm_cross7 u16[24][65]`, `cs_q1 u16[24][8]`,
`cs2_q1 u16[24][8]`, `iw0 i32[512]`, `iw1 i32[512]`,
`feat_delta i8[2][32][24][2][9]` (16-milli-logit steps),
`odds_q16 u32[4097]`, `gelu_q10 i16[4097]`,
`mlp_w0 i8[48][64]`, `mlp_mult0 i32[48]`, `mlp_bias0 i32[48]`,
`mlp_w1 i8[48][48]`, `mlp_mult1 i32[48]`, `mlp_bias1 i32[48]`,
`mlp_w2 i8[48]`, `mlp_mult2 i32[1]`, `mlp_bias2 i32[1]`.
`odds_q16[i] = round(exp((i - 2048) / 512) * 65536)` (no .5 tie
within 2e-4; float64 reproduces it). The tables were fitted /
trained on the corpus-387 train+validation splits
(docs/ADAPTATION.md, docs/NEURAL.md wave-6 round 2026-12-20;
supersedes the 2026-12-19 train-only mlp32 tables, exact held-out
leaf-admission bits union -0.3203% 111/111 e5 hybrid crops,
whole-file unmeasured, vs -0.2792%).

Common helpers:

```
round_div(num, den):        # den > 0, halves away from zero
    return (num + den // 2) // den if num >= 0
           else -((-num + den // 2) // den)

odds512(p, delta):          # delta in 1/512-logit units
    if delta == 0: return p
    delta = clamp(delta, -2048, 2048)
    F = odds_q16[delta + 2048]
    return clamp((p * F * 32768) //
                 (p * F + (32768 - p) * 65536), 1, 32767)

mantissa_frac_q8(v):        # fractional part of log2(v), Q8
    if v <= 1: return 0
    base = 2^(bit_length(v) - 1)
    return ((v - base) * 256) // base
```

#### Submode 0: probability bundle

State, fresh per leaf. Fractional-rate adaptive contexts carry
`(p1, state, visits)`, `state` Q20 (`state = p1 * 32` at
initialisation), `visits = 0`:
`ctx[24][8]` initialised to `warm_ctx`,
`isse[24][16][8]` to `warm_isse`, `cross[24][65]` to
`warm_cross7` (index 64 is the unknown-cross context).
Generalized count states `cs[24][8]`, `cs2[24][8]` carry Q8
pseudo-counts `(q0, q1)` with `q1` initialised to `cs_q1` /
`cs2_q1` and `q0 = 1024 - q1`. Histories `hist[24][8] = 0`,
last bits `last[24][8] = 0`, ISSE logit weights `iw0`, `iw1`
initialised from the tables.

```
frac_update(ctx, bit, num, weight):   # weight in 0..256
    ctx.visits += 1
    target = 32768 * 32 if bit else 0
    step = trunc_div((target - ctx.state) * num * weight, 65536)
    ctx.state += step
    ctx.p1 = clamp(ctx.state // 32, 1, 32767)   # state >= 0

rate_num(num, asym_q8, visits):
    n = trunc_div(num * asym_q8, 256)
    if visits < 128: n *= 2
    return clamp(n, 1, 96)

count_prob_general(q0, q1):           # alpha = 0.1
    return clamp((q1 * 1000 + 25600) * 32768 //
                 ((q0 + q1) * 1000 + 51200), 1, 32767)

count_update(cs, bit, weight):
    if bit: cs.q1 += weight
    else:   cs.q0 += weight
    if cs.q0 + cs.q1 > 65536:
        cs.q0 = (cs.q0 * 128) // 256
        cs.q1 = (cs.q1 * 128) // 256
```

Per bit, with `bucket`, `self_sig`, `cidx`, `prev_mag` as in
modes 1/2, `prev_higher = prev_z >> (plane + 1)`,
`pmb_frac = mantissa_frac_q8(prev_higher)`, the local-max
bucket `lm` as in modes 1/2, `lm_frac =
mantissa_frac_q8(max(z[j] >> (plane + 1) for j != i,
|j - i| <= 8, default 0))` (higher bits only, so partial
values suffice), and `dens_feat = min(8, dens // 2)` where
`dens` counts `significant[j]` at the start of the plane for
`j != i`, `|j - i| <= 8` (plane-start snapshot; the current
plane's coded bits do not count):

```
primary_ctx = ctx[bucket][cidx]
pb = min(15, primary_ctx.p1 >> 11)
isse_ctx = isse[bucket][pb][hist[bucket][cidx] & 7]
p_isse = isse_ctx.p1
isse2 = None
if pb < 15:                            # soft probability bucket
    f = (primary_ctx.p1 & 2047) >> 3
    isse2 = isse[bucket][pb + 1][hist[bucket][cidx] & 7]
    p_isse = ((256 - f) * p_isse + f * isse2.p1) // 256

p_primary = count_prob_general(cs[bucket][cidx])
if prev_mag < 7:                       # soft prev-mag
    p_second = ((256 - pmb_frac)
                * count_prob_general(cs2[bucket][prev_mag])
                + pmb_frac
                * count_prob_general(cs2[bucket][prev_mag + 1])) // 256
else:
    p_second = count_prob_general(cs2[bucket][prev_mag])

# Confidence-weighted mix. visits(cs) = (q0 + q1) // 256.
psum = 0; wsum = 0
for (p, w, visits, conf_k) in
        [(p_primary, 384, visits(cs[bucket][cidx]), 512),
         (p_second, 256, visits(cs2[bucket][prev_mag]), 512),
         (p_isse, 128, isse_ctx.visits, 0)]:
    if conf_k: w = w * visits // (visits + conf_k)
    psum += w * p; wsum += w

cross_ctx = cross2 = None
if cross information present:          # second stereo stream
    if cross_z[i] known:
        cross_higher = cross_z[i] >> (plane + 1)
        mag_raw = bit_length(cross_higher)
        idx = (min(15, mag_raw) * 2 + bit(cross_z[i], plane)) * 2 \
              + self_sig
    else:
        idx = 64
    cross_ctx = cross[bucket][idx]
    p_cross = cross_ctx.p1
    if known and mag_raw < 15:         # soft cross magnitude
        f = mantissa_frac_q8(cross_higher)
        cross2 = cross[bucket][idx + 4]
        p_cross = ((256 - f) * p_cross + f * cross2.p1) // 256
    w = 24576 if known and min(7, mag_raw) >= 4 else 512
    w = w * cross_ctx.visits // (cross_ctx.visits + 128)
    psum += w * p_cross; wsum += w

p_mix = clamp(psum // wsum, 1, 32767)

# ISSE logit stage, as modes 1/2 but sid counts are
# min(60000, q // 256) capped at 15 and lr_den = 40 (below).
sid = (min(cs[bucket][cidx].q0 // 256, 15) * 16
       + min(cs[bucket][cidx].q1 // 256, 15)) * 2 + last[bucket][cidx]
ix = LOGIT[p_mix]
a = clamp(floor_div_pow2(iw0[sid] * ix, 16)
          + floor_div_pow2(iw1[sid], 4), -32768, 32768)
p_logit = SIG[floor_div_pow2(a, 4) + 2048]

# Corrections in 1/512-logit units, sequentially: learned
# correction table (x8), soft local-max (cross table iff cross
# information present), significance-density delta.
p = odds512(p_logit,
            CORRECTION[p_logit >> 10][bucket][self_sig] * 8)
table = CROSS_LOCALMAX if cross present else LOCALMAX
dl = table[p_logit >> 10][bucket][self_sig][lm] * 8
if lm < 7:
    dl2 = table[p_logit >> 10][bucket][self_sig][lm + 1] * 8
    dl = floor_div_pow2((256 - lm_frac) * dl + lm_frac * dl2, 8)
p = odds512(p, dl)
step = feat_delta[1 if cross present else 0][p >> 10][bucket] \
                 [self_sig][dens_feat]
p = odds512(p, round_div(step * 16 * 512, 1000))
bit = decode_bit(clamp(p, 1, 32767))

# Updates.
frac_update(primary_ctx, bit,
            rate_num(4, 256, primary_ctx.visits), 256)
if isse2:   # f is the soft fraction above; both soft contexts
            # share a rate numerator from isse_ctx.visits
    n = rate_num(4, 256, isse_ctx.visits)
    frac_update(isse_ctx, bit, n, 256 - f)
    frac_update(isse2, bit, n, f)
else:
    frac_update(isse_ctx, bit, rate_num(4, 256, isse_ctx.visits), 256)
if cross_ctx:
    asym = 256 if bit else 192
    if cross2:  # shared rate numerator, as for ISSE above
        n = rate_num(6, asym, cross_ctx.visits)
        frac_update(cross_ctx, bit, n, 256 - f_cross)
        frac_update(cross2, bit, n, f_cross)
    else:
        frac_update(cross_ctx, bit,
                    rate_num(6, asym, cross_ctx.visits), 256)
err = (p_logit >> 3) - (4096 if bit else 0)
iw1[sid] -= trunc_div(err, 10)
iw0[sid] -= trunc_div(err * ix, 40960)
iw0[sid] = clamp(iw0[sid], 0, 262144)
iw1[sid] = clamp(iw1[sid], -262144, 262144)
count_update(cs[bucket][cidx], bit, 256)
if prev_mag < 7:
    count_update(cs2[bucket][prev_mag], bit, 256 - pmb_frac)
    count_update(cs2[bucket][prev_mag + 1], bit, pmb_frac)
else:
    count_update(cs2[bucket][prev_mag], bit, 256)
last[bucket][cidx] = bit
hist[bucket][cidx] = ((hist[bucket][cidx] << 1) | bit) & 0xFFFF
```

#### Submode 1: mlp48

The base probability is the mode-1 (no cross information) or
mode-2 (cross information present) enhanced probability
`p_enh`, with exactly the modes 1/2 state and updates. The
final probability is `odds512(p_enh, delta)` where `delta` is
the integer mlp48x2 output over 64 integer features, each an
int8 in -127..127 representing `q / 32`, computed from pre-bit
decoder-known state. Leaf metadata features use: `stream`
(stream index within the frame), `stream_bits` (pre-wasted-bits
stream width), `wasted` (this stream's wasted-bits count
within the frame), `decorr` (frame decorrelation mode),
`pred_kind`, `order` (kind 2: fixed-predictor order 1-4;
kinds 3/4/5/7: LPC order; kind 6: synth-model LPC order
0-32; kinds 0/1 have no entropy-coded residuals), `nlms` / `nlms_order` (first NLMS stage
present / its order, else 0), `stage2` (second NLMS stage
present), `signsign` (sign-sign stage present), `depth`
(segment-tree depth, root = 0), `count` (residual count). For
kind 6, `order` is the LPC order on the model error (as
above).

Helpers: `clamp_feat(q) = clamp(q, -127, 127)`;
`logit_feat(p) = clamp_feat(round_div(LOGIT[clamp(p,1,32767)],
256))`; `log2_q8_plus1(v)` is `round(256 * log2(v + 1))`
computed exactly as: if `v == 0` return 0; `x = v + 1`,
`k = bit_length(x) - 1`, `t = floor((x - 2^k) * 256 / 2^k)`,
`LUT = [0,22,44,63,82,100,118,134,150,165,179,193,207,220,232,
244,256]` (`round(256*log2(1+i/16))`), return
`k*256 + LUT[t//16] + ((LUT[t//16+1]-LUT[t//16])*(t%16)+8)//16`;
`clog_feat(v) = clamp_feat(sign(v) *
round_div(log2_q8_plus1(abs(v)), 128))`;
`mag7(h) = round_div(32 * min(7, bit_length(h)), 7)`.

Coding-order history, fresh per leaf, updated after each bit
in plane-major order: `prev_bits[16]` (last coded bits,
`prev_bits[0]` most recent, initially 0), `bit_ema_q10 = 512`
updated `bit_ema_q10 += floor_div_pow2(bit*1024 - bit_ema_q10,
5)`, run state `(run_bit, run_len)` initially `(-1, 0)`,
`plane_ones` (ones coded so far in the current plane),
`since_sig` (samples since a sample with `self_sig = 1` was
coded in the current plane; reset to 0 at each plane start;
after coding sample `i`, `since_sig = 0` if `self_sig` was 1
else `since_sig += 1` — the current bit does not count).
`sig_total` is the plane-start significant count.
`higher(j) = z[j] >> (plane + 1)` for `0 <= j < count`, else 0
(higher planes only). Densities use the plane-start
significant snapshot. `lm_W` is the local-max bucket over
`|j - i| <= W`. Cross values: `cross_r[j]` is the first
decoded stream's coded residual (signed) at sample `j` of the
frame, or unknown;
`cross_at(off)` is `cross_r[leaf_offset + i + off]` if known
else 0, where `leaf_offset` is the leaf's first coded sample
index within the frame. `cross_z[i]` below is the leaf-
relative cross zigzag value at `leaf_offset + i`. Component probabilities `p_ctx`,
`p_ctx2`, `p_isse`, `p_cross` are the pre-update enhanced
components (count-state primary/second, ISSE context, cross
context; `p_cross = 16384` when cross information absent).

Features (index: definition, all then `clamp_feat`):

```
0 logit_feat(p_enh)
1 2*plane; 2 2*(max_plane-plane); 3 2*max_plane
4 32*self_sig; 5 32*prev_sig; 6 32*next_sig
7 32*significant[i-2] (0 if i<2; includes current-plane bit)
8 32*significant[i+2] (0 if out of range; higher planes only)
9 mag7(higher(i)); 10 mag7(higher(i-1)) (0 if i=0)
11 mag7(higher(i+1))
12 round_div(32*lm_8,7); 13 round_div(32*lm_2,7)
14 round_div(32*lm_32,7)
15 density W=8: round_div(32*sig_count_in_[i-8,i+8], window_size)
16 density W=32 likewise (plane-start snapshot, includes i)
17 32*prev_bits[0]; 18 32*prev_bits[1]; 19 32*prev_bits[3]
20 32*prev_bits[7]
21 (bit_ema_q10 + 16) // 32
22 (1 if run_bit==1 else -1) * ((min(run_len,64)+1)//2)
23 round_div(32*i, count)
24 32*min(stream,1); 25 round_div(4*stream_bits,3)
26 4*wasted; 27 8*decorr; 28 round_div(32*pred_kind,5)
29 order; 30 32 if nlms else 0; 31 round_div(nlms_order,8)
32 32 if stage2 else 0; 33 32 if signsign else 0
34 round_div(log2_q8_plus1(count-1),128)
35 round_div(16*max(depth,0),3)
36 32 if cross known at i else 0
37 mag7(cross_z[i] >> (plane+1)) if known else 0
38 32*bit(cross_z[i],plane) if known else 0
39 32 if known and cross_z[i] >> (plane+1) != 0 else 0
40 clog_feat(cross_at(0)) if known else 0
41 clog_feat(cross_at(-1)); 42 clog_feat(cross_at(1))
43 round_div(sum_{off=-8..8} log2_q8_plus1(abs(cross_at(off))),
             17*128) if cross present else 0
44 logit_feat(p_ctx); 45 logit_feat(p_ctx2); 46 logit_feat(p_isse)
47 logit_feat(p_cross) if cross present else 0
48 round_div(max(comps)-min(comps),1024),
   comps = [p_ctx,p_ctx2,p_isse, p_cross if present else p_ctx]
49 round_div(cs.c0+cs.c1,8)   (primary count state)
50 round_div(32*cs.c1, cs.c0+cs.c1), or 16 if both 0
51 round_div(cs2.c0+cs2.c1,8) (second count state)
52 round_div(32*(hist[bucket][cidx]&7),7)
53 round_div(iw0[sid]-65536,2048); 54 round_div(iw1[sid],2048)
55 round_div(log2_q8_plus1(higher(i)),64)
56 round_div(log2_q8_plus1(higher(i-1)),64) (0 if i=0)
57 round_div(log2_q8_plus1(higher(i+1)),64)
58 round_div(mean of log2_q8_plus1(higher(j)) over
             j in [i-4,i+4], j!=i, in range, 64)
   (exact: round_div(sum, hc*64), hc = number of such j;
    0 if hc = 0)
59 round_div(32*plane_ones,i), or 0 if i=0
60 round_div(32*sig_total,count)
61 round_div(min(since_sig,256),8)
62 32*bit(cross_z[i],plane+1) if known and plane+1<63 else 0
63 32*bit(cross_z[i],plane-1) if known and plane>=1 else 0
```

Integer inference (int8 weights; accumulators exact in int32,
requant in int64; `>>` is floor division by a power of two):

```
gelu(a_q12):
    a = clamp(a_q12, -32768, 32768)
    idx = (a + 32768) // 16
    if idx >= 4096: return gelu_q10[4096]
    frac = (a + 32768) % 16
    return gelu_q10[idx]
           + floor_div_pow2((gelu_q10[idx+1]-gelu_q10[idx])*frac, 4)

h0[o] = gelu(((sum_i mlp_w0[o][i]*feat[i]) * mlp_mult0[o]
              + 256) >> 9 + mlp_bias0[o])       for o in 0..47
h1[o] = gelu(((sum_i mlp_w1[o][i]*h0[i]) * mlp_mult1[o]
              + 2048) >> 12 + mlp_bias1[o])     for o in 0..47
delta = clamp(((sum_i mlp_w2[i]*h1[i]) * mlp_mult2[0]
               + 131072) >> 18 + mlp_bias2[0], -2048, 2048)
p = odds512(p_enh, delta)
```

`gelu_q10[i] = round(gelu((i-2048)/256) * 1024)` for
`i in 0..4096` with `gelu(x) = x * Phi(x)` (exact erf form;
generated by `tools/ai_mlp_int_export.py`).

Note: mlp48 decode costs 5424 multiply-accumulates per coded
bit; the encoder only emits submode 1 at archival efforts
(>= 8). Submode 0 decode is a small constant factor over
modes 1/2.


`max_plane` above 62 is refused before decoding; `count` may be
0, in which case no bits are coded and the payload length must be
0 (a non-empty payload for an empty count is refused).
The mixed probability always lies in 1..32767, so `p` is a legal
`decode_bit` probability in both modes.

### Adaptive cascade: NLMS and sign-sign (normative pseudocode)

When the NLMS flag is set, the entropy-coded residuals are not
the primary residuals: they are the output of a backward-adaptive
cascade applied by the encoder in the order NLMS stage 1, then
NLMS stage 2 (if its flag is set), then the sign-sign stage (if
its flag is set). The decoder therefore inverts the stages in
reverse order: sign-sign inverse first (if present), then NLMS
stage 2 inverse (if present), then NLMS stage 1 inverse. Each
stage is a self-contained adaptive filter over its own input
sequence, with state created fresh for the leaf: weights
`w[0..order-1]` (Q14 integers) all zero, and an empty history.
History never includes warm-up samples or samples from other
segments: the stage input sequence is exactly the `len - warm`
residuals of this leaf, and `past[i]` below is the stage's
reconstructed input at position `n - 1 - i`, or 0 when
`n - 1 - i < 0`.

Both stage types share the prediction computation. The per-tap
clamp and the saturating accumulator, applied in tap order, are
normative (they bind only for crafted files whose history
magnitudes exceed anything a legitimate residual can produce, but
an independent decoder must reproduce them exactly):

```
predict(w, past, order):
    acc = 0
    for i = 0 .. order - 1:
        acc = clamp(acc + w[i] * clamp(past[i], -2^44, 2^44),
                    -2^62, 2^62)
    return floor_div_pow2(acc + 2^13, 14)
```

The Q14 shift rounds to nearest, ties toward positive infinity
(the `+ 2^13` before the floor division); it is not a plain floor
division. `acc` is clamped to ±2^62, so `acc + 2^13` cannot
overflow int64.

The weight clamp, shared by both stage types, is
`weight_clamp = 131072` for `order <= 32`, else
`131072 * 32 / order` in integer arithmetic (65536, 32768, 16384,
8192 and 4096 for orders 64, 128, 256, 512 and 1024), so
`sum |w| <= 2^22` at every legal order.

NLMS stage inverse, given coded errors `error[n]` (the stage
output) and step size `mu` from the mu table in the leaf layout
above, reconstructs its input `residual[n]`:

```
for n = 0 .. count - 1:
    past[i] = residual[n-1-i] or 0     # as defined above
    residual[n] = error[n] + predict(w, past, order)

    # Adaptation, using the same past[], before residual[n] is
    # pushed into the history:
    max_mag = max(1, |past[0]|, ..., |past[order-1]|)
    x_shift = smallest s >= 0 with (max_mag >> s) <= 4096,
              capped at 40
    xs[i] = floor_div_pow2(past[i], x_shift)
    energy = 4096 + sum(xs[i] * xs[i])
    e_scaled = clamp(floor_div_pow2(error[n], x_shift),
                     -65536, 65536)
    factor_q12 = trunc_div(mu * e_scaled * 4096, energy)
    for i = 0 .. order - 1:
        delta = trunc_div(factor_q12 * xs[i], 4096)
        w[i] = clamp(w[i] + delta, -weight_clamp, weight_clamp)
    # residual[n] now becomes history for position n + 1
```

Sign-sign stage inverse, given coded errors `error[n]` and step
`step` from the step table in the leaf layout above:

```
for n = 0 .. count - 1:
    past[i] = residual[n-1-i] or 0     # as defined above
    residual[n] = error[n] + predict(w, past, order)

    sign_err = sign(error[n])
    if sign_err != 0:
        for i = 0 .. order - 1:
            sign_past = sign(past[i])  # unclamped past value
            if sign_past != 0:
                w[i] = clamp(w[i] + step * sign_err * sign_past,
                             -weight_clamp, weight_clamp)
    # residual[n] now becomes history for position n + 1
```

Combiner stage inverse (archival long sign-sign, step codes 4-6
with order 512 or 1024 and base step `s` in {2, 4, 8}): three
sign-sign sub-filters of orders `{order/16, order/4, order}` and
steps `{4s, 2s, s}` run over the same stage input history, each
with its own zero-initialized Q14 weights and the weight clamp for
its order. Their predictions are combined by Q14 weights `cw[k]`,
initialized to `16384 // 3` (5461) each, adapted by sign-sign with
step `16s` and clamped to ±16384:

```
for n = 0 .. count - 1:
    past[i] = residual[n-1-i] or 0     # shared stage history
    for k in 0 .. 2:
        pred[k] = predict(w[k], past, orders[k])
    acc = 0
    for k in 0 .. 2:
        acc = clamp(acc + cw[k] * clamp(pred[k], -2^44, 2^44),
                    -2^62, 2^62)
    residual[n] = error[n] + floor_div_pow2(acc + 2^13, 14)

    sign_err = sign(error[n])
    if sign_err != 0:
        for k in 0 .. 2:
            cw[k] = clamp(cw[k] + 16*s*sign_err*sign(pred[k]),
                          -16384, 16384)
        for k in 0 .. 2:
            for i = 0 .. orders[k] - 1:
                if sign(past[i]) != 0:
                    w[k][i] = clamp(w[k][i] + steps[k]*sign_err*sign(past[i]),
                                    -weight_clamp(orders[k]),
                                    weight_clamp(orders[k]))
    # residual[n] now becomes history for position n + 1
```

Sub-filter adaptation uses the sign of the combined error, not each
sub-filter's own error. The combination clamps keep
`|prediction| <= 2^48`, so reconstruction stays inside int64 for
any legal coded residual.

(Encoder direction, informative: each stage computes
`error[n] = residual[n] - predict(w, past, order)` with the same
weights and history, then applies the identical adaptation using
that `error[n]` and `residual[n]`, so encoder and decoder
adaptation stay in lockstep. The primary residuals recovered
after inverting all stages feed the leaf predictor reconstruction
exactly as described in the leaf layout: stream value =
prediction + primary residual, with the pitch+LPC variant
reconstructing its pitch-residual sequence first.)

## Decoder requirements

- Refuse unknown major versions, unknown must-understand flags and
  unknown critical blocks.
- Validate every length before allocating; cap header length at
  64 MiB, frame samples (header and each record) at 2^20, channels
  at 8, sample rate at 768000, arithmetic/bitplane payloads at
  2^28 bytes (and at the bits actually remaining in the frame),
  coded residual magnitude at 2^62.
- NLMS/sign-sign cascade prediction clamps each past residual to
  ±2^44 and saturates the accumulation at ±2^62 before the Q14
  round-to-nearest shift (`floor_div_pow2(acc + 2^13, 14)`). Legitimate history never approaches 2^44, so this only
  bounds crafted CRC-valid frames, whose feedback through the
  prediction could otherwise overflow int64; such frames then fail
  the stream-width or SHA-256 check. Encoders apply the identical
  clamp, keeping adaptation in lockstep.
- Verify frame CRC-32C before decoding the frame; verify the PCM SHA-256
  after full decoding and at streaming end-of-stream when present.
  Range decoding does not verify the whole-file SHA-256.
- Reject decoded samples outside the declared bit depth, and stream
  values outside their effective (post-wasted-bits) width.
- Refuse trailing bytes after the final frame record.
- Never fetch network resources named by file metadata (no URL pictures).

## Appendix: bitplane correction table (normative)

`CORRECTION[prob_bucket][plane_bucket][self_sig]`, the int8 logit
delta (step 1/64) used by method 3 modes 1 and 2.
Each row below is one `prob_bucket` (`p_mix >> 10`, 0..31) and
lists, for `plane_bucket` 0..23 in order, the pair
`(delta for self_sig=0, delta for self_sig=1)`. This table is a
format constant: changing any value changes the format. It is
identical to `kCorrectionDeltaQ` in
`core/include/flitzsound/correction_table.hpp`.

```
 0: (28,-127) (28,-2) (28,0) (47,0) (18,0) (24,-2) (20,-3) (27,-1) (17,-1) (8,0) (9,-2) (6,0)
    (6,0) (-25,0) (6,0) (-20,0) (-57,0) (25,0) (29,0) (26,0) (17,-5) (29,0) (-110,0) (0,0)
 1: (-13,-49) (-14,-81) (-14,-23) (-7,-7) (-1,-7) (1,-10) (-1,-35) (2,-4) (-1,-14) (-4,6) (0,-10) (-6,-46)
    (-18,7) (13,1) (-18,0) (-16,0) (-1,-12) (5,-2) (-8,0) (-14,0) (-43,-27) (-46,0) (-62,0) (0,0)
 2: (-6,-20) (-2,-82) (-3,-38) (-5,-54) (2,-12) (1,-44) (6,-50) (3,-13) (1,-22) (0,-6) (2,-8) (-2,-73)
    (-13,32) (10,-40) (-22,0) (-23,0) (-5,-5) (3,-12) (-7,0) (-16,14) (-25,5) (-51,0) (-44,0) (0,0)
 3: (-6,-32) (-1,-42) (-11,-44) (-3,-32) (-3,-13) (5,-12) (5,-25) (2,-16) (-2,-28) (0,-15) (-2,-10) (-3,-45)
    (-10,27) (2,-31) (-17,5) (-18,3) (8,-1) (-9,-6) (-7,-4) (-16,5) (-16,1) (-52,0) (-31,0) (0,0)
 4: (10,-32) (14,-37) (1,-35) (-3,-26) (-1,-18) (4,-13) (5,-21) (1,-21) (0,-17) (-1,-18) (0,-16) (-3,-37)
    (-12,10) (-3,-30) (-16,-8) (-17,5) (1,-4) (-7,9) (-5,17) (-15,7) (-2,-10) (-46,0) (-29,0) (0,0)
 5: (10,-14) (20,-33) (20,-26) (-2,-21) (-2,-11) (4,-15) (5,-13) (0,-17) (-2,-15) (0,-19) (-1,-18) (-3,-19)
    (-9,0) (-6,-27) (-11,-17) (-10,-7) (7,-15) (-2,5) (-7,13) (-8,15) (2,11) (-61,0) (-26,0) (0,0)
 6: (21,-5) (16,-20) (21,-20) (1,-17) (4,-14) (3,-6) (7,-16) (0,-21) (0,-16) (4,-14) (-1,-15) (-3,-12)
    (-2,-5) (-3,-33) (-16,-15) (-4,4) (1,-1) (-2,8) (-6,10) (-6,8) (-7,-16) (-67,0) (-19,0) (0,0)
 7: (19,-1) (6,10) (12,-17) (1,-15) (5,-10) (3,-2) (5,-9) (2,-12) (0,-9) (4,-12) (-1,-11) (-4,-5)
    (1,-12) (-4,-19) (-10,1) (-10,6) (0,-3) (-1,5) (-1,12) (-1,-5) (-4,-18) (-58,0) (-20,0) (0,0)
 8: (14,10) (-1,9) (6,-10) (3,-6) (5,4) (4,1) (4,-10) (2,-7) (2,-4) (4,-5) (0,-10) (-5,1)
    (3,-11) (-7,-21) (-8,-1) (4,5) (0,2) (2,8) (-1,6) (-10,14) (-9,-33) (-55,0) (-21,0) (0,0)
 9: (8,14) (-1,7) (-1,2) (2,6) (4,3) (8,3) (5,-2) (3,-4) (3,0) (3,-6) (1,-7) (-5,4)
    (7,-12) (-11,-4) (-8,16) (9,9) (-3,7) (2,3) (1,0) (-6,8) (-26,-56) (-62,-1) (-17,0) (0,0)
10: (5,10) (5,6) (-3,9) (2,13) (6,13) (9,5) (5,2) (4,0) (6,1) (3,-3) (1,-5) (0,7)
    (7,-13) (-14,5) (-8,16) (9,6) (2,7) (2,4) (-3,5) (-3,10) (-23,-40) (-55,-5) (-21,0) (0,0)
11: (10,8) (10,10) (0,17) (6,18) (10,15) (11,7) (6,6) (4,6) (5,3) (3,0) (1,0) (1,3)
    (3,-8) (-18,11) (0,16) (11,7) (5,5) (0,2) (-2,4) (3,12) (-33,-23) (-62,-4) (-21,0) (0,0)
12: (14,11) (11,17) (3,20) (8,19) (11,15) (10,10) (5,8) (4,8) (6,3) (3,1) (0,4) (7,0)
    (-2,3) (-9,16) (8,13) (6,6) (5,4) (0,0) (-5,-5) (0,1) (-23,-27) (-45,-5) (-19,0) (0,0)
13: (10,11) (7,15) (5,16) (9,14) (9,11) (7,9) (4,8) (5,7) (5,3) (1,2) (-2,5) (2,1)
    (-6,10) (3,14) (8,10) (3,6) (2,1) (-1,-7) (-4,-4) (-9,-1) (-43,-16) (-49,0) (-20,0) (0,0)
14: (4,7) (2,9) (4,9) (6,8) (6,7) (3,5) (2,4) (2,2) (0,1) (-2,2) (-3,2) (0,1)
    (-9,7) (2,8) (6,2) (5,1) (0,-6) (-6,-8) (-8,-9) (-13,-5) (-19,-14) (-43,0) (-15,0) (0,0)
15: (-2,1) (-3,3) (-1,2) (0,1) (0,0) (-1,-1) (-3,-2) (-3,-3) (-4,-3) (-5,-3) (-4,-3) (-5,-1)
    (-11,1) (-3,1) (-1,-2) (-2,-7) (-4,-8) (-8,-12) (-6,-5) (-35,-10) (-27,-11) (-27,0) (-8,0) (0,0)
16: (-7,-6) (-7,-5) (-7,-5) (-6,-6) (-6,-7) (-8,-7) (-10,-8) (-9,-8) (-10,-9) (-10,-8) (-9,-8) (-10,-7)
    (-13,-6) (-10,-8) (-6,-8) (-6,-11) (-9,-16) (-10,-16) (-17,-9) (-28,-4) (-20,-3) (-26,0) (-9,0) (0,0)
17: (-13,-13) (-13,-13) (-13,-13) (-14,-13) (-12,-14) (-15,-14) (-14,-14) (-14,-15) (-14,-15) (-14,-14) (-15,-15) (-17,-14)
    (-15,-13) (-9,-13) (-15,-15) (-13,-18) (-12,-18) (-22,-21) (-21,-24) (8,-2) (0,0) (0,0) (0,0) (0,0)
18: (-23,-18) (-20,-20) (-21,-20) (-18,-21) (-22,-21) (-23,-21) (-19,-22) (-18,-23) (-14,-21) (-16,-20) (-17,-21) (-16,-19)
    (-18,-19) (-19,-22) (-11,-26) (-14,-26) (-18,-20) (-18,-9) (-5,-8) (1,3) (0,0) (0,0) (0,0) (0,0)
19: (-26,-22) (-31,-28) (-23,-28) (-29,-29) (-29,-28) (-34,-27) (-24,-29) (-23,-29) (-15,-29) (-21,-28) (-23,-25) (-21,-28)
    (-3,-27) (-11,-23) (-9,-32) (-28,-36) (-15,-30) (-12,0) (3,1) (0,6) (-2,0) (0,0) (0,0) (0,0)
20: (-19,-20) (-33,-36) (-31,-35) (-31,-36) (-37,-36) (-36,-38) (-22,-36) (-16,-37) (-4,-32) (-11,-27) (-5,-23) (-5,-27)
    (1,-26) (-1,-32) (4,-12) (0,-16) (-10,-9) (-5,-1) (1,0) (0,0) (0,0) (0,0) (0,0) (0,0)
21: (-7,-17) (-22,-45) (-19,-42) (-33,-40) (-29,-47) (-26,-42) (-25,-45) (1,-39) (3,-34) (-7,-23) (11,-26) (-4,-23)
    (14,-13) (3,-18) (2,-15) (-4,-4) (-6,0) (0,-6) (-1,0) (0,0) (0,0) (0,0) (0,0) (0,0)
22: (0,-16) (-3,-49) (1,-48) (-2,-54) (-8,-47) (-8,-41) (-3,-39) (-6,-28) (7,-8) (-1,-17) (2,-25) (3,-2)
    (19,-13) (11,-1) (0,-3) (14,-5) (4,0) (0,-2) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
23: (0,-11) (0,-37) (0,-36) (0,-27) (0,-31) (0,-16) (8,-22) (15,-14) (5,-10) (10,-4) (2,-2) (-3,-6)
    (17,-4) (5,2) (-1,12) (17,0) (-2,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
24: (0,-13) (0,-16) (0,-6) (0,-8) (0,-3) (0,-7) (-8,-2) (-2,-5) (11,8) (8,7) (7,2) (11,4)
    (-1,6) (1,-1) (9,-2) (7,0) (3,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
25: (0,-12) (0,0) (0,-4) (0,0) (0,0) (0,0) (-4,0) (-3,-1) (2,9) (-5,13) (12,14) (-4,-3)
    (7,-6) (-3,-1) (-6,-2) (9,0) (2,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
26: (0,-11) (0,0) (0,-3) (0,0) (0,0) (0,0) (-3,0) (-1,0) (3,10) (4,10) (10,43) (6,0)
    (-15,0) (4,0) (14,0) (5,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
27: (0,-17) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (-3,0) (-3,23) (1,6) (14,48) (9,0)
    (-17,0) (4,0) (18,0) (7,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
28: (0,-7) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (12,2) (0,5) (18,33) (7,0)
    (7,0) (0,0) (3,0) (11,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
29: (0,-27) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (-5,-24) (0,8) (16,-3) (3,0)
    (65,0) (0,0) (0,0) (1,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
30: (0,-32) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (-8,-10) (0,12) (15,-6) (0,0)
    (97,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
31: (0,10) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,116) (116,0) (0,0)
    (99,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0) (0,0)
```

## Appendix: bitplane local-max table (normative)

`LOCALMAX[prob_bucket][plane_bucket][self_sig][lm]`, the int8
logit delta (step 1/64) applied after the correction table when
mode 1; `lm` is the local-max bucket 0..7. Each
row below is one `(prob_bucket, plane_bucket)` pair and lists, for
`self_sig` 0 then 1, the 8 deltas for `lm` 0..7. This table is a
format constant: changing any value changes the format. It is
identical to `kLocalMaxDeltaQ` in
`core/include/flitzsound/enhanced_tables.hpp` (generated by
`tools/gen_enhanced_tables.py` from `tools/joint_stack_probe.cpp`
train-split output).

```

 0  0: (-45,-1,17,0,0,0,0,-12) (28,18,-3,0,0,0,0,-127)
 0  1: (-30,1,0,0,0,0,0,-12) (-6,-9,0,0,0,0,0,0)
 0  2: (-27,41,0,0,23,0,0,-12) (0,0,0,0,0,0,0,0)
 0  3: (-26,20,-14,12,0,0,0,-12) (0,0,0,0,0,0,0,0)
 0  4: (-20,66,-57,0,0,0,0,-12) (0,0,0,0,0,0,0,0)
 0  5: (-22,60,35,0,24,-1,0,-12) (-2,0,0,0,0,0,0,0)
 0  6: (-19,50,46,10,-32,-44,29,62) (-1,0,0,0,0,0,0,0)
 0  7: (-24,44,75,76,52,-55,5,-39) (-1,0,0,0,0,0,0,0)
 0  8: (-21,85,123,127,77,28,-44,5) (0,0,-33,0,0,22,0,0)
 0  9: (-23,118,127,125,127,63,-13,-1) (-1,-127,0,0,0,0,0,0)
 0 10: (-22,124,95,107,13,40,28,83) (-1,19,0,0,0,0,0,0)
 0 11: (-20,61,80,127,61,29,41,-1) (-20,-4,0,0,0,0,0,0)
 0 12: (-15,58,127,38,58,76,32,-3) (-46,-37,-1,0,0,0,0,0)
 0 13: (13,127,124,94,127,12,-1,92) (-24,26,-2,-1,0,0,0,0)
 0 14: (-16,127,127,96,47,28,52,0) (0,20,0,0,0,0,0,0)
 0 15: (-10,127,127,125,60,86,-2,0) (0,0,0,0,0,0,0,0)
 0 16: (-11,127,92,48,104,127,127,0) (-2,-10,-1,0,0,19,0,0)
 0 17: (-58,49,43,10,76,-2,0,0) (0,-4,0,-4,0,0,0,0)
 0 18: (-52,-20,36,63,54,0,0,0) (0,0,0,0,0,0,0,0)
 0 19: (-40,-12,36,63,0,0,0,0) (0,0,0,0,0,0,0,0)
 0 20: (-22,-3,35,0,0,0,0,0) (6,36,0,0,0,0,0,0)
 0 21: (-18,-13,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 0 22: (56,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 0 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 1  0: (8,14,39,-1,0,0,5,0) (-6,46,34,-1,0,0,0,-2)
 1  1: (6,12,-3,0,0,-10,0,0) (-48,-72,-1,0,0,0,0,0)
 1  2: (8,14,0,17,35,0,0,0) (-2,-12,0,-1,0,0,0,0)
 1  3: (3,69,50,53,-1,0,0,0) (-11,-1,0,0,0,0,0,0)
 1  4: (3,77,9,-5,0,0,0,-3) (-1,15,14,-1,0,0,0,0)
 1  5: (-1,39,78,-1,13,17,0,-1) (-16,-4,0,0,0,0,0,0)
 1  6: (-1,50,82,56,16,-3,-2,0) (17,-6,14,15,0,0,0,0)
 1  7: (-1,51,59,93,66,8,-7,-6) (-47,37,4,8,-1,-1,0,0)
 1  8: (0,93,104,111,82,40,-10,-3) (10,17,-3,14,11,23,0,0)
 1  9: (-2,101,105,67,62,-19,-1,2) (-18,-27,21,7,0,0,0,0)
 1 10: (-4,77,53,42,46,11,10,6) (-18,72,40,21,0,0,0,0)
 1 11: (1,52,64,76,69,10,30,-2) (-24,-5,27,14,-4,-3,-1,44)
 1 12: (7,54,119,28,1,42,48,15) (-74,-2,36,10,0,0,0,0)
 1 13: (-7,60,27,39,34,-9,8,-13) (-63,-2,45,17,0,0,0,0)
 1 14: (6,104,116,37,58,11,104,15) (-4,15,42,42,0,0,0,0)
 1 15: (-3,90,51,58,61,83,14,0) (-1,0,-1,-1,0,0,0,0)
 1 16: (-27,-19,14,50,71,93,-1,0) (-15,-39,5,-8,-1,14,0,0)
 1 17: (-15,19,55,62,91,0,0,0) (-1,-2,0,-4,-1,0,0,0)
 1 18: (-16,-8,41,83,58,0,0,0) (0,0,0,0,0,0,0,0)
 1 19: (-14,15,46,70,0,0,0,0) (14,0,10,0,0,0,0,0)
 1 20: (24,24,43,0,0,0,0,0) (34,39,28,0,0,0,0,0)
 1 21: (27,34,0,0,0,0,0,0) (-1,0,0,0,0,0,0,0)
 1 22: (-99,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 1 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 2  0: (7,2,5,16,0,0,6,0) (9,4,6,29,0,8,-6,12)
 2  1: (0,28,-5,0,0,4,0,0) (-127,-26,-1,0,0,0,0,0)
 2  2: (2,11,0,29,34,-5,0,0) (0,-3,9,-1,0,0,0,0)
 2  3: (7,29,54,25,-9,0,0,-3) (-15,29,-3,15,0,0,0,0)
 2  4: (-1,53,15,10,0,0,0,0) (-37,15,28,-1,0,0,0,0)
 2  5: (-1,46,60,17,0,-1,-1,-3) (-5,-2,37,23,-1,-1,0,0)
 2  6: (-4,31,48,24,12,-4,11,-2) (4,54,66,34,13,12,0,-1)
 2  7: (-3,42,52,76,55,64,6,-1) (-48,42,47,48,33,23,0,0)
 2  8: (-2,60,78,79,62,69,-2,-1) (-11,30,57,63,34,17,-1,0)
 2  9: (-4,68,90,49,53,22,10,-4) (-32,23,83,26,19,7,0,0)
 2 10: (-6,50,40,30,21,20,-1,20) (-39,28,75,57,4,0,-1,0)
 2 11: (-4,43,53,79,11,34,21,-7) (1,42,69,77,11,-10,-3,-3)
 2 12: (11,39,80,17,3,25,-13,6) (-70,-6,9,4,0,0,0,5)
 2 13: (-9,39,65,44,56,20,-2,21) (-29,36,78,24,12,13,0,0)
 2 14: (10,83,104,41,47,26,58,-8) (-31,6,31,19,-1,0,0,0)
 2 15: (-18,57,17,52,42,84,73,11) (-13,3,12,0,7,0,-1,0)
 2 16: (-15,-16,20,49,65,87,-1,0) (1,-20,-8,4,7,21,0,0)
 2 17: (-17,-8,37,51,69,-3,0,0) (8,-15,4,37,4,-1,0,0)
 2 18: (-16,-13,29,66,50,0,0,0) (16,6,23,21,0,0,0,0)
 2 19: (-16,12,34,50,0,0,0,0) (4,14,20,0,0,0,0,0)
 2 20: (13,27,32,0,0,0,0,0) (-11,-4,10,0,0,0,0,0)
 2 21: (31,57,0,0,0,0,0,0) (-28,0,0,0,0,0,0,0)
 2 22: (-111,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 2 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 3  0: (14,3,-10,14,0,-1,14,0) (13,-1,11,5,19,-11,13,45)
 3  1: (-5,25,5,0,15,-9,0,0) (-60,4,15,-1,-1,9,40,95)
 3  2: (0,18,5,8,26,-3,0,5) (-14,12,19,32,7,30,30,81)
 3  3: (-4,25,44,16,-1,0,0,0) (-39,5,35,26,37,47,18,67)
 3  4: (1,47,21,23,-1,5,0,0) (-53,-2,18,13,9,11,21,47)
 3  5: (-5,24,42,39,-1,0,0,8) (-36,5,55,37,17,22,18,34)
 3  6: (-4,25,34,30,7,-28,-1,4) (-41,13,76,67,36,48,-1,40)
 3  7: (-3,34,57,73,52,40,9,-4) (-45,14,72,54,62,0,16,27)
 3  8: (-2,46,72,71,53,47,9,-1) (-22,27,78,83,83,36,9,31)
 3  9: (-4,51,75,42,35,-8,8,0) (-51,14,86,69,55,15,6,36)
 3 10: (-2,40,42,35,28,-4,5,-1) (-43,12,78,75,22,0,-1,33)
 3 11: (-5,29,42,43,7,30,46,1) (-22,49,85,53,5,7,-2,53)
 3 12: (8,28,64,38,26,13,4,-1) (-51,-11,12,4,2,2,6,2)
 3 13: (-7,31,61,36,1,30,5,14) (-54,24,52,65,36,-1,29,17)
 3 14: (-1,65,83,59,27,30,27,6) (-22,-14,20,8,-1,3,5,8)
 3 15: (-45,21,5,30,43,67,49,8) (-6,2,-2,13,3,7,1,0)
 3 16: (-23,3,10,30,57,56,0,0) (-21,-3,19,17,29,19,0,0)
 3 17: (-15,-6,32,52,64,24,0,0) (15,20,17,37,26,10,0,0)
 3 18: (-19,-4,23,53,36,0,0,0) (-12,25,24,30,0,0,0,0)
 3 19: (-16,15,26,41,0,0,0,0) (27,31,24,-2,0,0,0,0)
 3 20: (-4,23,36,0,0,0,0,0) (-11,-1,21,0,0,0,0,0)
 3 21: (8,42,0,0,0,0,0,0) (-12,0,0,0,0,0,0,0)
 3 22: (-95,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 3 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 4  0: (3,-22,-11,12,0,10,7,3) (12,-9,-2,37,5,19,14,41)
 4  1: (-19,22,11,-1,14,-2,4,0) (-26,2,22,15,17,48,59,110)
 4  2: (-10,18,6,2,4,-2,8,2) (0,7,33,10,43,42,62,103)
 4  3: (-2,12,28,12,18,10,7,-1) (-37,-24,48,36,66,47,41,76)
 4  4: (-4,38,26,39,0,7,4,-3) (-30,1,51,51,50,48,38,67)
 4  5: (-4,14,32,39,1,-3,-2,4) (-50,-16,61,66,48,47,44,74)
 4  6: (-7,13,39,29,16,-9,10,-6) (-42,-7,61,78,59,48,48,46)
 4  7: (-4,26,59,75,57,42,21,-9) (-39,1,67,47,71,55,32,65)
 4  8: (-6,32,65,73,50,46,0,-7) (-62,-6,70,77,57,41,22,49)
 4  9: (-3,33,65,35,26,9,0,0) (-43,3,74,46,44,11,-5,63)
 4 10: (-5,25,37,29,36,3,0,-1) (-40,2,61,75,34,-1,11,31)
 4 11: (-3,22,35,28,-9,5,33,29) (-13,38,72,46,9,-3,36,80)
 4 12: (4,28,60,45,3,6,19,17) (-34,-17,14,32,3,2,13,24)
 4 13: (-5,30,52,33,17,25,14,14) (-44,8,67,60,18,23,10,29)
 4 14: (-1,63,57,42,43,35,11,11) (-25,18,36,32,12,13,6,13)
 4 15: (-28,-2,22,37,40,45,36,0) (-19,-1,18,23,9,17,25,0)
 4 16: (-20,6,9,25,55,53,-1,0) (8,9,28,26,11,24,0,0)
 4 17: (-18,-12,22,44,52,2,0,0) (-10,24,34,23,14,2,0,0)
 4 18: (-23,-7,21,41,22,0,0,0) (-9,19,26,22,1,0,0,0)
 4 19: (-9,11,38,32,0,0,0,0) (9,28,17,4,0,0,0,0)
 4 20: (7,3,11,0,0,0,0,0) (2,7,10,0,0,0,0,0)
 4 21: (-19,20,0,0,0,0,0,0) (-4,0,0,0,0,0,0,0)
 4 22: (-30,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 4 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 5  0: (14,-13,-19,9,2,3,4,2) (2,-17,0,23,4,9,-8,5)
 5  1: (-18,15,8,0,6,-18,2,0) (-21,-11,18,-2,10,20,45,96)
 5  2: (-20,8,6,-12,0,13,2,0) (-26,-4,34,28,30,45,47,89)
 5  3: (0,20,16,-17,15,-2,-1,2) (-32,-21,45,28,34,43,26,66)
 5  4: (-1,21,34,20,16,0,2,7) (-45,-22,28,30,28,41,37,70)
 5  5: (-6,6,23,23,12,3,-6,2) (-43,-10,45,58,45,34,16,66)
 5  6: (-7,10,31,46,16,16,-10,-1) (-46,-13,56,63,58,47,33,59)
 5  7: (-5,19,54,58,58,41,3,-10) (-44,-8,53,44,52,28,26,52)
 5  8: (-6,25,57,58,42,48,1,-1) (-65,-16,56,73,63,29,18,41)
 5  9: (-6,24,53,33,18,17,2,6) (-50,-10,50,33,61,19,4,39)
 5 10: (-6,22,32,29,25,5,4,3) (-40,-4,54,63,44,4,3,49)
 5 11: (-3,17,28,39,-4,7,33,6) (-14,8,48,62,25,9,0,71)
 5 12: (-3,23,61,22,7,-3,15,2) (-37,-14,28,47,20,3,14,31)
 5 13: (-1,29,57,43,21,9,9,13) (-62,6,50,49,24,11,17,21)
 5 14: (-7,37,50,28,32,18,12,7) (-42,-5,26,24,5,21,13,11)
 5 15: (-26,5,20,22,20,32,15,4) (-21,-4,11,1,22,9,11,0)
 5 16: (-25,-2,-6,18,34,41,-3,0) (-7,17,17,23,48,26,4,0)
 5 17: (-23,-9,11,35,47,-4,0,0) (-12,1,11,11,16,2,0,0)
 5 18: (-18,-4,18,35,29,0,0,0) (-12,3,10,7,4,0,0,0)
 5 19: (-11,-5,29,12,0,0,0,0) (2,25,-13,5,0,0,0,0)
 5 20: (1,-4,20,0,0,0,0,0) (-19,-14,-1,0,0,0,0,0)
 5 21: (17,10,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 5 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 5 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 6  0: (-4,-22,-17,17,3,11,14,16) (-4,-11,-8,15,6,7,-14,-9)
 6  1: (-6,-2,17,2,6,0,0,10) (-14,-15,23,17,9,20,31,65)
 6  2: (-7,-4,3,14,-5,6,4,8) (-29,-16,27,23,16,27,18,52)
 6  3: (-2,8,30,8,23,2,15,9) (-42,-13,36,47,18,38,30,44)
 6  4: (-6,12,20,37,9,16,3,13) (-68,-23,38,63,43,28,17,35)
 6  5: (-8,6,25,30,11,8,27,0) (-41,-25,32,57,37,28,18,19)
 6  6: (-8,6,23,34,26,13,10,-4) (-34,-11,40,61,41,57,42,29)
 6  7: (-5,15,51,58,62,44,21,-4) (-41,-7,44,61,69,50,51,39)
 6  8: (-8,16,48,60,43,38,2,-2) (-46,-14,41,68,58,49,11,32)
 6  9: (-11,13,44,22,19,13,-3,-5) (-53,-14,41,47,48,25,4,52)
 6 10: (-7,15,28,27,25,8,2,6) (-44,-8,40,56,40,6,9,7)
 6 11: (-4,13,29,37,-1,14,17,15) (-24,-5,32,54,9,12,10,59)
 6 12: (-11,17,41,32,15,3,6,14) (-36,-14,23,45,29,5,1,19)
 6 13: (-4,19,43,35,15,4,13,1) (-52,6,52,61,14,23,15,25)
 6 14: (-9,43,50,13,30,19,14,12) (-38,-6,22,9,4,14,9,17)
 6 15: (-36,-6,15,18,24,31,33,0) (-20,-11,7,7,10,16,16,3)
 6 16: (-16,4,-4,18,37,39,-1,0) (-20,-6,1,9,29,27,2,0)
 6 17: (-18,-13,11,33,48,6,0,0) (-2,3,0,16,19,4,0,0)
 6 18: (-19,-5,16,32,23,0,0,0) (5,12,8,5,1,0,0,0)
 6 19: (-14,4,24,16,0,0,0,0) (5,19,-13,-1,0,0,0,0)
 6 20: (8,6,25,0,0,0,0,0) (9,-9,9,0,0,0,0,0)
 6 21: (25,15,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 6 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 6 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 7  0: (6,-6,-7,6,4,14,3,21) (-2,-21,-14,14,-1,-5,6,-8)
 7  1: (-1,1,13,3,15,7,17,26) (-33,-34,12,6,8,13,20,29)
 7  2: (-2,-1,1,25,6,16,19,27) (-22,-7,9,14,16,35,50,65)
 7  3: (-1,6,34,8,32,23,18,30) (-40,-9,21,45,52,37,31,56)
 7  4: (-9,4,21,42,35,20,11,25) (-45,-20,18,64,42,48,22,38)
 7  5: (-6,4,23,44,35,12,20,10) (-40,-24,17,41,41,48,24,48)
 7  6: (-8,4,23,32,29,37,12,-11) (-32,-16,20,46,34,61,59,44)
 7  7: (-9,9,43,55,38,34,22,-5) (-54,-16,26,50,55,39,42,43)
 7  8: (-8,13,42,50,45,35,7,0) (-61,-19,32,53,40,46,24,35)
 7  9: (-9,8,35,28,15,12,-3,-2) (-48,-17,32,36,60,24,-2,47)
 7 10: (-8,10,24,28,36,3,3,-4) (-48,-9,29,50,56,21,5,36)
 7 11: (-5,12,22,27,3,-1,4,11) (-22,-17,24,47,38,21,22,49)
 7 12: (-3,14,45,24,7,8,14,-3) (-31,-9,26,46,44,10,13,14)
 7 13: (-5,16,40,39,2,14,5,7) (-56,-4,41,53,35,9,25,41)
 7 14: (-8,38,38,14,16,20,7,27) (-32,-17,24,34,8,0,2,20)
 7 15: (-10,7,14,12,27,47,51,0) (-33,-19,23,15,8,28,12,0)
 7 16: (-16,3,-2,14,28,39,2,0) (-26,-4,1,18,35,27,7,0)
 7 17: (-19,-12,8,30,39,10,0,0) (-7,-4,12,14,12,-2,0,0)
 7 18: (-20,-13,8,27,32,0,0,0) (-15,1,-1,-4,1,0,0,0)
 7 19: (-21,-6,15,25,0,0,0,0) (19,20,11,-3,0,0,0,0)
 7 20: (5,5,9,0,0,0,0,0) (18,1,0,0,0,0,0,0)
 7 21: (15,7,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 7 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 7 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 8  0: (-2,-2,-2,13,9,13,15,43) (-1,-32,-20,19,-16,-26,-1,-21)
 8  1: (-2,1,13,8,17,10,48,44) (-24,-8,3,-4,18,28,26,45)
 8  2: (-5,-3,19,-5,12,25,25,36) (-19,-8,8,25,32,45,36,57)
 8  3: (-4,4,28,13,30,38,32,23) (-43,-24,15,43,37,41,39,54)
 8  4: (-8,0,19,41,26,26,24,26) (-43,-33,7,20,43,36,33,35)
 8  5: (-8,2,23,31,33,23,24,15) (-49,-23,11,36,41,37,38,35)
 8  6: (-8,2,20,35,37,22,23,15) (-30,-15,17,44,41,59,54,43)
 8  7: (-8,7,36,44,37,31,28,7) (-55,-23,19,50,45,37,42,42)
 8  8: (-11,7,36,39,35,16,6,11) (-55,-25,17,43,36,45,26,32)
 8  9: (-11,3,24,21,9,18,-4,16) (-50,-21,18,38,42,46,11,59)
 8 10: (-9,8,21,18,42,1,6,15) (-33,-10,22,43,45,9,5,39)
 8 11: (-6,13,25,37,15,12,10,13) (-19,-23,17,31,28,23,19,43)
 8 12: (-1,10,27,24,9,-1,12,9) (-31,-9,20,39,34,29,20,48)
 8 13: (-6,14,42,40,18,26,7,24) (-56,-3,41,50,43,17,19,31)
 8 14: (-14,30,24,6,10,20,20,22) (-45,-19,17,-3,17,13,19,30)
 8 15: (-22,1,-4,1,25,32,42,2) (-33,-24,1,3,19,19,27,6)
 8 16: (-16,3,-3,14,35,34,6,0) (-9,-14,0,8,18,38,4,0)
 8 17: (-27,-14,-1,21,33,5,0,0) (-10,-7,6,6,9,16,0,0)
 8 18: (-22,-11,6,25,29,0,0,0) (-9,5,1,-3,2,0,0,0)
 8 19: (-18,9,17,7,0,0,0,0) (5,10,0,4,0,0,0,0)
 8 20: (8,10,13,0,0,0,0,0) (31,22,1,0,0,0,0,0)
 8 21: (-15,3,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 8 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 8 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 9  0: (5,-1,-3,14,10,6,4,22) (0,-33,-11,-1,-22,-9,1,-26)
 9  1: (-8,2,20,3,6,26,23,31) (-7,-8,-6,7,18,11,30,44)
 9  2: (-3,3,15,15,25,26,29,38) (-19,-23,-4,25,20,37,51,52)
 9  3: (-4,4,36,39,28,29,20,31) (-39,-30,-10,17,23,27,30,39)
 9  4: (-8,2,18,11,22,19,21,17) (-48,-28,-1,28,27,43,29,36)
 9  5: (-12,-2,12,17,29,14,5,14) (-44,-22,-2,26,35,47,28,43)
 9  6: (-10,1,17,25,32,28,27,21) (-43,-23,6,30,34,47,43,27)
 9  7: (-9,3,26,39,39,33,27,12) (-55,-25,8,37,46,35,41,42)
 9  8: (-12,3,29,35,28,22,11,11) (-57,-25,8,32,31,42,26,38)
 9  9: (-11,2,20,20,13,17,-1,12) (-45,-19,12,33,35,41,-6,44)
 9 10: (-10,4,20,18,21,4,4,19) (-32,-15,14,35,28,14,9,36)
 9 11: (-2,12,23,41,13,3,7,13) (-13,-19,6,22,18,15,9,30)
 9 12: (-8,1,19,14,10,7,11,2) (-31,-9,16,34,46,40,31,27)
 9 13: (-8,14,38,39,22,26,14,9) (-43,-19,23,32,21,12,20,24)
 9 14: (-15,24,32,8,15,22,24,7) (-17,-31,-7,0,6,11,8,29)
 9 15: (-29,-4,-2,-1,1,17,21,-1) (-9,-22,-11,8,19,16,26,-4)
 9 16: (-16,4,-2,15,37,38,1,0) (-19,-25,-4,6,17,19,2,0)
 9 17: (-21,-13,-2,14,28,12,0,0) (-22,-5,1,-3,5,0,0,0)
 9 18: (-30,-15,7,20,11,0,0,0) (-8,13,10,1,1,0,0,0)
 9 19: (-17,2,13,11,0,0,0,0) (2,12,2,-6,0,0,0,0)
 9 20: (23,16,13,0,0,0,0,0) (49,29,-2,0,0,0,0,0)
 9 21: (6,10,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 9 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
 9 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
10  0: (-6,-7,-2,26,23,18,11,27) (0,-11,-8,-3,-16,-23,-15,-19)
10  1: (-12,-3,19,5,11,10,13,20) (-4,-13,-10,14,13,12,16,40)
10  2: (-1,5,19,20,14,21,18,23) (-13,-25,-13,20,12,26,16,30)
10  3: (-8,1,23,22,30,28,4,14) (-37,-35,-13,19,16,20,20,30)
10  4: (-13,0,13,17,23,15,10,15) (-37,-37,-12,3,19,20,24,27)
10  5: (-13,-4,8,20,19,19,10,-2) (-39,-23,-6,19,23,24,23,27)
10  6: (-11,0,15,23,27,26,24,16) (-42,-26,-2,23,30,29,25,16)
10  7: (-10,0,19,28,21,26,13,0) (-54,-27,-2,23,32,29,32,9)
10  8: (-17,-2,18,24,16,6,5,-3) (-53,-24,-1,24,28,30,27,27)
10  9: (-13,0,16,19,14,22,0,3) (-49,-22,4,23,28,26,20,38)
10 10: (-12,1,14,19,20,-5,6,8) (-35,-15,8,25,37,21,11,28)
10 11: (-5,5,15,22,11,6,4,5) (-4,-17,-2,17,21,13,24,27)
10 12: (-12,-3,11,16,0,1,14,6) (-22,-11,12,36,41,28,11,38)
10 13: (-4,15,41,46,7,17,13,18) (-27,-28,7,18,-3,20,17,32)
10 14: (-14,16,26,2,22,13,0,20) (-8,-35,-6,-4,17,23,14,23)
10 15: (-28,-3,-4,-9,14,22,20,2) (-23,-25,-7,14,15,24,31,3)
10 16: (-25,-3,-7,15,22,31,-2,0) (-8,-22,-10,4,8,14,13,0)
10 17: (-20,-10,-4,17,23,3,0,0) (-16,-14,1,6,1,1,0,0)
10 18: (-21,-12,8,21,21,0,0,0) (-10,8,2,-4,3,0,0,0)
10 19: (-4,0,8,12,0,0,0,0) (3,6,-8,0,0,0,0,0)
10 20: (1,8,15,0,0,0,0,0) (15,14,4,0,0,0,0,0)
10 21: (9,3,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
10 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
10 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
11  0: (-17,-17,-2,17,26,18,16,19) (-3,-12,-10,-8,-13,-19,-16,-14)
11  1: (-15,-3,12,9,13,8,17,18) (-11,-23,-17,2,25,22,18,20)
11  2: (-5,0,14,25,16,28,24,31) (-13,-27,-21,2,14,21,12,18)
11  3: (-9,-3,12,21,22,11,26,21) (-24,-40,-22,-1,9,12,10,21)
11  4: (-14,-6,4,13,12,18,5,-3) (-32,-36,-17,3,8,15,22,24)
11  5: (-16,-6,4,11,12,17,-1,4) (-24,-25,-10,9,18,15,30,12)
11  6: (-13,-3,10,22,31,22,19,9) (-37,-27,-9,8,18,24,27,13)
11  7: (-14,-2,14,24,21,25,22,7) (-56,-32,-9,13,20,19,21,6)
11  8: (-15,-2,13,24,19,9,3,7) (-49,-26,-6,14,19,25,29,14)
11  9: (-13,-1,12,16,12,10,-8,3) (-53,-24,-3,14,20,34,11,32)
11 10: (-13,0,12,14,18,-9,1,14) (-45,-18,1,12,22,27,-3,24)
11 11: (-8,0,12,26,11,18,5,16) (3,-14,-5,10,21,4,12,35)
11 12: (-12,-2,11,20,19,11,-3,2) (-34,-21,3,28,29,19,26,37)
11 13: (-9,16,38,44,21,20,14,12) (-13,-44,-7,11,-9,10,5,16)
11 14: (-37,8,11,2,17,6,14,27) (-12,-34,-10,-6,-5,5,8,9)
11 15: (-34,-9,-4,-2,11,13,14,4) (-20,-25,-9,1,10,11,17,14)
11 16: (-25,-6,-6,7,16,24,7,0) (-5,-24,-7,3,6,13,10,0)
11 17: (-20,-10,-1,8,21,6,0,0) (-9,-14,-6,0,4,6,0,0)
11 18: (-24,-14,3,17,8,0,0,0) (-3,7,2,-11,9,0,0,0)
11 19: (-14,-4,2,6,0,0,0,0) (16,6,-14,-12,0,0,0,0)
11 20: (0,13,8,0,0,0,0,0) (8,-14,0,0,0,0,0,0)
11 21: (9,15,0,0,0,0,0,0) (-14,0,0,0,0,0,0,0)
11 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
11 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
12  0: (4,-19,-3,8,10,8,5,9) (-2,-30,-19,-15,-10,-18,-11,-12)
12  1: (-16,-1,2,12,14,15,9,12) (-19,-31,-24,-9,-7,9,14,17)
12  2: (-13,-3,9,13,15,22,9,19) (-25,-35,-26,-10,-4,3,5,10)
12  3: (-19,-6,3,18,9,22,5,3) (-20,-40,-24,-9,1,4,3,10)
12  4: (-18,-9,1,8,12,17,10,9) (-30,-34,-18,-6,3,8,9,10)
12  5: (-16,-7,2,7,14,17,14,7) (-27,-27,-16,0,9,13,17,12)
12  6: (-13,-4,7,18,16,13,19,13) (-48,-30,-14,2,9,15,18,18)
12  7: (-16,-4,8,18,23,19,12,5) (-46,-33,-14,3,11,12,15,12)
12  8: (-19,-4,6,13,9,7,4,7) (-55,-26,-9,6,12,15,17,16)
12  9: (-16,-3,8,10,9,13,4,0) (-54,-26,-6,6,14,19,17,18)
12 10: (-15,0,10,14,20,14,6,4) (-52,-22,-10,2,17,7,19,20)
12 11: (-20,-9,5,14,12,13,-5,-3) (2,-15,-7,6,19,17,15,23)
12 12: (-11,0,11,20,13,6,10,13) (-45,-34,-11,11,17,10,15,16)
12 13: (-23,5,24,26,12,28,8,30) (-47,-42,-13,-10,2,7,7,10)
12 14: (-52,-6,2,6,9,3,10,10) (-14,-22,-15,-6,-2,8,3,9)
12 15: (-26,-7,0,2,10,14,19,1) (-19,-26,-11,-3,5,10,15,0)
12 16: (-21,-5,-2,2,14,16,3,0) (-10,-27,-13,-1,7,9,12,0)
12 17: (-19,-9,0,13,19,7,0,0) (-7,-22,-4,-1,2,8,0,0)
12 18: (-27,-11,6,14,9,0,0,0) (-7,8,4,1,17,0,0,0)
12 19: (-19,1,15,9,0,0,0,0) (23,13,-17,0,0,0,0,0)
12 20: (2,13,28,0,0,0,0,0) (2,-11,-7,0,0,0,0,0)
12 21: (-14,4,0,0,0,0,0,0) (-16,0,0,0,0,0,0,0)
12 22: (-21,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
12 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
13  0: (-6,-16,0,3,5,7,7,10) (0,-18,-22,-17,-11,-14,-9,-10)
13  1: (-11,-3,0,7,8,5,12,16) (0,-33,-23,-11,-4,6,1,6)
13  2: (-16,-5,3,9,15,12,14,14) (-11,-34,-23,-12,-4,2,1,1)
13  3: (-15,-7,-1,6,9,8,5,13) (-12,-29,-20,-9,-2,2,3,2)
13  4: (-21,-9,1,6,8,10,11,8) (-8,-29,-17,-7,0,5,7,8)
13  5: (-18,-6,1,7,5,6,3,14) (-21,-30,-16,-5,2,5,11,9)
13  6: (-14,-5,4,11,13,14,17,12) (-34,-31,-16,-4,3,7,7,11)
13  7: (-20,-7,2,11,11,16,13,17) (-41,-33,-14,-3,5,7,8,16)
13  8: (-21,-6,2,9,11,12,3,11) (-49,-29,-11,1,6,12,12,15)
13  9: (-17,-4,6,11,7,15,9,14) (-56,-29,-10,1,7,12,5,18)
13 10: (-10,-1,10,14,15,19,10,15) (-38,-27,-13,-1,5,8,11,17)
13 11: (-14,-1,7,11,10,5,0,5) (12,-20,-10,0,9,18,17,15)
13 12: (-9,2,10,16,18,14,12,14) (-21,-42,-23,-3,4,3,4,4)
13 13: (-44,-6,4,1,9,6,10,12) (-17,-35,-15,-9,-6,0,1,3)
13 14: (-45,-5,2,5,2,7,6,13) (-6,-26,-17,-7,-2,-1,1,6)
13 15: (-36,-4,1,3,9,13,20,-2) (-2,-25,-15,-5,0,5,6,3)
13 16: (0,0,0,5,11,13,17,0) (-16,-20,-11,-6,2,4,8,0)
13 17: (-16,-11,-2,7,13,17,0,0) (-13,-8,1,9,4,10,0,0)
13 18: (-24,-9,2,17,2,0,0,0) (-4,12,2,-1,0,0,0,0)
13 19: (-3,11,16,3,0,0,0,0) (26,13,-12,-1,0,0,0,0)
13 20: (0,36,-6,0,0,0,0,0) (-2,-5,0,0,0,0,0,0)
13 21: (0,6,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
13 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
13 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
14  0: (0,-16,-1,1,4,8,7,5) (-1,-13,-25,-13,-8,-6,-4,-5)
14  1: (-15,-4,1,6,6,9,10,9) (-7,-29,-17,-10,-4,-1,0,0)
14  2: (-21,-4,0,5,6,5,3,5) (-8,-23,-17,-10,-4,-1,0,1)
14  3: (-6,-10,-2,3,4,5,6,5) (-2,-20,-17,-8,-3,0,1,2)
14  4: (-15,-8,-1,3,3,3,2,5) (-7,-25,-15,-7,-2,0,2,2)
14  5: (-6,-6,1,5,6,5,11,8) (1,-28,-14,-6,-1,3,4,4)
14  6: (-18,-7,1,6,9,9,7,11) (-13,-30,-15,-5,1,4,4,6)
14  7: (-19,-7,1,6,7,10,9,6) (-23,-32,-11,-3,2,5,6,9)
14  8: (-23,-4,2,8,8,7,4,9) (-29,-29,-12,-2,3,5,8,10)
14  9: (0,-3,5,10,10,12,16,7) (-23,-35,-12,-3,2,4,2,9)
14 10: (10,-2,6,11,13,13,-1,10) (-21,-27,-10,-4,1,6,7,8)
14 11: (-19,-3,3,6,8,7,0,15) (13,-25,-15,-6,4,5,8,10)
14 12: (-19,0,8,14,18,20,16,18) (-6,-43,-26,-6,-3,-1,3,3)
14 13: (-45,-9,2,7,10,11,7,4) (-4,-40,-16,-6,-4,-2,1,1)
14 14: (-29,-7,-2,2,4,2,6,8) (-1,-24,-15,-4,0,4,5,6)
14 15: (-41,-2,1,0,5,6,1,4) (6,-21,-11,-7,-2,2,3,17)
14 16: (4,6,-2,1,4,7,0,0) (11,-18,-10,-1,5,6,7,0)
14 17: (-1,-6,-2,5,14,14,0,0) (-3,-17,-4,3,3,12,0,0)
14 18: (-13,-13,2,19,17,0,0,0) (9,5,3,-2,-1,0,0,0)
14 19: (-3,7,22,7,0,0,0,0) (23,14,-8,-4,0,0,0,0)
14 20: (-7,27,0,0,0,0,0,0) (6,1,0,0,0,0,0,0)
14 21: (-5,-5,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
14 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
14 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
15  0: (-3,-2,0,1,4,3,6,5) (0,-10,-25,-8,-4,-1,0,0)
15  1: (-3,-6,-1,5,6,6,5,4) (-2,-38,-14,-8,-4,-2,-1,-1)
15  2: (-9,-9,-1,3,4,4,3,4) (-4,-14,-17,-7,-3,-1,0,1)
15  3: (-5,-8,1,2,3,4,2,4) (-2,-25,-13,-5,-2,0,1,1)
15  4: (-6,-5,0,2,2,3,4,3) (-4,-25,-12,-5,-1,1,2,2)
15  5: (-9,-4,-1,3,5,5,4,3) (0,-28,-12,-5,0,2,3,3)
15  6: (-21,-3,1,6,7,7,6,5) (-11,-34,-12,-3,1,3,4,4)
15  7: (-19,-5,2,5,6,5,6,4) (-16,-34,-11,-3,2,4,5,6)
15  8: (-18,-2,2,6,7,8,7,8) (-17,-31,-12,-3,2,4,4,6)
15  9: (32,2,4,7,9,6,12,9) (-11,-38,-10,-2,2,3,5,6)
15 10: (25,-2,2,7,7,7,5,4) (-11,-31,-9,-4,1,4,5,5)
15 11: (7,-1,2,7,8,13,3,9) (27,-35,-18,-9,-2,1,3,3)
15 12: (9,-6,5,16,14,15,13,14) (-5,-48,-21,-7,-1,0,1,1)
15 13: (-2,12,3,5,7,6,7,7) (0,-41,-19,-7,-2,-1,0,1)
15 14: (4,11,6,5,3,4,4,3) (0,-31,-13,-2,-2,1,3,3)
15 15: (-29,21,9,4,3,9,5,10) (-4,-18,-6,-4,1,4,5,10)
15 16: (26,13,-4,0,5,6,4,0) (0,-16,-13,-5,2,3,3,0)
15 17: (-2,-7,-4,3,8,14,0,0) (0,-29,-3,5,0,4,0,0)
15 18: (-10,-19,-1,11,-5,0,0,0) (2,5,-8,-3,-8,0,0,0)
15 19: (-1,10,23,7,0,0,0,0) (22,0,-9,1,0,0,0,0)
15 20: (-4,12,0,0,0,0,0,0) (-1,-8,-3,0,0,0,0,0)
15 21: (0,4,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
15 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
15 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
16  0: (-3,-2,-4,0,1,4,5,4) (0,-12,-6,-3,4,3,4,5)
16  1: (-11,-3,-2,2,3,5,6,4) (-2,-20,-7,-6,-1,1,1,2)
16  2: (-16,-11,-3,3,6,5,4,5) (-1,-12,-12,-5,-1,0,1,2)
16  3: (-27,-16,0,0,3,3,3,3) (-1,-14,-16,-5,-1,1,3,3)
16  4: (-17,-14,-4,1,2,3,4,1) (-4,-12,-12,-5,0,2,3,4)
16  5: (-11,3,-1,3,4,5,6,5) (-1,-34,-12,-5,0,2,3,4)
16  6: (-4,-1,0,5,8,7,8,7) (-8,-29,-11,-3,1,3,4,5)
16  7: (-7,9,2,4,6,5,8,7) (-7,-26,-9,-5,1,3,4,5)
16  8: (1,19,0,5,6,8,8,5) (-6,-25,-10,-5,2,4,5,6)
16  9: (37,23,5,4,8,7,5,9) (-6,-20,-12,-2,0,3,3,5)
16 10: (18,14,2,4,5,11,1,3) (-8,-23,-9,-5,-1,2,5,5)
16 11: (-47,-5,0,5,8,6,9,5) (25,-25,-12,-3,3,2,2,3)
16 12: (-10,11,9,13,10,9,10,11) (-1,-14,-7,-7,-1,1,1,2)
16 13: (-4,33,16,6,7,10,8,7) (0,-32,-19,-2,0,2,2,3)
16 14: (-30,18,5,-2,2,3,6,1) (0,-16,-13,1,-1,-1,1,2)
16 15: (-34,33,9,-2,0,4,2,3) (-2,-10,-10,-6,2,4,2,1)
16 16: (-6,12,-1,1,5,0,-6,0) (-2,-7,-13,-4,5,4,-8,0)
16 17: (-24,-14,-2,6,8,3,0,0) (3,-12,-5,5,-1,-8,0,0)
16 18: (-31,-18,2,7,7,0,0,0) (-2,-6,-6,-10,0,0,0,0)
16 19: (-36,5,28,5,0,0,0,0) (7,-3,-15,-2,0,0,0,0)
16 20: (-37,-11,1,0,0,0,0,0) (-2,-1,-1,0,0,0,0,0)
16 21: (-42,2,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
16 22: (-26,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
16 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
17  0: (-1,-4,-5,4,-7,3,-1,3) (0,-5,-14,10,14,14,9,12)
17  1: (-1,-13,-8,-2,-7,0,5,3) (0,-1,-18,-1,-2,-2,0,3)
17  2: (-4,-6,0,8,-3,1,-3,1) (0,-2,0,-8,-1,0,3,3)
17  3: (-2,3,5,2,6,2,0,4) (-1,0,3,-4,-2,1,1,2)
17  4: (-2,4,-3,-2,4,3,-5,-6) (0,-4,-13,-7,-4,1,2,4)
17  5: (19,-3,-5,1,5,4,2,1) (0,-23,-12,-7,-1,2,2,3)
17  6: (16,7,-1,0,3,8,3,0) (-5,-12,-3,-11,1,1,2,2)
17  7: (10,19,1,1,6,1,-4,5) (-1,4,1,-7,-1,3,2,5)
17  8: (41,41,1,5,-1,6,1,6) (0,-17,-8,-9,0,2,4,5)
17  9: (86,43,6,2,8,-3,8,-1) (-6,-27,-15,-7,-5,3,-4,2)
17 10: (53,22,5,-1,0,2,-12,2) (-2,6,-5,-5,5,9,2,4)
17 11: (22,4,-1,-1,2,11,5,7) (20,-21,-1,12,9,5,5,4)
17 12: (55,0,7,6,5,12,8,-7) (0,-3,8,11,4,2,5,1)
17 13: (27,1,-1,1,0,2,1,-3) (-1,-9,16,2,-4,-4,0,-1)
17 14: (15,9,9,10,4,2,9,8) (0,-3,5,1,-5,-1,1,1)
17 15: (-2,14,14,4,-5,-2,-4,3) (0,4,7,-12,-11,5,-2,-3)
17 16: (18,9,0,-7,5,-9,4,0) (-1,-17,-8,-3,-3,-10,3,0)
17 17: (3,-7,0,2,12,7,0,0) (4,6,-9,5,-3,2,0,0)
17 18: (-1,-12,-1,4,10,0,0,0) (-2,-5,-3,6,-6,0,0,0)
17 19: (-2,-2,3,-2,0,0,0,0) (-1,-3,-5,-7,0,0,0,0)
17 20: (0,-8,-1,0,0,0,0,0) (0,-3,0,0,0,0,0,0)
17 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
17 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
17 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
18  0: (-1,-3,-6,3,5,5,10,4) (0,-3,-8,10,15,25,14,18)
18  1: (0,-10,4,3,-6,6,-6,-3) (0,-8,-16,-14,-1,3,-3,1)
18  2: (0,2,-4,-1,-4,0,-4,1) (0,-2,-9,-2,-6,-1,4,2)
18  3: (-3,3,3,2,1,-4,-6,-3) (0,-2,-4,-4,-4,-4,2,2)
18  4: (0,14,6,0,8,2,9,0) (-2,-10,-13,-15,1,4,3,2)
18  5: (5,18,-1,4,3,-2,-3,10) (0,-10,-21,-13,-6,2,1,0)
18  6: (3,21,4,5,-4,-2,4,6) (0,1,-2,-8,-7,-2,6,3)
18  7: (19,33,3,-4,-4,-3,5,-8) (-1,11,0,-11,4,2,5,3)
18  8: (31,43,-6,0,-1,0,4,-3) (-1,-12,-13,-4,0,1,15,3)
18  9: (72,44,4,-3,-1,2,-2,1) (-1,-13,-11,-9,-4,6,2,-2)
18 10: (33,8,1,2,7,-1,0,2) (-1,3,-3,9,12,1,6,2)
18 11: (0,0,-8,10,7,-4,-1,-3) (13,-5,3,17,8,-2,-2,-2)
18 12: (9,-11,-15,11,-3,4,-2,-9) (-1,-1,23,12,13,-1,10,0)
18 13: (-1,-3,4,-5,18,-3,-9,7) (0,2,16,10,-1,4,1,4)
18 14: (18,17,10,4,-9,-11,0,-15) (0,-2,1,-1,7,7,12,10)
18 15: (-6,31,30,-12,-1,-4,3,2) (0,3,-12,-3,11,-6,6,2)
18 16: (10,1,0,-13,-1,6,1,0) (0,9,-6,-11,8,-7,-6,0)
18 17: (-4,-9,-6,-15,-1,-3,0,0) (-3,-8,-17,-19,-4,1,0,0)
18 18: (-3,-8,-9,-1,3,0,0,0) (0,-3,-2,0,2,0,0,0)
18 19: (-2,4,-14,0,0,0,0,0) (1,-11,-18,-11,0,0,0,0)
18 20: (0,2,1,0,0,0,0,0) (3,-3,-2,0,0,0,0,0)
18 21: (0,-1,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
18 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
18 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
19  0: (-1,-7,-2,-4,-3,-9,-3,3) (0,-5,-1,12,19,31,16,24)
19  1: (0,-7,-9,2,-3,6,-9,12) (0,-2,-13,-7,-9,-4,0,-1)
19  2: (-3,-6,-4,-15,-1,2,-3,-6) (0,-4,-5,-5,-14,-10,-4,-3)
19  3: (-5,1,0,-4,-1,5,-3,-2) (0,0,-6,-9,-11,-6,2,1)
19  4: (1,21,1,-3,6,4,4,-12) (1,-5,-14,-15,0,5,-2,2)
19  5: (12,16,-1,0,0,-3,2,3) (0,-7,-24,-23,0,13,-7,6)
19  6: (16,7,6,0,-2,11,-7,0) (0,-2,14,-8,-1,-4,-1,3)
19  7: (21,31,5,-9,-4,-3,2,-2) (-1,12,4,-12,-9,2,-1,12)
19  8: (38,40,-3,-4,-1,-11,7,8) (-3,-12,-10,-6,-3,-4,13,2)
19  9: (63,36,-7,9,-7,-5,1,3) (-5,-7,-15,3,-12,-3,2,1)
19 10: (3,3,-1,2,12,18,0,5) (-12,-17,6,-9,7,-4,-2,-2)
19 11: (11,-3,-9,-6,-2,-9,-2,7) (-2,-22,-5,13,-2,-1,4,2)
19 12: (-18,-19,-11,-8,-11,-12,-6,-5) (-1,-5,18,12,18,6,4,-4)
19 13: (-7,-8,4,-5,0,-5,-8,-4) (0,2,10,20,-12,-10,-4,11)
19 14: (8,12,2,3,2,-9,-3,1) (-3,-2,18,-15,-15,-4,8,-3)
19 15: (-5,46,24,18,3,2,-11,1) (3,0,0,-10,-17,-4,-4,2)
19 16: (1,-8,-10,-16,-3,-9,0,0) (1,-2,-3,-2,6,-8,1,0)
19 17: (-12,-10,-11,-5,-12,-1,0,0) (1,-11,-5,-9,-35,-2,0,0)
19 18: (-7,-14,-10,-16,2,0,0,0) (0,5,-14,-12,-2,0,0,0)
19 19: (0,-1,-17,-2,0,0,0,0) (-5,-22,-13,0,0,0,0,0)
19 20: (-3,-17,-2,0,0,0,0,0) (-7,-9,-2,0,0,0,0,0)
19 21: (-9,-6,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
19 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
19 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
20  0: (0,1,3,-15,-17,-8,0,-18) (0,-1,-10,9,17,9,19,27)
20  1: (-1,-3,1,-7,3,11,1,-2) (0,-4,-9,5,-3,-1,-1,0)
20  2: (-1,-9,5,-2,-14,2,2,-6) (0,1,1,5,0,-3,0,2)
20  3: (-4,0,-3,-4,2,-7,2,-2) (0,-2,-1,0,-11,6,5,0)
20  4: (0,40,3,-18,5,-6,-1,6) (0,-4,-12,1,-12,1,1,2)
20  5: (1,9,-1,4,-4,-7,-2,3) (-1,-10,-1,-10,-8,17,-1,17)
20  6: (9,37,-4,-10,1,-3,-12,-3) (-2,-6,6,7,-5,-1,3,13)
20  7: (21,42,-6,-10,-10,-24,-2,-7) (-3,20,6,-1,-7,6,-2,20)
20  8: (38,44,-8,-14,-22,-19,-6,-11) (0,-20,-14,-13,-6,3,13,19)
20  9: (46,16,-15,-16,-21,-4,-2,-12) (-8,-1,-11,-16,-10,-13,1,-7)
20 10: (-11,-19,-13,-22,-6,15,-8,-13) (-1,-11,10,-4,3,3,0,-18)
20 11: (4,-14,-10,-5,0,-2,-4,-7) (-2,-13,1,-3,-9,4,-7,-3)
20 12: (-11,-20,-6,-1,-2,-17,-24,1) (-3,-17,32,23,8,12,-11,-3)
20 13: (-5,-10,-15,0,-9,-10,-6,-10) (-3,1,4,23,-6,-12,-6,-4)
20 14: (8,17,-8,16,-4,-12,-16,-10) (-2,-1,12,-1,-17,-17,-11,-11)
20 15: (-3,18,12,-14,-25,-7,-6,1) (1,-3,-7,-3,0,-10,-13,0)
20 16: (-2,-5,-11,-5,-6,2,-2,0) (0,2,-7,-6,13,-17,1,0)
20 17: (-3,-6,-7,-1,-10,1,0,0) (-3,-6,-12,-4,-16,1,0,0)
20 18: (0,-3,-4,5,1,0,0,0) (-6,-2,-4,-15,-1,0,0,0)
20 19: (-3,-12,-11,0,0,0,0,0) (-2,-13,-10,-1,0,0,0,0)
20 20: (-5,5,0,0,0,0,0,0) (-2,-2,0,0,0,0,0,0)
20 21: (-3,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
20 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
20 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
21  0: (0,-2,-15,-16,-4,-9,-23,-28) (0,0,-4,-11,1,17,1,28)
21  1: (0,5,-12,-2,1,-5,-10,-15) (0,0,-4,5,-1,1,15,-5)
21  2: (1,-9,-6,-9,-11,-14,-8,-11) (0,-6,-4,-3,-6,3,-2,-1)
21  3: (0,0,0,0,-3,-2,-3,-9) (0,-1,-5,-3,-14,-11,2,-5)
21  4: (-1,8,-11,-8,-17,-6,-8,-2) (0,1,-8,-5,0,3,9,5)
21  5: (-3,-1,3,-8,-23,-4,-5,-9) (0,-4,-5,-12,-2,3,-1,12)
21  6: (7,20,-13,-11,-1,-4,-6,-7) (-1,-13,2,-5,7,-3,4,35)
21  7: (23,28,-14,-39,-8,-26,-20,-1) (-6,1,-17,17,1,-10,5,33)
21  8: (42,36,-24,-21,-33,-33,1,-8) (-5,-14,-1,-6,6,0,3,5)
21  9: (20,-11,-22,-12,-17,0,-3,-7) (-4,1,-17,-7,-17,-3,-1,-6)
21 10: (12,-19,-12,-19,3,-2,-3,-16) (1,-12,33,-3,0,3,-8,-14)
21 11: (0,-14,-5,5,-4,-2,-6,-13) (-2,-14,12,4,3,2,-3,-14)
21 12: (-1,-10,-11,-7,-7,-10,-7,-18) (-2,-6,23,14,12,-20,-18,-22)
21 13: (8,7,-1,1,-9,-15,-1,-5) (0,-4,9,8,-6,-6,-9,-12)
21 14: (15,4,13,-1,-22,-11,-18,-15) (0,5,21,-4,-8,3,-13,-4)
21 15: (-1,16,15,-18,-4,-12,-10,0) (1,1,-10,-6,-12,-6,-13,1)
21 16: (5,2,-3,-6,-2,-11,0,0) (0,-5,-14,-8,5,-14,1,0)
21 17: (1,-12,-6,-10,-9,0,0,0) (0,-2,-3,4,-11,-2,0,0)
21 18: (-5,-4,-5,-5,2,0,0,0) (-3,-13,-4,-16,0,0,0,0)
21 19: (0,-1,-4,-2,0,0,0,0) (-1,0,-1,-2,0,0,0,0)
21 20: (0,-4,-2,0,0,0,0,0) (-2,-2,0,0,0,0,0,0)
21 21: (-2,1,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
21 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
21 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
22  0: (0,-1,-17,-10,-12,-3,-29,-40) (0,-1,-3,-7,10,33,11,27)
22  1: (0,-12,-9,-2,-6,-18,-9,-35) (0,-3,-8,1,0,5,-2,-12)
22  2: (1,-7,-1,-8,-30,-27,-27,-33) (0,-1,4,-10,-8,-7,-10,1)
22  3: (0,-6,-9,-10,-31,-19,-17,-40) (0,0,2,-9,-5,-2,-7,-3)
22  4: (0,-7,-13,-37,-20,-29,-20,-16) (0,-2,-1,6,-7,-7,-7,1)
22  5: (-2,-12,-35,-37,-35,-14,-16,-20) (0,-8,-15,-21,4,-8,-4,-9)
22  6: (11,-24,-28,-26,-28,-28,-19,-24) (0,-22,-21,-13,-7,-8,-11,7)
22  7: (26,14,-25,-29,-21,-35,-22,-12) (-2,-17,-23,31,-3,-11,-12,-2)
22  8: (50,31,-32,-24,-51,-26,-11,-17) (-4,-26,-24,-27,-10,-33,-12,-27)
22  9: (9,-24,-24,-25,-17,-3,-4,-16) (-1,-14,-25,-20,-4,-5,2,-26)
22 10: (14,-20,-23,-21,-5,-3,-1,-7) (-3,-13,39,8,-8,-5,-14,-22)
22 11: (-5,-15,-13,-11,5,1,-11,-14) (-2,-17,30,14,8,-9,-15,-20)
22 12: (3,-15,-12,-7,-11,-6,-19,-22) (0,1,5,3,4,-6,-22,-26)
22 13: (16,18,1,-8,-11,-28,-16,-12) (0,-6,-4,9,-2,-23,-2,-18)
22 14: (15,27,3,-5,-3,-11,-8,0) (0,2,12,-5,-11,-10,-3,-17)
22 15: (-5,12,4,-8,-6,-17,-18,0) (0,0,3,-5,-6,-7,-5,2)
22 16: (0,-8,-10,-9,-8,-9,0,0) (0,-4,6,-1,-11,-10,2,0)
22 17: (-2,-7,-9,-13,-8,1,0,0) (-2,-5,-4,-2,-9,-2,0,0)
22 18: (-2,-4,-1,-10,0,0,0,0) (0,-4,-4,-5,-2,0,0,0)
22 19: (-2,-1,-9,-1,0,0,0,0) (0,2,0,0,0,0,0,0)
22 20: (0,-2,-2,0,0,0,0,0) (0,0,0,0,0,0,0,0)
22 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
22 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
22 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
23  0: (-2,0,-14,-22,-7,-15,-20,-40) (0,0,-9,-15,-6,2,-2,22)
23  1: (-2,-4,-12,-8,-17,-25,-38,-41) (0,-6,-7,0,-6,6,-11,-27)
23  2: (-12,-2,-7,-11,-26,-29,-29,-40) (0,-3,1,-5,1,-13,-18,-19)
23  3: (-7,-7,-9,-28,-37,-26,-34,-33) (0,-1,-3,-13,-27,-10,-13,-37)
23  4: (0,-6,-21,-41,-35,-40,-34,-18) (0,-6,-15,-20,-21,-23,-26,-14)
23  5: (-3,-20,-30,-21,-42,-30,-8,-33) (0,-10,-23,-26,-31,-26,-17,-35)
23  6: (-9,-17,-51,-43,-50,-32,-22,-17) (0,-21,-25,-29,-17,-31,-13,-24)
23  7: (-11,-12,-37,-49,-45,-36,-25,-21) (0,-22,-23,-7,-33,-25,-12,-25)
23  8: (33,22,-35,-45,-46,-30,-8,-10) (-2,-5,-38,-43,6,-17,-12,-45)
23  9: (-29,-35,-36,-34,-14,-14,0,-10) (0,-3,-32,-17,-20,-7,-5,-29)
23 10: (-18,-28,-25,-35,-11,-7,-4,-14) (0,-17,35,-17,-4,-17,-24,-37)
23 11: (-16,-20,-25,-3,-6,6,-12,-8) (0,-6,-17,-6,-3,-5,-9,-37)
23 12: (-3,-27,-13,-6,-3,-15,-10,-11) (0,13,8,1,-2,-2,-18,-25)
23 13: (12,7,-9,-16,-18,-8,-13,-9) (0,1,-3,10,-6,-22,-6,-36)
23 14: (32,32,7,-15,-16,-13,-12,-3) (0,-4,-3,-10,-23,-25,-6,-8)
23 15: (-1,7,-7,-19,-27,-10,-9,0) (0,-9,-15,-13,-9,-15,-20,-5)
23 16: (1,-8,-3,-8,-2,-12,0,0) (0,-2,-8,-14,-14,-24,-2,0)
23 17: (-2,-2,-4,-1,-9,-2,0,0) (-2,-2,-3,-16,-13,-2,0,0)
23 18: (-2,-2,-11,-7,1,0,0,0) (0,-1,-8,-7,0,0,0,0)
23 19: (-2,-2,-4,2,0,0,0,0) (0,1,-12,-2,0,0,0,0)
23 20: (-2,-5,0,0,0,0,0,0) (0,-5,0,0,0,0,0,0)
23 21: (-2,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
23 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
23 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
24  0: (0,0,-3,1,-4,-13,-13,-28) (0,0,-5,-9,-3,-11,-19,23)
24  1: (-5,1,-13,1,-9,-16,-17,-24) (0,-3,-10,-2,-3,-17,-27,-30)
24  2: (-2,-4,-7,1,-16,-22,-11,-20) (0,1,0,-2,-16,-35,-25,-49)
24  3: (1,-8,-9,-19,-21,-38,-12,-24) (0,-5,-3,-7,-28,-23,-27,-43)
24  4: (0,-5,-16,-35,-37,-24,-16,-26) (0,-3,-9,-25,-28,-19,-16,-45)
24  5: (1,-20,-22,-26,-20,-40,-12,-7) (0,-6,-10,-37,-28,-33,-28,-27)
24  6: (-7,-18,-26,-12,-32,-9,-10,-16) (0,-8,-26,-22,-29,-11,-21,-39)
24  7: (14,5,-14,-19,-19,-19,-17,-10) (0,-9,-23,-4,-23,-17,-11,-19)
24  8: (24,32,-49,-36,-49,-19,-2,-11) (0,-17,-11,-32,10,-12,-3,-48)
24  9: (-15,-25,-28,-13,-12,-2,-6,-16) (0,3,-10,1,-23,-9,0,-28)
24 10: (7,-9,-18,-19,5,6,3,-17) (0,-6,47,-7,3,1,-12,-52)
24 11: (-8,-17,-17,-1,-9,-6,-12,-10) (0,-7,-7,-4,1,-2,-5,-17)
24 12: (14,-2,-1,-4,-5,4,-7,-8) (0,6,4,0,0,-17,-5,-21)
24 13: (12,12,-6,-11,-14,-8,-6,-1) (0,0,0,0,-11,0,-9,-9)
24 14: (18,13,6,-4,-8,-5,-8,-7) (0,1,0,-3,-13,-13,-4,-6)
24 15: (1,15,-3,-8,-15,-6,2,0) (0,0,-4,-9,-13,-10,-4,-5)
24 16: (-3,-6,-16,1,-1,-5,0,0) (0,0,-4,0,-3,-13,0,0)
24 17: (-3,-3,-3,0,-18,0,0,0) (0,0,-2,-2,-7,0,0,0)
24 18: (0,-3,1,-2,0,0,0,0) (0,1,0,0,0,0,0,0)
24 19: (0,0,-4,0,0,0,0,0) (0,0,-4,0,0,0,0,0)
24 20: (0,0,0,0,0,0,0,0) (0,1,0,0,0,0,0,0)
24 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
24 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
24 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
25  0: (0,0,-5,-4,0,0,-4,-17) (0,0,-3,-10,-8,-1,16,22)
25  1: (0,-8,-4,0,-3,-3,-11,-8) (0,1,-2,0,-4,-14,-19,-49)
25  2: (0,-1,-2,0,-7,-11,-5,-9) (0,0,-2,-6,-12,-22,-36,-38)
25  3: (2,-2,-5,-8,-13,-6,-3,-2) (0,-3,-2,-7,-16,-24,-36,-28)
25  4: (0,0,-15,-20,-19,-3,-9,-11) (0,-3,-8,-8,-33,-14,-37,-38)
25  5: (-2,-1,-21,-15,-21,-4,-2,-6) (0,-3,-17,-15,-21,-14,-12,-31)
25  6: (0,-15,-15,-17,-12,-3,-1,-6) (0,-5,-14,-18,-20,-10,4,-12)
25  7: (12,-12,-6,-16,-5,-21,-5,-8) (0,-8,-22,-8,-13,-15,-15,-19)
25  8: (28,17,-17,-13,-25,-10,1,0) (0,-4,-6,-17,24,-11,-5,-33)
25  9: (0,-14,-20,-7,-8,-3,0,-3) (0,5,-14,-23,-10,-3,2,-18)
25 10: (-1,10,1,-8,-2,3,-4,-5) (0,-6,32,-11,-1,2,-19,-44)
25 11: (-11,-3,-6,-9,0,0,-2,0) (0,0,1,-1,0,0,-9,-16)
25 12: (27,1,1,-6,-21,-3,-6,-9) (0,-3,-5,0,0,-14,-9,-11)
25 13: (18,18,-5,0,1,-13,-2,-2) (0,0,0,-3,-4,-7,2,-7)
25 14: (1,5,0,1,-6,-1,-8,-1) (0,0,2,-2,0,-6,-8,-12)
25 15: (5,10,-5,0,-7,0,-10,0) (0,0,0,-6,-8,-2,-3,-3)
25 16: (0,2,-6,-3,0,0,0,0) (0,0,-15,1,-11,-5,0,0)
25 17: (0,-6,0,1,-9,0,0,0) (0,0,-6,-1,-3,0,0,0)
25 18: (1,0,-1,-6,0,0,0,0) (0,0,0,0,0,0,0,0)
25 19: (0,0,-3,0,0,0,0,0) (0,-6,0,0,0,0,0,0)
25 20: (0,0,0,0,0,0,0,0) (0,2,0,0,0,0,0,0)
25 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
25 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
25 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
26  0: (0,0,0,1,0,-3,0,-7) (0,0,-3,2,-3,-4,-9,20)
26  1: (-3,0,-2,0,-4,0,-3,-6) (0,-4,2,-4,-10,-9,-27,-70)
26  2: (0,1,0,0,-7,-10,-7,3) (0,0,0,-4,-25,-40,-32,-75)
26  3: (-3,2,-7,1,-15,-6,-4,-2) (0,0,1,-12,-22,-39,-20,-68)
26  4: (0,-4,-5,-5,-3,-8,-9,1) (0,0,0,-42,-16,-21,-25,-69)
26  5: (-4,-4,-12,-3,-10,0,-3,-7) (0,0,-23,-32,-39,-22,-14,-40)
26  6: (0,0,-10,-4,-15,-3,-4,-6) (0,-4,-19,-20,-23,-36,-5,-35)
26  7: (-1,12,-13,-19,-9,-12,-7,-3) (0,-7,-9,26,-29,-14,-10,-32)
26  8: (13,22,-15,-19,-30,-13,0,0) (0,-3,10,-23,49,-28,-6,-32)
26  9: (0,-2,-11,-8,-3,-3,0,0) (0,7,-11,4,-27,-23,-2,-57)
26 10: (19,-2,-3,12,0,-6,-3,-5) (0,-6,27,-1,-9,-11,-30,-67)
26 11: (-4,2,-17,0,1,-3,-3,2) (0,0,1,1,0,-3,-4,-33)
26 12: (32,3,-5,-2,-5,-3,1,-14) (0,1,1,0,0,-9,-13,-18)
26 13: (37,28,4,7,-6,-6,0,-6) (0,-4,0,-2,-9,-6,-10,-11)
26 14: (0,0,-3,-8,0,-4,0,-4) (0,-7,-3,-3,-9,2,4,1)
26 15: (7,13,0,-3,-14,0,1,0) (0,1,1,-10,2,-7,-5,0)
26 16: (0,-2,-2,-6,-6,-7,0,0) (0,0,-4,0,-3,-9,0,0)
26 17: (0,0,0,-4,1,0,0,0) (0,1,-4,-4,-2,0,0,0)
26 18: (0,0,0,0,0,0,0,0) (0,1,0,1,0,0,0,0)
26 19: (0,0,-4,0,0,0,0,0) (0,0,-4,0,0,0,0,0)
26 20: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
26 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
26 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
26 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
27  0: (0,0,-8,-7,0,-3,1,1) (0,0,-6,-13,-6,-7,-11,21)
27  1: (2,-8,-11,1,1,0,-4,0) (0,0,-7,-8,1,-20,-50,-82)
27  2: (-4,-3,-11,-4,-4,0,-7,1) (0,0,-4,-4,-15,-47,-19,-63)
27  3: (0,-6,0,-1,-8,-25,-8,-8) (0,0,-4,-31,-26,-47,-36,-73)
27  4: (0,0,-17,-13,-15,2,0,0) (0,-8,-7,-36,-32,-32,-15,-70)
27  5: (0,-11,-27,-15,-11,-7,0,0) (0,-7,-29,-34,-16,-34,-37,-60)
27  6: (-3,-26,-23,-23,-5,2,-4,-4) (0,-7,-19,-27,-37,-35,-19,-48)
27  7: (-10,-24,-22,-17,-7,0,-4,0) (0,-8,-20,-8,-34,-9,-24,-30)
27  8: (9,-11,-25,-18,-20,-7,1,1) (0,-15,-27,-48,12,-18,-4,-56)
27  9: (-17,-16,-30,-7,-16,0,0,1) (0,-3,-31,-27,-10,-3,0,-24)
27 10: (4,-6,-9,-14,-9,2,1,-5) (0,-27,22,-24,-26,-14,-7,-45)
27 11: (-12,-8,-16,0,1,0,0,-5) (0,-10,-24,-4,-4,1,-17,-24)
27 12: (49,5,1,4,-17,-5,2,-28) (0,-4,0,0,0,-17,-3,-17)
27 13: (32,15,-8,8,-17,1,0,0) (0,-4,0,-3,-11,-7,-5,-18)
27 14: (0,0,1,1,-5,0,1,-5) (0,-4,-3,2,-15,-4,-11,-7)
27 15: (0,3,-14,2,-9,1,-16,0) (0,-4,0,-9,-7,0,-9,0)
27 16: (-3,-2,-11,0,-4,-8,0,0) (0,0,-1,-4,2,-11,1,0)
27 17: (-4,-8,-4,0,-12,0,0,0) (0,1,-4,1,-10,0,0,0)
27 18: (-4,0,1,-11,0,0,0,0) (0,-4,-12,-15,0,0,0,0)
27 19: (0,0,1,0,0,0,0,0) (0,0,-4,0,0,0,0,0)
27 20: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
27 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
27 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
27 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
28  0: (0,0,0,0,0,0,0,0) (0,0,0,0,0,6,8,22)
28  1: (-5,0,0,0,0,0,0,0) (0,0,0,0,0,0,-3,-38)
28  2: (0,0,0,0,0,0,0,0) (0,0,0,0,0,-5,-8,-44)
28  3: (0,0,0,0,0,0,0,0) (0,0,0,0,-2,-10,-5,-23)
28  4: (0,0,0,0,0,0,0,0) (0,0,0,-5,-10,-10,-4,-22)
28  5: (0,0,0,1,0,0,0,0) (0,0,0,1,-10,-9,0,-17)
28  6: (0,0,0,0,0,0,0,1) (0,0,-4,0,-14,0,0,-16)
28  7: (0,0,0,0,0,0,0,0) (0,0,-4,49,-5,0,-10,-13)
28  8: (-13,0,-6,0,0,0,0,0) (0,-4,16,-5,-4,-5,0,-10)
28  9: (6,0,0,0,-5,0,0,0) (0,18,0,0,1,0,0,-33)
28 10: (18,1,-7,0,1,0,0,0) (0,0,89,11,7,7,-39,-27)
28 11: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,-8)
28 12: (58,10,3,-9,-26,0,0,-30) (0,0,0,0,0,0,0,-5)
28 13: (10,4,7,2,3,1,0,0) (0,0,0,0,-5,0,0,1)
28 14: (0,0,0,0,0,0,0,0) (0,0,0,-4,0,0,-5,-4)
28 15: (0,0,0,0,0,0,0,0) (0,0,0,-5,0,0,0,0)
28 16: (0,0,-4,0,0,0,0,0) (0,0,0,0,0,0,0,0)
28 17: (0,0,0,0,0,0,0,0) (0,0,0,-4,0,0,0,0)
28 18: (0,0,0,0,0,0,0,0) (0,0,0,-5,0,0,0,0)
28 19: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
28 20: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
28 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
28 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
28 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  0: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,22,18)
29  1: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  2: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  3: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  4: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  5: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  6: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  7: (0,0,0,0,0,0,0,0) (0,0,0,19,0,0,0,0)
29  8: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29  9: (2,0,0,0,-3,0,0,0) (0,27,0,0,0,0,0,0)
29 10: (20,0,1,2,0,0,0,0) (0,0,27,1,3,1,-11,-12)
29 11: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 12: (74,18,-11,-15,-63,1,0,1) (0,0,0,0,0,0,0,0)
29 13: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 14: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 15: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 16: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 17: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 18: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 19: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 20: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
29 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  0: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,5,4)
30  1: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  2: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  3: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  4: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  5: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  6: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  7: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  8: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30  9: (0,0,0,0,0,0,0,0) (0,44,0,0,0,0,0,0)
30 10: (38,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 11: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 12: (127,45,21,-31,-63,4,1,0) (0,0,0,0,0,0,0,0)
30 13: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 14: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 15: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 16: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 17: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 18: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 19: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 20: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
30 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  0: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  1: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  2: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  3: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  4: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  5: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  6: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  7: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  8: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31  9: (0,0,0,0,0,0,0,0) (0,87,0,0,0,0,0,0)
31 10: (127,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 11: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 12: (75,23,11,8,10,3,0,0) (0,0,0,0,0,0,0,0)
31 13: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 14: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 15: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 16: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 17: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 18: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 19: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 20: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 21: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 22: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
31 23: (0,0,0,0,0,0,0,0) (0,0,0,0,0,0,0,0)
```

## Appendix: cross local-max table (normative)

`CROSS_LOCALMAX[prob_bucket][plane_bucket][self_sig][lm]`, the
int8 logit delta (step 1/64) used by method 3 mode 2 instead of
`LOCALMAX`; `lm` is the local-max bucket 0..7. Each row is one
`prob_bucket` (0..31) listing, for `plane_bucket` 0..23 and
`self_sig` 0,1 in order, the 8 `lm` values. Format constant,
identical to `kCrossLocalMaxDeltaQ` in
`core/include/flitzsound/cross_localmax_table.hpp`.

```
 0: -45 -5 48 0 0 0 -2 -12 -127 -40 -32 0 0 0 0 9 -34 25 0 0 0 0 0 -12 -1 0 0 0 0 0 0 0 -24 47 0 0 25 0 0 -12 0 0 0 0 0 0 0 0 -24 8 -4 14 0 0 0 -12 0 0 0 0 0 0 0 0 -19 54 -52 0 0 0 0 -12 0 0 0 0 0 0 0 0 -21 43 11 0 24 -1 0 -12 -13 -2 0 0 0 0 0 0 -19 45 44 3 -32 -44 28 61 -1 0 0 0 0 0 0 0 -22 36 64 70 46 -22 -34 -40 -1 0 0 0 0 0 0 0 -20 75 115 123 67 27 -44 5 -1 -1 -33 0 0 22 0 0 -20 112 127 119 127 63 -13 -1 -1 -127 0 0 0 0 0 0 -23 115 90 105 23 40 28 83 -1 19 0 0 0 0 0 0 -20 54 76 127 61 29 -2 -1 -3 0 0 0 0 0 0 0 -15 55 127 38 47 76 32 -3 -45 -37 -1 0 0 0 0 0 13 127 122 100 127 12 -1 92 -27 26 -1 0 0 0 0 0 -15 127 124 91 48 28 52 0 18 19 -1 0 0 0 0 0 -10 127 127 122 60 86 -2 0 0 0 0 0 0 0 0 0 -14 127 82 48 104 127 127 0 -2 -10 -1 0 0 19 0 0 -60 40 43 10 76 -2 0 0 0 -4 0 -4 0 0 0 0 -53 -20 36 63 54 0 0 0 0 0 0 0 0 0 0 0 -40 -12 36 63 0 0 0 0 0 0 0 0 0 0 0 0 -22 -3 35 0 0 0 0 0 6 36 0 0 0 0 0 0 -18 -13 0 0 0 0 0 0 0 0 0 0 0 0 0 0 56 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 1: 5 6 7 -1 0 0 10 0 -51 18 23 0 0 0 -8 31 -2 -5 0 0 0 -4 0 0 -37 -26 0 0 0 0 0 0 3 34 0 -2 9 0 0 0 5 -16 0 0 0 0 0 0 3 52 17 45 0 0 0 0 -15 -1 0 0 0 0 0 0 3 64 8 0 0 0 0 0 6 12 0 0 0 0 0 0 -2 34 70 -1 13 17 0 -2 -8 -5 0 0 0 0 0 0 0 42 71 27 16 -3 -2 0 20 -3 29 0 0 0 0 0 -1 46 45 73 44 -2 -5 -5 -31 27 16 11 0 0 0 0 0 84 94 105 75 40 -10 -3 32 30 -4 13 -1 13 0 0 -3 92 110 68 60 -28 -1 2 -23 -18 33 14 0 0 0 0 -6 69 53 35 28 11 10 6 -5 80 35 11 0 0 0 0 -1 44 59 67 69 10 47 -2 -33 -13 -20 14 -4 -3 -1 44 5 50 117 25 13 42 48 15 -75 -4 35 10 0 0 0 0 -7 57 19 40 41 -9 8 -13 -74 -21 12 -1 0 0 0 0 5 103 118 36 61 11 104 15 -4 10 35 48 0 0 0 0 -7 87 50 58 61 83 14 0 -2 -3 -1 -1 0 0 0 0 -33 -21 11 41 71 93 -1 0 -15 -39 5 -8 -1 14 0 0 -15 17 55 62 91 0 0 0 -1 -2 0 -4 -1 0 0 0 -17 -9 41 83 58 0 0 0 -1 0 0 0 0 0 0 0 -14 15 46 70 0 0 0 0 14 0 10 0 0 0 0 0 24 24 43 0 0 0 0 0 34 39 28 0 0 0 0 0 27 34 0 0 0 0 0 0 -1 0 0 0 0 0 0 0 -99 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 2: 6 -6 4 7 0 0 12 0 -41 0 -10 -1 0 7 5 22 -7 2 0 0 0 -4 0 0 -89 -21 0 0 0 0 0 40 0 3 0 6 9 -1 0 0 4 -2 -1 11 -1 0 0 0 5 35 56 35 -7 0 0 -3 -22 34 14 15 0 0 0 0 -2 50 -9 -1 0 0 0 -3 -30 -8 -2 0 0 0 0 0 -2 40 62 17 0 -1 -1 -3 5 -11 37 13 -1 -1 0 12 -5 32 46 21 8 -4 11 -2 19 58 41 12 13 12 0 12 -3 37 47 75 52 58 6 -1 -45 21 35 37 8 17 0 15 -2 56 75 75 71 69 -2 -1 3 26 49 57 12 10 -1 -1 -5 63 80 41 53 21 10 -4 -43 24 79 44 13 7 0 0 -6 45 31 26 11 20 -1 20 -27 24 70 58 5 0 0 8 -5 37 50 73 7 34 21 -7 2 30 67 66 11 -10 -3 -3 9 36 78 17 3 26 -13 6 -66 0 13 7 0 0 0 5 -8 36 63 39 51 20 -2 21 -28 33 69 18 0 13 0 0 9 82 108 41 45 26 58 -8 -24 11 36 11 -1 0 0 0 -24 54 17 51 42 84 73 11 -13 1 10 0 7 0 -1 0 -16 -16 20 48 65 87 -1 0 1 -20 -3 4 7 21 0 0 -17 -8 36 51 69 -3 0 0 9 -15 4 37 4 -1 0 0 -16 -15 29 66 50 0 0 0 18 6 23 21 0 0 0 0 -15 12 34 50 0 0 0 0 4 14 20 0 0 0 0 0 13 27 32 0 0 0 0 0 -11 -4 10 0 0 0 0 0 31 57 0 0 0 0 0 0 -28 0 0 0 0 0 0 0 -111 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 3: 15 -5 -20 9 0 -1 9 0 10 -7 2 11 19 0 22 45 -13 27 1 0 0 -12 0 0 -76 -4 8 -1 0 10 36 57 -1 10 6 14 27 -7 0 0 -24 -18 23 19 -3 16 -2 72 -5 21 33 1 -4 0 0 0 -38 2 21 14 22 27 0 59 -1 40 11 18 -1 5 0 0 -42 13 21 12 -1 0 12 36 -4 20 37 37 -1 0 0 8 -25 3 34 24 16 10 10 26 -4 22 30 22 7 -28 -1 4 -40 13 72 40 27 36 -1 37 -2 33 55 70 52 34 9 -4 -35 18 70 37 47 -6 7 35 -2 43 67 74 49 52 9 -1 -29 36 80 71 67 12 9 26 -5 46 70 32 36 -3 8 0 -55 11 88 68 45 3 6 43 -2 36 35 29 21 -4 5 -1 -36 13 74 64 21 0 -1 30 -6 25 39 36 6 30 46 1 -30 44 71 50 5 7 8 48 8 27 65 37 26 8 4 -1 -43 -1 12 2 4 2 6 2 -7 30 56 29 5 30 5 14 -44 22 61 56 32 -1 5 17 -1 67 81 55 26 30 27 6 -27 -15 26 9 -1 3 5 8 -45 19 5 24 43 67 49 8 -5 -3 0 9 3 7 1 0 -24 2 7 30 57 56 0 0 -20 -3 6 17 29 19 0 0 -16 -7 32 52 64 24 0 0 15 23 17 37 26 10 0 0 -19 -5 23 53 36 0 0 0 -4 40 24 30 0 0 0 0 -16 15 26 41 0 0 0 0 27 31 24 -2 0 0 0 0 -4 23 36 0 0 0 0 0 -11 -1 21 0 0 0 0 0 8 42 0 0 0 0 0 0 -12 0 0 0 0 0 0 0 -95 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 4: 5 -27 -19 7 3 2 12 3 -4 -16 -3 26 -1 19 1 31 -22 14 2 0 6 -13 0 0 -44 -2 6 4 13 31 24 91 -17 21 -1 7 -3 0 0 6 -34 -10 16 6 29 15 37 89 -5 11 30 6 12 4 4 -1 -47 -28 42 27 39 23 23 71 -3 34 16 24 -2 4 0 -3 -43 0 39 36 20 20 22 65 -4 14 28 32 0 -2 -2 4 -44 -11 66 49 19 22 35 58 -7 12 31 29 6 -7 6 -6 -47 -9 61 66 34 37 38 30 -4 24 52 59 51 32 18 -9 -33 -3 60 38 53 41 17 59 -7 30 58 61 43 43 -2 -7 -69 0 73 70 59 44 22 56 -3 29 60 27 25 12 0 0 -59 1 70 40 48 12 -5 61 -5 23 34 25 32 3 0 -1 -39 -5 65 77 29 -1 11 28 -5 19 30 27 -14 5 33 29 -12 36 70 46 8 -2 22 77 4 27 57 43 3 6 19 17 -24 -6 19 20 -3 2 10 22 -6 31 51 36 20 23 14 14 -52 10 68 70 9 20 11 29 -2 62 57 43 37 35 11 11 -22 18 24 35 8 9 6 13 -27 2 22 33 40 45 36 0 -19 2 24 23 9 17 25 0 -21 6 8 25 55 53 -1 0 8 8 26 26 11 24 0 0 -18 -12 21 44 52 2 0 0 -11 23 25 23 14 2 0 0 -24 -8 21 41 22 0 0 0 -9 28 26 22 1 0 0 0 -8 11 38 32 0 0 0 0 9 28 17 4 0 0 0 0 7 3 11 0 0 0 0 0 2 7 10 0 0 0 0 0 -19 20 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 -30 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 5: 10 -15 -29 1 8 8 8 2 -9 -34 -10 5 -20 -6 -8 12 -18 -1 5 0 7 -13 0 0 -42 -15 0 -1 5 10 21 84 -21 6 6 -1 5 13 0 0 -37 -8 5 16 19 22 23 74 -3 21 26 -6 7 -2 0 -2 -48 -40 38 31 20 28 16 55 -2 23 33 6 9 0 -1 3 -49 -25 16 17 23 35 18 61 -7 5 24 24 11 0 -6 2 -53 -10 35 45 31 26 6 63 -7 10 30 32 11 14 -13 -1 -56 -19 43 46 38 32 37 55 -5 19 49 53 55 40 8 -10 -46 -9 49 41 37 31 23 44 -6 24 54 63 38 47 4 -1 -65 -24 54 64 74 22 11 38 -7 23 52 31 17 4 2 6 -58 -12 48 29 57 22 8 37 -6 19 30 25 24 5 4 3 -44 -6 57 70 42 4 3 45 -3 15 26 47 -1 7 33 6 -11 8 52 61 27 9 -1 70 -2 22 58 24 7 -5 15 2 -28 -10 28 20 8 -3 14 27 -2 29 57 39 18 9 9 13 -63 7 52 47 23 11 17 21 -9 38 53 29 32 18 12 7 -44 -7 31 22 8 21 13 11 -21 10 17 20 20 32 15 4 -21 -13 9 1 14 9 11 0 -25 -1 -5 15 34 41 -3 0 -6 17 16 20 48 26 4 0 -24 -9 11 35 47 -4 0 0 -11 1 8 11 16 2 0 0 -18 -5 18 35 29 0 0 0 -13 2 10 7 4 0 0 0 -12 -5 29 12 0 0 0 0 2 25 -13 5 0 0 0 0 1 -4 20 0 0 0 0 0 -19 -14 -1 0 0 0 0 0 17 10 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 6: -12 -22 -7 14 11 13 8 18 -16 -43 -18 -14 -21 -21 -21 -10 -6 -1 9 3 8 -11 2 2 -31 -27 18 9 7 21 16 41 -8 -4 2 0 2 -3 4 3 -47 -23 19 16 22 17 11 35 -3 8 33 -11 10 3 3 5 -46 -32 25 31 14 28 9 36 -7 9 12 29 7 10 2 13 -65 -22 31 48 32 21 7 31 -6 6 19 32 -2 1 22 0 -45 -26 29 51 27 15 -8 16 -8 6 20 23 11 12 4 -4 -48 -15 42 58 37 56 36 24 -5 14 47 45 52 31 17 -4 -43 -11 45 49 64 40 36 39 -8 17 45 56 43 36 -2 -2 -57 -21 35 70 57 45 12 31 -11 11 39 21 17 10 -3 -5 -58 -21 45 51 53 22 4 49 -7 15 28 27 27 8 -1 6 -48 -11 40 56 43 6 9 9 -4 12 24 35 4 14 17 10 -23 -4 34 54 9 12 10 59 -11 18 43 31 12 -4 5 12 -42 -18 19 31 13 2 1 19 -4 20 44 37 13 -1 13 1 -51 11 55 59 24 22 23 25 -9 49 52 13 31 19 14 12 -43 0 26 14 7 14 9 17 -32 -8 17 17 24 31 33 0 -17 -13 2 7 10 16 16 3 -16 5 -4 18 37 39 -1 0 -19 -5 2 10 29 27 2 0 -19 -13 10 33 48 6 0 0 -2 4 -2 16 19 4 0 0 -20 -4 16 32 23 0 0 0 4 9 8 5 1 0 0 0 -14 4 24 16 0 0 0 0 5 19 -13 -1 0 0 0 0 8 6 25 0 0 0 0 0 9 -9 9 0 0 0 0 0 25 15 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 7: 3 -3 -4 19 26 18 10 27 -2 -47 -29 -39 -36 -21 -20 -12 -3 -1 12 1 7 -3 14 23 -50 -42 8 1 6 8 2 32 -4 0 3 15 -1 5 10 15 -42 -22 14 21 20 23 38 55 -2 7 28 12 21 13 13 16 -48 -23 20 35 36 40 16 43 -8 5 15 34 26 8 9 20 -55 -27 25 53 31 26 29 29 -6 5 24 36 28 7 16 0 -45 -28 15 38 32 41 24 42 -8 4 21 27 25 19 10 -10 -44 -24 22 34 33 50 54 41 -9 9 43 53 36 35 26 -5 -64 -21 23 49 61 34 31 38 -9 12 43 47 39 24 11 0 -61 -25 28 51 42 45 26 37 -9 7 32 27 15 14 -3 -2 -54 -21 32 39 58 29 -2 49 -7 10 23 27 32 5 4 -6 -52 -15 32 55 57 21 5 40 -4 13 24 22 3 -1 3 11 -25 -18 26 46 35 20 16 49 -1 15 41 25 4 9 13 -2 -44 -18 20 46 15 7 13 14 -6 16 42 40 14 16 5 7 -60 -4 45 55 35 8 23 41 -11 37 38 14 17 20 7 27 -30 -14 26 25 6 0 2 20 -5 16 13 14 27 47 51 0 -33 -17 22 16 10 28 12 0 -17 3 -2 15 28 39 2 0 -26 -3 1 15 35 27 7 0 -19 -11 8 30 39 10 0 0 -7 -5 14 14 12 -2 0 0 -20 -13 8 27 32 0 0 0 -14 -1 -1 -4 1 0 0 0 -21 -6 15 25 0 0 0 0 19 20 11 -3 0 0 0 0 5 5 9 0 0 0 0 0 18 1 0 0 0 0 0 0 15 7 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 8: 0 -1 -2 8 23 11 0 36 5 -48 -30 -47 -38 -36 -29 -26 -2 0 10 1 20 -1 31 33 -40 -22 8 -9 13 10 27 49 -4 -3 10 13 -4 17 10 24 -40 -21 8 23 40 28 36 55 -4 4 32 11 25 26 24 15 -56 -29 11 38 37 28 35 47 -8 0 18 29 24 27 17 10 -49 -35 4 24 42 25 16 30 -7 3 20 22 20 27 13 15 -52 -30 10 35 35 30 32 37 -8 3 19 27 40 20 26 12 -33 -23 16 42 30 58 40 42 -9 7 34 48 37 32 23 3 -62 -26 17 45 43 36 44 46 -11 7 34 37 28 20 10 9 -62 -28 18 46 32 43 19 31 -10 4 23 18 6 18 -8 15 -56 -25 16 36 39 46 10 62 -8 7 20 19 37 -2 6 16 -45 -14 27 46 45 10 5 38 -4 12 24 40 12 5 9 13 -19 -24 19 33 28 24 13 46 0 11 28 25 14 7 10 9 -48 -17 17 34 37 32 20 50 -6 14 43 38 13 25 7 24 -51 -1 40 52 42 20 18 31 -15 29 28 6 11 20 20 22 -43 -22 20 -5 20 15 19 30 -24 0 -7 3 25 32 42 2 -32 -25 1 3 19 19 27 6 -16 3 -3 14 35 34 6 0 -11 -14 0 8 18 38 4 0 -26 -14 0 21 33 5 0 0 -10 -8 7 6 9 16 0 0 -21 -10 6 25 29 0 0 0 -10 4 1 -3 2 0 0 0 -18 9 17 7 0 0 0 0 5 10 0 4 0 0 0 0 8 10 13 0 0 0 0 0 31 22 1 0 0 0 0 0 -15 3 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
 9: -1 -1 -2 28 27 21 24 30 5 -11 -16 -21 -42 -31 -47 -30 -8 1 27 0 5 11 18 28 -20 -11 -3 5 0 -1 22 43 -3 3 21 19 23 12 25 33 -30 -25 -6 24 13 25 34 49 -4 4 33 25 18 22 14 27 -49 -33 -6 19 12 19 18 34 -8 2 19 17 17 19 14 14 -49 -31 -1 26 25 37 35 33 -12 -1 13 17 27 3 8 10 -49 -25 -1 23 32 42 26 43 -9 2 18 27 31 26 16 14 -49 -28 4 29 32 38 46 24 -8 4 25 36 35 36 21 17 -60 -31 7 35 37 35 38 43 -11 4 28 36 24 20 14 4 -61 -29 6 34 33 39 25 37 -11 3 20 22 12 16 -1 9 -52 -22 9 32 37 37 -3 46 -8 5 18 17 31 0 5 15 -38 -19 12 36 29 13 9 39 0 13 23 38 16 3 9 15 -15 -23 6 26 18 10 8 25 -6 2 20 18 16 9 11 4 -44 -15 15 34 50 38 32 29 -8 15 38 43 23 26 14 9 -38 -18 21 30 20 13 21 24 -14 27 28 7 15 22 24 7 -21 -32 -9 -6 8 10 8 29 -30 -3 -3 1 1 17 21 -1 -13 -21 -10 10 18 16 26 -4 -16 4 -1 15 37 38 1 0 -16 -25 -4 6 17 19 2 0 -21 -13 -2 14 28 12 0 0 -21 -6 0 -3 5 0 0 0 -28 -15 7 20 11 0 0 0 -8 13 10 1 1 0 0 0 -18 2 13 11 0 0 0 0 2 12 2 -6 0 0 0 0 23 16 13 0 0 0 0 0 49 29 -2 0 0 0 0 0 6 10 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
10: 1 -7 0 29 34 17 13 33 8 15 -10 -7 -25 -32 -43 -24 -6 -1 18 4 12 1 23 15 -27 -13 -11 11 23 35 20 27 -2 5 21 11 19 28 21 31 -16 -28 -13 18 4 18 23 34 -7 1 20 16 30 25 8 14 -43 -39 -17 17 20 17 20 25 -13 0 15 19 18 9 11 19 -42 -40 -13 5 23 25 15 28 -14 -2 7 23 14 15 9 1 -46 -25 -7 17 20 23 26 24 -12 1 13 23 26 31 14 16 -48 -29 -3 19 30 31 31 15 -10 1 20 31 28 29 26 -6 -58 -30 -4 25 32 27 36 10 -16 -1 16 25 22 12 0 -1 -53 -28 -2 24 27 27 29 25 -12 1 16 18 11 28 0 4 -48 -24 3 23 29 31 22 37 -10 2 14 19 24 -1 3 10 -41 -18 7 23 33 20 9 27 -4 6 16 26 12 7 4 5 -9 -19 -2 16 18 6 19 30 -12 -3 12 19 4 4 15 4 -37 -13 12 35 41 30 12 38 -4 15 40 47 6 17 15 18 -33 -28 11 18 -3 20 14 32 -13 20 23 1 22 12 0 20 -7 -30 -5 -1 18 25 14 23 -32 -3 -3 -9 15 22 20 2 -22 -25 -7 15 14 24 31 3 -25 -4 -7 15 22 31 -2 0 -10 -23 -11 3 8 14 13 0 -20 -10 -4 17 23 3 0 0 -16 -12 0 6 1 1 0 0 -20 -12 8 21 21 0 0 0 -10 8 2 -4 3 0 0 0 -4 0 8 12 0 0 0 0 3 6 -8 0 0 0 0 0 1 8 15 0 0 0 0 0 15 14 4 0 0 0 0 0 9 3 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
11: 29 -15 3 17 22 15 16 16 -2 9 -12 -9 -21 -27 -34 -20 -5 1 11 7 12 9 17 21 -16 -25 -18 7 20 16 15 22 -7 0 15 18 13 31 26 26 -16 -28 -23 2 8 24 16 14 -9 -2 11 18 20 19 17 29 -25 -41 -22 1 9 15 10 22 -12 -6 4 12 11 14 5 10 -36 -37 -18 -1 6 6 21 27 -15 -6 5 9 16 14 11 -3 -30 -27 -11 9 18 15 26 12 -12 -3 11 25 26 22 28 8 -41 -30 -10 10 17 25 25 11 -14 -2 13 24 22 24 15 8 -59 -34 -10 12 18 18 20 8 -15 -2 13 22 15 13 4 10 -60 -28 -7 13 17 26 27 15 -11 -1 12 14 12 8 -7 6 -57 -25 -3 12 20 34 11 31 -12 1 13 14 12 -3 6 14 -50 -20 0 13 25 25 1 24 -7 0 14 25 12 15 5 15 9 -16 -6 10 22 13 16 35 -12 -2 11 21 16 6 0 2 -37 -23 2 28 31 18 27 36 -8 17 39 42 18 22 15 12 -13 -44 -7 11 -9 14 4 16 -36 8 9 1 17 7 14 27 -12 -32 -10 -6 -4 4 8 9 -34 -9 -4 -2 10 13 14 4 -17 -25 -9 1 10 11 17 14 -26 -6 -6 8 16 24 7 0 -9 -24 -8 3 6 13 10 0 -20 -10 -1 8 21 6 0 0 -10 -15 -5 0 4 6 0 0 -20 -14 3 17 8 0 0 0 -3 6 2 -11 9 0 0 0 -14 -4 2 6 0 0 0 0 16 6 -14 -12 0 0 0 0 0 13 8 0 0 0 0 0 8 -14 0 0 0 0 0 0 9 15 0 0 0 0 0 0 -14 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
12: 2 -18 1 6 11 8 8 9 4 -21 -19 -16 -14 -19 -22 -17 5 -1 2 12 17 16 0 21 -20 -36 -28 -10 1 5 5 14 -11 -3 9 16 16 20 6 18 -20 -35 -27 -9 0 2 8 6 -19 -4 4 13 12 19 11 4 -23 -43 -25 -7 1 3 2 9 -20 -8 1 8 12 16 11 4 -33 -34 -18 -5 2 8 10 9 -17 -6 3 8 11 11 13 12 -27 -29 -17 0 9 14 18 12 -13 -3 7 17 17 15 19 9 -44 -31 -14 2 9 14 17 20 -15 -3 8 17 22 14 10 6 -50 -34 -14 2 12 13 15 11 -19 -4 7 13 12 7 1 13 -51 -27 -10 6 13 16 19 19 -13 -2 8 12 10 16 4 -3 -53 -27 -7 7 14 20 17 19 -12 1 11 14 25 9 2 7 -51 -23 -10 1 17 4 15 19 -18 -7 7 14 12 9 -5 -3 -5 -17 -8 5 17 12 17 24 -9 1 11 18 10 8 9 13 -42 -34 -11 10 16 8 16 17 -22 5 24 26 12 32 7 30 -40 -46 -15 -10 2 7 8 10 -48 -4 4 7 9 2 10 10 -17 -24 -15 -6 -1 8 3 9 -25 -7 0 2 11 14 19 1 -19 -25 -11 -4 4 10 15 0 -21 -4 -2 2 14 16 3 0 -7 -26 -13 -1 7 9 12 0 -19 -9 -1 13 19 7 0 0 -6 -22 -5 -1 2 8 0 0 -26 -10 6 14 9 0 0 0 -7 9 4 1 17 0 0 0 -19 1 15 9 0 0 0 0 23 13 -17 0 0 0 0 0 2 13 28 0 0 0 0 0 2 -11 -7 0 0 0 0 0 -14 4 0 0 0 0 0 0 -16 0 0 0 0 0 0 0 -21 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
13: 1 -7 0 3 5 5 1 10 1 -17 -23 -18 -13 -14 -15 -14 14 -2 1 6 7 11 14 14 -12 -34 -25 -11 -4 6 2 7 -16 -5 4 9 13 10 11 17 -14 -35 -23 -12 -4 1 1 2 -12 -7 -1 6 8 10 3 13 -11 -32 -20 -9 -2 1 2 3 -19 -9 1 5 8 9 5 3 -3 -31 -17 -7 0 4 9 7 -16 -6 2 8 7 12 4 8 -22 -31 -16 -5 2 6 11 9 -16 -5 4 11 14 13 21 12 -36 -32 -17 -4 3 8 8 11 -21 -7 3 10 12 13 13 15 -39 -34 -15 -3 5 7 8 15 -18 -5 3 9 10 11 9 8 -54 -29 -12 1 6 11 13 15 -14 -3 6 11 8 18 8 13 -57 -30 -11 1 6 12 8 18 -7 0 10 14 18 19 9 16 -39 -29 -14 -2 3 9 10 17 -11 0 7 11 9 11 -3 7 2 -22 -12 0 9 17 18 15 -8 2 10 17 20 12 13 14 -23 -41 -23 -2 1 2 6 4 -41 -6 3 2 11 8 11 12 -20 -40 -16 -8 -5 1 1 3 -42 -6 2 6 2 7 6 13 -8 -26 -17 -7 -2 -1 1 6 -37 -4 1 3 9 13 20 -2 -2 -26 -16 -5 0 5 6 3 -1 0 1 4 11 13 17 0 -16 -22 -12 -6 2 4 8 0 -17 -11 -2 7 13 17 0 0 -14 -9 1 9 4 10 0 0 -26 -9 2 17 2 0 0 0 -4 11 2 -1 0 0 0 0 -3 11 16 3 0 0 0 0 26 13 -12 -1 0 0 0 0 0 36 -6 0 0 0 0 0 -2 -5 0 0 0 0 0 0 0 6 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
14: 2 7 1 3 4 8 7 8 0 -1 -25 -13 -8 -7 -7 -8 29 -5 1 6 7 9 7 7 -6 -36 -18 -10 -4 -1 0 1 -20 -5 1 5 5 6 1 5 -6 -29 -18 -10 -4 -1 0 1 -10 -9 -1 2 4 6 7 3 -2 -19 -17 -8 -3 0 1 2 -15 -8 0 3 4 4 2 6 -3 -26 -16 -7 -2 0 2 2 -7 -6 1 5 6 5 10 4 -1 -29 -15 -6 -1 2 3 4 -15 -6 2 6 8 10 5 12 -18 -31 -15 -5 1 3 4 6 -18 -7 2 7 8 10 8 7 -24 -31 -12 -3 2 6 6 8 -21 -4 3 8 9 7 2 8 -37 -29 -13 -2 3 5 8 10 2 -2 5 10 10 12 14 7 -35 -34 -12 -4 2 4 2 9 9 -1 7 11 11 12 -2 10 -30 -28 -10 -4 1 6 7 8 -11 -2 3 7 8 6 2 15 -3 -27 -15 -6 4 5 8 10 -17 0 8 14 18 18 16 18 -10 -44 -27 -5 -3 -1 3 3 -48 -9 2 6 10 11 7 4 -5 -34 -16 -6 -4 -2 1 1 -29 -6 -2 2 4 2 6 8 -1 -26 -15 -4 0 4 5 6 -42 -2 1 0 5 6 1 4 6 -21 -11 -7 -2 2 3 17 5 6 -3 1 4 7 0 0 10 -18 -10 -1 5 6 7 0 -2 -6 -2 5 14 14 0 0 -3 -15 -4 3 3 12 0 0 -12 -13 2 19 17 0 0 0 9 5 3 -2 -1 0 0 0 -3 7 22 7 0 0 0 0 23 14 -8 -4 0 0 0 0 -7 27 0 0 0 0 0 0 6 1 0 0 0 0 0 0 -5 -5 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
15: -1 25 0 2 3 4 8 5 3 -7 -18 -5 -2 -1 -1 -1 20 -6 -1 5 6 6 5 4 -1 -32 -16 -8 -4 -2 -1 -1 -11 -7 -1 3 4 4 4 4 -4 -9 -16 -7 -3 -1 0 1 -14 -8 1 3 3 4 2 4 -2 -21 -14 -6 -2 0 1 1 -8 -5 -1 2 2 3 4 3 -2 -30 -14 -5 -1 1 2 2 -8 -4 -1 3 5 5 5 3 -2 -26 -13 -5 0 2 3 3 -20 -3 1 5 7 7 7 5 -11 -33 -13 -4 1 3 4 4 -13 -5 2 5 6 5 7 4 -13 -34 -11 -3 2 4 5 6 -17 -1 2 6 7 8 7 8 -14 -32 -12 -3 2 4 4 6 33 2 4 7 9 6 12 10 -18 -40 -10 -2 2 3 5 6 26 0 2 7 8 8 6 4 -15 -37 -9 -4 1 4 5 5 1 -1 3 7 9 13 3 10 17 -35 -19 -9 -2 1 3 3 11 -6 5 16 14 15 13 14 -2 -49 -21 -7 -1 0 1 1 -2 13 4 6 8 6 6 7 0 -44 -18 -6 -2 -1 0 1 4 11 6 5 3 4 4 3 0 -32 -14 -2 -2 1 3 3 -29 21 9 4 3 9 5 10 -4 -17 -6 -4 1 4 5 10 26 13 -4 0 5 6 4 0 1 -16 -14 -5 2 3 3 0 -2 -7 -4 3 8 14 0 0 0 -28 -3 5 0 4 0 0 -11 -20 -1 11 -5 0 0 0 2 5 -8 -3 -8 0 0 0 -1 10 23 7 0 0 0 0 22 0 -9 1 0 0 0 0 -4 12 0 0 0 0 0 0 -1 -8 -3 0 0 0 0 0 0 4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
16: 14 35 0 3 0 4 4 3 1 -6 17 11 7 4 6 6 19 -3 -1 4 3 5 5 4 -2 -19 -7 -7 -1 1 1 2 -18 -3 -3 4 7 5 4 5 -1 -12 -13 -5 -1 0 1 2 -31 -12 2 1 3 3 3 3 -2 -11 -15 -5 -1 1 3 3 -18 -10 -3 2 2 2 4 1 -2 -4 -11 -5 0 3 3 4 -12 -1 -1 4 4 5 6 5 0 -28 -13 -6 0 2 3 4 -7 1 -1 6 8 7 8 7 -11 -34 -11 -3 1 3 4 5 -9 10 3 3 6 6 7 7 -6 -30 -9 -5 1 3 5 5 3 20 1 5 6 8 9 5 -7 -25 -11 -5 2 4 5 6 40 28 4 5 8 7 7 8 -8 -25 -13 -2 0 3 3 5 19 17 2 4 4 11 1 3 -9 -27 -10 -5 -1 1 5 5 -45 1 -2 6 8 6 9 5 26 -34 -15 -2 3 2 2 3 -10 14 11 15 10 9 10 11 -4 -10 -9 -6 -1 1 1 2 -3 37 17 6 7 10 8 7 0 -30 -17 -2 0 2 2 3 -30 15 5 -2 2 3 6 1 0 -17 -12 0 -1 -1 1 2 -33 33 9 -2 0 4 2 3 -2 -9 -10 -5 2 4 2 1 -5 13 -1 1 5 0 -6 0 -2 -8 -13 -5 5 4 -8 0 -24 -14 -2 6 8 3 0 0 3 -12 -5 5 -1 -8 0 0 -31 -17 2 7 7 0 0 0 -2 -6 -6 -10 0 0 0 0 -36 5 28 5 0 0 0 0 7 -3 -15 -2 0 0 0 0 -37 -11 1 0 0 0 0 0 -2 -1 -1 0 0 0 0 0 -42 2 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -26 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
17: 22 59 1 4 0 4 -1 2 0 -6 15 24 17 15 13 14 3 -8 -7 0 -5 3 4 3 0 -7 -21 -1 -3 -1 1 3 -4 -5 1 5 1 1 0 1 0 -5 1 -7 -1 -1 2 3 -1 6 4 2 6 2 5 4 0 -3 -5 -4 -2 0 2 3 -2 6 -5 -2 3 -1 -2 -3 -1 -10 -16 -8 -2 0 3 4 20 3 -3 2 3 5 4 0 0 -18 -18 -8 -1 2 2 4 18 4 0 3 4 8 2 0 -1 -16 -12 -10 1 -1 2 2 15 22 1 2 0 0 -4 5 -2 -2 -4 -6 -3 3 1 5 42 44 2 5 3 5 0 6 0 -25 -8 -5 0 1 2 5 82 49 10 3 6 -5 8 0 -6 -18 -18 -9 -5 4 -5 2 56 31 7 0 1 3 -10 3 -5 -8 -3 -5 6 9 2 4 21 2 -1 -6 2 8 6 6 20 -16 -2 12 3 4 4 4 52 6 8 3 5 11 9 -7 0 -2 3 10 4 3 4 1 27 3 -1 -1 0 4 2 -3 -1 -10 8 -2 -6 -3 -1 -1 15 15 8 10 3 3 9 8 0 -2 6 2 -5 0 1 1 -2 18 16 2 -4 -2 -4 3 0 5 7 -11 -8 5 -2 -3 17 8 0 -8 5 -9 4 0 -1 -16 -8 -1 -3 -10 3 0 2 -7 0 2 12 7 0 0 4 3 -9 5 -3 2 0 0 -1 -12 -1 4 10 0 0 0 -2 -5 -3 6 -6 0 0 0 -2 -2 3 -2 0 0 0 0 -1 -3 -5 -7 0 0 0 0 0 -8 -1 0 0 0 0 0 0 -3 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
18: 33 57 4 4 1 7 5 2 0 -5 3 37 26 26 25 22 0 -13 0 -5 -2 7 0 -5 0 -2 -21 -13 0 0 1 -1 -1 -5 -2 -2 -3 4 1 -5 0 -5 -9 -5 -3 -6 6 1 -6 -3 -7 6 -5 -8 -9 -4 0 -1 -6 2 -2 2 1 2 1 11 2 -1 5 4 3 1 1 -11 -16 -14 -3 6 -3 3 7 16 3 4 5 -5 -4 9 -1 -11 -13 -15 -1 6 -2 0 8 23 7 0 -7 1 1 1 -3 1 -2 -6 -3 3 5 3 9 38 4 -7 -2 -1 5 -9 -2 2 2 -11 1 6 4 3 46 55 -7 1 -1 3 4 -1 -2 -13 -11 -4 -2 3 11 3 80 45 6 1 1 7 -1 2 -3 -16 -16 -7 -3 3 -3 -2 30 26 8 3 18 2 0 1 -5 1 -11 6 9 5 5 2 -4 14 -3 -2 11 -7 -4 -4 13 -13 -2 12 7 1 -2 -2 6 -11 -12 12 -3 6 -3 -9 0 -3 22 11 11 -1 12 -1 -7 -2 6 -7 19 -3 -9 7 0 2 21 10 -2 2 -1 4 18 21 14 6 -4 -9 0 -15 0 -3 3 -2 6 5 12 10 -6 29 28 -10 -1 -4 3 2 0 3 -10 -6 9 -6 6 2 11 -1 3 -13 -1 6 1 0 0 5 -3 -11 8 -7 -6 0 -4 -8 -6 -15 -1 -3 0 0 -3 -8 -17 -19 -4 1 0 0 -3 -8 -9 -1 3 0 0 0 0 -3 -2 0 2 0 0 0 -2 4 -14 0 0 0 0 0 1 -11 -18 -11 0 0 0 0 0 2 1 0 0 0 0 0 3 -3 -2 0 0 0 0 0 0 -1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
19: 25 50 4 -1 1 -14 -9 0 0 -4 2 44 35 40 36 29 -1 -3 -6 1 -7 -1 -7 16 0 -1 -11 1 -11 -2 -4 3 -2 -4 -2 -7 -7 0 -11 -4 0 -4 -6 -3 -9 0 -6 -1 -1 0 2 -3 6 13 -7 -1 0 -1 -2 -10 -17 2 3 -4 4 26 -2 0 2 3 9 -13 0 -5 -8 -10 -6 3 4 2 14 19 -1 4 2 -3 8 3 0 -5 -22 -13 -2 15 5 3 12 22 2 0 0 3 -6 1 -1 -19 12 -3 1 -5 1 3 27 49 6 -14 -4 -4 1 -2 -2 17 2 -10 -1 -1 -2 11 50 48 2 4 -5 -15 11 6 -4 -6 -11 -5 -1 -5 13 3 59 41 5 9 -5 -5 1 1 -4 -7 -3 3 -9 -7 9 2 10 7 7 -5 9 20 0 6 -4 -3 2 -6 8 -3 -2 -2 16 8 -1 1 1 -8 1 6 -1 -14 1 15 -3 -1 2 2 -6 -15 -12 -9 -12 -12 -6 -3 -1 2 19 14 20 7 4 -1 -3 -2 7 -4 0 -8 -8 -4 0 2 13 20 -9 -12 -4 11 9 14 4 5 2 -2 -3 1 -3 -1 16 -15 -11 -3 8 -3 -2 43 24 20 3 2 -11 1 3 0 -2 -6 -17 -4 -4 2 4 -8 -12 -16 -3 -9 0 0 1 0 -5 -2 6 -8 1 0 -5 -10 -11 -5 -12 -1 0 0 1 -7 -5 -9 -35 -2 0 0 -7 -10 -10 -16 2 0 0 0 0 1 -14 -12 -2 0 0 0 0 -1 -17 -2 0 0 0 0 -5 -22 -13 0 0 0 0 0 -3 -17 -2 0 0 0 0 0 -7 -9 -2 0 0 0 0 0 -9 -6 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
20: 11 31 -6 -8 -10 -8 -10 -15 0 0 -1 46 45 36 47 32 -1 3 -2 -5 14 6 4 0 0 -5 -12 1 -5 1 16 -7 -1 -7 2 -5 -12 -2 7 2 0 1 0 -4 -10 2 -1 4 -4 5 -3 -13 -4 -2 6 0 0 0 1 -9 -9 2 4 -4 0 37 2 -14 1 6 -6 11 0 -6 -11 -3 -2 -6 -3 6 0 12 -2 -4 -8 -1 -4 0 0 -5 -5 -8 -4 14 -3 18 11 22 -6 -14 -2 -3 -14 -4 1 -7 13 2 2 -4 2 15 33 40 -12 -18 -12 -20 -2 -7 -1 14 10 -10 -12 -4 2 19 48 42 -9 -21 -23 -14 -6 -10 -5 -21 -14 -10 -3 -1 12 17 39 15 -6 -5 -19 -8 -3 -13 -3 7 -9 -13 -11 -12 0 -8 -16 0 -5 -21 -6 12 -8 -12 0 -7 12 -8 3 1 1 -20 10 -8 -11 -6 -2 -2 -9 -6 -2 -14 3 0 -7 3 -7 -2 -12 -21 -8 -5 -2 -16 -25 1 -3 -12 35 23 7 8 -7 -5 -2 -9 -10 0 -4 -10 -6 -10 -1 -1 4 24 -1 -11 -6 -4 8 19 -8 17 -8 -13 -16 -10 0 -1 15 2 -18 -15 -11 -11 -3 19 10 -18 -25 -7 -6 1 1 -3 -11 -2 0 -10 -13 0 -2 -2 -11 -5 -6 2 -2 0 0 2 -3 -6 13 -17 1 0 -2 -6 -7 -1 -10 1 0 0 -3 -6 -12 -4 -16 1 0 0 0 -3 -4 5 1 0 0 0 -6 -2 -4 -15 -1 0 0 0 -3 -12 -11 0 0 0 0 0 -2 -13 -10 -1 0 0 0 0 -5 5 0 0 0 0 0 0 -2 -2 0 0 0 0 0 0 -3 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
21: 2 13 -4 -13 -24 -17 -15 -31 0 0 -2 44 48 37 42 31 0 4 -9 -4 -14 -3 -4 -6 0 0 -2 4 -2 6 8 1 0 -4 -8 -9 -8 -12 -9 -16 0 -3 -5 0 9 5 1 2 -1 -6 1 3 2 -9 9 -10 0 0 -3 -1 -9 -9 -1 -6 -1 10 -10 -10 -24 -8 -11 -4 0 3 -5 -7 -1 3 3 -3 -2 -7 10 -2 -15 -2 -10 -12 0 -5 -10 -17 -2 -8 -3 13 10 17 -22 -4 -3 -4 3 -6 -1 -3 -3 -9 3 -1 4 35 19 9 -9 -29 -10 -26 -20 -7 -4 11 -13 16 1 -12 4 33 44 39 -22 -15 -30 -35 -2 -6 -1 -8 -4 -19 3 2 1 4 -6 -6 -20 -16 -11 -1 -3 -6 -2 2 -15 -5 -12 -5 -3 -13 6 -10 -20 -24 3 -3 -3 -17 1 -13 35 7 0 2 -7 -16 -4 -12 -6 5 -2 0 -5 -13 0 -9 17 4 3 1 -3 -15 -3 -8 -11 -3 -6 -11 -11 -17 -2 -6 23 15 10 -21 -17 -21 10 6 0 4 -6 -15 -1 -5 0 -2 9 9 -8 -3 -9 -12 15 4 13 -5 -16 -15 -18 -15 0 6 22 -3 -8 3 -13 -4 -1 18 18 -15 -7 -12 -10 0 1 -1 -9 -14 -12 -6 -13 1 5 0 -5 -6 -2 -11 0 0 0 -3 -16 -8 5 -14 1 0 -1 -12 -6 -10 -9 0 0 0 0 -2 -3 4 -11 -2 0 0 -5 -4 -5 -5 2 0 0 0 -3 -8 -4 -16 0 0 0 0 0 -1 -4 -2 0 0 0 0 -1 0 -1 -2 0 0 0 0 0 -4 -2 0 0 0 0 0 -2 -2 0 0 0 0 0 0 -2 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
22: 4 8 -11 -15 -33 -12 -17 -38 0 0 -2 31 46 39 50 32 -1 -11 -6 1 -1 -4 -3 -31 0 -3 -3 2 3 12 -4 -7 1 1 -4 -5 -21 -20 -23 -24 0 0 5 -5 -9 -5 -8 2 0 2 -9 -6 -23 -14 -21 -36 0 -1 1 -6 2 -3 -4 4 0 -5 -10 -24 -13 -29 -18 -16 0 -3 -8 4 -10 -6 -12 -5 1 -8 -29 -18 -21 -15 -3 -21 0 -6 -9 -16 5 2 1 -4 8 -11 -21 -17 -28 -26 -9 -22 0 -11 -11 -10 -9 3 -6 7 19 18 -6 -26 -15 -24 -18 -10 0 -8 -20 36 -9 -9 -10 0 58 41 -29 -31 -41 -26 -7 -16 0 -19 -21 -11 -4 -18 -9 -27 -4 -26 -26 -20 -15 -1 -3 -14 0 -7 -19 -19 -2 -4 1 -21 17 -14 -13 -16 -7 -2 -1 -6 -3 -11 43 10 -5 -6 -14 -20 -3 -12 -7 -11 5 -3 -11 -14 -2 -11 35 15 10 -7 -12 -20 3 -4 -10 -2 -11 -4 -17 -22 0 5 7 2 8 -10 -11 -26 16 20 1 -6 -14 -26 -16 -12 0 -6 -4 8 -1 -17 -2 -18 15 27 3 -4 -9 -7 -8 0 0 2 13 -4 -9 -10 -3 -17 -5 12 6 -8 -6 -17 -18 0 0 0 3 -5 -6 -7 -5 2 0 -7 -10 -9 -8 -9 0 0 0 -2 2 -1 -11 -10 2 0 -2 -7 -9 -13 -8 1 0 0 -2 -5 -4 -2 -9 -2 0 0 -2 -4 -1 -10 0 0 0 0 0 -4 -4 -5 -2 0 0 0 -2 -1 -9 -1 0 0 0 0 0 2 0 0 0 0 0 0 0 -2 -2 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
23: -1 1 -9 -25 -43 -14 -16 -38 0 0 -5 14 38 13 36 26 -1 -4 -7 -3 -8 -12 -29 -35 0 -3 -1 -3 -5 0 -20 -19 -10 2 -3 -3 -15 -18 -15 -26 0 -2 3 -6 -10 -24 -14 -24 -4 -7 -7 -16 -36 -22 -24 -17 0 -2 -7 -14 -30 -9 -21 -26 0 -1 -12 -33 -11 -33 -24 -10 0 -2 -8 -19 -15 -10 -11 -13 -5 -14 -28 -15 -32 -26 0 -24 0 -9 -16 -25 -21 -18 -24 -34 -4 -14 -31 -25 -43 -21 -20 -6 0 -9 -12 -24 -23 -29 -3 -22 1 5 -31 -40 -36 -35 -18 -15 0 -17 -11 -3 -27 -16 -12 -23 33 33 -30 -34 -40 -25 -8 -12 0 -1 -33 -42 8 -22 -10 -43 -20 -25 -30 -20 -9 -4 0 -10 0 3 -28 -7 -18 -8 -3 -28 5 -21 -15 -29 -9 -1 -4 -13 0 -15 39 -16 -2 -11 -28 -36 -6 -6 -20 -3 -3 5 -4 -8 0 -2 -9 -6 -3 -3 -8 -36 9 -20 -11 -4 -1 -10 -6 -11 0 16 10 4 -1 -3 -18 -26 15 7 -9 -14 -23 -8 -13 -9 0 1 -1 9 -5 -22 -6 -36 32 32 7 -14 -16 -12 -12 -3 0 0 -2 -5 -24 -25 -6 -8 -1 10 -7 -19 -27 -10 -9 0 0 -7 -5 -6 -9 -15 -20 -5 1 -4 -3 -8 -2 -12 0 0 0 -2 -9 -14 -14 -24 -2 0 0 -2 -4 -1 -9 -2 0 0 -2 -2 -3 -16 -13 -2 0 0 -2 -2 -11 -7 1 0 0 0 0 -1 -8 -7 0 0 0 0 -2 -2 -4 2 0 0 0 0 0 1 -12 -2 0 0 0 0 -2 -5 0 0 0 0 0 0 0 -5 0 0 0 0 0 0 -2 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
24: 0 0 -2 -9 -11 -5 -9 -33 0 0 -2 -8 21 28 18 26 -2 3 -10 1 -4 -12 -9 -13 0 -3 -10 -2 -6 -18 -6 -38 -2 -4 -2 2 -6 -13 -6 -8 0 0 0 -2 0 -24 -19 -49 1 -3 -1 -13 -4 -12 -4 -18 0 -2 0 -9 -16 -17 -8 -33 0 -3 -11 -25 -21 -6 -11 -16 0 0 -5 -19 -16 -15 -10 -32 0 -9 -13 -10 -15 -21 -10 2 0 -4 -6 -25 -19 -16 -21 -24 -7 -7 -12 -7 -26 -2 -7 -16 0 -3 -11 -10 -18 -17 -16 -28 20 8 -8 -12 -11 -12 -14 -8 0 -5 -8 11 -18 -7 -14 -19 19 21 -37 -17 -37 -14 -3 -8 0 -5 -4 -20 15 -10 -3 -48 -3 -15 -23 -7 -14 -2 -6 -16 0 8 -8 4 -18 -8 -2 -27 9 -1 -8 -8 7 4 3 -17 0 -5 54 -5 -1 1 -13 -53 -10 -8 -19 -1 -9 -3 -12 -10 0 -5 -5 -4 1 -2 -2 -15 16 0 -1 -4 -5 4 -7 -8 0 6 4 0 2 -11 -1 -21 12 12 -6 -11 -10 -8 -6 -1 0 0 0 0 -4 -1 -9 -9 18 13 6 -2 -6 -7 -8 -7 0 0 0 -3 -13 -13 -4 -6 1 15 0 -5 -15 -6 2 0 0 0 -4 -9 -13 -10 -4 -5 -3 -6 -11 1 -1 -5 0 0 0 0 -4 0 -3 -13 0 0 -3 -3 -3 0 -18 0 0 0 0 0 -2 -2 -7 0 0 0 0 -3 1 -2 0 0 0 0 0 1 0 0 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
25: 0 0 0 -1 -21 -11 0 -19 0 0 0 2 3 27 25 23 0 -9 -1 0 -3 -1 0 -7 0 1 1 0 0 -14 -9 -38 0 -1 1 0 -9 -8 -6 -5 0 0 0 -6 -7 -9 -24 -25 2 -2 0 -6 -7 -5 0 -3 0 0 0 -3 -9 -11 -16 -18 0 0 -2 -7 -5 1 1 -9 0 0 0 -3 -22 -4 -17 -35 -3 2 -11 -12 -6 -2 1 -3 0 0 -11 -11 -13 -13 -5 -19 0 -11 -1 -6 -12 0 -2 -6 0 -3 -11 -7 2 -4 5 -12 7 -8 1 -13 -8 -14 -3 -8 0 -3 -8 -2 -2 -11 -13 -19 24 16 -14 -3 -4 -8 0 0 0 1 0 -11 33 -4 -5 -33 2 -8 -10 -11 -1 -3 0 -3 0 4 -2 -15 -3 -3 1 -16 2 10 6 1 -2 3 -4 -5 0 -4 46 -2 -1 2 -15 -44 -8 -3 -5 -7 0 0 -2 0 0 0 0 -1 0 0 -9 -16 27 6 1 -6 -21 -3 -6 -9 0 0 -5 0 0 -8 -9 -11 18 18 -5 0 1 -13 -2 -2 0 0 0 0 -4 -7 2 -7 1 5 0 1 -6 -1 -8 -1 0 0 1 -2 0 -6 -8 -12 5 10 -5 0 -7 0 -10 0 0 0 0 -3 -8 -2 -3 -3 0 2 -6 -3 0 0 0 0 0 0 -6 1 -11 -5 0 0 0 -6 0 1 -9 0 0 0 0 0 -6 -1 -3 0 0 0 1 0 -1 -6 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -3 0 0 0 0 0 0 -6 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 2 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
26: 0 0 0 1 -8 -7 0 -16 0 0 0 -3 0 22 8 21 0 0 -2 0 -4 0 -3 0 0 0 1 0 0 -9 -14 -58 0 1 0 0 -3 -7 -3 3 0 0 0 0 -9 -23 -19 -61 -3 1 -4 1 -5 -3 -4 -2 0 0 1 2 -6 -26 -2 -60 0 -4 1 -3 0 -5 -7 0 0 0 0 -19 -2 -17 -17 -54 0 -4 -10 -1 -4 1 -3 -4 0 0 -18 -15 -26 -18 -18 -36 0 0 -5 -5 -3 -3 -4 -3 0 0 -10 -6 -15 -24 -6 -28 -1 5 -9 -14 -4 -7 -7 -3 0 0 -7 28 -13 -12 -8 -31 2 0 -10 -14 -12 -8 0 0 0 -4 11 -16 56 -24 -6 -32 0 1 -3 0 -3 -4 0 0 0 11 -8 4 -14 -23 2 -55 19 1 4 10 0 -6 -3 -5 0 0 27 10 -9 -11 -25 -67 -4 2 -12 0 1 1 -3 2 0 0 0 1 0 -3 -5 -33 32 3 -2 -2 -5 -3 1 -14 0 0 1 0 0 -5 -13 -18 37 28 4 7 -6 -6 0 -6 0 -4 0 -2 -9 -6 -10 -11 0 0 -3 -3 0 -4 0 -4 0 -4 -3 -4 -9 2 4 1 7 13 0 -3 -14 0 1 0 0 1 1 -10 2 -7 -5 0 0 -2 -2 -6 -6 -7 0 0 0 0 -4 0 -3 -9 0 0 0 0 0 -4 1 0 0 0 0 1 -4 -4 -2 0 0 0 0 0 0 0 0 0 0 0 0 1 0 1 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
27: 0 0 -8 -3 -4 2 1 -6 0 0 -6 -4 -1 12 8 25 0 -4 0 1 1 0 -4 0 0 0 0 -4 0 -3 -36 -65 -4 -4 -8 0 -4 0 1 0 0 0 -4 0 -4 -34 -7 -44 0 2 0 -1 1 -11 -4 -4 0 0 0 -15 -5 -25 -16 -66 0 0 -14 -4 -12 0 0 0 0 0 -8 -7 -18 -21 -15 -67 0 -8 -10 -10 -8 -7 0 0 0 -7 -10 -10 -4 -22 -18 -53 -3 -16 -14 -12 1 1 1 -4 0 -4 -3 -11 -20 -16 -17 -48 -2 -10 -4 -4 -3 -2 0 0 0 -4 -12 9 -13 -7 -14 -28 -3 -4 -12 -8 -8 -3 1 1 0 -10 -17 -30 24 -10 -4 -54 -8 -16 -12 -4 -10 0 0 1 0 1 -22 -11 -7 -3 0 -24 4 -8 1 -15 -9 2 1 -5 0 0 36 -1 -20 -7 -7 -42 -9 -8 -4 0 1 0 0 -5 0 -4 -13 0 -4 1 -17 -24 49 11 1 4 -17 -5 2 -28 0 0 0 0 0 -13 -3 -14 32 15 -8 6 -17 1 0 0 0 -4 0 -4 -7 -7 -5 -18 0 0 1 1 -5 0 1 -5 0 -4 1 1 -12 -4 -11 -7 0 3 -10 2 -9 1 -16 0 0 -4 0 -10 -7 0 -9 0 -3 -2 -11 0 -4 -8 0 0 0 0 -1 -4 2 -11 1 0 -4 -8 -4 0 -12 0 0 0 0 1 -4 1 -10 0 0 0 -4 0 1 -11 0 0 0 0 0 -4 -12 -15 0 0 0 0 0 0 1 0 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
28: 0 0 0 0 0 0 0 0 0 0 0 0 0 -1 1 13 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -3 -25 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -5 -42 0 0 0 0 0 0 0 0 0 0 0 0 1 -5 -5 -16 0 0 0 0 0 0 0 0 0 0 0 -5 0 0 1 -16 0 0 0 0 0 0 0 0 0 0 0 1 0 -10 0 -11 0 0 0 0 0 0 0 1 0 0 -5 0 -5 0 0 -9 0 0 0 0 0 0 0 0 0 0 0 49 -5 0 0 -13 9 0 -6 0 0 0 0 0 0 0 16 -5 -4 -5 0 -10 0 0 0 0 -5 0 0 0 0 18 0 0 1 0 0 -33 18 1 0 0 1 0 0 0 0 0 89 11 7 7 -39 -21 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -8 58 10 3 -9 -26 0 0 -30 0 0 0 0 0 0 0 -5 10 4 7 2 3 1 0 0 0 0 0 0 -5 0 0 1 0 0 0 0 0 0 0 0 0 0 0 -4 0 0 -5 -4 0 0 0 0 0 0 0 0 0 0 0 -5 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -4 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -5 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
29: 0 0 0 0 0 0 0 0 0 0 0 0 0 -3 12 15 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 19 0 0 0 0 2 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 27 0 0 0 0 0 0 20 0 1 2 0 0 0 0 0 0 27 1 3 1 -6 -12 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 74 18 -11 -15 -63 1 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
30: 0 0 0 0 0 0 0 0 0 0 0 0 0 1 18 -5 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 44 0 0 0 0 0 0 38 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 127 45 21 -31 -63 4 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
31: 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 -21 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 87 0 0 0 0 0 0 127 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 75 23 11 8 10 3 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0
```
