# The .fls format, version 0.1

Normative specification of the FlitzSound lossless audio format as
implemented by the reference codec in `core/`. Version 0.x is pre-release:
the format may still change, and files written by 0.x encoders are not
guaranteed to be readable by 1.0 decoders. From 1.0 on, this document is
the contract and the reference decoder is its executable form.

This document was cross-checked field by field against
`core/src/codec.cpp` / `core/src/flitzsound_c.cpp` on 2026-12-15 for
freeze readiness, and the entropy context models, binary range coder
and adaptive cascade are specified below by self-contained normative
pseudocode (including the learned correction table in the appendix),
sufficient to write an independent decoder from this document alone.
That was proven on 2026-12-16 by `tools/pydecoder.py`, a pure-Python
decoder written from this document without consulting the reference
codec source: it decodes all 8 valid conformance vectors bit-exactly,
rejects all 4 invalid ones, and matches the reference CLI's PCM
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
first payload byte. A signed value stored in `w` bits in a frame
payload (constant, verbatim and warm-up values) is two's complement
in exactly `w` bits. A frame payload is zero-padded to a byte boundary
at the end; decoders do not verify the padding bits and ignore any
unconsumed bits at the end of a payload (leniency to be decided at
freeze), but a payload that ends before every field, segment and
residual it declares has been read is refused (bitstream underflow).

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
when `total_samples` is known each entry must lie within it
(`sample_offset + frame_samples <= total_samples`). These rules are
validated when the header is parsed, even though full-file decoding
then ignores the seek table for locating audio. Range decoding
may use an entry to locate a frame but must verify that the frame
record found there has the promised `frame_samples`; the table is
untrusted metadata and must never steer a decoder to wrong audio.

Picture block: at most one per file. `mime_length` must be 1..64.
The image must be JPEG, PNG or WebP, identified by magic bytes
(`FF D8 FF`; the 8-byte PNG signature `89 50 4E 47 0D 0A 1A 0A`;
`RIFF....WEBP`); the stored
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
damaged frame never poisons its neighbours. Frame size is therefore the
seek granularity and error-containment unit. The reference encoder's
auto policy (non-normative; explicit sizes always override) targets
~0.37 s frames at effort 0-4, ~1.5 s at effort 5, ~3 s at effort 6-7
and ~6 s at effort 8-9, scaled with sample rate (65536 / 131072 /
262144 samples at 44.1-48 kHz for efforts 5 / 6-7 / 8-9); the nominal
size is declared in StreamInfo and per-frame offsets in the seek table.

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
32 levels, counting the root segment as depth 0 (so a leaf at depth
33 or more is refused; the reference encoder splits to depth at
most 10, for a 2^20-sample frame split to 1024-sample leaves at
effort >= 8). If 0, a leaf:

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
  exact update equations are the normative pseudocode in
  "Adaptive cascade" below.
- Warm-up samples: leading segment samples whose predictor history would
  reach before the frame start are stored verbatim (signed, effective
  stream bit width). Count is `max(0, min(len, need - segment_offset))` where `need`
  is the predictor order (kinds 2/3/5) or `lag + order` (kind 4). Segments
  not at the frame start normally store no warm-up: history comes from
  already-decoded samples in the same frame.
- Residuals for the remaining samples, entropy coded (below). The
  entropy header is present even when warm-up covers the whole
  segment and zero residuals remain. (Constant and verbatim leaves
  have no entropy header; kinds 2-5 always do, coding exactly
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
For kind 4, the pitch-residual sequence
`e[n] = x[n] - floor((gain*x[n-lag] + 512) / 1024)` is what the LPC
predictor and cascade operate on: the decoder first derives `e`
for the `order` positions before the first coded sample from the
already-decoded `x` (the warm-up rule guarantees those positions
are at or after `lag`), then for each coded sample reconstructs
`e[n]` as LPC prediction plus primary residual and
`x[n] = floor((gain*x[n-lag] + 512) / 1024) + e[n]`, checking `x[n]`
against the effective width as above.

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
  pseudocode in "Binary range coder" and "Method 1" below. A
  zero-length payload is currently accepted and decodes from zero
  padding (leniency to be decided at freeze); the encoder never
  writes one.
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
  reproduced normatively in the appendix (it is also the constant in
  `core/include/flitzsound/correction_table.hpp`, generated by
  `tools/train_correction_table.py`); changing it is a format
  change. The full decoding procedure is the normative pseudocode
  in "Method 3" below. The encoder trials the correction on and off per
  leaf and stores the flag for whichever complete payload is smaller
  (flag charged), so the table can never regress a leaf.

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
end of the payload (this is what makes a zero-length payload decode
from padding, as noted above). Constants:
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
with rate shift 5 (every context in methods 1 and 3):

```
update(ctx, bit):
    if bit == 1:
        ctx.p1 += (32768 - ctx.p1) >> 5
        if ctx.p1 > 32767: ctx.p1 = 32767
    else:
        ctx.p1 -= ctx.p1 >> 5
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
0..15.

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
higher planes only. Missing neighbours count as 0.

```
z = [0] * count
significant = [0] * count
for plane = max_plane down to 0:
    bucket = min(plane, 23)
    for i = 0 .. count - 1:
        self_sig = significant[i]
        prev_sig = significant[i-1] if i > 0 else 0
        next_sig = significant[i+1] if i + 1 < count else 0
        primary = ctx[bucket][self_sig][prev_sig][next_sig]

        # Second model: previous sample's higher-bit magnitude.
        prev_z = z[i-1] if i > 0 else 0   # only bits above `plane`
                                          # are read, via the shift
        higher = prev_z >> (plane + 1)
        prev_mag = min(7, bit_length(higher))  # 0 when higher == 0
        second = ctx2[bucket][prev_mag]

        pb = min(15, primary.p1 >> 11)
        sse_ctx = sse[bucket][pb]

        p_mix = (2 * primary.p1 + second.p1 + sse_ctx.p1) // 4

        if correction flag is 1:
            delta = CORRECTION[p_mix >> 10][bucket][self_sig]
            # appendix table; int8, step 1/64 logit
            if delta != 0:
                F = round(exp(delta / 64) * 65536)
                # exact integer constant per delta in -127..127;
                # F = 65536 when delta = 0 (not reached).  No value
                # of exp(delta/64)*65536 lies within 0.001 of a .5
                # rounding tie, so any correctly rounded exp
                # evaluation (float64 or better) gives the same F.
                p = (p_mix * F * 32768) //
                    (p_mix * F + (32768 - p_mix) * 65536)
                p = clamp(p, 1, 32767)
            else:
                p = p_mix
        else:
            p = p_mix

        bit = decode_bit(p)
        update(primary, bit)
        update(second, bit)
        update(sse_ctx, bit)
        if bit == 1:
            z[i] += 2^plane
            significant[i] = 1

for each i:
    r = z[i] / 2 if z[i] even else -(z[i] + 1) / 2
    output r        # subject to the 2^62 magnitude cap above
```

All three contexts are updated with every bit, in the order
shown (they are distinct contexts, so the order does not affect
the result). `max_plane` above 62 is refused before decoding;
`count` may be 0, in which case no bits are coded and the payload
is ignored. Note `p_mix` always lies in 1..32767, so `p` is a
legal `decode_bit` probability with or without correction.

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
`131072 * 32 / order` in integer arithmetic (65536, 32768 and
16384 for orders 64, 128 and 256).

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
  after decoding when present.
- Reject decoded samples outside the declared bit depth, and stream
  values outside their effective (post-wasted-bits) width.
- Refuse trailing bytes after the final frame record.
- Never fetch network resources named by file metadata (no URL pictures).

## Appendix: bitplane correction table (normative)

`CORRECTION[prob_bucket][plane_bucket][self_sig]`, the int8 logit
delta (step 1/64) used by method 3 when the correction flag is 1.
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
