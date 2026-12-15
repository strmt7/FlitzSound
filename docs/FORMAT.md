# The .fls format, version 0.1

Normative specification of the FlitzSound lossless audio format as
implemented by the reference codec in `core/`. Version 0.x is pre-release:
the format may still change, and files written by 0.x encoders are not
guaranteed to be readable by 1.0 decoders. From 1.0 on, this document is
the contract and the reference decoder is its executable form.

This document was cross-checked field by field against
`core/src/codec.cpp` / `core/src/flitzsound_c.cpp` on 2026-12-15 for
freeze readiness. Where the entropy context models and the adaptive
cascade are still specified by reference to the reference code rather
than by self-contained pseudocode, that is called out explicitly; it is
a freeze blocker (docs/ROADMAP.md, M5), not a licence to guess.

Design rules, learned from FLAC (RFC 9639), Ogg/Opus (RFC 7845) and
Matroska (RFC 9559):

- Explicit versioning with must-understand vs may-ignore feature flags.
- Frames are independently decodable and self-describing; the seek table
  is an optimization, never the sole key to the audio.
- Integer-only, fully specified decoding: bit-exact PCM on every platform.
- Fail closed: corruption is detected (CRC-32C per frame, SHA-256 of the
  canonical PCM) and reported, never silently decoded into wrong samples.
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
first payload byte. A frame payload is zero-padded to a byte boundary
at the end; decoders do not verify the padding bits and ignore any
unconsumed bits at the end of a payload (leniency to be decided at
freeze).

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
| 12 | 4 | Must-understand feature flags (0 in 0.1; unknown bits = refuse) |
| 16 | 4 | May-ignore feature flags (0 in 0.1) |
| 20 | 4 | Header length in bytes, including this fixed part |
| 24 | ... | Metadata blocks (TLV) up to header length |

Decoders refuse any major version other than 0 and any nonzero
must-understand flags. The minor version and the may-ignore flags are
currently ignored by the reference decoder (any value is accepted);
their semantics must be pinned down at freeze. Header length must be
at least 24 and at most 64 MiB; decoders must refuse larger headers
before allocating (the reference streaming decoder applies the same
cap while the header is still arriving).

Metadata block: `u32 type`, `u32 length`, payload. Types with the high bit
set are critical: an unknown critical block must be refused; unknown
optional blocks are skipped. Blocks must exactly tile the header after
the fixed part: a truncated block header or a block overrunning the
header length is refused. StreamInfo is required and must be the first
block. StreamInfo, Tags, SeekTable and Picture are singletons: a
second block of any of those types must be refused. Padding may
repeat.

| Type | Name | Payload |
| --- | --- | --- |
| `0x80000001` | StreamInfo (required, first) | see below |
| `0x00000002` | Tags | `u32 count`, then per tag `u32 length` + UTF-8 `NAME=value` |
| `0x00000003` | SeekTable | `u32 count`, then per entry `u64 sample_offset`, `u64 byte_offset` (relative to first frame record), `u32 frame_samples` |
| `0x00000004` | Padding | ignored; allows in-place tag edits |
| `0x00000005` | Picture | `u32 mime_length`, MIME bytes, then image bytes (see below) |

Tags: each tag must contain `=` with a non-empty name before it, and
the block must end exactly after the last tag; violations are
refused. UTF-8 validity and name case are not currently validated by
the reference decoder (freeze decision). The reference encoder writes
tags as given (`name=value` joined), so tag names containing `=` are
not representable.

SeekTable: the block length must be exactly `4 + 20 * count`.
Entries describe frame records in order: `frame_samples` must be in
1..2^20, sample and byte offsets must be strictly increasing, and
when `total_samples` is known each entry must lie within it.
Full-file decoding ignores the seek table entirely. Range decoding
may use an entry to locate a frame but must verify that the frame
record found there has the promised `frame_samples`; the table is
untrusted metadata and must never steer a decoder to wrong audio.

Picture block: at most one per file. `mime_length` must be 1..64.
The image must be JPEG, PNG or WebP, identified by magic bytes
(`FF D8 FF`; the 8-byte PNG signature; `RIFF....WEBP`); the stored
MIME string must be present and exactly the matching `image/jpeg`,
`image/png` or `image/webp`, and the image must be at most 2 MiB and
non-empty. Decoders must refuse a picture block that violates any of
these (bad magic, missing/mismatched MIME, oversize, duplicate block)
rather than handing untrusted bytes to an image decoder. Image
dimensions are not checked by the reference decoder. There is no
URL form: pictures are always inline, and decoders never fetch
network resources named by file metadata.

StreamInfo payload (exactly 54 bytes): `u32 sample_rate`
(1..768000), `u8 channels` (1-8), `u8 bits_per_sample` (8/16/24/32),
`u32 channel_mask` (WAVEFORMATEXTENSIBLE assignments, 0 = unset; not
validated against the channel count), `u64 total_samples`
(per channel; 0 = unknown length, for streaming encodes — an empty
file also has total 0 and is indistinguishable from unknown-length,
so decoders read frame records to end of file when total is 0),
`u32 frame_samples` (1..2^20; the encoder's nominal frame size —
individual frame records may be smaller, e.g. the final frame, and
decoders accept any record size in 1..2^20), 32-byte SHA-256 of the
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
zero-length payload cannot decode and is refused. When
`total_samples` is known, frame records must cover it exactly:
a frame overrunning the total, or end of file before the total is
covered, is refused.

Frames are independently decodable: prediction history never crosses a
frame boundary, so seeking is decode-from-frame-start and discard, and a
damaged frame never poisons its neighbours.

### Frame payload bitstream

- `u3` decorrelation mode (values 5-7 are invalid and must be
  refused; modes 1-4 are valid only for 2-channel streams and must
  be refused otherwise):
  - 0: independent channels
  - 1: mid/side — `side = L-R`, `mid = R + floor(side/2)`
  - 2: left/side — `left = L`, `side = L-R`
  - 3: right/side — `right = R`, `side = L-R`
  - 4: generalized — signed Exp-Golomb coefficient `k` (Q10, -2048..2048;
    out-of-range values must be refused) follows; `side = L - floor(k*R/1024)`, `mid = R + floor(side/2)`
- Then, per stream (2 for stereo modes, `channels` for mode 0):
  `u5` wasted-bits count `w` (`w` < stream bit width; decoders must
  refuse `w` >= stream bit width), followed by one segment tree coding
  the stream values arithmetic-shifted right by `w`. The encoder sets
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

Segment tree node: `u1` split flag. If 1, two child nodes follow covering
the first `floor(len/2)` and remaining samples. Splitting a segment
of length < 2 is invalid, and decoders must refuse trees deeper than
32 levels (the reference encoder splits to depth at most 6). If 0, a
leaf:

- `u3` predictor kind: 0 constant, 1 verbatim, 2 fixed, 3 LPC, 4 pitch+LPC,
  5 cross-channel FIR + LPC (second stream of a 2-channel frame only,
  including mode 0; kind 5 anywhere else is invalid and must be
  refused). Kinds 6-7 are invalid.
- Constant: one signed value in effective stream bit width.
- Verbatim: `len` signed values in effective stream bit width.
- Fixed: `u2` order-1 (orders 1-4; coefficients are the binomial
  predictors `[1]`, `[2,-1]`, `[3,-3,1]`, `[4,-6,4,-1]`).
- LPC: `u6` order (1-32; 0 and 33-63 must be refused), `u5` shift
  (8-20; other values must be refused), then `order` signed
  Exp-Golomb quantized coefficients. Prediction is
  `floor((sum q_i * x[n-1-i] + 2^(shift-1)) / 2^shift)`.
  Coefficient L1 norm must satisfy `sum |q_i| <= min(64 * 2^shift, 2^22)`,
  which bounds decoder accumulation inside int64 for any legal input;
  individual coefficients outside ±2^22 must be refused before
  narrowing.
- Pitch+LPC: unsigned Exp-Golomb `lag-16` (lag 16-4096; larger lags
  must be refused), signed Exp-Golomb gain (Q10, -2048..2048), then
  LPC fields as above. The pitch residual
  `e[n] = x[n] - floor((gain * x[n-lag] + 512) / 1024)` is LPC-predicted.
- Cross-channel FIR + LPC (kind 5): LPC fields as above, then 8 signed
  Exp-Golomb cross coefficients. Prediction adds
  `sum c_i * ref[n-i]` (i = 0..7) inside the same shifted sum, where
  `ref` is the first stream's wasted-bit-shifted values; reference
  samples before the frame start are zero. The L1 bound applies to own
  plus cross coefficients together.
- For kinds 2-5: `u1` NLMS flag. If set: `u3` order code
  (orders 8/16/32/64/128/256; codes 6-7 must be refused), `u3`
  step-size code (mu Q14 values 512/1024/2048/4096/6144/8192/12288/
  16384), then `u1` second-stage flag; if that is set, another `u3`
  order code and `u3` step-size code for a second cascaded NLMS stage
  over the first stage's errors. Then — whether or not the second
  stage is present — `u1` sign-sign third-stage flag; if set, `u3`
  order code and `u3` step code (2/4/8/16/32/64/128/256) for a
  sign-sign adaptive stage (`w += step * sign(error) * sign(past)`,
  Q14 weights, clamped to ±2^17 scaled down for orders above 32)
  over the previous stage's errors. The backward-adaptive cascade
  over primary residuals is integer-only and decoder-mirrored; its
  exact update equations are currently specified by `NlmsCascade`
  and `signsig_stage` in `core/src/codec.cpp` (freeze blocker: this
  must become self-contained pseudocode).
- Warm-up samples: leading segment samples whose predictor history would
  reach before the frame start are stored verbatim (signed, effective
  stream bit width). Count is `max(0, min(len, need - segment_offset))` where `need`
  is the predictor order (kinds 2/3/5) or `lag + order` (kind 4). Segments
  not at the frame start normally store no warm-up: history comes from
  already-decoded samples in the same frame.
- Residuals for the remaining samples, entropy coded (below). The
  entropy header is present even when warm-up covers the whole
  segment and zero residuals remain.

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
  renormalization) is specified by
  `core/include/flitzsound/range_coder.hpp`; the context model
  (28 local-scale buckets from an integer EMA of |residual|,
  zero/sign/Exp-Golomb-length/suffix contexts, adaptation rate shift
  5) is `ResidualContextModel` in `core/src/codec.cpp`. Freeze
  blocker: both must become self-contained pseudocode. A zero-length
  payload is currently accepted and decodes from zero padding
  (leniency to be decided at freeze); the encoder never writes one.
- 2 = partitioned Rice: `u3` partition order `o` (0-7), then
  `2^o` partitions. Partition `p` covers residuals
  `[p * floor(count / 2^o), (p+1) * floor(count / 2^o))`, except the
  last partition, which extends to `count`. Each partition stores
  `u5` Rice parameter `k` followed by its Rice-coded residuals.
  `count` must be at least `2^o`; smaller counts must be refused.
  (The reference encoder only emits orders 1-6 and only for at
  least 256 residuals.)

- 3 = bitplane context arithmetic: `u6` maximum plane (above 62 is
  invalid and must be refused), `u1` correction flag, unsigned
  Exp-Golomb payload length (at most 2^28 bytes), payload bytes bit
  by bit. Zigzag residuals (`r >= 0 ? 2r : -2r-1`) are coded plane
  by plane MSB first, samples in order within each plane. Contexts
  key on plane bucket `min(plane, 23)`, own significance (a higher
  plane bit of the same sample was 1), previous-sample significance
  (including its bit in the current plane, already coded) and
  next-sample significance (higher planes only). A second model keys
  on plane bucket and the previous sample's higher-bit magnitude
  bucket (bit length of `prev_z >> (plane+1)`, capped at 7). The
  mixed probability is `(2*primary + second + SSE) / 4` in integer
  arithmetic, where SSE contexts key on plane bucket and primary
  probability bucket `min(15, p1 >> 11)` and initialise to their
  bucket centre `pb*2048 + 1024`, not 0.5; all other contexts
  initialise to 0.5 and adapt with rate shift 5. The mixed
  probability then, only if the correction flag is 1, passes through
  a decoder-known learned correction: an int8 logit delta (step
  1/64) keyed by (mixer-probability bucket `p_mix >> 10` x32, plane
  bucket x24, own significance), applied by integer odds scaling
  `p = p_mix*F*32768 / (p_mix*F + (32768-p_mix)*65536)` with the Q16
  exp factor `F` from the table, clamped to 1..32767. The table is
  the constant in `core/include/flitzsound/correction_table.hpp`,
  generated by `tools/train_correction_table.py`; changing it is a
  format change. The encoder trials the correction on and off per
  leaf and stores the flag for whichever complete payload is smaller
  (flag charged), so the table can never regress a leaf.

The encoder trials the methods and keeps the smallest complete
encoding, subject to size gates: arithmetic coding is skipped for
empty residual sets, partitioned Rice and bitplane only for at least
256 residuals. Method choice is encoder freedom; decoders must
accept all four methods for any residual count (subject to the
partitioned-Rice count rule above).

## Decoder requirements

- Refuse unknown major versions, unknown must-understand flags and
  unknown critical blocks.
- Validate every length before allocating; cap header length at
  64 MiB, frame samples (header and each record) at 2^20, channels
  at 8, sample rate at 768000, arithmetic/bitplane payloads at
  2^28 bytes, coded residual magnitude at 2^62.
- Verify frame CRC-32C before decoding the frame; verify the PCM SHA-256
  after decoding when present.
- Reject decoded samples outside the declared bit depth, and stream
  values outside their effective (post-wasted-bits) width.
- Refuse trailing bytes after the final frame record.
- Never fetch network resources named by file metadata (no URL pictures).
