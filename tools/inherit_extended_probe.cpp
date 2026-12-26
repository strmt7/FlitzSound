// Wave-11: inheritance extended probe (implement-ready preparation).
//
// Implements wave10-inherit/EXTENSION_SPEC.md variant B (the gate
// variant) as a standalone successor to
// tools/brainstorm2_wave6_c1c12_probe.cpp. Written under RAM
// pressure: NOT compiled or run on real dumps yet. First use must
// be the --max-tracks 3 calibration in REPORT.md (wave11-inherit).
//
// What it decides, per scored usable kind-3 leaf, exact bits for:
//   base     own coefficients, current cascade (like-for-like fix:
//            dump coded_residuals are NOT scored; base primary
//            residuals pass through apply_nlms_encode + current
//            write_residuals exactly as variants do)
//   inherit  shipped form 0: previous LPC-bearing leaf (kinds
//            3/4/5/7) in same stream, age 1 in the ring below
//   codebook proposed form 2: ring entry at age 2..32, header
//            11 + ue(age-2) pre-NLMS bits (kind 3b + order-0
//            escape 6b + form u2, then ue(age-2), then the leaf's
//            own NLMS syntax unchanged, as shipped run_inherit
//            keeps the incumbent cascade)
// Frame scope (ring reset per frame per stream, seek-safe) and
// track scope (ring never reset, bound form, breaks seek) are
// scored separately. Gate quantity, frame scope:
//
//   incremental = sum[ min(base,inherit)
//                      - min(base,inherit,codebook) ]
//   gate        = incremental / sum(base over ALL scored usable
//                 leaves) >= 0.03%
//
// Denominator is all scored usable kind-3 leaves including
// inapplicable ones, not whole-file bits; a pass only authorises
// the whole-file 20 s-excerpt trial, never a build claim.
//
// Ring: per stream, cap 32, mirroring shipped prev_lpc state
// (codec.cpp: last_lpc_spec updated by kinds 3/4/5/7 only; a
// non-LPC leaf does not clear it). After a leaf is processed it
// is pushed iff kind in {3,4,5,7} && coeffs.size() == order &&
// order >= 1, regardless of usable/scored/stride. Age = distance
// from newest ring entry (1 = newest). Any order/shift eligible.
// Leaves are processed in (frame, stream, segment_offset) order:
// per-stream ring contents are identical to dump order whenever
// dump order is offset order within each (frame, stream), and
// shipped decode order within a stream is offset order. Dump
// order violations are counted and reported, not assumed away.
//
// Candidate scoring: age-2..32 entries deduped by
// (order, shift, coeffs) keeping smallest age, ranked by
// shift-normalised coefficient distance, top-K (default 3)
// exact-scored, min bits wins. Screening makes codebook gain a
// lower bound; if the gate fails within 0.01 pp, rerun --topk 8
// before killing the lane. Per-leaf cache keyed by
// (order, shift, coeffs) stores warmup+entropy payload bits; the
// header ue term is added outside the cache, so frame/track and
// inherit/codebook overlaps cost one entropy scoring each.
//
// Memory: splits are parsed first and non-eval dumps are skipped
// BEFORE opening them (load pre-filter). Each thread loads one
// track, prepares, processes, and frees it; peak is bounded by
// threads x largest single track, not the corpus. Threads are
// hard-capped at 2 in code regardless of OMP_NUM_THREADS.
// primary/coded/warmup_values and non-scored x are freed after
// prepare; stream-0 cross residuals are freed per frame.
//
// Variant A (old probe same-order/shift history, not decodable as
// charged) and the delta/trajectory variants are intentionally
// not implemented here; --inherit-only is accepted for command
// compatibility and is the only mode. --variant-a is refused
// loudly rather than silently ignored.
//
// Build (when RAM recovers; from repo root):
//   g++ -O3 -fopenmp -std=c++20 -I core/include \
//     tools/inherit_extended_probe.cpp \
//     -o /tmp/inherit_extended_probe
// (The include below resolves to ../core/src/codec.cpp.)
// Usage:
//   inherit_extended_probe <splits.json> <dumpdir> [split]
//       [stride] [out.jsonl] [--inherit-only] [--max-tracks N]
//       [--topk K]
// Gate run (dumps_all held-out, stride 1; see REPORT.md):
//   OMP_NUM_THREADS=2 /tmp/inherit_extended_probe \
//     wave6-ai/data/splits_tv.json wave6-ai/data/dumps_all \
//     heldout 1 wave11-inherit/per_leaf.jsonl --inherit-only

#if __has_include("../FlitzSound/core/src/codec.cpp")
#include "../FlitzSound/core/src/codec.cpp"
#elif __has_include("../core/src/codec.cpp")
#include "../core/src/codec.cpp"
#else
#error "codec.cpp not found relative to this file"
#endif

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#ifdef _OPENMP
#include <omp.h>
#endif

using namespace flitzsound;

namespace {

constexpr size_t kRingCap = 32;
constexpr int kMinAge = 2;
constexpr int kMaxAge = 32;

int g_stride = 1;
int g_topk = 3;

struct Leaf {
    int frame = 0, stream = 0, decorr = 0, kind = 0, order = 0;
    int shift = 12, stream_bits = 16, wasted = 0, depth = 0;
    size_t seg_off = 0, seg_len = 0, warmup = 0;
    size_t dump_index = 0;
    int64_t frame_samples = 0;         // max seg_off+seg_len in frame
    int64_t header_frame_samples = 0;  // dump header frame_samples
    std::vector<int32_t> coeffs;
    std::vector<int64_t> warmup_values, primary, coded;
    PredictorSpec spec;
    std::vector<int64_t> x;  // prefix history + reconstructed segment
    size_t hist = 0;         // prefix samples before segment in x
    size_t n_primary = 0;
    int64_t base_bits = INT64_MAX;
    bool usable = false;
    bool scored = false;
};

struct Track {
    std::string name, performer, split;
    int64_t header_frame_samples = 0;
    int64_t header_version = -1;
    std::vector<Leaf> leaves;
    std::map<int, CrossResiduals> cross0;
};

// ---- dump parsing (same field extraction as the wave-6 probe) ----
// Field order in residual_dump_line (codec.cpp) puts leaf "order"
// before the nested nlms "order", and "frame" is matched with its
// colon so "frame_offset" cannot match. Verify before trusting if
// the dump writer's field order ever changes.

int64_t get_int(const std::string& s, const char* key,
                int64_t dflt = 0) {
    std::string pat = std::string("\"") + key + "\":";
    size_t p = s.find(pat);
    if (p == std::string::npos) return dflt;
    return std::stoll(s.substr(p + pat.size()));
}

int64_t get_int_after(const std::string& s, const char* key,
                      size_t from) {
    size_t p = s.find(key, from);
    if (p == std::string::npos) return 0;
    p += std::strlen(key);
    bool neg = false;
    if (p < s.size() && s[p] == '-') { neg = true; ++p; }
    int64_t v = 0;
    while (p < s.size() && std::isdigit((unsigned char)s[p]))
        v = v * 10 + (s[p++] - '0');
    return neg ? -v : v;
}

std::vector<int64_t> get_array(const std::string& s, const char* key) {
    std::vector<int64_t> out;
    std::string pat = std::string("\"") + key + "\":[";
    size_t p = s.find(pat);
    if (p == std::string::npos) return out;
    p += pat.size();
    size_t e = s.find(']', p);
    if (e == std::string::npos) return out;
    const char* cur = s.c_str() + p;
    const char* end = s.c_str() + e;
    while (cur < end) {
        char* nxt = nullptr;
        long long v = std::strtoll(cur, &nxt, 10);
        if (nxt == cur) break;
        out.push_back(v);
        cur = nxt;
        while (cur < end && (*cur == ',' || *cur == ' ')) ++cur;
    }
    return out;
}

struct SplitEntry {
    std::string base;       // track base name, no extension
    std::string performer;
    std::string split;
};

// Parse splits.json (same shape as the wave-6 probe expects:
// "<base>.flac": {"performer": "...", "split": "..."}).
std::map<std::string, SplitEntry> load_splits(
    const std::string& splits_path) {
    std::ifstream sf(splits_path);
    std::string sj((std::istreambuf_iterator<char>(sf)),
                   std::istreambuf_iterator<char>());
    std::map<std::string, SplitEntry> info;
    size_t pos = 0;
    while (true) {
        size_t q = sj.find(".flac\"", pos);
        if (q == std::string::npos) break;
        size_t f0 = sj.rfind('"', q - 1) + 1;
        std::string base = sj.substr(f0, q - f0);
        size_t pp = sj.find("\"performer\": \"", q);
        size_t sp = sj.find("\"split\": \"", q);
        if (pp == std::string::npos || sp == std::string::npos) break;
        size_t p0 = pp + 14, p1 = sj.find('"', p0);
        size_t s0 = sp + 10, s1 = sj.find('"', s0);
        info[base] = SplitEntry{base, sj.substr(p0, p1 - p0),
                                sj.substr(s0, s1 - s0)};
        pos = s1;
    }
    return info;
}

// Load one track's dump. Caller has already applied the split
// pre-filter, so non-eval dumps are never opened.
Track load_track(const SplitEntry& entry, const std::string& path) {
    Track tr;
    tr.name = entry.base;
    tr.performer = entry.performer;
    tr.split = entry.split;
    std::ifstream fh(path);
    std::string line;
    std::map<int, size_t> frame_len;
    size_t dump_index = 0;
    while (std::getline(fh, line)) {
        if (line.find("\"type\":\"header\"") != std::string::npos) {
            tr.header_version = get_int(line, "version", -1);
            tr.header_frame_samples =
                get_int(line, "frame_samples", 0);
            continue;
        }
        if (line.find("\"type\":\"leaf\"") == std::string::npos)
            continue;
        Leaf lf;
        lf.dump_index = dump_index++;
        lf.header_frame_samples = tr.header_frame_samples;
        lf.frame = static_cast<int>(get_int(line, "frame"));
        lf.stream = static_cast<int>(get_int(line, "stream"));
        lf.decorr =
            static_cast<int>(get_int(line, "decorrelation_mode"));
        lf.kind = static_cast<int>(get_int(line, "predictor_kind"));
        lf.order = static_cast<int>(get_int(line, "order"));
        lf.shift = static_cast<int>(get_int(line, "shift", 12));
        lf.stream_bits =
            static_cast<int>(get_int(line, "stream_bits", 16));
        lf.wasted = static_cast<int>(get_int(line, "wasted_bits"));
        lf.depth = static_cast<int>(get_int(line, "depth"));
        lf.seg_off =
            static_cast<size_t>(get_int(line, "segment_offset"));
        lf.seg_len =
            static_cast<size_t>(get_int(line, "segment_len"));
        lf.warmup = static_cast<size_t>(get_int(line, "warmup"));
        for (int64_t c : get_array(line, "coeffs"))
            lf.coeffs.push_back(static_cast<int32_t>(c));
        lf.warmup_values = get_array(line, "warmup_values");
        lf.primary = get_array(line, "primary_residuals");
        lf.coded = get_array(line, "coded_residuals");
        // cross_coeffs / pitch_* are not loaded: ring entries need
        // only order/shift/coeffs, and kind-4/5/7 segments are not
        // reconstructed (they leave holes; see prepare_frame).
        // entropy_method / entropy_mode are not loaded: scoring
        // re-derives the entropy incumbent exactly.
        size_t np = line.find("\"nlms\":{");
        PredictorSpec spec;
        spec.kind = lf.kind;
        spec.order = lf.order;
        spec.shift = lf.shift;
        spec.coeffs = lf.coeffs;
        if (np != std::string::npos) {
            spec.use_nlms =
                line.find("\"enabled\":true", np) != std::string::npos;
            spec.nlms_order = static_cast<int>(
                get_int_after(line, "\"order\":", np));
            spec.nlms_mu_q14 = static_cast<int>(
                get_int_after(line, "\"mu_q14\":", np));
            spec.use_nlms2 = line.find("\"stage2_enabled\":true",
                                       np) != std::string::npos;
            spec.nlms2_order = static_cast<int>(
                get_int_after(line, "\"stage2_order\":", np));
            spec.nlms2_mu_q14 = static_cast<int>(
                get_int_after(line, "\"stage2_mu_q14\":", np));
            spec.use_signsign =
                line.find("\"signsign_enabled\":true", np) !=
                std::string::npos;
            spec.signsig_order = static_cast<int>(
                get_int_after(line, "\"signsign_order\":", np));
            spec.signsig_step = static_cast<int>(
                get_int_after(line, "\"signsign_step\":", np));
            // Dump writer emits signsign_mode; the wave-6 probe
            // ignored it. Absent in older dumps -> 0.
            spec.signsig_mode = static_cast<int>(
                get_int_after(line, "\"signsign_mode\":", np));
        }
        lf.spec = spec;
        frame_len[lf.frame] =
            std::max(frame_len[lf.frame], lf.seg_off + lf.seg_len);
        tr.leaves.push_back(std::move(lf));
    }
    for (auto& lf : tr.leaves)
        lf.frame_samples =
            static_cast<int64_t>(frame_len[lf.frame]);
    for (auto& [fr, len] : frame_len) tr.cross0[fr].resize(len);
    for (auto& lf : tr.leaves) {
        // Kind-0/1 leaves store no cross residuals, matching
        // shipped entropy_method < 0 skipping.
        if (lf.stream != 0 || lf.kind < 2) continue;
        for (size_t i = 0; i < lf.coded.size(); ++i)
            tr.cross0[lf.frame].store(lf.seg_off + lf.warmup + i,
                                      lf.coded[i]);
    }
    return tr;
}

// ---- bit accounting ----

size_t se_bits_i64(int64_t v) {
    const uint64_t mapped =
        v <= 0 ? static_cast<uint64_t>(-v) * 2
               : static_cast<uint64_t>(v) * 2 - 1;
    return ue_bits(mapped);
}

// Shipped spec header bits (write_leaf, kind 3 own coeffs),
// excluding warmup values and entropy payload:
// 3 (kind) + 6 (order) + 5 (shift) + coeff se bits + NLMS syntax.
int64_t header_bits(const Leaf& lf) {
    int64_t bits = 3 + 6 + 5;
    for (int32_t q : lf.coeffs)
        bits += static_cast<int64_t>(se_bits_i64(q));
    const PredictorSpec& s = lf.spec;
    bits += 1;  // use_nlms
    if (s.use_nlms) {
        bits += nlms_stage_header_bits(s.nlms_mu_q14);
        bits += 1;  // use_nlms2
        if (s.use_nlms2)
            bits += nlms_stage_header_bits(s.nlms2_mu_q14);
        bits += 1;  // use_signsign
        if (s.use_signsign) bits += 6;  // order code + step code
    }
    return bits;
}

int64_t coeff_bits(const std::vector<int32_t>& coeffs) {
    int64_t bits = 0;
    for (int32_t q : coeffs)
        bits += static_cast<int64_t>(se_bits_i64(q));
    return bits;
}

EntropyMeta meta_of(const Leaf& lf, int meta_order) {
    EntropyMeta m;
    m.stream = lf.stream;
    m.stream_bits = lf.stream_bits;
    m.wasted = lf.wasted;
    m.decorr = lf.decorr;
    m.depth = lf.depth;
    m.pred_kind = lf.kind;  // 3 for base and both variants
    m.order = meta_order;
    m.nlms = lf.spec.use_nlms;
    m.nlms_order = lf.spec.use_nlms ? lf.spec.nlms_order : 0;
    m.stage2 = lf.spec.use_nlms && lf.spec.use_nlms2;
    m.signsign = lf.spec.use_nlms && lf.spec.use_signsign;
    return m;
}

int64_t entropy_bits(const Track& tr, const Leaf& lf,
                     const std::vector<int64_t>& coded,
                     int meta_order, size_t warm) {
    BitWriter w;
    const CrossResiduals* cross = nullptr;
    size_t off = lf.seg_off + warm;
    if (lf.stream == 1) {
        auto it = tr.cross0.find(lf.frame);
        if (it != tr.cross0.end()) cross = &it->second;
    }
    // Stream-1 leaves condition on the original stream-0 dump
    // cross residuals; stream-0 variants ignore knock-on to
    // stream-1 cross context (stated caveat, as in wave 6).
    write_residuals(w, coded, true, cross, off,
                    meta_of(lf, meta_order),
                    /*entropy_effort=*/5, /*try_bundled=*/true);
    return static_cast<int64_t>(w.bit_count());
}

std::vector<int64_t> primary_const(
    const Leaf& lf, const std::vector<int32_t>& coeffs) {
    PredictorSpec spec = lf.spec;
    spec.coeffs = coeffs;
    std::vector<int64_t> out(lf.primary.size());
    for (size_t i = 0; i < out.size(); ++i) {
        const size_t pos = lf.hist + lf.warmup + i;
        out[i] = lf.x[pos] - lpc_predict(lf.x, pos, spec);
    }
    return out;
}

// Residuals for segment positions [warm, seg_len) under a
// candidate spec (candidate order may imply a different warmup
// than the dumped leaf at frame starts). lf.x prefix hist =
// min(64, seg_off) >= kMaxLpcOrder, and warm >= order - seg_off
// when seg_off < order, so prediction history stays inside lf.x.
std::vector<int64_t> primary_cand(const Leaf& lf,
                                  const PredictorSpec& spec,
                                  size_t warm) {
    std::vector<int64_t> out;
    out.reserve(lf.seg_len - warm);
    for (size_t i = warm; i < lf.seg_len; ++i) {
        size_t pos = lf.hist + i;
        out.push_back(lf.x[pos] - lpc_predict(lf.x, pos, spec));
    }
    return out;
}

// ---- aggregates / results ----

struct UnionAgg {
    int64_t denom = 0;   // sum base, ALL scored usable leaves
    int64_t form0 = 0;   // sum min(base, inherit)
    int64_t uni = 0;     // sum min(base, inherit, codebook)
    int64_t leaves = 0;
    int64_t inherit_applicable = 0;
    int64_t codebook_applicable = 0;
    int64_t codebook_admitted = 0;   // codebook < min(base, inherit)
    int64_t codebook_wins_base = 0;  // codebook < base
    int64_t age_hist[kMaxAge - kMinAge + 1] = {};       // admitted
    int64_t best_age_hist[kMaxAge - kMinAge + 1] = {};  // argmin

    void add(int64_t base, std::optional<int64_t> inherit,
              std::optional<int64_t> codebook,
              std::optional<int> codebook_age) {
        int64_t form0_leaf = base;
        if (inherit) {
            form0_leaf = std::min(base, *inherit);
            inherit_applicable++;
        }
        int64_t union_leaf = form0_leaf;
        if (codebook) {
            union_leaf = std::min(form0_leaf, *codebook);
            codebook_applicable++;
            if (*codebook < base) codebook_wins_base++;
            if (codebook_age && *codebook_age >= kMinAge &&
                *codebook_age <= kMaxAge) {
                best_age_hist[*codebook_age - kMinAge]++;
                if (*codebook < form0_leaf) {
                    codebook_admitted++;
                    age_hist[*codebook_age - kMinAge]++;
                }
            }
        }
        denom += base;
        form0 += form0_leaf;
        uni += union_leaf;
        leaves++;
    }
    void merge(const UnionAgg& o) {
        denom += o.denom; form0 += o.form0; uni += o.uni;
        leaves += o.leaves;
        inherit_applicable += o.inherit_applicable;
        codebook_applicable += o.codebook_applicable;
        codebook_admitted += o.codebook_admitted;
        codebook_wins_base += o.codebook_wins_base;
        for (int i = 0; i < kMaxAge - kMinAge + 1; ++i) {
            age_hist[i] += o.age_hist[i];
            best_age_hist[i] += o.best_age_hist[i];
        }
    }
    int64_t incremental() const { return form0 - uni; }
};

struct Row {
    std::string track;
    int frame = 0, stream = 0;
    size_t seg_off = 0, seg_len = 0;
    int64_t frame_samples = 0, header_frame_samples = 0;
    int order = 0, shift = 0;
    size_t n_primary = 0;
    int64_t base_bits = 0;
    std::optional<int64_t> inherit_frame, codebook_frame;
    std::optional<int> codebook_frame_age;
    std::optional<int64_t> inherit_track, codebook_track;
    std::optional<int> codebook_track_age;
    int64_t union_frame = 0, union_track = 0;
    int64_t incr_frame = 0, incr_track = 0;
};

struct Results {
    UnionAgg frame_agg, track_agg;
    std::vector<Row> rows;
    int64_t usable = 0, scored_usable = 0;
    int64_t primary_mismatch = 0, replay_mismatch = 0;
    int64_t excluded_guard = 0;       // order/coeffs/shift/length
    int64_t dump_order_violations = 0;
    int64_t candidate_skips = 0;      // order/warmup guard
    int64_t tracks_done = 0;
    int64_t header_version_bad = 0;
    void merge(Results&& o) {
        frame_agg.merge(o.frame_agg);
        track_agg.merge(o.track_agg);
        rows.insert(rows.end(),
                    std::make_move_iterator(o.rows.begin()),
                    std::make_move_iterator(o.rows.end()));
        usable += o.usable;
        scored_usable += o.scored_usable;
        primary_mismatch += o.primary_mismatch;
        replay_mismatch += o.replay_mismatch;
        excluded_guard += o.excluded_guard;
        dump_order_violations += o.dump_order_violations;
        candidate_skips += o.candidate_skips;
        tracks_done += o.tracks_done;
        header_version_bad += o.header_version_bad;
    }
};

// Sorted processing order: (frame, stream, seg_off, dump_index).
std::vector<Leaf*> sorted_leaves(Track& tr) {
    std::vector<Leaf*> order;
    order.reserve(tr.leaves.size());
    for (auto& lf : tr.leaves) order.push_back(&lf);
    std::sort(order.begin(), order.end(),
              [](const Leaf* a, const Leaf* b) {
                  if (a->frame != b->frame) return a->frame < b->frame;
                  if (a->stream != b->stream)
                      return a->stream < b->stream;
                  if (a->seg_off != b->seg_off)
                      return a->seg_off < b->seg_off;
                  return a->dump_index < b->dump_index;
              });
    return order;
}

// Reconstruct each frame stream from its leaves in offset order:
// warmup values verbatim; later samples are primary residual +
// LPC prediction from frame history (crossing segment
// boundaries). Non-kind-3 leaves leave holes beyond their warmup;
// a kind-3 leaf whose prefix history or segment contains a hole
// is unusable. (Unchanged from the wave-6 probe.)
void prepare_frame(Track& tr) {
    std::map<std::pair<int, int>, std::vector<int64_t>> streams;
    std::map<std::pair<int, int>, std::vector<char>> known;
    for (auto& lf : tr.leaves) {
        auto key = std::make_pair(lf.frame, lf.stream);
        size_t need = lf.seg_off + lf.seg_len;
        if (streams[key].size() < need) {
            streams[key].resize(need, 0);
            known[key].resize(need, 0);
        }
    }
    for (Leaf* lfp : sorted_leaves(tr)) {
        Leaf& lf = *lfp;
        auto key = std::make_pair(lf.frame, lf.stream);
        auto& x = streams[key];
        auto& kn = known[key];
        for (size_t i = 0; i < lf.warmup && i < lf.seg_len; ++i) {
            if (i < lf.warmup_values.size()) {
                x[lf.seg_off + i] = lf.warmup_values[i];
                kn[lf.seg_off + i] = 1;
            }
        }
        if (lf.kind != 3) continue;
        if (lf.order < 1 ||
            lf.coeffs.size() != static_cast<size_t>(lf.order))
            continue;
        for (size_t i = 0; i < lf.primary.size(); ++i) {
            const size_t pos = lf.seg_off + lf.warmup + i;
            if (pos >= x.size()) break;
            bool hist_ok = pos >= static_cast<size_t>(lf.order);
            for (int j = 1; hist_ok && j <= lf.order; ++j)
                hist_ok = kn[pos - j] != 0;
            if (!hist_ok) continue;
            x[pos] = lf.primary[i] + lpc_predict(x, pos, lf.spec);
            kn[pos] = 1;
        }
    }
    for (auto& lf : tr.leaves) {
        auto key = std::make_pair(lf.frame, lf.stream);
        const auto& x = streams[key];
        const auto& kn = known[key];
        lf.hist = std::min<size_t>(64, lf.seg_off);
        bool ok = lf.seg_off + lf.seg_len <= x.size() &&
                  lf.seg_off >= lf.hist;
        for (size_t i = lf.seg_off - lf.hist;
             ok && i < lf.seg_off + lf.seg_len; ++i)
            ok = kn[i] != 0;
        if (!ok) {
            lf.x.clear();
            continue;
        }
        lf.x.assign(x.begin() + static_cast<long>(lf.seg_off - lf.hist),
                    x.begin() +
                        static_cast<long>(lf.seg_off + lf.seg_len));
    }
}

void prepare(Track& tr, Results& res) {
    if (tr.header_version != 1) res.header_version_bad++;
    // Dump-order validation: per (frame, stream), seg_off must be
    // non-decreasing in dump order for ring-pushed leaves, and a
    // frame must not be revisited after a later frame. Counted,
    // not assumed; sorted processing order is used regardless.
    {
        std::map<std::pair<int, int>, size_t> last_off;
        std::map<int, bool> frame_closed;
        int prev_frame = -1;
        for (const auto& lf : tr.leaves) {  // dump order
            if (lf.frame != prev_frame) {
                if (prev_frame >= 0) frame_closed[prev_frame] = true;
                if (frame_closed[lf.frame])
                    res.dump_order_violations++;
                prev_frame = lf.frame;
            }
            if (lf.kind == 3 || lf.kind == 4 || lf.kind == 5 ||
                lf.kind == 7) {
                auto key = std::make_pair(lf.frame, lf.stream);
                auto it = last_off.find(key);
                if (it != last_off.end() && lf.seg_off < it->second)
                    res.dump_order_violations++;
                last_off[key] = std::max(
                    it == last_off.end() ? size_t{0} : it->second,
                    lf.seg_off);
            }
        }
    }
    // Scored flag by sorted-order index (stride 1 = all leaves;
    // stride counts all leaves, as in the wave-6 probe).
    {
        size_t li = 0;
        for (Leaf* lf : sorted_leaves(tr))
            lf->scored = (li++ % size_t(g_stride)) == 0;
    }
    prepare_frame(tr);
    for (auto& lf : tr.leaves) {
        if (lf.kind != 3 || lf.coeffs.empty() ||
            lf.primary.size() < 1024 ||
            lf.warmup_values.size() != lf.warmup ||
            lf.coded.size() != lf.primary.size())
            continue;
        // Guards the wave-6 probe lacked (lpc_predict reads
        // coeffs[0..order-1]; candidate residuals span the whole
        // segment, so base must too for like-for-like bits).
        if (lf.order < 1 || lf.order > kMaxLpcOrder ||
            lf.coeffs.size() != static_cast<size_t>(lf.order) ||
            lf.shift < 0 || lf.shift > 31 ||
            lf.stream < 0 || lf.stream > 1 ||
            lf.warmup + lf.primary.size() != lf.seg_len) {
            res.excluded_guard++;
            continue;
        }
        if (lf.x.size() != lf.hist + lf.seg_len) continue;
        auto prim = primary_const(lf, lf.coeffs);
        if (prim != lf.primary) {
            res.primary_mismatch++;
            continue;
        }
        // Like-for-like base: current cascade on dump primary
        // residuals, identical transform to variants. Dump
        // coded_residuals are a diagnostic only (dumps predate
        // cascade changes; replay mismatch does not exclude).
        auto coded_cur = apply_nlms_encode(prim, lf.spec);
        if (coded_cur != lf.coded) res.replay_mismatch++;
        lf.usable = true;
        res.usable++;
        lf.n_primary = prim.size();
        if (lf.scored) {
            // Warmup is charged at shipped effective width
            // stream_bits - wasted in every arm; abort before
            // scoring a leaf whose width is not positive.
            // Candidate payloads reuse this leaf, so this guard
            // covers the candidate charging site too.
            if (lf.wasted < 0 || lf.wasted >= lf.stream_bits) {
                std::fprintf(stderr,
                    "invalid wasted_bits %d for stream_bits %d "
                    "(track %s frame %d stream %d seg_off %zu)\n",
                    lf.wasted, lf.stream_bits, tr.name.c_str(),
                    lf.frame, lf.stream, lf.seg_off);
                std::abort();
            }
            res.scored_usable++;
            lf.base_bits =
                header_bits(lf) +
                static_cast<int64_t>(lf.warmup) *
                    (lf.stream_bits - lf.wasted) +
                entropy_bits(tr, lf, coded_cur, lf.order, lf.warmup);
        }
    }
    // Free per-leaf bulk no longer needed: ring needs coeffs only,
    // candidate scoring needs x of scored usable leaves only.
    for (auto& lf : tr.leaves) {
        lf.primary.clear(); lf.primary.shrink_to_fit();
        lf.coded.clear(); lf.coded.shrink_to_fit();
        lf.warmup_values.clear(); lf.warmup_values.shrink_to_fit();
        if (!(lf.usable && lf.scored)) {
            lf.x.clear(); lf.x.shrink_to_fit();
        }
    }
}

bool ring_pushable(const Leaf& lf) {
    return (lf.kind == 3 || lf.kind == 4 || lf.kind == 5 ||
            lf.kind == 7) &&
           lf.order >= 1 &&
           lf.coeffs.size() == static_cast<size_t>(lf.order) &&
           lf.stream >= 0 && lf.stream <= 1;
}

struct CandKey {
    int order, shift;
    std::vector<int32_t> coeffs;
    bool operator<(const CandKey& o) const {
        if (order != o.order) return order < o.order;
        if (shift != o.shift) return shift < o.shift;
        return coeffs < o.coeffs;
    }
};

void process_track(Track& tr, Results& res) {
    std::deque<const Leaf*> ring_frame[2], ring_track[2];
    int cur_frame = -1;
    for (Leaf* lfp : sorted_leaves(tr)) {
        Leaf& lf = *lfp;
        if (lf.frame != cur_frame) {
            if (cur_frame >= 0) tr.cross0.erase(cur_frame);
            cur_frame = lf.frame;
            ring_frame[0].clear();
            ring_frame[1].clear();
        }
        if (lf.usable && lf.scored) {
            const int64_t base = lf.base_bits;
            const int64_t hdr = header_bits(lf);
            const int64_t cb = coeff_bits(lf.coeffs);
            // Payload cache: warmup bits + entropy bits for a
            // candidate (order, shift, coeffs); header added
            // outside. nullopt = guard-skipped candidate.
            std::map<CandKey, std::optional<int64_t>> cache;
            auto payload = [&](const Leaf* p)
                -> std::optional<int64_t> {
                CandKey key{p->order, p->shift, p->coeffs};
                auto it = cache.find(key);
                if (it != cache.end()) return it->second;
                std::optional<int64_t> out;
                PredictorSpec spec = lf.spec;  // cascade unchanged
                spec.kind = 3;
                spec.order = p->order;
                spec.shift = p->shift;
                spec.coeffs = p->coeffs;
                spec.cross_coeffs.clear();
                spec.pitch_lag = 0;
                spec.pitch_gain_q10 = 0;
                spec.synth_block = 0;
                spec.synth_blocks.reset();
                spec.section_history = false;
                spec.uses_section_history = false;
                spec.template_values.reset();
                spec.x_prefix.reset();
                spec.inherit_coeffs = true;
                spec.cached_residuals.reset();
                size_t warm =
                    warmup_count(spec, lf.seg_off, lf.seg_len);
                if (p->order < 1 || p->order > kMaxLpcOrder ||
                    p->shift < 0 || p->shift > 31 ||
                    lf.seg_len <= warm) {
                    res.candidate_skips++;
                } else {
                    out = static_cast<int64_t>(warm) *
                              (lf.stream_bits - lf.wasted) +
                          entropy_bits(
                              tr, lf,
                              apply_nlms_encode(
                                  primary_cand(lf, spec, warm),
                                  lf.spec),
                              p->order, warm);
                }
                cache.emplace(std::move(key), out);
                return out;
            };
            // Total bits for ring entry at given age:
            // header hdr-cb-3 (+ ue(age-2) for age >= 2) + payload.
            auto total = [&](const Leaf* p, int age)
                -> std::optional<int64_t> {
                auto pay = payload(p);
                if (!pay) return std::nullopt;
                int64_t bits = hdr - cb - 3 + *pay;
                if (age >= 2)
                    bits += static_cast<int64_t>(ue_bits(
                        static_cast<uint64_t>(age - 2)));
                return bits;
            };

            struct ScopeOut {
                std::optional<int64_t> inherit, codebook;
                std::optional<int> codebook_age;
            };
            ScopeOut out[2];
            const std::deque<const Leaf*>* rings[2] = {
                &ring_frame[lf.stream], &ring_track[lf.stream]};
            for (int scope = 0; scope < 2; ++scope) {
                const auto& ring = *rings[scope];
                const size_t n = ring.size();
                if (n >= 1) out[scope].inherit = total(ring[n - 1], 1);
                if (n < 2) continue;
                // Ages 2..32, deduped by (order, shift, coeffs)
                // keeping smallest age (cheapest ue, same
                // residuals). A candidate identical to own coeffs
                // or age 1 is kept: form 2 legitimately saves the
                // coefficient syntax.
                struct Cand {
                    double dist;
                    int age;
                    const Leaf* p;
                };
                std::vector<Cand> cand;
                std::map<CandKey, int> seen;
                for (size_t i = 0; i < n; ++i) {
                    int age = static_cast<int>(n - i);
                    if (age < kMinAge || age > kMaxAge) continue;
                    const Leaf* p = ring[i];
                    CandKey key{p->order, p->shift, p->coeffs};
                    auto it = seen.find(key);
                    if (it != seen.end() && it->second <= age)
                        continue;
                    seen[key] = age;
                    // Shift-normalised coefficient distance,
                    // missing coefficients = 0. Screening only;
                    // exact bits decide.
                    double d = 0;
                    int m = std::max(lf.order, p->order);
                    for (int j = 0; j < m; ++j) {
                        double a = j < lf.order
                            ? std::ldexp(double(lf.coeffs[j]),
                                         -lf.shift)
                            : 0.0;
                        double b = j < p->order
                            ? std::ldexp(double(p->coeffs[j]),
                                         -p->shift)
                            : 0.0;
                        d += (a - b) * (a - b);
                    }
                    cand.push_back(Cand{d, age, p});
                }
                // Dedupe may have left a larger-age duplicate if
                // iteration order saw it first; ages decrease as i
                // grows, so the last write per key is smallest.
                // Re-filter to the recorded smallest age per key.
                std::vector<Cand> dedup;
                for (const auto& c : cand) {
                    CandKey key{c.p->order, c.p->shift, c.p->coeffs};
                    if (seen[key] == c.age) dedup.push_back(c);
                }
                std::sort(dedup.begin(), dedup.end(),
                          [](const Cand& a, const Cand& b) {
                              if (a.dist != b.dist)
                                  return a.dist < b.dist;
                              return a.age < b.age;
                          });
                size_t k = std::min<size_t>(
                    static_cast<size_t>(g_topk), dedup.size());
                for (size_t i = 0; i < k; ++i) {
                    auto bits = total(dedup[i].p, dedup[i].age);
                    if (!bits) continue;
                    if (!out[scope].codebook ||
                        *bits < *out[scope].codebook) {
                        out[scope].codebook = bits;
                        out[scope].codebook_age = dedup[i].age;
                    }
                }
            }

            Row row;
            row.track = tr.name;
            row.frame = lf.frame;
            row.stream = lf.stream;
            row.seg_off = lf.seg_off;
            row.seg_len = lf.seg_len;
            row.frame_samples = lf.frame_samples;
            row.header_frame_samples = lf.header_frame_samples;
            row.order = lf.order;
            row.shift = lf.shift;
            row.n_primary = lf.n_primary;
            row.base_bits = base;
            row.inherit_frame = out[0].inherit;
            row.codebook_frame = out[0].codebook;
            row.codebook_frame_age = out[0].codebook_age;
            row.inherit_track = out[1].inherit;
            row.codebook_track = out[1].codebook;
            row.codebook_track_age = out[1].codebook_age;
            auto finish = [&](std::optional<int64_t> inh,
                              std::optional<int64_t> cod,
                              int64_t& union_bits, int64_t& incr) {
                int64_t form0_leaf =
                    inh ? std::min(base, *inh) : base;
                union_bits =
                    cod ? std::min(form0_leaf, *cod) : form0_leaf;
                incr = form0_leaf - union_bits;
            };
            finish(row.inherit_frame, row.codebook_frame,
                   row.union_frame, row.incr_frame);
            finish(row.inherit_track, row.codebook_track,
                   row.union_track, row.incr_track);
            res.frame_agg.add(base, row.inherit_frame,
                              row.codebook_frame,
                              row.codebook_frame_age);
            res.track_agg.add(base, row.inherit_track,
                              row.codebook_track,
                              row.codebook_track_age);
            res.rows.push_back(std::move(row));
        }
        if (ring_pushable(lf)) {
            for (auto* ring : {&ring_frame[lf.stream],
                               &ring_track[lf.stream]}) {
                ring->push_back(&lf);
                while (ring->size() > kRingCap) ring->pop_front();
            }
        }
    }
    res.tracks_done++;
}

std::string json_escape(const std::string& s) {
    std::string out;
    for (char c : s) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if ((unsigned char)c < 0x20) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\u%04x", c);
            out += buf;
        } else out += c;
    }
    return out;
}

std::string opt_bits(std::optional<int64_t> v) {
    return v ? std::to_string(*v) : std::string("null");
}
std::string opt_age(std::optional<int> v) {
    return v ? std::to_string(*v) : std::string("null");
}

void print_agg(const char* scope, const UnionAgg& a) {
    std::printf(
        "{\"scope\":\"%s\",\"denom_bits\":%lld,\"form0_bits\":%lld,"
        "\"union_bits\":%lld,\"incremental_bits\":%lld,"
        "\"incremental_pct\":%.6f,\"form0_pct\":%.6f,"
        "\"leaves\":%lld,\"inherit_applicable\":%lld,"
        "\"codebook_applicable\":%lld,\"codebook_admitted\":%lld,"
        "\"codebook_wins_base\":%lld,\"age_hist\":[",
        scope, (long long)a.denom, (long long)a.form0,
        (long long)a.uni, (long long)a.incremental(),
        a.denom ? double(a.incremental()) / double(a.denom) * 100
                : 0.0,
        a.denom ? double(a.denom - a.form0) / double(a.denom) * 100
                : 0.0,
        (long long)a.leaves, (long long)a.inherit_applicable,
        (long long)a.codebook_applicable,
        (long long)a.codebook_admitted,
        (long long)a.codebook_wins_base);
    for (int i = 0; i < kMaxAge - kMinAge + 1; ++i)
        std::printf("%s%lld", i ? "," : "", (long long)a.age_hist[i]);
    std::printf("],\"best_age_hist\":[");
    for (int i = 0; i < kMaxAge - kMinAge + 1; ++i)
        std::printf("%s%lld", i ? "," : "",
                    (long long)a.best_age_hist[i]);
    std::printf("]}\n");
    std::fflush(stdout);
}

bool agg_equal(const UnionAgg& a, const UnionAgg& b) {
    if (a.denom != b.denom || a.form0 != b.form0 || a.uni != b.uni ||
        a.leaves != b.leaves ||
        a.inherit_applicable != b.inherit_applicable ||
        a.codebook_applicable != b.codebook_applicable ||
        a.codebook_admitted != b.codebook_admitted ||
        a.codebook_wins_base != b.codebook_wins_base)
        return false;
    for (int i = 0; i < kMaxAge - kMinAge + 1; ++i)
        if (a.age_hist[i] != b.age_hist[i] ||
            a.best_age_hist[i] != b.best_age_hist[i])
            return false;
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr,
            "usage: %s <splits.json> <dumpdir> [split] [stride] "
            "[out.jsonl] [--inherit-only] [--max-tracks N] "
            "[--topk K]\n", argv[0]);
        return 2;
    }
    const std::string splits_path = argv[1];
    const std::string dumpdir = argv[2];
    std::string split = "heldout";
    std::string out_path;
    int max_tracks = -1;
    int positional = 0;
    for (int i = 3; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--inherit-only") {
            // Only mode; accepted for command compatibility.
        } else if (a == "--variant-a") {
            std::fprintf(stderr,
                "--variant-a is not implemented in this probe "
                "(spec: optional, not decodable as charged, never "
                "gated)\n");
            return 2;
        } else if (a == "--max-tracks" && i + 1 < argc) {
            max_tracks = std::atoi(argv[++i]);
        } else if (a == "--topk" && i + 1 < argc) {
            g_topk = std::atoi(argv[++i]);
        } else if (a.rfind("--", 0) == 0) {
            std::fprintf(stderr, "unknown flag %s\n", a.c_str());
            return 2;
        } else if (positional == 0) {
            split = a; positional++;
        } else if (positional == 1) {
            g_stride = std::atoi(a.c_str()); positional++;
        } else if (positional == 2) {
            out_path = a; positional++;
        } else {
            std::fprintf(stderr, "unexpected argument %s\n",
                         a.c_str());
            return 2;
        }
    }
    if (g_stride < 1 || g_topk < 1) {
        std::fprintf(stderr, "stride and topk must be >= 1\n");
        return 2;
    }

    // Hard thread cap: never more than 2, whatever the env says.
    int threads = 1;
#ifdef _OPENMP
    threads = std::min(2, omp_get_max_threads());
    omp_set_num_threads(threads);
#endif

    auto info = load_splits(splits_path);
    // Eval file list: split pre-filter BEFORE opening any dump.
    std::vector<std::string> names;
    for (auto& e : std::filesystem::directory_iterator(dumpdir)) {
        std::string name = e.path().filename().string();
        if (name.size() > 6 &&
            name.substr(name.size() - 6) == ".jsonl")
            names.push_back(name);
    }
    std::sort(names.begin(), names.end());
    struct Job { SplitEntry entry; std::string path; };
    std::vector<Job> jobs;
    int64_t split_entries = 0;
    for (auto& [base, entry] : info)
        if (entry.split == split) split_entries++;
    for (auto& name : names) {
        std::string base = name.substr(0, name.size() - 6);
        auto it = info.find(base);
        if (it == info.end() || it->second.split != split) continue;
        jobs.push_back(Job{it->second, dumpdir + "/" + name});
    }
    int64_t present = static_cast<int64_t>(jobs.size());
    if (max_tracks >= 0 &&
        static_cast<int64_t>(jobs.size()) > max_tracks)
        jobs.resize(static_cast<size_t>(max_tracks));
    std::printf(
        "{\"split\":\"%s\",\"stride\":%d,\"topk\":%d,\"threads\":%d,"
        "\"split_entries\":%lld,\"dumps_present\":%lld,"
        "\"tracks_to_run\":%zu,\"gate_labelled\":%s}\n",
        split.c_str(), g_stride, g_topk, threads,
        (long long)split_entries, (long long)present, jobs.size(),
        (g_stride == 1 && max_tracks < 0) ? "true" : "false");
    std::fflush(stdout);
    if (g_stride != 1)
        std::fprintf(stderr,
            "WARNING: stride != 1; output must not be labelled "
            "as the gate run\n");

    Results total;
#pragma omp parallel
    {
        Results local;
#pragma omp for schedule(dynamic)
        for (size_t ti = 0; ti < jobs.size(); ++ti) {
            Track tr = load_track(jobs[ti].entry, jobs[ti].path);
            prepare(tr, local);
            process_track(tr, local);
            // tr freed here: peak = threads x largest track.
        }
#pragma omp critical
        total.merge(std::move(local));
    }

    std::sort(total.rows.begin(), total.rows.end(),
              [](const Row& a, const Row& b) {
                  if (a.track != b.track) return a.track < b.track;
                  if (a.frame != b.frame) return a.frame < b.frame;
                  if (a.stream != b.stream)
                      return a.stream < b.stream;
                  return a.seg_off < b.seg_off;
              });

    // Assertions: fail loudly, exit nonzero.
    bool ok = true;
    auto fail = [&](const char* msg) {
        std::fprintf(stderr, "ASSERTION FAILED: %s\n", msg);
        ok = false;
    };
    if (static_cast<int64_t>(total.rows.size()) !=
        total.scored_usable)
        fail("JSONL row count != scored usable count");
    UnionAgg re_frame, re_track;
    for (const auto& r : total.rows) {
        int64_t form0_f =
            r.inherit_frame ? std::min(r.base_bits, *r.inherit_frame)
                            : r.base_bits;
        int64_t form0_t =
            r.inherit_track ? std::min(r.base_bits, *r.inherit_track)
                            : r.base_bits;
        if (!(r.union_frame <= form0_f && form0_f <= r.base_bits))
            fail("frame union <= min(base,inherit) <= base");
        if (!(r.union_track <= form0_t && form0_t <= r.base_bits))
            fail("track union <= min(base,inherit) <= base");
        if (r.incr_frame < 0 || r.incr_track < 0)
            fail("incremental >= 0");
        if (r.codebook_frame_age &&
            (*r.codebook_frame_age < kMinAge ||
             *r.codebook_frame_age > kMaxAge))
            fail("frame codebook age in [2,32]");
        if (r.codebook_track_age &&
            (*r.codebook_track_age < kMinAge ||
             *r.codebook_track_age > kMaxAge))
            fail("track codebook age in [2,32]");
        re_frame.add(r.base_bits, r.inherit_frame, r.codebook_frame,
                     r.codebook_frame_age);
        re_track.add(r.base_bits, r.inherit_track, r.codebook_track,
                     r.codebook_track_age);
    }
    if (!agg_equal(re_frame, total.frame_agg))
        fail("recomputed frame aggregate != printed aggregate");
    if (!agg_equal(re_track, total.track_agg))
        fail("recomputed track aggregate != printed aggregate");
    for (const UnionAgg* a : {&total.frame_agg, &total.track_agg}) {
        int64_t hist_sum = 0;
        for (int64_t v : a->age_hist) hist_sum += v;
        if (hist_sum != a->codebook_admitted)
            fail("sum(age_hist) == codebook_admitted");
    }

    if (!out_path.empty()) {
        std::ofstream out(out_path);
        if (!out) {
            std::fprintf(stderr, "cannot open %s\n",
                         out_path.c_str());
            return 3;
        }
        for (const auto& r : total.rows) {
            out << "{\"track\":\"" << json_escape(r.track)
                << "\",\"frame\":" << r.frame
                << ",\"stream\":" << r.stream
                << ",\"seg_off\":" << r.seg_off
                << ",\"seg_len\":" << r.seg_len
                << ",\"frame_samples\":" << r.frame_samples
                << ",\"header_frame_samples\":"
                << r.header_frame_samples
                << ",\"order\":" << r.order
                << ",\"shift\":" << r.shift
                << ",\"n_primary\":" << r.n_primary
                << ",\"base_bits\":" << r.base_bits
                << ",\"inherit_frame_bits\":"
                << opt_bits(r.inherit_frame)
                << ",\"codebook_frame_bits\":"
                << opt_bits(r.codebook_frame)
                << ",\"codebook_frame_age\":"
                << opt_age(r.codebook_frame_age)
                << ",\"inherit_track_bits\":"
                << opt_bits(r.inherit_track)
                << ",\"codebook_track_bits\":"
                << opt_bits(r.codebook_track)
                << ",\"codebook_track_age\":"
                << opt_age(r.codebook_track_age)
                << ",\"union_frame_bits\":" << r.union_frame
                << ",\"union_track_bits\":" << r.union_track
                << ",\"incr_frame_bits\":" << r.incr_frame
                << ",\"incr_track_bits\":" << r.incr_track
                << "}\n";
        }
    }

    std::printf(
        "{\"tracks_done\":%lld,\"usable_leaves\":%lld,"
        "\"scored_usable\":%lld,\"primary_mismatch\":%lld,"
        "\"replay_mismatch\":%lld,\"excluded_guard\":%lld,"
        "\"dump_order_violations\":%lld,\"candidate_skips\":%lld,"
        "\"header_version_bad\":%lld}\n",
        (long long)total.tracks_done, (long long)total.usable,
        (long long)total.scored_usable,
        (long long)total.primary_mismatch,
        (long long)total.replay_mismatch,
        (long long)total.excluded_guard,
        (long long)total.dump_order_violations,
        (long long)total.candidate_skips,
        (long long)total.header_version_bad);
    print_agg("frame", total.frame_agg);
    print_agg("track", total.track_agg);
    double gate_pct =
        total.frame_agg.denom
            ? double(total.frame_agg.incremental()) /
                  double(total.frame_agg.denom) * 100
            : 0.0;
    std::printf(
        "{\"gate\":\"frame_incremental_pct>=0.03\","
        "\"frame_incremental_pct\":%.6f,\"pass\":%s,"
        "\"note\":\"pass authorises whole-file 20s trial only\"}\n",
        gate_pct, gate_pct >= 0.03 ? "true" : "false");
    return ok ? 0 : 3;
}
