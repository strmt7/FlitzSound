// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Shared residual-dump + leaves loader for the corpus-449
// tools (docs/AI_CORPUS449_FREEZE.md sections 9.11-9.16).
// Class (A): authored inert/uncompiled in wave 37; adopted by
// I6 first, then I1/I3 -- no third copy (section 9.11). Does
// NOT copy the extractor's silent empty-drop or stream==1
// cross rule (superseded, sections 9.11/9.13).
//
// Accepts exactly dump "version":2 (section 9.14.3); aborts on
// missing per-leaf decode_index/channels and on leaf/header
// channels mismatch. Cross source is the decode_index-0
// stream of the same frame; cross_enabled =
// (decode_index == 1 && channels == 2); sourcing keeps the
// core entropy_method < 0 skip (only entropy_method >= 0
// first-decoded records are sourced). Empty leaf = empty
// coded_residuals (section 9.15.5): excluded from leaves
// artifacts, counted, skipped by I6 before the hook call.
#pragma once

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "flitzsound/mode3_hook.hpp"

namespace flitzsound::ai449 {

[[noreturn]] inline void dump_fail(const std::string& what) {
    throw std::runtime_error("ai449 dump: " + what);
}

struct DumpLeaf {
    int64_t frame = 0;
    int stream = 0;
    int decode_index = 0;
    int channels = 0;
    int64_t segment_offset = 0;
    int64_t segment_len = 0;
    int warmup = 0;
    int entropy_method = -1;
    std::vector<int64_t> coded_residuals; // empty => empty leaf
    Mode3EntropyMeta meta;
    bool empty() const { return coded_residuals.empty(); }
    // planes = max_plane + 1, all-zero leaf => 1 (section 9.7).
    int planes() const {
        uint64_t max_z = 0;
        for (int64_t r : coded_residuals) {
            if (r == INT64_MIN) dump_fail("residual INT64_MIN");
            const uint64_t z = r >= 0
                ? static_cast<uint64_t>(r) * 2
                : static_cast<uint64_t>(-r) * 2 - 1;
            if (z > max_z) max_z = z;
        }
        int p = 0;
        while (max_z >>= 1) ++p;
        return p + 1;
    }
};

struct DumpTrack {
    std::string track; // file stem
    std::string split;
    int channels = 0;
    std::vector<DumpLeaf> leaves; // dump file order, incl. empty
    int64_t empty_leaves = 0;
    // Per-frame cross source (decode_index 0, entropy_method
    // >= 0), frame-length zigzag + known mask.
    std::map<int64_t, std::vector<uint64_t>> cross_z;
    std::map<int64_t, std::vector<char>> cross_known;
};

struct LeavesRow {
    int64_t leaf_id = 0;
    std::string track;
    std::string split;
    int stream = 0;
    int64_t n = 0;
    int64_t planes = 0;
    int64_t other_ubits = 0;
    int64_t plain_ubits = 0;
    int64_t enh_ubits = 0;
    int64_t current_ubits = 0;
};

namespace detail {

// Count occurrences of "\"key\":" -- required fields must
// occur exactly once (duplicate keys abort, section 9.16).
inline size_t key_count(const std::string& line, const char* key) {
    const std::string pat = std::string("\"") + key + "\":";
    size_t count = 0, pos = 0;
    while ((pos = line.find(pat, pos)) != std::string::npos) {
        ++count;
        pos += pat.size();
    }
    return count;
}

inline int64_t required_int(const std::string& line, const char* key,
                            const std::string& ctx) {
    if (key_count(line, key) != 1)
        dump_fail(ctx + ": field missing/duplicate: " + key);
    const std::string pat = std::string("\"") + key + "\":";
    const char* s = line.c_str() + line.find(pat) + pat.size();
    char* end = nullptr;
    const long long v = std::strtoll(s, &end, 10);
    if (end == s) dump_fail(ctx + ": field not an integer: " + key);
    if (*end != ',' && *end != '}' && *end != ']')
        dump_fail(ctx + ": field not an integer: " + key);
    return v;
}

inline bool required_bool_in(const std::string& sub, const char* key,
                             const std::string& ctx) {
    const std::string pat = std::string("\"") + key + "\":";
    const size_t p = sub.find(pat);
    if (p == std::string::npos)
        dump_fail(ctx + ": field missing: " + key);
    const size_t v = p + pat.size();
    if (sub.compare(v, 4, "true") == 0) return true;
    if (sub.compare(v, 5, "false") == 0) return false;
    dump_fail(ctx + ": field not a boolean: " + key);
}

inline std::vector<int64_t> required_int_array(
    const std::string& line, const char* key, const std::string& ctx) {
    if (key_count(line, key) != 1)
        dump_fail(ctx + ": field missing/duplicate: " + key);
    const std::string pat = std::string("\"") + key + "\":[";
    const size_t p = line.find(pat);
    if (p == std::string::npos)
        dump_fail(ctx + ": field not an array: " + key);
    const char* s = line.c_str() + p + pat.size();
    std::vector<int64_t> out;
    if (*s == ']') return out;
    while (true) {
        char* end = nullptr;
        const long long v = std::strtoll(s, &end, 10);
        if (end == s) dump_fail(ctx + ": bad array element: " + key);
        out.push_back(v);
        s = end;
        if (*s == ',') { ++s; continue; }
        if (*s == ']') break;
        dump_fail(ctx + ": bad array terminator: " + key);
    }
    return out;
}

inline int checked_int(int64_t v, int64_t lo, int64_t hi,
                       const char* key, const std::string& ctx) {
    if (v < lo || v > hi)
        dump_fail(ctx + ": field out of range: " + key);
    return static_cast<int>(v);
}

} // namespace detail

// Load one track's v2 residual dump, preserving file order,
// and build per-frame cross sources. track = file stem.
inline DumpTrack load_dump_track(const std::string& track,
                                 const std::string& split,
                                 const std::string& path) {
    using namespace detail;
    std::ifstream in(path, std::ios::binary);
    if (!in) dump_fail("cannot open dump: " + path);
    DumpTrack tr;
    tr.track = track;
    tr.split = split;
    std::string line;
    if (!std::getline(in, line)) dump_fail("empty dump: " + path);
    const std::string hctx = path + " header";
    if (line.find("\"type\":\"header\"") == std::string::npos ||
        line.find("\"format\":\"flitzsound-residual-dump\"") ==
            std::string::npos)
        dump_fail(hctx + ": not a residual-dump header");
    if (required_int(line, "version", hctx) != 2)
        dump_fail(hctx + ": version is not 2");
    tr.channels = checked_int(required_int(line, "channels", hctx),
                              1, 2, "channels", hctx);
    // Header fields required by the v2 schema (NEURAL.md v1
    // fields; total_samples may be null and is not read).
    (void)required_int(line, "sample_rate", hctx);
    (void)required_int(line, "bits_per_sample", hctx);
    (void)required_int(line, "effort", hctx);
    (void)required_int(line, "frame_samples", hctx);

    int64_t lineno = 1;
    while (std::getline(in, line)) {
        ++lineno;
        if (line.empty()) dump_fail(path + ": blank line");
        const std::string ctx =
            path + ":" + std::to_string(lineno);
        if (line.find("\"type\":\"leaf\"") == std::string::npos)
            dump_fail(ctx + ": not a leaf record");
        DumpLeaf lf;
        lf.frame = required_int(line, "frame", ctx);
        lf.stream = checked_int(required_int(line, "stream", ctx),
                                0, tr.channels - 1, "stream", ctx);
        lf.decode_index = checked_int(
            required_int(line, "decode_index", ctx), 0,
            tr.channels - 1, "decode_index", ctx);
        lf.channels = checked_int(
            required_int(line, "channels", ctx), 1, 2, "channels",
            ctx);
        if (lf.channels != tr.channels)
            dump_fail(ctx + ": leaf/header channels mismatch");
        lf.segment_offset = required_int(line, "segment_offset", ctx);
        lf.segment_len = required_int(line, "segment_len", ctx);
        if (lf.frame < 0 || lf.segment_offset < 0 ||
            lf.segment_len < 0)
            dump_fail(ctx + ": negative frame/segment field");
        const int depth = checked_int(
            required_int(line, "depth", ctx), 0, 1 << 20, "depth",
            ctx);
        lf.warmup = checked_int(required_int(line, "warmup", ctx),
                                0, 1 << 30, "warmup", ctx);
        lf.entropy_method = checked_int(
            required_int(line, "entropy_method", ctx), -1, 1 << 20,
            "entropy_method", ctx);
        (void)required_int(line, "frame_offset", ctx);
        (void)required_int(line, "generalized_k", ctx);
        (void)required_int(line, "entropy_mode", ctx);
        const auto warmup_values =
            required_int_array(line, "warmup_values", ctx);
        if (static_cast<int64_t>(warmup_values.size()) != lf.warmup)
            dump_fail(ctx + ": warmup_values size != warmup");
        (void)required_int_array(line, "primary_residuals", ctx);
        lf.coded_residuals =
            required_int_array(line, "coded_residuals", ctx);
        if (!lf.empty() &&
            lf.segment_len !=
                lf.warmup +
                    static_cast<int64_t>(lf.coded_residuals.size()))
            dump_fail(ctx + ": segment_len != warmup + coded");
        if (lf.segment_len < lf.warmup)
            dump_fail(ctx + ": segment_len < warmup");

        // Entropy metadata, same reconstruction as the
        // extractor (section 9.4), incl. NLMS gating of
        // order/stage2/signsign on the first stage.
        Mode3EntropyMeta meta;
        meta.stream = lf.stream;
        meta.stream_bits = checked_int(
            required_int(line, "stream_bits", ctx), 1, 64,
            "stream_bits", ctx);
        meta.wasted = checked_int(
            required_int(line, "wasted_bits", ctx), 0, 63,
            "wasted_bits", ctx);
        meta.decorr = checked_int(
            required_int(line, "decorrelation_mode", ctx), 0,
            1 << 20, "decorrelation_mode", ctx);
        meta.depth = depth;
        meta.pred_kind = checked_int(
            required_int(line, "predictor_kind", ctx), 0, 1 << 20,
            "predictor_kind", ctx);
        const size_t np = line.find("\"nlms\":{");
        if (np == std::string::npos) dump_fail(ctx + ": nlms missing");
        // Predictor "order" precedes the nlms object, whose own
        // "order" key would make a whole-line count duplicate.
        meta.order = checked_int(
            required_int(line.substr(0, np), "order", ctx), 0,
            1 << 20, "order", ctx);
        const std::string sub = line.substr(np, 320);
        meta.nlms = required_bool_in(sub, "enabled", ctx);
        meta.nlms_order =
            meta.nlms
                ? checked_int(required_int(sub, "order", ctx), 0,
                              1 << 20, "nlms order", ctx)
                : 0;
        meta.stage2 =
            meta.nlms && required_bool_in(sub, "stage2_enabled", ctx);
        meta.signsign = meta.nlms &&
                        required_bool_in(sub, "signsign_enabled", ctx);
        lf.meta = meta;

        if (lf.empty()) ++tr.empty_leaves;
        tr.leaves.push_back(std::move(lf));
    }
    if (in.bad()) dump_fail("dump read failed: " + path);

    // Cross sources: decode_index-0 leaves of the same frame,
    // entropy_method >= 0 only (sections 9.11/9.13). Duplicate
    // known index with a different value aborts (9.16); same
    // value is accepted.
    for (const DumpLeaf& lf : tr.leaves) {
        if (lf.decode_index != 0 || lf.entropy_method < 0 ||
            lf.empty())
            continue;
        auto& zv = tr.cross_z[lf.frame];
        auto& kv = tr.cross_known[lf.frame];
        const size_t need = static_cast<size_t>(lf.segment_offset) +
                            static_cast<size_t>(lf.warmup) +
                            lf.coded_residuals.size();
        if (zv.size() < need) {
            zv.resize(need, 0);
            kv.resize(need, 0);
        }
        for (size_t i = 0; i < lf.coded_residuals.size(); ++i) {
            const size_t idx = static_cast<size_t>(lf.segment_offset) +
                               static_cast<size_t>(lf.warmup) + i;
            const int64_t r = lf.coded_residuals[i];
            if (r == INT64_MIN) dump_fail("cross residual INT64_MIN");
            const uint64_t z = r >= 0
                ? static_cast<uint64_t>(r) * 2
                : static_cast<uint64_t>(-r) * 2 - 1;
            if (kv[idx] && zv[idx] != z)
                dump_fail("conflicting cross source value");
            zv[idx] = z;
            kv[idx] = 1;
        }
    }
    return tr;
}

// Cross input for one leaf: explicit enablement distinct from
// known-mask presence (section 9.12). A frame with no source
// leaves yields empty spans with cross_enabled still true;
// the hook bounds-checks every read (unknown outside).
inline bool leaf_cross_enabled(const DumpLeaf& lf) {
    return lf.decode_index == 1 && lf.channels == 2;
}

inline Mode3CrossResiduals leaf_cross(const DumpTrack& tr,
                                      const DumpLeaf& lf) {
    Mode3CrossResiduals cross;
    const auto it = tr.cross_z.find(lf.frame);
    if (it != tr.cross_z.end()) {
        cross.z = it->second;
        cross.known = tr.cross_known.at(lf.frame);
    }
    return cross;
}

inline size_t leaf_cross_offset(const DumpLeaf& lf) {
    // segment_offset + warmup (section 9.4).
    return static_cast<size_t>(lf.segment_offset) +
           static_cast<size_t>(lf.warmup);
}

// Leaves artifact (per-split, section 9.12; schema section
// 9.3). Grammar pinned section 9.16: exact header line, LF
// rows, no quoting (track stems with comma/quote abort),
// exactly 10 columns, strict integers, leaf_id trusted from
// the column (not recomputed), unique; rows grouped by track
// in ascending track order (section 9.8 order), split column
// must match the artifact's split.
inline std::vector<LeavesRow> load_leaves_artifact(
    const std::string& split, const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) dump_fail("cannot open leaves artifact: " + path);
    std::string line;
    if (!std::getline(in, line))
        dump_fail("empty leaves artifact: " + path);
    if (line != "leaf_id,track,split,stream,n,planes,other_ubits,"
                "plain_ubits,enh_ubits,current_ubits")
        dump_fail("leaves header mismatch: " + path);
    std::vector<LeavesRow> rows;
    std::set<int64_t> seen_ids;
    std::string prev_track;
    while (std::getline(in, line)) {
        if (line.empty()) dump_fail("blank leaves row: " + path);
        std::vector<std::string> cols;
        size_t start = 0;
        while (true) {
            const size_t comma = line.find(',', start);
            if (comma == std::string::npos) {
                cols.push_back(line.substr(start));
                break;
            }
            cols.push_back(line.substr(start, comma - start));
            start = comma + 1;
        }
        if (cols.size() != 10)
            dump_fail("leaves row column count: " + path);
        auto parse = [&](const std::string& s, const char* name) {
            if (s.empty()) dump_fail(std::string("leaves empty ") + name);
            char* end = nullptr;
            const long long v = std::strtoll(s.c_str(), &end, 10);
            if (end == s.c_str() || *end != '\0')
                dump_fail(std::string("leaves bad integer ") + name);
            return static_cast<int64_t>(v);
        };
        LeavesRow row;
        row.leaf_id = parse(cols[0], "leaf_id");
        row.track = cols[1];
        row.split = cols[2];
        row.stream = static_cast<int>(parse(cols[3], "stream"));
        row.n = parse(cols[4], "n");
        row.planes = parse(cols[5], "planes");
        row.other_ubits = parse(cols[6], "other_ubits");
        row.plain_ubits = parse(cols[7], "plain_ubits");
        row.enh_ubits = parse(cols[8], "enh_ubits");
        row.current_ubits = parse(cols[9], "current_ubits");
        if (row.leaf_id <= 0 || !seen_ids.insert(row.leaf_id).second)
            dump_fail("leaves leaf_id not positive/unique: " + path);
        if (row.track.empty() ||
            row.track.find_first_of("\"/\\") != std::string::npos ||
            row.track == "." || row.track == "..")
            dump_fail("leaves bad track stem: " + path);
        if (row.split != split)
            dump_fail("leaves split mismatch: " + path);
        if (row.stream < 0 || row.n <= 0 || row.planes <= 0 ||
            row.other_ubits < 0 || row.plain_ubits < 0 ||
            row.enh_ubits < 0 || row.current_ubits < 0)
            dump_fail("leaves field out of range: " + path);
        if (!prev_track.empty() && row.track < prev_track)
            dump_fail("leaves tracks not ascending/grouped: " + path);
        prev_track = row.track;
        rows.push_back(std::move(row));
    }
    if (in.bad()) dump_fail("leaves read failed: " + path);
    return rows;
}

// Join leaves rows to dump leaves: ordinal is dump order per
// track among non-empty leaves; validates (track, split,
// stream, n, planes) per ordinal, aborts on mismatch
// (section 9.12). Returns pointers into tr.leaves in row
// order; every non-empty dump leaf must be joined exactly
// once and every row must join.
inline std::vector<const DumpLeaf*> join_leaves(
    const DumpTrack& tr, const std::vector<LeavesRow>& rows) {
    std::vector<const DumpLeaf*> nonempty;
    for (const DumpLeaf& lf : tr.leaves)
        if (!lf.empty()) nonempty.push_back(&lf);
    if (rows.size() != nonempty.size())
        dump_fail("leaves/dump non-empty count mismatch: " + tr.track);
    for (size_t i = 0; i < rows.size(); ++i) {
        const LeavesRow& row = rows[i];
        const DumpLeaf& lf = *nonempty[i];
        if (row.track != tr.track || row.split != tr.split ||
            row.stream != lf.stream ||
            row.n != static_cast<int64_t>(lf.coded_residuals.size()) ||
            row.planes != lf.planes())
            dump_fail("leaves/dump ordinal mismatch: " + tr.track);
    }
    return nonempty;
}

} // namespace flitzsound::ai449
