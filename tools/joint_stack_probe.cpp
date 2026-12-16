// Joint stack probe: local-max table + ctx-EMA bias + ICM/ISSE stack.
//
// The three below-gate entropy gains measured 2026-12-16 overlap and
// must not be added arithmetically:
//   local-max W=8 table      -0.193% held-out (localmax_table_probe)
//   ctx-EMA bias correction  -0.205% held-out (bias_correction_probe,
//                            older dumps34, capped leaves)
//   ICM/ISSE stack           -0.162% held-out (icm_isse_probe, float
//                            ISSE logit)
// This probe measures every combination on one population (fresh
// effort-5 dumps, 3 s crops, extra3+extra4, frozen performer split
// 45 train / 33 held-out, all leaves uncapped) with exact integer
// replication of the current bitplane coder and per-leaf exact
// admission against Rice/partitioned (exact) and arithmetic (ideal).
//
// Integerization (the form that would ship; integer-only decode):
//   - bias: ctx-EMA prev-signed17, decay 2^-6, shrink 8, Q8 state,
//     exactly as bias_correction_probe.py transform().
//   - ICM count-state: alpha=0.05 is the exact rational
//     (20*c1+1)/(20*(c0+c1)+2); cap 256 with halving.
//   - ISSE logit: Q16 weights, Q12 logit/sigmoid LUTs, lr=0.01
//     integer updates, weights clamped. (Float probe: -0.162%.)
//   - local-max: int8 subcell delta (12,288 cells, W=8, alpha=100)
//     trained per pipeline on the train split only, applied after
//     the shipped correction table.
//
// Admission semantics reported per variant:
//   extra-flag: min(current, 1 + variant)   [one new header bit]
//   flag-reuse: min(other, plain, variant)  [variant takes over the
//     existing correction-flag=1 meaning; no header change, but
//     correction-only leaves lose that option]
// current = min(other, plain, corrected) for leaves >= 256 residuals,
// else other (bitplane not offered), matching localmax_table_probe.
//
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/joint_stack_probe.cpp -o /tmp/joint_stack_probe
// Usage: joint_stack_probe <splits.json> <dumpdir> [lm-out-prefix]
#include "flitzsound/correction_table.hpp"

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

constexpr int kCells = 32 * 24 * 2;
constexpr int kWindow = 8;

struct Leaf {
    std::vector<int64_t> r;       // coded residuals
    std::vector<int64_t> r_bias;  // bias-removed residuals
};
struct Track {
    std::string name;
    std::vector<Leaf> leaves;
};

// ---- bias transform (exact replica of bias_correction_probe.py) ----
int signed_bucket(int64_t v) {
    if (v == 0) return 8;
    uint64_t mag = v > 0 ? (uint64_t)v : (uint64_t)(-(v + 1)) + 1;
    int b = std::min(7, std::bit_width(mag));
    return v > 0 ? 8 + b : 8 - b;
}
int64_t trunc_shift(int64_t v, int shift) {
    return v >= 0 ? v >> shift : -((-v) >> shift);
}
int64_t round_q8(int64_t q8) {
    return q8 >= 0 ? (q8 + 128) >> 8 : -((-q8 + 128) >> 8);
}
std::vector<int64_t> bias_transform(const std::vector<int64_t>& r) {
    std::vector<int64_t> out(r.size());
    int64_t ema[17] = {};
    int64_t cnt[17] = {};
    for (size_t i = 0; i < r.size(); ++i) {
        const int key = signed_bucket(i ? r[i - 1] : 0);
        // Python: bias_q8 = ema*cnt // (cnt+8)  (floor division)
        int64_t num = ema[key] * cnt[key];
        int64_t den = cnt[key] + 8;
        int64_t bias_q8 = num >= 0 ? num / den : -((-num + den - 1) / den);
        out[i] = r[i] - round_q8(bias_q8);
        ema[key] += trunc_shift((r[i] << 8) - ema[key], 6);
        ++cnt[key];
    }
    return out;
}

std::vector<Track> load(const std::string& splits_path,
                        const std::string& dir, const std::string& split) {
    std::ifstream sf(splits_path);
    std::string sj((std::istreambuf_iterator<char>(sf)),
                   std::istreambuf_iterator<char>());
    std::map<std::string, std::string> split_of;
    size_t pos = 0;
    while (true) {
        size_t q = sj.find("\"split\": \"", pos);
        if (q == std::string::npos) break;
        size_t v0 = q + 10, v1 = sj.find('"', v0);
        size_t f1 = sj.rfind(".flac\"", q);
        size_t f0 = sj.rfind('"', f1 - 1) + 1;
        split_of[sj.substr(f0, f1 - f0)] = sj.substr(v0, v1 - v0);
        pos = v1;
    }
    std::vector<Track> tracks;
    for (auto& e : fs::directory_iterator(dir)) {
        std::string name = e.path().filename().string();
        if (name.size() < 6 || name.substr(name.size() - 6) != ".jsonl")
            continue;
        std::string base = name.substr(0, name.size() - 6);
        auto it = split_of.find(base);
        if (it == split_of.end() || it->second != split) continue;
        Track tr;
        tr.name = base;
        std::ifstream in(e.path());
        std::string line;
        while (std::getline(in, line)) {
            size_t p = line.find("\"coded_residuals\":[");
            if (p == std::string::npos) continue;
            Leaf lf;
            const char* s = line.c_str() + p + 19;
            while (*s && *s != ']') {
                char* end;
                long long v = strtoll(s, &end, 10);
                if (end == s) break;
                lf.r.push_back(v);
                s = end;
                if (*s == ',') ++s;
            }
            if (lf.r.empty()) continue;
            lf.r_bias = bias_transform(lf.r);
            tr.leaves.push_back(std::move(lf));
        }
        if (!tr.leaves.empty()) tracks.push_back(std::move(tr));
    }
    std::sort(tracks.begin(), tracks.end(),
              [](const Track& a, const Track& b) { return a.name < b.name; });
    return tracks;
}

// ---- exact other-method bits (from localmax_table_probe) ----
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

// ---- probability LUTs ----
double LOGCOST[32768][2];
uint16_t CORRLUT[32][24][2][1024];
int32_t LOGIT_Q12[32768];
uint16_t SIG_LUT[4097];  // a_q8 in [-2048, 2048] -> p q15
uint16_t DELTA_LUT[256][32768];  // [delta_q + 128][p] odds-scaled p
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

// ---- local-max window (from localmax_table_probe) ----
struct WindowMax {
    int counts[64] = {};
    int cur_max = 0;
    void reset(const std::vector<int>& bw) {
        std::memset(counts, 0, sizeof counts);
        cur_max = 0;
        const int n = (int)bw.size();
        for (int j = 1; j <= kWindow && j < n; ++j) add(bw[j]);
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

struct CountState {
    uint16_t c0 = 0, c1 = 0;
    int prob() const {  // alpha = 0.05 exact rational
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

struct PipeResult {
    double plain = 26.0;  // header 26 incl. correction flag
    double corr = 26.0;
    double lm = 26.0;     // corr + local-max (valid if table given)
};

// One bitplane pass. icm=false: current coder. icm=true: integer
// ICM/ISSE stack (count256 primary+ctx2, ISSE table hist3, rate6,
// ISSE logit pc1 lr0.005 integer). If agg != nullptr, accumulate
// local-max training aggregates keyed by (cell, lm bucket) with
// psum over the corrected probability.
PipeResult bitplane_pass(const std::vector<int64_t>& residuals, bool icm,
                         const std::vector<int>* lm_delta,
                         std::vector<Agg>* agg) {
    static bool once = init_luts();
    (void)once;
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
    AdaptiveProb ctx[24][2][2][2], ctx2[24][8], sse[24][16];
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
    const int rate = icm ? 6 : 5;
    std::vector<uint8_t> sig(n, 0);
    WindowMax wm;
    PipeResult res;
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
            AdaptiveProb* sse_prob = &sse[bucket][std::min(15, (int)(prob.p1 >> 11))];
            int p_ctx = (int)prob.p1, p_ctx2 = (int)second.p1;
            int p_sse = (int)sse_prob->p1;
            AdaptiveProb* isse_prob = nullptr;
            if (icm) {
                p_ctx = cs_ctx[bucket][cidx].prob();
                p_ctx2 = cs_ctx2[bucket][pmb].prob();
                isse_prob = &isse[bucket][std::min(15, (int)(prob.p1 >> 11))]
                                 [hist_ctx[bucket][cidx] & 7];
                p_sse = (int)isse_prob->p1;
            }
            int p_mix = (2 * p_ctx + p_ctx2 + p_sse) >> 2;
            p_mix = std::max(1, std::min(32767, p_mix));
            int sid = 0;
            int32_t ix_q12 = 0;
            if (icm) {
                sid = cs_ctx[bucket][cidx].state_id(last_ctx[bucket][cidx]);
                ix_q12 = LOGIT_Q12[p_mix];
                int64_t a_q12 = ((int64_t)iw0[sid] * ix_q12 >> 16) +
                                (iw1[sid] >> 4);
                a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
                p_mix = SIG_LUT[(a_q12 >> 4) + 2048];
            }
            const int cell = ((p_mix >> 10) * 24 + bucket) * 2 + self_sig;
            const int p_corr =
                CORRLUT[p_mix >> 10][bucket][self_sig][p_mix & 1023];
            res.plain += LOGCOST[p_mix][bit];
            res.corr += LOGCOST[p_corr][bit];
            const int lm = wm.bucket(plane);
            if (lm_delta) {
                const int p_lm =
                    DELTA_LUT[(*lm_delta)[cell * 8 + lm] + 128][p_corr];
                res.lm += LOGCOST[std::max(1, std::min(32767, p_lm))][bit];
            }
            if (agg) {
                Agg& a = (*agg)[cell * 8 + lm];
                ++a.n;
                a.ones += bit;
                a.psum += p_corr / 32768.0;
            }
            prob.update(bit, rate);
            second.update(bit, rate);
            sse_prob->update(bit, rate);
            if (icm) {
                isse_prob->update(bit);  // rate 5, as in float probe
                const int64_t err_q12 = (p_mix >> 3) - (bit ? 4096 : 0);
                static const int lr_den = [] {
                    const char* e = getenv("JOINT_LR_DEN");
                    return e ? atoi(e) : 50;
                }();
                iw1[sid] -= (int32_t)(err_q12 * 4 / lr_den);
                iw0[sid] -= (int32_t)(err_q12 * ix_q12 / (1024 * lr_den));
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
    return res;
}

// Pipelines: 0 current, 1 bias, 2 icm, 3 bias+icm. Each yields
// plain/corr/lm; variant bitplane bits = lm if LM on else corr.
struct LeafBits {
    double other = 0;
    PipeResult pipe[4];
    size_t n = 0;
};

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: joint_stack_probe splits.json dumpdir [lm-out-prefix]\n");
        return 2;
    }
    const std::string out_prefix = argc > 3 ? argv[3] : "";
    auto train = load(argv[1], argv[2], "train");
    auto held = load(argv[1], argv[2], "heldout");
    std::printf("train tracks %zu heldout tracks %zu\n", train.size(),
                held.size());
    std::fflush(stdout);

    // Train local-max tables per pipeline (or load cached tables
    // when JOINT_LOAD_LM=1 and the out-prefix files exist).
    std::vector<int> lm_delta[4];
    const char* lm_names[4] = {"lm_curr.txt", "lm_bias.txt", "lm_icm.txt",
                               "lm_bias_icm.txt"};
    const bool load_lm = getenv("JOINT_LOAD_LM") && !out_prefix.empty();
    for (int p = 0; p < 4; ++p) {
        if (load_lm) {
            std::ifstream fh(out_prefix + lm_names[p]);
            int v;
            while (fh >> v) lm_delta[p].push_back(v);
            if ((int)lm_delta[p].size() == kCells * 8) {
                std::fprintf(stderr, "lm table pipeline %d loaded\n", p);
                continue;
            }
            lm_delta[p].clear();
        }
        std::vector<Agg> agg(kCells * 8);
#pragma omp parallel
        {
            std::vector<Agg> local(kCells * 8);
#pragma omp for schedule(dynamic)
            for (size_t ti = 0; ti < train.size(); ++ti)
                for (auto& lf : train[ti].leaves) {
                    if (lf.r.size() < 256) continue;
                    bitplane_pass(p & 1 ? lf.r_bias : lf.r, p & 2, nullptr,
                                  &local);
                }
#pragma omp critical
            for (size_t i = 0; i < agg.size(); ++i) {
                agg[i].n += local[i].n;
                agg[i].ones += local[i].ones;
                agg[i].psum += local[i].psum;
            }
        }
        lm_delta[p] = deltas_from(agg, 100.0);
        std::fprintf(stderr, "lm table pipeline %d trained\n", p);
        std::fflush(stderr);
    }
    if (!out_prefix.empty()) {
        for (int p = 0; p < 4; ++p) {
            FILE* fh = std::fopen((out_prefix + lm_names[p]).c_str(), "w");
            for (int v : lm_delta[p]) std::fprintf(fh, "%d\n", v);
            std::fclose(fh);
        }
    }

    // Variants: (pipeline, use_lm). 0 = current reference.
    struct Var { const char* name; int pipe; bool lm; };
    const Var vars[] = {
        {"current", 0, false},   {"lm", 0, true},
        {"bias", 1, false},      {"bias+lm", 1, true},
        {"icm", 2, false},       {"icm+lm", 2, true},
        {"bias+icm", 3, false},  {"bias+icm+lm", 3, true},
        {"bias+other", 1, false},
    };
    constexpr int kVars = 9;

    for (int split = 0; split < (getenv("JOINT_TRAIN_EVAL") ? 2 : 1); ++split) {
        const auto& tracks = split == 0 ? held : train;
        double cur_total = 0, extra[kVars] = {}, reuse[kVars] = {};
        uint64_t residuals = 0, leaves = 0;
        std::vector<std::array<double, kVars>> per_track_extra(tracks.size());
        std::vector<std::array<double, kVars>> per_track_reuse(tracks.size());
        std::vector<double> per_track_cur(tracks.size(), 0);
        std::vector<uint64_t> per_track_res(tracks.size(), 0);
        std::vector<uint64_t> per_track_leaves(tracks.size(), 0);
#pragma omp parallel for schedule(dynamic)
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            const auto& t = tracks[ti];
            std::array<double, kVars> track_extra{};
            std::array<double, kVars> track_reuse{};
            track_extra.fill(0);
            track_reuse.fill(0);
            double track_cur = 0;
            for (auto& lf : t.leaves) {
                ++per_track_leaves[ti];
                per_track_res[ti] += lf.r.size();
                LeafBits lb;
                lb.other = other_method_bits(lf.r);
                lb.n = lf.r.size();
                for (int p = 0; p < 4; ++p)
                    lb.pipe[p] = bitplane_pass(p & 1 ? lf.r_bias : lf.r,
                                               p & 2, &lm_delta[p], nullptr);
                const bool bp = lb.n >= 256;
                const double plain = lb.pipe[0].plain;
                const double cur = bp ? std::min({lb.other, plain, lb.pipe[0].corr})
                                      : lb.other;
                track_cur += cur;
                for (int v = 0; v < kVars; ++v) {
                    double var_bp =
                        vars[v].lm ? lb.pipe[vars[v].pipe].lm
                                   : lb.pipe[vars[v].pipe].corr;
                    if (v == 8)  // bias + best other method on transformed
                        var_bp = std::min(var_bp,
                                          other_method_bits(lf.r_bias));
                    const double e = bp ? std::min(cur, var_bp + 1.0) : cur;
                    const double ru =
                        bp ? std::min({lb.other, plain, var_bp}) : lb.other;
                    track_extra[v] += e;
                    track_reuse[v] += ru;
                }
            }
            per_track_extra[ti] = track_extra;
            per_track_reuse[ti] = track_reuse;
            per_track_cur[ti] = track_cur;
            std::fprintf(stderr, "%s %s done\n",
                         split == 0 ? "heldout" : "train", t.name.c_str());
            std::fflush(stderr);
        }
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            cur_total += per_track_cur[ti];
            residuals += per_track_res[ti];
            leaves += per_track_leaves[ti];
            for (int v = 0; v < kVars; ++v) {
                extra[v] += per_track_extra[ti][v];
                reuse[v] += per_track_reuse[ti][v];
            }
        }
        std::printf("\n== %s: tracks %zu leaves %llu residuals %llu\n",
                    split == 0 ? "HELD-OUT" : "TRAIN (lm in-sample)",
                    tracks.size(), (unsigned long long)leaves,
                    (unsigned long long)residuals);
        std::printf("current %.1f bits %.4f bpr\n", cur_total,
                    cur_total / (double)residuals);
        for (int v = 1; v < kVars; ++v) {
            int wins = 0, losses = 0;
            for (size_t t = 0; t < tracks.size(); ++t) {
                if (per_track_extra[t][v] < per_track_cur[t] - 0.5) ++wins;
                else if (per_track_extra[t][v] > per_track_cur[t] + 0.5) ++losses;
            }
            std::printf("%-12s extra-flag %+.3f%%  flag-reuse %+.3f%%  "
                        "tracks win/loss %d/%d\n",
                        vars[v].name, (extra[v] / cur_total - 1) * 100,
                        (reuse[v] / cur_total - 1) * 100, wins, losses);
        }
        if (split == 0) {
            std::printf("\nper-track held-out extra-flag %% (lm, bias, icm, "
                        "bias+icm+lm):\n");
            for (size_t t = 0; t < tracks.size(); ++t) {
                auto pct = [&](int v) {
                    return (per_track_extra[t][v] / per_track_cur[t] - 1) * 100;
                };
                std::printf("%-55s %+.3f %+.3f %+.3f %+.3f\n",
                            tracks[t].name.c_str(), pct(1), pct(2), pct(4),
                            pct(7));
            }
        }
    }
    return 0;
}
