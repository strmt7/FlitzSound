// Pooled archive v1 measurement engine (docs/POOL.md, docs/PLAN.md
// item 3). Original clean-room prototype code for FlitzSound.
//
// Mechanism under test: ONE shared statistical state for a pool of
// songs -- an int8 logit-delta table applied as an extra odds-scaling
// stage after the shipped method-3 enhanced (+cross-channel on
// stream 1) probabilities. The table is trained on the pool itself
// (memorization is the pool mechanism, docs/POOL.md) with shrinkage
// toward zero delta, i.e. hierarchical shrinkage toward the shipped
// generic tables, which remain in place underneath. Pool profile
// signalling design: method-3 u2 mode 3 (refused standalone) means
// "enhanced(+cross) + pool delta" inside a pool archive, so exact
// per-leaf admission against every standalone method costs zero
// extra header bits. The shared table bytes and the .flpool
// container overhead (tools/pool_container.py layout) are charged
// once to the pool total; the archive is admitted only if the
// charged total is strictly smaller than standalone, otherwise
// tracks stay standalone (exact-size admission, standalone fallback).
//
// Pre-committed grid (recorded before measurement, all cells
// reported, no cherry-picking):
//   keys:  K1 (p32 x plane24 x self2)            1,536 cells
//          K2 (K1 x local-max8)                 12,288 cells [headline]
//          K3 (K2 x stream2)                    24,576 cells
//          K5 (p64 x plane24 x self2 x lm8)     24,576 cells
//   alpha (shrinkage pseudo-counts): K2 sweep 10/100/1000/10000,
//          other keys alpha=100 (the shipped-table recipe).
//   hierarchical: K1 parent alpha=100, K2 child residual
//          alpha=1000, stored as one summed K2 table (in-pool only).
//   headline variant: K2 alpha=100.
// Gate (docs/PLAN.md): a pool claim needs leave-one-track-out
// saving that beats the other-artist control at equal training-set
// size and survives table+container charging; 0.1% to continue,
// 0.25% to integrate. In-pool (self-inclusive) numbers are the
// archive accounting, never the claim on their own.
//
// Population: effort-5 residual dumps (--dump-residuals JSONL, all
// leaves uncapped) of licence-verified corpus excerpts; first
// measurement on the extra3+extra4 3 s crops (78 tracks) used for
// the enhanced+cross integration, so the standalone baseline is
// the current shipped model replicated exactly (integer adaptation,
// shipped correction/local-max/cross tables, logit/sigmoid LUTs).
// Entropy accounting: ideal arithmetic bits + exact method headers
// (27 bits method 3, exact Rice/partitioned, 19 + ideal method 1),
// the same accounting as tools/joint_cross_probe.cpp; predictor /
// frame / tag bytes are identical pool vs standalone and excluded,
// container overhead is charged in full with no credit for the
// per-file headers a pool replaces (conservative against pooling).
//
// Usage:
//   pool_archive_v1 build-cache <dumpdir> <meta.tsv> <cachedir>
//   pool_archive_v1 eval <cachedir> <out.json>
// meta.tsv columns: stem <TAB> performer <TAB> split <TAB> slice.
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/pool_archive_v1.cpp -o /tmp/pool_archive_v1
#include "flitzsound/correction_table.hpp"
#include "flitzsound/cross_localmax_table.hpp"
#include "flitzsound/enhanced_tables.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
namespace {

constexpr int kK1 = 32 * 24 * 2;        // 1536
constexpr int kK2 = kK1 * 8;            // 12288
constexpr int kK3 = kK2 * 2;            // 24576
constexpr int kK5 = 64 * 24 * 2 * 8;    // 24576
constexpr double kHeaderBp = 27.0;      // method 3: u2+u6+u2+ue(len)

// ---------- small utilities ----------
std::vector<std::string> split_tab(const std::string& s) {
    std::vector<std::string> out;
    size_t b = 0;
    while (true) {
        size_t p = s.find('\t', b);
        if (p == std::string::npos) { out.push_back(s.substr(b)); break; }
        out.push_back(s.substr(b, p - b));
        b = p + 1;
    }
    return out;
}
int64_t parse_int_after(const std::string& s, const char* key) {
    size_t p = s.find(key);
    if (p == std::string::npos) return 0;
    p += std::strlen(key);
    bool neg = false;
    if (s[p] == '-') { neg = true; ++p; }
    int64_t v = 0;
    while (p < s.size() && std::isdigit((unsigned char)s[p]))
        v = v * 10 + (s[p++] - '0');
    return neg ? -v : v;
}
std::string json_escape(const std::string& s) {
    std::string o;
    for (char c : s) {
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if ((unsigned char)c < 0x20) o += ' ';
        else o += c;
    }
    return o;
}

// ---------- exact coder replication ----------
struct AdaptiveProb {
    uint32_t p1 = 16384;
    void update(int bit, int rate_shift = 5) {
        if (bit) {
            p1 += (32768 - p1) >> rate_shift;
            if (p1 > 32767) p1 = 32767;
        } else {
            p1 -= p1 >> rate_shift;
            if (!p1) p1 = 1;
        }
    }
};
extern uint16_t DELTA_LUT[256][32768];
struct CountState {
    uint16_t c0 = 0, c1 = 0;
    int prob() const {
        // Exact rational (20*c1+1)/(20*(c0+c1)+2), LUT over the
        // reachable count range (halving keeps c0+c1 <= 257).
        static const std::array<std::array<uint16_t, 258>, 258> lut = [] {
            std::array<std::array<uint16_t, 258>, 258> t{};
            for (int a = 0; a < 258; ++a)
                for (int b = 0; b < 258; ++b) {
                    uint64_t num = (20ull * b + 1) * 32768;
                    uint64_t den = 20ull * (a + b) + 2;
                    t[a][b] = (uint16_t)std::max<uint64_t>(
                        1, std::min<uint64_t>(32767, num / den));
                }
            return t;
        }();
        return lut[c0][c1];
    }
    void update(int bit) {
        if (bit) { if (c1 < 60000) ++c1; }
        else { if (c0 < 60000) ++c0; }
        if (c0 + c1 > 256) { c0 >>= 1; c1 >>= 1; }
    }
    int state_id(int last) const {
        return (std::min<int>(c0, 15) * 16 + std::min<int>(c1, 15)) * 2 + last;
    }
};
struct WindowMax {
    int counts[64] = {};
    int cur_max = 0;
    void reset(const std::vector<int>& bw) {
        std::memset(counts, 0, sizeof counts);
        cur_max = 0;
        const int n = (int)bw.size();
        for (int j = 1; j <= 8 && j < n; ++j) add(bw[j]);
    }
    void add(int v) { ++counts[v]; if (v > cur_max) cur_max = v; }
    void remove(int v) {
        if (--counts[v] == 0 && v == cur_max)
            while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
    }
    void advance(const std::vector<int>& bw, int i) {
        const int n = (int)bw.size();
        if (i - 8 >= 0) remove(bw[i - 8]);
        add(bw[i]);
        if (i + 1 < n) remove(bw[i + 1]);
        if (i + 1 + 8 < n) add(bw[i + 1 + 8]);
    }
    int bucket(int plane) const {
        return std::max(0, std::min(7, cur_max - plane - 1));
    }
};

double LOGCOST[32768][2];
uint16_t DELTA_LUT[256][32768];
// DELTA_LUT[dq + 128][p] = odds-scaled p (declared above).
int odds_scale(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    const uint64_t factor =
        flitzsound::detail::kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = (uint64_t)p * factor;
    uint64_t out = (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
bool init_luts() {
    for (int p = 1; p < 32768; ++p) {
        LOGCOST[p][1] = -std::log2(p / 32768.0);
        LOGCOST[p][0] = -std::log2(1.0 - p / 32768.0);
    }
    LOGCOST[0][0] = LOGCOST[0][1] = 0.0;
    for (int dq = -127; dq <= 127; ++dq)
        for (int p = 0; p < 32768; ++p)
            DELTA_LUT[dq + 128][p] = (uint16_t)odds_scale(p, dq);
    return true;
}

// Exact other-method bits (Rice / partitioned exact, arith ideal).
size_t best_rice_bits(const int64_t* data, size_t count) {
    if (count == 0) return 0;
    double mean = 0;
    for (size_t i = 0; i < count; ++i) {
        const int64_t r = data[i];
        mean += (double)(r >= 0 ? (uint64_t)r : (uint64_t)(-(r + 1)) + 1);
    }
    mean /= (double)count;
    int k = mean > 0.5 ? (int)std::floor(std::log2(mean)) : 0;
    k = std::max(0, std::min(30, k));
    size_t best = SIZE_MAX;
    for (int cand = k - 1; cand <= k + 1; ++cand) {
        if (cand < 0 || cand > 30) continue;
        size_t bits = 0;
        for (size_t i = 0; i < count; ++i) {
            const int64_t r = data[i];
            const uint64_t mag =
                r >= 0 ? (uint64_t)r : (uint64_t)(-(r + 1)) + 1;
            const uint64_t mapped = mag * 2 - (r < 0 ? 1 : 0);
            bits += (size_t)(mapped >> cand) + 1 + (size_t)cand;
        }
        best = std::min(best, bits);
    }
    return best;
}
double other_method_bits(const std::vector<int64_t>& r) {
    double best = 7.0 + (double)best_rice_bits(r.data(), r.size());
    if (r.size() >= 256) {
        for (int order = 1; order <= 6; ++order) {
            const size_t partitions = size_t{1} << order;
            if (r.size() / partitions < 32) break;
            const size_t part_len = r.size() / partitions;
            double bits = 2 + 3 + (double)partitions * 5;
            for (size_t part = 0; part < partitions; ++part) {
                const size_t begin = part * part_len;
                const size_t end =
                    part + 1 == partitions ? r.size() : begin + part_len;
                bits += (double)best_rice_bits(r.data() + begin, end - begin);
            }
            best = std::min(best, bits);
        }
    }
    AdaptiveProb zero[28], sign[28], length_bit[28][12], suffix_bit[16];
    int64_t ema_q8 = 256;
    double bits = 19.0;
    auto cost = [](uint32_t p1, int bit) {
        const double p = p1 / 32768.0;
        return -std::log2(bit ? p : 1.0 - p);
    };
    for (int64_t v : r) {
        const uint64_t bv = (uint64_t)(ema_q8 >> 8) + 1;
        const int b = std::min(27, std::bit_width(bv) - 1);
        const int is_zero = v == 0 ? 1 : 0;
        bits += cost(zero[b].p1, is_zero);
        zero[b].update(is_zero);
        if (!is_zero) {
            const int sign_bit = v < 0 ? 1 : 0;
            bits += cost(sign[b].p1, sign_bit);
            sign[b].update(sign_bit);
            const uint64_t code_num = (uint64_t)(v >= 0 ? v : -v);
            const int length = std::bit_width(code_num) - 1;
            for (int i = 0; i < length; ++i) {
                AdaptiveProb& c = length_bit[b][std::min(i, 11)];
                bits += cost(c.p1, 0);
                c.update(0);
            }
            AdaptiveProb& c = length_bit[b][std::min(length, 11)];
            bits += cost(c.p1, 1);
            c.update(1);
            for (int i = length - 1; i >= 0; --i) {
                const int bit = (int)((code_num >> i) & 1u);
                AdaptiveProb& s = suffix_bit[std::min(i, 15)];
                bits += cost(s.p1, bit);
                s.update(bit);
            }
        }
        uint64_t mag = v >= 0 ? (uint64_t)v : (uint64_t)(-(v + 1)) + 1;
        if (mag > (1ull << 54)) mag = 1ull << 54;
        ema_q8 += ((int64_t)(mag << 8) - ema_q8) >> 5;
        if (ema_q8 < 0) ema_q8 = 0;
    }
    return std::min(best, bits);
}

// One enhanced-model state (mode 1, or mode 2 when cross != nullptr).
struct EnhState {
    AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16], cross[24][17];
    AdaptiveProb isse[24][16][8];
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    bool cross_enabled = false;
    EnhState() {
        for (int b = 0; b < 24; ++b)
            for (int pb = 0; pb < 16; ++pb) {
                sse[b][pb].p1 = (uint32_t)(pb * 2048 + 1024);
                for (int h = 0; h < 8; ++h)
                    isse[b][pb][h].p1 = (uint32_t)(pb * 2048 + 1024);
            }
        for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    }
    // Pending state for update(), mirroring codec.cpp BitplaneModel.
    AdaptiveProb *pend_prob, *pend_second, *pend_sse, *pend_isse, *pend_cross;
    int pend_bucket, pend_cidx, pend_pmb, pend_sid, pend_p;
    int32_t pend_ix;
    int probability(int bucket, int self_sig, int cidx, int pmb,
                    int lm_bucket, int cross_bucket) {
        AdaptiveProb& prob =
            ctx[bucket][self_sig][(cidx >> 1) & 1][cidx & 1];
        AdaptiveProb& second = ctx2[bucket][pmb];
        const int pb = std::min(15, (int)(prob.p1 >> 11));
        pend_prob = &prob;
        pend_second = &second;
        pend_sse = &sse[bucket][pb];
        pend_isse = &isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
        pend_cross = nullptr;
        pend_bucket = bucket;
        pend_cidx = cidx;
        pend_pmb = pmb;
        int p_mix;
        if (cross_enabled) {
            pend_cross = &cross[bucket][cross_bucket];
            p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                     cs_ctx2[bucket][pmb].prob() +
                     (int)pend_isse->p1 + 2 * (int)pend_cross->p1) / 6;
        } else {
            p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                     cs_ctx2[bucket][pmb].prob() +
                     (int)pend_isse->p1) >> 2;
        }
        p_mix = std::max(1, std::min(32767, p_mix));
        pend_sid = cs_ctx[bucket][cidx].state_id(last_ctx[bucket][cidx]);
        pend_ix = flitzsound::detail::kLogitQ12[p_mix];
        int64_t a_q12 = ((int64_t)iw0[pend_sid] * pend_ix >> 16) +
                        (iw1[pend_sid] >> 4);
        a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
        p_mix = flitzsound::detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
        pend_p = p_mix;
        const int p_corr = DELTA_LUT[
            flitzsound::detail::kCorrectionDeltaQ[p_mix >> 10][bucket]
                                                 [self_sig] + 128][p_mix];
        return DELTA_LUT[
            (cross_enabled
                 ? flitzsound::detail::kCrossLocalMaxDeltaQ[p_mix >> 10]
                                                           [bucket][self_sig]
                                                           [lm_bucket]
                 : flitzsound::detail::kLocalMaxDeltaQ[p_mix >> 10][bucket]
                                                      [self_sig][lm_bucket]) +
            128][p_corr];
    }
    void update(int bit) {
        pend_prob->update(bit, 6);
        pend_second->update(bit, 6);
        pend_sse->update(bit, 6);
        pend_isse->update(bit);
        if (pend_cross) pend_cross->update(bit);
        const int64_t err_q12 = (pend_p >> 3) - (bit ? 4096 : 0);
        iw1[pend_sid] -= (int32_t)(err_q12 * 4 / 50);
        iw0[pend_sid] -= (int32_t)(err_q12 * pend_ix / 51200);
        iw0[pend_sid] = std::max(0, std::min(262144, iw0[pend_sid]));
        iw1[pend_sid] =
            std::max(-262144, std::min(262144, iw1[pend_sid]));
        cs_ctx[pend_bucket][pend_cidx].update(bit);
        cs_ctx2[pend_bucket][pend_pmb].update(bit);
        last_ctx[pend_bucket][pend_cidx] = (uint8_t)bit;
        hist_ctx[pend_bucket][pend_cidx] = (uint16_t)(
            ((hist_ctx[pend_bucket][pend_cidx] << 1) | bit) & 0xFFFF);
    }
};
// Plain model state (mode 0; plain_corr = previous correction model).
struct PlainState {
    AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16];
    PlainState() {
        for (int b = 0; b < 24; ++b)
            for (int pb = 0; pb < 16; ++pb)
                sse[b][pb].p1 = (uint32_t)(pb * 2048 + 1024);
    }
    AdaptiveProb *pend_prob, *pend_second, *pend_sse;
    int probability(int bucket, int self_sig, int cidx, int pmb) {
        AdaptiveProb& prob =
            ctx[bucket][self_sig][(cidx >> 1) & 1][cidx & 1];
        AdaptiveProb& second = ctx2[bucket][pmb];
        pend_prob = &prob;
        pend_second = &second;
        pend_sse = &sse[bucket][std::min(15, (int)(prob.p1 >> 11))];
        return (int)((2 * prob.p1 + second.p1 + pend_sse->p1) >> 2);
    }
    void update(int bit) {
        pend_prob->update(bit, 5);
        pend_second->update(bit, 5);
        pend_sse->update(bit, 5);
    }
};

// ---------- cache ----------
struct LeafRec {
    double other = 0, plain = 0, plain_corr = 0, enh = 0, cross = 0;
    uint64_t row_begin = 0;
    uint32_t row_count = 0, residuals = 0;
    uint8_t stream = 0, bp = 0;
    double standalone() const {
        double b = other;
        if (bp)
            b = std::min(b, kHeaderBp + std::min({plain, enh, cross}));
        return b;
    }
};
struct Agg {
    uint64_t n = 0, ones = 0;
    double psum = 0.0;
};
struct TrackMeta {
    std::string stem, performer, split, slice;
};
struct TrackCache {
    TrackMeta meta;
    std::vector<LeafRec> leaves;
    std::vector<Agg> stats_k3, stats_k5;  // sufficient statistics
    uint64_t residuals = 0, rows = 0;
    double standalone_bits = 0, prev_bits = 0, enh_bits = 0, cross_bits = 0;
    std::string cache_path;
    uint64_t rows_offset = 0;  // byte offset of rows in cache file
};

struct DumpLeaf {
    std::vector<int64_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    size_t seg_off = 0;
};

TrackCache build_one(const std::string& dump_path, const TrackMeta& meta,
                     const std::string& cache_path) {
    std::vector<DumpLeaf> leaves;
    std::ifstream in(dump_path);
    std::string line;
    while (std::getline(in, line)) {
        size_t p = line.find("\"coded_residuals\":[");
        if (p == std::string::npos) continue;
        DumpLeaf lf;
        lf.frame = (int)parse_int_after(line, "\"frame\":");
        lf.stream = (int)parse_int_after(line, "\"stream\":");
        lf.seg_off = (size_t)parse_int_after(line, "\"segment_offset\":");
        lf.warmup = (int)parse_int_after(line, "\"warmup\":");
        lf.method = (int)parse_int_after(line, "\"entropy_method\":");
        const char* s = line.c_str() + p + 19;
        while (*s && *s != ']') {
            char* end;
            long long v = std::strtoll(s, &end, 10);
            if (end == s) break;
            lf.r.push_back(v);
            s = end;
            if (*s == ',') ++s;
        }
        if (!lf.r.empty()) leaves.push_back(std::move(lf));
    }
    // Cross residuals from stream 0, by frame and sample index.
    std::map<int, std::vector<uint64_t>> cross_z;
    std::map<int, std::vector<char>> cross_known;
    for (auto& lf : leaves) {
        if (lf.stream != 0 || lf.method < 0) continue;
        auto& zv = cross_z[lf.frame];
        auto& kv = cross_known[lf.frame];
        size_t need = lf.seg_off + lf.warmup + lf.r.size();
        if (zv.size() < need) { zv.resize(need, 0); kv.resize(need, 0); }
        for (size_t i = 0; i < lf.r.size(); ++i) {
            size_t idx = lf.seg_off + lf.warmup + i;
            int64_t r = lf.r[i];
            zv[idx] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
            kv[idx] = 1;
        }
    }

    TrackCache tc;
    tc.meta = meta;
    tc.cache_path = cache_path;
    tc.stats_k3.assign(kK3, Agg{});
    tc.stats_k5.assign(kK5, Agg{});
    std::vector<uint32_t> rows;
    rows.reserve(1 << 20);

    for (auto& lf : leaves) {
        LeafRec rec;
        rec.other = other_method_bits(lf.r);
        rec.residuals = (uint32_t)lf.r.size();
        rec.stream = (uint8_t)lf.stream;
        rec.bp = lf.r.size() >= 256 ? 1 : 0;
        tc.residuals += lf.r.size();
        if (rec.bp) {
            const size_t n = lf.r.size();
            std::vector<uint64_t> z(n);
            std::vector<int> bw(n);
            uint64_t max_z = 0;
            for (size_t i = 0; i < n; ++i) {
                const int64_t r = lf.r[i];
                z[i] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
                bw[i] = std::bit_width(z[i]);
                max_z = std::max(max_z, z[i]);
            }
            const int max_plane =
                max_z == 0 ? 0 : std::bit_width(max_z) - 1;
            PlainState plain;
            EnhState enh, cross;
            cross.cross_enabled = true;
            const bool do_cross = lf.stream == 1;
            std::vector<uint8_t> sig(n, 0);
            WindowMax wm;
            rec.row_begin = rows.size();
            for (int plane = max_plane; plane >= 0; --plane) {
                const int bucket = std::min(plane, 23);
                wm.reset(bw);
                int prev_sig = 0;
                uint64_t prev_z = 0;
                for (size_t i = 0; i < n; ++i) {
                    const int bit = (int)((z[i] >> plane) & 1u);
                    const int self_sig = sig[i];
                    const int next_sig = i + 1 < n ? sig[i + 1] : 0;
                    const int cidx =
                        self_sig * 4 + prev_sig * 2 + next_sig;
                    const int pmb = std::min(
                        7, std::bit_width(prev_z >> (plane + 1)));
                    const int lm = wm.bucket(plane);
                    // Plain + previous correction model.
                    int p_plain =
                        plain.probability(bucket, self_sig, cidx, pmb);
                    rec.plain += LOGCOST[std::max(1, std::min(32767, p_plain))][bit];
                    int p_pc = DELTA_LUT[
                        flitzsound::detail::kCorrectionDeltaQ[p_plain >> 10]
                                                             [bucket]
                                                             [self_sig] +
                        128][p_plain];
                    rec.plain_corr += LOGCOST[p_pc][bit];
                    plain.update(bit);
                    // Enhanced.
                    int p_enh = enh.probability(bucket, self_sig, cidx,
                                                pmb, lm, 16);
                    rec.enh += LOGCOST[p_enh][bit];
                    enh.update(bit);
                    // Enhanced + cross (stream 1); pool base p_final.
                    int p_final = p_enh;
                    if (do_cross) {
                        int cb = 16;
                        auto it = cross_z.find(lf.frame);
                        if (it != cross_z.end()) {
                            size_t idx = lf.seg_off + lf.warmup + i;
                            if (idx < it->second.size() &&
                                cross_known.at(lf.frame)[idx]) {
                                uint64_t cz = it->second[idx];
                                int mag = std::min(
                                    7, std::bit_width(cz >> (plane + 1)));
                                cb = mag * 2 + (int)((cz >> plane) & 1u);
                            }
                        }
                        p_final = cross.probability(bucket, self_sig, cidx,
                                                    pmb, lm, cb);
                        rec.cross += LOGCOST[p_final][bit];
                        cross.update(bit);
                    } else {
                        rec.cross = rec.enh;
                    }
                    // Cache pool row + sufficient statistics.
                    rows.push_back((uint32_t)p_final |
                                   ((uint32_t)bit << 15) |
                                   ((uint32_t)bucket << 16) |
                                   ((uint32_t)self_sig << 21) |
                                   ((uint32_t)lm << 22) |
                                   ((uint32_t)lf.stream << 25));
                    int cell_k1 = ((p_final >> 10) * 24 + bucket) * 2 + self_sig;
                    int cell_k3 = (cell_k1 * 8 + lm) * 2 + lf.stream;
                    Agg& a3 = tc.stats_k3[cell_k3];
                    ++a3.n; a3.ones += bit; a3.psum += p_final / 32768.0;
                    int cell_k5 = (((p_final >> 9) * 24 + bucket) * 2 +
                                   self_sig) * 8 + lm;
                    Agg& a5 = tc.stats_k5[cell_k5];
                    ++a5.n; a5.ones += bit; a5.psum += p_final / 32768.0;
                    if (bit) sig[i] = 1;
                    prev_sig = sig[i];
                    prev_z = z[i];
                    wm.advance(bw, (int)i);
                }
            }
            rec.row_count = (uint32_t)(rows.size() - rec.row_begin);
        }
        tc.standalone_bits += rec.standalone();
        double prev = rec.other, enhb = rec.other, crossb = rec.other;
        if (rec.bp) {
            prev = std::min(prev, 26.0 + std::min(rec.plain, rec.plain_corr));
            enhb = std::min({rec.other, 26.0 + rec.plain, 26.0 + rec.enh});
            crossb = std::min(enhb, 27.0 + rec.cross);
        }
        tc.prev_bits += prev;
        tc.enh_bits += enhb;
        tc.cross_bits += crossb;
        tc.leaves.push_back(rec);
    }
    tc.rows = rows.size();

    // Write cache: header, leaves, rows, stats. Fixed layout.
    std::ofstream out(cache_path, std::ios::binary);
    auto w = [&](const void* p, size_t n) { out.write((const char*)p, n); };
    char magic[16] = "POOLCACHE1";
    w(magic, 16);
    uint64_t nl = tc.leaves.size(), nr = rows.size();
    w(&nl, 8); w(&nr, 8);
    for (auto& rec : tc.leaves) {
        w(&rec.other, 8); w(&rec.plain, 8); w(&rec.plain_corr, 8);
        w(&rec.enh, 8); w(&rec.cross, 8);
        w(&rec.row_begin, 8); w(&rec.row_count, 4); w(&rec.residuals, 4);
        w(&rec.stream, 1); w(&rec.bp, 1);
        char pad[6] = {}; w(pad, 6);
    }
    tc.rows_offset = 32 + nl * 64;
    w(rows.data(), rows.size() * 4);
    for (auto* stats : {&tc.stats_k3, &tc.stats_k5})
        for (auto& a : *stats) { w(&a.n, 8); w(&a.ones, 8); w(&a.psum, 8); }
    return tc;
}

TrackCache load_cache(const TrackMeta& meta, const std::string& path,
                      bool with_stats) {
    TrackCache tc;
    tc.meta = meta;
    tc.cache_path = path;
    std::ifstream in(path, std::ios::binary);
    char magic[16];
    in.read(magic, 16);
    uint64_t nl = 0, nr = 0;
    in.read((char*)&nl, 8); in.read((char*)&nr, 8);
    tc.rows = nr;
    tc.leaves.resize(nl);
    for (auto& rec : tc.leaves) {
        in.read((char*)&rec.other, 8); in.read((char*)&rec.plain, 8);
        in.read((char*)&rec.plain_corr, 8); in.read((char*)&rec.enh, 8);
        in.read((char*)&rec.cross, 8);
        in.read((char*)&rec.row_begin, 8); in.read((char*)&rec.row_count, 4);
        in.read((char*)&rec.residuals, 4);
        in.read((char*)&rec.stream, 1); in.read((char*)&rec.bp, 1);
        char pad[6]; in.read(pad, 6);
        tc.residuals += rec.residuals;
        tc.standalone_bits += rec.standalone();
        double prev = rec.other, enhb = rec.other, crossb = rec.other;
        if (rec.bp) {
            prev = std::min(prev, 26.0 + std::min(rec.plain, rec.plain_corr));
            enhb = std::min({rec.other, 26.0 + rec.plain, 26.0 + rec.enh});
            crossb = std::min(enhb, 27.0 + rec.cross);
        }
        tc.prev_bits += prev; tc.enh_bits += enhb; tc.cross_bits += crossb;
    }
    tc.rows_offset = 32 + nl * 64;
    if (with_stats) {
        in.seekg((std::streamoff)(tc.rows_offset + nr * 4));
        for (auto* stats : {&tc.stats_k3, &tc.stats_k5}) {
            stats->resize(stats == &tc.stats_k3 ? kK3 : kK5);
            for (auto& a : *stats) {
                in.read((char*)&a.n, 8); in.read((char*)&a.ones, 8);
                in.read((char*)&a.psum, 8);
            }
        }
    }
    return tc;
}

std::vector<uint32_t> load_rows(const TrackCache& tc) {
    std::vector<uint32_t> rows(tc.rows);
    std::ifstream in(tc.cache_path, std::ios::binary);
    in.seekg((std::streamoff)tc.rows_offset);
    in.read((char*)rows.data(), rows.size() * 4);
    return rows;
}

// ---------- tables ----------
enum class Key { K1, K2, K3, K5 };
int key_cells(Key k) {
    return k == Key::K1 ? kK1 : k == Key::K2 ? kK2 : kK3;
}
inline int row_cell(uint32_t row, Key k) {
    int p = row & 0x7FFF;
    int bucket = (row >> 16) & 31;
    int self = (row >> 21) & 1;
    int lm = (row >> 22) & 7;
    int stream = (row >> 25) & 1;
    if (k == Key::K5)
        return (((p >> 9) * 24 + bucket) * 2 + self) * 8 + lm;
    int k1 = ((p >> 10) * 24 + bucket) * 2 + self;
    if (k == Key::K1) return k1;
    int k2 = k1 * 8 + lm;
    if (k == Key::K2) return k2;
    return k2 * 2 + stream;
}
std::vector<Agg> sum_stats(const std::vector<const TrackCache*>& tracks,
                           Key k) {
    std::vector<Agg> agg(key_cells(k));
    for (auto* t : tracks) {
        if (k == Key::K5) {
            for (int i = 0; i < kK5; ++i) {
                agg[i].n += t->stats_k5[i].n;
                agg[i].ones += t->stats_k5[i].ones;
                agg[i].psum += t->stats_k5[i].psum;
            }
        } else {
            // K3 stored; K2 = sum over stream, K1 = sum over lm+stream.
            int div = k == Key::K3 ? 1 : k == Key::K2 ? 2 : 16;
            for (int i = 0; i < kK3; ++i) {
                Agg& a = agg[i / div];
                a.n += t->stats_k3[i].n;
                a.ones += t->stats_k3[i].ones;
                a.psum += t->stats_k3[i].psum;
            }
        }
    }
    return agg;
}
std::vector<int8_t> deltas_from(const std::vector<Agg>& agg, double alpha) {
    std::vector<int8_t> dq(agg.size(), 0);
    for (size_t i = 0; i < agg.size(); ++i) {
        if (agg[i].n == 0) continue;
        double mean_p = agg[i].psum / (double)agg[i].n;
        mean_p = std::min(1 - 1e-6, std::max(1e-6, mean_p));
        double freq = ((double)agg[i].ones + alpha * mean_p) /
                      ((double)agg[i].n + alpha);
        freq = std::min(1 - 1e-6, std::max(1e-6, freq));
        double delta = std::log(freq / (1 - freq)) -
                       std::log(mean_p / (1 - mean_p));
        delta = std::max(-2.0, std::min(2.0, delta));
        dq[i] = (int8_t)std::max(-127, std::min(127,
                                                (int)std::round(delta * 64)));
    }
    return dq;
}
struct Table {
    std::string label;
    Key key;
    std::vector<int8_t> delta;
    int bytes() const { return (int)delta.size(); }
};
Table train_table(const std::vector<const TrackCache*>& tracks, Key k,
                  double alpha, const std::string& label) {
    return Table{label, k, deltas_from(sum_stats(tracks, k), alpha)};
}
// Hierarchical: K1 parent (alpha 100) + K2 child residual (alpha
// 1000), stored as one summed K2 table. Child statistics are exact:
// streamed over pool rows with p adjusted by the parent delta.
Table train_hierarchical(const std::vector<const TrackCache*>& tracks) {
    auto parent = train_table(tracks, Key::K1, 100.0, "parent");
    std::vector<Agg> agg(kK2);
    for (auto* t : tracks) {
        auto rows = load_rows(*t);
        for (uint32_t row : rows) {
            int p = row & 0x7FFF;
            int bit = (row >> 15) & 1;
            int pp = DELTA_LUT[parent.delta[row_cell(row, Key::K1)] + 128][p];
            Agg& a = agg[row_cell(row, Key::K2)];
            ++a.n; a.ones += bit; a.psum += pp / 32768.0;
        }
    }
    auto child = deltas_from(agg, 1000.0);
    std::vector<int8_t> total(kK2);
    for (int i = 0; i < kK2; ++i) {
        int v = parent.delta[i / 8] + child[i];
        total[i] = (int8_t)std::max(-127, std::min(127, v));
    }
    return Table{"hier-K1a100+K2a1000", Key::K2, total};
}

// Evaluate tables on tracks: per track, per table, gross saving bits
// vs standalone with exact per-leaf admission (pool leaf option
// added; never worse per leaf). Also returns pool-mode leaf wins.
struct EvalOut {
    std::vector<std::vector<double>> saving;  // [track][table]
    std::vector<std::vector<int>> leaf_wins;
};
EvalOut eval_tables(const std::vector<const TrackCache*>& tracks,
                    const std::vector<Table>& tables) {
    EvalOut out;
    out.saving.assign(tracks.size(), std::vector<double>(tables.size(), 0.0));
    out.leaf_wins.assign(tracks.size(), std::vector<int>(tables.size(), 0));
#pragma omp parallel for schedule(dynamic)
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        const TrackCache& tc = *tracks[ti];
        auto rows = load_rows(tc);
        std::vector<double> leaf_pool(tables.size());
        for (auto& rec : tc.leaves) {
            if (!rec.bp) continue;
            std::fill(leaf_pool.begin(), leaf_pool.end(), 0.0);
            const uint32_t* rptr = rows.data() + rec.row_begin;
            for (uint32_t ri = 0; ri < rec.row_count; ++ri) {
                uint32_t row = rptr[ri];
                int p = row & 0x7FFF;
                int bit = (row >> 15) & 1;
                // Cell indices for every key, computed once per row.
                int bucket = (row >> 16) & 31;
                int self = (row >> 21) & 1;
                int lm = (row >> 22) & 7;
                int stream = (row >> 25) & 1;
                int c1 = ((p >> 10) * 24 + bucket) * 2 + self;
                int c2 = c1 * 8 + lm;
                int cells[4] = {c1, c2, c2 * 2 + stream,
                                (((p >> 9) * 24 + bucket) * 2 + self) * 8 + lm};
                for (size_t tb = 0; tb < tables.size(); ++tb) {
                    int cell = cells[(int)tables[tb].key];
                    int dq = tables[tb].delta[cell];
                    int pp = DELTA_LUT[dq + 128][p];
                    leaf_pool[tb] += LOGCOST[pp][bit];
                }
            }
            double standalone = rec.standalone();
            for (size_t tb = 0; tb < tables.size(); ++tb) {
                double pool_leaf = kHeaderBp + leaf_pool[tb];
                if (pool_leaf < standalone) {
                    out.saving[ti][tb] += standalone - pool_leaf;
                    ++out.leaf_wins[ti][tb];
                }
            }
        }
    }
    return out;
}

// Container overhead, tools/pool_container.py layout v1:
// header 64 + footer 64 + shared block (96 + table) if present +
// per-track index entry (80 + name bytes). No credit for per-file
// standalone headers (conservative).
double overhead_bytes(const std::vector<const TrackCache*>& tracks,
                      int table_bytes) {
    double b = 64 + 64 + (table_bytes > 0 ? 96 + table_bytes : 0);
    for (auto* t : tracks) b += 80 + (double)t->meta.stem.size() + 4;
    return b;
}

std::string sha256_hex(const std::vector<int8_t>& data);  // fwd (below)

// ---------- eval driver ----------
struct PoolDef {
    std::string name;
    std::vector<const TrackCache*> tracks;
};
std::vector<const TrackCache*> first_n(
    const std::vector<const TrackCache*>& v, size_t n) {
    return {v.begin(), v.begin() + std::min(n, v.size())};
}

int cmd_eval(const std::string& cachedir, const std::string& out_path) {
    // Load meta + caches.
    std::vector<TrackMeta> metas;
    {
        std::ifstream in(cachedir + "/meta.tsv");
        std::string line;
        while (std::getline(in, line)) {
            auto f = split_tab(line);
            if (f.size() >= 3)
                metas.push_back({f[0], f[1], f[2],
                                 f.size() > 3 ? f[3] : ""});
        }
    }
    std::sort(metas.begin(), metas.end(),
              [](const TrackMeta& a, const TrackMeta& b) {
                  return a.stem < b.stem;
              });
    std::vector<TrackCache> caches;
    for (auto& m : metas)
        caches.push_back(load_cache(m, cachedir + "/" + m.stem + ".bin", true));
    std::vector<const TrackCache*> all;
    for (auto& c : caches) all.push_back(&c);
    auto by_performer = [&](const std::string& perf) {
        std::vector<const TrackCache*> v;
        for (auto* t : all)
            if (t->meta.performer == perf) v.push_back(t);
        return v;
    };
    auto loyalty = by_performer("Loyalty Freak Music");
    // Mixed-artist pool: performer round-robin (performers sorted by
    // name, tracks by stem), nested prefixes.
    std::vector<const TrackCache*> cross;
    {
        std::map<std::string, std::vector<const TrackCache*>> by_perf;
        for (auto* t : all) by_perf[t->meta.performer].push_back(t);
        size_t round = 0;
        while (cross.size() < 25) {
            bool added = false;
            for (auto& [perf, v] : by_perf) {
                if (round < v.size() && cross.size() < 25) {
                    cross.push_back(v[round]);
                    added = true;
                }
            }
            if (!added) break;
            ++round;
        }
    }
    std::fprintf(stderr, "tracks %zu loyalty %zu cross25 %zu\n", all.size(),
                 loyalty.size(), cross.size());

    std::ofstream out(out_path);
    out << "{\n\"tracks\": [";
    for (size_t i = 0; i < caches.size(); ++i) {
        auto& c = caches[i];
        out << (i ? ",\n" : "\n") << "{\"stem\":\"" << json_escape(c.meta.stem)
            << "\",\"performer\":\"" << json_escape(c.meta.performer)
            << "\",\"split\":\"" << c.meta.split << "\",\"residuals\":"
            << c.residuals << ",\"rows\":" << c.rows
            << ",\"standalone_bits\":" << c.standalone_bits
            << ",\"prev_bits\":" << c.prev_bits
            << ",\"enh_bits\":" << c.enh_bits
            << ",\"cross_bits\":" << c.cross_bits << "}";
    }
    out << "\n],\n\"pools\": {";
    bool first_pool = true;

    auto emit_pool = [&](const std::string& name,
                         const std::vector<const TrackCache*>& pool,
                         bool with_hier) {
        // Pre-committed variant grid, trained on the pool itself.
        std::vector<Table> tables;
        tables.push_back(train_table(pool, Key::K1, 100, "K1-a100"));
        for (double a : {10.0, 100.0, 1000.0, 10000.0})
            tables.push_back(train_table(pool, Key::K2, a,
                                         "K2-a" + std::to_string((int)a)));
        tables.push_back(train_table(pool, Key::K3, 100, "K3-a100"));
        tables.push_back(train_table(pool, Key::K5, 100, "K5-a100"));
        if (with_hier) tables.push_back(train_hierarchical(pool));
        auto ev = eval_tables(pool, tables);
        double standalone = 0;
        for (auto* t : pool) standalone += t->standalone_bits;
        out << (first_pool ? "\n" : ",\n") << "\"" << name << "\": {\"n\":"
            << pool.size() << ",\"standalone_bits\":" << standalone
            << ",\"members\":[";
        for (size_t i = 0; i < pool.size(); ++i)
            out << (i ? "," : "") << "\"" << json_escape(pool[i]->meta.stem)
                << "\"";
        out << "],\"variants\":{";
        for (size_t tb = 0; tb < tables.size(); ++tb) {
            double gross = 0;
            int wins = 0, leaves = 0;
            for (size_t ti = 0; ti < pool.size(); ++ti) {
                gross += ev.saving[ti][tb];
                wins += ev.leaf_wins[ti][tb];
                leaves += (int)pool[ti]->leaves.size();
            }
            double oh = overhead_bytes(pool, tables[tb].bytes());
            double charged = gross - 8.0 * oh;
            out << (tb ? "," : "") << "\n\"" << tables[tb].label
                << "\":{\"table_bytes\":" << tables[tb].bytes()
                << ",\"table_sha256\":\"" << sha256_hex(tables[tb].delta)
                << "\",\"gross_saving_bits\":" << gross
                << ",\"gross_pct\":" << 100.0 * gross / standalone
                << ",\"overhead_bytes\":" << oh
                << ",\"charged_saving_bits\":" << charged
                << ",\"charged_pct\":" << 100.0 * charged / standalone
                << ",\"admitted\":" << (charged > 0 ? "true" : "false")
                << ",\"leaf_wins\":" << wins << ",\"leaves\":" << leaves
                << ",\"per_track_saving_bits\":[";
            for (size_t ti = 0; ti < pool.size(); ++ti)
                out << (ti ? "," : "") << ev.saving[ti][tb];
            out << "]}";
            std::fprintf(stderr, "%s %s gross %+.4f%% charged %+.4f%%\n",
                         name.c_str(), tables[tb].label.c_str(),
                         100.0 * gross / standalone,
                         100.0 * charged / standalone);
        }
        out << "}}";
        first_pool = false;
    };

    // Pool-size curve, in-pool (archive accounting).
    for (size_t n : {1, 5, 10, 14})
        emit_pool("same" + std::to_string(n), first_n(loyalty, n), n >= 5);
    for (size_t n : {1, 5, 10, 25})
        emit_pool("cross" + std::to_string(n), first_n(cross, n), n >= 5);
    // Delete = rebuild: retrain on remaining songs only.
    emit_pool("cross20_after_delete5", first_n(cross, 20), true);
    emit_pool("same10_after_delete4", first_n(loyalty, 10), true);
    out << "\n},\n\"loo\": {";

    // Leave-one-track-out vs other-artist control (equal training
    // size) and generic all-other control (max training size).
    bool first_loo = true;
    auto emit_loo = [&](const std::string& name,
                        const std::vector<const TrackCache*>& pool,
                        bool same_artist_pool) {
        struct VariantSpec { Key key; double alpha; std::string label; };
        std::vector<VariantSpec> specs = {
            {Key::K1, 100, "K1-a100"}, {Key::K2, 100, "K2-a100"},
            {Key::K2, 1000, "K2-a1000"}, {Key::K2, 10000, "K2-a10000"},
            {Key::K3, 100, "K3-a100"}};
        // Per held track: tables for loo / control / generic.
        std::vector<std::vector<double>> saving(
            pool.size(), std::vector<double>(specs.size() * 3, 0.0));
        double standalone = 0;
        for (auto* t : pool) standalone += t->standalone_bits;
        for (size_t hi = 0; hi < pool.size(); ++hi) {
            const TrackCache* held = pool[hi];
            std::vector<const TrackCache*> loo_train, control_pool, generic;
            for (auto* t : pool)
                if (t != held) loo_train.push_back(t);
            for (auto* t : all) {
                if (t == held) continue;
                generic.push_back(t);
                bool in_pool =
                    std::find(pool.begin(), pool.end(), t) != pool.end();
                if (same_artist_pool) {
                    if (t->meta.performer != held->meta.performer)
                        control_pool.push_back(t);
                } else {
                    if (!in_pool &&
                        t->meta.performer != held->meta.performer)
                        control_pool.push_back(t);
                }
            }
            // Deterministic stride control set, rotating offset.
            std::vector<const TrackCache*> control;
            size_t want = loo_train.size();
            for (size_t k = 0; k < want; ++k)
                control.push_back(
                    control_pool[(hi + k * 3) % control_pool.size()]);
            std::vector<Table> tables;
            for (auto& sp : specs) {
                tables.push_back(train_table(loo_train, sp.key, sp.alpha,
                                             sp.label + "-loo"));
                tables.push_back(train_table(control, sp.key, sp.alpha,
                                             sp.label + "-control"));
                tables.push_back(train_table(generic, sp.key, sp.alpha,
                                             sp.label + "-generic"));
            }
            auto ev = eval_tables({held}, tables);
            for (size_t tb = 0; tb < tables.size(); ++tb)
                saving[hi][tb] = ev.saving[0][tb];
            std::fprintf(stderr, "loo %s held %s done\n", name.c_str(),
                         held->meta.stem.c_str());
        }
        out << (first_loo ? "\n" : ",\n") << "\"" << name << "\": {\"n\":"
            << pool.size() << ",\"standalone_bits\":" << standalone
            << ",\"variants\":{";
        for (size_t si = 0; si < specs.size(); ++si) {
            out << (si ? "," : "") << "\n\"" << specs[si].label << "\":{";
            const char* kinds[3] = {"loo", "control", "generic"};
            for (int kind = 0; kind < 3; ++kind) {
                double gross = 0;
                int track_wins = 0;
                for (size_t hi = 0; hi < pool.size(); ++hi) {
                    double s = saving[hi][si * 3 + kind];
                    gross += s;
                    if (s > 0) ++track_wins;
                }
                int table_bytes = key_cells(specs[si].key);
                double oh = overhead_bytes(pool, table_bytes);
                out << (kind ? "," : "") << "\"" << kinds[kind]
                    << "\":{\"gross_saving_bits\":" << gross
                    << ",\"gross_pct\":" << 100.0 * gross / standalone
                    << ",\"charged_pct\":"
                    << 100.0 * (gross - 8.0 * oh) / standalone
                    << ",\"track_wins\":" << track_wins
                    << ",\"per_track_saving_bits\":[";
                for (size_t hi = 0; hi < pool.size(); ++hi)
                    out << (hi ? "," : "") << saving[hi][si * 3 + kind];
                out << "]}";
                std::fprintf(stderr, "loo %s %s %s gross %+.4f%%\n",
                             name.c_str(), specs[si].label.c_str(),
                             kinds[kind], 100.0 * gross / standalone);
            }
            out << "}";
        }
        out << "}}";
        first_loo = false;
    };
    emit_loo("same10", first_n(loyalty, 10), true);
    emit_loo("same14", first_n(loyalty, 14), true);
    emit_loo("cross10", first_n(cross, 10), false);
    emit_loo("cross25", first_n(cross, 25), false);
    emit_loo("cross20_after_delete5", first_n(cross, 20), false);
    out << "\n}\n}\n";
    return 0;
}

int cmd_build_cache(const std::string& dumpdir, const std::string& meta_path,
                    const std::string& cachedir) {
    std::vector<TrackMeta> metas;
    {
        std::ifstream in(meta_path);
        std::string line;
        while (std::getline(in, line)) {
            auto f = split_tab(line);
            if (f.size() >= 3)
                metas.push_back({f[0], f[1], f[2],
                                 f.size() > 3 ? f[3] : ""});
        }
    }
    fs::create_directories(cachedir);
    {
        std::ofstream m(cachedir + "/meta.tsv");
        for (auto& t : metas)
            m << t.stem << "\t" << t.performer << "\t" << t.split << "\t"
              << t.slice << "\n";
    }
#pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < metas.size(); ++i) {
        std::string cache = cachedir + "/" + metas[i].stem + ".bin";
        if (!fs::exists(cache)) {
            auto tc = build_one(dumpdir + "/" + metas[i].stem + ".jsonl",
                                metas[i], cache);
            std::fprintf(stderr, "cached %s residuals %llu rows %llu\n",
                         metas[i].stem.c_str(),
                         (unsigned long long)tc.residuals,
                         (unsigned long long)tc.rows);
        }
    }
    return 0;
}

// Minimal SHA-256 (FIPS 180-4) for table fingerprints in reports.
std::string sha256_hex(const std::vector<int8_t>& data) {
    static const uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,
        0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,
        0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,
        0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,
        0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,
        0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,
        0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,
        0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,
        0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,
                     0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::vector<uint8_t> msg(data.begin(), data.end());
    uint64_t bitlen = (uint64_t)msg.size() * 8;
    msg.push_back(0x80);
    while (msg.size() % 64 != 56) msg.push_back(0);
    for (int i = 7; i >= 0; --i) msg.push_back((uint8_t)(bitlen >> (8 * i)));
    auto rotr = [](uint32_t x, int n) { return (x >> n) | (x << (32 - n)); };
    for (size_t off = 0; off < msg.size(); off += 64) {
        uint32_t w[64];
        for (int i = 0; i < 16; ++i)
            w[i] = (msg[off + 4*i] << 24) | (msg[off + 4*i + 1] << 16) |
                   (msg[off + 4*i + 2] << 8) | msg[off + 4*i + 3];
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr(w[i-15],7) ^ rotr(w[i-15],18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr(w[i-2],17) ^ rotr(w[i-2],19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr(e,6) ^ rotr(e,11) ^ rotr(e,25);
            uint32_t ch = (e & f) ^ (~e & g);
            uint32_t t1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr(a,2) ^ rotr(a,13) ^ rotr(a,22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t t2 = S0 + maj;
            hh=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;
        }
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=hh;
    }
    char buf[65];
    for (int i = 0; i < 8; ++i)
        std::snprintf(buf + 8 * i, 9, "%08x", h[i]);
    return std::string(buf, 64);
}

}  // namespace

int main(int argc, char** argv) {
    static bool once = init_luts();
    (void)once;
    if (argc >= 5 && std::string(argv[1]) == "build-cache")
        return cmd_build_cache(argv[2], argv[3], argv[4]);
    if (argc >= 4 && std::string(argv[1]) == "eval")
        return cmd_eval(argv[2], argv[3]);
    std::fprintf(stderr,
                 "usage: pool_archive_v1 build-cache <dumpdir> <meta.tsv> "
                 "<cachedir>\n       pool_archive_v1 eval <cachedir> "
                 "<out.json>\n");
    return 2;
}
