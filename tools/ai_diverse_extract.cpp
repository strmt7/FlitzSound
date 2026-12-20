// AI diverse-corpus feature extractor (2026-12-17).
// Exact replication of shipped method-3 plain / enhanced /
// enhanced+cross probabilities (tables from core headers), emitting
// decoder-causal features per bitplane row for small-model training.
// Features are the normative integer mode-3 MLP features
// (docs/FORMAT.md "Method 3 mode 3"): every feature is an int8
// computed with integer arithmetic only, identical in the codec
// and tools/pydecoder.py, so training rows match decode exactly.
// Every feature is computable by a decoder at that row: higher
// planes are fully known, current plane prefix is known, and for
// stream 1 the retained stream-0 residuals are fully known.
// Build: g++ -O3 -std=c++20 -I core/include \
//   tools/ai_diverse_extract.cpp -o /tmp/ai_diverse_extract
// Usage: ai_diverse_extract <splits.json> <dumpdir> <outdir>
//        [--cap-rows N] [--eval-cap-res N] [--only-split S]
// Tracks are loaded one at a time (streaming), so full-track
// dumps do not need to fit in memory all at once.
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
namespace {
constexpr int kFeat = 64;

struct Leaf {
    std::vector<int64_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    size_t seg_off = 0;
    int stream_bits = 16, wasted = 0, decorr = 0, pred_kind = 0, order = 0;
    int nlms = 0, nlms_order = 0, stage2 = 0, signsign = 0, depth = 0;
};
struct Track {
    std::string name, split;
    std::vector<Leaf> leaves;
    std::map<int, std::vector<uint64_t>> cross_z;
    std::map<int, std::vector<int64_t>> cross_r;
    std::map<int, std::vector<char>> cross_known;
};
int64_t parse_int_after(const std::string& s, const char* key) {
    size_t p = s.find(key);
    if (p == std::string::npos) return 0;
    p += strlen(key);
    bool neg = false;
    if (p < s.size() && s[p] == '-') { neg = true; ++p; }
    int64_t v = 0;
    while (p < s.size() && isdigit((unsigned char)s[p]))
        v = v * 10 + (s[p++] - '0');
    return neg ? -v : v;
}
bool parse_bool_after(const std::string& s, const char* key) {
    size_t p = s.find(key);
    return p != std::string::npos &&
           s.compare(p + strlen(key), 4, "true") == 0;
}

std::map<std::string, std::string> split_map(const std::string& splits_path) {
    std::ifstream sf(splits_path);
    std::string sj((std::istreambuf_iterator<char>(sf)),
                   std::istreambuf_iterator<char>());
    std::map<std::string, std::string> split_of;
    size_t pos = 0;
    while (true) {
        size_t q = sj.find("\"split\": \"", pos);
        if (q == std::string::npos) break;
        size_t v0 = q + 10, v1 = sj.find('"', v0);
        size_t brace = sj.rfind(": {", q);
        size_t f1 = sj.rfind('"', brace - 1);
        size_t f0 = sj.rfind('"', f1 - 1) + 1;
        std::string file = sj.substr(f0, f1 - f0);
        size_t dot = file.rfind('.');
        if (dot != std::string::npos) file = file.substr(0, dot);
        split_of[file] = sj.substr(v0, v1 - v0);
        pos = v1;
    }
    return split_of;
}

// Load one track's residual dump. Streaming per track keeps peak
// memory at one (possibly full-length) track, not the corpus.
Track load_track(const std::string& base, const std::string& split,
                 const fs::path& path) {
        Track tr;
        tr.name = base;
        tr.split = split;
        std::ifstream in(path);
        std::string line;
        while (std::getline(in, line)) {
            size_t p = line.find("\"coded_residuals\":[");
            if (p == std::string::npos) continue;
            Leaf lf;
            lf.frame = (int)parse_int_after(line, "\"frame\":");
            lf.stream = (int)parse_int_after(line, "\"stream\":");
            lf.seg_off = (size_t)parse_int_after(line, "\"segment_offset\":");
            lf.warmup = (int)parse_int_after(line, "\"warmup\":");
            lf.method = (int)parse_int_after(line, "\"entropy_method\":");
            lf.stream_bits = (int)parse_int_after(line, "\"stream_bits\":");
            lf.wasted = (int)parse_int_after(line, "\"wasted_bits\":");
            lf.decorr = (int)parse_int_after(line, "\"decorrelation_mode\":");
            lf.pred_kind = (int)parse_int_after(line, "\"predictor_kind\":");
            lf.order = (int)parse_int_after(line, "\"order\":");
            lf.depth = (int)parse_int_after(line, "\"depth\":");
            size_t np = line.find("\"nlms\":{");
            if (np != std::string::npos) {
                std::string sub = line.substr(np, 220);
                lf.nlms = parse_bool_after(sub, "\"enabled\":") ? 1 : 0;
                // Codec meta gates order/stage2/signsign on the
                // first NLMS stage being present (docs/FORMAT.md
                // mode-3 metadata); mirror that here.
                lf.nlms_order = lf.nlms
                    ? (int)parse_int_after(sub, "\"order\":") : 0;
                lf.stage2 = lf.nlms &&
                    parse_bool_after(sub, "\"stage2_enabled\":") ? 1 : 0;
                lf.signsign = lf.nlms &&
                    parse_bool_after(sub, "\"signsign_enabled\":") ? 1 : 0;
            }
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
            auto& rv = tr.cross_r[lf.frame];
            auto& kv = tr.cross_known[lf.frame];
            size_t need = lf.seg_off + lf.warmup + lf.r.size();
            if (zv.size() < need) {
                zv.resize(need, 0); rv.resize(need, 0); kv.resize(need, 0);
            }
            for (size_t i = 0; i < lf.r.size(); ++i) {
                size_t idx = lf.seg_off + lf.warmup + i;
                int64_t r = lf.r[i];
                zv[idx] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
                rv[idx] = r;
                kv[idx] = 1;
            }
        }
        return tr;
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
size_t best_rice_bits(const int64_t* data, size_t count) {
    if (!count) return 0;
    double mean = 0;
    for (size_t i = 0; i < count; ++i) {
        int64_t r = data[i];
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
            int64_t r = data[i];
            uint64_t mag = r >= 0 ? (uint64_t)r : (uint64_t)(-(r + 1)) + 1;
            uint64_t mapped = mag * 2 - (r < 0 ? 1 : 0);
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
            size_t partitions = size_t{1} << order;
            if (r.size() / partitions < 32) break;
            size_t part_len = r.size() / partitions;
            double bits = 2 + 3 + (double)partitions * 5;
            for (size_t part = 0; part < partitions; ++part) {
                size_t begin = part * part_len;
                size_t end = part + 1 == partitions ? r.size()
                                                    : begin + part_len;
                bits += (double)best_rice_bits(r.data() + begin, end - begin);
            }
            best = std::min(best, bits);
        }
    }
    AdaptiveProb zero[28], sign[28], length_bit[28][12], suffix_bit[16];
    int64_t ema_q8 = 256;
    double bits = 19.0;
    auto cost = [](uint32_t p1, int bit) {
        double p = p1 / 32768.0;
        return -std::log2(bit ? p : 1.0 - p);
    };
    for (int64_t v : r) {
        uint64_t bv = (uint64_t)(ema_q8 >> 8) + 1;
        int b = std::min(27, std::bit_width(bv) - 1);
        int is_zero = v == 0 ? 1 : 0;
        bits += cost(zero[b].p1, is_zero);
        zero[b].update(is_zero);
        if (!is_zero) {
            int sign_bit = v < 0 ? 1 : 0;
            bits += cost(sign[b].p1, sign_bit);
            sign[b].update(sign_bit);
            uint64_t code_num = (uint64_t)(v >= 0 ? v : -v);
            int length = std::bit_width(code_num) - 1;
            for (int i = 0; i < length; ++i) {
                AdaptiveProb& c = length_bit[b][std::min(i, 11)];
                bits += cost(c.p1, 0);
                c.update(0);
            }
            AdaptiveProb& c = length_bit[b][std::min(length, 11)];
            bits += cost(c.p1, 1);
            c.update(1);
            for (int i = length - 1; i >= 0; --i) {
                int bit = (int)((code_num >> i) & 1u);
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
bool init_luts() {
    for (int p = 1; p < 32768; ++p) {
        LOGCOST[p][1] = -std::log2(p / 32768.0);
        LOGCOST[p][0] = -std::log2(1.0 - p / 32768.0);
    }
    return true;
}
int odds_scale(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    uint64_t factor = flitzsound::detail::kCorrectionExpQ16[delta_q + 127];
    uint64_t num = (uint64_t)p * factor;
    uint64_t out = (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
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
// Normative integer MLP features (docs/FORMAT.md). A feature
// value q in [-127,127] represents q/32 to the model.
int8_t clamp_feat(int64_t q) {
    return (int8_t)std::max<int64_t>(-127, std::min<int64_t>(127, q));
}
// Round num/den to nearest, halves away from zero; den > 0.
int64_t round_div(int64_t num, int64_t den) {
    return num >= 0 ? (num + den / 2) / den
                    : -((-num + den / 2) / den);
}
int8_t logit_feat(int p) {  // round(16 * logit(p/32768))
    p = std::max(1, std::min(32767, p));
    return clamp_feat(round_div(flitzsound::detail::kLogitQ12[p], 256));
}
// round(256 * log2(v + 1)) by integer mantissa interpolation:
// k = floor(log2(v+1)), t = floor(frac * 256) for the mantissa
// fraction, LUT[i] = round(256 * log2(1 + i/16)).
int log2_q8_plus1(uint64_t v) {
    if (v == 0) return 0;
    const uint64_t x = v + 1;
    const int k = std::bit_width(x) - 1;
    const uint64_t mant = x - (1ull << k);
    const int t = k >= 8 ? (int)(mant >> (k - 8))
                         : (int)(mant << (8 - k));
    static constexpr int kLut[17] = {0, 22, 44, 63, 82, 100, 118, 134,
                                     150, 165, 179, 193, 207, 220,
                                     232, 244, 256};
    const int idx = t >> 4, frac = t & 15;
    return k * 256 + kLut[idx] +
           ((kLut[idx + 1] - kLut[idx]) * frac + 8) / 16;
}
int8_t clog_feat(int64_t v) {  // sign * round(2 * log2(|v| + 1))
    const uint64_t mag = v >= 0 ? (uint64_t)v
                                : (uint64_t)(-(v + 1)) + 1;
    const int64_t q = round_div(log2_q8_plus1(mag), 128);
    return clamp_feat(v < 0 ? -q : q);
}
uint64_t hash64(const std::string& s, uint64_t x) {
    uint64_t h = 1469598103934665603ull ^ x * 1099511628211ull;
    for (char c : s) { h ^= (uint8_t)c; h *= 1099511628211ull; }
    h ^= h >> 33; h *= 0xff51afd7ed558ccdull; h ^= h >> 33;
    return h;
}

struct Row {
    int8_t feat[kFeat];
    uint16_t p;
    uint8_t bit;
    uint8_t pad;
    int32_t leaf_id;
};
static_assert(sizeof(Row) == 72, "row layout");

struct LeafOut {
    double other = 0, plain = 27, enh = 27, current = 0;
    size_t n = 0;
};

// One pass computing plain + enhanced(+cross) bits; optionally emits
// rows (all rows if emit_all, else contiguous-chunk subsample).
LeafOut pass(const Track& tr, const Leaf& lf, int32_t leaf_id,
             std::vector<Row>* rows, bool emit_all, int keep_permille,
             uint64_t* row_counter) {
    static bool once = init_luts();
    (void)once;
    const size_t n = lf.r.size();
    std::vector<uint64_t> z(n);
    std::vector<int> bw(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
        int64_t r = lf.r[i];
        z[i] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    // Stream 1 of a stereo frame: the codec passes cross residuals
    // (possibly all unknown) exactly then. Dumps are mono/stereo;
    // stream 1 therefore means cross mode applies, even when no
    // stream-0 leaf of the frame was entropy-coded.
    const bool cross_enabled = lf.stream == 1;
    const std::vector<uint64_t>* cross_zp = nullptr;
    const std::vector<int64_t>* cross_rp = nullptr;
    const std::vector<char>* cross_kp = nullptr;
    if (cross_enabled && tr.cross_z.count(lf.frame)) {
        cross_zp = &tr.cross_z.at(lf.frame);
        cross_rp = &tr.cross_r.at(lf.frame);
        cross_kp = &tr.cross_known.at(lf.frame);
    }
    // Model state (plain + enhanced share ctx/ctx2/sse as in codec:
    // separate model instances per trial in codec; here plain pass
    // state must not contaminate enhanced. Run two states.)
    struct State {
        AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16];
        AdaptiveProb cross[24][17], isse[24][16][8];
        CountState cs[24][8], cs2[24][8];
        uint16_t hist[24][8] = {};
        uint8_t last[24][8] = {};
        int32_t iw0[512], iw1[512];
        State() {
            for (int b = 0; b < 24; ++b)
                for (int pb = 0; pb < 16; ++pb) {
                    sse[b][pb].p1 = (uint32_t)(pb * 2048 + 1024);
                    for (int h = 0; h < 8; ++h)
                        isse[b][pb][h].p1 = (uint32_t)(pb * 2048 + 1024);
                }
            for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
        }
    };
    State plain_st, enh_st;
    // local-max window maxima of bw (static per leaf), W=2/8/32,
    // excluding i itself; sliding monotonic deque per W.
    std::vector<std::array<int,3>> winmax(n);
    {
        const int Ws[3] = {2, 8, 32};
        for (int wi = 0; wi < 3; ++wi) {
            int W = Ws[wi];
            std::vector<int> dq;
            size_t head = 0;
            auto push = [&](size_t j) {
                while (dq.size() > head && bw[dq.back()] <= bw[j])
                    dq.pop_back();
                dq.push_back((int)j);
            };
            for (size_t j = 0; j <= (size_t)W && j < n; ++j) push(j);
            for (size_t i = 0; i < n; ++i) {
                while (dq.size() > head && (long)dq[head] < (long)i - W)
                    ++head;
                int best = 0;
                for (size_t k = head; k < dq.size(); ++k) {
                    if ((size_t)dq[k] != i) { best = bw[dq[k]]; break; }
                }
                winmax[i][wi] = best;
                if (i + 1 + W < n) push(i + 1 + W);
            }
        }
    }
    std::vector<uint8_t> sig(n, 0);
    // sig prefix sums recomputed per plane for densities
    std::vector<int> sig_pref(n + 1, 0);
    LeafOut out;
    out.n = n;
    out.other = other_method_bits(lf.r);
    // coding-order history
    int prev_bits[16] = {};
    int bit_ema_q10 = 512;  // EMA of coded bits, Q10
    int run_bit = -1, run_len = 0;
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        sig_pref[0] = 0;
        for (size_t i = 0; i < n; ++i) sig_pref[i + 1] = sig_pref[i] + sig[i];
        const int sig_total = sig_pref[n];
        int prev_sig = 0;
        uint64_t prev_z = 0;
        long plane_ones = 0;
        long since_sig = 0;
        // window max of bw (full) for local-max bucket, W=8 shipped;
        // also W=2/32 buckets from higher-bit magnitudes directly.
        for (size_t i = 0; i < n; ++i) {
            const int bit = (int)((z[i] >> plane) & 1u);
            const int self_sig = sig[i];
            const int next_sig = i + 1 < n ? sig[i + 1] : 0;
            const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            const int pmb = std::min(7, std::bit_width(prev_z >> (plane + 1)));
            auto lm_bucket = [&](int wi) {
                return std::max(0, std::min(7, winmax[i][wi] - plane - 1));
            };
            const int lm = lm_bucket(1);
            // plain
            int p_plain;
            {
                State& st = plain_st;
                AdaptiveProb& prob = st.ctx[bucket][self_sig][prev_sig][next_sig];
                AdaptiveProb& second = st.ctx2[bucket][pmb];
                int pb = std::min(15, (int)(prob.p1 >> 11));
                p_plain = (int)((2 * prob.p1 + second.p1 +
                                 st.sse[bucket][pb].p1) >> 2);
                p_plain = std::max(1, std::min(32767, p_plain));
                out.plain += LOGCOST[p_plain][bit];
                prob.update(bit, 5);
                second.update(bit, 5);
                st.sse[bucket][pb].update(bit, 5);
            }
            // enhanced (+cross)
            int p_enh, p_ctx, p_ctx2, p_isse, p_cross = 16384, sid = 0;
            int cross_bucket = 16;
            uint64_t cz = 0;
            int64_t cr = 0;
            bool cross_known = false;
            if (cross_enabled && cross_zp) {
                size_t idx = lf.seg_off + lf.warmup + i;
                if (idx < cross_zp->size() && (*cross_kp)[idx]) {
                    cz = (*cross_zp)[idx];
                    cr = (*cross_rp)[idx];
                    cross_known = true;
                    int mag = std::min(7, std::bit_width(cz >> (plane + 1)));
                    cross_bucket = mag * 2 + (int)((cz >> plane) & 1u);
                }
            }
            {
                State& st = enh_st;
                AdaptiveProb& prob = st.ctx[bucket][self_sig][prev_sig][next_sig];
                int pb = std::min(15, (int)(prob.p1 >> 11));
                AdaptiveProb& isse_prob =
                    st.isse[bucket][pb][st.hist[bucket][cidx] & 7];
                p_ctx = st.cs[bucket][cidx].prob();
                p_ctx2 = st.cs2[bucket][pmb].prob();
                p_isse = (int)isse_prob.p1;
                int p_mix;
                if (cross_enabled) {
                    p_cross = (int)st.cross[bucket][cross_bucket].p1;
                    p_mix = (2 * p_ctx + p_ctx2 + p_isse + 2 * p_cross) / 6;
                } else {
                    p_mix = (2 * p_ctx + p_ctx2 + p_isse) >> 2;
                }
                p_mix = std::max(1, std::min(32767, p_mix));
                sid = st.cs[bucket][cidx].state_id(st.last[bucket][cidx]);
                int32_t ix = flitzsound::detail::kLogitQ12[p_mix];
                int64_t a = ((int64_t)st.iw0[sid] * ix >> 16) +
                            (st.iw1[sid] >> 4);
                a = std::max<int64_t>(-32768, std::min<int64_t>(32768, a));
                int p_logit = flitzsound::detail::kSigmoidQ15[(a >> 4) + 2048];
                int p_corr = odds_scale(
                    p_logit,
                    flitzsound::detail::kCorrectionDeltaQ[p_logit >> 10]
                                                          [bucket][self_sig]);
                p_enh = odds_scale(
                    p_corr,
                    cross_enabled
                        ? flitzsound::detail::kCrossLocalMaxDeltaQ
                              [p_logit >> 10][bucket][self_sig][lm]
                        : flitzsound::detail::kLocalMaxDeltaQ
                              [p_logit >> 10][bucket][self_sig][lm]);
                out.enh += LOGCOST[p_enh][bit];
                // emit row before updates (features are pre-bit state)
                bool emit = false;
                if (rows) {
                    if (emit_all) emit = true;
                    else {
                        // cache chunk decision in row_counter high bits
                        // via static thread_local keyed by counter chunk
                        static thread_local uint64_t last_chunk = UINT64_MAX;
                        static thread_local bool last_emit = false;
                        static thread_local const void* last_track = nullptr;
                        uint64_t chunk = (*row_counter) / 4096;
                        if (chunk != last_chunk || last_track != &tr) {
                            last_chunk = chunk;
                            last_track = &tr;
                            last_emit =
                                (int)(hash64(tr.name, chunk) % 1000) < keep_permille;
                        }
                        emit = last_emit;
                    }
                }
                if (emit) {
                    Row row{};
                    auto F = [&](int idx, int64_t q) {
                        row.feat[idx] = clamp_feat(q);
                    };
                    auto higher = [&](size_t j) -> uint64_t {
                        return j < n ? (z[j] >> (plane + 1)) : 0;
                    };
                    auto dens = [&](int W) -> int64_t {
                        size_t lo = i > (size_t)W ? i - W : 0;
                        size_t hi = std::min(n, i + W + 1);
                        return hi > lo
                            ? round_div(32LL * (sig_pref[hi] - sig_pref[lo]),
                                        (int64_t)(hi - lo))
                            : 0;
                    };
                    auto mag7 = [&](uint64_t h) -> int64_t {
                        return round_div(
                            32LL * std::min(7, std::bit_width(h)), 7);
                    };
                    F(0, logit_feat(p_enh));
                    F(1, plane * 2);
                    F(2, (max_plane - plane) * 2);
                    F(3, max_plane * 2);
                    F(4, self_sig * 32);
                    F(5, prev_sig * 32);
                    F(6, next_sig * 32);
                    F(7, (i >= 2 ? sig[i - 2] : 0) * 32);
                    F(8, (i + 2 < n ? sig[i + 2] : 0) * 32);
                    F(9, mag7(higher(i)));
                    F(10, i ? mag7(higher(i - 1)) : 0);
                    F(11, mag7(higher(i + 1)));
                    F(12, round_div(32LL * lm, 7));
                    F(13, round_div(32LL * lm_bucket(0), 7));
                    F(14, round_div(32LL * lm_bucket(2), 7));
                    F(15, dens(8));
                    F(16, dens(32));
                    F(17, prev_bits[0] * 32);
                    F(18, prev_bits[1] * 32);
                    F(19, prev_bits[3] * 32);
                    F(20, prev_bits[7] * 32);
                    F(21, (bit_ema_q10 + 16) >> 5);
                    F(22, (run_bit == 1 ? 1 : -1) *
                              ((std::min(run_len, 64) + 1) >> 1));
                    F(23, n ? round_div(32LL * (int64_t)i, (int64_t)n) : 0);
                    F(24, std::min(lf.stream, 1) * 32);
                    F(25, round_div(4LL * lf.stream_bits, 3));
                    F(26, lf.wasted * 4);
                    F(27, lf.decorr * 8);
                    F(28, round_div(32LL * lf.pred_kind, 5));
                    F(29, lf.order);
                    F(30, lf.nlms * 32);
                    F(31, round_div(lf.nlms_order, 8));
                    F(32, lf.stage2 * 32);
                    F(33, lf.signsign * 32);
                    F(34, round_div(log2_q8_plus1(
                                        n ? (uint64_t)n - 1 : 0),
                                    128));
                    F(35, round_div(16LL * std::max(lf.depth, 0), 3));
                    F(36, cross_known ? 32 : 0);
                    F(37, cross_known ? mag7(cz >> (plane + 1)) : 0);
                    F(38, cross_known ? (int)((cz >> plane) & 1u) * 32 : 0);
                    F(39, cross_known && (cz >> (plane + 1)) ? 32 : 0);
                    F(40, cross_known ? clog_feat(cr) : 0);
                    size_t cidx_abs = lf.seg_off + lf.warmup + i;
                    auto cross_at = [&](long off) -> int64_t {
                        if (!cross_enabled || !cross_rp) return 0;
                        long idx = (long)cidx_abs + off;
                        if (idx < 0 || idx >= (long)cross_rp->size() ||
                            !(*cross_kp)[idx])
                            return 0;
                        return (*cross_rp)[idx];
                    };
                    F(41, clog_feat(cross_at(-1)));
                    F(42, clog_feat(cross_at(1)));
                    int64_t ce = 0;
                    for (long o = -8; o <= 8; ++o) {
                        int64_t v = cross_at(o);
                        uint64_t mag = v >= 0 ? (uint64_t)v
                                              : (uint64_t)(-(v + 1)) + 1;
                        ce += log2_q8_plus1(mag);
                    }
                    F(43, cross_enabled ? round_div(ce, 17 * 128) : 0);
                    F(44, logit_feat(p_ctx));
                    F(45, logit_feat(p_ctx2));
                    F(46, logit_feat(p_isse));
                    F(47, cross_enabled ? logit_feat(p_cross) : 0);
                    int comp[4] = {p_ctx, p_ctx2, p_isse,
                                   cross_enabled ? p_cross : p_ctx};
                    F(48, round_div(*std::max_element(comp, comp + 4) -
                                        *std::min_element(comp, comp + 4),
                                    1024));
                    const CountState& cs = st.cs[bucket][cidx];
                    const CountState& cs2 = st.cs2[bucket][pmb];
                    F(49, round_div(cs.c0 + cs.c1, 8));
                    F(50, cs.c0 + cs.c1
                              ? round_div(32LL * cs.c1, cs.c0 + cs.c1)
                              : 16);
                    F(51, round_div(cs2.c0 + cs2.c1, 8));
                    F(52, round_div(32LL * (st.hist[bucket][cidx] & 7), 7));
                    F(53, round_div(st.iw0[sid] - 65536, 2048));
                    F(54, round_div(st.iw1[sid], 2048));
                    F(55, round_div(log2_q8_plus1(higher(i)), 64));
                    F(56, i ? round_div(log2_q8_plus1(higher(i - 1)), 64)
                            : 0);
                    F(57, round_div(log2_q8_plus1(higher(i + 1)), 64));
                    int64_t hm = 0;
                    int hc = 0;
                    for (long o = -4; o <= 4; ++o) {
                        if (o == 0) continue;
                        long j = (long)i + o;
                        if (j < 0 || j >= (long)n) continue;
                        hm += log2_q8_plus1(higher((size_t)j));
                        ++hc;
                    }
                    F(58, hc ? round_div(hm, (int64_t)hc * 64) : 0);
                    F(59, i ? round_div(32LL * plane_ones, (int64_t)i) : 0);
                    F(60, n ? round_div(32LL * sig_total, (int64_t)n) : 0);
                    F(61, round_div(std::min<long>(since_sig, 256), 8));
                    F(62, cross_known && plane + 1 < 63
                              ? (int)((cz >> (plane + 1)) & 1u) * 32 : 0);
                    F(63, cross_known && plane >= 1
                              ? (int)((cz >> (plane - 1)) & 1u) * 32 : 0);
                    row.p = (uint16_t)p_enh;
                    row.bit = (uint8_t)bit;
                    row.pad = 0;
                    row.leaf_id = leaf_id;
                    rows->push_back(row);
                }
                if (row_counter) ++(*row_counter);
                // updates (codec order)
                AdaptiveProb& prob2 =
                    st.ctx[bucket][self_sig][prev_sig][next_sig];
                prob2.update(bit, 6);
                st.ctx2[bucket][pmb].update(bit, 6);
                int pb2 = std::min(15, (int)(prob2.p1 >> 11));
                (void)pb2;
                // sse update uses pb from before prob update in codec:
                // pend_sse was &sse[bucket][pb] with pb pre-update.
                st.sse[bucket][pb].update(bit, 6);
                isse_prob.update(bit, 5);
                if (cross_enabled) st.cross[bucket][cross_bucket].update(bit, 5);
                int64_t err = (p_logit >> 3) - (bit ? 4096 : 0);
                // ix from probability stage (logit of raw p_mix)
                st.iw1[sid] -= (int32_t)(err * 4 / 50);
                st.iw0[sid] -= (int32_t)(err * ix / 51200);
                st.iw0[sid] = std::max(0, std::min(262144, st.iw0[sid]));
                st.iw1[sid] = std::max(-262144, std::min(262144, st.iw1[sid]));
                st.cs[bucket][cidx].update(bit);
                st.cs2[bucket][pmb].update(bit);
                st.last[bucket][cidx] = (uint8_t)bit;
                st.hist[bucket][cidx] =
                    (uint16_t)(((st.hist[bucket][cidx] << 1) | bit) & 0xFFFF);
            }
            // coding-order history
            for (int k = 15; k > 0; --k) prev_bits[k] = prev_bits[k - 1];
            prev_bits[0] = bit;
            bit_ema_q10 += ((bit * 1024 - bit_ema_q10) >> 5);
            if (bit == run_bit) ++run_len;
            else { run_bit = bit; run_len = 1; }
            plane_ones += bit;
            if (sig[i]) since_sig = 0; else ++since_sig;
            if (bit) sig[i] = 1;
            prev_sig = sig[i];
            prev_z = z[i];
        }
    }
    out.current = n >= 256 ? std::min({out.other, out.plain, out.enh})
                           : out.other;
    return out;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr,
                     "usage: %s splits.json dumpdir outdir "
                     "[--cap-rows N] [--eval-cap-res N] [--only-split S]\n",
                     argv[0]);
        return 2;
    }
    double cap_rows = 120000.0;
    size_t eval_cap_res = 35000;
    std::string only_split;
    for (int i = 4; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--cap-rows" && i + 1 < argc) cap_rows = std::atof(argv[++i]);
        else if (a == "--eval-cap-res" && i + 1 < argc)
            eval_cap_res = (size_t)std::atoll(argv[++i]);
        else if (a == "--only-split" && i + 1 < argc) only_split = argv[++i];
        else { std::fprintf(stderr, "bad arg %s\n", a.c_str()); return 2; }
    }
    auto split_of = split_map(argv[1]);
    struct Job { std::string base, split; fs::path path; };
    std::vector<Job> jobs;
    for (auto& e : fs::directory_iterator(argv[2])) {
        std::string name = e.path().filename().string();
        if (name.size() < 6 || name.substr(name.size() - 6) != ".jsonl")
            continue;
        std::string base = name.substr(0, name.size() - 6);
        auto it = split_of.find(base);
        if (it == split_of.end()) continue;
        if (!only_split.empty() && it->second != only_split) continue;
        jobs.push_back({base, it->second, e.path()});
    }
    std::sort(jobs.begin(), jobs.end(),
              [](const Job& a, const Job& b) { return a.base < b.base; });
    fs::create_directories(argv[3]);
    std::map<std::string, FILE*> row_files;
    auto row_file = [&](const std::string& key) {
        auto it = row_files.find(key);
        if (it != row_files.end()) return it->second;
        FILE* f = std::fopen((std::string(argv[3]) + "/" + key + ".bin").c_str(),
                             "wb");
        row_files[key] = f;
        return f;
    };
    // Pre-open every output this run can produce so parallel
    // workers never race file creation.
    for (auto& j : jobs) {
        if (j.split == "heldout") row_file("heldout_eval");
        else {
            row_file(j.split + "_train");
            if (j.split == "validation") row_file("validation_eval");
        }
    }
    std::vector<std::string> leaf_lines(jobs.size());
    std::vector<int32_t> leaf_base(jobs.size(), 0);
    // Leaf ids are assigned in sorted-track order in blocks of
    // 1,000,000 (a full track has far fewer leaves); uniqueness and
    // leaves.csv consistency are all the trainer needs.
#pragma omp parallel for schedule(dynamic)
    for (size_t ti = 0; ti < jobs.size(); ++ti) {
        Track tr = load_track(jobs[ti].base, jobs[ti].split, jobs[ti].path);
        if (tr.leaves.empty()) continue;
        leaf_base[ti] = (int32_t)((ti + 1) * 1000000);
        uint64_t total_res = 0;
        for (auto& lf : tr.leaves) total_res += lf.r.size();
        double est_rows = (double)total_res * 12.0;
        int keep_permille = est_rows > cap_rows
                                ? std::max(1, (int)(cap_rows / est_rows * 1000))
                                : 1000;
        uint64_t row_counter = 0;
        std::vector<int> order(tr.leaves.size());
        for (size_t i = 0; i < order.size(); ++i) order[i] = (int)i;
        std::sort(order.begin(), order.end(), [&](int a, int b) {
            return hash64(tr.name, a) < hash64(tr.name, b);
        });
        std::vector<char> eval_leaf(tr.leaves.size(), 0);
        size_t eval_res = 0;
        for (int idx : order) {
            if (tr.leaves[idx].r.size() < 256) continue;
            if (eval_res >= eval_cap_res) break;
            eval_leaf[idx] = 1;
            eval_res += tr.leaves[idx].r.size();
        }
        std::string lines;
        char buf[512];
        for (size_t li = 0; li < tr.leaves.size(); ++li) {
            auto& lf = tr.leaves[li];
            int32_t leaf_id = leaf_base[ti] + (int32_t)li;
            bool is_eval = eval_leaf[li] && tr.split != "train";
            std::vector<Row> rows;
            LeafOut o;
            if (tr.split == "heldout") {
                o = pass(tr, lf, leaf_id, is_eval ? &rows : nullptr, true,
                         1000, &row_counter);
                if (is_eval && !rows.empty()) {
#pragma omp critical
                    std::fwrite(rows.data(), sizeof(Row), rows.size(),
                                row_file("heldout_eval"));
                }
            } else {
                o = pass(tr, lf, leaf_id, &rows, false, keep_permille,
                         &row_counter);
                if (!rows.empty()) {
#pragma omp critical
                    std::fwrite(rows.data(), sizeof(Row), rows.size(),
                                row_file(tr.split + "_train"));
                }
                if (is_eval) {
                    std::vector<Row> erows;
                    uint64_t rc = 0;
                    pass(tr, lf, leaf_id, &erows, true, 1000, &rc);
                    if (!erows.empty()) {
#pragma omp critical
                        std::fwrite(erows.data(), sizeof(Row), erows.size(),
                                    row_file("validation_eval"));
                    }
                }
            }
            std::snprintf(buf, sizeof buf,
                          "%d,%s,%s,%d,%zu,%.3f,%.3f,%.3f,%.3f\n",
                          leaf_id, tr.name.c_str(), tr.split.c_str(),
                          lf.stream, o.n, o.other, o.plain, o.enh,
                          o.current);
            lines += buf;
        }
        leaf_lines[ti] = lines;
        std::fprintf(stderr, "%s %s leaves %zu res %llu\n",
                     tr.split.c_str(), tr.name.c_str(), tr.leaves.size(),
                     (unsigned long long)total_res);
    }
    FILE* leaves_f =
        std::fopen((std::string(argv[3]) + "/leaves.csv").c_str(), "w");
    std::fprintf(leaves_f,
                 "leaf_id,track,split,stream,n,other,plain,enh,current\n");
    for (auto& l : leaf_lines) std::fputs(l.c_str(), leaves_f);
    std::fclose(leaves_f);
    for (auto& kv : row_files) std::fclose(kv.second);
    return 0;
}
