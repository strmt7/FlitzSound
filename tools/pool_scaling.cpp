// Pooled archive scaling measurement (docs/POOL.md): pool sizes
// N=50-100, same-album / same-artist slices, hierarchical shrinkage,
// charged accounting, other-artist controls. Original clean-room
// offline prototype code for FlitzSound; no core/format change.
//
// Mechanism (unchanged from tools/pool_archive_v1.cpp, whose exact
// shipped-model replication this file reuses): one shared int8
// logit-delta table applied after the shipped method-3 enhanced
// (+cross on stream 1) probabilities, trained on the pool itself,
// exact per-leaf admission against every standalone method, table
// + .flpool container overhead charged once. Primary charging is
// the v1 raw table bytes; a secondary charging entropy-codes the
// table with an exact adaptive order-0 arithmetic coder implemented
// below (decoder-known initial counts, no transmitted histogram),
// reported separately and never mixed with the raw numbers.
//
// Pre-committed grid (recorded before measuring this population;
// all cells reported in the JSON, no cherry-picking):
//   population: effort-5 residual dumps, 3 s crops, all 141
//     licence-verified manifest tracks with dumps (extra..extra6;
//     3 Goldberg tracks have no dump), one dump generation.
//   in-pool cross-artist curve: performer round-robin nested
//     prefixes N=1/5/10/25/50/75/100/141, variants K1-a1000,
//     K2-a10/100/1000/10000/100000, K3-a1000, hier-key
//     (K1-a100 parent + K2-a1000 child residual),
//     hier-key-strong (K1-a1000 + K2-a10000); plus two
//     deterministic hash orderings at N=50/100 (K1-a1000,
//     K2-a100/1000/10000) as composition replicates.
//   in-pool same-artist: every performer with >=5 tracks;
//     in-pool same-album aggregate: every source-item album with
//     >=3 tracks and a single performer (the multi-performer
//     Musopen collection item is excluded as not an album), each
//     album charged its own table+container, savings summed.
//     Variants K1-a1000, K2-a100/1000/10000, hier-key.
//   leave-one-track-out (gross saving on held track; charged
//     projections use the pool table+container over pool size):
//     cross N=50/100 (train = pool others; control = equal-size
//     other-artist set from the whole corpus, deterministic
//     stride; generic = all 140 others), variants K1-a1000,
//     K2-a100/1000/10000/100000;
//     same-artist (performers >=4 tracks; train = same-artist
//     others, control = equal-size other-artist, generic = all
//     others; plus hierarchical generic-parent K2-a1000 +
//     artist-child residual a1000/a10000 and the same hierarchy
//     with an equal-size other-artist child as control);
//     same-album (albums >=3 as above; train = same-album
//     others, control-artist = equal-size same-artist
//     different-album where available, control-other =
//     equal-size other-artist, generic; plus hierarchical
//     generic-parent + album-child a1000/a10000 vs other-artist
//     child control).
//   Gate (docs/PLAN.md, unchanged): LOO must beat the equal-size
//     other-artist control and survive charging; 0.1% to
//     continue, 0.25% to integrate. In-pool numbers are archive
//     accounting, never the claim on their own. 3 s crops
//     overstate charging vs full tracks; duration projections
//     (gross % held constant, overhead fixed) are labelled as
//     projections wherever used.
// Exactness: rows are grouped by (leaf, p, bit, bucket, self,
// local-max, stream) with counts -- grouping is lossless for the
// entropy sum, so evaluation is exact per-leaf admission, not a
// Taylor/moment approximation. Entropy accounting as v1: ideal
// arithmetic bits + exact method headers; predictor/frame/tag
// bytes identical pool vs standalone and excluded; container
// overhead charged in full, no credit for replaced per-file
// headers (conservative against pooling).
//
// Usage:
//   pool_scaling build-cache <dumpdir> <meta.tsv> <cachedir>
//   pool_scaling eval <cachedir> <out.json>
// meta.tsv columns: stem TAB performer TAB album TAB slice TAB split.
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/pool_scaling.cpp -o /tmp/pool_scaling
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
#include <iomanip>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
namespace {

constexpr int kK1 = 32 * 24 * 2;        // 1536
constexpr int kK2 = kK1 * 8;            // 12288
constexpr int kK3 = kK2 * 2;            // 24576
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
    std::string stem, performer, album, slice, split;
};
struct TrackCache {
    TrackMeta meta;
    std::vector<LeafRec> leaves;
    std::vector<Agg> stats_k3;  // sufficient statistics
    // Losslessly grouped rows: (packed row key, count) per leaf.
    std::vector<std::pair<uint32_t, uint32_t>> groups;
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
            size_t leaf_row_begin = rows.size();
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
                    if (bit) sig[i] = 1;
                    prev_sig = sig[i];
                    prev_z = z[i];
                    wm.advance(bw, (int)i);
                }
            }
            // Group this leaf's rows losslessly (radix sort + run
            // lengths): entropy sums over groups with counts are
            // identical to per-row sums.
            rec.row_begin = tc.groups.size();
            {
                uint32_t* begin = rows.data() + leaf_row_begin;
                size_t m = rows.size() - leaf_row_begin;
                std::vector<uint32_t> tmp(m);
                std::vector<uint32_t> cnt(65536);
                for (int pass = 0; pass < 2; ++pass) {
                    std::fill(cnt.begin(), cnt.end(), 0);
                    for (size_t i = 0; i < m; ++i)
                        ++cnt[(begin[i] >> (16 * pass)) & 0xFFFF];
                    uint32_t sum = 0;
                    for (int i = 0; i < 65536; ++i) {
                        uint32_t c = cnt[i]; cnt[i] = sum; sum += c;
                    }
                    for (size_t i = 0; i < m; ++i) {
                        uint32_t v = begin[i];
                        tmp[cnt[(v >> (16 * pass)) & 0xFFFF]++] = v;
                    }
                    std::copy(tmp.begin(), tmp.end(), begin);
                }
                for (size_t i = 0; i < m;) {
                    size_t j = i + 1;
                    while (j < m && begin[j] == begin[i]) ++j;
                    tc.groups.emplace_back(begin[i], (uint32_t)(j - i));
                    i = j;
                }
                rows.resize(leaf_row_begin);
            }
            rec.row_count =
                (uint32_t)(tc.groups.size() - rec.row_begin);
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
    tc.rows = tc.groups.size();

    // Write cache: header, leaves, rows, stats. Fixed layout.
    std::ofstream out(cache_path, std::ios::binary);
    auto w = [&](const void* p, size_t n) { out.write((const char*)p, n); };
    char magic[16] = "POOLCACHE2";
    w(magic, 16);
    uint64_t nl = tc.leaves.size(), nr = tc.groups.size();
    w(&nl, 8); w(&nr, 8);
    for (auto& rec : tc.leaves) {
        w(&rec.other, 8); w(&rec.plain, 8); w(&rec.plain_corr, 8);
        w(&rec.enh, 8); w(&rec.cross, 8);
        w(&rec.row_begin, 8); w(&rec.row_count, 4); w(&rec.residuals, 4);
        w(&rec.stream, 1); w(&rec.bp, 1);
        char pad[6] = {}; w(pad, 6);
    }
    tc.rows_offset = 32 + nl * 64;
    for (auto& g : tc.groups) { w(&g.first, 4); w(&g.second, 4); }
    for (auto& a : tc.stats_k3) { w(&a.n, 8); w(&a.ones, 8); w(&a.psum, 8); }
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
        tc.groups.resize(nr);
        for (auto& g : tc.groups) {
            in.read((char*)&g.first, 4); in.read((char*)&g.second, 4);
        }
        tc.stats_k3.resize(kK3);
        for (auto& a : tc.stats_k3) {
            in.read((char*)&a.n, 8); in.read((char*)&a.ones, 8);
            in.read((char*)&a.psum, 8);
        }
    }
    return tc;
}

// ---------- tables ----------
enum class Key { K1, K2, K3 };
int key_cells(Key k) {
    return k == Key::K1 ? kK1 : k == Key::K2 ? kK2 : kK3;
}
inline int row_cell(uint32_t row, Key k) {
    int p = row & 0x7FFF;
    int bucket = (row >> 16) & 31;
    int self = (row >> 21) & 1;
    int lm = (row >> 22) & 7;
    int stream = (row >> 25) & 1;
    int k1 = ((p >> 10) * 24 + bucket) * 2 + self;
    if (k == Key::K1) return k1;
    int k2 = k1 * 8 + lm;
    if (k == Key::K2) return k2;
    return k2 * 2 + stream;
}
// K3 sufficient statistics for a track set, and set difference
// (for LOO training sets: pool-minus-held, all-minus-held).
std::vector<Agg> agg_of(const std::vector<const TrackCache*>& tracks) {
    std::vector<Agg> agg(kK3);
    for (auto* t : tracks)
        for (int i = 0; i < kK3; ++i) {
            agg[i].n += t->stats_k3[i].n;
            agg[i].ones += t->stats_k3[i].ones;
            agg[i].psum += t->stats_k3[i].psum;
        }
    return agg;
}
std::vector<Agg> agg_minus(std::vector<Agg> agg,
                           const std::vector<const TrackCache*>& tracks) {
    for (auto* t : tracks)
        for (int i = 0; i < kK3; ++i) {
            agg[i].n -= t->stats_k3[i].n;
            agg[i].ones -= t->stats_k3[i].ones;
            agg[i].psum -= t->stats_k3[i].psum;
        }
    return agg;
}
std::vector<Agg> agg_for_key(const std::vector<Agg>& agg_k3, Key k) {
    if (k == Key::K3) return agg_k3;
    int div = k == Key::K2 ? 2 : 16;  // K2 sums stream, K1 sums lm+stream
    std::vector<Agg> agg(key_cells(k));
    for (int i = 0; i < kK3; ++i) {
        Agg& a = agg[i / div];
        a.n += agg_k3[i].n;
        a.ones += agg_k3[i].ones;
        a.psum += agg_k3[i].psum;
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
    std::string kind;  // LOO kind (loo/control/generic/...), else ""
    Key key;
    std::vector<int8_t> delta;
    int bytes() const { return (int)delta.size(); }
};

// Exact adaptive order-0 arithmetic coding of the delta table
// (Witten-Neal-Cleary, decoder-known initial counts, rescale by
// halving). This is a real storable size: the decoder below is run
// on every coded table in eval and must reproduce it byte for byte.
struct ArithModel {
    static constexpr int kSymbols = 255;  // delta + 127
    uint32_t count[kSymbols];
    uint32_t total;
    ArithModel() { reset(); }
    void reset() {
        for (int i = 0; i < kSymbols; ++i) count[i] = 1;
        total = kSymbols;
    }
    void update(int sym) {
        ++count[sym];
        if (++total >= 16384) {
            total = 0;
            for (int i = 0; i < kSymbols; ++i) {
                count[i] = (count[i] + 1) >> 1;
                total += count[i];
            }
        }
    }
    // Cumulative range [lo, hi) of sym, and inverse lookup.
    void range_of(int sym, uint32_t& lo, uint32_t& hi) const {
        lo = 0;
        for (int i = 0; i < sym; ++i) lo += count[i];
        hi = lo + count[sym];
    }
    int symbol_at(uint32_t cum, uint32_t& lo, uint32_t& hi) const {
        lo = 0;
        for (int i = 0; i < kSymbols; ++i) {
            hi = lo + count[i];
            if (cum < hi) return i;
            lo = hi;
        }
        hi = lo;
        return kSymbols - 1;
    }
};
std::vector<uint8_t> arith_encode(const std::vector<int8_t>& delta) {
    ArithModel model;
    std::vector<uint8_t> out;
    uint32_t low = 0, high = 0xFFFFFFFFu;
    int pending = 0;
    int cur_byte = 0, cur_bits = 0;
    auto put_bit = [&](int bit) {
        cur_byte = (cur_byte << 1) | bit;
        if (++cur_bits == 8) {
            out.push_back((uint8_t)cur_byte);
            cur_byte = 0; cur_bits = 0;
        }
    };
    auto put_bit_plus_pending = [&](int bit) {
        put_bit(bit);
        for (; pending > 0; --pending) put_bit(bit ^ 1);
    };
    for (int8_t d : delta) {
        int sym = (int)d + 127;
        uint32_t lo, hi;
        model.range_of(sym, lo, hi);
        uint64_t range = (uint64_t)high - low + 1;
        high = low + (uint32_t)(range * hi / model.total) - 1;
        low = low + (uint32_t)(range * lo / model.total);
        model.update(sym);
        while (true) {
            if (high < 0x80000000u) {
                put_bit_plus_pending(0);
            } else if (low >= 0x80000000u) {
                put_bit_plus_pending(1);
                low -= 0x80000000u; high -= 0x80000000u;
            } else if (low >= 0x40000000u && high < 0xC0000000u) {
                ++pending;
                low -= 0x40000000u; high -= 0x40000000u;
            } else break;
            low = (low << 1) & 0xFFFFFFFFu;
            high = ((high << 1) | 1) & 0xFFFFFFFFu;
        }
    }
    ++pending;
    put_bit_plus_pending(low >= 0x40000000u ? 1 : 0);
    if (cur_bits > 0) out.push_back((uint8_t)(cur_byte << (8 - cur_bits)));
    return out;
}
std::vector<int8_t> arith_decode(const std::vector<uint8_t>& coded,
                                 size_t n) {
    ArithModel model;
    std::vector<int8_t> out;
    out.reserve(n);
    size_t byte_pos = 0;
    int bit_pos = 0;
    auto next_bit = [&]() -> uint32_t {
        if (byte_pos >= coded.size()) return 0;
        uint32_t b = (coded[byte_pos] >> (7 - bit_pos)) & 1u;
        if (++bit_pos == 8) { bit_pos = 0; ++byte_pos; }
        return b;
    };
    uint32_t low = 0, high = 0xFFFFFFFFu, code = 0;
    for (int i = 0; i < 32; ++i) code = (code << 1) | next_bit();
    for (size_t k = 0; k < n; ++k) {
        uint64_t range = (uint64_t)high - low + 1;
        uint32_t cum = (uint32_t)(((uint64_t)(code - low + 1) *
                                   model.total - 1) / range);
        uint32_t lo, hi;
        int sym = model.symbol_at(cum, lo, hi);
        out.push_back((int8_t)(sym - 127));
        high = low + (uint32_t)(range * hi / model.total) - 1;
        low = low + (uint32_t)(range * lo / model.total);
        model.update(sym);
        while (true) {
            if (high < 0x80000000u) {
            } else if (low >= 0x80000000u) {
                low -= 0x80000000u; high -= 0x80000000u;
                code -= 0x80000000u;
            } else if (low >= 0x40000000u && high < 0xC0000000u) {
                low -= 0x40000000u; high -= 0x40000000u;
                code -= 0x40000000u;
            } else break;
            low = (low << 1) & 0xFFFFFFFFu;
            high = ((high << 1) | 1) & 0xFFFFFFFFu;
            code = ((code << 1) | next_bit()) & 0xFFFFFFFFu;
        }
    }
    return out;
}
int coded_table_bytes(const Table& t) {
    auto coded = arith_encode(t.delta);
    if (arith_decode(coded, t.delta.size()) != t.delta) {
        std::fprintf(stderr, "arithmetic table coder round-trip FAILED\n");
        std::exit(3);
    }
    return (int)coded.size();
}

Table table_from_agg(const std::vector<Agg>& agg_k3, Key k, double alpha,
                     const std::string& label,
                     const std::string& kind = "") {
    return Table{label, kind, k,
                 deltas_from(agg_for_key(agg_k3, k), alpha)};
}
// Hierarchical shrinkage, stored as one summed K2 table (charged
// once): a parent table (K1 key hierarchy, or K2 population
// hierarchy: generic -> artist/album) plus a child residual trained
// exactly on the child tracks' grouped rows with probabilities
// adjusted by the parent delta, shrunk toward zero residual by
// child_alpha pseudo-counts.
Table train_hierarchical(const std::vector<Agg>& parent_agg,
                         const std::vector<const TrackCache*>& child,
                         Key parent_key, double parent_alpha,
                         double child_alpha, const std::string& label,
                         const std::string& kind = "") {
    auto parent = table_from_agg(parent_agg, parent_key, parent_alpha,
                                 "parent");
    std::vector<Agg> agg(kK2);
    for (auto* t : child) {
        for (auto& g : t->groups) {
            uint32_t row = g.first;
            int p = row & 0x7FFF;
            int bit = (row >> 15) & 1;
            int pp = DELTA_LUT[parent.delta[row_cell(row, parent_key)] +
                               128][p];
            Agg& a = agg[row_cell(row, Key::K2)];
            a.n += g.second;
            a.ones += (uint64_t)bit * g.second;
            a.psum += (double)g.second * pp / 32768.0;
        }
    }
    auto child_delta = deltas_from(agg, child_alpha);
    std::vector<int8_t> total(kK2);
    for (int i = 0; i < kK2; ++i) {
        int pv = parent_key == Key::K1 ? parent.delta[i / 8]
                                       : parent.delta[i];
        total[i] = (int8_t)std::max(-127, std::min(127, pv + child_delta[i]));
    }
    return Table{label, kind, Key::K2, total};
}

// Evaluate tables on tracks: per track, per table, gross saving bits
// vs standalone with exact per-leaf admission (pool leaf option
// added; never worse per leaf). Grouped rows make this exact and
// fast. Also returns pool-mode leaf wins and forced-mode saving
// (pool mode on every bitplane leaf, no admission clipping), so the
// admission uplift is measured, not assumed.
struct EvalOut {
    std::vector<std::vector<double>> saving;   // [track][table] admitted
    std::vector<std::vector<double>> forced;   // [track][table]
    std::vector<std::vector<int>> leaf_wins;
};
EvalOut eval_tables(const std::vector<const TrackCache*>& tracks,
                    const std::vector<Table>& tables) {
    EvalOut out;
    out.saving.assign(tracks.size(), std::vector<double>(tables.size(), 0.0));
    out.forced.assign(tracks.size(), std::vector<double>(tables.size(), 0.0));
    out.leaf_wins.assign(tracks.size(), std::vector<int>(tables.size(), 0));
#pragma omp parallel for schedule(dynamic)
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        const TrackCache& tc = *tracks[ti];
        std::vector<double> leaf_pool(tables.size());
        for (auto& rec : tc.leaves) {
            if (!rec.bp) continue;
            std::fill(leaf_pool.begin(), leaf_pool.end(), 0.0);
            for (uint32_t gi = 0; gi < rec.row_count; ++gi) {
                auto& g = tc.groups[rec.row_begin + gi];
                uint32_t row = g.first;
                int p = row & 0x7FFF;
                int bit = (row >> 15) & 1;
                int bucket = (row >> 16) & 31;
                int self = (row >> 21) & 1;
                int lm = (row >> 22) & 7;
                int stream = (row >> 25) & 1;
                int c1 = ((p >> 10) * 24 + bucket) * 2 + self;
                int c2 = c1 * 8 + lm;
                int cells[3] = {c1, c2, c2 * 2 + stream};
                for (size_t tb = 0; tb < tables.size(); ++tb) {
                    int dq = tables[tb].delta[cells[(int)tables[tb].key]];
                    int pp = DELTA_LUT[dq + 128][p];
                    leaf_pool[tb] += (double)g.second * LOGCOST[pp][bit];
                }
            }
            double standalone = rec.standalone();
            for (size_t tb = 0; tb < tables.size(); ++tb) {
                double pool_leaf = kHeaderBp + leaf_pool[tb];
                out.forced[ti][tb] += standalone - pool_leaf;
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
std::vector<const TrackCache*> first_n(
    const std::vector<const TrackCache*>& v, size_t n) {
    return {v.begin(), v.begin() + std::min(n, v.size())};
}
uint64_t fnv1a(const std::string& s) {
    uint64_t h = 1469598103934665603ull;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ull; }
    return h;
}
// Deterministic pseudo-random equal-size control set.
std::vector<const TrackCache*> control_set(
    std::vector<const TrackCache*> pool, size_t want,
    const std::string& seed) {
    std::sort(pool.begin(), pool.end(),
              [&](const TrackCache* a, const TrackCache* b) {
                  return fnv1a(seed + "|" + a->meta.stem) <
                         fnv1a(seed + "|" + b->meta.stem);
              });
    return first_n(pool, want);
}
double standalone_of(const std::vector<const TrackCache*>& v) {
    double s = 0;
    for (auto* t : v) s += t->standalone_bits;
    return s;
}
int leaves_of(const std::vector<const TrackCache*>& v) {
    int n = 0;
    for (auto* t : v) n += (int)t->leaves.size();
    return n;
}

struct VariantSpec {
    Key key;
    double alpha;
    std::string label;
};
std::vector<Table> plain_tables(const std::vector<Agg>& agg,
                                const std::vector<VariantSpec>& specs,
                                const std::string& kind = "") {
    std::vector<Table> tables;
    for (auto& sp : specs)
        tables.push_back(table_from_agg(agg, sp.key, sp.alpha, sp.label,
                                        kind));
    return tables;
}

// Emit one in-pool cell: variants trained on the pool itself,
// gross + raw-charged + coded-charged, exact admission.
void emit_inpool(std::ofstream& out, bool& first,
                 const std::string& name,
                 const std::vector<const TrackCache*>& pool,
                 const std::vector<Table>& tables, bool members) {
    auto ev = eval_tables(pool, tables);
    double standalone = standalone_of(pool);
    out << (first ? "\n" : ",\n") << "\"" << json_escape(name)
        << "\": {\"n\":" << pool.size()
        << ",\"standalone_bits\":" << standalone;
    if (members) {
        out << ",\"members\":[";
        for (size_t i = 0; i < pool.size(); ++i)
            out << (i ? "," : "") << "\""
                << json_escape(pool[i]->meta.stem) << "\"";
        out << "]";
    }
    out << ",\"variants\":{";
    for (size_t tb = 0; tb < tables.size(); ++tb) {
        double gross = 0, forced = 0;
        int wins = 0;
        for (size_t ti = 0; ti < pool.size(); ++ti) {
            gross += ev.saving[ti][tb];
            forced += ev.forced[ti][tb];
            wins += ev.leaf_wins[ti][tb];
        }
        int coded = coded_table_bytes(tables[tb]);
        double oh_raw = overhead_bytes(pool, tables[tb].bytes());
        double oh_coded = overhead_bytes(pool, coded);
        out << (tb ? "," : "") << "\n\"" << tables[tb].label
            << "\":{\"table_bytes\":" << tables[tb].bytes()
            << ",\"coded_table_bytes\":" << coded
            << ",\"table_sha256\":\"" << sha256_hex(tables[tb].delta)
            << "\",\"gross_pct\":" << 100.0 * gross / standalone
            << ",\"forced_gross_pct\":" << 100.0 * forced / standalone
            << ",\"overhead_raw_bytes\":" << oh_raw
            << ",\"charged_raw_pct\":"
            << 100.0 * (gross - 8.0 * oh_raw) / standalone
            << ",\"overhead_coded_bytes\":" << oh_coded
            << ",\"charged_coded_pct\":"
            << 100.0 * (gross - 8.0 * oh_coded) / standalone
            << ",\"leaf_wins\":" << wins
            << ",\"leaves\":" << leaves_of(pool) << "}";
        std::fprintf(stderr, "%s %s gross %+.4f%% charged_raw %+.4f%% "
                             "charged_coded %+.4f%%\n",
                     name.c_str(), tables[tb].label.c_str(),
                     100.0 * gross / standalone,
                     100.0 * (gross - 8.0 * oh_raw) / standalone,
                     100.0 * (gross - 8.0 * oh_coded) / standalone);
    }
    out << "}}";
    first = false;
}

// LOO accumulation: variant label -> kind -> per-held-track saving.
struct LooAcc {
    std::vector<const TrackCache*> held;
    std::map<std::string, std::map<std::string, std::vector<double>>> saving;
    std::map<std::string, std::map<std::string, int>> table_bytes;
    void add(size_t held_idx, const std::vector<Table>& tables,
             const EvalOut& ev) {
        for (size_t tb = 0; tb < tables.size(); ++tb) {
            auto& v = saving[tables[tb].label][tables[tb].kind];
            if (v.empty()) v.assign(held.size(), 0.0);
            v[held_idx] = ev.saving[0][tb];
            table_bytes[tables[tb].label][tables[tb].kind] =
                tables[tb].bytes();
        }
    }
    void emit(std::ofstream& out, const std::string& name,
              const std::string& extra_json) {
        double standalone = standalone_of(held);
        out << "\"" << name << "\": {\"n_held\":" << held.size()
            << ",\"standalone_bits\":" << standalone << extra_json
            << ",\"held\":[";
        for (size_t i = 0; i < held.size(); ++i)
            out << (i ? "," : "") << "\""
                << json_escape(held[i]->meta.stem) << "\"";
        out << "],\"variants\":{";
        bool fv = true;
        for (auto& [label, kinds] : saving) {
            out << (fv ? "\n" : ",\n") << "\"" << label << "\":{";
            fv = false;
            bool fk = true;
            for (auto& [kind, v] : kinds) {
                double gross = 0;
                int wins = 0, nonzero = 0;
                for (double x : v) {
                    gross += x;
                    if (x > 0) ++wins;
                    if (x != 0.0) ++nonzero;
                }
                out << (fk ? "" : ",") << "\"" << kind
                    << "\":{\"gross_pct\":" << 100.0 * gross / standalone
                    << ",\"gross_bits\":" << gross
                    << ",\"track_wins\":" << wins
                    << ",\"tracks_nonzero_saving\":" << nonzero
                    << ",\"table_bytes\":"
                    << table_bytes[label][kind]
                    << ",\"per_track_saving_bits\":[";
                for (size_t i = 0; i < v.size(); ++i)
                    out << (i ? "," : "") << v[i];
                out << "]}";
                fk = false;
                std::fprintf(stderr, "loo %s %s %s gross %+.4f%%\n",
                             name.c_str(), label.c_str(), kind.c_str(),
                             100.0 * gross / standalone);
            }
            out << "}";
        }
        out << "}}";
    }
};

int cmd_eval(const std::string& cachedir, const std::string& out_path) {
    std::vector<TrackMeta> metas;
    {
        std::ifstream in(cachedir + "/meta.tsv");
        std::string line;
        while (std::getline(in, line)) {
            auto f = split_tab(line);
            if (f.size() >= 5)
                metas.push_back({f[0], f[1], f[2], f[3], f[4]});
        }
    }
    std::sort(metas.begin(), metas.end(),
              [](const TrackMeta& a, const TrackMeta& b) {
                  return a.stem < b.stem;
              });
    std::vector<TrackCache> caches;
    for (auto& m : metas)
        caches.push_back(load_cache(m, cachedir + "/" + m.stem + ".bin",
                                    true));
    std::vector<const TrackCache*> all;
    for (auto& c : caches) all.push_back(&c);
    std::map<std::string, std::vector<const TrackCache*>> by_perf, by_album;
    for (auto* t : all) {
        by_perf[t->meta.performer].push_back(t);
        by_album[t->meta.album].push_back(t);
    }
    // Same-album groups: >=3 tracks, single performer.
    std::map<std::string, std::vector<const TrackCache*>> albums;
    for (auto& [album, v] : by_album) {
        if (v.size() < 3) continue;
        bool single = true;
        for (auto* t : v)
            if (t->meta.performer != v[0]->meta.performer) single = false;
        if (single) albums[album] = v;
    }
    auto agg_all = agg_of(all);
    std::fprintf(stderr, "tracks %zu performers %zu albums>=3 %zu\n",
                 all.size(), by_perf.size(), albums.size());

    // Cross-artist ordering: performer round-robin. Main ordering
    // sorts performers by name; replicates shuffle performer order
    // by deterministic hash. Tracks within performer by stem.
    auto round_robin = [&](const std::string& seed) {
        std::vector<std::string> perfs;
        for (auto& [perf, v] : by_perf) perfs.push_back(perf);
        if (seed.empty()) {
            std::sort(perfs.begin(), perfs.end());
        } else {
            std::sort(perfs.begin(), perfs.end(),
                      [&](const std::string& a, const std::string& b) {
                          return fnv1a(seed + "|" + a) <
                                 fnv1a(seed + "|" + b);
                      });
        }
        std::vector<const TrackCache*> order;
        for (size_t round = 0; order.size() < all.size(); ++round) {
            bool added = false;
            for (auto& perf : perfs) {
                auto& v = by_perf[perf];
                if (round < v.size()) {
                    order.push_back(v[round]);
                    added = true;
                }
            }
            if (!added) break;
        }
        return order;
    };
    auto cross = round_robin("");

    std::vector<VariantSpec> specs_curve = {
        {Key::K1, 1000, "K1-a1000"},   {Key::K2, 10, "K2-a10"},
        {Key::K2, 100, "K2-a100"},     {Key::K2, 1000, "K2-a1000"},
        {Key::K2, 10000, "K2-a10000"}, {Key::K2, 100000, "K2-a100000"},
        {Key::K3, 1000, "K3-a1000"}};
    std::vector<VariantSpec> specs_slice = {
        {Key::K1, 1000, "K1-a1000"}, {Key::K2, 100, "K2-a100"},
        {Key::K2, 1000, "K2-a1000"}, {Key::K2, 10000, "K2-a10000"}};
    auto curve_tables = [&](const std::vector<const TrackCache*>& pool) {
        auto agg = agg_of(pool);
        auto tables = plain_tables(agg, specs_curve);
        tables.push_back(train_hierarchical(agg, pool, Key::K1, 100, 1000,
                                            "hier-K1a100+K2a1000"));
        tables.push_back(train_hierarchical(agg, pool, Key::K1, 1000,
                                            10000,
                                            "hier-K1a1000+K2a10000"));
        return tables;
    };
    auto slice_tables = [&](const std::vector<const TrackCache*>& pool) {
        auto agg = agg_of(pool);
        auto tables = plain_tables(agg, specs_slice);
        tables.push_back(train_hierarchical(agg, pool, Key::K1, 100, 1000,
                                            "hier-K1a100+K2a1000"));
        return tables;
    };

    std::ofstream out(out_path);
    out << std::setprecision(10);
    out << "{\n\"population\": {\"tracks\":" << all.size()
        << ",\"performers\":" << by_perf.size()
        << ",\"albums_ge3_single_performer\":" << albums.size()
        << ",\"standalone_bits\":" << standalone_of(all)
        << ",\"residuals\":";
    {
        uint64_t r = 0;
        for (auto* t : all) r += t->residuals;
        out << r;
    }
    out << "},\n\"tracks\": [";
    for (size_t i = 0; i < caches.size(); ++i) {
        auto& c = caches[i];
        out << (i ? ",\n" : "\n") << "{\"stem\":\""
            << json_escape(c.meta.stem) << "\",\"performer\":\""
            << json_escape(c.meta.performer) << "\",\"album\":\""
            << json_escape(c.meta.album) << "\",\"split\":\""
            << c.meta.split << "\",\"residuals\":" << c.residuals
            << ",\"groups\":" << c.rows
            << ",\"standalone_bits\":" << c.standalone_bits << "}";
    }
    out << "\n],\n\"inpool_cross\": {";
    bool first = true;
    for (size_t n : {1, 5, 10, 25, 50, 75, 100, 141}) {
        auto pool = first_n(cross, n);
        emit_inpool(out, first, "cross" + std::to_string(pool.size()),
                    pool, curve_tables(pool), true);
    }
    out << "\n},\n\"inpool_cross_replicates\": {";
    first = true;
    for (const char* seed : {"rep1", "rep2"}) {
        auto order = round_robin(seed);
        for (size_t n : {50, 100}) {
            auto pool = first_n(order, n);
            emit_inpool(out, first,
                        std::string(seed) + "_cross" +
                            std::to_string(n),
                        pool, plain_tables(agg_of(pool), specs_slice),
                        true);
        }
    }
    out << "\n},\n\"inpool_same_artist\": {";
    first = true;
    for (auto& [perf, v] : by_perf) {
        if (v.size() < 5) continue;
        emit_inpool(out, first, perf, v, slice_tables(v), true);
    }
    out << "\n},\n\"inpool_same_album\": {\"albums\": {";
    first = true;
    // Aggregate over album pools: each album charged its own
    // table+container; gross/standalone summed.
    std::map<std::string, double> album_agg_gross, album_agg_oh_raw,
        album_agg_oh_coded;
    double album_agg_standalone = 0;
    size_t album_agg_tracks = 0;
    for (auto& [album, v] : albums) {
        auto tables = slice_tables(v);
        auto ev = eval_tables(v, tables);
        double standalone = standalone_of(v);
        album_agg_standalone += standalone;
        album_agg_tracks += v.size();
        for (size_t tb = 0; tb < tables.size(); ++tb) {
            double gross = 0;
            for (size_t ti = 0; ti < v.size(); ++ti)
                gross += ev.saving[ti][tb];
            album_agg_gross[tables[tb].label] += gross;
            album_agg_oh_raw[tables[tb].label] +=
                overhead_bytes(v, tables[tb].bytes());
            album_agg_oh_coded[tables[tb].label] +=
                overhead_bytes(v, coded_table_bytes(tables[tb]));
        }
        emit_inpool(out, first, album, v, tables, true);
    }
    out << "\n},\"aggregate\": {\"n_albums\":" << albums.size()
        << ",\"n_tracks\":" << album_agg_tracks
        << ",\"standalone_bits\":" << album_agg_standalone
        << ",\"variants\":{";
    {
        bool fv = true;
        for (auto& [label, gross] : album_agg_gross) {
            out << (fv ? "\n" : ",\n") << "\"" << label
                << "\":{\"gross_pct\":"
                << 100.0 * gross / album_agg_standalone
                << ",\"charged_raw_pct\":"
                << 100.0 * (gross - 8.0 * album_agg_oh_raw[label]) /
                       album_agg_standalone
                << ",\"charged_coded_pct\":"
                << 100.0 * (gross - 8.0 * album_agg_oh_coded[label]) /
                       album_agg_standalone
                << "}";
            fv = false;
            std::fprintf(stderr,
                         "album-aggregate %s gross %+.4f%% charged_raw "
                         "%+.4f%% charged_coded %+.4f%%\n",
                         label.c_str(),
                         100.0 * gross / album_agg_standalone,
                         100.0 * (gross - 8.0 * album_agg_oh_raw[label]) /
                             album_agg_standalone,
                         100.0 *
                             (gross - 8.0 * album_agg_oh_coded[label]) /
                             album_agg_standalone);
        }
    }
    out << "}}},\n\"loo\": {";

    // ---- LOO cross-artist pools N=50/100 ----
    bool first_loo = true;
    for (size_t n : {50, 100}) {
        auto pool = first_n(cross, n);
        auto pool_agg = agg_of(pool);
        LooAcc acc;
        acc.held = pool;
        for (size_t hi = 0; hi < pool.size(); ++hi) {
            const TrackCache* held = pool[hi];
            std::vector<const TrackCache*> loo_train, other_pool;
            for (auto* t : pool)
                if (t != held) loo_train.push_back(t);
            for (auto* t : all)
                if (t != held &&
                    t->meta.performer != held->meta.performer)
                    other_pool.push_back(t);
            auto control = control_set(other_pool, loo_train.size(),
                                       "cross" + std::to_string(n) +
                                           "|" + held->meta.stem);
            std::vector<Table> tables;
            auto add_kind = [&](const std::vector<Agg>& agg,
                                const std::vector<const TrackCache*>& train,
                                const std::string& kind) {
                for (auto& sp : specs_curve) {
                    if (sp.label == "K2-a10" || sp.label == "K3-a1000")
                        continue;
                    tables.push_back(table_from_agg(agg, sp.key, sp.alpha,
                                                    sp.label, kind));
                }
                if (!train.empty())
                    tables.push_back(train_hierarchical(
                        agg, train, Key::K1, 100, 1000,
                        "hier-K1a100+K2a1000", kind));
            };
            add_kind(agg_minus(pool_agg, {held}), loo_train, "loo");
            add_kind(agg_of(control), control, "control");
            add_kind(agg_minus(agg_all, {held}), {}, "generic");
            // Generic hier child = all others (streamed exactly).
            {
                std::vector<const TrackCache*> generic_train;
                for (auto* t : all)
                    if (t != held) generic_train.push_back(t);
                tables.push_back(train_hierarchical(
                    agg_minus(agg_all, {held}), generic_train, Key::K1,
                    100, 1000, "hier-K1a100+K2a1000", "generic"));
            }
            auto ev = eval_tables({held}, tables);
            acc.add(hi, tables, ev);
        }
        out << (first_loo ? "\n" : ",\n");
        first_loo = false;
        acc.emit(out, "cross" + std::to_string(n),
                 ",\"pool_overhead_raw_k2_bytes\":" +
                     std::to_string((long long)overhead_bytes(pool, kK2)));
    }

    // ---- LOO same-artist (performers >=4) + population hierarchy ----
    {
        LooAcc acc;
        for (auto& [perf, v] : by_perf)
            if (v.size() >= 4)
                acc.held.insert(acc.held.end(), v.begin(), v.end());
        std::sort(acc.held.begin(), acc.held.end(),
                  [](const TrackCache* a, const TrackCache* b) {
                      return a->meta.stem < b->meta.stem;
                  });
        for (size_t hi = 0; hi < acc.held.size(); ++hi) {
            const TrackCache* held = acc.held[hi];
            std::vector<const TrackCache*> artist_train, other_pool;
            for (auto* t : all) {
                if (t == held) continue;
                if (t->meta.performer == held->meta.performer)
                    artist_train.push_back(t);
                else
                    other_pool.push_back(t);
            }
            auto control = control_set(other_pool, artist_train.size(),
                                       "artist|" + held->meta.stem);
            auto generic_agg = agg_minus(agg_all, {held});
            std::vector<Table> tables;
            for (auto& sp : specs_slice) {
                tables.push_back(table_from_agg(agg_of(artist_train),
                                                sp.key, sp.alpha,
                                                sp.label, "loo"));
                tables.push_back(table_from_agg(agg_of(control), sp.key,
                                                sp.alpha, sp.label,
                                                "control"));
                tables.push_back(table_from_agg(generic_agg, sp.key,
                                                sp.alpha, sp.label,
                                                "generic"));
            }
            for (double ca : {1000.0, 10000.0}) {
                std::string label =
                    "hier-genericK2a1000+childa" +
                    std::to_string((int)ca);
                tables.push_back(train_hierarchical(
                    generic_agg, artist_train, Key::K2, 1000, ca, label,
                    "loo"));
                tables.push_back(train_hierarchical(
                    generic_agg, control, Key::K2, 1000, ca, label,
                    "control"));
            }
            auto ev = eval_tables({held}, tables);
            acc.add(hi, tables, ev);
        }
        out << ",\n";
        acc.emit(out, "same_artist", "");
    }

    // ---- LOO same-album + population hierarchy ----
    {
        LooAcc acc;
        for (auto& [album, v] : albums)
            acc.held.insert(acc.held.end(), v.begin(), v.end());
        std::sort(acc.held.begin(), acc.held.end(),
                  [](const TrackCache* a, const TrackCache* b) {
                      return a->meta.stem < b->meta.stem;
                  });
        for (size_t hi = 0; hi < acc.held.size(); ++hi) {
            const TrackCache* held = acc.held[hi];
            std::vector<const TrackCache*> album_train, artist_pool,
                other_pool;
            for (auto* t : all) {
                if (t == held) continue;
                if (t->meta.album == held->meta.album)
                    album_train.push_back(t);
                else if (t->meta.performer == held->meta.performer)
                    artist_pool.push_back(t);
                else
                    other_pool.push_back(t);
            }
            auto control_other = control_set(
                other_pool, album_train.size(),
                "album-other|" + held->meta.stem);
            auto generic_agg = agg_minus(agg_all, {held});
            std::vector<Table> tables;
            for (auto& sp : specs_slice) {
                tables.push_back(table_from_agg(agg_of(album_train),
                                                sp.key, sp.alpha,
                                                sp.label, "loo"));
                tables.push_back(table_from_agg(agg_of(control_other),
                                                sp.key, sp.alpha,
                                                sp.label,
                                                "control_other"));
                tables.push_back(table_from_agg(generic_agg, sp.key,
                                                sp.alpha, sp.label,
                                                "generic"));
                if (artist_pool.size() >= album_train.size()) {
                    auto control_artist = control_set(
                        artist_pool, album_train.size(),
                        "album-artist|" + held->meta.stem);
                    tables.push_back(table_from_agg(
                        agg_of(control_artist), sp.key, sp.alpha,
                        sp.label, "control_artist"));
                }
            }
            for (double ca : {1000.0, 10000.0}) {
                std::string label =
                    "hier-genericK2a1000+childa" +
                    std::to_string((int)ca);
                tables.push_back(train_hierarchical(
                    generic_agg, album_train, Key::K2, 1000, ca, label,
                    "loo"));
                tables.push_back(train_hierarchical(
                    generic_agg, control_other, Key::K2, 1000, ca,
                    label, "control_other"));
            }
            auto ev = eval_tables({held}, tables);
            acc.add(hi, tables, ev);
        }
        out << ",\n";
        acc.emit(out, "same_album", "");
    }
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
            if (f.size() >= 5)
                metas.push_back({f[0], f[1], f[2], f[3], f[4]});
        }
    }
    fs::create_directories(cachedir);
    {
        std::ofstream m(cachedir + "/meta.tsv");
        for (auto& t : metas)
            m << t.stem << "\t" << t.performer << "\t" << t.album
              << "\t" << t.slice << "\t" << t.split << "\n";
    }
#pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < metas.size(); ++i) {
        std::string cache = cachedir + "/" + metas[i].stem + ".bin";
        if (!fs::exists(cache)) {
            auto tc = build_one(dumpdir + "/" + metas[i].stem + ".jsonl",
                                metas[i], cache);
            std::fprintf(stderr, "cached %s residuals %llu groups %llu\n",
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
                 "usage: pool_scaling build-cache <dumpdir> <meta.tsv> "
                 "<cachedir>\n       pool_scaling eval <cachedir> "
                 "<out.json>\n");
    return 2;
}
