// Classifier / federation router probe (2026-12-17).
//
// Question (owner direction: multiple small AI models, deeply
// integrated): can a tiny trained classifier route each segment to
// one of K small "expert" entropy models and beat the current
// single enhanced+cross bitplane model (mode 2, -0.467% held-out
// vs the previous model, docs/NEURAL.md) in exact bits?
//
// Why experts must be NEW models: the encoder already exact-trials
// every existing entropy mode and predictor candidate per segment
// (and effort-9 DDS searches meta-parameters), so routing among
// existing experts cannot beat the portfolio minimum. The only
// federation that can add bits is a set of models not in the
// portfolio. Here each expert is a class-conditional int8 logit
// correction table (12,288 cells: prob bucket x plane bucket x
// self-significance x local-max bucket, same key as the shipped
// local-max table) applied on top of the current mode-2
// probability, trained only on train-split segments of its class.
// A global (K=1) table is the no-federation control: it isolates
// "one more retrained table" from "routing".
//
// Routers measured, all against exact per-leaf admission:
//   oracle      encoder exact-trials all K experts, signals the
//               best class (2 bits/leaf charged). Upper bound for
//               any classifier with this expert set.
//   centroid    encoder-side segment features -> nearest of K=4
//               k-means centroids trained on train segments;
//               class signalled (2 bits/leaf charged). Experts
//               trained per cluster.
//   logistic    tiny multinomial logistic regression (8 features
//               x 4 classes = 36 params) on the same encoder
//               features, trained to predict the oracle-best
//               expert on train segments (labels from
//               performer-fold-excluded tables, so labels are not
//               in-sample); class signalled, 2 bits charged.
//   decoder     class from decoder-known state only (previous
//               same-stream segment's residual scale / zero
//               fraction quadrant; experts trained per quadrant),
//               zero signalling. Plus a logistic variant on
//               decoder-known features (header + previous
//               segment) predicting the oracle-best decoder
//               expert, also zero signalling.
// Proposed format if it won: method-3 mode 3 (currently refused)
// = mode-2 pipeline (cross bucket 16 = unknown on stream 0) +
// u2 class + expert table. Header accounting: 27 bits for every
// bitplane mode (u2 method + u6 max plane + u2 mode +
// Exp-Golomb length, the codec's own accounting),
// +2 class bits for charged routers. Current = min(other
// methods exact/ideal, plain, enhanced, enhanced+cross on
// stream 1), matching the shipped encoder portfolio.
//
// Protocol: fresh effort-5 residual dumps, 3 s crops,
// extra3+extra4, frozen performer split (45 train / 33 held-out,
// tools/corpus_splits.py), all leaves uncapped. Exact integer
// replication of the shipped bitplane coder (ICM count states,
// ISSE table + integer logit stage lr 0.005, correction table,
// enhanced / cross local-max tables from core headers).
// Shrinkage alpha for expert tables is picked by performer-fold
// cross-validation inside the train split only; held-out is
// evaluated once at the picked alpha (the other alpha is printed
// as sensitivity, not used for selection).
//
// Pre-committed gate: integrate only if a realizable router
// (centroid / logistic / decoder, not oracle) gains >= 0.25%
// held-out vs current with a majority of held-out tracks winning.
//
// Result 2026-12-17 (docs/NEURAL.md): NEGATIVE. Held-out current
// 10.1043 bits/residual; global K=1 control -0.009%, centroid
// -0.010% (28/33), logistic -0.010% (21/33), decoder quadrant
// -0.010% (29/33), oracle expert -0.013% (29/33). Routing adds
// ~0.001 pp over one global table; gate missed by ~25x. Not
// integrated; mode 3 stays refused.
//
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/classifier_federation_probe.cpp -o /tmp/cls_fed
// Usage: cls_fed <splits.json> <dumpdir>
#include "flitzsound/correction_table.hpp"
#include "flitzsound/cross_localmax_table.hpp"
#include "flitzsound/enhanced_tables.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace {

constexpr int kCells = 32 * 24 * 2;
constexpr int kWindow = 8;
constexpr int kK = 4;
// schemes: 0 global (K=1), 1 encoder-cluster, 2 decoder-quadrant
constexpr int kSchemeK[3] = {1, kK, kK};
constexpr double kAlphas[2] = {100.0, 1000.0};

struct Leaf {
    std::vector<int32_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    int depth = 0, order = 0, predictor_kind = 0, wasted = 0;
    int stream_bits = 0, decorrelation = 0;
    size_t seg_off = 0, seg_len = 0;
    std::array<double, 8> feat{};    // encoder-side segment features
    std::array<double, 10> dfeat{};  // decoder-known features
    int cls[3] = {0, 0, 0};
    int max_plane = 0;
};
struct Track {
    std::string name, performer;
    int fold = -1;  // train performer fold 0..2, held-out -1
    std::vector<Leaf> leaves;
    std::map<int, std::vector<uint32_t>> cross_z;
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

void compute_features(Leaf& lf) {
    const auto& r = lf.r;
    const double n = (double)r.size();
    double sum_abs = 0, sum_sq = 0, zeros = 0, small = 0;
    double sign_changes = 0, lag1 = 0;
    uint64_t max_z = 0;
    for (size_t i = 0; i < r.size(); ++i) {
        double a = std::fabs((double)r[i]);
        sum_abs += a;
        sum_sq += (double)r[i] * (double)r[i];
        if (r[i] == 0) ++zeros;
        if (a <= 1) ++small;
        if (i && ((r[i] > 0) != (r[i - 1] > 0)) && r[i] && r[i - 1])
            ++sign_changes;
        if (i) lag1 += (double)r[i] * (double)r[i - 1];
        uint64_t z = r[i] >= 0 ? (uint64_t)r[i] * 2 : (uint64_t)(-r[i]) * 2 - 1;
        max_z = std::max(max_z, z);
    }
    lf.max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    double mean_abs = sum_abs / n, rms = std::sqrt(sum_sq / n);
    lf.feat = {std::log2(mean_abs + 1.0),
               zeros / n,
               small / n,
               lf.max_plane - std::log2(rms + 1.0),
               sign_changes / n,
               sum_sq > 0 ? std::max(-1.0, std::min(1.0, lag1 / sum_sq)) : 0.0,
               std::log2(sum_sq / n / std::max(1e-9, mean_abs * mean_abs) + 1.0),
               std::log2(n)};
}

std::vector<Track> load(const std::string& splits_path,
                        const std::string& dir, const std::string& split) {
    std::ifstream sf(splits_path);
    std::string sj((std::istreambuf_iterator<char>(sf)),
                   std::istreambuf_iterator<char>());
    std::map<std::string, std::array<std::string, 2>> info_of;
    size_t pos = 0;
    while (true) {
        size_t q = sj.find("\"split\": \"", pos);
        if (q == std::string::npos) break;
        size_t v0 = q + 10, v1 = sj.find('"', v0);
        size_t f1 = sj.rfind(".flac\"", q);
        size_t f0 = sj.rfind('"', f1 - 1) + 1;
        size_t p1 = sj.rfind("\"performer\": \"", q);
        size_t p0 = p1 + 14, pe = sj.find('"', p0);
        info_of[sj.substr(f0, f1 - f0)] = {sj.substr(v0, v1 - v0),
                                            sj.substr(p0, pe - p0)};
        pos = v1;
    }
    std::vector<Track> tracks;
    for (auto& e : fs::directory_iterator(dir)) {
        std::string name = e.path().filename().string();
        if (name.size() < 6 || name.substr(name.size() - 6) != ".jsonl")
            continue;
        std::string base = name.substr(0, name.size() - 6);
        auto it = info_of.find(base);
        if (it == info_of.end() || it->second[0] != split) continue;
        Track tr;
        tr.name = base;
        tr.performer = it->second[1];
        std::ifstream in(e.path());
        std::string line;
        while (std::getline(in, line)) {
            size_t p = line.find("\"coded_residuals\":[");
            if (p == std::string::npos) continue;
            Leaf lf;
            lf.frame = (int)parse_int_after(line, "\"frame\":");
            lf.stream = (int)parse_int_after(line, "\"stream\":");
            lf.seg_off = (size_t)parse_int_after(line, "\"segment_offset\":");
            lf.seg_len = (size_t)parse_int_after(line, "\"segment_len\":");
            lf.warmup = (int)parse_int_after(line, "\"warmup\":");
            lf.method = (int)parse_int_after(line, "\"entropy_method\":");
            lf.depth = (int)parse_int_after(line, "\"depth\":");
            lf.order = (int)parse_int_after(line, "\"order\":");
            lf.predictor_kind = (int)parse_int_after(line, "\"predictor_kind\":");
            lf.wasted = (int)parse_int_after(line, "\"wasted_bits\":");
            lf.stream_bits = (int)parse_int_after(line, "\"stream_bits\":");
            lf.decorrelation =
                (int)parse_int_after(line, "\"decorrelation_mode\":");
            const char* s = line.c_str() + p + 19;
            while (*s && *s != ']') {
                char* end;
                long long v = strtoll(s, &end, 10);
                if (end == s) break;
                if (v > INT32_MAX || v < INT32_MIN) { std::fprintf(stderr, "residual out of int32 range\n"); std::exit(3); }
                lf.r.push_back((int32_t)v);
                s = end;
                if (*s == ',') ++s;
            }
            if (lf.r.empty()) continue;
            compute_features(lf);
            tr.leaves.push_back(std::move(lf));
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
                zv[idx] = r >= 0 ? (uint32_t)r * 2 : (uint32_t)(-r) * 2 - 1;
                kv[idx] = 1;
            }
        }
        if (!tr.leaves.empty()) tracks.push_back(std::move(tr));
    }
    std::sort(tracks.begin(), tracks.end(),
              [](const Track& a, const Track& b) { return a.name < b.name; });
    // Decoder-known features + previous same-stream segment state.
    for (auto& tr : tracks) {
        const Leaf* prev[2] = {nullptr, nullptr};
        for (auto& lf : tr.leaves) {
            const Leaf* pv = (lf.stream >= 0 && lf.stream < 2)
                                 ? prev[lf.stream] : nullptr;
            lf.dfeat = {(double)lf.stream,
                        (double)lf.max_plane,
                        std::log2((double)std::max<size_t>(lf.seg_len, 1)),
                        (double)lf.wasted,
                        lf.order / 32.0,
                        (double)lf.depth,
                        (double)lf.predictor_kind,
                        pv ? pv->feat[0] : 0.0,
                        pv ? pv->feat[1] : 0.0,
                        pv ? 1.0 : 0.0};
            if (lf.stream >= 0 && lf.stream < 2) prev[lf.stream] = &lf;
        }
    }
    return tracks;
}

// ---- exact other-method bits (from joint_cross_probe) ----
size_t best_rice_bits(const int32_t* data, size_t count) {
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
double other_method_bits(const std::vector<int32_t>& r) {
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
    for (int64_t v0 : r) { const int64_t v = v0;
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

// ---- probability LUTs ----
double LOGCOST[32768][2];
uint16_t CORRLUT[32][24][2][1024];
int32_t LOGIT_Q12[32768];
uint16_t SIG_LUT[4097];
uint16_t DELTA_LUT[256][32768];
int corrected_p(int p_mix, int delta_q) {
    if (delta_q == 0 || p_mix == 0) return p_mix;
    const uint64_t factor =
        flitzsound::detail::kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = (uint64_t)p_mix * factor;
    uint64_t p = (num * 32768) / (num + (uint64_t)(32768 - p_mix) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, p));
}
bool init_luts() {
    for (int p = 1; p < 32768; ++p) {
        LOGCOST[p][1] = -std::log2(p / 32768.0);
        LOGCOST[p][0] = -std::log2(1.0 - p / 32768.0);
        LOGIT_Q12[p] =
            (int32_t)std::llround(std::log((double)p / (32768 - p)) * 4096.0);
    }
    for (int pb = 0; pb < 32; ++pb)
        for (int b = 0; b < 24; ++b)
            for (int sig = 0; sig < 2; ++sig)
                for (int off = 0; off < 1024; ++off)
                    CORRLUT[pb][b][sig][off] = (uint16_t)corrected_p(
                        pb * 1024 + off,
                        flitzsound::detail::kCorrectionDeltaQ[pb][b][sig]);
    for (int dq = -127; dq <= 127; ++dq)
        for (int p = 0; p < 32768; ++p)
            DELTA_LUT[dq + 128][p] = (uint16_t)corrected_p(p, dq);
    for (int i = 0; i < 4097; ++i) {
        double a = (i - 2048) / 256.0;
        double s = 1.0 / (1.0 + std::exp(-a));
        SIG_LUT[i] = (uint16_t)std::max(
            1, std::min(32767, (int)std::llround(s * 32768.0)));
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
        for (int j = 1; j <= kWindow && j < n; ++j) add(bw[j]);
    }
    void add(int v) { ++counts[v]; if (v > cur_max) cur_max = v; }
    void remove(int v) {
        if (--counts[v] == 0 && v == cur_max)
            while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
    }
    void advance(const std::vector<int>& bw, int i) {
        const int n = (int)bw.size();
        if (i - kWindow >= 0) remove(bw[i - kWindow]);
        add(bw[i]);
        if (i + 1 < n) remove(bw[i + 1]);
        if (i + 1 + kWindow < n) add(bw[i + 1 + kWindow]);
    }
    int bucket(int plane) const {
        return std::max(0, std::min(7, cur_max - plane - 1));
    }
};

struct Agg {
    uint64_t n = 0, ones = 0;
    double psum = 0.0;
};
std::vector<int> deltas_from(const Agg* agg, size_t cells, double alpha) {
    std::vector<int> dq(cells, 0);
    for (size_t i = 0; i < cells; ++i) {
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

// One pipeline state: mode 0 plain, 1 enhanced, 2 enhanced+cross.
struct Pipe {
    int mode;
    AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16];
    AdaptiveProb isse[24][16][8], cross[24][17];
    CountState cs[24][8], cs2[24][8];
    uint16_t hist[24][8] = {};
    uint8_t last[24][8] = {};
    int32_t iw0[512], iw1[512];
    explicit Pipe(int m) : mode(m) {
        for (int b = 0; b < 24; ++b)
            for (int pb = 0; pb < 16; ++pb) {
                sse[b][pb].p1 = (uint32_t)(pb * 2048 + 1024);
                for (int h = 0; h < 8; ++h)
                    isse[b][pb][h].p1 = (uint32_t)(pb * 2048 + 1024);
            }
        for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    }
    // Returns final probability; cell_out = correction cell index.
    int step(int bit, int bucket, int self_sig, int prev_sig, int next_sig,
             int pmb, int cross_bucket, int lm, int& cell_out) {
        const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
        AdaptiveProb& prob = ctx[bucket][self_sig][prev_sig][next_sig];
        AdaptiveProb& second = ctx2[bucket][pmb];
        AdaptiveProb* sse_prob =
            &sse[bucket][std::min(15, (int)(prob.p1 >> 11))];
        int p_mix;
        AdaptiveProb* isse_prob = nullptr;
        AdaptiveProb* cross_prob = nullptr;
        if (mode == 0) {
            p_mix = (2 * (int)prob.p1 + (int)second.p1 +
                     (int)sse_prob->p1) >> 2;
        } else {
            isse_prob = &isse[bucket][std::min(15, (int)(prob.p1 >> 11))]
                             [hist[bucket][cidx] & 7];
            if (mode == 2) {
                cross_prob = &cross[bucket][cross_bucket];
                p_mix = (2 * cs[bucket][cidx].prob() +
                         cs2[bucket][pmb].prob() + (int)isse_prob->p1 +
                         2 * (int)cross_prob->p1) / 6;
            } else {
                p_mix = (2 * cs[bucket][cidx].prob() +
                         cs2[bucket][pmb].prob() + (int)isse_prob->p1) >> 2;
            }
        }
        p_mix = std::max(1, std::min(32767, p_mix));
        int sid = 0;
        int32_t ix_q12 = 0;
        if (mode >= 1) {
            sid = cs[bucket][cidx].state_id(last[bucket][cidx]);
            ix_q12 = flitzsound::detail::kLogitQ12[p_mix];
            int64_t a_q12 = ((int64_t)iw0[sid] * ix_q12 >> 16) +
                            (iw1[sid] >> 4);
            a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
            p_mix = flitzsound::detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
        }
        cell_out = ((p_mix >> 10) * 24 + bucket) * 2 + self_sig;
        int p_final = p_mix;
        if (mode >= 1) {
            int p_corr = CORRLUT[p_mix >> 10][bucket][self_sig][p_mix & 1023];
            int dq = mode == 2
                         ? flitzsound::detail::kCrossLocalMaxDeltaQ
                               [p_mix >> 10][bucket][self_sig][lm]
                         : flitzsound::detail::kLocalMaxDeltaQ
                               [p_mix >> 10][bucket][self_sig][lm];
            p_final = DELTA_LUT[dq + 128][p_corr];
        }
        const int rate = mode == 0 ? 5 : 6;
        prob.update(bit, rate);
        second.update(bit, rate);
        sse_prob->update(bit, rate);
        if (cross_prob) cross_prob->update(bit);
        if (mode >= 1) {
            isse_prob->update(bit);
            const int64_t err_q12 = (p_mix >> 3) - (bit ? 4096 : 0);
            iw1[sid] -= (int32_t)(err_q12 * 4 / 50);
            iw0[sid] -= (int32_t)(err_q12 * ix_q12 / 51200);
            iw0[sid] = std::max(0, std::min(262144, iw0[sid]));
            iw1[sid] = std::max(-262144, std::min(262144, iw1[sid]));
            cs[bucket][cidx].update(bit);
            cs2[bucket][pmb].update(bit);
            last[bucket][cidx] = (uint8_t)bit;
            hist[bucket][cidx] =
                (uint16_t)(((hist[bucket][cidx] << 1) | bit) & 0xFFFF);
        }
        return std::max(1, std::min(32767, p_final));
    }
};

struct LeafEval {
    double other = 0, plain = 27, enh = 27, cross = 27;
    // expert[scheme][alpha][k], header 27 included, class bits not
    double expert[3][2][kK];
    size_t n = 0;
    LeafEval() {
        for (auto& a : expert) for (auto& b : a) for (auto& c : b) c = 27;
    }
};

// Expert delta tables: [scheme][alpha][k * kCells*8 + cell*8 + lm]
using ExpertTables = std::array<std::array<std::vector<int>, 2>, 3>;

// Single pass over a leaf. If agg != nullptr (train aggregation),
// accumulate mode-2 rows into agg[fold][scheme][class] cells and
// skip expert evaluation. Otherwise evaluate all pipelines and,
// if tables != nullptr, every expert.
LeafEval eval_leaf(const Track& tr, const Leaf& lf,
                   const ExpertTables* tables, Agg* agg) {
    static bool once = init_luts();
    (void)once;
    LeafEval ev;
    ev.n = lf.r.size();
    ev.other = other_method_bits(lf.r);
    if (lf.r.size() < 256) return ev;
    const size_t n = lf.r.size();
    std::vector<uint64_t> z(n);
    std::vector<int> bw(n);
    for (size_t i = 0; i < n; ++i) {
        int64_t r = lf.r[i];
        z[i] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
    }
    Pipe p0(0), p1(1), p2(2);
    std::vector<uint8_t> sig(n, 0);
    WindowMax wm;
    auto cross_it = tr.cross_z.find(lf.frame);
    for (int plane = lf.max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < n; ++i) {
            const int bit = (int)((z[i] >> plane) & 1u);
            const int self_sig = sig[i];
            const int next_sig = i + 1 < n ? sig[i + 1] : 0;
            const int pmb = std::min(7, std::bit_width(prev_z >> (plane + 1)));
            const int lm = wm.bucket(plane);
            int cb = 16;
            if (lf.stream == 1 && cross_it != tr.cross_z.end()) {
                size_t idx = lf.seg_off + lf.warmup + i;
                if (idx < cross_it->second.size() &&
                    tr.cross_known.at(lf.frame)[idx]) {
                    uint64_t cz = cross_it->second[idx];
                    int mag = std::min(7, std::bit_width(cz >> (plane + 1)));
                    cb = mag * 2 + (int)((cz >> plane) & 1u);
                }
            }
            int cell;
            if (!agg) {
                ev.plain += LOGCOST[p0.step(bit, bucket, self_sig, prev_sig,
                                            next_sig, pmb, cb, lm, cell)][bit];
                ev.enh += LOGCOST[p1.step(bit, bucket, self_sig, prev_sig,
                                          next_sig, pmb, cb, lm, cell)][bit];
            }
            int p_final = p2.step(bit, bucket, self_sig, prev_sig, next_sig,
                                  pmb, cb, lm, cell);
            if (agg) {
                const size_t base = (size_t)cell * 8 + lm;
                for (int s = 0; s < 3; ++s) {
                    Agg& a = agg[((size_t)s * kK + lf.cls[s]) * kCells * 8 +
                                 base];
                    ++a.n;
                    a.ones += bit;
                    a.psum += p_final / 32768.0;
                }
            } else {
                ev.cross += LOGCOST[p_final][bit];
                if (tables) {
                    const size_t base = (size_t)cell * 8 + lm;
                    for (int s = 0; s < 3; ++s)
                        for (int ai = 0; ai < 2; ++ai) {
                            const auto& tab = (*tables)[s][ai];
                            for (int k = 0; k < kSchemeK[s]; ++k) {
                                int dq = tab[(size_t)k * kCells * 8 + base];
                                int p = DELTA_LUT[dq + 128][p_final];
                                ev.expert[s][ai][k] +=
                                    LOGCOST[std::max(1, std::min(32767, p))]
                                           [bit];
                            }
                        }
                }
            }
            if (bit) sig[i] = 1;
            prev_sig = sig[i];
            prev_z = z[i];
            wm.advance(bw, (int)i);
        }
    }
    return ev;
}

double current_bits(const LeafEval& ev, const Leaf& lf) {
    if (ev.n < 256) return ev.other;
    double c = std::min({ev.other, ev.plain, ev.enh});
    if (lf.stream == 1) c = std::min(c, ev.cross);
    return c;
}

// ---- tiny multinomial logistic regression ----
struct Logistic {
    int dim = 0;
    std::vector<double> mean, sd, w;  // w[k*(dim+1)+j], last = bias
    int predict(const double* x) const {
        int best = 0;
        double bs = -1e300;
        for (int k = 0; k < kK; ++k) {
            double s = w[k * (dim + 1) + dim];
            for (int j = 0; j < dim; ++j)
                s += w[k * (dim + 1) + j] * (x[j] - mean[j]) / sd[j];
            if (s > bs) { bs = s; best = k; }
        }
        return best;
    }
};
Logistic train_logistic(const std::vector<const double*>& xs,
                        const std::vector<int>& ys,
                        const std::vector<double>& ws, int dim) {
    Logistic m;
    m.dim = dim;
    m.mean.assign(dim, 0);
    m.sd.assign(dim, 0);
    double tw = 0;
    for (size_t i = 0; i < xs.size(); ++i) {
        tw += ws[i];
        for (int j = 0; j < dim; ++j) m.mean[j] += ws[i] * xs[i][j];
    }
    for (int j = 0; j < dim; ++j) m.mean[j] /= tw;
    for (size_t i = 0; i < xs.size(); ++i)
        for (int j = 0; j < dim; ++j) {
            double d = xs[i][j] - m.mean[j];
            m.sd[j] += ws[i] * d * d;
        }
    for (int j = 0; j < dim; ++j)
        m.sd[j] = std::max(1e-6, std::sqrt(m.sd[j] / tw));
    m.w.assign(kK * (dim + 1), 0);
    std::vector<double> grad(kK * (dim + 1));
    for (int epoch = 0; epoch < 400; ++epoch) {
        std::fill(grad.begin(), grad.end(), 0.0);
        for (size_t i = 0; i < xs.size(); ++i) {
            double score[kK], mx = -1e300, sum = 0;
            for (int k = 0; k < kK; ++k) {
                double s = m.w[k * (dim + 1) + dim];
                for (int j = 0; j < dim; ++j)
                    s += m.w[k * (dim + 1) + j] *
                         (xs[i][j] - m.mean[j]) / m.sd[j];
                score[k] = s;
                mx = std::max(mx, s);
            }
            for (int k = 0; k < kK; ++k) {
                score[k] = std::exp(score[k] - mx);
                sum += score[k];
            }
            for (int k = 0; k < kK; ++k) {
                double g = ws[i] * (score[k] / sum - (ys[i] == k ? 1 : 0));
                for (int j = 0; j < dim; ++j)
                    grad[k * (dim + 1) + j] +=
                        g * (xs[i][j] - m.mean[j]) / m.sd[j];
                grad[k * (dim + 1) + dim] += g;
            }
        }
        const double lr = 0.5 / (1.0 + epoch * 0.01);
        for (size_t j = 0; j < m.w.size(); ++j)
            m.w[j] -= lr * (grad[j] / tw + 1e-3 * m.w[j]);
    }
    return m;
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc < 3) {
        std::fprintf(stderr, "usage: cls_fed <splits.json> <dumpdir>\n");
        return 2;
    }
    auto train = load(argv[1], argv[2], "train");
    auto held = load(argv[1], argv[2], "heldout");
    // Performer folds inside train (deterministic by sorted performer).
    {
        std::map<std::string, int> fold_of;
        for (auto& tr : train)
            if (!fold_of.count(tr.performer))
                fold_of[tr.performer] = (int)fold_of.size() % 3;
        for (auto& tr : train) tr.fold = fold_of[tr.performer];
    }
    auto count = [](const std::vector<Track>& ts, uint64_t& leaves,
                    uint64_t& res) {
        leaves = res = 0;
        for (auto& t : ts)
            for (auto& lf : t.leaves) {
                res += lf.r.size();
                if (lf.r.size() >= 256) ++leaves;
            }
    };
    uint64_t tl, tr_res, hl, hr_res;
    count(train, tl, tr_res);
    count(held, hl, hr_res);
    std::printf("train %zu tracks %llu leaves>=256 %llu residuals; "
                "held-out %zu tracks %llu leaves %llu residuals\n",
                train.size(), (unsigned long long)tl,
                (unsigned long long)tr_res, held.size(),
                (unsigned long long)hl, (unsigned long long)hr_res);

    // --- class definitions from train only ---
    // Encoder k-means on standardized features, leaves >= 256,
    // weighted by residuals; deterministic quantile seeding.
    std::array<double, 8> fmean{}, fsd{};
    {
        double tw = 0;
        for (auto& t : train)
            for (auto& lf : t.leaves)
                if (lf.r.size() >= 256) {
                    tw += lf.r.size();
                    for (int j = 0; j < 8; ++j)
                        fmean[j] += lf.r.size() * lf.feat[j];
                }
        for (int j = 0; j < 8; ++j) fmean[j] /= tw;
        for (auto& t : train)
            for (auto& lf : t.leaves)
                if (lf.r.size() >= 256)
                    for (int j = 0; j < 8; ++j) {
                        double d = lf.feat[j] - fmean[j];
                        fsd[j] += lf.r.size() * d * d;
                    }
        for (int j = 0; j < 8; ++j)
            fsd[j] = std::max(1e-6, std::sqrt(fsd[j] / tw));
    }
    auto zfeat = [&](const Leaf& lf) {
        std::array<double, 8> z;
        for (int j = 0; j < 8; ++j) z[j] = (lf.feat[j] - fmean[j]) / fsd[j];
        return z;
    };
    std::array<std::array<double, 8>, kK> centroid{};
    {
        // Seed: train leaves at residual-weighted quartiles of feat[0].
        std::vector<const Leaf*> leaves;
        for (auto& t : train)
            for (auto& lf : t.leaves)
                if (lf.r.size() >= 256) leaves.push_back(&lf);
        std::sort(leaves.begin(), leaves.end(),
                  [](const Leaf* a, const Leaf* b) {
                      return a->feat[0] < b->feat[0];
                  });
        for (int k = 0; k < kK; ++k)
            centroid[k] = zfeat(*leaves[(2 * k + 1) * leaves.size() / (2 * kK)]);
        for (int iter = 0; iter < 100; ++iter) {
            std::array<std::array<double, 8>, kK> sum{};
            std::array<double, kK> wsum{};
            for (auto* lf : leaves) {
                auto z = zfeat(*lf);
                int best = 0;
                double bd = 1e300;
                for (int k = 0; k < kK; ++k) {
                    double d = 0;
                    for (int j = 0; j < 8; ++j) {
                        double dd = z[j] - centroid[k][j];
                        d += dd * dd;
                    }
                    if (d < bd) { bd = d; best = k; }
                }
                wsum[best] += lf->r.size();
                for (int j = 0; j < 8; ++j) sum[best][j] += lf->r.size() * z[j];
            }
            bool moved = false;
            for (int k = 0; k < kK; ++k)
                if (wsum[k] > 0)
                    for (int j = 0; j < 8; ++j) {
                        double v = sum[k][j] / wsum[k];
                        if (std::fabs(v - centroid[k][j]) > 1e-9) moved = true;
                        centroid[k][j] = v;
                    }
            if (!moved) break;
        }
    }
    auto enc_class = [&](const Leaf& lf) {
        auto z = zfeat(lf);
        int best = 0;
        double bd = 1e300;
        for (int k = 0; k < kK; ++k) {
            double d = 0;
            for (int j = 0; j < 8; ++j) {
                double dd = z[j] - centroid[k][j];
                d += dd * dd;
            }
            if (d < bd) { bd = d; best = k; }
        }
        return best;
    };
    // Decoder quadrant thresholds: train residual-weighted medians of
    // previous-segment feat[0] / feat[1] (decoder-known at leaf start).
    double dec_med[2];
    for (int j = 0; j < 2; ++j) {
        std::vector<std::pair<double, double>> vals;
        for (auto& t : train)
            for (auto& lf : t.leaves)
                if (lf.r.size() >= 256 && lf.dfeat[9] > 0)
                    vals.push_back({lf.dfeat[7 + j], (double)lf.r.size()});
        std::sort(vals.begin(), vals.end());
        double tw = 0;
        for (auto& v : vals) tw += v.second;
        double acc = 0;
        dec_med[j] = vals.empty() ? 0 : vals.back().first;
        for (auto& v : vals) {
            acc += v.second;
            if (acc >= tw / 2) { dec_med[j] = v.first; break; }
        }
    }
    for (auto* ts : {&train, &held})
        for (auto& t : *ts)
            for (auto& lf : t.leaves) {
                lf.cls[0] = 0;
                lf.cls[1] = enc_class(lf);
                lf.cls[2] = lf.dfeat[9] > 0
                                ? (lf.dfeat[7] > dec_med[0] ? 2 : 0) +
                                      (lf.dfeat[8] > dec_med[1] ? 1 : 0)
                                : 0;
            }
    for (int s = 1; s < 3; ++s) {
        std::printf("scheme %d class residual share train/held:", s);
        for (int k = 0; k < kK; ++k) {
            uint64_t a = 0, b = 0;
            for (auto& t : train)
                for (auto& lf : t.leaves)
                    if (lf.r.size() >= 256 && lf.cls[s] == k) a += lf.r.size();
            for (auto& t : held)
                for (auto& lf : t.leaves)
                    if (lf.r.size() >= 256 && lf.cls[s] == k) b += lf.r.size();
            std::printf(" k%d %.1f%%/%.1f%%", k, 100.0 * a / tr_res,
                        100.0 * b / hr_res);
        }
        std::printf("\n");
    }
    std::printf("centroids (z):\n");
    for (int k = 0; k < kK; ++k) {
        std::printf(" k%d", k);
        for (int j = 0; j < 8; ++j) std::printf(" %+.2f", centroid[k][j]);
        std::printf("\n");
    }

    // --- aggregate expert training rows per performer fold ---
    // agg[fold][scheme*kK + class][cell*8+lm]
    const size_t agg_cells = (size_t)3 * kK * kCells * 8;
    std::vector<Agg> agg(3 * agg_cells);
#pragma omp parallel
    {
        std::vector<Agg> local(3 * agg_cells);
#pragma omp for schedule(dynamic)
        for (size_t ti = 0; ti < train.size(); ++ti)
            for (auto& lf : train[ti].leaves)
                if (lf.r.size() >= 256)
                    eval_leaf(train[ti], lf, nullptr,
                              &local[(size_t)train[ti].fold * agg_cells]);
#pragma omp critical
        for (size_t i = 0; i < agg.size(); ++i) {
            agg[i].n += local[i].n;
            agg[i].ones += local[i].ones;
            agg[i].psum += local[i].psum;
        }
    }
    std::fprintf(stderr, "aggregation done\n");
    auto make_tables = [&](int exclude_fold) {
        ExpertTables tables;
        for (int s = 0; s < 3; ++s)
            for (int ai = 0; ai < 2; ++ai) {
                tables[s][ai].assign((size_t)kSchemeK[s] * kCells * 8, 0);
                for (int k = 0; k < kSchemeK[s]; ++k) {
                    std::vector<Agg> cells(kCells * 8);
                    for (int f = 0; f < 3; ++f) {
                        if (f == exclude_fold) continue;
                        const Agg* src =
                            &agg[((size_t)f * 3 * kK + s * kK + k) *
                                 kCells * 8];
                        for (size_t i = 0; i < cells.size(); ++i) {
                            cells[i].n += src[i].n;
                            cells[i].ones += src[i].ones;
                            cells[i].psum += src[i].psum;
                        }
                    }
                    auto dq = deltas_from(cells.data(), cells.size(),
                                          kAlphas[ai]);
                    std::copy(dq.begin(), dq.end(),
                              tables[s][ai].begin() +
                                  (size_t)k * kCells * 8);
                }
            }
        return tables;
    };

    // --- inner CV on train: pick alpha, collect oracle labels ---
    struct Row {
        const Leaf* lf;
        LeafEval ev;
        int fold;
    };
    std::vector<Row> train_rows;
    {
        ExpertTables fold_tables[3] = {make_tables(0), make_tables(1),
                                       make_tables(2)};
        std::vector<std::vector<Row>> per(train.size());
#pragma omp parallel for schedule(dynamic)
        for (size_t ti = 0; ti < train.size(); ++ti)
            for (auto& lf : train[ti].leaves) {
                Row row{&lf, eval_leaf(train[ti], lf,
                                       &fold_tables[train[ti].fold], nullptr),
                        train[ti].fold};
                per[ti].push_back(row);
            }
        for (auto& v : per)
            for (auto& r : v) train_rows.push_back(r);
    }
    std::fprintf(stderr, "train CV eval done\n");
    auto admitted = [](double cur, double cand) { return std::min(cur, cand); };
    double cv_cur = 0;
    double cv_global[2] = {}, cv_centroid[2] = {}, cv_oracle_enc[2] = {},
           cv_decoder[2] = {}, cv_oracle_dec[2] = {};
    for (auto& row : train_rows) {
        double cur = current_bits(row.ev, *row.lf);
        cv_cur += cur;
        if (row.ev.n < 256) {
            for (int ai = 0; ai < 2; ++ai) {
                cv_global[ai] += cur; cv_centroid[ai] += cur;
                cv_oracle_enc[ai] += cur; cv_decoder[ai] += cur;
                cv_oracle_dec[ai] += cur;
            }
            continue;
        }
        for (int ai = 0; ai < 2; ++ai) {
            cv_global[ai] += admitted(cur, row.ev.expert[0][ai][0] + 0);
            cv_centroid[ai] +=
                admitted(cur, row.ev.expert[1][ai][row.lf->cls[1]] + 2);
            double best = 1e300;
            for (int k = 0; k < kK; ++k)
                best = std::min(best, row.ev.expert[1][ai][k]);
            cv_oracle_enc[ai] += admitted(cur, best + 2);
            cv_decoder[ai] +=
                admitted(cur, row.ev.expert[2][ai][row.lf->cls[2]]);
            best = 1e300;
            for (int k = 0; k < kK; ++k)
                best = std::min(best, row.ev.expert[2][ai][k]);
            cv_oracle_dec[ai] += admitted(cur, best);
        }
    }
    int alpha_pick = 0;
    {
        double best = 1e300;
        for (int ai = 0; ai < 2; ++ai) {
            std::printf("CV train alpha=%g: global %+.3f%% centroid %+.3f%% "
                        "oracle-enc %+.3f%% decoder %+.3f%% oracle-dec %+.3f%%\n",
                        kAlphas[ai], (cv_global[ai] / cv_cur - 1) * 100,
                        (cv_centroid[ai] / cv_cur - 1) * 100,
                        (cv_oracle_enc[ai] / cv_cur - 1) * 100,
                        (cv_decoder[ai] / cv_cur - 1) * 100,
                        (cv_oracle_dec[ai] / cv_cur - 1) * 100);
            double score = cv_centroid[ai] + cv_decoder[ai];
            if (score < best) { best = score; alpha_pick = ai; }
        }
    }
    std::printf("alpha picked by train CV: %g\n", kAlphas[alpha_pick]);

    // --- train classifiers on CV oracle labels ---
    Logistic log_enc, log_dec;
    {
        std::vector<const double*> xs, dxs;
        std::vector<int> ys, dys;
        std::vector<double> ws;
        for (auto& row : train_rows) {
            if (row.ev.n < 256) continue;
            int be = 0, bd = 0;
            for (int k = 1; k < kK; ++k) {
                if (row.ev.expert[1][alpha_pick][k] <
                    row.ev.expert[1][alpha_pick][be]) be = k;
                if (row.ev.expert[2][alpha_pick][k] <
                    row.ev.expert[2][alpha_pick][bd]) bd = k;
            }
            xs.push_back(row.lf->feat.data());
            ys.push_back(be);
            dxs.push_back(row.lf->dfeat.data());
            dys.push_back(bd);
            ws.push_back(std::min<double>(row.ev.n, 65536));
        }
        log_enc = train_logistic(xs, ys, ws, 8);
        log_dec = train_logistic(dxs, dys, ws, 10);
        double acc_e = 0, acc_d = 0, tw = 0;
        for (size_t i = 0; i < xs.size(); ++i) {
            tw += ws[i];
            if (log_enc.predict(xs[i]) == ys[i]) acc_e += ws[i];
            if (log_dec.predict(dxs[i]) == dys[i]) acc_d += ws[i];
        }
        std::printf("classifier train oracle-label accuracy (residual-"
                    "weighted): enc %.1f%% dec %.1f%%\n",
                    100 * acc_e / tw, 100 * acc_d / tw);
    }

    // --- held-out evaluation, full-train tables ---
    ExpertTables full = make_tables(-1);
    train_rows.clear(); train_rows.shrink_to_fit();
    train.clear(); train.shrink_to_fit();
    agg.clear(); agg.shrink_to_fit();
    struct Totals {
        double cur = 0, global = 0, centroid = 0, logistic = 0,
               oracle_enc = 0, decoder = 0, log_dec = 0, oracle_dec = 0,
               global_alt = 0, centroid_alt = 0, oracle_alt = 0;
    };
    std::vector<Totals> per(held.size());
    std::vector<std::array<double, 3>> acc(held.size());  // acc_e, acc_d, w
#pragma omp parallel for schedule(dynamic)
    for (size_t ti = 0; ti < held.size(); ++ti) {
        Totals t;
        double ae = 0, ad = 0, tw = 0;
        for (auto& lf : held[ti].leaves) {
            LeafEval ev = eval_leaf(held[ti], lf, &full, nullptr);
            double cur = current_bits(ev, lf);
            t.cur += cur;
            if (ev.n < 256) {
                t.global += cur; t.centroid += cur; t.logistic += cur;
                t.oracle_enc += cur; t.decoder += cur; t.log_dec += cur;
                t.oracle_dec += cur; t.global_alt += cur;
                t.centroid_alt += cur; t.oracle_alt += cur;
                continue;
            }
            int ai = alpha_pick, alt = 1 - ai;
            t.global += admitted(cur, ev.expert[0][ai][0]);
            t.global_alt += admitted(cur, ev.expert[0][alt][0]);
            t.centroid += admitted(cur, ev.expert[1][ai][lf.cls[1]] + 2);
            t.centroid_alt += admitted(cur, ev.expert[1][alt][lf.cls[1]] + 2);
            int pred_e = log_enc.predict(lf.feat.data());
            t.logistic += admitted(cur, ev.expert[1][ai][pred_e] + 2);
            double best = 1e300, best_alt = 1e300;
            int oracle_e = 0;
            for (int k = 0; k < kK; ++k) {
                if (ev.expert[1][ai][k] < best) {
                    best = ev.expert[1][ai][k];
                    oracle_e = k;
                }
                best_alt = std::min(best_alt, ev.expert[1][alt][k]);
            }
            t.oracle_enc += admitted(cur, best + 2);
            t.oracle_alt += admitted(cur, best_alt + 2);
            t.decoder += admitted(cur, ev.expert[2][ai][lf.cls[2]]);
            int pred_d = log_dec.predict(lf.dfeat.data());
            t.log_dec += admitted(cur, ev.expert[2][ai][pred_d]);
            best = 1e300;
            int oracle_d = 0;
            for (int k = 0; k < kK; ++k)
                if (ev.expert[2][ai][k] < best) {
                    best = ev.expert[2][ai][k];
                    oracle_d = k;
                }
            t.oracle_dec += admitted(cur, best);
            double w = std::min<double>(ev.n, 65536);
            tw += w;
            if (pred_e == oracle_e) ae += w;
            if (pred_d == oracle_d) ad += w;
        }
        per[ti] = t;
        acc[ti] = {ae, ad, tw};
        std::fprintf(stderr, "held %s done\n", held[ti].name.c_str());
    }
    Totals tot;
    int win_centroid = 0, win_logistic = 0, win_decoder = 0, win_logdec = 0,
        win_oracle = 0;
    double ae = 0, ad = 0, tw = 0;
    for (size_t ti = 0; ti < held.size(); ++ti) {
        auto& t = per[ti];
        tot.cur += t.cur; tot.global += t.global;
        tot.centroid += t.centroid; tot.logistic += t.logistic;
        tot.oracle_enc += t.oracle_enc; tot.decoder += t.decoder;
        tot.log_dec += t.log_dec; tot.oracle_dec += t.oracle_dec;
        tot.global_alt += t.global_alt; tot.centroid_alt += t.centroid_alt;
        tot.oracle_alt += t.oracle_alt;
        if (t.centroid < t.cur - 0.5) ++win_centroid;
        if (t.logistic < t.cur - 0.5) ++win_logistic;
        if (t.decoder < t.cur - 0.5) ++win_decoder;
        if (t.log_dec < t.cur - 0.5) ++win_logdec;
        if (t.oracle_enc < t.cur - 0.5) ++win_oracle;
        ae += acc[ti][0]; ad += acc[ti][1]; tw += acc[ti][2];
        std::printf("%-55s centroid %+.3f%% logistic %+.3f%% decoder "
                    "%+.3f%% oracle %+.3f%%\n",
                    held[ti].name.c_str(), (t.centroid / t.cur - 1) * 100,
                    (t.logistic / t.cur - 1) * 100,
                    (t.decoder / t.cur - 1) * 100,
                    (t.oracle_enc / t.cur - 1) * 100);
    }
    auto pct = [&](double v) { return (v / tot.cur - 1) * 100; };
    std::printf("== HELD-OUT current %.4f bits/residual (exact-format "
                "accounting)\n", tot.cur / hr_res);
    std::printf("global table (K=1 control)      %+.3f%%  (alt alpha %+.3f%%)\n",
                pct(tot.global), pct(tot.global_alt));
    std::printf("centroid router +2b/leaf        %+.3f%%  wins %d/%zu "
                "(alt alpha %+.3f%%)\n",
                pct(tot.centroid), win_centroid, held.size(),
                pct(tot.centroid_alt));
    std::printf("logistic router +2b/leaf        %+.3f%%  wins %d/%zu "
                "oracle-label acc %.1f%%\n",
                pct(tot.logistic), win_logistic, held.size(), 100 * ae / tw);
    std::printf("oracle expert +2b/leaf          %+.3f%%  wins %d/%zu "
                "(alt alpha %+.3f%%)\n",
                pct(tot.oracle_enc), win_oracle, held.size(),
                pct(tot.oracle_alt));
    std::printf("decoder quadrant router +0b     %+.3f%%  wins %d/%zu\n",
                pct(tot.decoder), win_decoder, held.size());
    std::printf("decoder logistic router +0b     %+.3f%%  wins %d/%zu "
                "oracle-label acc %.1f%%\n",
                pct(tot.log_dec), win_logdec, held.size(), 100 * ad / tw);
    std::printf("oracle decoder expert +0b       %+.3f%%\n",
                pct(tot.oracle_dec));
    return 0;
}
