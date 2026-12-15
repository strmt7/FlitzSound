# The .fls format, version 0.1

Normative specification of the FlitzSound lossless audio format as
implemented by the reference codec in `core/`. Version 0.x is pre-release:
the format may still change, and files written by 0.x encoders are not
guaranteed to be readable by 1.0 decoders. From 1.0 on, this document is
the contract and the reference decoder is its executable form.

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

### Header

All integers are little-endian. Bitstreams inside frame payloads are
MSB-first.

| Offset | Size | Field |
| --- | --- | --- |
| 0 | 8 | Magic: `46 4C 53 4E 44 00 00 01` ("FLSND\0\0\1") |
| 8 | 2 | Format major version (0) |
| 10 | 2 | Format minor version (1) |
| 12 | 4 | Must-understand feature flags (0 in 0.1; unknown bits = refuse) |
| 16 | 4 | May-ignore feature flags (0 in 0.1) |
| 20 | 4 | Header length in bytes, including this fixed part |
| 24 | ... | Metadata blocks (TLV) up to header length |

Metadata block: `u32 type`, `u32 length`, payload. Types with the high bit
set are critical: an unknown critical block must be refused; unknown
optional blocks are skipped.

| Type | Name | Payload |
| --- | --- | --- |
| `0x80000001` | StreamInfo (required, first) | see below |
| `0x00000002` | Tags | `u32 count`, then per tag `u32 length` + UTF-8 `NAME=value` |
| `0x00000003` | SeekTable | `u32 count`, then per entry `u64 sample_offset`, `u64 byte_offset` (relative to first frame record), `u32 frame_samples` |
| `0x00000004` | Padding | ignored; allows in-place tag edits |
| `0x00000005` | Picture | `u32 mime_length`, MIME bytes, then image bytes (see below) |

Picture block: at most one per file. The image must be JPEG, PNG or
WebP, identified by magic bytes (`FF D8 FF`; the 8-byte PNG signature;
`RIFF....WEBP`); the stored MIME string must be exactly the matching
`image/jpeg`, `image/png` or `image/webp`, and the image must be at
most 2 MiB. Decoders must refuse a picture block that violates any of
these (bad magic, MIME/magic mismatch, oversize, duplicate block)
rather than handing untrusted bytes to an image decoder. There is no
URL form: pictures are always inline, and decoders never fetch
network resources named by file metadata.

StreamInfo payload (54 bytes): `u32 sample_rate`, `u8 channels` (1-8),
`u8 bits_per_sample` (8/16/24/32), `u32 channel_mask`
(WAVEFORMATEXTENSIBLE assignments, 0 = unset), `u64 total_samples`
(per channel), `u32 frame_samples`, 32-byte SHA-256 of the canonical PCM
(all zero = unknown, for streaming encodes).

Canonical PCM: interleaved, little-endian, signed, exactly
`bits_per_sample/8` bytes per sample. 8-bit samples are signed in the
canonical form even though WAV stores them unsigned.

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

Frames are independently decodable: prediction history never crosses a
frame boundary, so seeking is decode-from-frame-start and discard, and a
damaged frame never poisons its neighbours.

### Frame payload bitstream

- `u3` decorrelation mode:
  - 0: independent channels
  - 1: mid/side — `side = L-R`, `mid = R + floor(side/2)`
  - 2: left/side — `left = L`, `side = L-R`
  - 3: right/side — `right = R`, `side = L-R`
  - 4: generalized — signed Exp-Golomb coefficient `k` (Q10, -2048..2048)
    follows; `side = L - floor(k*R/1024)`, `mid = R + floor(side/2)`
- Then, per stream (2 for stereo modes, `channels` for mode 0):
  `u5` wasted-bits count `w` (`w` < stream bit width; decoders must
  refuse `w` >= stream bit width), followed by one segment tree coding
  the stream values arithmetic-shifted right by `w`. The encoder sets
  `w` to the common trailing-zero-bit count of the stream (e.g. 8 for
  16-bit content padded to 24-bit); decoding shifts left by `w`.
  Stream bit widths before wasted-bits removal: mode 0 `bps`; mode 1
  `bps+1, bps+1`; modes 2/3 `bps, bps+1`; mode 4 `bps+1, bps+2`.

Segment tree node: `u1` split flag. If 1, two child nodes follow covering
the first `len/2` and remaining samples. If 0, a leaf:

- `u3` predictor kind: 0 constant, 1 verbatim, 2 fixed, 3 LPC, 4 pitch+LPC,
  5 cross-channel FIR + LPC (second stereo stream only)
- Constant: one signed value in stream bit width.
- Verbatim: `len` signed values in stream bit width.
- Fixed: `u2` order-1 (orders 1-4; coefficients are the binomial
  predictors `[1]`, `[2,-1]`, `[3,-3,1]`, `[4,-6,4,-1]`).
- LPC: `u6` order (1-32), `u5` shift (8-20), then `order` signed
  Exp-Golomb quantized coefficients. Prediction is
  `floor((sum q_i * x[n-1-i] + 2^(shift-1)) / 2^shift)`.
  Coefficient L1 norm must satisfy `sum |q_i| <= min(64 * 2^shift, 2^22)`,
  which bounds decoder accumulation inside int64 for any legal input.
- Pitch+LPC: unsigned Exp-Golomb `lag-16` (lag 16-4096), signed Exp-Golomb
  gain (Q10, -2048..2048), then LPC fields as above. The pitch residual
  `e[n] = x[n] - floor((gain * x[n-lag] + 512) / 1024)` is LPC-predicted.
- Cross-channel FIR + LPC (kind 5): LPC fields as above, then 8 signed
  Exp-Golomb cross coefficients. Prediction adds
  `sum c_i * ref[n-i]` (i = 0..7) inside the same shifted sum, where
  `ref` is the first stream's wasted-bits-shifted values; reference
  samples before the frame start are zero. The L1 bound applies to own
  plus cross coefficients together. Kind 5 in any other stream is
  invalid and decoders must refuse it.
- For kinds 2-5: `u1` NLMS flag; if set, `u3` order code
  (8/16/32/64/128/256), `u3` step-size code, then `u1` second-stage flag; if
  set, another `u3` order code and `u3` step-size code for a second
  cascaded stage over the first stage's errors, then `u1` sign-sign
  third-stage flag; if set, `u3` order code and `u3` step code
  (2/4/8/16/32/64/128/256) for a sign-sign adaptive stage
  (`w += step * sign(error) * sign(past)`, Q14 weights) over the
  previous stage's errors. The backward-adaptive cascade over
  primary residuals is specified in `core/src/codec.cpp`
  (`NlmsCascade`, `signsig_stage`) and is integer-only.
- Warm-up samples: leading segment samples whose predictor history would
  reach before the frame start are stored verbatim (signed, stream bit
  width). Count is `max(0, min(len, need - segment_offset))` where `need`
  is the predictor order (kinds 2/3) or `lag + order` (kind 4). Segments
  not at the frame start normally store no warm-up: history comes from
  already-decoded samples in the same frame.
- Residuals for the remaining samples, entropy coded (below).

### Residual entropy coding

`u2` method:

- 0 = Rice: `u5` parameter `k`, then each residual mapped
  `r >= 0 ? 2r : -2r-1`, quotient in unary (zeros then a one), `k`
  remainder bits.
- 1 = context-adaptive binary arithmetic coding: unsigned Exp-Golomb
  payload length, then that many payload bytes copied bit by bit
  (segments start at arbitrary bit offsets, so no byte alignment is
  assumed). The arithmetic coder, context model (local-scale buckets,
  zero/sign/length/suffix contexts) and integer adaptation rules are
  specified by `core/include/flitzsound/range_coder.hpp` and
  `ResidualContextModel` in `core/src/codec.cpp`.
- 2 = partitioned Rice: `u3` partition order `o` (0-7), then
  `2^o` partitions. Partition `p` covers residuals
  `[p * floor(count / 2^o), (p+1) * floor(count / 2^o))`, except the
  last partition, which extends to `count`. Each partition stores
  `u5` Rice parameter `k` followed by its Rice-coded residuals.
  `count` must be at least `2^o`.

- 3 = bitplane context arithmetic: `u6` maximum plane, `u1`
  correction flag, unsigned Exp-Golomb payload length, payload
  bytes bit by bit. Zigzag residuals are coded plane by plane MSB
  first; contexts key on
  plane bucket, own higher-bit significance and neighbour
  significance, with integer adaptive probabilities specified by
  `BitplaneModel` in `core/src/codec.cpp` (SSE contexts initialise
  to their probability-bucket centre, not 0.5). The mixed probability
  then, only if the correction flag is 1, passes through a
  decoder-known learned correction: an int8
  logit delta (step 1/64) keyed by (mixer-probability bucket x32,
  plane bucket x24, own higher-bit significance), applied by integer
  odds scaling with a Q16 exp factor. The table is the constant in
  `core/include/flitzsound/correction_table.hpp`, generated by
  `tools/train_correction_table.py`; changing it is a format change.
  The encoder trials the correction on and off per leaf and stores
  the flag for whichever complete payload is smaller (flag charged),
  so the table can never regress a leaf. Maximum plane > 62 is
  invalid.

The encoder trials all four and keeps the smallest complete encoding.

## Decoder requirements

- Refuse unknown major versions, unknown must-understand flags and
  unknown critical blocks.
- Validate every length before allocating; cap frame samples at 2^20,
  channels at 8, sample rate at 768000.
- Verify frame CRC-32C before decoding the frame; verify the PCM SHA-256
  after decoding when present.
- Reject decoded samples outside the declared bit depth.
- Never fetch network resources named by file metadata (no URL pictures).
