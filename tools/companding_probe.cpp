// B6 reversible residual companding bijection per class probe.
//
// Question (docs/EXTREME.md B6): a learned companding bijection on
// coded residuals, chosen per segment class, reshapes the
// distribution toward what Rice/bitplane coding prices cheapest.
// Entropy is invariant under optimal coding; our coders are not
// optimal for every shape. Gate: >= 0.1% held-out.
//
// Mathematical note: a strictly monotonic bijection Z->Z (or
// N->N) is the identity, so a realizable "monotonic compander"
// must be a permutation that is only approximately monotonic:
// shifts, sign-asymmetry interleavings, injective tail expansion
// (gaps in the image), block/bit permutations, and learned
// frequency-rank permutations inside a bounded range [0,N)
// (identity outside). All families here are exact bijections on
// the zigzag domain (verified numerically on [0,2^18) plus the
// analytic argument per family); the decoder inverts the map
// before reconstruction, and cross-channel contexts always see
// the original (inverted) stream-0 residuals.
//
// Protocol: fresh effort-5 dumps, 3 s crops, extra3+extra4,
// frozen performer split (45 train / 33 held-out). Exact integer
// replication of the shipped bitplane coder (ICM count states,
// ISSE + integer logit stage, correction and enhanced/cross
// local-max tables from core headers). Baseline per leaf =
// min(Rice/partitioned exact, arithmetic ideal, 27+plain,
// 27+enhanced, 27+enhanced+cross on stream 1), bitplane only
// for leaves >= 256 residuals -- the joint-cross/adapter
// protocol. Companded leaf = min(Rice exact on transformed,
// arithmetic ideal on transformed, 27+enhanced(+cross) on
// transformed); partitioned Rice is omitted for transformed
// leaves (conservative: variant bits can only be overestimated).
// Learned tables are built from train residuals only and treated
// as fixed shipped tables (like the correction tables, zero
// per-file charge); per-track / per-pool table-charge
// sensitivities are reported. Selection signalling is charged:
// +1 bit/leaf for a fixed per-class variant under exact
// admission, +ceil(log2(V+1)) bits/leaf for per-leaf variant
// choice. Ideal-bits accounting as in the joint probes.
// Two-stage evaluation for VM budget: every variant is screened
// on a train-leaf subset (every 4th leaf per train track);
// candidates (top-6 parametric + top-6 learned + screen-best
// per scheme class) are then evaluated on all leaves. Candidate
// selection uses train data only.
//
// Usage: companding_probe <splits.json> <dumpdir> [max_tracks]
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/companding_probe.cpp -o /tmp/companding_probe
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
#include <numeric>
#include <tuple>
#include <utility>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace detail = flitzsound::detail;
namespace {
struct LeafIn {
    std::vector<int64_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    int kind = -1, wasted = 0, decorr = 0, max_plane = 0;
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
        lf.kind = (int)parse_int_after(line, "\"predictor_kind\":");
        lf.wasted = (int)parse_int_after(line, "\"wasted_bits\":");
        lf.decorr = (int)parse_int_after(line, "\"decorrelation_mode\":");
        const char* s = line.c_str() + p + 19;
        while (*s && *s != ']') {
            char* end;
            long long v = strtoll(s, &end, 10);
            if (end == s) break;
            lf.r.push_back(v);
            s = end;
            if (*s == ',') ++s;
        }
        if (!lf.r.empty()) {
            uint64_t mz = 0;
            for (int64_t v : lf.r) {
                uint64_t z = v >= 0 ? (uint64_t)v * 2 : (uint64_t)(-v) * 2 - 1;
                if (z > mz) mz = z;
            }
            lf.max_plane = mz == 0 ? 0 : std::bit_width(mz) - 1;
            tr.leaves.push_back(std::move(lf));
        }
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
// Exact LUTs for the two per-row divisions (identical integer
// math to the shipped formulas; verified by baseline replication
// against the adapter/joint-cross numbers).
uint16_t ODDS_LUT[256][32768];
uint16_t CSPROB_LUT[513][513];
int odds_scale_raw(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    const uint64_t factor = detail::kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = (uint64_t)p * factor;
    uint64_t out =
        (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
inline int odds_scale(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    return ODDS_LUT[delta_q + 128][p];
}
bool init_luts() {
    for (int p = 1; p < 32768; ++p) {
        LOGCOST[p][1] = -std::log2(p / 32768.0);
        LOGCOST[p][0] = -std::log2(1.0 - p / 32768.0);
    }
    LOGCOST[0][0] = LOGCOST[0][1] = 15.0;
    for (int dq = -127; dq <= 127; ++dq)
        for (int pp = 0; pp < 32768; ++pp)
            ODDS_LUT[dq + 128][pp] = (uint16_t)odds_scale_raw(pp, dq);
    for (int c0 = 0; c0 < 513; ++c0)
        for (int c1 = 0; c1 < 513; ++c1) {
            uint64_t num = (20ull * c1 + 1) * 32768;
            uint64_t den = 20ull * (c0 + c1) + 2;
            CSPROB_LUT[c0][c1] = (uint16_t)std::max<uint64_t>(
                1, std::min<uint64_t>(32767, num / den));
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
    int prob() const { return CSPROB_LUT[c0][c1]; }
    void update(int bit) {
        if (bit) { if (c1 < 60000) ++c1; }
        else { if (c0 < 60000) ++c0; }
        if (c0 + c1 > 256) { c0 >>= 1; c1 >>= 1; }
    }
    int state_id(int last) const {
        return (std::min<int>(c0, 15) * 16 + std::min<int>(c1, 15)) * 2 + last;
    }
};

// baseline record (joint-cross protocol)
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

// One bitplane pass over zigzag values z. mode 0 plain (also
// tracks correction-table bits via corr_out), 1 enhanced,
// 2 enhanced+cross (cross contexts from original stream 0).
double bitplane_pass_z(const TrackIn& track, const LeafIn& leaf,
                       const std::vector<uint64_t>& z, int mode,
                       double* corr_out = nullptr) {
    static bool once = init_luts();
    (void)once;
    const size_t n = z.size();
    std::vector<int> bw(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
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
                if (corr_out) {
                    int p_corr = odds_scale(
                        p_mix, detail::kCorrectionDeltaQ[p_mix >> 10][bucket]
                                                        [self_sig]);
                    *corr_out += LOGCOST[p_corr][bit];
                }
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
    return bits;
}
// ---------- classes ----------
struct Scheme {
    const char* name;
    int nclass;
    int (*class_of)(const LeafIn&);
};
int cls_global(const LeafIn&) { return 0; }
int cls_stream(const LeafIn& l) { return l.stream ? 1 : 0; }
int scale_bucket(const LeafIn& l) {
    int p = l.max_plane;
    return p <= 9 ? 0 : p <= 12 ? 1 : p <= 15 ? 2 : 3;
}
int cls_scale(const LeafIn& l) { return scale_bucket(l); }
int cls_stream_scale(const LeafIn& l) {
    return (l.stream ? 4 : 0) + scale_bucket(l);
}
int cls_kind(const LeafIn& l) {
    return l.kind <= 2 ? 0 : l.kind == 3 ? 1 : l.kind == 4 ? 2 : 3;
}
int cls_wasted(const LeafIn& l) { return l.wasted > 0 ? 1 : 0; }
const Scheme kSchemes[] = {
    {"global", 1, cls_global},   {"stream", 2, cls_stream},
    {"scale", 4, cls_scale},     {"streamXscale", 8, cls_stream_scale},
    {"kind", 4, cls_kind},       {"wasted", 2, cls_wasted},
};
constexpr int kNumSchemes = 6;
constexpr int kZFreq = 65536;

// freq[scheme][class][z] from train residuals only.
std::vector<std::vector<std::vector<uint64_t>>> g_freq;
// Learned permutations, keyed [scheme][class]:
// rank_perm[N] for N in {1024,4096,16384,65536} (index by log2-10),
// oct_perm (within-octave rank, z<65536), mag_perm (r in
// [-2048,2048) by frequency -> z rank).
struct Learned {
    std::vector<uint32_t> rank_perm[4];
    std::vector<uint32_t> oct_perm;
    std::vector<uint32_t> mag_perm;
};
std::vector<std::vector<Learned>> g_learned;
const int kRankN[4] = {1024, 4096, 16384, 65536};

void build_learned() {
    g_learned.resize(kNumSchemes);
    for (int s = 0; s < kNumSchemes; ++s) {
        g_learned[s].resize(kSchemes[s].nclass);
        for (int c = 0; c < kSchemes[s].nclass; ++c) {
            const auto& f = g_freq[s][c];
            Learned& L = g_learned[s][c];
            for (int ni = 0; ni < 4; ++ni) {
                int N = kRankN[ni];
                std::vector<uint32_t> idx(N);
                std::iota(idx.begin(), idx.end(), 0u);
                std::sort(idx.begin(), idx.end(),
                          [&](uint32_t a, uint32_t b) {
                              double sa = (double)f[a] + 16.0 / (a + 1);
                              double sb = (double)f[b] + 16.0 / (b + 1);
                              if (sa != sb) return sa > sb;
                              return a < b;
                          });
                L.rank_perm[ni].assign(N, 0);
                for (int i = 0; i < N; ++i) L.rank_perm[ni][idx[i]] = i;
            }
            L.oct_perm.assign(kZFreq, 0);
            L.oct_perm[0] = 0;
            for (int o = 0; o < 16; ++o) {
                int lo = 1 << o, hi = std::min(kZFreq, 2 << o);
                if (lo >= kZFreq) break;
                std::vector<uint32_t> idx;
                for (int z = lo; z < hi; ++z) idx.push_back(z);
                std::sort(idx.begin(), idx.end(),
                          [&](uint32_t a, uint32_t b) {
                              if (f[a] != f[b]) return f[a] > f[b];
                              return a < b;
                          });
                for (size_t i = 0; i < idx.size(); ++i)
                    L.oct_perm[idx[i]] = (uint32_t)(lo + i);
            }
            // magnitude rank: r in [-2048,2048)
            std::vector<uint32_t> idx(4096);
            std::iota(idx.begin(), idx.end(), 0u);  // idx = r+2048
            auto freq_r = [&](uint32_t i) -> uint64_t {
                int r = (int)i - 2048;
                uint64_t z = r >= 0 ? (uint64_t)r * 2
                                    : (uint64_t)(-r) * 2 - 1;
                return f[z];
            };
            std::sort(idx.begin(), idx.end(),
                      [&](uint32_t a, uint32_t b) {
                          uint64_t fa = freq_r(a), fb = freq_r(b);
                          if (fa != fb) return fa > fb;
                          return a < b;
                      });
            L.mag_perm.assign(4096, 0);
            for (int i = 0; i < 4096; ++i) L.mag_perm[idx[i]] = i;
        }
    }
}

// ---------- variants ----------
enum Fam {
    F_IDENTITY, F_SHIFT, F_ASYM, F_GRAY, F_INVGRAY, F_BITREV_OCT,
    F_OCTREV, F_BITSWAP, F_PARITY, F_TAIL_EXP, F_POWER_EXP,
    F_RANK, F_OCTRANK, F_MAGRANK
};
struct Variant {
    std::string name;
    Fam fam;
    int p1 = 0, p2 = 0;      // family params
    int scheme = -1;         // learned: class scheme
    bool learned = false;
    double table_bits = 0;   // shipped-table size (sensitivity)
};
std::vector<Variant> g_variants;

void build_variants() {
    auto add = [&](std::string n, Fam f, int p1 = 0, int p2 = 0,
                   int scheme = -1, bool learned = false,
                   double tb = 0) {
        g_variants.push_back({n, f, p1, p2, scheme, learned, tb});
    };
    add("identity", F_IDENTITY);
    for (int s : {-2, -1, 1, 2})
        add("shift" + std::to_string(s), F_SHIFT, s);
    for (auto [a, b] : {std::pair{2, 1}, {1, 2}, {3, 1}, {1, 3}})
        add("asym" + std::to_string(a) + ":" + std::to_string(b),
            F_ASYM, a, b);
    add("gray", F_GRAY);
    add("invgray", F_INVGRAY);
    add("bitrev_oct", F_BITREV_OCT);
    add("octrev", F_OCTREV);
    for (auto [i, j] : {std::pair{0, 3}, {0, 5}, {0, 7}, {1, 5},
                        {2, 7}, {0, 10}})
        add("bitswap" + std::to_string(i) + "_" + std::to_string(j),
            F_BITSWAP, i, j);
    add("parity12", F_PARITY, 12);
    for (int T : {32, 128, 512})
        for (int d : {2, 8})
            add("tailexp_T" + std::to_string(T) + "_d" +
                    std::to_string(d),
                F_TAIL_EXP, T, d);
    for (int t : {14, 17, 20})
        add("powexp_t" + std::to_string(t), F_POWER_EXP, t);
    // learned rank permutations
    for (int ni = 0; ni < 4; ++ni)
        for (int s : {0, 1, 2})  // global, stream, scale
            add("rank" + std::to_string(kRankN[ni]) + "@" +
                    kSchemes[s].name,
                F_RANK, ni, 0, s, true,
                (double)kRankN[ni] * std::log2((double)kRankN[ni]) *
                    kSchemes[s].nclass);
    for (int s : {3, 4, 5})  // streamXscale, kind, wasted at 4096
        add(std::string("rank4096@") + kSchemes[s].name, F_RANK, 1, 0,
            s, true, 4096.0 * 12 * kSchemes[s].nclass);
    for (int s : {0, 1, 2})
        add(std::string("octrank@") + kSchemes[s].name, F_OCTRANK, 0,
            0, s, true, 65536.0 * 16 * kSchemes[s].nclass);
    for (int s : {0, 1})
        add(std::string("magrank@") + kSchemes[s].name, F_MAGRANK, 0,
            0, s, true, 4096.0 * 12 * kSchemes[s].nclass);
}

inline uint64_t zigzag(int64_t r) {
    return r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
}

uint64_t xform(const Variant& v, const LeafIn& leaf, int64_t r,
               uint64_t z) {
    switch (v.fam) {
        case F_IDENTITY: return z;
        case F_SHIFT: return zigzag(r - v.p1);
        case F_ASYM: {
            int a = v.p1, b = v.p2;
            if (r >= 0)
                return (uint64_t)(r / a) * (a + b) + (r % a);
            int64_t m = -r - 1;
            return (uint64_t)(m / b) * (a + b) + a + (m % b);
        }
        case F_GRAY: return z ^ (z >> 1);
        case F_INVGRAY: {
            uint64_t x = z;
            x ^= x >> 32; x ^= x >> 16; x ^= x >> 8;
            x ^= x >> 4; x ^= x >> 2; x ^= x >> 1;
            return x;
        }
        case F_BITREV_OCT: {
            if (z < 2) return z;
            int o = std::bit_width(z) - 1;  // octave, offset o bits
            uint64_t off = z - (1ull << o), rev = 0;
            for (int i = 0; i < o; ++i)
                if (off & (1ull << i)) rev |= 1ull << (o - 1 - i);
            return (1ull << o) + rev;
        }
        case F_OCTREV: {
            if (z < 2) return z;
            int o = std::bit_width(z) - 1;
            uint64_t lo = 1ull << o;
            return lo + (lo - 1 - (z - lo));
        }
        case F_BITSWAP: {
            int i = v.p1, j = v.p2;
            uint64_t bi = (z >> i) & 1, bj = (z >> j) & 1;
            if (bi == bj) return z;
            return z ^ ((1ull << i) | (1ull << j));
        }
        case F_PARITY: {
            uint64_t N = 1ull << v.p1;
            if (z >= N) return z;
            return (z & 1) ? (N / 2 + z / 2) : z / 2;
        }
        case F_TAIL_EXP: {
            uint64_t m = r >= 0 ? (uint64_t)r : (uint64_t)(-r);
            uint64_t g = m + (m > (uint64_t)v.p1
                                  ? (m - v.p1) / (uint64_t)v.p2
                                  : 0);
            return r >= 0 ? 2 * g : 2 * g - 1;
        }
        case F_POWER_EXP: {
            uint64_t m = r >= 0 ? (uint64_t)r : (uint64_t)(-r);
            uint64_t g = m + (m * m) / (1ull << v.p1);
            return r >= 0 ? 2 * g : 2 * g - 1;
        }
        case F_RANK: {
            int N = kRankN[v.p1];
            if (z >= (uint64_t)N) return z;
            int c = kSchemes[v.scheme].class_of(leaf);
            return g_learned[v.scheme][c].rank_perm[v.p1][z];
        }
        case F_OCTRANK: {
            if (z >= kZFreq) return z;
            int c = kSchemes[v.scheme].class_of(leaf);
            return g_learned[v.scheme][c].oct_perm[z];
        }
        case F_MAGRANK: {
            if (r < -2048 || r >= 2048) return z;
            int c = kSchemes[v.scheme].class_of(leaf);
            return g_learned[v.scheme][c].mag_perm[r + 2048];
        }
    }
    return z;
}


// Hoisted-switch transform of a whole leaf (same maps as xform).
void fill_zt(const Variant& v, const LeafIn& leaf,
             const std::vector<int64_t>& r,
             const std::vector<uint64_t>& z,
             std::vector<uint64_t>& zt) {
    const size_t n = r.size();
    switch (v.fam) {
        case F_IDENTITY: zt = z; return;
        case F_RANK: {
            int N = kRankN[v.p1];
            const uint32_t* perm =
                g_learned[v.scheme][kSchemes[v.scheme].class_of(leaf)]
                    .rank_perm[v.p1].data();
            for (size_t i = 0; i < n; ++i)
                zt[i] = z[i] < (uint64_t)N ? perm[z[i]] : z[i];
            return;
        }
        case F_OCTRANK: {
            const uint32_t* perm =
                g_learned[v.scheme][kSchemes[v.scheme].class_of(leaf)]
                    .oct_perm.data();
            for (size_t i = 0; i < n; ++i)
                zt[i] = z[i] < kZFreq ? perm[z[i]] : z[i];
            return;
        }
        case F_MAGRANK: {
            const uint32_t* perm =
                g_learned[v.scheme][kSchemes[v.scheme].class_of(leaf)]
                    .mag_perm.data();
            for (size_t i = 0; i < n; ++i)
                zt[i] = (r[i] >= -2048 && r[i] < 2048)
                            ? perm[r[i] + 2048]
                            : z[i];
            return;
        }
        default:
            for (size_t i = 0; i < n; ++i)
                zt[i] = xform(v, leaf, r[i], z[i]);
            return;
    }
}

// Bijection check on a finite window: image of z in [0,2^18)
// (r = unzigzag(z)) must be collision-free; for bounded-range
// families the image must also stay inside the window union
// identity tail (checked by collision-freedom + range report).
bool verify_bijections() {
    const uint64_t W = 1 << 18;
    LeafIn dummy[8];
    for (int i = 0; i < 8; ++i) {
        dummy[i].stream = i & 1;
        dummy[i].max_plane = 6 + 3 * (i >> 1);
        dummy[i].kind = 2 + (i % 4);
        dummy[i].wasted = i & 1;
    }
    bool ok = true;
    std::vector<char> seen;
    for (auto& v : g_variants) {
        for (int d = 0; d < 8; ++d) {
            seen.assign(W * 4, 0);
            uint64_t mx = 0;
            bool coll = false;
            for (uint64_t z = 0; z < W; ++z) {
                int64_t r = (z & 1) ? -(int64_t)((z + 1) / 2)
                                    : (int64_t)(z / 2);
                uint64_t y = xform(v, dummy[d], r, z);
                if (y > mx) mx = y;
                if (y < seen.size()) {
                    if (seen[y]) coll = true;
                    seen[y] = 1;
                }
            }
            if (coll) {
                std::printf("BIJECTION FAIL %s dummy %d\n",
                            v.name.c_str(), d);
                ok = false;
            }
            (void)mx;
        }
    }
    std::printf("bijection check on [0,2^18) x 8 class dummies: %s\n",
                ok ? "all collision-free" : "FAILURES");
    return ok;
}

// Rice (exact) + arithmetic (ideal, LUT) on transformed z.
double other_bits_z(const std::vector<uint64_t>& z) {
    const size_t n = z.size();
    if (n == 0) return 0;
    double mean_mag = 0;
    for (uint64_t v : z) mean_mag += (double)((v + 1) / 2);
    mean_mag /= (double)n;
    int k0 = mean_mag > 0.5 ? (int)std::floor(std::log2(mean_mag)) : 0;
    k0 = std::max(0, std::min(30, k0));
    double best = 1e18;
    {
        uint64_t sums[3] = {0, 0, 0};
        int ks[3] = {k0 - 1, k0, k0 + 1};
        for (uint64_t v : z)
            for (int j = 0; j < 3; ++j)
                if (ks[j] >= 0 && ks[j] <= 30) sums[j] += v >> ks[j];
        for (int j = 0; j < 3; ++j)
            if (ks[j] >= 0 && ks[j] <= 30)
                best = std::min(
                    best, 7.0 + (double)(sums[j] + n * (1 + ks[j])));
    }
    // arithmetic ideal, same model as other_method_bits
    AdaptiveProb zero[28], sign[28], length_bit[28][12], suffix_bit[16];
    int64_t ema_q8 = 256;
    double bits = 19.0;
    for (uint64_t zv : z) {
        int64_t v = (zv & 1) ? -(int64_t)((zv + 1) / 2)
                             : (int64_t)(zv / 2);
        const uint64_t bv = (uint64_t)(ema_q8 >> 8) + 1;
        const int b = std::min(27, std::bit_width(bv) - 1);
        const int is_zero = v == 0 ? 1 : 0;
        bits += LOGCOST[zero[b].p1][is_zero];
        zero[b].update(is_zero);
        if (!is_zero) {
            const int sign_bit = v < 0 ? 1 : 0;
            bits += LOGCOST[sign[b].p1][sign_bit];
            sign[b].update(sign_bit);
            const uint64_t code_num = (uint64_t)(v >= 0 ? v : -v);
            const int length = std::bit_width(code_num) - 1;
            for (int i = 0; i < length; ++i) {
                AdaptiveProb& c = length_bit[b][std::min(i, 11)];
                bits += LOGCOST[c.p1][0];
                c.update(0);
            }
            AdaptiveProb& c = length_bit[b][std::min(length, 11)];
            bits += LOGCOST[c.p1][1];
            c.update(1);
            for (int i = length - 1; i >= 0; --i) {
                const int bit = (int)((code_num >> i) & 1u);
                AdaptiveProb& s = suffix_bit[std::min(i, 15)];
                bits += LOGCOST[s.p1][bit];
                s.update(bit);
            }
        }
        uint64_t mag = v >= 0 ? (uint64_t)v : (uint64_t)(-v);
        if (mag > (1ull << 54)) mag = 1ull << 54;
        ema_q8 += ((int64_t)(mag << 8) - ema_q8) >> 5;
        if (ema_q8 < 0) ema_q8 = 0;
    }
    return std::min(best, bits);
}

// ---------- leaf matrix ----------
struct LeafRec2 {
    int track = 0, split = 0;  // 0 train, 1 heldout
    bool screen = false;
    uint32_t n = 0;
    int stream = 0, max_plane = 0, kind = -1, wasted = 0;
    double baseline = 0, old_current = 0, other = 0;
    double plain_i = 1e18, corr_i = 1e18, enh_i = 1e18, cross_i = 1e18;
    std::vector<double> vbits;  // per variant portfolio bits
};
std::vector<TrackIn> g_tracks;
std::vector<LeafRec2> g_leaves;

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::printf("usage: companding_probe <splits.json> <dumpdir> "
                    "[max_tracks]\n");
        return 1;
    }
    auto meta = load_meta(argv[1]);
    std::vector<std::string> names;
    for (auto& [name, _] : meta) names.push_back(name);
    std::sort(names.begin(), names.end());
    int max_tracks = argc > 3 ? std::atoi(argv[3]) : 100000;
    if ((int)names.size() > max_tracks) names.resize(max_tracks);
    g_tracks.reserve(names.size());
    for (auto& name : names) {
        g_tracks.push_back(load_one_dump(
            std::string(argv[2]) + "/" + name + ".jsonl", name,
            meta[name].first, meta[name].second));
    }
    build_variants();
    // train frequencies per scheme/class
    g_freq.resize(kNumSchemes);
    for (int s = 0; s < kNumSchemes; ++s) {
        g_freq[s].resize(kSchemes[s].nclass);
        for (int c = 0; c < kSchemes[s].nclass; ++c)
            g_freq[s][c].assign(kZFreq, 0);
    }
    struct FlatLeaf { int track, leaf; };
    std::vector<FlatLeaf> flat;
    for (int ti = 0; ti < (int)g_tracks.size(); ++ti) {
        auto& tr = g_tracks[ti];
        for (int li = 0; li < (int)tr.leaves.size(); ++li) {
            flat.push_back({ti, li});
            if (tr.split != "train") continue;
            const LeafIn& lf = tr.leaves[li];
            for (int64_t r : lf.r) {
                uint64_t z = zigzag(r);
                if (z >= kZFreq) continue;
                for (int s = 0; s < kNumSchemes; ++s)
                    g_freq[s][kSchemes[s].class_of(lf)][z]++;
            }
        }
    }
    build_learned();
    if (!verify_bijections()) return 2;
    const int V = (int)g_variants.size();
    g_leaves.resize(flat.size());
    std::printf("tracks %zu leaves %zu variants %d\n", g_tracks.size(),
                flat.size(), V);
    auto compute_baseline = [&](size_t fi) {
        const TrackIn& tr = g_tracks[flat[fi].track];
        const LeafIn& lf = tr.leaves[flat[fi].leaf];
        LeafRec2& rec = g_leaves[fi];
        rec.track = flat[fi].track;
        rec.split = tr.split == "heldout" ? 1 : 0;
        rec.screen = rec.split == 0 && (flat[fi].leaf % 4 == 0);
        rec.n = (uint32_t)lf.r.size();
        rec.stream = lf.stream;
        rec.max_plane = lf.max_plane;
        rec.kind = lf.kind;
        rec.wasted = lf.wasted;
        rec.other = other_method_bits(lf.r);
        std::vector<uint64_t> z(lf.r.size());
        for (size_t i = 0; i < lf.r.size(); ++i) z[i] = zigzag(lf.r[i]);
        if (lf.r.size() >= 256) {
            double corr_i = 0;
            rec.plain_i = bitplane_pass_z(tr, lf, z, 0, &corr_i);
            rec.corr_i = corr_i;
            rec.enh_i = bitplane_pass_z(tr, lf, z, 1);
            if (lf.stream == 1)
                rec.cross_i = bitplane_pass_z(tr, lf, z, 2);
        }
        LeafRec base{};
        base.other = rec.other;
        base.plain_i = rec.plain_i;
        base.corr_i = rec.corr_i;
        base.enh_i = rec.enh_i;
        base.cross_i = rec.cross_i;
        base.n = rec.n;
        rec.baseline = base.baseline();
        rec.old_current = base.old_current();
        rec.vbits.assign(V, 1e18);
    };
    auto compute_variant = [&](size_t fi, int vi) {
        const TrackIn& tr = g_tracks[flat[fi].track];
        const LeafIn& lf = tr.leaves[flat[fi].leaf];
        std::vector<uint64_t> z(lf.r.size()), zt(lf.r.size());
        for (size_t i = 0; i < lf.r.size(); ++i) z[i] = zigzag(lf.r[i]);
        fill_zt(g_variants[vi], lf, lf.r, z, zt);
        double best = other_bits_z(zt);
        if (lf.r.size() >= 256) {
            double bp =
                bitplane_pass_z(tr, lf, zt, lf.stream == 1 ? 2 : 1);
            best = std::min(best, 27.0 + bp);
        }
        g_leaves[fi].vbits[vi] = best;
    };
#pragma omp parallel for schedule(dynamic, 4)
    for (size_t fi = 0; fi < flat.size(); ++fi) compute_baseline(fi);
    // Stage 1: screen every variant on a train-leaf subset
    // (every 4th leaf per train track). Candidate selection uses
    // train data only; held-out is touched once, in stage 2.
    std::vector<size_t> screen_idx;
    for (size_t fi = 0; fi < flat.size(); ++fi)
        if (g_leaves[fi].screen) screen_idx.push_back(fi);
#pragma omp parallel for schedule(dynamic, 1)
    for (size_t si = 0; si < screen_idx.size(); ++si)
        for (int vi = 0; vi < V; ++vi)
            compute_variant(screen_idx[si], vi);
    double screen_base = 0;
    uint64_t screen_n = 0;
    for (size_t fi : screen_idx) {
        screen_base += g_leaves[fi].baseline;
        screen_n += g_leaves[fi].n;
    }
    std::vector<double> screen_pct(V, 0);
    for (int vi = 0; vi < V; ++vi) {
        double adm = 0;
        for (size_t fi : screen_idx)
            adm += std::min(g_leaves[fi].baseline,
                            g_leaves[fi].vbits[vi] + 1);
        screen_pct[vi] = 100.0 * (adm / screen_base - 1);
    }
    std::printf("screen: %zu train leaves, %llu residuals, "
                "baseline %.4f bits/res\n",
                screen_idx.size(), (unsigned long long)screen_n,
                screen_base / screen_n);
    {
        std::vector<int> order(V);
        std::iota(order.begin(), order.end(), 0);
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return screen_pct[a] < screen_pct[b];
        });
        std::printf("screen admitted+1b (train subset, sorted):\n");
        for (int vi : order)
            std::printf("  %-24s %+0.4f%%\n",
                        g_variants[vi].name.c_str(), screen_pct[vi]);
    }
    // Candidates: top-6 parametric + top-6 learned on screen, plus
    // the screen-best variant for every scheme class.
    std::vector<int> cand;
    auto add_cand = [&](int vi) {
        if (vi > 0 && std::find(cand.begin(), cand.end(), vi) ==
                          cand.end())
            cand.push_back(vi);
    };
    for (bool learned : {false, true}) {
        std::vector<int> pool;
        for (int vi = 1; vi < V; ++vi)
            if (g_variants[vi].learned == learned) pool.push_back(vi);
        std::sort(pool.begin(), pool.end(), [&](int a, int b) {
            return screen_pct[a] < screen_pct[b];
        });
        for (int i = 0; i < 6 && i < (int)pool.size(); ++i)
            add_cand(pool[i]);
    }
    for (int sc = 0; sc < kNumSchemes; ++sc)
        for (int c = 0; c < kSchemes[sc].nclass; ++c) {
            int best_vi = -1;
            double best = 1e18;
            for (int vi = 1; vi < V; ++vi) {
                double adm = 0;
                for (size_t fi : screen_idx) {
                    LeafIn lf;
                    lf.stream = g_leaves[fi].stream;
                    lf.max_plane = g_leaves[fi].max_plane;
                    lf.kind = g_leaves[fi].kind;
                    lf.wasted = g_leaves[fi].wasted;
                    if (kSchemes[sc].class_of(lf) != c) continue;
                    adm += std::min(g_leaves[fi].baseline,
                                    g_leaves[fi].vbits[vi] + 1);
                }
                if (adm < best) { best = adm; best_vi = vi; }
            }
            add_cand(best_vi);
        }
    std::sort(cand.begin(), cand.end());
    std::printf("candidates (%zu):", cand.size());
    for (int vi : cand)
        std::printf(" %s", g_variants[vi].name.c_str());
    std::printf("\n");
    // Stage 2: candidates on every leaf (screen leaves reuse).
#pragma omp parallel for schedule(dynamic, 1)
    for (size_t fi = 0; fi < flat.size(); ++fi) {
        if (g_leaves[fi].screen) continue;
        for (int vi : cand) compute_variant(fi, vi);
        compute_variant(fi, 0);
    }
    // ---------- analysis ----------
    auto subset = [&](int split) {
        std::vector<int> idx;
        for (int i = 0; i < (int)g_leaves.size(); ++i)
            if (g_leaves[i].split == split) idx.push_back(i);
        return idx;
    };
    auto totals = [&](const std::vector<int>& idx) {
        double base = 0, old = 0;
        uint64_t n = 0;
        for (int i : idx) {
            base += g_leaves[i].baseline;
            old += g_leaves[i].old_current;
            n += g_leaves[i].n;
        }
        return std::tuple<double, double, uint64_t>(base, old, n);
    };
    for (int split = 0; split < 2; ++split) {
        auto idx = subset(split);
        auto [base, old, n] = totals(idx);
        int ntr = 0;
        std::map<int, int> seen;
        for (int i : idx) seen[g_leaves[i].track] = 1;
        ntr = (int)seen.size();
        std::printf("%s: tracks %d leaves %zu residuals %llu "
                    "baseline %.4f bits/res old %.4f\n",
                    split ? "heldout" : "train", ntr, idx.size(),
                    (unsigned long long)n, base / n, old / n);
    }
    auto held = subset(1), train = subset(0);
    auto [hbase, hold, hn] = totals(held);
    auto [tbase, told, tn] = totals(train);
    (void)hold; (void)told;
    // identity sanity: variant 0 admitted should be ~baseline
    {
        double adm = 0;
        for (int i : held)
            adm += std::min(g_leaves[i].baseline,
                            g_leaves[i].vbits[0] + 1);
        std::printf("identity admitted+1b heldout %+.4f%% (sanity, "
                    "partitioned-Rice omission only)\n",
                    100.0 * (adm / hbase - 1));
    }
    // per-variant held-out, admitted +1b and always-on
    struct VRes { int vi; double adm_pct, always_pct; int wins; };
    std::vector<VRes> vres;
    for (int vi : cand) {
        double adm = 0, always = 0;
        std::map<int, double> tb, ta;
        for (int i : held) {
            double a = std::min(g_leaves[i].baseline,
                                g_leaves[i].vbits[vi] + 1);
            adm += a;
            always += g_leaves[i].vbits[vi];
            tb[g_leaves[i].track] += g_leaves[i].baseline;
            ta[g_leaves[i].track] += a;
        }
        int wins = 0;
        for (auto& [t, b] : tb) if (ta[t] < b - 1e-9) wins++;
        vres.push_back({vi, 100.0 * (adm / hbase - 1),
                        100.0 * (always / hbase - 1), wins});
    }
    std::sort(vres.begin(), vres.end(),
              [](const VRes& a, const VRes& b) {
                  return a.adm_pct < b.adm_pct;
              });
    std::printf("\nper-variant held-out (admitted +1b/leaf, sorted):\n");
    for (auto& r : vres)
        std::printf("  %-24s admitted %+0.4f%%  always-on %+0.4f%%  "
                    "track wins %d\n",
                    g_variants[r.vi].name.c_str(), r.adm_pct,
                    r.always_pct, r.wins);
    // train-chosen single global variant
    {
        int best_vi = -1;
        double best = 1e18;
        for (int vi : cand) {
            double adm = 0;
            for (int i : train)
                adm += std::min(g_leaves[i].baseline,
                                g_leaves[i].vbits[vi] + 1);
            if (adm < best) { best = adm; best_vi = vi; }
        }
        double adm_h = 0;
        for (int i : held)
            adm_h += std::min(g_leaves[i].baseline,
                              g_leaves[i].vbits[best_vi] + 1);
        std::printf("\ntrain-chosen global variant: %s train %+0.4f%% "
                    "heldout %+0.4f%%\n",
                    g_variants[best_vi].name.c_str(),
                    100.0 * (best / tbase - 1),
                    100.0 * (adm_h / hbase - 1));
    }
    // per-class selection (variant chosen per class on train)
    auto per_class = [&](int scheme, bool learned_only,
                         bool param_only, const char* label) {
        std::vector<int> choice(kSchemes[scheme].nclass, 0);
        for (int c = 0; c < kSchemes[scheme].nclass; ++c) {
            double best = 1e18;
            for (int vi : cand) {
                if (learned_only && !g_variants[vi].learned) continue;
                if (param_only && g_variants[vi].learned) continue;
                double adm = 0;
                for (int i : train) {
                    LeafIn lf;
                    lf.stream = g_leaves[i].stream;
                    lf.max_plane = g_leaves[i].max_plane;
                    lf.kind = g_leaves[i].kind;
                    lf.wasted = g_leaves[i].wasted;
                    if (kSchemes[scheme].class_of(lf) != c) continue;
                    adm += std::min(g_leaves[i].baseline,
                                    g_leaves[i].vbits[vi] + 1);
                }
                if (adm < best) { best = adm; choice[c] = vi; }
            }
        }
        double adm_h = 0, adm_t = 0;
        std::map<int, double> tb, ta;
        for (int split = 0; split < 2; ++split) {
            double adm = 0;
            for (int i : (split ? held : train)) {
                LeafIn lf;
                lf.stream = g_leaves[i].stream;
                lf.max_plane = g_leaves[i].max_plane;
                lf.kind = g_leaves[i].kind;
                lf.wasted = g_leaves[i].wasted;
                int vi = choice[kSchemes[scheme].class_of(lf)];
                double a = std::min(g_leaves[i].baseline,
                                    g_leaves[i].vbits[vi] + 1);
                adm += a;
                if (split) {
                    tb[g_leaves[i].track] += g_leaves[i].baseline;
                    ta[g_leaves[i].track] += a;
                }
            }
            if (split) adm_h = adm; else adm_t = adm;
        }
        int wins = 0;
        for (auto& [t, b] : tb) if (ta[t] < b - 1e-9) wins++;
        std::printf("per-class %-28s train %+0.4f%% heldout %+0.4f%% "
                    "wins %d/%zu choices:",
                    label, 100.0 * (adm_t / tbase - 1),
                    100.0 * (adm_h / hbase - 1), wins, tb.size());
        for (int c = 0; c < kSchemes[scheme].nclass; ++c)
            std::printf(" %s", g_variants[choice[c]].name.c_str());
        std::printf("\n");
        return adm_h;
    };
    std::printf("\nper-class selection (train-chosen, +1b/leaf):\n");
    for (int s = 0; s < kNumSchemes; ++s) {
        per_class(s, false, false, kSchemes[s].name);
    }
    per_class(2, false, true, "scale parametric-only");
    per_class(3, false, true, "streamXscale parametric-only");
    per_class(2, true, false, "scale learned-only");
    // per-leaf oracle selection among variant sets (realizable:
    // encoder signals variant id per leaf)
    auto oracle = [&](bool learned_only, bool param_only,
                      const char* label) {
        int cnt = 0;
        for (int vi : cand) {
            if (learned_only && !g_variants[vi].learned) continue;
            if (param_only && g_variants[vi].learned) continue;
            cnt++;
        }
        double charge = std::ceil(std::log2(cnt + 1));
        for (int split = 0; split < 2; ++split) {
            double adm = 0;
            std::map<int, double> tb, ta;
            std::map<std::string, int> picks;
            for (int i : (split ? held : train)) {
                double best = g_leaves[i].baseline;
                int best_vi = 0;
                for (int vi : cand) {
                    if (learned_only && !g_variants[vi].learned)
                        continue;
                    if (param_only && g_variants[vi].learned)
                        continue;
                    double a = g_leaves[i].vbits[vi] + charge;
                    if (a < best) { best = a; best_vi = vi; }
                }
                adm += best;
                if (split) {
                    tb[g_leaves[i].track] += g_leaves[i].baseline;
                    ta[g_leaves[i].track] += best;
                    if (best_vi) picks[g_variants[best_vi].name]++;
                }
            }
            int wins = 0;
            for (auto& [t, b] : tb) if (ta[t] < b - 1e-9) wins++;
            std::printf("per-leaf selection %-22s %s %+0.4f%% "
                        "(charge %.0fb/leaf, %d variants) wins %d\n",
                        label, split ? "heldout" : "train  ",
                        100.0 * (adm / (split ? hbase : tbase) - 1),
                        charge, cnt, wins);
            if (split) {
                std::vector<std::pair<int, std::string>> pk;
                for (auto& [n, c] : picks) pk.push_back({c, n});
                std::sort(pk.rbegin(), pk.rend());
                std::printf("  heldout picks:");
                for (size_t i = 0; i < pk.size() && i < 12; ++i)
                    std::printf(" %s x%d", pk[i].second.c_str(),
                                pk[i].first);
                std::printf("\n");
            }
        }
    };
    std::printf("\nper-leaf variant selection (exact admission):\n");
    oracle(false, true, "parametric");
    oracle(true, false, "learned");
    oracle(false, false, "all");
    // slice diagnostics for the best admitted variant overall
    {
        int vi = vres[0].vi;
        std::printf("\nbest variant %s slices (admitted +1b):\n",
                    g_variants[vi].name.c_str());
        for (int s = 0; s < kNumSchemes; ++s) {
            for (int c = 0; c < kSchemes[s].nclass; ++c) {
                double base = 0, adm = 0;
                uint64_t n = 0;
                for (int i : held) {
                    LeafIn lf;
                    lf.stream = g_leaves[i].stream;
                    lf.max_plane = g_leaves[i].max_plane;
                    lf.kind = g_leaves[i].kind;
                    lf.wasted = g_leaves[i].wasted;
                    if (kSchemes[s].class_of(lf) != c) continue;
                    base += g_leaves[i].baseline;
                    adm += std::min(g_leaves[i].baseline,
                                    g_leaves[i].vbits[vi] + 1);
                    n += g_leaves[i].n;
                }
                if (n)
                    std::printf("  %s=%d residuals %llu %+0.4f%%\n",
                                kSchemes[s].name, c,
                                (unsigned long long)n,
                                100.0 * (adm / base - 1));
            }
        }
        // table-charge sensitivity
        double tb = g_variants[vi].table_bits;
        if (tb > 0) {
            double adm = 0;
            for (int i : held)
                adm += std::min(g_leaves[i].baseline,
                                g_leaves[i].vbits[vi] + 1);
            int ntr = 0;
            std::map<int, int> seen;
            for (int i : held) seen[g_leaves[i].track] = 1;
            ntr = (int)seen.size();
            std::printf("  table %.0f bits: shipped-fixed %+0.4f%%, "
                        "charged once per pool %+0.4f%%, charged "
                        "per track (%d) %+0.4f%%\n",
                        tb, 100.0 * (adm / hbase - 1),
                        100.0 * ((adm + tb) / hbase - 1), ntr,
                        100.0 * ((adm + tb * ntr) / hbase - 1));
        }
    }
    // class population
    std::printf("\nheldout leaf scale buckets:");
    for (int c = 0; c < 4; ++c) {
        int cnt = 0;
        uint64_t n = 0;
        for (int i : held) {
            LeafIn lf;
            lf.max_plane = g_leaves[i].max_plane;
            if (scale_bucket(lf) == c) { cnt++; n += g_leaves[i].n; }
        }
        std::printf(" [%d leaves %d res %llu]", c, cnt,
                    (unsigned long long)n);
    }
    std::printf("\n");
    return 0;
}
