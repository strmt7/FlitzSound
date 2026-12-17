// NLMS / sign-sign adaptation quantization + warm-start audit.
//
// Replays the shipped cascade (stage1 NLMS, optional stage2 NLMS,
// optional sign-sign) from primary_residuals in the frozen effort-5
// dumps, with one quantization/rate knob changed, and scores the
// resulting coded residuals with exact entropy admission (Rice /
// partitioned / arithmetic / bitplane modes 0+1; mode 2 excluded
// because stream-0 cross residuals would also change). Population:
// leaves with NLMS enabled, first 16384 residuals of each leaf
// (adaptation transient is where rate/warm-start matters most;
// prefix population is stated with every result). Baseline replay
// must reproduce shipped coded_residuals exactly on the prefix --
// checked and reported; if it does not, results are void.
//
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/adapt_nlms_probe.cpp -o /tmp/adapt_nlms_probe
// Usage: adapt_nlms_probe <splits.json> <dumpdir> <train|heldout> cfg...
//   cfg = name:key=value,...  keys: delta_round(0 trunc,1 round,2 floor)
//     factor_q(12|16) e_round(0 floor,1 round) e_clamp energy_reg
//     mu_scale_q8(256=1.0) clamp_scale_q8 xshift_thresh warm(0|1)
//     ss_step_scale_q8
#include "flitzsound/correction_table.hpp"
#include "flitzsound/cross_localmax_table.hpp"
#include "flitzsound/enhanced_tables.hpp"
#include "flitzsound/range_coder.hpp"

#include <algorithm>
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
using flitzsound::BinaryRangeEncoder;
namespace {
size_t kPrefix = 16384;  // ADAPT_NLMS_PREFIX overrides (whole-leaf check)

struct Cfg {
    int delta_round = 0, factor_q = 12, e_round = 0, e_clamp = 65536;
    int energy_reg = 4096, mu_scale_q8 = 256, clamp_scale_q8 = 256;
    int xshift_thresh = 4096, warm = 0, ss_step_scale_q8 = 256;
};
Cfg parse_cfg(const std::string& spec, std::string& name) {
    Cfg c;
    size_t colon = spec.find(':');
    name = spec.substr(0, colon);
    if (colon == std::string::npos) return c;
    std::string rest = spec.substr(colon + 1);
    size_t i = 0;
    while (i < rest.size()) {
        size_t comma = rest.find(',', i);
        std::string kv = rest.substr(i, comma - i);
        size_t eq = kv.find('=');
        std::string k = kv.substr(0, eq);
        int v = std::stoi(kv.substr(eq + 1));
        auto set = [&](const char* n, int& f) { if (k == n) f = v; };
        set("delta_round", c.delta_round); set("factor_q", c.factor_q);
        set("e_round", c.e_round); set("e_clamp", c.e_clamp);
        set("energy_reg", c.energy_reg);
        set("mu_scale_q8", c.mu_scale_q8);
        set("clamp_scale_q8", c.clamp_scale_q8);
        set("xshift_thresh", c.xshift_thresh); set("warm", c.warm);
        set("ss_step_scale_q8", c.ss_step_scale_q8);
        if (comma == std::string::npos) break;
        i = comma + 1;
    }
    return c;
}

struct Leaf {
    std::vector<int64_t> primary, coded;
    int stream = 0;
    int order = 0, mu = 0, order2 = 0, mu2 = 0, ss_order = 0, ss_step = 0;
    bool en = false, en2 = false, ss = false;
    int64_t base_adm = 0;
};
struct Track { std::string name; std::vector<Leaf> leaves; };

int64_t parse_int_after(const std::string& s, const char* key, size_t from = 0) {
    size_t p = s.find(key, from);
    if (p == std::string::npos) return 0;
    p += strlen(key);
    bool neg = false;
    if (p < s.size() && s[p] == '-') { neg = true; ++p; }
    int64_t v = 0;
    while (p < s.size() && isdigit((unsigned char)s[p]))
        v = v * 10 + (s[p++] - '0');
    return neg ? -v : v;
}
std::vector<int64_t> parse_array(const std::string& line, const char* key) {
    std::vector<int64_t> out;
    size_t p = line.find(key);
    if (p == std::string::npos) return out;
    const char* s = line.c_str() + p + strlen(key);
    while (*s && *s != ']') {
        char* end;
        long long v = strtoll(s, &end, 10);
        if (end == s) break;
        out.push_back(v);
        s = end;
        if (*s == ',') ++s;
        if (out.size() >= kPrefix) break;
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
            if (line.find("\"primary_residuals\":[") == std::string::npos)
                continue;
            size_t np = line.find("\"nlms\":{");
            if (np == std::string::npos) continue;
            Leaf lf;
            lf.stream = (int)parse_int_after(line, "\"stream\":");
            lf.en = line.find("\"enabled\":true", np) != std::string::npos;
            lf.order = (int)parse_int_after(line, "\"order\":", np);
            lf.mu = (int)parse_int_after(line, "\"mu_q14\":", np);
            lf.en2 = line.find("\"stage2_enabled\":true", np) != std::string::npos;
            lf.order2 = (int)parse_int_after(line, "\"stage2_order\":", np);
            lf.mu2 = (int)parse_int_after(line, "\"stage2_mu_q14\":", np);
            lf.ss = line.find("\"signsign_enabled\":true", np) != std::string::npos;
            lf.ss_order = (int)parse_int_after(line, "\"signsign_order\":", np);
            lf.ss_step = (int)parse_int_after(line, "\"signsign_step\":", np);
            if (!lf.en) continue;
            lf.primary = parse_array(line, "\"primary_residuals\":[");
            lf.coded = parse_array(line, "\"coded_residuals\":[");
            if (lf.primary.size() >= 4096 &&
                lf.primary.size() == lf.coded.size())
                tr.leaves.push_back(std::move(lf));
        }
        if (!tr.leaves.empty()) tracks.push_back(std::move(tr));
    }
    std::sort(tracks.begin(), tracks.end(),
              [](const Track& a, const Track& b) { return a.name < b.name; });
    return tracks;
}

// warm weights: mean final weights per (stage, order), train-trained
double g_warm_w[3][257][256];
uint64_t g_warm_n[3][257];
bool g_warm_ready = false;

std::vector<int64_t> nlms_stage(const std::vector<int64_t>& in, int order,
                                int mu, const Cfg& c, int stage,
                                int32_t* final_w = nullptr) {
    int32_t w[256] = {};
    if (c.warm && g_warm_ready && g_warm_n[stage][order])
        for (int j = 0; j < order; ++j)
            w[j] = (int32_t)std::llround(g_warm_w[stage][order][j]);
    std::vector<int64_t> hist(in.size(), 0);
    std::vector<int64_t> out(in.size());
    const int64_t weight_clamp =
        (order > 32 ? (1 << 17) * 32 / order : (1 << 17)) *
        c.clamp_scale_q8 / 256;
    const int64_t mu_eff = (int64_t)mu * c.mu_scale_q8 / 256;
    for (size_t n = 0; n < in.size(); ++n) {
        // past[j] = hist[n-order+j] (oldest first), zero before start;
        // weights reversed: w[j] multiplies past[j] (shipped layout)
        uint64_t max_mag = 1;
        for (int j = 0; j < order; ++j) {
            int64_t idx = (int64_t)n - order + j;
            int64_t v = idx >= 0 ? hist[(size_t)idx] : 0;
            uint64_t mag = v >= 0 ? (uint64_t)v : (uint64_t)(-(v + 1)) + 1;
            max_mag = std::max(max_mag, mag);
        }
        int x_shift = max_mag <= (uint64_t)c.xshift_thresh
                          ? 0
                          : std::min(40, std::bit_width(max_mag - 1) -
                                             std::bit_width((uint64_t)c.xshift_thresh) + 1);
        int64_t acc = 0, energy = c.energy_reg;
        int32_t xs[256];
        for (int j = 0; j < order; ++j) {
            int64_t idx = (int64_t)n - order + j;
            int64_t v = idx >= 0 ? hist[(size_t)idx] : 0;
            acc += (int64_t)w[j] * v;
            xs[j] = (int32_t)(v >> x_shift);
            energy += (int64_t)xs[j] * xs[j];
        }
        int64_t prediction = (acc + (1ll << 13)) >> 14;
        int64_t error = in[n] - prediction;
        int64_t e_scaled = c.e_round && x_shift
                               ? (error + (1ll << (x_shift - 1))) >> x_shift
                               : error >> x_shift;
        e_scaled = std::max<int64_t>(-c.e_clamp, std::min<int64_t>(c.e_clamp, e_scaled));
        const int64_t factor =
            (mu_eff * e_scaled * (1ll << c.factor_q)) / energy;
        for (int j = 0; j < order; ++j) {
            const int64_t v = factor * xs[j];
            int64_t delta;
            if (c.delta_round == 1)
                delta = v >= 0 ? (v + (1ll << (c.factor_q - 1))) >> c.factor_q
                               : -((-v + (1ll << (c.factor_q - 1))) >> c.factor_q);
            else if (c.delta_round == 2)
                delta = v >> c.factor_q;
            else
                delta = (v + ((v >> 63) & ((1ll << c.factor_q) - 1))) >> c.factor_q;
            int64_t nw = (int64_t)w[j] + delta;
            w[j] = (int32_t)std::max<int64_t>(-weight_clamp,
                                              std::min<int64_t>(weight_clamp, nw));
        }
        hist[n] = in[n];
        out[n] = error;
    }
    if (final_w) for (int j = 0; j < order; ++j) final_w[j] = w[j];
    return out;
}
std::vector<int64_t> signsig_stage(const std::vector<int64_t>& in, int order,
                                   int step, const Cfg& c) {
    int32_t w[256] = {};
    if (c.warm && g_warm_ready && g_warm_n[2][order])
        for (int j = 0; j < order; ++j)
            w[j] = (int32_t)std::llround(g_warm_w[2][order][j]);
    std::vector<int64_t> hist(in.size(), 0), out(in.size());
    const int64_t clamp =
        (order > 32 ? (1 << 17) * 32 / order : (1 << 17)) *
        c.clamp_scale_q8 / 256;
    const int64_t step_eff = (int64_t)step * c.ss_step_scale_q8 / 256;
    for (size_t n = 0; n < in.size(); ++n) {
        int64_t acc = 0;
        for (int j = 0; j < order; ++j) {
            int64_t idx = (int64_t)n - order + j;
            acc += (int64_t)w[j] * (idx >= 0 ? hist[(size_t)idx] : 0);
        }
        int64_t prediction = (acc + (1ll << 13)) >> 14;
        int64_t error = in[n] - prediction;
        int sign_err = (error > 0) - (error < 0);
        if (sign_err) {
            int64_t signed_step = step_eff * sign_err;
            for (int j = 0; j < order; ++j) {
                int64_t idx = (int64_t)n - order + j;
                int64_t past = idx >= 0 ? hist[(size_t)idx] : 0;
                int sign_past = (past > 0) - (past < 0);
                int64_t nw = (int64_t)w[j] + signed_step * sign_past;
                w[j] = (int32_t)std::max<int64_t>(-clamp, std::min<int64_t>(clamp, nw));
            }
        }
        hist[n] = in[n];
        out[n] = error;
    }
    return out;
}
std::vector<int64_t> cascade(const Leaf& lf, const Cfg& c,
                             int32_t* fw0 = nullptr, int32_t* fw1 = nullptr) {
    auto coded = nlms_stage(lf.primary, lf.order, lf.mu, c, 0, fw0);
    if (lf.en2) coded = nlms_stage(coded, lf.order2, lf.mu2, c, 1, fw1);
    if (lf.ss) coded = signsig_stage(coded, lf.ss_order, lf.ss_step, c);
    return coded;
}

// ---- exact entropy admission (modes 0/1 + other), shipped semantics ----
struct AP {
    uint32_t p1 = 16384;
    void update(int bit, int rate = 5) {
        if (bit) { p1 += (32768 - p1) >> rate; if (p1 > 32767) p1 = 32767; }
        else { p1 -= p1 >> rate; if (!p1) p1 = 1; }
    }
};
int odds_scale(int p, int dq) {
    if (dq == 0 || p == 0) return p;
    uint64_t factor = flitzsound::detail::kCorrectionExpQ16[dq + 127];
    uint64_t num = (uint64_t)p * factor;
    uint64_t out = (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
struct WindowMax {
    int counts[64] = {}; int cur_max = 0;
    void reset(const std::vector<int>& bw) {
        std::memset(counts, 0, sizeof counts); cur_max = 0;
        int n = (int)bw.size();
        for (int j = 1; j <= 8 && j < n; ++j) add(bw[j]);
    }
    void add(int v) { ++counts[v]; if (v > cur_max) cur_max = v; }
    void remove(int v) {
        if (--counts[v] == 0 && v == cur_max)
            while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
    }
    void advance(const std::vector<int>& bw, int i) {
        int n = (int)bw.size();
        if (i - 8 >= 0) remove(bw[i - 8]);
        add(bw[i]);
        if (i + 1 < n) remove(bw[i + 1]);
        if (i + 1 + 8 < n) add(bw[i + 1 + 8]);
    }
    int bucket(int plane) const { return std::max(0, std::min(7, cur_max - plane - 1)); }
};
int64_t bitplane_bits(const std::vector<int64_t>& residuals, bool enhanced) {
    size_t n = residuals.size();
    std::vector<uint64_t> z(n);
    std::vector<int> bw(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
        int64_t r = residuals[i];
        z[i] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    AP ctx[24][2][2][2], ctx2[24][8], sse[24][16], isse[24][16][8];
    for (int b = 0; b < 24; ++b)
        for (int pb = 0; pb < 16; ++pb) {
            sse[b][pb].p1 = (uint32_t)(pb * 2048 + 1024);
            for (int h = 0; h < 8; ++h)
                isse[b][pb][h].p1 = (uint32_t)(pb * 2048 + 1024);
        }
    struct CS {
        uint16_t c0 = 0, c1 = 0;
        int prob() const {
            uint64_t num = (20ull * c1 + 1) * 32768;
            uint64_t den = 20ull * (c0 + c1) + 2;
            return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, num / den));
        }
        void update(int bit) {
            if (bit) { if (c1 < 60000) ++c1; } else { if (c0 < 60000) ++c0; }
            if (c0 + c1 > 256) { c0 >>= 1; c1 >>= 1; }
        }
        int state_id(int last) const {
            return (std::min<int>(c0, 15) * 16 + std::min<int>(c1, 15)) * 2 + last;
        }
    } cs_ctx[24][8], cs_ctx2[24][8];
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    BinaryRangeEncoder enc;
    enc.reserve(n);
    std::vector<uint8_t> sig(n, 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < n; ++i) {
            int bit = (int)((z[i] >> plane) & 1u);
            int self_sig = sig[i];
            int next_sig = i + 1 < n ? sig[i + 1] : 0;
            int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            AP& prob = ctx[bucket][self_sig][prev_sig][next_sig];
            int pmb = std::min(7, std::bit_width(prev_z >> (plane + 1)));
            AP& second = ctx2[bucket][pmb];
            int pb = std::min(15, (int)(prob.p1 >> 11));
            AP& sse_prob = sse[bucket][pb];
            AP* isse_prob = nullptr;
            int p_mix, sid = 0;
            int32_t ix_q12 = 0;
            if (!enhanced) {
                p_mix = (int)((2 * prob.p1 + second.p1 + sse_prob.p1) >> 2);
            } else {
                isse_prob = &isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
                p_mix = (2 * cs_ctx[bucket][cidx].prob() +
                         cs_ctx2[bucket][pmb].prob() + (int)isse_prob->p1) >> 2;
                p_mix = std::max(1, std::min(32767, p_mix));
                sid = cs_ctx[bucket][cidx].state_id(last_ctx[bucket][cidx]);
                ix_q12 = flitzsound::detail::kLogitQ12[p_mix];
                int64_t a_q12 = ((int64_t)iw0[sid] * ix_q12 >> 16) + (iw1[sid] >> 4);
                a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
                p_mix = flitzsound::detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
            }
            int p_final = p_mix;
            if (enhanced) {
                int d1 = flitzsound::detail::kCorrectionDeltaQ[p_mix >> 10][bucket][self_sig];
                int d2 = flitzsound::detail::kLocalMaxDeltaQ[p_mix >> 10][bucket][self_sig][wm.bucket(plane)];
                p_final = odds_scale(odds_scale(p_mix, d1), d2);
            }
            enc.encode_bit(bit, (uint32_t)std::max(1, std::min(32767, p_final)));
            int rate = enhanced ? 6 : 5;
            prob.update(bit, rate);
            second.update(bit, rate);
            sse_prob.update(bit, rate);
            if (enhanced) {
                isse_prob->update(bit);
                int64_t err_q12 = (p_mix >> 3) - (bit ? 4096 : 0);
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
    return 27 + (int64_t)enc.finish().size() * 8;
}
size_t best_rice_bits(const int64_t* data, size_t count) {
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
            bits += (size_t)((mag * 2 - (r < 0 ? 1 : 0)) >> cand) + 1 + cand;
        }
        best = std::min(best, bits);
    }
    return best;
}
int64_t admission(const std::vector<int64_t>& r) {
    int64_t best = 7 + (int64_t)best_rice_bits(r.data(), r.size());
    for (int order = 1; order <= 6; ++order) {
        size_t partitions = size_t{1} << order;
        if (r.size() / partitions < 32) break;
        size_t part_len = r.size() / partitions;
        int64_t bits = 5 + (int64_t)partitions * 5;
        for (size_t part = 0; part < partitions; ++part) {
            size_t begin = part * part_len;
            size_t end = part + 1 == partitions ? r.size() : begin + part_len;
            bits += (int64_t)best_rice_bits(r.data() + begin, end - begin);
        }
        best = std::min(best, bits);
    }
    if (r.size() >= 256) {
        best = std::min(best, bitplane_bits(r, false));
        best = std::min(best, bitplane_bits(r, true));
    }
    return best;
}
}  // namespace

int main(int argc, char** argv) {
    if (const char* e = getenv("ADAPT_NLMS_PREFIX"))
        kPrefix = std::max<size_t>(4096, (size_t)atoll(e));
    if (argc < 5) {
        std::fprintf(stderr, "usage: adapt_nlms_probe splits dumpdir split cfg...\n");
        return 2;
    }
    auto train = load(argv[1], argv[2], "train");
    auto held = load(argv[1], argv[2], "heldout");
    std::string split = argv[3];
    auto& tracks = split == "train" ? train : held;
    // train warm weights (mean final weights per stage/order)
    {
        Cfg base;
#pragma omp parallel
        {
            double lw[3][257][256] = {};
            uint64_t ln[3][257] = {};
#pragma omp for schedule(dynamic)
            for (size_t ti = 0; ti < train.size(); ++ti)
                for (auto& lf : train[ti].leaves) {
                    int32_t fw0[256] = {}, fw1[256] = {};
                    cascade(lf, base, fw0, fw1);
                    for (int j = 0; j < lf.order; ++j) lw[0][lf.order][j] += fw0[j];
                    ln[0][lf.order]++;
                    if (lf.en2) {
                        for (int j = 0; j < lf.order2; ++j) lw[1][lf.order2][j] += fw1[j];
                        ln[1][lf.order2]++;
                    }
                }
#pragma omp critical
            for (int s = 0; s < 3; ++s)
                for (int o = 0; o < 257; ++o) {
                    for (int j = 0; j < 256; ++j) g_warm_w[s][o][j] += lw[s][o][j];
                    g_warm_n[s][o] += ln[s][o];
                }
        }
        for (int s = 0; s < 3; ++s)
            for (int o = 0; o < 257; ++o)
                if (g_warm_n[s][o])
                    for (int j = 0; j < 256; ++j)
                        g_warm_w[s][o][j] /= (double)g_warm_n[s][o];
        g_warm_ready = true;
        std::fprintf(stderr, "warm weights trained\n");
    }
    // baseline replay check + admission
    int64_t base_total = 0;
    uint64_t residuals = 0, mismatches = 0, leaves = 0;
    std::vector<int64_t> base_per(tracks.size(), 0);
#pragma omp parallel for schedule(dynamic) reduction(+:mismatches)
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        Cfg base;
        for (auto& lf : tracks[ti].leaves) {
            auto coded = cascade(lf, base);
            for (size_t i = 0; i < coded.size(); ++i)
                if (coded[i] != lf.coded[i]) ++mismatches;
            lf.base_adm = admission(lf.coded);
            base_per[ti] += lf.base_adm;
        }
    }
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        base_total += base_per[ti];
        for (auto& lf : tracks[ti].leaves) { residuals += lf.coded.size(); ++leaves; }
    }
    std::printf("NLMS BASELINE %s tracks %zu leaves %llu prefix_residuals %llu "
                "adm_bits %lld bpr %.4f replay_mismatches %llu\n",
                split.c_str(), tracks.size(), (unsigned long long)leaves,
                (unsigned long long)residuals, (long long)base_total,
                (double)base_total / residuals, (unsigned long long)mismatches);
    for (int i = 4; i < argc; ++i) {
        std::string name;
        Cfg c = parse_cfg(argv[i], name);
        if (name == "baseline") continue;
        std::vector<int64_t> per(tracks.size(), 0);
#pragma omp parallel for schedule(dynamic)
        for (size_t ti = 0; ti < tracks.size(); ++ti)
            for (auto& lf : tracks[ti].leaves)
                per[ti] += admission(cascade(lf, c));
        int64_t total = 0;
        int wins = 0;
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            total += per[ti];
            if (per[ti] < base_per[ti]) ++wins;
        }
        std::printf("%-28s %+.4f%% (%lld bits) wins %d/%zu\n", name.c_str(),
                    (total / (double)base_total - 1) * 100,
                    (long long)(total - base_total), wins, tracks.size());
        std::fflush(stdout);
    }
    return 0;
}
