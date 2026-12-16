// ICM/ISSE bit-history context probe (offline, exact ideal bits).
//
// Original clean-room adaptation of the published ICM/ISSE idea
// (context -> bounded bit-count/history state -> shared adapted
// probability table; ISSE: state selects two logit-mixer weights).
// No PAQ/ZPAQ code copied; state design below is ours.
//
// Replicates the current method-3 bitplane coder exactly (integer
// adaptation, mix (2*ctx+ctx2+sse)/4, learned correction table with
// per-leaf flag min) on chosen-leaf coded residuals from
// --dump-residuals JSONL files, and trials indirect-context
// variants in its place / alongside it.
//
// Admission: per leaf min(current chosen-method bits, variant
// bitplane bits + 1 flag bit) vs current chosen bits. Headers:
// method3 = 25 bits both sides; Rice/partitioned exact; method1
// ideal + 19. Ideal bits = -log2(p_q15/32768).
//
// Build: g++ -O3 -std=c++20 -I core/include \
//          tools/icm_isse_probe.cpp -o /tmp/icm_isse_probe
// Usage: icm_isse_probe <splits.json> <dumpdir> <train|heldout|all>
//        [variant...]   (splits.json from tools/corpus_splits.py)
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "flitzsound/correction_table.hpp"

namespace fs = std::filesystem;
using flitzsound::detail::kCorrectionDeltaQ;
using flitzsound::detail::kCorrectionExpQ16;

struct Leaf {
    int method = -1;
    std::vector<int64_t> r;
    std::vector<uint64_t> z;
    int max_plane = 0;
};
struct Track {
    std::string name;
    std::vector<Leaf> leaves;
};

static std::vector<Track> load(const std::string& splits_path,
                               const std::string& dir,
                               const std::string& split) {
    std::ifstream sf(splits_path);
    std::string sj((std::istreambuf_iterator<char>(sf)),
                   std::istreambuf_iterator<char>());
    std::map<std::string, std::string> split_of;  // base name -> split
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
        if (it == split_of.end()) continue;
        if (split != "all" && it->second != split) continue;
        Track tr;
        tr.name = base;
        std::ifstream in(e.path());
        std::string line;
        while (std::getline(in, line)) {
            if (line.find("\"type\":\"leaf\"") == std::string::npos) continue;
            Leaf lf;
            size_t mp = line.find("\"entropy_method\":");
            lf.method = mp == std::string::npos
                            ? -1
                            : (int)strtoll(line.c_str() + mp + 17, nullptr, 10);
            size_t p = line.find("\"coded_residuals\":[");
            if (p == std::string::npos) continue;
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
            lf.z.resize(lf.r.size());
            uint64_t mz = 0;
            for (size_t i = 0; i < lf.r.size(); ++i) {
                int64_t v = lf.r[i];
                lf.z[i] = v >= 0 ? (uint64_t)v * 2 : (uint64_t)(-v) * 2 - 1;
                mz = std::max(mz, lf.z[i]);
            }
            lf.max_plane = mz ? 63 - __builtin_clzll(mz) : 0;
            tr.leaves.push_back(std::move(lf));
        }
        if (!tr.leaves.empty()) tracks.push_back(std::move(tr));
    }
    std::sort(tracks.begin(), tracks.end(),
              [](const Track& a, const Track& b) { return a.name < b.name; });
    return tracks;
}

// ---- exact other-method bits -------------------------------------------
static uint64_t mapped_of(int64_t v) {
    return v >= 0 ? (uint64_t)v * 2 : (uint64_t)(-v) * 2 - 1;
}
static uint64_t best_rice_bits(const int64_t* r, size_t n) {
    if (!n) return 0;
    double mean = 0;
    for (size_t i = 0; i < n; ++i) mean += std::fabs((double)r[i]);
    mean /= (double)n;
    int k = mean > 0.5 ? (int)std::floor(std::log2(mean)) : 0;
    k = std::max(0, std::min(30, k));
    uint64_t bb = UINT64_MAX;
    for (int cand = k - 1; cand <= k + 1; ++cand) {
        if (cand < 0 || cand > 30) continue;
        uint64_t bits = 0;
        for (size_t i = 0; i < n; ++i)
            bits += (mapped_of(r[i]) >> cand) + 1 + (uint64_t)cand;
        bb = std::min(bb, bits);
    }
    return bb;
}
static double rice_bits(const Leaf& lf) {
    return 7.0 + (double)best_rice_bits(lf.r.data(), lf.r.size());
}
static double partitioned_bits(const Leaf& lf) {
    size_t n = lf.r.size();
    double best = 1e100;
    for (int order = 1; order <= 6; ++order) {
        size_t parts = 1ull << order;
        if (n / parts < 32) break;
        size_t plen = n / parts;
        uint64_t bits = 2 + 3 + parts * 5;
        for (size_t p = 0; p < parts; ++p) {
            size_t begin = p * plen;
            size_t end = p + 1 == parts ? n : begin + plen;
            bits += best_rice_bits(lf.r.data() + begin, end - begin);
        }
        best = std::min(best, (double)bits);
    }
    return best;
}
struct Prob {
    uint32_t p1 = 16384;
    void update(int bit, int shift = 5) {
        if (bit) {
            p1 += (32768 - p1) >> shift;
            if (p1 > 32767) p1 = 32767;
        } else {
            p1 -= p1 >> shift;
            if (!p1) p1 = 1;
        }
    }
};
static double LOGCOST[32768][2];
static uint16_t CORRLUT[32][24][2][1024];
static int corrected_p(int p_mix, int bucket, int self_sig) {
    int dq = kCorrectionDeltaQ[p_mix >> 10][bucket][self_sig];
    if (!dq || !p_mix) return p_mix;
    uint64_t factor = kCorrectionExpQ16[dq + 127];
    uint64_t num = (uint64_t)p_mix * factor;
    uint64_t p = (num * 32768) / (num + (uint64_t)(32768 - p_mix) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, p));
}
static bool init_luts() {
    for (int p = 1; p < 32768; ++p) {
        double q = p / 32768.0;
        LOGCOST[p][1] = -std::log2(q);
        LOGCOST[p][0] = -std::log2(1.0 - q);
    }
    for (int pb = 0; pb < 32; ++pb)
        for (int b = 0; b < 24; ++b)
            for (int sig = 0; sig < 2; ++sig)
                for (int off = 0; off < 1024; ++off)
                    CORRLUT[pb][b][sig][off] =
                        (uint16_t)corrected_p(pb * 1024 + off, b, sig);
    return true;
}
static double arith_bits(const Leaf& lf) {
    Prob zero[28], sign[28], lenb[28][12], suffix[16];
    int64_t ema = 256;
    double bits = 19.0;
    auto cost = [&](uint32_t p, int bit) { bits += LOGCOST[p][bit]; };
    for (int64_t r : lf.r) {
        uint64_t v = (uint64_t)(ema >> 8) + 1;
        int b = std::min(27, 63 - __builtin_clzll(v));
        int is_zero = r == 0;
        cost(zero[b].p1, is_zero);
        zero[b].update(is_zero);
        if (!is_zero) {
            int sb = r < 0;
            cost(sign[b].p1, sb);
            sign[b].update(sb);
            uint64_t code = (uint64_t)(r >= 0 ? r : -r);
            int length = 63 - __builtin_clzll(code);
            for (int i = 0; i < length; ++i) {
                Prob& c = lenb[b][std::min(i, 11)];
                cost(c.p1, 0);
                c.update(0);
            }
            Prob& c = lenb[b][std::min(length, 11)];
            cost(c.p1, 1);
            c.update(1);
            for (int i = length - 1; i >= 0; --i) {
                int bit = (int)((code >> i) & 1);
                Prob& s2 = suffix[std::min(i, 15)];
                cost(s2.p1, bit);
                s2.update(bit);
            }
        }
        uint64_t mag = r >= 0 ? (uint64_t)r : (uint64_t)(-(r + 1)) + 1;
        if (mag > (1ull << 54)) mag = 1ull << 54;
        ema += ((int64_t)(mag << 8) - ema) >> 5;
        if (ema < 0) ema = 0;
    }
    return bits;
}

// ---- bitplane variants --------------------------------------------------
// mode: 0 current
//  1 ICM count-state (fixed count formula) replaces primary ctx
//  2 same, replaces ctx+ctx2    3 same, replaces ctx2 only
//  4 bit-history shared adapted table replaces primary (opt ctx2)
//  5 ISSE-table: SSE keyed also by primary-context bit history
//  6 extra ICM model added to mix with weight
//  7 adaptation-rate control (weight = rate shift)
//  8 ICM proper: count-state -> shared adapted table (opt ctx2)
//  9 ISSE-logit: count-state selects 2 logit weights on p_mix
// 10 ISSE-logit with bit-history state
struct Variant {
    const char* name;
    int mode;
    int cap;            // count cap / history bits
    double alpha;       // count prior / ISSE lr / warm-init flag (mode 8)
    int plane_classes;  // shared-table plane classes: 24, 8 or 1
    int weight;         // extra-model weight / rate shift
    int apply_ctx2;
};
struct CountState {
    uint16_t c0 = 0, c1 = 0;
};

// Returns min(corrected, uncorrected) ideal bits incl. header.
static double bitplane_bits(const Leaf& lf, const Variant& v) {
    static bool once = init_luts();
    (void)once;
    const size_t n = lf.z.size();
    const int pc = v.plane_classes ? v.plane_classes : 24;
    Prob ctx[24][8], ctx2[24][8], sse[24][16];
    for (int b = 0; b < 24; ++b)
        for (int pb = 0; pb < 16; ++pb)
            sse[b][pb].p1 = (uint32_t)(pb * 2048 + 1024);
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    uint16_t hist_ctx[24][8] = {}, hist_ctx2[24][8] = {};
    uint8_t last_ctx[24][8] = {}, last_ctx2[24][8] = {};
    const int hmask = v.cap >= 16 ? 0xFFFF : ((1 << std::max(1, v.cap)) - 1);
    const int hstates = (v.mode == 11 || v.mode == 18 || v.mode >= 22) ? 8 : 1 << std::min(10, std::max(1, v.cap));
    std::vector<Prob> shared((size_t)pc * std::max(hstates, 1024)), shared2((size_t)pc * std::max(hstates, 1024));
    std::vector<Prob> isse;
    if (v.mode == 5 || v.mode == 11 || v.mode == 18 || v.mode >= 22) {
        isse.assign((size_t)24 * 16 * hstates, Prob());
        for (int b = 0; b < 24; ++b)
            for (int pb = 0; pb < 16; ++pb)
                for (int h = 0; h < hstates; ++h)
                    isse[((size_t)b * 16 + pb) * hstates + h].p1 =
                        (uint32_t)(pb * 2048 + 1024);
    }
    std::vector<Prob> icm_table, icm_table2;
    if (v.mode == 8 || v.mode == 14 || v.mode == 15) {
        icm_table.assign((size_t)pc * 512, Prob());
        icm_table2.assign((size_t)pc * 512, Prob());
        if (v.alpha > 0) {  // warm init from count formula
            for (int c0 = 0; c0 < 16; ++c0)
                for (int c1 = 0; c1 < 16; ++c1)
                    for (int last = 0; last < 2; ++last) {
                        double p = (c1 + 0.5) / (c0 + c1 + 1.0);
                        int q = std::max(1, std::min(32767,
                            (int)std::lround(p * 32768.0)));
                        for (int c = 0; c < pc; ++c) {
                            icm_table[(size_t)c * 512 + (c0 * 16 + c1) * 2 + last].p1 = q;
                            icm_table2[(size_t)c * 512 + (c0 * 16 + c1) * 2 + last].p1 = q;
                        }
                    }
        }
    }
    std::vector<float> isse_w;
    if (v.mode >= 9) {
        isse_w.assign((size_t)pc * 512 * 2 * (v.mode == 13 ? 2 : 1), 0.0f);
        for (size_t i = 0; i < (size_t)pc * 512 * (v.mode == 13 ? 2 : 1); ++i) isse_w[i * 2] = 1.0f;
    }
    auto count_prob = [&](const CountState& s) {
        double p = (s.c1 + v.alpha) / (s.c0 + s.c1 + 2 * v.alpha);
        return std::max(1, std::min(32767, (int)std::lround(p * 32768.0)));
    };
    auto count_update = [&](CountState& s, int bit) {
        if (bit) { if (s.c1 < 60000) ++s.c1; }
        else { if (s.c0 < 60000) ++s.c0; }
        if (s.c0 + s.c1 > v.cap) { s.c0 >>= 1; s.c1 >>= 1; }
    };
    auto state_id = [](const CountState& s, int last) {
        return (std::min<int>(s.c0, 15) * 16 + std::min<int>(s.c1, 15)) * 2 + last;
    };
    std::vector<uint8_t> sig(n, 0);
    double bits_corr = 25.0, bits_uncorr = 25.0;
    for (int plane = lf.max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        const int pclass = pc == 24 ? bucket : (pc == 8 ? bucket / 3 : 0);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < n; ++i) {
            const int bit = (int)((lf.z[i] >> plane) & 1);
            const int self_sig = sig[i];
            const int next_sig = i + 1 < n ? sig[i + 1] : 0;
            const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            const uint64_t higher = prev_z >> (plane + 1);
            int pmb = higher ? 64 - __builtin_clzll(higher) : 0;
            if (pmb > 7) pmb = 7;
            Prob& prob = ctx[bucket][cidx];
            Prob& second = ctx2[bucket][pmb];
            Prob* sse_prob = &sse[bucket][std::min(15, (int)(prob.p1 >> 11))];
            int p_ctx = (int)prob.p1, p_ctx2 = (int)second.p1;
            int p_sse = (int)sse_prob->p1;
            Prob* isse_prob = nullptr;
            int extra_p = -1;
            switch (v.mode) {
                case 1: p_ctx = count_prob(cs_ctx[bucket][cidx]); break;
                case 2:
                    p_ctx = count_prob(cs_ctx[bucket][cidx]);
                    p_ctx2 = count_prob(cs_ctx2[bucket][pmb]);
                    break;
                case 3: p_ctx2 = count_prob(cs_ctx2[bucket][pmb]); break;
                case 4:
                    p_ctx = (int)shared[(size_t)pclass * hstates +
                                        (hist_ctx[bucket][cidx] & hmask)].p1;
                    if (v.apply_ctx2)
                        p_ctx2 = (int)shared2[(size_t)pclass * hstates +
                                              (hist_ctx2[bucket][pmb] & hmask)].p1;
                    break;
                case 5: {
                    int pb = std::min(15, (int)(prob.p1 >> 11));
                    isse_prob = &isse[((size_t)bucket * 16 + pb) * hstates +
                                      (hist_ctx[bucket][cidx] & (hstates - 1))];
                    p_sse = (int)isse_prob->p1;
                    break;
                }
                case 19:
                case 6:
                    extra_p = v.apply_ctx2
                        ? (int)shared[(size_t)pclass * hstates +
                                      (hist_ctx[bucket][cidx] & hmask)].p1
                        : count_prob(cs_ctx[bucket][cidx]);
                    break;
                case 8: {
                    int sid = state_id(cs_ctx[bucket][cidx], last_ctx[bucket][cidx]);
                    p_ctx = (int)icm_table[(size_t)pclass * 512 + sid].p1;
                    if (v.apply_ctx2) {
                        int sid2 = state_id(cs_ctx2[bucket][pmb], last_ctx2[bucket][pmb]);
                        p_ctx2 = (int)icm_table2[(size_t)pclass * 512 + sid2].p1;
                    }
                    break;
                }
                case 20:
                case 21:
                    p_ctx = count_prob(cs_ctx[bucket][cidx]);
                    if (v.mode == 21) p_ctx2 = count_prob(cs_ctx2[bucket][pmb]);
                    break;
                case 24:
                    extra_p = (int)shared[(size_t)pclass * 64 +
                                          (hist_ctx[bucket][cidx] & 63)].p1;
                    p_ctx = count_prob(cs_ctx[bucket][cidx]);
                    [[fallthrough]];
                case 23:
                    p_ctx = count_prob(cs_ctx[bucket][cidx]);
                    p_ctx2 = count_prob(cs_ctx2[bucket][pmb]);
                    [[fallthrough]];
                case 22:
                    if (v.mode == 22) p_ctx = count_prob(cs_ctx[bucket][cidx]);
                    [[fallthrough]];
                case 18:
                case 11: {
                    int pb = std::min(15, (int)(prob.p1 >> 11));
                    isse_prob = &isse[((size_t)bucket * 16 + pb) * hstates +
                                      (hist_ctx[bucket][cidx] & (hstates - 1))];
                    p_sse = (int)isse_prob->p1;
                    break;
                }
                case 14: {
                    int sid = state_id(cs_ctx[bucket][cidx], last_ctx[bucket][cidx]);
                    extra_p = (int)icm_table[(size_t)pclass * 512 + sid].p1;
                    break;
                }
                case 15: {
                    int sid = state_id(cs_ctx[bucket][cidx], last_ctx[bucket][cidx]);
                    p_ctx = (int)icm_table[(size_t)pclass * 512 + sid].p1;
                    int sid2 = state_id(cs_ctx2[bucket][pmb], last_ctx2[bucket][pmb]);
                    p_ctx2 = (int)icm_table2[(size_t)pclass * 512 + sid2].p1;
                    break;
                }
                default: break;
            }
            int ew = v.mode == 24 ? 2 : v.weight;
            int p_mix = extra_p >= 0
                ? (2 * p_ctx + p_ctx2 + p_sse + ew * extra_p) / (4 + ew)
                : (2 * p_ctx + p_ctx2 + p_sse) >> 2;
            float* iw = nullptr; float* iw2 = nullptr;
            double ix = 0, iout = 0.5, ix2 = 0;
            if (v.mode >= 9 && v.mode != 17) {
                p_mix = std::max(1, std::min(32767, p_mix));
                int sid = v.mode == 10
                    ? (hist_ctx[bucket][cidx] & 511)
                    : v.mode == 12
                    ? state_id(cs_ctx2[bucket][pmb], last_ctx2[bucket][pmb])
                    : state_id(cs_ctx[bucket][cidx], last_ctx[bucket][cidx]);
                iw = &isse_w[((size_t)pclass * 512 + sid) * 2];
                ix = std::log((double)p_mix / (32768.0 - p_mix));
                iout = 1.0 / (1.0 + std::exp(-(iw[0] * ix + iw[1])));
                p_mix = std::max(1, std::min(32767,
                                             (int)std::lround(iout * 32768.0)));
                if (v.mode == 13) {
                    int sid2 = state_id(cs_ctx2[bucket][pmb], last_ctx2[bucket][pmb]);
                    iw2 = &isse_w[((size_t)pc * 512 + (size_t)pclass * 512 + sid2) * 2];
                    ix2 = std::log(iout / (1.0 - iout));
                    iout = 1.0 / (1.0 + std::exp(-(iw2[0] * ix2 + iw2[1])));
                    p_mix = std::max(1, std::min(32767,
                                                 (int)std::lround(iout * 32768.0)));
                }
            }
            p_mix = std::max(1, std::min(32767, p_mix));
            bits_uncorr += LOGCOST[p_mix][bit];
            bits_corr += LOGCOST[CORRLUT[p_mix >> 10][bucket][self_sig]
                                        [p_mix & 1023]][bit];
            const int rate = v.mode == 19 ? 6
                             : (v.mode == 7 || v.mode >= 16) ? v.weight : 5;
            const int which = v.mode == 17 ? v.apply_ctx2 : 0;
            prob.update(bit, which == 2 ? 5 : rate);
            second.update(bit, which == 1 || which == 2 ? 5 : rate);
            sse_prob->update(bit, which == 1 || which == 3 ? 5 : rate);
            if (isse_prob) isse_prob->update(bit);
            if (v.mode == 24) {
                shared[(size_t)pclass * 64 + (hist_ctx[bucket][cidx] & 63)].update(bit);
            }
            if (v.mode == 4 || ((v.mode == 6 || v.mode == 19) && v.apply_ctx2)) {
                shared[(size_t)pclass * hstates +
                       (hist_ctx[bucket][cidx] & hmask)].update(bit);
                if (v.apply_ctx2)
                    shared2[(size_t)pclass * hstates +
                            (hist_ctx2[bucket][pmb] & hmask)].update(bit);
            }
            if (v.mode == 8 || v.mode == 14 || v.mode == 15) {
                int sid = state_id(cs_ctx[bucket][cidx], last_ctx[bucket][cidx]);
                icm_table[(size_t)pclass * 512 + sid].update(bit);
                if (v.apply_ctx2) {
                    int sid2 = state_id(cs_ctx2[bucket][pmb], last_ctx2[bucket][pmb]);
                    icm_table2[(size_t)pclass * 512 + sid2].update(bit);
                }
            }
            if (iw) {
                double err = iout - bit;
                double lr = v.mode >= 20 ? 0.01 : v.alpha;
                iw[0] -= (float)(lr * err * ix);
                iw[1] -= (float)(lr * err);
                if (iw2) {
                    iw2[0] -= (float)(v.alpha * err * ix2);
                    iw2[1] -= (float)(v.alpha * err);
                }
            }
            count_update(cs_ctx[bucket][cidx], bit);
            count_update(cs_ctx2[bucket][pmb], bit);
            last_ctx[bucket][cidx] = (uint8_t)bit;
            last_ctx2[bucket][pmb] = (uint8_t)bit;
            hist_ctx[bucket][cidx] =
                (uint16_t)(((hist_ctx[bucket][cidx] << 1) | bit) & 0xFFFF);
            hist_ctx2[bucket][pmb] =
                (uint16_t)(((hist_ctx2[bucket][pmb] << 1) | bit) & 0xFFFF);
            if (bit) sig[i] = 1;
            prev_sig = sig[i];
            prev_z = lf.z[i];
        }
    }
    return std::min(bits_corr, bits_uncorr);
}

static double current_leaf_bits(const Leaf& lf, double bp_current) {
    switch (lf.method) {
        case 3: return bp_current;
        case 0: return rice_bits(lf);
        case 2: return partitioned_bits(lf);
        case 1: return arith_bits(lf);
        default: return bp_current;
    }
}

int main(int argc, char** argv) {
    if (argc < 4) {
        fprintf(stderr, "usage: icm_isse_probe splits.json dumpdir split [variant...]\n");
        return 2;
    }
    auto tracks = load(argv[1], argv[2], argv[3]);
    if (const char* st = getenv("ICM_STRIDE")) {
        int stride = atoi(st);
        int offset = getenv("ICM_OFFSET") ? atoi(getenv("ICM_OFFSET")) : 0;
        std::vector<Track> sub;
        for (size_t i = 0; i < tracks.size(); ++i)
            if ((int)(i % stride) == offset % stride)
                sub.push_back(std::move(tracks[i]));
        tracks = std::move(sub);
    }
    std::vector<Variant> variants = {
        {"current", 0, 0, 0, 24, 0, 0},
        {"icm_cnt16_a.5", 1, 16, 0.5, 24, 0, 0},
        {"icm_cnt32_a.5", 1, 32, 0.5, 24, 0, 0},
        {"icm_cnt64_a.5", 1, 64, 0.5, 24, 0, 0},
        {"icm_cnt32_a1", 1, 32, 1.0, 24, 0, 0},
        {"icm_cnt32_a.25", 1, 32, 0.25, 24, 0, 0},
        {"icm_cnt_both32", 2, 32, 0.5, 24, 0, 0},
        {"icm_cnt_ctx2_32", 3, 32, 0.5, 24, 0, 0},
        {"icm_hist4_pc24", 4, 4, 0, 24, 0, 0},
        {"icm_hist6_pc24", 4, 6, 0, 24, 0, 0},
        {"icm_hist8_pc24", 4, 8, 0, 24, 0, 0},
        {"icm_hist6_pc8", 4, 6, 0, 8, 0, 0},
        {"icm_hist6_pc1", 4, 6, 0, 1, 0, 0},
        {"icm_hist6_both", 4, 6, 0, 24, 0, 1},
        {"isse_hist2", 5, 2, 0, 24, 0, 0},
        {"isse_hist3", 5, 3, 0, 24, 0, 0},
        {"isse_hist4", 5, 4, 0, 24, 0, 0},
        {"extra_cnt32_w1", 6, 32, 0.5, 24, 1, 0},
        {"extra_cnt32_w2", 6, 32, 0.5, 24, 2, 0},
        {"extra_cnt32_w4", 6, 32, 0.5, 24, 4, 0},
        {"extra_hist6_w2", 6, 6, 0, 24, 2, 1},
        {"extra_hist6_w4", 6, 6, 0, 24, 4, 1},
        {"icm_state_pc24", 8, 32, 1.0, 24, 0, 0},
        {"icm_state_pc8", 8, 32, 1.0, 8, 0, 0},
        {"icm_state_pc1", 8, 32, 1.0, 1, 0, 0},
        {"icm_state_flat", 8, 32, 0.0, 24, 0, 0},
        {"icm_state_both", 8, 32, 1.0, 24, 0, 1},
        {"icm_state_cap16", 8, 16, 1.0, 24, 0, 0},
        {"isse_logit_lr.01", 9, 32, 0.01, 24, 0, 0},
        {"isse_logit_lr.03", 9, 32, 0.03, 24, 0, 0},
        {"isse_logit_lr.1", 9, 32, 0.1, 24, 0, 0},
        {"isse_logit_pc8", 9, 32, 0.03, 8, 0, 0},
        {"isse_hist9_lr.03", 10, 9, 0.03, 24, 0, 0},
        {"isse_logit_lr.003", 9, 32, 0.003, 24, 0, 0},
        {"isse_logit_lr.005", 9, 32, 0.005, 24, 0, 0},
        {"isse_logit_pc1", 9, 32, 0.01, 1, 0, 0},
        {"combo_isse_table_logit", 11, 32, 0.01, 24, 0, 0},
        {"isse_logit_ctx2state", 12, 32, 0.01, 24, 0, 0},
        {"isse_logit_2stage", 13, 32, 0.01, 24, 0, 0},
        {"combo_extra_icmstate_w2_logit", 14, 32, 0.01, 24, 2, 0},
        {"combo_icmstate_both_logit", 15, 32, 0.01, 24, 0, 0},
        {"icm_cnt128_a.1", 1, 128, 0.1, 24, 0, 0},
        {"icm_cnt256_a.05", 1, 256, 0.05, 24, 0, 0},
        {"rate7", 7, 0, 0, 24, 7, 0},
        {"rate6_ctxonly", 17, 0, 0, 24, 6, 1},
        {"rate6_sseonly", 17, 0, 0, 24, 6, 2},
        {"rate6_ctxctx2", 17, 0, 0, 24, 6, 3},
        {"rate7_ctxonly", 17, 0, 0, 24, 7, 1},
        {"combo_rate6_isse_logit", 16, 32, 0.01, 24, 6, 0},
        {"combo_rate6_isse_hist9", 16, 32, 0.03, 24, 6, 0},
        {"combo_rate6_isse_pc1", 16, 32, 0.01, 1, 6, 0},
        {"combo_rate6_isse_pc8", 16, 32, 0.01, 8, 6, 0},
        {"combo_rate6_isse_lr.005", 16, 32, 0.005, 24, 6, 0},
        {"combo_rate6_isse_lr.02", 16, 32, 0.02, 24, 6, 0},
        {"combo_rate7_isse_logit", 16, 32, 0.01, 24, 7, 0},
        {"combo_rate6_isse_cap16", 16, 16, 0.01, 24, 6, 0},
        {"combo_rate6_isse_cap64", 16, 64, 0.01, 24, 6, 0},
        {"combo_rate6_isse_table_logit", 18, 32, 0.01, 24, 6, 0},
        {"combo_rate6_extra_hist_isse", 19, 6, 0.01, 24, 2, 1},
        {"icm_cnt512_a.02", 1, 512, 0.02, 24, 0, 0},
        {"icm_cnt1024_a.01", 1, 1024, 0.01, 24, 0, 0},
        {"icm_cnt256_both", 2, 256, 0.05, 24, 0, 0},
        {"stack_cnt256_rate6_isse_pc1", 20, 256, 0.05, 1, 6, 0},
        {"stack_cnt256both_rate6_isse_pc1", 21, 256, 0.05, 1, 6, 0},
        {"stack_cnt256_table_isse_rate6", 22, 256, 0.05, 1, 6, 0},
        {"stack_cnt128_rate6_isse_pc1", 20, 128, 0.1, 1, 6, 0},
        {"stack_cnt128both_rate6_isse_pc1", 21, 128, 0.1, 1, 6, 0},
        {"stack_cnt256both_rate6_isse_pc24", 21, 256, 0.05, 24, 6, 0},
        {"stack_cnt256both_a.1_rate6_isse", 21, 256, 0.1, 1, 6, 0},
        {"stack_cnt256both_a.02_rate6_isse", 21, 256, 0.02, 1, 6, 0},
        {"stack_cnt512both_rate6_isse", 21, 512, 0.02, 1, 6, 0},
        {"combo_rate6_isse_cap64_pc1", 16, 64, 0.01, 1, 6, 0},
        {"combo_rate6_isse_cap96", 16, 96, 0.01, 24, 6, 0},
        {"combo_rate6_isse_cap128", 16, 128, 0.01, 24, 6, 0},
        {"stack_cnt256both_table_isse_rate6", 23, 256, 0.05, 1, 6, 0},
        {"stack_cnt128_table_isse_rate6", 22, 128, 0.1, 1, 6, 0},
        {"stack_cnt256_table_isse_pc24", 22, 256, 0.05, 24, 6, 0},
        {"stack_cnt256_table_isse_a.1", 22, 256, 0.1, 1, 6, 0},
        {"stack_cnt512_table_isse_rate6", 22, 512, 0.02, 1, 6, 0},
        {"stack_plus_extra_hist", 24, 256, 0.05, 24, 6, 0},
        {"rate4", 7, 0, 0, 24, 4, 0},
        {"rate6", 7, 0, 0, 24, 6, 0},
        {"rate3", 7, 0, 0, 24, 3, 0},
    };
    std::vector<Variant> run;
    if (argc > 4) {
        for (int i = 4; i < argc; ++i)
            for (auto& v : variants)
                if (!strcmp(v.name, argv[i])) run.push_back(v);
    } else {
        run = variants;
    }
    if (run.empty() || strcmp(run[0].name, "current"))
        run.insert(run.begin(), variants[0]);

    size_t leaves = 0, residuals = 0;
    for (auto& t : tracks)
        for (auto& lf : t.leaves) { ++leaves; residuals += lf.r.size(); }
    printf("split=%s tracks=%zu leaves=%zu residuals=%zu\n", argv[3],
           tracks.size(), leaves, residuals);
    fflush(stdout);

    std::vector<std::vector<double>> cur_leaf(tracks.size());
    double cur_total = 0, cur_bp_m3 = 0;
    size_t m3_leaves = 0;
    for (size_t t = 0; t < tracks.size(); ++t)
        for (auto& lf : tracks[t].leaves) {
            double bp = bitplane_bits(lf, variants[0]);
            double cl = current_leaf_bits(lf, bp);
            cur_leaf[t].push_back(cl);
            cur_total += cl;
            if (lf.method == 3) { cur_bp_m3 += bp; ++m3_leaves; }
        }
    printf("current: %.1f bits (%.4f bpr), m3 leaves %zu\n", cur_total,
           residuals ? cur_total / (double)residuals : 0.0, m3_leaves);
    fflush(stdout);

    for (size_t vi = 1; vi < run.size(); ++vi) {
        const Variant& v = run[vi];
        double adm = 0, var_bp_m3 = 0;
        int wins = 0, losses = 0;
        for (size_t t = 0; t < tracks.size(); ++t) {
            double track_adm = 0, track_cur = 0;
            for (size_t li = 0; li < tracks[t].leaves.size(); ++li) {
                const Leaf& lf = tracks[t].leaves[li];
                double vb = bitplane_bits(lf, v) + 1.0;  // flag bit
                double a = std::min(cur_leaf[t][li], vb);
                adm += a;
                track_adm += a;
                track_cur += cur_leaf[t][li];
                if (lf.method == 3) var_bp_m3 += vb - 1.0;
            }
            if (track_adm < track_cur - 0.5) ++wins;
            else if (track_adm > track_cur + 0.5) ++losses;
        }
        printf("%-18s admitted %+.3f%%  m3-only %+.3f%%  tracks win/loss %d/%d\n",
               v.name, (adm / cur_total - 1) * 100,
               cur_bp_m3 ? (var_bp_m3 / cur_bp_m3 - 1) * 100 : 0.0,
               wins, losses);
        fflush(stdout);
    }
    return 0;
}
