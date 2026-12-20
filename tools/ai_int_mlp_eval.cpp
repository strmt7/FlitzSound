// Normative integer-inference evaluator for the mlp32x2
// correction candidate (docs/NEURAL.md). Integer-only inference
// exactly as specified in tools/ai_mlp_int_export.py (int8
// weights, int32 MAC accumulators, int64 requant, GELU LUT with
// interpolation, delta in 1/512-logit units, integer odds
// scaling). Cross-checked bit-for-bit against the independent
// NumPy integer reference in the exporter (--verify).
//
// Build: g++ -O3 -march=native -fopenmp -std=c++20 -I core/include
//          tools/ai_int_mlp_eval.cpp -o /tmp/ai_int_mlp_eval
// Usage: ai_int_mlp_eval <model.bin> <eval.bin> <leaves.csv>
//          <split> [--dump N] [--exact] [--bundle bundle.bin]
//   --dump N    print delta_q9 of the first N rows (to stderr
//               file via shell redirect is not used; prints to
//               stdout before RESULT lines, prefix-free)
//   --exact     also range-encode each leaf's bits at the
//               integer probabilities (real BinaryRangeEncoder
//               payload bytes) and report exact admission
//   --leaf-dump F  per-leaf exact payload bits CSV (mlp/bundle,
//               -1 when absent) for exact union accounting
//               against the probe's exact admission bits
//   --bundle F  per-row probability-primitives bundle dump
//               (wave3 probe WAVE3_DUMP): struct {uint16 p;
//               uint8 bit; uint8 pad; int32 leaf;} in track /
//               leaf / coding order. Rows are looked up by
//               leaf id with a per-leaf cursor; bit and leaf
//               alignment against the eval rows is verified
//               for every matched row. Bundle/stack/union are
//               reported on the intersection population
//               (eval leaves present in the dump), with its
//               own current-bits denominator.
//
// Admission accounting (ideal bits, as in the joint probes):
//   flag28 = min(current, 28 + CE)   [model flag +1 bit/leaf]
//   mode3  = min(current, 27 + CE)   [free mode-3 u2 slot]
// current = min(other, plain, enhanced(+cross)) at 27-bit
// header from leaves.csv. Stacked/union variants charge the
// mode-3 header once (27) plus, for union, a 1-bit submode.
#include "flitzsound/range_coder.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

namespace {
struct Row {
    int8_t feat[64];
    uint16_t p;
    uint8_t bit, pad;
    int32_t leaf;
};
static_assert(sizeof(Row) == 72);
struct BundleRow {
    uint16_t p;
    uint8_t bit, pad;
    int32_t leaf;
};
static_assert(sizeof(BundleRow) == 8);
struct Layer {
    int in = 0, out = 0, shift = 0;
    std::vector<int8_t> w;
    std::vector<int32_t> mult, bias;
};
struct Model {
    int hidden = 0;
    Layer layers[3];
    int16_t gelu_lut[4097];
    uint32_t odds_lut[4097];
};
Model load_model(const char* path) {
    FILE* f = std::fopen(path, "rb");
    if (!f) { std::perror(path); std::exit(1); }
    char magic[8];
    Model m;
    if (std::fread(magic, 1, 8, f) != 8 ||
        std::memcmp(magic, "FLSMLPI1", 8) != 0 ||
        std::fread(&m.hidden, 4, 1, f) != 1) {
        std::fprintf(stderr, "bad model file\n");
        std::exit(1);
    }
    for (auto& L : m.layers) {
        if (std::fread(&L.in, 4, 1, f) != 1 ||
            std::fread(&L.out, 4, 1, f) != 1 ||
            std::fread(&L.shift, 4, 1, f) != 1)
            std::exit(1);
        L.w.resize((size_t)L.in * L.out);
        L.mult.resize(L.out);
        L.bias.resize(L.out);
        if (std::fread(L.w.data(), 1, L.w.size(), f) != L.w.size() ||
            std::fread(L.mult.data(), 4, L.out, f) != (size_t)L.out ||
            std::fread(L.bias.data(), 4, L.out, f) != (size_t)L.out)
            std::exit(1);
    }
    if (std::fread(m.gelu_lut, 2, 4097, f) != 4097 ||
        std::fread(m.odds_lut, 4, 4097, f) != 4097)
        std::exit(1);
    std::fclose(f);
    return m;
}
inline int32_t gelu_int(const Model& m, int32_t a_q12) {
    int32_t a = std::max(-32768, std::min(32768, a_q12));
    int idx = (a + 32768) >> 4;  // 0..4096
    if (idx >= 4096) return m.gelu_lut[4096];
    int frac = (a + 32768) & 15;
    int32_t lo = m.gelu_lut[idx], hi = m.gelu_lut[idx + 1];
    return lo + (((hi - lo) * frac) >> 4);
}
struct Stats {
    int64_t max_acc[3] = {0, 0, 0};
    int64_t clamp_hits = 0;
    int32_t dmin = 1 << 30, dmax = -(1 << 30);
    uint64_t hash = 1469598103934665603ull;
};
inline int32_t delta_q9(const Model& m, const int8_t* feat,
                        Stats* st) {
    int32_t x[64], h[128];
    for (int i = 0; i < 64; ++i) x[i] = feat[i];
    const int32_t* in = x;
    int in_n = 64;
    for (int li = 0; li < 3; ++li) {
        const Layer& L = m.layers[li];
        int32_t out[128];
        for (int o = 0; o < L.out; ++o) {
            const int8_t* w = &L.w[(size_t)o * L.in];
            int32_t acc = 0;
            for (int i = 0; i < L.in; ++i)
                acc += (int32_t)w[i] * in[i];
            if (st) {
                int64_t a = acc < 0 ? -(int64_t)acc : acc;
                if (a > st->max_acc[li]) st->max_acc[li] = a;
            }
            int64_t a_q = ((int64_t)acc * L.mult[o] +
                           (1 << (L.shift - 1))) >>
                              L.shift;
            out[o] = (int32_t)a_q + L.bias[o];
        }
        if (li < 2) {
            for (int o = 0; o < L.out; ++o)
                h[o] = gelu_int(m, out[o]);
            in = h;
            in_n = L.out;
        } else {
            int32_t d = out[0];
            if (st && (d < -2048 || d > 2048)) ++st->clamp_hits;
            d = std::max(-2048, std::min(2048, d));
            if (st) {
                st->dmin = std::min(st->dmin, d);
                st->dmax = std::max(st->dmax, d);
            }
            return d;
        }
    }
    (void)in_n;
    return 0;
}
inline int odds_scale(const Model& m, int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    uint64_t factor = m.odds_lut[delta_q + 2048];
    uint64_t num = (uint64_t)p * factor;
    uint64_t out = (num * 32768) /
                   (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(
        1, std::min<uint64_t>(32767, out));
}
struct Leaf {
    std::string track, split;
    double current = 0, enh = 0;
    long n = 0;
};
}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr,
                     "usage: ai_int_mlp_eval model.bin eval.bin "
                     "leaves.csv split [--dump N] [--exact] "
                     "[--bundle F]\n");
        return 2;
    }
    Model model = load_model(argv[1]);
    const char* eval_path = argv[2];
    const char* leaves_path = argv[3];
    std::string split = argv[4];
    long dump_n = 0;
    bool exact = false;
    const char* bundle_path = nullptr;
    const char* leaf_dump_path = nullptr;
    for (int i = 5; i < argc; ++i) {
        if (!std::strcmp(argv[i], "--dump") && i + 1 < argc)
            dump_n = std::atol(argv[++i]);
        else if (!std::strcmp(argv[i], "--exact"))
            exact = true;
        else if (!std::strcmp(argv[i], "--bundle") && i + 1 < argc)
            bundle_path = argv[++i];
        else if (!std::strcmp(argv[i], "--leaf-dump") && i + 1 < argc)
            leaf_dump_path = argv[++i];
        else {
            std::fprintf(stderr, "bad arg %s\n", argv[i]);
            return 2;
        }
    }
    std::unordered_map<int32_t, Leaf> leaves;
    {
        FILE* lf = std::fopen(leaves_path, "r");
        if (!lf) { std::perror(leaves_path); return 1; }
        char line[1024];
        if (!std::fgets(line, sizeof line, lf)) return 1;
        while (std::fgets(line, sizeof line, lf)) {
            char* save = nullptr;
            char* tok = strtok_r(line, ",", &save);
            if (!tok) continue;
            int32_t id = std::atoi(tok);
            Leaf info;
            info.track = strtok_r(nullptr, ",", &save);
            info.split = strtok_r(nullptr, ",", &save);
            strtok_r(nullptr, ",", &save);  // stream
            info.n = std::atol(strtok_r(nullptr, ",", &save));
            strtok_r(nullptr, ",", &save);  // other
            strtok_r(nullptr, ",", &save);  // plain
            info.enh = std::atof(strtok_r(nullptr, ",", &save));
            info.current = std::atof(strtok_r(nullptr, ",", &save));
            leaves[id] = info;
        }
        std::fclose(lf);
    }
    // Ideal-bits cost tables for Q15 probabilities.
    static double logcost[32768][2];
    for (int p = 1; p < 32768; ++p) {
        logcost[p][1] = -std::log2(p / 32768.0);
        logcost[p][0] = -std::log2(1.0 - p / 32768.0);
    }
    // Eval rows: mmap, segmented by leaf runs. Segments are
    // processed in parallel; rows within a segment (one leaf,
    // coding order) are sequential, which keeps bundle cursors
    // and exact range encoding in leaf order.
    const Row* rows = nullptr;
    size_t rows_n = 0;
    {
        int fd = open(eval_path, O_RDONLY);
        if (fd < 0) { std::perror(eval_path); return 1; }
        struct stat st;
        if (fstat(fd, &st) != 0) return 1;
        rows_n = (size_t)st.st_size / sizeof(Row);
        rows = (const Row*)mmap(nullptr, (size_t)st.st_size,
                                PROT_READ, MAP_PRIVATE, fd, 0);
        if (rows == MAP_FAILED) { std::perror("mmap"); return 1; }
        madvise((void*)rows, (size_t)st.st_size, MADV_SEQUENTIAL);
    }
    // Bundle dump: mmap + per-leaf offsets.
    const BundleRow* bundle_rows = nullptr;
    size_t bundle_n = 0;
    std::unordered_map<int32_t, size_t> bundle_off, bundle_len;
    if (bundle_path) {
        int fd = open(bundle_path, O_RDONLY);
        if (fd < 0) { std::perror(bundle_path); return 1; }
        struct stat st;
        if (fstat(fd, &st) != 0) return 1;
        bundle_n = (size_t)st.st_size / sizeof(BundleRow);
        bundle_rows = (const BundleRow*)mmap(
            nullptr, (size_t)st.st_size, PROT_READ, MAP_PRIVATE,
            fd, 0);
        if (bundle_rows == MAP_FAILED) { std::perror("mmap"); return 1; }
        madvise((void*)bundle_rows, (size_t)st.st_size,
                MADV_SEQUENTIAL);
        for (size_t i = 0; i < bundle_n; ++i) {
            int32_t lid = bundle_rows[i].leaf;
            if (i == 0 || lid != bundle_rows[i - 1].leaf) {
                if (bundle_off.count(lid)) {
                    std::fprintf(stderr, "bundle leaf %d not "
                                         "contiguous\n", lid);
                    return 1;
                }
                bundle_off[lid] = i;
                bundle_len[lid] = 0;
            }
            ++bundle_len[lid];
        }
        std::fprintf(stderr, "bundle rows %zu leaves %zu\n",
                     bundle_n, bundle_off.size());
    }
    struct Segment { size_t begin, end; int32_t leaf; };
    std::vector<Segment> segments;
    std::unordered_map<int32_t, size_t> leaf_first, leaf_rows;
    for (size_t i = 0; i < rows_n; ++i) {
        int32_t lid = rows[i].leaf;
        if (i == 0 || lid != rows[i - 1].leaf) {
            segments.push_back({i, i, lid});
            if (!leaf_first.count(lid)) leaf_first[lid] = i;
        }
        segments.back().end = i + 1;
        ++leaf_rows[lid];
    }
    std::fprintf(stderr, "eval rows %zu segments %zu leaves %zu\n",
                 rows_n, segments.size(), leaf_rows.size());
    if (dump_n > 0) {
        long lim = std::min<long>(dump_n, (long)rows_n);
        for (long i = 0; i < lim; ++i)
            std::printf("%d\n", delta_q9(model, rows[i].feat,
                                         nullptr));
    }
    struct Acc {
        double ce = 0, ce_bundle = 0, ce_stack = 0;
        bool has_bundle = false;
        int64_t exact_bits = -1, exact_stack_bits = -1;
        int64_t exact_bundle_bits = -1;
    };
    std::unordered_map<int32_t, Acc> per;
    Stats stats;
    long total = (long)rows_n;
    int64_t align_bad = 0;
    // Exact mode range-encodes per segment on the fly (no
    // row buffering; a leaf with multiple segments would pay
    // one encoder finish per segment -- eval files have one
    // segment per leaf, verified by segments == leaves).
    std::vector<std::array<int64_t, 3>> seg_exact_bits(
        segments.size(), {-1, -1, -1});
#pragma omp parallel
    {
        std::unordered_map<int32_t, Acc> local;
        Stats lst;
        int64_t lbad = 0;
#pragma omp for schedule(dynamic, 1)
        for (size_t si = 0; si < segments.size(); ++si) {
            const Segment& seg = segments[si];
            Acc& a = local[seg.leaf];
            flitzsound::BinaryRangeEncoder enc_mlp, enc_stack,
                enc_bundle;
            auto bit_it = bundle_off.find(seg.leaf);
            bool has_b = bundle_rows && bit_it != bundle_off.end();
            if (has_b) a.has_bundle = true;
            size_t leaf_base = leaf_first[seg.leaf];
            for (size_t i = seg.begin; i < seg.end; ++i) {
                const Row& r = rows[i];
                int32_t d = delta_q9(model, r.feat, &lst);
                int p_int = odds_scale(model, r.p, d);
                a.ce += logcost[p_int][r.bit];
                if (exact) enc_mlp.encode_bit(r.bit, p_int);
                if (has_b) {
                    size_t within = i - leaf_base;
                    if (within >= bundle_len[seg.leaf]) {
                        ++lbad;
                        continue;
                    }
                    const BundleRow& br =
                        bundle_rows[bit_it->second + within];
                    if (br.bit != r.bit || br.leaf != r.leaf)
                        ++lbad;
                    int pb = std::max(1, std::min(32767, (int)br.p));
                    a.ce_bundle += logcost[pb][r.bit];
                    int ps = odds_scale(model, pb, d);
                    a.ce_stack += logcost[ps][r.bit];
                    if (exact) {
                        enc_stack.encode_bit(r.bit, ps);
                        enc_bundle.encode_bit(r.bit, pb);
                    }
                }
            }
            if (exact) {
                seg_exact_bits[si][0] =
                    (int64_t)enc_mlp.finish().size() * 8;
                if (has_b) {
                    seg_exact_bits[si][1] =
                        (int64_t)enc_stack.finish().size() * 8;
                    seg_exact_bits[si][2] =
                        (int64_t)enc_bundle.finish().size() * 8;
                }
            }
        }
#pragma omp critical
        {
            for (auto& [id, a] : local) {
                Acc& g = per[id];
                g.ce += a.ce;
                g.ce_bundle += a.ce_bundle;
                g.ce_stack += a.ce_stack;
                g.has_bundle = g.has_bundle || a.has_bundle;
            }
            for (int li = 0; li < 3; ++li)
                stats.max_acc[li] =
                    std::max(stats.max_acc[li], lst.max_acc[li]);
            stats.clamp_hits += lst.clamp_hits;
            stats.dmin = std::min(stats.dmin, lst.dmin);
            stats.dmax = std::max(stats.dmax, lst.dmax);
            align_bad += lbad;
        }
    }
    // Bundle row-count check per matched leaf.
    if (bundle_rows) {
        for (auto& [lid, len] : bundle_len) {
            auto it = leaf_rows.find(lid);
            if (it == leaf_rows.end() || it->second != len) {
                std::fprintf(stderr,
                             "bundle leaf %d rows %zu eval %zu\n",
                             lid, len,
                             it == leaf_rows.end() ? 0 : it->second);
                align_bad += 1;
            }
        }
    }
    if (exact) {
        for (size_t si = 0; si < segments.size(); ++si) {
            Acc& a = per[segments[si].leaf];
            auto add = [](int64_t& dst, int64_t v) {
                if (v >= 0) dst = (dst < 0 ? v : dst + v);
            };
            add(a.exact_bits, seg_exact_bits[si][0]);
            add(a.exact_stack_bits, seg_exact_bits[si][1]);
            add(a.exact_bundle_bits, seg_exact_bits[si][2]);
        }
    }
    double cur = 0, adm28 = 0, adm27 = 0, adm_bundle = 0,
           adm_stack = 0, adm_union = 0, adm_exact = 0,
           adm_exact_stack = 0;
    // Bundle intersection population (own denominator).
    double cur_b = 0, adm27_b = 0;
    int64_t union_exact_bits = 0, bundle_exact_var_bits = 0;
    long res = 0, res_b = 0;
    size_t leaves_b = 0;
    std::map<std::string, std::array<double, 6>> per_track;
    std::map<std::string, std::array<double, 6>> per_track_b;
    for (auto& [id, a] : per) {
        auto it = leaves.find(id);
        if (it == leaves.end() || it->second.split != split) {
            std::fprintf(stderr, "bad leaf %d\n", id);
            return 1;
        }
        double c = it->second.current;
        cur += c;
        res += it->second.n;
        double v28 = std::min(c, 28.0 + a.ce);
        double v27 = std::min(c, 27.0 + a.ce);
        double vb = std::min(c, 27.0 + a.ce_bundle);
        double vs = std::min(c, 27.0 + a.ce_stack);
        // Union: mode 3 + 1-bit submode (bundle | mlp), header
        // 27 + 1 charged to whichever variant is taken.
        double vu = std::min(
            {c, 28.0 + a.ce, 28.0 + a.ce_bundle});
        double ve = exact ? std::min(c, 27.0 + (double)a.exact_bits)
                          : c;
        double ves = exact && a.exact_stack_bits >= 0
                         ? std::min(c, 27.0 + (double)a.exact_stack_bits)
                         : c;
        adm28 += v28; adm27 += v27;
        adm_exact += ve;
        auto& t = per_track[it->second.track];
        t[0] += c; t[1] += v27; t[5] += v28;
        if (a.has_bundle) {
            cur_b += c; adm27_b += v27;
            adm_bundle += vb; adm_stack += vs; adm_union += vu;
            adm_exact_stack += ves;
            res_b += it->second.n; ++leaves_b;
            if (exact && a.exact_bundle_bits >= 0) {
                // Exact union: mode-3 header 27 + 1 submode
                // bit + exact range-coded payload, per leaf
                // against ideal current (mixed; exact current
                // total is printed by the wave3 probe).
                double vu_exact = std::min(
                    {c, 28.0 + (double)a.exact_bits,
                     28.0 + (double)a.exact_bundle_bits});
                union_exact_bits += (int64_t)std::llround(vu_exact);
                bundle_exact_var_bits += 27 + a.exact_bundle_bits;
            }
            auto& tb = per_track_b[it->second.track];
            tb[0] += c; tb[1] += v27; tb[2] += vb; tb[3] += vs;
            tb[4] += vu; tb[5] += v28;
        }
    }
    if (leaf_dump_path) {
        FILE* lf = std::fopen(leaf_dump_path, "w");
        if (!lf) { std::perror(leaf_dump_path); return 1; }
        std::fprintf(lf, "leaf_id,track,exact_mlp_payload_bits,"
                         "exact_bundle_payload_bits\n");
        std::vector<int32_t> ids;
        for (auto& [id, a] : per) ids.push_back(id);
        std::sort(ids.begin(), ids.end());
        for (int32_t id : ids) {
            const Acc& a = per[id];
            std::fprintf(lf, "%d,%s,%lld,%lld\n", id,
                         leaves[id].track.c_str(),
                         (long long)a.exact_bits,
                         (long long)a.exact_bundle_bits);
        }
        std::fclose(lf);
    }
    auto report = [&](const char* name, double adm, int idx,
                      double denom = 0,
                      const std::map<std::string,
                                     std::array<double, 6>>*
                          tracks = nullptr) {
        if (denom == 0) denom = cur;
        if (!tracks) tracks = &per_track;
        int wins = 0;
        double best = 1e9, worst = -1e9;
        std::string bt, wt;
        for (auto& [tn, t] : *tracks) {
            if (t[idx] < t[0] - 0.5) ++wins;
            double pct = (t[idx] / t[0] - 1) * 100;
            if (pct < best) { best = pct; bt = tn; }
            if (pct > worst) { worst = pct; wt = tn; }
        }
        std::printf(
            "RESULT %s eval=%s: %+.4f%% wins %d/%zu range "
            "%+.3f%% (%s) .. %+.3f%% (%s) bpr %.4f leaves %zu "
            "res %ld rows %ld\n",
            name, split.c_str(), (adm / denom - 1) * 100, wins,
            tracks->size(), best, bt.c_str(), worst, wt.c_str(),
            cur / res, per.size(), res, total);
    };
    report("mlp_int_flag28", adm28, 5);
    report("mlp_int_mode3", adm27, 1);
    if (exact) std::printf("RESULT mlp_int_exact_mode3 "
                           "eval=%s: %+.4f%% (exact payload vs "
                           "ideal current, mixed accounting)\n",
                           split.c_str(), (adm_exact / cur - 1) * 100);
    if (bundle_path) {
        std::printf("BUNDLE_POP leaves %zu tracks %zu res %ld "
                    "current_bits %.0f\n",
                    leaves_b, per_track_b.size(), res_b, cur_b);
        report("mlp_int_mode3_bundlepop", adm27_b, 1, cur_b,
               &per_track_b);
        report("bundle_mode3", adm_bundle, 2, cur_b,
               &per_track_b);
        report("stack_mode3", adm_stack, 3, cur_b, &per_track_b);
        report("union_submode", adm_union, 4, cur_b,
               &per_track_b);
        if (exact)
            std::printf("RESULT stack_exact_mode3 eval=%s: "
                        "%+.4f%% (exact payload vs ideal current, "
                        "mixed accounting)\n",
                        split.c_str(),
                        (adm_exact_stack / cur_b - 1) * 100);
        if (exact)
            std::printf("RESULT union_exact_bits %lld "
                        "bundle_exact_var_bits %lld "
                        "ideal_current_bits %.0f "
                        "union_exact_vs_ideal %+.4f%%\n",
                        (long long)union_exact_bits,
                        (long long)bundle_exact_var_bits, cur_b,
                        (union_exact_bits / cur_b - 1) * 100);
        std::printf("ALIGN bundle mismatches %lld\n",
                    (long long)align_bad);
    }
    std::printf(
        "STATS max|acc| %lld %lld %lld (bounds 1040384 "
        "33292288 33292288) delta_q9 %d..%d clamp_hits %lld\n",
        (long long)stats.max_acc[0], (long long)stats.max_acc[1],
        (long long)stats.max_acc[2], stats.dmin, stats.dmax,
        (long long)stats.clamp_hits);
    return 0;
}
