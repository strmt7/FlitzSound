// FlitzSound - lossless sound compression and media player.
// Copyright (C) 2026 Stratos (strmt7)
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// I6 incumbent/candidate parity tool
// (docs/AI_CORPUS449_FREEZE.md sections 9.4, 9.11-9.16).
// Runs the core mode-3 loop via the R7 hook leaf-by-leaf from
// v2 dumps + per-split leaves artifacts; emits per-row
// (p_bundle, bit, leaf_id) and per-leaf exact payload bits.
// Class (A): authored inert/uncompiled in wave 37; it cannot
// link until the class-(L) hook implementation lands in
// core/src/codec.cpp in a RAM-safe slot. Authoring checks no
// I-item; smokes do (section 9.11). B1-B3 unchanged.
//
// Build: c++ -std=c++20 -O2 -Icore/include -DFLITZSOUND_AI449_BUILD_FLAGS='"-std=c++20 -O2"' tools/ai_incumbent_parity.cpp tools/ai449_candidate_stub.cpp core/src/codec.cpp -o ai_incumbent_parity
// The exact compile command is part of tool identity
// (section 9.12); the macro records only the flag tokens
// -std=c++20 -O2 (compiler/sources/-o are recorded via the
// invocation/binary identity, section 9.16).
//
// Grammar (section 9.14.1; unknown/duplicate singleton flag
// aborts; duplicate --split aborts, 9.15.1; no --flag=value,
// no positionals, values may not start with '-', 9.16):
//   ai_incumbent_parity --tables shipped|candidate
//     --submode 0|1 --expect-tables-sha256 <hex>
//     --dumps <dir> --split <train|validation|heldout>
//     [--split ...] --leaves <split>=<path> [--leaves ...]
//     [--sentinel <path>] --out-rows <path>
//     --out-leaves <path>
// Refusal order (9.16): build-flags macro, argv grammar,
// tables/submode/expect validation, sentinel, output
// existence -- all before opening any input. Writes no
// manifest/access entry, only its two write-once outputs
// (9.14.2). Stdout, printed only after both outputs commit:
// first line build_flags_json=<canonical JSON array>, then
// one empty_leaves line per selected split in argv order,
// nothing else (9.14.5, 9.15.2, 9.16). Exit 0 on success
// (stderr empty), 1 on any failure (one stderr line).
#ifndef FLITZSOUND_AI449_BUILD_FLAGS
#error "FLITZSOUND_AI449_BUILD_FLAGS must be set on the Build line"
#endif

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "ai449_dump.hpp"
#include "ai449_gate.hpp"
#include "flitzsound/mode3_hook.hpp"

namespace {

using namespace flitzsound;
using namespace flitzsound::ai449;

[[noreturn]] void fail(const std::string& what) {
    throw std::runtime_error(what);
}

struct Args {
    std::string tables;
    int submode = -1;
    std::string expect_sha;
    std::string dumps_dir;
    std::vector<std::string> splits; // argv order
    std::map<std::string, std::string> leaves; // split -> path
    std::string sentinel;
    bool has_sentinel = false;
    std::string out_rows;
    std::string out_leaves;
};

bool valid_split(const std::string& s) {
    return s == "train" || s == "validation" || s == "heldout";
}

Args parse_args(int argc, char** argv) {
    Args args;
    std::set<std::string> seen_singleton;
    auto singleton = [&](const std::string& flag, std::string& dst,
                         const std::string& value) {
        if (!seen_singleton.insert(flag).second)
            fail("duplicate flag: " + flag);
        dst = value;
    };
    for (int i = 1; i < argc; ++i) {
        const std::string flag = argv[i];
        if (flag.rfind("--", 0) != 0 || flag.find('=') !=
                                            std::string::npos)
            fail("bad argument: " + flag);
        if (i + 1 >= argc) fail("missing value for: " + flag);
        const std::string value = argv[++i];
        if (value.empty() || value[0] == '-')
            fail("bad value for: " + flag);
        if (flag == "--tables") {
            singleton(flag, args.tables, value);
        } else if (flag == "--submode") {
            std::string v;
            singleton(flag, v, value);
            if (v == "0") args.submode = 0;
            else if (v == "1") args.submode = 1;
            else fail("bad --submode: " + v);
        } else if (flag == "--expect-tables-sha256") {
            singleton(flag, args.expect_sha, value);
        } else if (flag == "--dumps") {
            singleton(flag, args.dumps_dir, value);
        } else if (flag == "--split") {
            if (!valid_split(value)) fail("bad --split: " + value);
            for (const std::string& s : args.splits)
                if (s == value) fail("duplicate --split: " + value);
            args.splits.push_back(value);
        } else if (flag == "--leaves") {
            const size_t eq = value.find('=');
            if (eq == std::string::npos || eq == 0 ||
                eq + 1 >= value.size())
                fail("bad --leaves: " + value);
            const std::string split = value.substr(0, eq);
            const std::string path = value.substr(eq + 1);
            if (!valid_split(split)) fail("bad --leaves split: " + split);
            if (path[0] == '-') fail("bad --leaves path: " + path);
            if (!args.leaves.emplace(split, path).second)
                fail("duplicate --leaves for split: " + split);
        } else if (flag == "--sentinel") {
            singleton(flag, args.sentinel, value);
            args.has_sentinel = true;
        } else if (flag == "--out-rows") {
            singleton(flag, args.out_rows, value);
        } else if (flag == "--out-leaves") {
            singleton(flag, args.out_leaves, value);
        } else {
            fail("unknown flag: " + flag);
        }
    }
    if (args.tables != "shipped" && args.tables != "candidate")
        fail("--tables shipped|candidate required");
    if (args.submode < 0) fail("--submode required");
    if (args.expect_sha.size() != 64)
        fail("--expect-tables-sha256 must be 64-char lowercase hex");
    for (char c : args.expect_sha) {
        const bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
        if (!ok)
            fail("--expect-tables-sha256 must be lowercase hex");
    }
    if (args.dumps_dir.empty()) fail("--dumps required");
    if (args.splits.empty()) fail("at least one --split required");
    if (args.out_rows.empty() || args.out_leaves.empty())
        fail("--out-rows and --out-leaves required");
    if (args.out_rows == args.out_leaves)
        fail("--out-rows and --out-leaves must differ");
    // Exactly one --leaves per --split, values match (9.14.1).
    if (args.leaves.size() != args.splits.size())
        fail("exactly one --leaves per --split required");
    bool heldout = false;
    for (const std::string& s : args.splits) {
        if (!args.leaves.count(s))
            fail("missing --leaves for split: " + s);
        if (s == "heldout") heldout = true;
    }
    // Sentinel required iff heldout, forbidden otherwise.
    if (heldout && !args.has_sentinel)
        fail("--sentinel required for heldout");
    if (!heldout && args.has_sentinel)
        fail("--sentinel forbidden without heldout");
    return args;
}

} // namespace

int main(int argc, char** argv) {
    try {
        // 1. Build-flags macro, before opening any input.
        const std::vector<std::string> flags =
            parse_build_flags(FLITZSOUND_AI449_BUILD_FLAGS);
        // 2. Argv grammar.
        const Args args = parse_args(argc, argv);
        // 3. Tables/submode/expect validation, before inputs.
        const Mode3TablesView view =
            args.tables == "shipped"
                ? shipped_mode3_tables_view()
                : ai449_candidate::kMode3TablesView;
        validate_mode3_tables_view(view, args.submode);
        if (view.identity != args.expect_sha)
            fail("tables identity != --expect-tables-sha256");
        // 4. Sentinel existence-only (guard verifies content).
        if (args.has_sentinel && !is_regular_file(args.sentinel))
            fail("sentinel is not an existing regular file");
        // 5. Output existence, before opening inputs.
        if (path_exists(args.out_rows))
            fail("output exists: " + args.out_rows);
        if (path_exists(args.out_leaves))
            fail("output exists: " + args.out_leaves);

        WriteOnceWriter rows_out(args.out_rows);
        WriteOnceWriter leaves_out(args.out_leaves);
        leaves_out.write(std::string("leaf_id,payload_bits\n"));

        std::vector<int64_t> empty_counts;
        // Splits in argv order; within a split, leaves-artifact
        // order (track ascending, ordinal ascending) (9.16).
        for (const std::string& split : args.splits) {
            const std::vector<LeavesRow> rows =
                load_leaves_artifact(split, args.leaves.at(split));
            int64_t empty_count = 0;
            size_t i = 0;
            while (i < rows.size()) {
                size_t j = i;
                while (j < rows.size() && rows[j].track == rows[i].track)
                    ++j;
                const std::vector<LeavesRow> track_rows(
                    rows.begin() + static_cast<long>(i),
                    rows.begin() + static_cast<long>(j));
                const DumpTrack tr = load_dump_track(
                    rows[i].track, split,
                    args.dumps_dir + "/" + rows[i].track + ".jsonl");
                empty_count += tr.empty_leaves;
                const std::vector<const DumpLeaf*> joined =
                    join_leaves(tr, track_rows);
                for (size_t k = 0; k < joined.size(); ++k) {
                    const DumpLeaf& lf = *joined[k];
                    const int64_t leaf_id = track_rows[k].leaf_id;
                    if (leaf_id > INT32_MAX)
                        fail("leaf_id exceeds u32 row field");
                    // Per-row output, probe-identical offsets:
                    // p_bundle u16 @0, bit u8 @2, pad u8=0 @3,
                    // leaf_id u32 @4 (section 9.11). Submode 1
                    // rows file stays empty (no observer).
                    Mode3BitObserver observer;
                    if (args.submode == 0) {
                        observer = [&](uint16_t p_bundle, int bit) {
                            uint8_t rec[8] = {};
                            std::memcpy(rec, &p_bundle, 2);
                            rec[2] = static_cast<uint8_t>(bit);
                            rec[3] = 0;
                            const uint32_t id =
                                static_cast<uint32_t>(leaf_id);
                            std::memcpy(rec + 4, &id, 4);
                            rows_out.write(rec, sizeof(rec));
                        };
                    }
                    const int64_t payload = mode3_hook_payload_bits(
                        view, args.submode, lf.coded_residuals,
                        leaf_cross_enabled(lf), leaf_cross(tr, lf),
                        leaf_cross_offset(lf), lf.meta, observer);
                    leaves_out.write(std::to_string(leaf_id) + "," +
                                     std::to_string(payload) + "\n");
                }
                i = j;
            }
            empty_counts.push_back(empty_count);
        }

        rows_out.commit();
        leaves_out.commit();

        // Stdout only after both outputs commit (9.16).
        std::printf("build_flags_json=%s\n",
                    canonical_json_string_array(flags).c_str());
        for (size_t s = 0; s < args.splits.size(); ++s)
            std::printf("empty_leaves split=%s count=%lld\n",
                        args.splits[s].c_str(),
                        static_cast<long long>(empty_counts[s]));
        return 0;
    } catch (const std::exception& e) {
        if (!WriteOnceWriter::partial_note().empty())
            std::fprintf(stderr, "error: %s (partial preserved: %s)\n",
                         e.what(),
                         WriteOnceWriter::partial_note().c_str());
        else
            std::fprintf(stderr, "error: %s\n", e.what());
        return 1;
    }
}
