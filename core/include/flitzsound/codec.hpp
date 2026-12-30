// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace flitzsound {

// Planar integer PCM. Samples are stored sign-extended in int32_t regardless
// of the original bit depth (8, 16, 24 or 32 bits per sample).
struct AudioBuffer {
    uint32_t sample_rate = 44100;
    uint8_t channels = 2;
    uint8_t bits_per_sample = 16;
    // Channel mask using the WAVEFORMATEXTENSIBLE bit assignments; 0 = unset.
    uint32_t channel_mask = 0;
    std::vector<std::vector<int32_t>> planar; // [channel][sample]

    uint64_t frames() const { return planar.empty() ? 0 : planar.front().size(); }
};

// Embedded cover picture. Only JPEG, PNG and WebP are accepted,
// sniffed by magic bytes (the declared mime must match the sniffed
// type when given; empty mime means "derive from magic"). Hard limit
// 2 MiB. Pictures are stored inline in the header; URLs are never
// stored or fetched.
struct Picture {
    std::string mime; // "image/jpeg", "image/png" or "image/webp".
    std::vector<uint8_t> bytes;
};

// Optional encoder-search accelerator (e.g. the Vulkan GPU backend in
// gpu/). The core stays dependency-free: it only calls this interface,
// and only to *widen* the candidate portfolio — an accelerator may add
// predictor candidates and nominate an extra NLMS base, but every
// candidate is still exact-encoded and selected by complete coded size
// on the CPU, and decoding never touches an accelerator. With no
// accelerator (the default) encoding is byte-identical to the pure CPU
// path; an accelerator that returns empty results (no device, dispatch
// failure) is treated exactly like no accelerator. Methods are const
// and may be called concurrently from frame-encoding threads, so
// implementations must synchronize internally.
struct SearchAccelerator {
    virtual ~SearchAccelerator() = default;
    virtual bool available() const { return false; }
    virtual std::string device_name() const { return {}; }
    // Autocorrelation r[lag] = sum x[n]*x[n-lag], lag = 0..max_lag
    // (max_lag <= 32), raw un-normalized sums. Empty = unavailable.
    virtual std::vector<double> autocorrelation(const int64_t* stream, size_t count,
                                                uint32_t max_lag) const {
        (void)stream;
        (void)count;
        (void)max_lag;
        return {};
    }
    // Approximate coded-bit energy per candidate predictor (float
    // coefficients, each padded/truncated to `order` taps, order <= 32)
    // over the stream. Lower is better. Empty = unavailable.
    virtual std::vector<uint32_t> candidate_energy(
        const int64_t* stream, size_t count,
        const std::vector<std::vector<float>>& candidates, uint32_t order) const {
        (void)stream;
        (void)count;
        (void)candidates;
        (void)order;
        return {};
    }
};

struct EncodeOptions {
    // 0 = fastest, 10 = smallest (archival epoch trial, whole-file
    // encode only). Effort only changes encoder search; every effort
    // produces files any conforming decoder can read.
    // Default = Balanced profile (effort 5): the documented
    // ratio/speed knee (docs/BENCHMARKS.md; effort 6 cost +42-58%
    // encode time for 0.06-0.35% in the only paired documented
    // cases). Profiles: Fast = 3, Balanced = 5 (default),
    // Archival = 8; efforts 9-10 remain expert archival-plus.
    // The headline ratio must always be measured at this default.
    int effort = 5;
    // Samples per channel per independently decodable frame. 0 = automatic
    // by effort tier (docs/CODEC.md "Long frames"); at effort 10 the
    // whole-file encoder exact-trials frame partitions per epoch and
    // frame records may vary in size within the file. An explicit value
    // always overrides and disables the epoch trial.
    uint32_t frame_samples = 0;
    // Vorbis-comment style tags, UTF-8 "NAME=value" semantics.
    std::vector<std::pair<std::string, std::string>> tags;
    // Optional embedded picture (see Picture). Validated on encode;
    // invalid type, mime/magic mismatch or > 2 MiB throws.
    std::optional<Picture> picture;
    // After encoding, decode the result and verify bit-exact PCM equality
    // before returning it. This is the Flitz family verify-by-readback rule
    // and is on by default; a failed verification is an encoder bug and
    // throws instead of publishing a bad file.
    bool verify_after_encode = true;
    // Section-history template references (effort >= 8 whole-file
    // encodes): repeated sections may be coded as kind-7 copies of
    // decoded PCM up to 2^23 samples earlier, setting the header
    // must-understand flag and giving up independent frame
    // decodability for those files (docs/FORMAT.md). Set false to
    // keep every frame independently decodable. The flag is set
    // only when a section leaf actually wins, so unflagged files
    // keep the independent-frame guarantee. Streaming
    // encodes never use section history.
    bool section_history = true;
    // D7/D4 exact-trial lane gates (docs/D7D4_EXACT_TRIAL_DESIGN.md,
    // docs/D7D4_CHECKLIST.md S1): try_echo gates the D7 echo-tap
    // lane, try_phase4 the D4 phase-4 entropy lane, both effective
    // only at effort >= 6. The lane code itself has not landed yet
    // (checklist S3/S5), so today either flag leaves the encoded
    // bytes unchanged (the S1 flag-on/no-lane-code byte-identity
    // criterion); S1 wires propagation into the frame search. The
    // flags exist now so checkpoint manifests can bind them before
    // any gate run: a checkpoint written under one lane-flag state
    // must never resume under another and silently mix frame
    // payloads from different gate arms (see checkpoint_dir).
    bool try_echo = false;
    bool try_phase4 = false;
    // Encoder-side training-data dump (AI round 0, docs/NEURAL.md):
    // when non-empty, encode() also writes a JSONL file at this path
    // with one record per chosen segment leaf: coded residuals (the
    // exact entropy-coder input), primary residuals, predictor and
    // NLMS/sign-sign configuration, and stream/decorrelation context.
    // This is not part of the .fls format and never changes the
    // encoded bytes. Records are held in memory until the encode has
    // verified, then written in deterministic frame order; a write
    // failure throws. StreamEncoder appends records as frames emit.
    std::string residual_dump_path;
    // Optional GPU search accelerator (see SearchAccelerator). Null
    // (default) = pure CPU encoding, byte-identical output. When set,
    // the accelerator only adds/nominates candidates; selection is by
    // exact CPU-coded size, so files stay decodable everywhere and
    // verify-by-readback still applies.
    std::shared_ptr<const SearchAccelerator> accelerator;
    // Frame-boundary checkpoint/resume (whole-file encode only).
    // When non-empty, each planned frame's exact payload is persisted
    // under this directory (atomic rename, SHA-256 in per-frame meta)
    // as soon as it is encoded, under a manifest fingerprinting the
    // canonical PCM, resolved frame geometry, the format and
    // encoder-search versions, the D7/D4 lane flags (try_echo /
    // try_phase4) and every other option that can change output
    // bytes. A later encode() with identical audio
    // and options loads verified frame payloads and encodes only the
    // missing frames, assembling byte-identical output to an
    // uninterrupted encode (frame payloads depend only on the input
    // PCM, including section-history references into earlier PCM).
    // A manifest mismatch throws; a corrupt/torn frame checkpoint is
    // discarded and that frame re-encoded. Incompatible with
    // residual_dump_path and accelerator (their per-run state is not
    // checkpointed), which throw if combined. The .fls format and
    // the produced bytes are unchanged; checkpoint files are encoder
    // scratch, never part of the output.
    std::string checkpoint_dir;
    // With checkpoint_dir: encode at most this many *new* frames in
    // this call, then throw CheckpointIncomplete if frames remain
    // (0 = no limit). Lets callers bound one run to a time window
    // and resume later; already-checkpointed frames do not count.
    uint32_t checkpoint_frame_limit = 0;
    // With checkpoint_dir and effort <= 8: encode at most this many
    // *new* exact-admission trials (decorrelation-mode, swapped-order,
    // DP-segmentation and sparse-lane inner trials) in this call, then
    // throw CheckpointIncomplete if work remains (0 = no limit).
    // Finished trials are persisted beside the frame checkpoints, so
    // a kill loses at most one trial instead of a whole frame;
    // already-checkpointed trials do not count. Effort >= 9 keeps
    // frame-boundary behaviour (its warm-start state is not
    // checkpointed) and ignores this limit. Test/resume knob; the
    // produced bytes are unchanged either way.
    uint32_t checkpoint_trial_limit = 0;
};

// Thrown by encode() when checkpoint_frame_limit stopped the encode
// with frames still missing. All frames encoded so far are durable
// in checkpoint_dir; call encode() again with the same audio/options
// to resume. Not an error in the input or the encoder.
struct CheckpointIncomplete : std::runtime_error {
    using std::runtime_error::runtime_error;
};

struct StreamInfo {
    uint16_t format_major = 0;
    uint16_t format_minor = 0;
    uint32_t sample_rate = 0;
    uint8_t channels = 0;
    uint8_t bits_per_sample = 0;
    uint32_t channel_mask = 0;
    // Per channel. 0 = unknown length (streaming encode) or empty;
    // the two are indistinguishable by design (docs/FORMAT.md):
    // decode()/StreamDecoder read such files to end of input, and
    // decode_range accepts only the empty range for them.
    uint64_t total_samples = 0;
    uint32_t frame_samples = 0;
    std::vector<std::pair<std::string, std::string>> tags;
    // Must-understand section-history flag: kind-7 leaves may
    // reference decoded PCM before their frame (archival profile;
    // frames are then not independently decodable and seeking
    // decodes forward from the start, docs/FORMAT.md).
    bool section_history = false;
    // Learned-table version from the file's TableVersion block
    // (docs/FORMAT.md); 0 = block absent (pre-preview file, refused
    // for decoding). Decoders refuse files whose table version/hash
    // differ from their own tables.
    uint32_t table_version = 0;
    bool has_picture = false;
    std::string picture_mime;    // Empty when has_picture is false.
    uint32_t picture_size = 0;   // Image bytes, excluding block overhead.
};

// Encodes planar PCM into a complete .fls file. Throws std::exception
// subclasses on invalid input or verification failure.
std::vector<uint8_t> encode(const AudioBuffer& audio, const EncodeOptions& options = {});

// Exact section-history A/B measurement (B12): per-frame payload sizes
// for the same audio encoded with and without section-history template
// references, at effort 8 or 9 with a uniform frame partition (the
// effort-10 epoch trial is not measured; an explicit frame_samples
// matches encode() with the same value). The two complete-file sizes
// are header_bytes + sum(12 + payload) over frames: the header is the
// same size in both variants (the must-understand flag is one bit in a
// fixed field, seek entries are fixed-size), and frame records carry
// the same 12-byte overhead, so the file-size delta is exactly the sum
// of per-frame payload deltas. Both variants run the complete file
// encode search, including the bundled C4/C5, coefficient-
// inheritance, swap-order and DP-segmentation trials: omitting a
// lane from both variants would still break the delta whenever the
// lane wins asymmetrically.
//
// A frame with no gated section candidate (|corr| >= 0.6 in any of its
// 32768-sample blocks) encodes byte-identically in both variants: the
// section graph reaches the frame search only through candidate lag
// trials and candidate-forced split exploration, both of which require
// such a candidate in the frame. With candidate_frames_only set, those
// frames are not encoded and their payload fields are 0, while the
// delta over the encoded candidate frames remains the exact
// complete-file delta. used_section_history reports whether the
// with-section frame actually references PCM before the frame (the
// header flag condition); it is false for skipped frames, which by the
// argument above cannot reference history.
struct SectionHistoryFrameMeasure {
    uint64_t offset = 0;
    uint32_t len = 0;
    bool has_gated_candidate = false;
    bool encoded = false;
    bool used_section_history = false;
    double encode_seconds = 0; // Both variants, wall time.
    uint64_t payload_bytes_with_section = 0;
    uint64_t payload_bytes_without_section = 0;
};
struct SectionHistoryMeasure {
    uint32_t frame_samples = 0;
    uint64_t header_bytes = 0;
    // Section-graph density: 32768-sample blocks carrying a gated
    // candidate (|corr| >= 0.6), out of all blocks.
    uint64_t gated_blocks = 0;
    uint64_t total_blocks = 0;
    std::vector<SectionHistoryFrameMeasure> frames;
};
struct SectionHistoryMeasureOptions {
    int effort = 8;            // 8 or 9 (section search is archival).
    uint32_t frame_samples = 0; // 0 = automatic by effort, as encode().
    bool candidate_frames_only = false;
    // Encode non-candidate frames once (with-section) and report that
    // size for both variants, per the byte-identity argument above.
    // Candidate frames are still encoded both ways.
    bool trust_noncandidate_identity = false;
    // Restrict encoding to these frame indices (empty = all frames);
    // other frames are returned unencoded. For resumable measurement
    // runs that checkpoint per frame.
    std::vector<size_t> frame_indices;
    // Worker threads (frame encodes are memory-heavy; measurement
    // runs that shard frames across processes set this to 1).
    unsigned threads = 2;
    // Build the section graph and report candidate frames/blocks
    // without encoding anything.
    bool graph_only = false;
    // Called as each frame finishes (from worker threads; the
    // callback must synchronize itself). Skipped frames are not
    // reported.
    std::function<void(size_t, const SectionHistoryFrameMeasure&)>
        on_frame;
};
SectionHistoryMeasure measure_section_history(
    const AudioBuffer& audio, const SectionHistoryMeasureOptions& options = {});

// Decodes a complete .fls file, verifying every frame CRC and, when
// present, the SHA-256 of the canonical PCM. Throws on any corruption:
// a lossless codec must fail closed, never emit wrong samples silently.
AudioBuffer decode(const std::vector<uint8_t>& file_bytes);

// Decodes only [start_sample, start_sample + sample_count) per channel.
// Requires a known total_samples (see StreamInfo): for a
// total_samples == 0 file only the empty range at 0 is accepted.
// The frame-record chain and any seek table are validated against
// each other before the output is allocated, so neither an
// untrusted header total nor a lying seek table can steer the
// allocation or the audio. Frame CRCs are verified; the whole-file
// PCM hash cannot be verified for a partial range. Throws on
// out-of-range requests and on corruption.
AudioBuffer decode_range(const std::vector<uint8_t>& file_bytes, uint64_t start_sample,
                         uint64_t sample_count);

// Reads only the header/metadata. Throws on malformed input.
StreamInfo probe(const std::vector<uint8_t>& file_bytes);

// Reads the embedded picture, if any. The block is validated exactly
// as on decode (magic sniffing, mime match, 2 MiB cap); a malformed
// picture block throws instead of returning untrusted bytes.
std::optional<Picture> read_picture(const std::vector<uint8_t>& file_bytes);

// Incremental decoder for streaming playback: feed file bytes in any
// chunking, receive decoded frames as they complete. Frame CRCs are
// verified as frames decode; a frame record claiming a payload
// beyond the format cap (docs/FORMAT.md) is refused as soon as its
// 12-byte header arrives, so buffering is never sized by an
// untrusted length field. finish() verifies total length, seek
// table agreement and, when present, the whole-file PCM SHA-256.
// Throws on corruption; after a throw the decoder must not be reused.
class StreamDecoder {
  public:
    StreamDecoder();
    ~StreamDecoder();
    StreamDecoder(const StreamDecoder&) = delete;
    StreamDecoder& operator=(const StreamDecoder&) = delete;

    // Returns frames completed by this chunk (possibly none).
    std::vector<AudioBuffer> feed(const uint8_t* data, size_t size);
    // Header info; valid once header_ready() is true.
    bool header_ready() const;
    StreamInfo info() const;
    uint64_t samples_decoded() const;
    // Call at end of input: verifies nothing is truncated and the PCM
    // hash matches. Throws otherwise.
    void finish();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Incremental encoder for unknown-length input (live capture, pipes):
// feed planar chunks, receive header + frame records as frames fill.
// The header carries total_samples = 0 (unknown) and no PCM hash or
// seek table, since neither is knowable before the end; frame CRCs
// still protect every frame. finish() flushes the final partial frame.
// Each emitted frame is verified by decoding it before emission.
class StreamEncoder {
  public:
    StreamEncoder(uint32_t sample_rate, uint8_t channels, uint8_t bits_per_sample,
                  uint32_t channel_mask, const EncodeOptions& options = {});
    ~StreamEncoder();
    StreamEncoder(const StreamEncoder&) = delete;
    StreamEncoder& operator=(const StreamEncoder&) = delete;

    // planar[ch] must each hold sample_count samples. Returns bytes to
    // write (header on first call, then completed frame records).
    std::vector<uint8_t> feed(const std::vector<std::vector<int32_t>>& planar,
                              size_t sample_count);
    std::vector<uint8_t> finish();
    uint64_t samples_fed() const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// Canonical PCM byte layout used for hashing: interleaved, little-endian,
// signed, exactly bits_per_sample/8 bytes per sample (8-bit samples are
// stored signed in the hash even though WAV stores them unsigned).
std::vector<uint8_t> canonical_pcm_bytes(const AudioBuffer& audio);

} // namespace flitzsound
