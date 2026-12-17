// B11 charged per-track / pool AI adapter probe.
//
// Question: a tiny adapter (lookup-table deltas, a factorized
// additive logit model, or a tiny MLP) trained per track -- or once
// per pool of tracks -- on top of the current enhanced+cross
// bitplane probability, with its quantized weights charged in full
// (8 bits/parameter + header) and per-leaf exact admission against
// the current coder: does it pay for its own bytes?
//
// The adapter is a final-stage logit shift applied after the
// enhanced (mode 1) / enhanced+cross (mode 2) probability, by the
// same integer odds scaling as the shipped correction tables.
// Adaptation state updates depend only on the pre-adapter
// probability and the coded bit, so rows are exact: training on a
// track's own rows and evaluating on the same rows with the weight
// bytes charged is the realizable encoder protocol (like
// per-segment predictor coefficients), not leakage. Split-half
// within-track, per-performer pool, whole-pool and
// train-split->held-out generic controls are measured alongside.
//
// Baseline replication is the shipped coder: plain (mode 0),
// enhanced (mode 1, kLocalMaxDeltaQ) and enhanced+cross (mode 2,
// stream 1 only, kCrossLocalMaxDeltaQ) ideal bits + 27 header
// bits, per-leaf min against Rice / partitioned Rice (exact) and
// arithmetic (ideal), bitplane only for leaves >= 256 residuals --
// the joint_cross_probe protocol with shipped tables and header.
// Adapter leaves are charged +1 bit (a mode-3 signalling design
// would make even that free; charged anyway, conservative).
//
// Usage:
//   adapter_probe extract <splits.json> <dumpdir> <cachedir>
//   adapter_probe eval <cachedir> [max_heldout_tracks]
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/adapter_probe.cpp -o /tmp/adapter_probe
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
#include <vector>

namespace fs = std::filesystem;
namespace detail = flitzsound::detail;
namespace {

// ---------- shared replication (from joint_cross_probe / codec) ----------
struct LeafIn {
    std::vector<int64_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    size_t seg_off = 0;
};
struct TrackIn {
    std::string name, performer, split;
    std::vector<LeafIn> leaves;
    std::map<int, std::vector<uint64_t>> cross_z;
    std::map<int, std::vector<char>> cross_known;
};
int64_t parse_int_after(const std::string& s, const char* key) {
    size_t p = s.find(key);
    if (p == std::string::npos) return 0;
    p += strlen(key);
    bool neg = false;
    if (s[p] == '-') { neg = true; ++p; }
    int64_t v = 0;
    while (p < s.size() && isdigit((unsigned char)s[p]))
        v = v * 10 + (s[p++] - '0');
    return neg ? -v : v;
}

std::map<std::string, std::pair<std::string, std::string>> load_meta(
    const std::string& splits_path) {
    std::ifstream sf(splits_path);
    std::string sj((std::istreambuf_iterator<char>(sf)),
                   std::istreambuf_iterator<char>());
    std::map<std::string, std::pair<std::string, std::string>> meta;
    size_t pos = 0;
    while (true) {
        size_t q = sj.find("\"performer\": \"", pos);
        if (q == std::string::npos) break;
        size_t v0 = q + 14, v1 = sj.find('"', v0);
        size_t s0 = sj.find("\"split\": \"", v1) + 10;
        size_t s1 = sj.find('"', s0);
        size_t f1 = sj.rfind(".flac\"", q);
        size_t f0 = sj.rfind('"', f1 - 1) + 1;
        meta[sj.substr(f0, f1 - f0)] = {sj.substr(v0, v1 - v0),
                                        sj.substr(s0, s1 - s0)};
        pos = s1;
    }
    return meta;
}

TrackIn load_one_dump(const std::string& path, const std::string& base,
                      const std::string& performer,
                      const std::string& split) {
    TrackIn tr;
    tr.name = base;
    tr.performer = performer;
    tr.split = split;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        size_t p = line.find("\"coded_residuals\":[");
        if (p == std::string::npos) continue;
        LeafIn lf;
        lf.frame = (int)parse_int_after(line, "\"frame\":");
        lf.stream = (int)parse_int_after(line, "\"stream\":");
        lf.seg_off = (size_t)parse_int_after(line, "\"segment_offset\":");
        lf.warmup = (int)parse_int_after(line, "\"warmup\":");
        lf.method = (int)parse_int_after(line, "\"entropy_method\":");
        const char* s = line.c_str() + p + 19;
        while (*s && *s != ']') {
            char* end;
            long long v = strtoll(s, &end, 10);
            if (end == s) break;
            lf.r.push_back(v);
            s = end;
            if (*s == ',') ++s;
        }
        if (!lf.r.empty()) tr.leaves.push_back(std::move(lf));
    }
    for (auto& lf : tr.leaves) {
        if (lf.stream != 0 || lf.method < 0) continue;
        auto& zv = tr.cross_z[lf.frame];
        auto& kv = tr.cross_known[lf.frame];
        size_t need = lf.seg_off + lf.warmup + lf.r.size();
        if (zv.size() < need) { zv.resize(need, 0); kv.resize(need, 0); }
        for (size_t i = 0; i < lf.r.size(); ++i) {
            size_t idx = lf.seg_off + lf.warmup + i;
            int64_t r = lf.r[i];
            zv[idx] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
            kv[idx] = 1;
        }
    }
    return tr;
}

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

double LOGCOST[32768][2];
int odds_scale(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    const uint64_t factor = detail::kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = (uint64_t)p * factor;
    uint64_t out =
        (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
// COST_DQ[dq+128][p][bit]: exact ideal bits after adapter delta.
float* COST_DQ = nullptr;
bool init_luts() {
    for (int p = 1; p < 32768; ++p) {
        LOGCOST[p][1] = -std::log2(p / 32768.0);
        LOGCOST[p][0] = -std::log2(1.0 - p / 32768.0);
    }
    LOGCOST[0][0] = LOGCOST[0][1] = 15.0;
    COST_DQ = new float[256 * 32768 * 2];
    for (int dq = -127; dq <= 127; ++dq)
        for (int p = 0; p < 32768; ++p) {
            int q = odds_scale(std::max(1, p), dq);
            COST_DQ[((dq + 128) * 32768 + p) * 2 + 1] =
                (float)LOGCOST[q][1];
            COST_DQ[((dq + 128) * 32768 + p) * 2 + 0] =
                (float)LOGCOST[q][0];
        }
    return true;
}

struct WindowMax {
    int counts[64] = {};
    int cur_max = 0;
    void reset(const std::vector<int>& bw) {
        std::memset(counts, 0, sizeof counts);
        cur_max = 0;
        const int n = (int)bw.size();
        for (int j = 1; j <= 8 && j < n; ++j) add(bw[j]);
    }
    void add(int v) {
        ++counts[v];
        if (v > cur_max) cur_max = v;
    }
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

struct CountState {
    uint16_t c0 = 0, c1 = 0;
    int prob() const {
        uint64_t num = (20ull * c1 + 1) * 32768;
        uint64_t den = 20ull * (c0 + c1) + 2;
        return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, num / den));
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

// ---------- cache records ----------
struct Row {
    uint16_t p;       // final enhanced(+cross) probability, Q15
    uint16_t leaf;
    uint8_t bit;
    uint8_t plane;    // bucket min(plane,23)
    uint8_t sigpack;  // sig | prev<<1 | next<<2 | stream<<3
    uint8_t lm;
};
struct LeafRec {
    double other, plain_i, corr_i, enh_i, cross_i;  // ideal payload bits
    uint32_t n;
    uint32_t frame;
    uint32_t seg_off;
    uint8_t stream;
    uint8_t pad[3];
    double baseline() const {  // current shipped coder, exact admission
        if (n < 256) return other;
        return std::min({other, 27.0 + plain_i, 27.0 + enh_i,
                         27.0 + cross_i});
    }
    double old_current() const {  // pre-enhanced coder (validation)
        if (n < 256) return other;
        return std::min({other, 26.0 + plain_i, 26.0 + corr_i});
    }
    bool enh_wins() const {
        return n >= 256 && std::min(27.0 + enh_i, 27.0 + cross_i) <=
                               std::min(other, 27.0 + plain_i);
    }
};
struct TrackCache {
    std::string name, performer, split;
    std::vector<LeafRec> leaves;
    std::vector<Row> rows;
    uint64_t residuals = 0;
    double baseline_bits = 0, old_bits = 0;
};

// One bitplane pass. mode 0 plain (also tracks correction-table
// bits), 1 enhanced, 2 enhanced+cross. If rows_out, appends one
// Row per coded bit with the final probability (mode 1/2 only).
double bitplane_pass(const TrackIn& track, const LeafIn& leaf, int mode,
                     int leaf_idx, std::vector<Row>* rows_out,
                     double* corr_bits_out) {
    static bool once = init_luts();
    (void)once;
    const auto& residuals = leaf.r;
    const size_t n = residuals.size();
    std::vector<uint64_t> z(n);
    std::vector<int> bw(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
        const int64_t r = residuals[i];
        z[i] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16], cross[24][17];
    AdaptiveProb isse[24][16][8];
    for (int b = 0; b < 24; ++b)
        for (int pb = 0; pb < 16; ++pb) {
            sse[b][pb].p1 = (uint32_t)(pb * 2048 + 1024);
            for (int h = 0; h < 8; ++h)
                isse[b][pb][h].p1 = (uint32_t)(pb * 2048 + 1024);
        }
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    const bool enhanced = mode >= 1;
    const int rate = enhanced ? 6 : 5;
    std::vector<uint8_t> sig(n, 0);
    WindowMax wm;
    double bits = 0, corr_bits = 0;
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
            AdaptiveProb& prob = ctx[bucket][self_sig][prev_sig][next_sig];
            const int pmb =
                std::min(7, std::bit_width(prev_z >> (plane + 1)));
            AdaptiveProb& second = ctx2[bucket][pmb];
            const int pb = std::min(15, (int)(prob.p1 >> 11));
            AdaptiveProb* sse_prob = &sse[bucket][pb];
            AdaptiveProb* isse_prob = nullptr;
            AdaptiveProb* cross_prob = nullptr;
            int p_mix, p_final;
            int sid = 0;
            int32_t ix_q12 = 0;
            if (!enhanced) {
                p_mix = (int)((2 * prob.p1 + second.p1 + sse_prob->p1) >> 2);
                p_mix = std::max(1, std::min(32767, p_mix));
                p_final = p_mix;
                int p_corr = odds_scale(
                    p_mix, detail::kCorrectionDeltaQ[p_mix >> 10][bucket]
                                                    [self_sig]);
                corr_bits += LOGCOST[p_corr][bit];
            } else {
                isse_prob = &isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
                if (mode == 2) {
                    int cb = 16;
                    auto it = track.cross_z.find(leaf.frame);
                    if (it != track.cross_z.end()) {
                        size_t idx = leaf.seg_off + leaf.warmup + i;
                        if (idx < it->second.size() &&
                            track.cross_known.at(leaf.frame)[idx]) {
                            uint64_t cz = it->second[idx];
                            int mag = std::min(
                                7, std::bit_width(cz >> (plane + 1)));
                            cb = mag * 2 + (int)((cz >> plane) & 1u);
                        }
                    }
                    cross_prob = &cross[bucket][cb];
                    p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                             cs_ctx2[bucket][pmb].prob() +
                             (int)isse_prob->p1 +
                             2 * (int)cross_prob->p1) / 6;
                } else {
                    p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                             cs_ctx2[bucket][pmb].prob() +
                             (int)isse_prob->p1) >> 2;
                }
                p_mix = std::max(1, std::min(32767, p_mix));
                sid = cs_ctx[bucket][cidx].state_id(last_ctx[bucket][cidx]);
                ix_q12 = detail::kLogitQ12[p_mix];
                int64_t a_q12 = ((int64_t)iw0[sid] * ix_q12 >> 16) +
                                (iw1[sid] >> 4);
                a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
                p_mix = detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
                int p_corr = odds_scale(
                    p_mix, detail::kCorrectionDeltaQ[p_mix >> 10][bucket]
                                                    [self_sig]);
                const int lm = wm.bucket(plane);
                p_final = odds_scale(
                    p_corr,
                    mode == 2
                        ? detail::kCrossLocalMaxDeltaQ[p_mix >> 10][bucket]
                                                      [self_sig][lm]
                        : detail::kLocalMaxDeltaQ[p_mix >> 10][bucket]
                                                 [self_sig][lm]);
                if (rows_out) {
                    Row row;
                    row.p = (uint16_t)p_final;
                    row.leaf = (uint16_t)leaf_idx;
                    row.bit = (uint8_t)bit;
                    row.plane = (uint8_t)bucket;
                    row.sigpack = (uint8_t)(self_sig | (prev_sig << 1) |
                                            (next_sig << 2) |
                                            (leaf.stream << 3));
                    row.lm = (uint8_t)lm;
                    rows_out->push_back(row);
                }
            }
            bits += LOGCOST[p_final][bit];
            prob.update(bit, rate);
            second.update(bit, rate);
            sse_prob->update(bit, rate);
            if (enhanced) {
                isse_prob->update(bit);
                if (cross_prob) cross_prob->update(bit);
                const int64_t err_q12 = (p_mix >> 3) - (bit ? 4096 : 0);
                iw1[sid] -= (int32_t)(err_q12 * 4 / 50);
                iw0[sid] -= (int32_t)(err_q12 * ix_q12 / 51200);
                iw0[sid] = std::max(0, std::min(262144, iw0[sid]));
                iw1[sid] = std::max(-262144, std::min(262144, iw1[sid]));
                cs_ctx[bucket][cidx].update(bit);
                cs_ctx2[bucket][pmb].update(bit);
                last_ctx[bucket][cidx] = (uint8_t)bit;
                hist_ctx[bucket][cidx] =
                    (uint16_t)(((hist_ctx[bucket][cidx] << 1) | bit) & 0xFFFF);
            }
            if (bit) sig[i] = 1;
            prev_sig = sig[i];
            prev_z = z[i];
            wm.advance(bw, (int)i);
        }
    }
    if (corr_bits_out) *corr_bits_out = corr_bits;
    return bits;
}

int extract(const char* splits, const char* dumpdir, const char* cachedir) {
    auto meta = load_meta(splits);
    std::vector<std::string> names;
    for (auto& [name, _] : meta) names.push_back(name);
    std::sort(names.begin(), names.end());
    std::printf("tracks %zu\n", names.size());
    fs::create_directories(cachedir);
    {
        std::ofstream index(std::string(cachedir) + "/index.tsv");
        for (auto& name : names)
            index << name << '\t' << meta[name].second << '\t'
                  << meta[name].first << '\n';
    }
#pragma omp parallel for schedule(dynamic) num_threads(2)
    for (size_t ti = 0; ti < names.size(); ++ti) {
        const std::string& name = names[ti];
        std::string bin = std::string(cachedir) + "/" + name + ".bin";
        std::error_code ec;
        if (fs::exists(bin, ec) && fs::file_size(bin, ec) > 16) {
            std::fprintf(stderr, "extract %s cached\n", name.c_str());
            continue;
        }
        TrackIn tr = load_one_dump(std::string(dumpdir) + "/" + name + ".jsonl",
                                   name, meta[name].first, meta[name].second);
        std::vector<LeafRec> leaves;
        std::vector<Row> rows;
        for (size_t li = 0; li < tr.leaves.size(); ++li) {
            const auto& lf = tr.leaves[li];
            LeafRec rec{};
            rec.other = other_method_bits(lf.r);
            rec.n = (uint32_t)lf.r.size();
            rec.frame = (uint32_t)lf.frame;
            rec.seg_off = (uint32_t)lf.seg_off;
            rec.stream = (uint8_t)lf.stream;
            rec.plain_i = rec.corr_i = rec.enh_i = rec.cross_i = 1e18;
            if (lf.r.size() >= 256) {
                rec.plain_i = bitplane_pass(tr, lf, 0, (int)li, nullptr,
                                            &rec.corr_i);
                if (lf.stream == 1) {
                    rec.enh_i =
                        bitplane_pass(tr, lf, 1, (int)li, nullptr, nullptr);
                    rec.cross_i = bitplane_pass(tr, lf, 2, (int)li, &rows,
                                                nullptr);
                } else {
                    rec.enh_i =
                        bitplane_pass(tr, lf, 1, (int)li, &rows, nullptr);
                }
            }
            leaves.push_back(rec);
        }
        std::string tmp = bin + ".tmp";
        {
            std::ofstream out(tmp, std::ios::binary);
            uint64_t nl = leaves.size(), nr = rows.size();
            out.write((char*)&nl, 8);
            out.write((char*)&nr, 8);
            out.write((char*)leaves.data(), nl * sizeof(LeafRec));
            out.write((char*)rows.data(), nr * sizeof(Row));
        }
        fs::rename(tmp, bin, ec);
        std::fprintf(stderr, "extract %s leaves %zu rows %zu\n", name.c_str(),
                     leaves.size(), rows.size());
    }
    return 0;
}

// Metadata + leaves only (rows loaded on demand, one track at a
// time: the full row set is >1 GB and the VM is shared).
std::vector<TrackCache> load_cache_meta(const char* cachedir,
                                        const std::string& only_split) {
    std::ifstream index(std::string(cachedir) + "/index.tsv");
    std::vector<TrackCache> out;
    std::string line;
    while (std::getline(index, line)) {
        size_t t1 = line.find('\t'), t2 = line.find('\t', t1 + 1);
        TrackCache tc;
        tc.name = line.substr(0, t1);
        tc.split = line.substr(t1 + 1, t2 - t1 - 1);
        tc.performer = line.substr(t2 + 1);
        if (tc.split != only_split) continue;
        std::ifstream in(std::string(cachedir) + "/" + tc.name + ".bin",
                         std::ios::binary);
        uint64_t nl = 0, nr = 0;
        in.read((char*)&nl, 8);
        in.read((char*)&nr, 8);
        tc.leaves.resize(nl);
        in.read((char*)tc.leaves.data(), nl * sizeof(LeafRec));
        tc.rows.clear();
        tc.residuals = 0;
        for (auto& lf : tc.leaves) {
            tc.residuals += lf.n;
            tc.baseline_bits += lf.baseline();
            tc.old_bits += lf.old_current();
        }
        out.push_back(std::move(tc));
    }
    std::sort(out.begin(), out.end(),
              [](const TrackCache& a, const TrackCache& b) {
                  return a.name < b.name;
              });
    return out;
}
void load_rows(const char* cachedir, TrackCache& tc) {
    std::ifstream in(std::string(cachedir) + "/" + tc.name + ".bin",
                     std::ios::binary);
    uint64_t nl = 0, nr = 0;
    in.read((char*)&nl, 8);
    in.read((char*)&nr, 8);
    in.seekg((std::streamoff)(nl * sizeof(LeafRec)), std::ios::cur);
    tc.rows.resize(nr);
    in.read((char*)tc.rows.data(), nr * sizeof(Row));
}

// ---------- adapter families ----------
struct Agg {
    uint64_t n = 0, ones = 0;
    double psum = 0;
    void add(const Agg& o) { n += o.n; ones += o.ones; psum += o.psum; }
};
struct Family {
    const char* name;
    int cells;
    int (*cell_of)(const Row&);
};
int cell_t128(const Row& r) {
    return ((r.p >> 11) * 4 + std::min(3, r.plane / 6)) * 2 + (r.sigpack & 1);
}
int cell_t256(const Row& r) {
    return ((r.p >> 11) * 8 + std::min(7, r.plane / 3)) * 2 + (r.sigpack & 1);
}
int cell_t512(const Row& r) {
    return ((r.p >> 10) * 8 + std::min(7, r.plane / 3)) * 2 + (r.sigpack & 1);
}
int cell_t1536(const Row& r) {
    return ((r.p >> 10) * 24 + r.plane) * 2 + (r.sigpack & 1);
}
int cell_tlm256(const Row& r) {
    return ((r.p >> 11) * 8 + r.lm) * 2 + (r.sigpack & 1);
}
int cell_tplm512(const Row& r) {
    return (((r.p >> 11) * 4 + std::min(3, r.plane / 6)) * 4 +
            (r.lm >> 1)) * 2 + (r.sigpack & 1);
}
const Family kFamilies[] = {
    {"t128", 128, cell_t128},     {"t256", 256, cell_t256},
    {"t512", 512, cell_t512},     {"t1536", 1536, cell_t1536},
    {"tlm256", 256, cell_tlm256}, {"tplm512", 512, cell_tplm512},
};
constexpr int kNumFam = 6;
const double kAlphas[] = {10, 30, 100, 300, 1000};
constexpr int kNumAlpha = 5;

std::vector<int> deltas_from(const std::vector<Agg>& agg, double alpha) {
    std::vector<int> dq(agg.size(), 0);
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
        dq[i] = std::max(-127, std::min(127, (int)std::round(delta * 64)));
    }
    return dq;
}

// Per-leaf adapter bits for several delta tables at once (one pass).
std::vector<std::vector<double>> leaf_adapter_bits_multi(
    const TrackCache& tc, const Family& fam,
    const std::vector<std::vector<int>>& dqs) {
    std::vector<std::vector<double>> bits(
        dqs.size(), std::vector<double>(tc.leaves.size(), 1e18));
    std::vector<char> seen(tc.leaves.size(), 0);
    for (const Row& r : tc.rows) {
        if (!seen[r.leaf]) {
            seen[r.leaf] = 1;
            for (size_t a = 0; a < dqs.size(); ++a) bits[a][r.leaf] = 28.0;
        }
        int cell = fam.cell_of(r);
        for (size_t a = 0; a < dqs.size(); ++a) {
            int d = dqs[a][cell];
            bits[a][r.leaf] += COST_DQ[((d + 128) * 32768 + r.p) * 2 + r.bit];
        }
    }
    return bits;
}
// Admitted total: sum min(baseline, adapter) over leaves in mask
// (empty mask = all). Leaves without rows keep baseline.
double admitted(const TrackCache& tc, const std::vector<double>& adapter,
                const std::vector<char>* mask = nullptr) {
    double total = 0;
    for (size_t i = 0; i < tc.leaves.size(); ++i) {
        if (mask && !(*mask)[i]) continue;
        double base = tc.leaves[i].baseline();
        total += std::min(base, adapter[i]);
    }
    return total;
}
double baseline_masked(const TrackCache& tc,
                       const std::vector<char>* mask = nullptr) {
    double total = 0;
    for (size_t i = 0; i < tc.leaves.size(); ++i)
        if (!mask || (*mask)[i]) total += tc.leaves[i].baseline();
    return total;
}

// Aggregates for all families, optionally restricted to leaf mask /
// enh-winning leaves.
std::array<std::vector<Agg>, kNumFam> aggregates(
    const TrackCache& tc, const std::vector<char>* mask = nullptr,
    bool win_only = false) {
    std::array<std::vector<Agg>, kNumFam> agg;
    for (int f = 0; f < kNumFam; ++f) agg[f].assign(kFamilies[f].cells, Agg{});
    for (const Row& r : tc.rows) {
        if (mask && !(*mask)[r.leaf]) continue;
        if (win_only && !tc.leaves[r.leaf].enh_wins()) continue;
        for (int f = 0; f < kNumFam; ++f) {
            Agg& a = agg[f][kFamilies[f].cell_of(r)];
            ++a.n;
            a.ones += r.bit;
            a.psum += r.p / 32768.0;
        }
    }
    return agg;
}

struct AggSet {
    std::array<std::vector<Agg>, kNumFam> all, win, half_a, half_b;
};
AggSet aggregates_all(const TrackCache& tc, const std::vector<char>& mask_a) {
    AggSet s;
    for (int f = 0; f < kNumFam; ++f) {
        s.all[f].assign(kFamilies[f].cells, Agg{});
        s.win[f].assign(kFamilies[f].cells, Agg{});
        s.half_a[f].assign(kFamilies[f].cells, Agg{});
        s.half_b[f].assign(kFamilies[f].cells, Agg{});
    }
    for (const Row& r : tc.rows) {
        bool win = tc.leaves[r.leaf].enh_wins();
        bool in_a = mask_a[r.leaf];
        double p = r.p / 32768.0;
        for (int f = 0; f < kNumFam; ++f) {
            int cell = kFamilies[f].cell_of(r);
            Agg& a = s.all[f][cell];
            ++a.n; a.ones += r.bit; a.psum += p;
            if (win) {
                Agg& w = s.win[f][cell];
                ++w.n; w.ones += r.bit; w.psum += p;
            }
            Agg& h = in_a ? s.half_a[f][cell] : s.half_b[f][cell];
            ++h.n; h.ones += r.bit; h.psum += p;
        }
    }
    return s;
}

// ---------- tiny MLP / factorized adapter (SGD) ----------
struct Sample {
    float x[7];
    float logit;
    uint8_t bit;
    uint16_t leaf;
    uint16_t p;
    uint8_t plane, sigpack, lm;
};
float LOGITF[32768];
bool init_logitf() {
    for (int p = 1; p < 32768; ++p)
        LOGITF[p] = (float)std::log(p / (32768.0 - p));
    LOGITF[0] = LOGITF[1];
    return true;
}
Sample make_sample(const Row& r) {
    static bool once = init_logitf();
    (void)once;
    Sample s;
    double p = std::max(1, (int)r.p) / 32768.0;
    s.logit = LOGITF[std::max(1, (int)r.p)];
    s.x[0] = s.logit / 4.0f;
    s.x[1] = r.plane / 23.0f;
    s.x[2] = (r.sigpack & 1) ? 1.0f : 0.0f;
    s.x[3] = (r.sigpack & 2) ? 1.0f : 0.0f;
    s.x[4] = (r.sigpack & 4) ? 1.0f : 0.0f;
    s.x[5] = r.lm / 7.0f;
    s.x[6] = (float)(p - 0.5) * 2.0f;
    s.bit = r.bit;
    s.leaf = r.leaf;
    s.p = r.p;
    s.plane = r.plane;
    s.sigpack = r.sigpack;
    s.lm = r.lm;
    return s;
}
std::vector<Sample> subsample(const TrackCache& tc, size_t cap,
                              const std::vector<char>* mask = nullptr) {
    std::vector<Sample> out;
    size_t total = 0;
    for (const Row& r : tc.rows)
        if (!mask || (*mask)[r.leaf]) ++total;
    size_t stride = total > cap ? total / cap : 1;
    size_t seen = 0;
    for (const Row& r : tc.rows) {
        if (mask && !(*mask)[r.leaf]) continue;
        if (seen++ % stride == 0 && out.size() < cap)
            out.push_back(make_sample(r));
    }
    return out;
}

struct Mlp {
    int h;
    std::vector<float> w;  // [h*7, h, h, 1]
    int params() const { return (int)w.size(); }
    float delta(const float* x) const {
        float hid[16];
        for (int j = 0; j < h; ++j) {
            float a = w[h * 7 + j];
            for (int k = 0; k < 7; ++k) a += w[j * 7 + k] * x[k];
            hid[j] = std::tanh(a);
        }
        float out = w[h * 7 + h + h];
        for (int j = 0; j < h; ++j) out += w[h * 7 + h + j] * hid[j];
        return out;
    }
};
Mlp train_mlp(const std::vector<Sample>& data, int h, uint64_t seed,
              int epochs = 3) {
    Mlp m;
    m.h = h;
    m.w.assign(h * 7 + h + h + 1, 0.0f);
    uint64_t rng = seed * 2654435761ull + 12345;
    auto rnd = [&]() {
        rng = rng * 6364136223846793005ull + 1442695040888963407ull;
        return (float)((rng >> 33) & 0xFFFFFF) / 16777216.0f - 0.5f;
    };
    for (int j = 0; j < h * 7; ++j) m.w[j] = rnd() * 0.4f;
    // output layer zero-init: adapter starts as identity
    std::vector<float> mt(m.w.size(), 0), vt(m.w.size(), 0);
    std::vector<size_t> order(data.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    size_t step = 0;
    const float lr = 0.01f, wd = 1e-4f;
    std::vector<float> grad(m.w.size());
    for (int epoch = 0; epoch < epochs; ++epoch) {
        for (size_t i = order.size(); i-- > 1;) {
            rng = rng * 6364136223846793005ull + 1442695040888963407ull;
            std::swap(order[i], order[(rng >> 33) % (i + 1)]);
        }
        for (size_t b = 0; b < order.size(); b += 1024) {
            size_t bend = std::min(order.size(), b + 1024);
            std::fill(grad.begin(), grad.end(), 0.0f);
            for (size_t oi = b; oi < bend; ++oi) {
                const Sample& s = data[order[oi]];
                float hid[16];
                for (int j = 0; j < h; ++j) {
                    float a = m.w[h * 7 + j];
                    for (int k = 0; k < 7; ++k) a += m.w[j * 7 + k] * s.x[k];
                    hid[j] = std::tanh(a);
                }
                float out = m.w[h * 7 + h + h];
                for (int j = 0; j < h; ++j) out += m.w[h * 7 + h + j] * hid[j];
                float p_adj = 1.0f / (1.0f + std::exp(-(s.logit + out)));
                float g = (p_adj - s.bit) / (float)(bend - b);
                grad[h * 7 + h + h] += g;
                for (int j = 0; j < h; ++j) {
                    grad[h * 7 + h + j] += g * hid[j];
                    float gh = g * m.w[h * 7 + h + j] * (1 - hid[j] * hid[j]);
                    grad[h * 7 + j] += gh;
                    for (int k = 0; k < 7; ++k)
                        grad[j * 7 + k] += gh * s.x[k];
                }
            }
            ++step;
            float bc1 = 1 - std::pow(0.9f, (float)step);
            float bc2 = 1 - std::pow(0.999f, (float)step);
            for (size_t i = 0; i < m.w.size(); ++i) {
                float g = grad[i] + wd * m.w[i];
                mt[i] = 0.9f * mt[i] + 0.1f * g;
                vt[i] = 0.999f * vt[i] + 0.001f * g * g;
                m.w[i] -= lr * (mt[i] / bc1) /
                          (std::sqrt(vt[i] / bc2) + 1e-8f);
            }
        }
    }
    return m;
}
// int8 fake-quant per output channel (rows of W1, W2 vector).
Mlp quantize_mlp(const Mlp& m) {
    Mlp q = m;
    auto quant = [&](float* v, int n) {
        float mx = 0;
        for (int i = 0; i < n; ++i) mx = std::max(mx, std::fabs(v[i]));
        if (mx == 0) return;
        float scale = mx / 127.0f;
        for (int i = 0; i < n; ++i)
            v[i] = std::round(v[i] / scale) * scale;
    };
    for (int j = 0; j < m.h; ++j) quant(&q.w[j * 7], 7);
    quant(&q.w[m.h * 7 + m.h], m.h);
    return q;
}
std::vector<double> leaf_mlp_bits(const TrackCache& tc, const Mlp& m) {
    std::vector<double> bits(tc.leaves.size(), 1e18);
    std::vector<char> seen(tc.leaves.size(), 0);
    for (const Row& r : tc.rows) {
        if (!seen[r.leaf]) { seen[r.leaf] = 1; bits[r.leaf] = 28.0; }
        Sample s = make_sample(r);
        int dq = std::max(-127, std::min(127,
                                         (int)std::round(m.delta(s.x) * 64)));
        bits[r.leaf] += COST_DQ[((dq + 128) * 32768 + r.p) * 2 + r.bit];
    }
    return bits;
}

// Factorized additive adapter: delta = P[pb32] + L[plane24] + S[sig].
struct Fact {
    float v[58] = {};
};
Fact train_fact(const std::vector<Sample>& data, int epochs = 3) {
    Fact f;
    std::vector<float> mt(58, 0), vt(58, 0);
    size_t step = 0;
    for (int epoch = 0; epoch < epochs; ++epoch) {
        for (size_t b = 0; b < data.size(); b += 1024) {
            size_t bend = std::min(data.size(), b + 1024);
            float grad[58] = {};
            for (size_t i = b; i < bend; ++i) {
                const Sample& s = data[i];
                int idx[3] = {s.p >> 10, 32 + s.plane,
                              56 + (s.sigpack & 1)};
                float out = f.v[idx[0]] + f.v[idx[1]] + f.v[idx[2]];
                float p_adj = 1.0f / (1.0f + std::exp(-(s.logit + out)));
                float g = (p_adj - s.bit) / (float)(bend - b);
                for (int k = 0; k < 3; ++k) grad[idx[k]] += g;
            }
            ++step;
            float bc1 = 1 - std::pow(0.9f, (float)step);
            float bc2 = 1 - std::pow(0.999f, (float)step);
            for (int i = 0; i < 58; ++i) {
                float g = grad[i] + 1e-4f * f.v[i];
                mt[i] = 0.9f * mt[i] + 0.1f * g;
                vt[i] = 0.999f * vt[i] + 0.001f * g * g;
                f.v[i] -= 0.01f * (mt[i] / bc1) /
                          (std::sqrt(vt[i] / bc2) + 1e-8f);
            }
        }
    }
    return f;
}
std::vector<double> leaf_fact_bits(const TrackCache& tc, const Fact& f) {
    int dqv[58];
    for (int i = 0; i < 58; ++i)
        dqv[i] = std::max(-127, std::min(127, (int)std::round(f.v[i] * 64)));
    std::vector<double> bits(tc.leaves.size(), 1e18);
    std::vector<char> seen(tc.leaves.size(), 0);
    for (const Row& r : tc.rows) {
        if (!seen[r.leaf]) { seen[r.leaf] = 1; bits[r.leaf] = 28.0; }
        int dq = dqv[r.p >> 10] + dqv[32 + r.plane] + dqv[56 + (r.sigpack & 1)];
        dq = std::max(-127, std::min(127, dq));
        bits[r.leaf] += COST_DQ[((dq + 128) * 32768 + r.p) * 2 + r.bit];
    }
    return bits;
}

// Charge: 8 bits/param + 16-bit header + 3-bit variant/alpha id.
double charge_bits(int params) { return 8.0 * params + 19.0; }
// Order-0 entropy of the quantized delta array + 64-bit model
// allowance: an estimate of arithmetic-coded weight bytes
// (secondary; headline charges raw int8).
double entropy_charge_bits(const std::vector<int>& dq) {
    std::map<int, uint64_t> counts;
    for (int v : dq) ++counts[v];
    double h = 0;
    for (auto& [v, c] : counts) {
        double p = (double)c / dq.size();
        h -= c * std::log2(p);
    }
    return h + 64.0 + 19.0;
}

struct VariantResult {
    std::string name;
    double net_bits = 0;    // admitted + charge (per-track sum)
    double gross_bits = 0;  // admitted, no charge
    int tracks_win = 0;
};

int eval(const char* cachedir, int max_held) {
    static bool once = init_luts();
    (void)once;
    auto held = load_cache_meta(cachedir, "heldout");
    if (max_held > 0 && (int)held.size() > max_held) held.resize(max_held);
    double base_total = 0, old_total = 0;
    uint64_t residuals = 0, rows_total = 0;
    for (auto& tc : held) {
        base_total += tc.baseline_bits;
        old_total += tc.old_bits;
        residuals += tc.residuals;
        (void)rows_total;
    }
    std::printf("HELD-OUT tracks %zu residuals %llu rows %llu\n", held.size(),
                (unsigned long long)residuals,
                (unsigned long long)rows_total);
    std::printf("old-current %.4f bpr  enhanced+cross %.4f bpr (%+.3f%%)\n",
                old_total / residuals, base_total / residuals,
                (base_total / old_total - 1) * 100);

    // ---- per-track adapters ----
    // variants: tables (best alpha per track), t256/t512 win-only,
    // fact58, mlp4, mlp8 (int8 fq), best-of-all per track.
    std::vector<std::string> vnames;
    for (auto& f : kFamilies) vnames.push_back(f.name);
    vnames.push_back("t256-win");
    vnames.push_back("t512-win");
    vnames.push_back("fact58");
    vnames.push_back("mlp4");
    vnames.push_back("mlp8");
    const int nv = vnames.size();
    std::vector<VariantResult> vres(nv);
    for (int i = 0; i < nv; ++i) vres[i].name = vnames[i];
    double bestof_net = 0;
    int bestof_win = 0;
    std::map<std::string, int> bestof_pick;
    // split-half table results (train half A -> test B and reverse)
    std::vector<double> half_gross(kNumFam, 0), half_base(kNumFam, 0);
    std::vector<double> per_track_base(held.size());
    std::vector<double> fam_ent_net(kNumFam, 0);
    std::vector<std::array<std::vector<Agg>, kNumFam>> held_agg(held.size());
    std::vector<std::vector<Sample>> held_samples(held.size());
    std::vector<std::array<double, 16>> per_track_net(held.size());

#pragma omp parallel for schedule(dynamic) num_threads(2)
    for (size_t ti = 0; ti < held.size(); ++ti) {
        TrackCache tc = held[ti];
        load_rows(cachedir, tc);
        per_track_base[ti] = tc.baseline_bits;
        std::array<double, 16> net{};
        std::array<double, 16> gross{};
        std::array<double, kNumFam> ent_net{};
        ent_net.fill(1e18);
        net.fill(1e18);
        gross.fill(1e18);
        // split-half masks: leaves ordered by (frame, seg_off,
        // stream), first half of residuals = A, rest = B.
        std::vector<size_t> order(tc.leaves.size());
        for (size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
            const auto& A = tc.leaves[a];
            const auto& B = tc.leaves[b];
            if (A.frame != B.frame) return A.frame < B.frame;
            if (A.seg_off != B.seg_off) return A.seg_off < B.seg_off;
            return A.stream < B.stream;
        });
        std::vector<char> mask_a(tc.leaves.size(), 0),
            mask_b(tc.leaves.size(), 0);
        uint64_t acc = 0;
        for (size_t idx : order) {
            if (acc * 2 < tc.residuals) mask_a[idx] = 1;
            else mask_b[idx] = 1;
            acc += tc.leaves[idx].n;
        }
        AggSet aggset = aggregates_all(tc, mask_a);
        auto& agg = aggset.all;
        auto& agg_win = aggset.win;
        auto& agg_a = aggset.half_a;
        auto& agg_b = aggset.half_b;
        held_agg[ti] = agg;
        held_samples[ti] = subsample(tc, 60000);
        for (int f = 0; f < kNumFam; ++f) {
            std::vector<std::vector<int>> dqs;
            for (int a = 0; a < kNumAlpha; ++a)
                dqs.push_back(deltas_from(agg[f], kAlphas[a]));
            auto bits = leaf_adapter_bits_multi(tc, kFamilies[f], dqs);
            for (int a = 0; a < kNumAlpha; ++a) {
                double adm = admitted(tc, bits[a]);
                double n = adm + charge_bits(kFamilies[f].cells) + 1.0;
                if (n < net[f]) { net[f] = n; gross[f] = adm; }
                double ne = adm + entropy_charge_bits(dqs[a]) + 1.0;
                if (ne < ent_net[f]) ent_net[f] = ne;
            }
        }
        for (int f = 1; f <= 2; ++f) {  // t256-win, t512-win
            int vi = kNumFam + f - 1;
            std::vector<std::vector<int>> dqs;
            for (int a = 0; a < kNumAlpha; ++a)
                dqs.push_back(deltas_from(agg_win[f], kAlphas[a]));
            auto bits = leaf_adapter_bits_multi(tc, kFamilies[f], dqs);
            for (int a = 0; a < kNumAlpha; ++a) {
                double adm = admitted(tc, bits[a]);
                double n = adm + charge_bits(kFamilies[f].cells) + 1.0;
                if (n < net[vi]) { net[vi] = n; gross[vi] = adm; }
            }
        }
        auto samples = subsample(tc, 150000);
        {
            Fact fact = train_fact(samples);
            double adm = admitted(tc, leaf_fact_bits(tc, fact));
            int vi = kNumFam + 2;
            gross[vi] = adm;
            net[vi] = adm + charge_bits(58) + 1.0;
        }
        for (int mi = 0; mi < 2; ++mi) {
            int h = mi == 0 ? 4 : 8;
            Mlp mlp = quantize_mlp(train_mlp(samples, h, 42 + ti));
            double adm = admitted(tc, leaf_mlp_bits(tc, mlp));
            int vi = kNumFam + 3 + mi;
            gross[vi] = adm;
            // params + per-channel scales (h+1 bytes)
            net[vi] = adm + charge_bits(mlp.params() + h + 1) + 1.0;
        }
        std::array<double, kNumFam> hg{}, hb{};
        hg.fill(0);
        hb.fill(0);
        for (int f = 0; f < kNumFam; ++f) {
            if (f == 3 || f == 5) continue;  // t1536/tplm512: see docs
            // alpha chosen on train half (in-sample net), applied to
            // test half: no test-side selection.
            std::vector<std::vector<int>> dqs_a, dqs_b;
            for (int a = 1; a <= 3; ++a) {
                dqs_a.push_back(deltas_from(agg_a[f], kAlphas[a]));
                dqs_b.push_back(deltas_from(agg_b[f], kAlphas[a]));
            }
            auto bits_a = leaf_adapter_bits_multi(tc, kFamilies[f], dqs_a);
            auto bits_b = leaf_adapter_bits_multi(tc, kFamilies[f], dqs_b);
            int best_a = 1, best_b = 1;
            double best_net_a = 1e18, best_net_b = 1e18;
            for (int a = 0; a < 3; ++a) {
                double na = admitted(tc, bits_a[a], &mask_a) +
                            charge_bits(kFamilies[f].cells);
                if (na < best_net_a) { best_net_a = na; best_a = a; }
                double nb = admitted(tc, bits_b[a], &mask_b) +
                            charge_bits(kFamilies[f].cells);
                if (nb < best_net_b) { best_net_b = nb; best_b = a; }
            }
            hg[f] += admitted(tc, bits_a[best_a], &mask_b);
            hb[f] += baseline_masked(tc, &mask_b);
            hg[f] += admitted(tc, bits_b[best_b], &mask_a);
            hb[f] += baseline_masked(tc, &mask_a);
        }
        per_track_net[ti] = net;
#pragma omp critical
        {
            double best_net = tc.baseline_bits + 1.0;  // no adapter, 1 bit
            std::string pick = "none";
            for (int vi = 0; vi < nv; ++vi) {
                vres[vi].net_bits += net[vi];
                vres[vi].gross_bits += gross[vi];
                if (net[vi] < tc.baseline_bits) ++vres[vi].tracks_win;
                if (net[vi] + 4.0 < best_net) {  // +4b variant selection
                    best_net = net[vi] + 4.0;
                    pick = vnames[vi];
                }
            }
            bestof_net += best_net;
            if (best_net < tc.baseline_bits) ++bestof_win;
            ++bestof_pick[pick];
            for (int f = 0; f < kNumFam; ++f) {
                fam_ent_net[f] += ent_net[f];
                half_gross[f] += hg[f];
                half_base[f] += hb[f];
            }
            std::fprintf(stderr, "pertrack %s done base %.0f best %s %+.3f%%\n",
                         tc.name.c_str(), tc.baseline_bits, pick.c_str(),
                         (best_net / tc.baseline_bits - 1) * 100);
        }
    }
    std::printf("\n== PER-TRACK adapter (3 s crops, weights charged) ==\n");
    for (int vi = 0; vi < nv; ++vi) {
        std::printf("%-9s gross %+.3f%%  net %+.3f%%  win %d/%zu\n",
                    vres[vi].name.c_str(),
                    (vres[vi].gross_bits / base_total - 1) * 100,
                    (vres[vi].net_bits / base_total - 1) * 100,
                    vres[vi].tracks_win, held.size());
    }
    for (int f = 0; f < kNumFam; ++f)
        std::printf("%-9s net(entropy-coded weights, est) %+.3f%%\n",
                    (std::string(kFamilies[f].name) + "-ent").c_str(),
                    (fam_ent_net[f] / base_total - 1) * 100);
    std::printf("%-9s net %+.3f%%  win %d/%zu  picks:", "BEST-OF",
                (bestof_net / base_total - 1) * 100, bestof_win, held.size());
    for (auto& [k, v] : bestof_pick) std::printf(" %s=%d", k.c_str(), v);
    std::printf("\n");
    // length projection from best-of: charge is fixed per track,
    // gross gain scales with duration (assumption stated in docs).
    {
        double gross_gain = 0, charge = 0;
        // recompute: net = base - gross_gain + charge (+selection)
        // use vres-independent estimate from bestof_net and picks is
        // not separable; project each table variant instead below.
        (void)gross_gain;
        (void)charge;
    }
    std::printf("\n== SPLIT-HALF within-track (gross, test half; charge "
                "amortized over full track in net) ==\n");
    for (int f = 0; f < kNumFam; ++f) {
        if (f == 3 || f == 5) continue;
        double net = half_gross[f] +
                     charge_bits(kFamilies[f].cells) * (double)held.size();
        std::printf("%-9s gross %+.3f%%  net(full-track charge) %+.3f%%\n",
                    kFamilies[f].name,
                    (half_gross[f] / half_base[f] - 1) * 100,
                    (net / half_base[f] - 1) * 100);
    }

    // ---- pool adapters: all held-out as one pool; per-performer
    // pools; train-split generic applied to held-out ----
    auto pool_eval = [&](const std::string& label,
                         const std::vector<size_t>& eval_idx,
                         const std::array<std::vector<Agg>, kNumFam>& agg,
                         const std::vector<Sample>* mlp_samples) {
        double base = 0;
        for (size_t i : eval_idx) base += held[i].baseline_bits;
        std::printf("\n== POOL %s (tracks %zu, base %.0f bits) ==\n",
                    label.c_str(), eval_idx.size(), base);
        std::fflush(stdout);
        // Pre-train all variant adapters, then one transient pass
        // per track evaluating every variant.
        std::vector<std::vector<std::vector<int>>> fam_dqs(kNumFam);
        for (int f = 0; f < kNumFam; ++f)
            for (int a = 1; a < kNumAlpha; ++a)
                fam_dqs[f].push_back(deltas_from(agg[f], kAlphas[a]));
        bool have_mlp = mlp_samples && !mlp_samples->empty();
        Fact fact;
        Mlp mlp4, mlp8;
        if (have_mlp) {
            std::vector<Sample> thin;
            size_t stride = mlp_samples->size() > 400000
                                ? mlp_samples->size() / 400000 : 1;
            for (size_t i = 0; i < mlp_samples->size(); i += stride)
                thin.push_back((*mlp_samples)[i]);
            fact = train_fact(thin);
            mlp4 = quantize_mlp(train_mlp(thin, 4, 7));
            mlp8 = quantize_mlp(train_mlp(thin, 8, 7));
        }
        double adm_fam[kNumFam][kNumAlpha - 1] = {};
        double adm_fact = 0, adm_mlp4 = 0, adm_mlp8 = 0;
        for (size_t i : eval_idx) {
            TrackCache tc = held[i];
            load_rows(cachedir, tc);
            for (int f = 0; f < kNumFam; ++f) {
                auto bits = leaf_adapter_bits_multi(tc, kFamilies[f],
                                                    fam_dqs[f]);
                for (int a = 0; a < kNumAlpha - 1; ++a)
                    adm_fam[f][a] += admitted(tc, bits[a]);
            }
            if (have_mlp) {
                adm_fact += admitted(tc, leaf_fact_bits(tc, fact));
                adm_mlp4 += admitted(tc, leaf_mlp_bits(tc, mlp4));
                adm_mlp8 += admitted(tc, leaf_mlp_bits(tc, mlp8));
            }
        }
        for (int f = 0; f < kNumFam; ++f) {
            double best_net = 1e18, best_gross = 0;
            int best_a = -1;
            for (int a = 0; a < kNumAlpha - 1; ++a) {
                double n = adm_fam[f][a] + charge_bits(kFamilies[f].cells);
                if (n < best_net) {
                    best_net = n; best_gross = adm_fam[f][a]; best_a = a + 1;
                }
            }
            std::printf("%-9s alpha %-5.0f gross %+.3f%%  net %+.3f%%\n",
                        kFamilies[f].name, kAlphas[best_a],
                        (best_gross / base - 1) * 100,
                        (best_net / base - 1) * 100);
        }
        if (have_mlp) {
            std::printf("%-9s gross %+.3f%%  net %+.3f%%\n", "fact58",
                        (adm_fact / base - 1) * 100,
                        ((adm_fact + charge_bits(58)) / base - 1) * 100);
            std::printf("%-9s gross %+.3f%%  net %+.3f%%\n", "mlp4",
                        (adm_mlp4 / base - 1) * 100,
                        ((adm_mlp4 + charge_bits(mlp4.params() + 5)) / base -
                         1) * 100);
            std::printf("%-9s gross %+.3f%%  net %+.3f%%\n", "mlp8",
                        (adm_mlp8 / base - 1) * 100,
                        ((adm_mlp8 + charge_bits(mlp8.params() + 9)) / base -
                         1) * 100);
        }
        return base;
    };

    {
        std::array<std::vector<Agg>, kNumFam> agg;
        for (int f = 0; f < kNumFam; ++f)
            agg[f].assign(kFamilies[f].cells, Agg{});
        std::vector<size_t> all;
        std::vector<Sample> samples;
        for (size_t ti = 0; ti < held.size(); ++ti) {
            all.push_back(ti);
            for (int f = 0; f < kNumFam; ++f)
                for (size_t i = 0; i < agg[f].size(); ++i)
                    agg[f][i].add(held_agg[ti][f][i]);
            samples.insert(samples.end(), held_samples[ti].begin(),
                           held_samples[ti].end());
        }
        pool_eval("all-heldout (in-pool training, charged once)", all, agg,
                  &samples);
        std::map<std::string, std::vector<size_t>> by_perf;
        for (size_t ti = 0; ti < held.size(); ++ti)
            by_perf[held[ti].performer].push_back(ti);
        for (auto& [perf, idx] : by_perf) {
            std::array<std::vector<Agg>, kNumFam> pagg;
            for (int f = 0; f < kNumFam; ++f)
                pagg[f].assign(kFamilies[f].cells, Agg{});
            std::vector<Sample> psamples;
            for (size_t ti : idx) {
                for (int f = 0; f < kNumFam; ++f)
                    for (size_t i = 0; i < pagg[f].size(); ++i)
                        pagg[f][i].add(held_agg[ti][f][i]);
                psamples.insert(psamples.end(), held_samples[ti].begin(),
                                held_samples[ti].end());
            }
            pool_eval("performer: " + perf, idx, pagg, &psamples);
        }
    }
    {
        // generic: train split aggregates/samples -> held-out
        auto train = load_cache_meta(cachedir, "train");
        std::array<std::vector<Agg>, kNumFam> agg;
        for (int f = 0; f < kNumFam; ++f)
            agg[f].assign(kFamilies[f].cells, Agg{});
        std::vector<Sample> samples;
#pragma omp parallel num_threads(2)
        {
            std::array<std::vector<Agg>, kNumFam> local;
            for (int f = 0; f < kNumFam; ++f)
                local[f].assign(kFamilies[f].cells, Agg{});
            std::vector<Sample> ls;
#pragma omp for schedule(dynamic)
            for (size_t ti = 0; ti < train.size(); ++ti) {
                TrackCache tc = train[ti];
                load_rows(cachedir, tc);
                auto a = aggregates(tc);
                for (int f = 0; f < kNumFam; ++f)
                    for (size_t i = 0; i < local[f].size(); ++i)
                        local[f][i].add(a[f][i]);
                auto s = subsample(tc, 60000);
                ls.insert(ls.end(), s.begin(), s.end());
            }
#pragma omp critical
            {
                for (int f = 0; f < kNumFam; ++f)
                    for (size_t i = 0; i < agg[f].size(); ++i)
                        agg[f][i].add(local[f][i]);
                samples.insert(samples.end(), ls.begin(), ls.end());
            }
        }
        std::vector<size_t> all;
        for (size_t ti = 0; ti < held.size(); ++ti) all.push_back(ti);
        pool_eval("generic train->heldout (charged once)", all, agg, &samples);
    }
    // per-track detail for best table variant t256
    std::printf("\n== per-track net %% (t256 / mlp8 / best variant) ==\n");
    for (size_t ti = 0; ti < held.size(); ++ti) {
        double best = 1e18;
        for (int vi = 0; vi < nv; ++vi) best = std::min(best, per_track_net[ti][vi]);
        std::printf("%-55s t256 %+.3f%% mlp8 %+.3f%% best %+.3f%%\n",
                    held[ti].name.c_str(),
                    (per_track_net[ti][1] / per_track_base[ti] - 1) * 100,
                    (per_track_net[ti][kNumFam + 4] / per_track_base[ti] - 1) *
                        100,
                    (best / per_track_base[ti] - 1) * 100);
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "extract")
        return extract(argv[2], argv[3], argv[4]);
    if (argc >= 2 && std::string(argv[1]) == "eval")
        return eval(argv[2], argc > 3 ? atoi(argv[3]) : 0);
    std::fprintf(stderr,
                 "usage: adapter_probe extract <splits> <dumpdir> <cache>\n"
                 "       adapter_probe eval <cache> [max_held]\n");
    return 1;
}
