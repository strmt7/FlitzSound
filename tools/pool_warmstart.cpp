// Pooled archive v1, second shared-state family: warm-start initial
// adaptive state (docs/POOL.md). Original clean-room prototype code.
//
// The delta-table family (tools/pool_archive_v1.cpp) measured
// leave-one-out gross saving ~0.001-0.003%, matched by the
// other-artist control: residual-bias tables do not carry a pool
// gain on top of the shipped generic tables. This tool develops
// the other shared statistical state in full instead of rejecting
// pooling on one family: the pool stores the INITIAL state of the
// method-3 enhanced(+cross) adaptive model -- ctx/ctx2/sse/isse/
// cross context probabilities, ICM count-state initial counts, and
// ISSE logit weights -- trained on the pool, so every leaf starts
// adapted to the pool instead of cold. Charged state size:
// 4,248 uint16 probabilities (8,496 B) + 384x2 count bytes (768 B)
// + 1,024 int32 ISSE weights (4,096 B) = 13,360 B, plus container
// overhead (tools/pool_container.py formula).
//
// Confound control, stated plainly: a GENERIC warm state trained on
// the frozen train split could ship as a decoder-known constant at
// zero marginal bytes (standalone codec improvement, not pooling).
// The pool claim is therefore only the increment of pool warm over
// generic warm, and leave-one-track-out pool warm must beat the
// other-artist control warm at equal training-set size. Pool warm
// frequencies shrink toward the generic frequencies (hierarchical
// shrinkage toward the generic model, alpha pseudo-counts).
//
// Pre-committed protocol (recorded before measurement):
//   screen: in-pool same14 + cross25, variants generic warm
//     (train-split aggregates, alpha=100 toward default init, ISSE
//     weights shrunk 0.5 toward identity, count-state total 32) and
//     pool warm alpha=10000 toward generic (ISSE weights shrunk 0.5
//     toward generic weights). Proceed to LOO only if the
//     pool-over-generic increment is >= 0.02% gross in-pool on
//     either pool, or generic warm alone is >= 0.05% (then generic
//     warm is a standalone finding worth its own lane).
//   loo: same10 + cross10, held track evaluated with warm state
//     trained on other pool tracks vs other-artist control (equal
//     size, deterministic stride) vs generic all-other (max data).
// Exact per-leaf admission against standalone bits from the
// pool_archive_v1 cache (same accounting). Default-init self-check
// reproduces cached enhanced/cross payload bits before any number
// is trusted.
//
// Usage: pool_warmstart <dumpdir> <meta.tsv> <cachedir> <screen|loo>
//        <out.json>
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/pool_warmstart.cpp -o /tmp/pool_warmstart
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
#include <fstream>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr double kHeaderBp = 27.0;
constexpr int kWarmBytes = 4248 * 2 + 384 * 2 + 1024 * 4;  // 13360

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

// Warm initial state. Default = shipped cold start.
struct WarmInit {
    uint16_t ctx[24][8], ctx2[24][8], sse[24][16], isse[24][16][8],
        cross[24][17];
    uint8_t cs_ctx[24][8][2], cs_ctx2[24][8][2];  // [c0, c1]
    int32_t iw0[512], iw1[512];
    WarmInit() {
        for (int b = 0; b < 24; ++b) {
            for (int i = 0; i < 8; ++i) {
                ctx[b][i] = ctx2[b][i] = 16384;
                cs_ctx[b][i][0] = cs_ctx[b][i][1] = 0;
                cs_ctx2[b][i][0] = cs_ctx2[b][i][1] = 0;
            }
            for (int pb = 0; pb < 16; ++pb) {
                sse[b][pb] = (uint16_t)(pb * 2048 + 1024);
                for (int h = 0; h < 8; ++h)
                    isse[b][pb][h] = (uint16_t)(pb * 2048 + 1024);
            }
            for (int i = 0; i < 17; ++i) cross[b][i] = 16384;
        }
        for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    }
};

// Enhanced(+cross) model with warm init; exact codec replication
// otherwise (see tools/pool_archive_v1.cpp).
struct EnhState {
    AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16], cross[24][17];
    AdaptiveProb isse[24][16][8];
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    bool cross_enabled = false;
    explicit EnhState(const WarmInit& w) {
        for (int b = 0; b < 24; ++b) {
            for (int self = 0; self < 2; ++self)
                for (int prev = 0; prev < 2; ++prev)
                    for (int next = 0; next < 2; ++next)
                        ctx[b][self][prev][next].p1 =
                            w.ctx[b][self * 4 + prev * 2 + next];
            for (int i = 0; i < 8; ++i) {
                ctx2[b][i].p1 = w.ctx2[b][i];
                cs_ctx[b][i].c0 = w.cs_ctx[b][i][0];
                cs_ctx[b][i].c1 = w.cs_ctx[b][i][1];
                cs_ctx2[b][i].c0 = w.cs_ctx2[b][i][0];
                cs_ctx2[b][i].c1 = w.cs_ctx2[b][i][1];
            }
            for (int pb = 0; pb < 16; ++pb) {
                sse[b][pb].p1 = w.sse[b][pb];
                for (int h = 0; h < 8; ++h) isse[b][pb][h].p1 = w.isse[b][pb][h];
            }
            for (int i = 0; i < 17; ++i) cross[b][i].p1 = w.cross[b][i];
        }
        for (int i = 0; i < 512; ++i) { iw0[i] = w.iw0[i]; iw1[i] = w.iw1[i]; }
    }
    AdaptiveProb *pend_prob, *pend_second, *pend_sse, *pend_isse, *pend_cross;
    int pend_bucket, pend_cidx, pend_pmb, pend_sid, pend_p, pend_pb,
        pend_hist, pend_cb;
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
        pend_hist = hist_ctx[bucket][cidx] & 7;
        pend_isse = &isse[bucket][pb][pend_hist];
        pend_cross = nullptr;
        pend_bucket = bucket;
        pend_cidx = cidx;
        pend_pmb = pmb;
        pend_pb = pb;
        pend_cb = cross_bucket;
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
        iw1[pend_sid] = std::max(-262144, std::min(262144, iw1[pend_sid]));
        cs_ctx[pend_bucket][pend_cidx].update(bit);
        cs_ctx2[pend_bucket][pend_pmb].update(bit);
        last_ctx[pend_bucket][pend_cidx] = (uint8_t)bit;
        hist_ctx[pend_bucket][pend_cidx] = (uint16_t)(
            ((hist_ctx[pend_bucket][pend_cidx] << 1) | bit) & 0xFFFF);
    }
};

struct Agg {
    uint64_t n = 0, ones = 0;
    void add(int bit) { ++n; ones += bit; }
    void add(const Agg& o) { n += o.n; ones += o.ones; }
    double freq() const { return n ? (double)ones / (double)n : 0.5; }
};
// Per-track context aggregates from the pool-mode pass (enhanced on
// stream 0, enhanced+cross on stream 1), plus final ISSE weights.
struct TrackAgg {
    Agg ctx[24][8], ctx2[24][8], sse[24][16], isse[24][16][8],
        cross[24][17];
    double iw0_sum[512] = {}, iw1_sum[512] = {};
    int leaves = 0;
    void add(const TrackAgg& o) {
        for (int b = 0; b < 24; ++b) {
            for (int i = 0; i < 8; ++i) {
                ctx[b][i].add(o.ctx[b][i]);
                ctx2[b][i].add(o.ctx2[b][i]);
            }
            for (int pb = 0; pb < 16; ++pb) {
                sse[b][pb].add(o.sse[b][pb]);
                for (int h = 0; h < 8; ++h) isse[b][pb][h].add(o.isse[b][pb][h]);
            }
            for (int i = 0; i < 17; ++i) cross[b][i].add(o.cross[b][i]);
        }
        for (int i = 0; i < 512; ++i) {
            iw0_sum[i] += o.iw0_sum[i];
            iw1_sum[i] += o.iw1_sum[i];
        }
        leaves += o.leaves;
    }
};

struct TrackMeta {
    std::string stem, performer, split, slice;
};
struct DumpLeaf {
    std::vector<int64_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    size_t seg_off = 0;
};
struct TrackData {
    TrackMeta meta;
    std::vector<DumpLeaf> leaves;
    std::map<int, std::vector<uint64_t>> cross_z;
    std::map<int, std::vector<char>> cross_known;
    // Standalone accounting from pool_archive_v1 cache, per leaf.
    std::vector<double> leaf_standalone, leaf_pool_payload_default;
    std::vector<int> leaf_bp;
    double standalone_bits = 0;
    TrackAgg agg;
};

TrackData load_track(const std::string& dumpdir, const std::string& cachedir,
                     const TrackMeta& meta) {
    TrackData td;
    td.meta = meta;
    std::ifstream in(dumpdir + "/" + meta.stem + ".jsonl");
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
        if (!lf.r.empty()) td.leaves.push_back(std::move(lf));
    }
    for (auto& lf : td.leaves) {
        if (lf.stream != 0 || lf.method < 0) continue;
        auto& zv = td.cross_z[lf.frame];
        auto& kv = td.cross_known[lf.frame];
        size_t need = lf.seg_off + lf.warmup + lf.r.size();
        if (zv.size() < need) { zv.resize(need, 0); kv.resize(need, 0); }
        for (size_t i = 0; i < lf.r.size(); ++i) {
            size_t idx = lf.seg_off + lf.warmup + i;
            int64_t r = lf.r[i];
            zv[idx] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
            kv[idx] = 1;
        }
    }
    // Cache leaf records: 64 B each after 32 B header (see
    // pool_archive_v1.cpp build_one layout).
    std::ifstream cache(cachedir + "/" + meta.stem + ".bin",
                        std::ios::binary);
    cache.seekg(16);
    uint64_t nl = 0, nr = 0;
    cache.read((char*)&nl, 8);
    cache.read((char*)&nr, 8);
    if (nl != td.leaves.size()) {
        std::fprintf(stderr, "leaf count mismatch %s cache %llu dump %zu\n",
                     meta.stem.c_str(), (unsigned long long)nl,
                     td.leaves.size());
        std::exit(1);
    }
    for (uint64_t i = 0; i < nl; ++i) {
        double other, plain, plain_corr, enh, cross;
        cache.read((char*)&other, 8);
        cache.read((char*)&plain, 8);
        cache.read((char*)&plain_corr, 8);
        cache.read((char*)&enh, 8);
        cache.read((char*)&cross, 8);
        uint64_t rb; uint32_t rc, res;
        cache.read((char*)&rb, 8);
        cache.read((char*)&rc, 4);
        cache.read((char*)&res, 4);
        uint8_t stream, bp;
        cache.read((char*)&stream, 1);
        cache.read((char*)&bp, 1);
        char pad[6];
        cache.read(pad, 6);
        double standalone = other;
        if (bp)
            standalone = std::min(
                standalone, kHeaderBp + std::min({plain, enh, cross}));
        td.leaf_standalone.push_back(standalone);
        td.leaf_pool_payload_default.push_back(stream == 1 ? cross : enh);
        td.leaf_bp.push_back(bp);
        td.standalone_bits += standalone;
    }
    return td;
}

// One pool-mode pass over a track. If agg != nullptr, collect
// context aggregates + final ISSE weights (training pass, default
// or any init; aggregates are defined under the pass's own model).
// Returns per-leaf payload bits.
std::vector<double> pool_pass(const TrackData& td, const WarmInit& warm,
                              TrackAgg* agg) {
    std::vector<double> leaf_bits(td.leaves.size(), 0.0);
    for (size_t li = 0; li < td.leaves.size(); ++li) {
        const auto& lf = td.leaves[li];
        if (!td.leaf_bp[li]) continue;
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
        const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
        EnhState model(warm);
        model.cross_enabled = lf.stream == 1;
        std::vector<uint8_t> sig(n, 0);
        WindowMax wm;
        double bits = 0;
        for (int plane = max_plane; plane >= 0; --plane) {
            const int bucket = std::min(plane, 23);
            wm.reset(bw);
            int prev_sig = 0;
            uint64_t prev_z = 0;
            for (size_t i = 0; i < n; ++i) {
                const int bit = (int)((z[i] >> plane) & 1u);
                const int self_sig = sig[i];
                const int next_sig = i + 1 < n ? sig[i + 1] : 0;
                const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
                const int pmb =
                    std::min(7, std::bit_width(prev_z >> (plane + 1)));
                int cb = 16;
                if (model.cross_enabled) {
                    auto it = td.cross_z.find(lf.frame);
                    if (it != td.cross_z.end()) {
                        size_t idx = lf.seg_off + lf.warmup + i;
                        if (idx < it->second.size() &&
                            td.cross_known.at(lf.frame)[idx]) {
                            uint64_t cz = it->second[idx];
                            int mag = std::min(
                                7, std::bit_width(cz >> (plane + 1)));
                            cb = mag * 2 + (int)((cz >> plane) & 1u);
                        }
                    }
                }
                int p = model.probability(bucket, self_sig, cidx, pmb,
                                          wm.bucket(plane), cb);
                bits += LOGCOST[p][bit];
                if (agg) {
                    agg->ctx[bucket][cidx].add(bit);
                    agg->ctx2[bucket][pmb].add(bit);
                    agg->sse[bucket][model.pend_pb].add(bit);
                    agg->isse[bucket][model.pend_pb][model.pend_hist].add(bit);
                    if (model.cross_enabled)
                        agg->cross[bucket][cb].add(bit);
                }
                model.update(bit);
                if (bit) sig[i] = 1;
                prev_sig = sig[i];
                prev_z = z[i];
                wm.advance(bw, (int)i);
            }
        }
        leaf_bits[li] = bits;
        if (agg) {
            for (int i = 0; i < 512; ++i) {
                agg->iw0_sum[i] += model.iw0[i];
                agg->iw1_sum[i] += model.iw1[i];
            }
            ++agg->leaves;
        }
    }
    return leaf_bits;
}

double saving_bits(const TrackData& td,
                   const std::vector<double>& leaf_payload) {
    double saving = 0;
    for (size_t li = 0; li < td.leaves.size(); ++li) {
        if (!td.leaf_bp[li]) continue;
        double pool_leaf = kHeaderBp + leaf_payload[li];
        if (pool_leaf < td.leaf_standalone[li])
            saving += td.leaf_standalone[li] - pool_leaf;
    }
    return saving;
}

uint16_t freq_to_p1(double f) {
    return (uint16_t)std::max(1.0, std::min(32767.0, std::round(f * 32768)));
}
// Warm state from aggregates, shrunk toward a prior warm state with
// alpha pseudo-counts per context; ISSE weights shrunk toward the
// prior weights by iw_shrink (fraction of the way from prior to
// trained average). Count-state total 32 from shrunk frequencies.
WarmInit warm_from(const TrackAgg& agg, const WarmInit& prior, double alpha,
                   double iw_shrink) {
    WarmInit w;
    auto shrink = [&](const Agg& a, uint16_t prior_p1) {
        double pf = prior_p1 / 32768.0;
        double f = ((double)a.ones + alpha * pf) / ((double)a.n + alpha);
        return freq_to_p1(f);
    };
    for (int b = 0; b < 24; ++b) {
        for (int i = 0; i < 8; ++i) {
            w.ctx[b][i] = shrink(agg.ctx[b][i], prior.ctx[b][i]);
            w.ctx2[b][i] = shrink(agg.ctx2[b][i], prior.ctx2[b][i]);
            double f1 = w.ctx[b][i] / 32768.0;
            double f2 = w.ctx2[b][i] / 32768.0;
            w.cs_ctx[b][i][1] = (uint8_t)std::round(32 * f1);
            w.cs_ctx[b][i][0] = (uint8_t)(32 - w.cs_ctx[b][i][1]);
            w.cs_ctx2[b][i][1] = (uint8_t)std::round(32 * f2);
            w.cs_ctx2[b][i][0] = (uint8_t)(32 - w.cs_ctx2[b][i][1]);
        }
        for (int pb = 0; pb < 16; ++pb) {
            w.sse[b][pb] = shrink(agg.sse[b][pb], prior.sse[b][pb]);
            for (int h = 0; h < 8; ++h)
                w.isse[b][pb][h] =
                    shrink(agg.isse[b][pb][h], prior.isse[b][pb][h]);
        }
        for (int i = 0; i < 17; ++i)
            w.cross[b][i] = shrink(agg.cross[b][i], prior.cross[b][i]);
    }
    for (int i = 0; i < 512; ++i) {
        double avg0 = agg.leaves ? agg.iw0_sum[i] / agg.leaves : 65536;
        double avg1 = agg.leaves ? agg.iw1_sum[i] / agg.leaves : 0;
        w.iw0[i] = (int32_t)std::round(prior.iw0[i] +
                                       iw_shrink * (avg0 - prior.iw0[i]));
        w.iw1[i] = (int32_t)std::round(prior.iw1[i] +
                                       iw_shrink * (avg1 - prior.iw1[i]));
        w.iw0[i] = std::max(0, std::min(262144, w.iw0[i]));
        w.iw1[i] = std::max(-262144, std::min(262144, w.iw1[i]));
    }
    return w;
}

double overhead_bytes(const std::vector<const TrackData*>& tracks,
                      int state_bytes) {
    double b = 64 + 64 + (state_bytes > 0 ? 96 + state_bytes : 0);
    for (auto* t : tracks) b += 80 + (double)t->meta.stem.size() + 4;
    return b;
}

}  // namespace

int main(int argc, char** argv) {
    static bool once = init_luts();
    (void)once;
    if (argc < 6) {
        std::fprintf(stderr,
                     "usage: pool_warmstart <dumpdir> <meta.tsv> "
                     "<cachedir> <screen|loo> <out.json>\n");
        return 2;
    }
    std::string dumpdir = argv[1], meta_path = argv[2], cachedir = argv[3],
                mode = argv[4], out_path = argv[5];
    std::vector<TrackMeta> metas;
    {
        std::ifstream in(meta_path);
        std::string line;
        while (std::getline(in, line)) {
            auto f = split_tab(line);
            if (f.size() >= 3)
                metas.push_back({f[0], f[1], f[2], f.size() > 3 ? f[3] : ""});
        }
    }
    std::sort(metas.begin(), metas.end(),
              [](const TrackMeta& a, const TrackMeta& b) {
                  return a.stem < b.stem;
              });
    std::vector<TrackData> tracks;
    for (auto& m : metas) tracks.push_back(load_track(dumpdir, cachedir, m));
    std::vector<const TrackData*> all;
    for (auto& t : tracks) all.push_back(&t);
    // Training aggregates per track (default-init pool-mode pass),
    // with default-init self-check against cached payload bits.
#pragma omp parallel for schedule(dynamic)
    for (size_t i = 0; i < tracks.size(); ++i) {
        WarmInit def;
        auto leaf_bits = pool_pass(tracks[i], def, &tracks[i].agg);
        double max_diff = 0;
        for (size_t li = 0; li < leaf_bits.size(); ++li)
            if (tracks[i].leaf_bp[li])
                max_diff = std::max(
                    max_diff, std::abs(leaf_bits[li] -
                                       tracks[i].leaf_pool_payload_default[li]));
        if (max_diff > 0.01) {
            std::fprintf(stderr, "SELF-CHECK FAIL %s max leaf diff %.4f bits\n",
                         tracks[i].meta.stem.c_str(), max_diff);
            std::exit(1);
        }
    }
    std::fprintf(stderr, "aggregates + self-check done (%zu tracks)\n",
                 tracks.size());

    auto sum_agg = [](const std::vector<const TrackData*>& v) {
        TrackAgg a;
        for (auto* t : v) a.add(t->agg);
        return a;
    };
    std::vector<const TrackData*> train_split, loyalty;
    for (auto* t : all) {
        if (t->meta.split == "train") train_split.push_back(t);
        if (t->meta.performer == "Loyalty Freak Music") loyalty.push_back(t);
    }
    std::vector<const TrackData*> cross;
    {
        std::map<std::string, std::vector<const TrackData*>> by_perf;
        for (auto* t : all) by_perf[t->meta.performer].push_back(t);
        size_t round = 0;
        while (cross.size() < 25) {
            bool added = false;
            for (auto& [perf, v] : by_perf)
                if (round < v.size() && cross.size() < 25) {
                    cross.push_back(v[round]);
                    added = true;
                }
            if (!added) break;
            ++round;
        }
    }
    WarmInit def;
    WarmInit generic = warm_from(sum_agg(train_split), def, 100.0, 0.5);

    std::ofstream out(out_path);
    out << "{\n\"mode\":\"" << mode << "\",\"warm_bytes\":" << kWarmBytes
        << ",\"results\":{";
    bool first = true;
    auto eval_pool = [&](const std::string& name,
                         const std::vector<const TrackData*>& pool,
                         const std::vector<std::pair<std::string, WarmInit>>&
                             variants) {
        double standalone = 0;
        for (auto* t : pool) standalone += t->standalone_bits;
        std::vector<std::vector<double>> per_track(
            pool.size(), std::vector<double>(variants.size(), 0.0));
#pragma omp parallel for schedule(dynamic)
        for (size_t ti = 0; ti < pool.size(); ++ti)
            for (size_t vi = 0; vi < variants.size(); ++vi)
                per_track[ti][vi] = saving_bits(
                    *pool[ti], pool_pass(*pool[ti], variants[vi].second,
                                         nullptr));
        out << (first ? "\n" : ",\n") << "\"" << name << "\":{\"n\":"
            << pool.size() << ",\"standalone_bits\":" << standalone
            << ",\"variants\":{";
        for (size_t vi = 0; vi < variants.size(); ++vi) {
            double gross = 0;
            for (size_t ti = 0; ti < pool.size(); ++ti)
                gross += per_track[ti][vi];
            double oh = overhead_bytes(pool, kWarmBytes);
            out << (vi ? "," : "") << "\n\"" << variants[vi].first
                << "\":{\"gross_saving_bits\":" << gross
                << ",\"gross_pct\":" << 100.0 * gross / standalone
                << ",\"charged_pct\":"
                << 100.0 * (gross - 8.0 * oh) / standalone
                << ",\"per_track_saving_bits\":[";
            for (size_t ti = 0; ti < pool.size(); ++ti)
                out << (ti ? "," : "") << per_track[ti][vi];
            out << "]}";
            std::fprintf(stderr, "%s %s gross %+.4f%% charged %+.4f%%\n",
                         name.c_str(), variants[vi].first.c_str(),
                         100.0 * gross / standalone,
                         100.0 * (gross - 8.0 * oh) / standalone);
        }
        out << "}}";
        first = false;
    };

    if (mode == "screen") {
        for (auto [name, pool] :
             {std::pair<std::string, std::vector<const TrackData*>>(
                  "same14", loyalty),
              {"cross25", cross}}) {
            WarmInit pool_warm =
                warm_from(sum_agg(pool), generic, 10000.0, 0.5);
            eval_pool(name, pool,
                      {{"generic-warm", generic},
                       {"pool-warm-a10000", pool_warm}});
        }
    } else if (mode == "loo") {
        auto first_n = [](const std::vector<const TrackData*>& v, size_t n) {
            return std::vector<const TrackData*>(v.begin(), v.begin() + n);
        };
        for (auto [name, pool, same_artist] :
             {std::tuple<std::string, std::vector<const TrackData*>, bool>(
                  "same10", first_n(loyalty, 10), true),
              {"cross10", first_n(cross, 10), false}}) {
            double standalone = 0;
            for (auto* t : pool) standalone += t->standalone_bits;
            std::vector<std::array<double, 3>> saving(pool.size());
            for (size_t hi = 0; hi < pool.size(); ++hi) {
                const TrackData* held = pool[hi];
                std::vector<const TrackData*> loo_train, control_pool,
                    generic_train;
                for (auto* t : pool)
                    if (t != held) loo_train.push_back(t);
                for (auto* t : all) {
                    if (t == held) continue;
                    generic_train.push_back(t);
                    bool in_pool =
                        std::find(pool.begin(), pool.end(), t) != pool.end();
                    if (same_artist) {
                        if (t->meta.performer != held->meta.performer)
                            control_pool.push_back(t);
                    } else if (!in_pool &&
                               t->meta.performer != held->meta.performer) {
                        control_pool.push_back(t);
                    }
                }
                std::vector<const TrackData*> control;
                for (size_t k = 0; k < loo_train.size(); ++k)
                    control.push_back(
                        control_pool[(hi + k * 3) % control_pool.size()]);
                WarmInit loo_warm =
                    warm_from(sum_agg(loo_train), generic, 10000.0, 0.5);
                WarmInit control_warm =
                    warm_from(sum_agg(control), generic, 10000.0, 0.5);
                WarmInit generic_warm =
                    warm_from(sum_agg(generic_train), def, 100.0, 0.5);
                saving[hi] = {
                    saving_bits(*held, pool_pass(*held, loo_warm, nullptr)),
                    saving_bits(*held,
                                pool_pass(*held, control_warm, nullptr)),
                    saving_bits(*held,
                                pool_pass(*held, generic_warm, nullptr))};
                std::fprintf(stderr, "loo %s held %s done\n", name.c_str(),
                             held->meta.stem.c_str());
            }
            out << (first ? "\n" : ",\n") << "\"" << name << "\":{\"n\":"
                << pool.size() << ",\"standalone_bits\":" << standalone
                << ",\"variants\":{";
            const char* kinds[3] = {"loo-warm", "control-warm",
                                    "generic-warm"};
            for (int kind = 0; kind < 3; ++kind) {
                double gross = 0;
                for (auto& s : saving) gross += s[kind];
                double oh = overhead_bytes(pool, kWarmBytes);
                out << (kind ? "," : "") << "\n\"" << kinds[kind]
                    << "\":{\"gross_saving_bits\":" << gross
                    << ",\"gross_pct\":" << 100.0 * gross / standalone
                    << ",\"charged_pct\":"
                    << 100.0 * (gross - 8.0 * oh) / standalone
                    << ",\"per_track_saving_bits\":[";
                for (size_t hi = 0; hi < pool.size(); ++hi)
                    out << (hi ? "," : "") << saving[hi][kind];
                out << "]}";
                std::fprintf(stderr, "loo %s %s gross %+.4f%%\n",
                             name.c_str(), kinds[kind],
                             100.0 * gross / standalone);
            }
            out << "}}";
            first = false;
        }
    } else {
        std::fprintf(stderr, "unknown mode %s\n", mode.c_str());
        return 2;
    }
    out << "\n}\n}\n";
    return 0;
}
