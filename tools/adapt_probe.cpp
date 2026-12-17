// Adaptation-rate / warm-start / quantization audit probe.
//
// Exact offline evaluation on frozen effort-5 residual dumps
// (extra3+extra4, 3 s crops, performer split 45 train / 33 held-out,
// tools/corpus_splits.py). Every candidate is scored with the real
// BinaryRangeEncoder byte count (+27 header bits for bitplane,
// +19 for arithmetic, exact Rice/partitioned-Rice bits), never with
// ideal -log2 costs. Baseline replicates the shipped codec exactly
// (modes 0/1/2, shipped correction/local-max/cross tables).
//
// Protocol: sweep knobs on TRAIN, freeze a shortlist, confirm on
// HELD-OUT. Warm-start tables are trained on train only.
// Admission views per variant:
//   extra   = min(baseline admission, variant)   [new mode-3 slot]
//   replace = variant takes over its mode's slot [format change]
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/adapt_probe.cpp -o /tmp/adapt_probe
// Usage: adapt_probe <splits.json> <dumpdir> <train|heldout> <cfg...>
//   cfg = name:key=value,key=value,...   (see Cfg fields below)
//   special cfg "baseline" prints baseline admission breakdown.
#include "flitzsound/correction_table.hpp"
#include "flitzsound/cross_localmax_table.hpp"
#include "flitzsound/enhanced_tables.hpp"
#include "flitzsound/range_coder.hpp"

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
using flitzsound::BinaryRangeEncoder;
namespace {

struct Leaf {
    std::vector<int64_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    size_t seg_off = 0;
    // baseline exact bits (filled once)
    int64_t other = 0, bp[3] = {0, 0, 0}, adm = 0;
};
struct Track {
    std::string name;
    std::vector<Leaf> leaves;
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
        if (!tr.leaves.empty()) tracks.push_back(std::move(tr));
    }
    std::sort(tracks.begin(), tracks.end(),
              [](const Track& a, const Track& b) { return a.name < b.name; });
    return tracks;
}

// ---------------- config ----------------
struct Cfg {
    int mode = 2;              // bitplane mode the variant replaces/adds
    int ctx_rate = -1;         // -1 = shipped (plain 5, enhanced 6)
    int ctx2_rate = -1, sse_rate = -1;
    int isse_rate = 5, cross_rate = 5;
    int isse_rate_sig1 = -1;   // per-class: self_sig=1 rate override
    int cross_rate_sig1 = -1;
    int ctx_rate_sig1 = -1;
    int rate_lo_delta = 0;     // bucket<6 rate shift delta (isse/cross/ctx)
    int rate_hi_delta = 0;     // bucket>=12
    int sched_visits = 0;      // early-visit schedule window
    int sched_delta = 0;       // rate delta while visits < sched_visits
    int rounded = 0;           // rounded/min-step AdaptiveProb update
    int hires = 0;             // Q20 probability state (quantization)
    int cs_cap = 256, cs_k = 20, cs_round = 0;
    int lr_den = 50, logit_off = 0, iw_clamp = 262144, iw_round = 0;
    int logit_shift = 4;       // sigmoid LUT granularity (shipped 4)
    int pb_src = 0;            // 0 ctx prob, 1 count-state prob
    int p_floor = 1;
    int combine_delta = 0;     // single odds-scale of summed deltas
    int mix_round = 0;         // rounded /6 cross mix
    int warm = 0;              // bitmask 1 ctx 2 ctx2 4 isse 8 cross 16 cs 32 iw 64 sse
    int warm_alpha = 100;      // shrinkage for warm freq tables
    int cs_warm_k = 16;        // pseudo-count total for cs warm
    // method-1 (arithmetic) variant when mode==9
    int m1_zero_rate = 5, m1_sign_rate = 5, m1_len_rate = 5, m1_suf_rate = 5;
    int m1_ema_shift = 5, m1_ema_init = 256, m1_warm = 0;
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
        set("mode", c.mode); set("ctx_rate", c.ctx_rate);
        set("ctx2_rate", c.ctx2_rate); set("sse_rate", c.sse_rate);
        set("isse_rate", c.isse_rate); set("cross_rate", c.cross_rate);
        set("isse_rate_sig1", c.isse_rate_sig1);
        set("cross_rate_sig1", c.cross_rate_sig1);
        set("ctx_rate_sig1", c.ctx_rate_sig1);
        set("rate_lo_delta", c.rate_lo_delta);
        set("rate_hi_delta", c.rate_hi_delta);
        set("sched_visits", c.sched_visits);
        set("sched_delta", c.sched_delta);
        set("rounded", c.rounded); set("hires", c.hires);
        set("cs_cap", c.cs_cap); set("cs_k", c.cs_k);
        set("cs_round", c.cs_round); set("lr_den", c.lr_den);
        set("logit_off", c.logit_off); set("iw_clamp", c.iw_clamp);
        set("iw_round", c.iw_round); set("logit_shift", c.logit_shift);
        set("pb_src", c.pb_src); set("p_floor", c.p_floor);
        set("combine_delta", c.combine_delta);
        set("mix_round", c.mix_round); set("warm", c.warm);
        set("warm_alpha", c.warm_alpha); set("cs_warm_k", c.cs_warm_k);
        set("m1_zero_rate", c.m1_zero_rate);
        set("m1_sign_rate", c.m1_sign_rate);
        set("m1_len_rate", c.m1_len_rate);
        set("m1_suf_rate", c.m1_suf_rate);
        set("m1_ema_shift", c.m1_ema_shift);
        set("m1_ema_init", c.m1_ema_init); set("m1_warm", c.m1_warm);
        if (comma == std::string::npos) break;
        i = comma + 1;
    }
    return c;
}

// ---------------- adaptive prob with quantization options ----------------
struct AP {
    uint32_t p1 = 16384;
    uint32_t state = 16384u << 5;  // Q20 when hires
    uint32_t visits = 0;
    void set_p(uint32_t p) { p1 = p; state = p << 5; }
    void update(int bit, int rate, const Cfg& c) {
        ++visits;
        if (c.hires) {
            uint32_t target = bit ? (32768u << 5) : 0;
            int64_t d = (int64_t)target - (int64_t)state;
            state = (uint32_t)((int64_t)state + (d >> rate));
            p1 = std::max(1u, std::min(32767u, state >> 5));
            return;
        }
        if (c.rounded) {
            uint32_t half = 1u << (rate - 1);
            if (bit) {
                uint32_t d = ((32768 - p1) + half) >> rate;
                p1 += std::max(1u, d);
                if (p1 > 32767) p1 = 32767;
            } else {
                uint32_t d = (p1 + half) >> rate;
                p1 -= std::min(p1 - 1, std::max(1u, d));
            }
            return;
        }
        if (bit) {
            p1 += (32768 - p1) >> rate;
            if (p1 > 32767) p1 = 32767;
        } else {
            p1 -= p1 >> rate;
            if (!p1) p1 = 1;
        }
    }
};
struct CountState {
    uint16_t c0 = 0, c1 = 0;
    int prob(const Cfg& c) const;  // defined after CsTable
    void update(int bit, const Cfg& c) {
        if (bit) { if (c1 < 60000) ++c1; }
        else { if (c0 < 60000) ++c0; }
        if (c0 + c1 > c.cs_cap) { c0 >>= 1; c1 >>= 1; }
    }
    int state_id(int last) const {
        return (std::min<int>(c0, 15) * 16 + std::min<int>(c1, 15)) * 2 + last;
    }
};
int odds_scale_raw(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    delta_q = std::max(-127, std::min(127, delta_q));
    const uint64_t factor = flitzsound::detail::kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = (uint64_t)p * factor;
    const uint64_t out =
        (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
// Exact LUT of odds_scale_raw (identical integer formula, no division
// in the hot loop -- same trick as the shipped encoder speed round).
uint16_t g_delta_lut[255][32768];
bool g_delta_init = [] {
    for (int dq = -127; dq <= 127; ++dq)
        for (int p = 0; p < 32768; ++p)
            g_delta_lut[dq + 127][p] = (uint16_t)odds_scale_raw(p, dq);
    return true;
}();
inline int odds_scale(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    delta_q = std::max(-127, std::min(127, delta_q));
    return g_delta_lut[delta_q + 127][p];
}
// Count-state probability table cache keyed by (cs_k, cs_round):
// prob depends only on (c0,c1) with c0+c1 <= cap+1 <= 1025.
struct CsTable {
    int k = -1, round = -1;
    std::vector<uint16_t> t;  // [c0*1026+c1]
    int prob(int c0, int c1, const Cfg& c) {
        if (k != c.cs_k || round != c.cs_round) {
            k = c.cs_k; round = c.cs_round;
            t.assign(1026 * 1026, 0);
            for (int a = 0; a < 1026; ++a)
                for (int b = 0; b + a < 1026; ++b) {
                    uint64_t num = ((uint64_t)k * b + 1) * 32768;
                    uint64_t den = (uint64_t)k * (a + b) + 2;
                    uint64_t v = round ? (num + den / 2) / den : num / den;
                    t[a * 1026 + b] = (uint16_t)std::max<uint64_t>(
                        1, std::min<uint64_t>(32767, v));
                }
        }
        return t[c0 * 1026 + c1];
    }
};
thread_local CsTable g_cs_table;
inline int CountState::prob(const Cfg& c) const {
    if (c0 + c1 < 1026) return g_cs_table.prob(c0, c1, c);
    uint64_t num = ((uint64_t)c.cs_k * c1 + 1) * 32768;
    uint64_t den = (uint64_t)c.cs_k * (c0 + c1) + 2;
    uint64_t v = c.cs_round ? (num + den / 2) / den : num / den;
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, v));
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

// warm-start tables (train-trained)
struct Warm {
    bool ready = false;
    uint16_t ctx[24][8], ctx2[24][8], sse[24][16], isse[24][16][8],
        cross[24][17];
    // empirical freq for cs pseudo-counts
    double cs_ctx_freq[24][8], cs_ctx2_freq[24][8];
    int32_t iw0[512], iw1[512];
    // method-1 warm
    uint16_t m1_zero[28], m1_sign[28], m1_len[28][12], m1_suf[16];
};
Warm g_warm;
struct TrainAgg {
    uint64_t ctx_n[24][8] = {}, ctx_1[24][8] = {};
    uint64_t ctx2_n[24][8] = {}, ctx2_1[24][8] = {};
    uint64_t sse_n[24][16] = {}, sse_1[24][16] = {};
    uint64_t isse_n[24][16][8] = {}, isse_1[24][16][8] = {};
    uint64_t cross_n[24][17] = {}, cross_1[24][17] = {};
    double iw0_sum[512] = {}, iw1_sum[512] = {};
    uint64_t iw_leaves[512] = {};
    uint64_t m1z_n[28] = {}, m1z_1[28] = {}, m1s_n[28] = {}, m1s_1[28] = {};
    uint64_t m1l_n[28][12] = {}, m1l_1[28][12] = {};
    uint64_t m1f_n[16] = {}, m1f_1[16] = {};
};

int rate_for(int base, int bucket, int sig, int sig1_override,
             uint32_t visits, const Cfg& c) {
    int r = (sig && sig1_override >= 0) ? sig1_override : base;
    if (bucket < 6) r += c.rate_lo_delta;
    if (bucket >= 12) r += c.rate_hi_delta;
    if (c.sched_visits && (int)visits < c.sched_visits) r += c.sched_delta;
    return std::max(1, std::min(12, r));
}

// Exact bitplane bytes*8+27 for one leaf under cfg (mode in cfg).
int64_t bitplane_bits(const Leaf& lf, const Track* track, const Cfg& c,
                      TrainAgg* agg = nullptr) {
    const bool enhanced = c.mode >= 1;
    const bool cross_enabled = c.mode == 2 && track && lf.stream == 1;
    const auto& residuals = lf.r;
    const size_t n = residuals.size();
    std::vector<uint64_t> z(n);
    std::vector<int> bw(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
        int64_t r = residuals[i];
        z[i] = r >= 0 ? (uint64_t)r * 2 : (uint64_t)(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    AP ctx[24][2][2][2], ctx2[24][8], sse[24][16], cross[24][17];
    AP isse[24][16][8];
    for (int b = 0; b < 24; ++b)
        for (int pb = 0; pb < 16; ++pb) {
            sse[b][pb].set_p((uint32_t)(pb * 2048 + 1024));
            for (int h = 0; h < 8; ++h)
                isse[b][pb][h].set_p((uint32_t)(pb * 2048 + 1024));
        }
    if (c.warm && g_warm.ready) {
        if (c.warm & 1)
            for (int b = 0; b < 24; ++b)
                for (int s = 0; s < 2; ++s)
                    for (int p = 0; p < 2; ++p)
                        for (int x = 0; x < 2; ++x)
                            ctx[b][s][p][x].set_p(g_warm.ctx[b][s * 4 + p * 2 + x]);
        if (c.warm & 2)
            for (int b = 0; b < 24; ++b)
                for (int j = 0; j < 8; ++j) ctx2[b][j].set_p(g_warm.ctx2[b][j]);
        if (c.warm & 64)
            for (int b = 0; b < 24; ++b)
                for (int j = 0; j < 16; ++j) sse[b][j].set_p(g_warm.sse[b][j]);
        if (c.warm & 4)
            for (int b = 0; b < 24; ++b)
                for (int pb = 0; pb < 16; ++pb)
                    for (int h = 0; h < 8; ++h)
                        isse[b][pb][h].set_p(g_warm.isse[b][pb][h]);
        if (c.warm & 8)
            for (int b = 0; b < 24; ++b)
                for (int j = 0; j < 17; ++j) cross[b][j].set_p(g_warm.cross[b][j]);
    }
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    if ((c.warm & 16) && g_warm.ready) {
        for (int b = 0; b < 24; ++b)
            for (int j = 0; j < 8; ++j) {
                int k1 = (int)std::llround(g_warm.cs_ctx_freq[b][j] * c.cs_warm_k);
                cs_ctx[b][j].c1 = (uint16_t)std::max(0, std::min(c.cs_warm_k, k1));
                cs_ctx[b][j].c0 = (uint16_t)(c.cs_warm_k - cs_ctx[b][j].c1);
                int k2 = (int)std::llround(g_warm.cs_ctx2_freq[b][j] * c.cs_warm_k);
                cs_ctx2[b][j].c1 = (uint16_t)std::max(0, std::min(c.cs_warm_k, k2));
                cs_ctx2[b][j].c0 = (uint16_t)(c.cs_warm_k - cs_ctx2[b][j].c1);
            }
    }
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    if ((c.warm & 32) && g_warm.ready)
        for (int i = 0; i < 512; ++i) { iw0[i] = g_warm.iw0[i]; iw1[i] = g_warm.iw1[i]; }
    bool iw_seen[512] = {};
    const int base_rate = enhanced ? 6 : 5;
    const int ctx_rate = c.ctx_rate >= 0 ? c.ctx_rate : base_rate;
    const int ctx2_rate = c.ctx2_rate >= 0 ? c.ctx2_rate : base_rate;
    const int sse_rate = c.sse_rate >= 0 ? c.sse_rate : base_rate;
    // finer/coarser sigmoid LUTs generated exactly like shipped one
    static uint16_t sig_lut[3][16385];
    static bool sig_init = [] {
        for (int s = 0; s < 3; ++s) {
            int shift = 3 + s;  // 3,4,5 ; index (a_q12>>shift)+2^(15-shift)... a in [-32768,32768]
            int half = 32768 >> shift;
            for (int i = 0; i <= 2 * half; ++i) {
                double a = ((i - half) << shift) / 4096.0;
                double v = 1.0 / (1.0 + std::exp(-a));
                sig_lut[s][i] = (uint16_t)std::max(
                    1, std::min(32767, (int)std::llround(v * 32768.0)));
            }
        }
        return true;
    }();
    (void)sig_init;
    BinaryRangeEncoder enc;
    enc.reserve(n);
    std::vector<uint8_t> sig(n, 0);
    WindowMax wm;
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
            AP& prob = ctx[bucket][self_sig][prev_sig][next_sig];
            const int pmb = std::min(7, std::bit_width(prev_z >> (plane + 1)));
            AP& second = ctx2[bucket][pmb];
            int pb_src_p = (int)prob.p1;
            if (enhanced && c.pb_src == 1) pb_src_p = cs_ctx[bucket][cidx].prob(c);
            const int pb = std::min(15, pb_src_p >> 11);
            AP& sse_prob = sse[bucket][pb];
            AP* isse_prob = nullptr;
            AP* cross_prob = nullptr;
            int cb = 16;
            int p_mix;
            int sid = 0;
            int32_t ix_q12 = 0;
            if (!enhanced) {
                p_mix = (int)((2 * prob.p1 + second.p1 + sse_prob.p1) >> 2);
            } else {
                isse_prob = &isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
                if (cross_enabled) {
                    auto it = track->cross_z.find(lf.frame);
                    if (it != track->cross_z.end()) {
                        size_t idx = lf.seg_off + lf.warmup + i;
                        if (idx < it->second.size() &&
                            track->cross_known.at(lf.frame)[idx]) {
                            uint64_t cz = it->second[idx];
                            int mag = std::min(7, std::bit_width(cz >> (plane + 1)));
                            cb = mag * 2 + (int)((cz >> plane) & 1u);
                        }
                    }
                    cross_prob = &cross[bucket][cb];
                    int sum = 2 * cs_ctx[bucket][cidx].prob(c) +
                              cs_ctx2[bucket][pmb].prob(c) +
                              (int)isse_prob->p1 + 2 * (int)cross_prob->p1;
                    p_mix = c.mix_round ? (sum + 3) / 6 : sum / 6;
                } else {
                    p_mix = (2 * cs_ctx[bucket][cidx].prob(c) +
                             cs_ctx2[bucket][pmb].prob(c) +
                             (int)isse_prob->p1) >> 2;
                }
                p_mix = std::max(1, std::min(32767, p_mix));
                if (!c.logit_off) {
                    sid = cs_ctx[bucket][cidx].state_id(last_ctx[bucket][cidx]);
                    iw_seen[sid] = true;
                    ix_q12 = flitzsound::detail::kLogitQ12[p_mix];
                    int64_t a_q12 = ((int64_t)iw0[sid] * ix_q12 >> 16) +
                                    (iw1[sid] >> 4);
                    a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
                    if (c.logit_shift == 4)
                        p_mix = flitzsound::detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
                    else {
                        int s = c.logit_shift - 3;
                        int half = 32768 >> c.logit_shift;
                        p_mix = sig_lut[s][(a_q12 >> c.logit_shift) + half];
                    }
                }
            }
            int p_final;
            if (!enhanced) {
                p_final = p_mix;
            } else {
                int d1 = flitzsound::detail::kCorrectionDeltaQ[p_mix >> 10][bucket][self_sig];
                int d2 = cross_enabled
                    ? flitzsound::detail::kCrossLocalMaxDeltaQ[p_mix >> 10][bucket][self_sig][wm.bucket(plane)]
                    : flitzsound::detail::kLocalMaxDeltaQ[p_mix >> 10][bucket][self_sig][wm.bucket(plane)];
                p_final = c.combine_delta
                    ? odds_scale(p_mix, d1 + d2)
                    : odds_scale(odds_scale(p_mix, d1), d2);
            }
            p_final = std::max(c.p_floor, std::min(32768 - c.p_floor, p_final));
            enc.encode_bit(bit, (uint32_t)p_final);
            if (agg) {
                agg->ctx_n[bucket][cidx]++; agg->ctx_1[bucket][cidx] += bit;
                agg->ctx2_n[bucket][pmb]++; agg->ctx2_1[bucket][pmb] += bit;
                agg->sse_n[bucket][pb]++; agg->sse_1[bucket][pb] += bit;
                if (isse_prob) {
                    int h = hist_ctx[bucket][cidx] & 7;
                    agg->isse_n[bucket][pb][h]++; agg->isse_1[bucket][pb][h] += bit;
                }
                if (cross_prob) {
                    agg->cross_n[bucket][cb]++; agg->cross_1[bucket][cb] += bit;
                }
            }
            // updates (shipped order/semantics)
            prob.update(bit, rate_for(ctx_rate, bucket, self_sig,
                                      c.ctx_rate_sig1, prob.visits, c), c);
            second.update(bit, rate_for(ctx2_rate, bucket, self_sig, -1,
                                        second.visits, c), c);
            sse_prob.update(bit, rate_for(sse_rate, bucket, self_sig, -1,
                                          sse_prob.visits, c), c);
            if (enhanced) {
                isse_prob->update(bit, rate_for(c.isse_rate, bucket, self_sig,
                                                c.isse_rate_sig1,
                                                isse_prob->visits, c), c);
                if (cross_prob)
                    cross_prob->update(bit, rate_for(c.cross_rate, bucket,
                                                     self_sig,
                                                     c.cross_rate_sig1,
                                                     cross_prob->visits, c), c);
                if (!c.logit_off) {
                    const int64_t err_q12 = (p_mix >> 3) - (bit ? 4096 : 0);
                    auto divr = [&](int64_t num, int64_t den) {
                        if (!c.iw_round) return num / den;
                        return num >= 0 ? (num + den / 2) / den
                                        : -((-num + den / 2) / den);
                    };
                    iw1[sid] -= (int32_t)divr(err_q12 * 4, c.lr_den);
                    iw0[sid] -= (int32_t)divr(err_q12 * ix_q12, 1024LL * c.lr_den);
                    iw0[sid] = std::max(0, std::min(c.iw_clamp, iw0[sid]));
                    iw1[sid] = std::max(-c.iw_clamp, std::min(c.iw_clamp, iw1[sid]));
                }
                cs_ctx[bucket][cidx].update(bit, c);
                cs_ctx2[bucket][pmb].update(bit, c);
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
    if (agg)
        for (int s = 0; s < 512; ++s)
            if (iw_seen[s]) {
                agg->iw0_sum[s] += iw0[s];
                agg->iw1_sum[s] += iw1[s];
                agg->iw_leaves[s]++;
            }
    return 27 + (int64_t)enc.finish().size() * 8;
}

// exact method-1 arithmetic bits (+19 header)
int64_t arith_bits(const Leaf& lf, const Cfg& c, TrainAgg* agg = nullptr) {
    AP zero[28], sign[28], length_bit[28][12], suffix_bit[16];
    if (c.m1_warm && g_warm.ready) {
        for (int b = 0; b < 28; ++b) {
            zero[b].set_p(g_warm.m1_zero[b]);
            sign[b].set_p(g_warm.m1_sign[b]);
            for (int j = 0; j < 12; ++j) length_bit[b][j].set_p(g_warm.m1_len[b][j]);
        }
        for (int j = 0; j < 16; ++j) suffix_bit[j].set_p(g_warm.m1_suf[j]);
    }
    int64_t ema_q8 = c.m1_ema_init;
    BinaryRangeEncoder enc;
    enc.reserve(lf.r.size());
    for (int64_t r : lf.r) {
        const uint64_t v = (uint64_t)(ema_q8 >> 8) + 1;
        const int b = std::min(27, std::bit_width(v) - 1);
        const int is_zero = r == 0 ? 1 : 0;
        enc.encode_bit(is_zero, zero[b].p1);
        if (agg) { agg->m1z_n[b]++; agg->m1z_1[b] += is_zero; }
        zero[b].update(is_zero, c.m1_zero_rate, c);
        if (!is_zero) {
            const int sign_bit = r < 0 ? 1 : 0;
            enc.encode_bit(sign_bit, sign[b].p1);
            if (agg) { agg->m1s_n[b]++; agg->m1s_1[b] += sign_bit; }
            sign[b].update(sign_bit, c.m1_sign_rate, c);
            const uint64_t code_num = (uint64_t)(r >= 0 ? r : -r);
            const int length = std::bit_width(code_num) - 1;
            for (int i = 0; i < length; ++i) {
                AP& ctx = length_bit[b][std::min(i, 11)];
                enc.encode_bit(0, ctx.p1);
                if (agg) { agg->m1l_n[b][std::min(i, 11)]++; }
                ctx.update(0, c.m1_len_rate, c);
            }
            {
                AP& ctx = length_bit[b][std::min(length, 11)];
                enc.encode_bit(1, ctx.p1);
                if (agg) { agg->m1l_n[b][std::min(length, 11)]++; agg->m1l_1[b][std::min(length, 11)]++; }
                ctx.update(1, c.m1_len_rate, c);
            }
            for (int i = length - 1; i >= 0; --i) {
                const int bit = (int)((code_num >> i) & 1u);
                AP& ctx = suffix_bit[std::min(i, 15)];
                enc.encode_bit(bit, ctx.p1);
                if (agg) { agg->m1f_n[std::min(i, 15)]++; agg->m1f_1[std::min(i, 15)] += bit; }
                ctx.update(bit, c.m1_suf_rate, c);
            }
        }
        uint64_t mag = r >= 0 ? (uint64_t)r : (uint64_t)(-(r + 1)) + 1;
        if (mag > (1ull << 54)) mag = 1ull << 54;
        ema_q8 += ((int64_t)(mag << 8) - ema_q8) >> c.m1_ema_shift;
        if (ema_q8 < 0) ema_q8 = 0;
    }
    return 19 + (int64_t)enc.finish().size() * 8;
}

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
int64_t other_bits(const Leaf& lf) {
    int64_t best = 7 + (int64_t)best_rice_bits(lf.r.data(), lf.r.size());
    if (lf.r.size() >= 256) {
        for (int order = 1; order <= 6; ++order) {
            size_t partitions = size_t{1} << order;
            if (lf.r.size() / partitions < 32) break;
            size_t part_len = lf.r.size() / partitions;
            int64_t bits = 2 + 3 + (int64_t)partitions * 5;
            for (size_t part = 0; part < partitions; ++part) {
                size_t begin = part * part_len;
                size_t end = part + 1 == partitions ? lf.r.size()
                                                    : begin + part_len;
                bits += (int64_t)best_rice_bits(lf.r.data() + begin, end - begin);
            }
            best = std::min(best, bits);
        }
    }
    Cfg base;
    return std::min(best, arith_bits(lf, base));
}

void fill_baseline(std::vector<Track>& tracks) {
#pragma omp parallel for schedule(dynamic)
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        auto& t = tracks[ti];
        for (auto& lf : t.leaves) {
            lf.other = other_bits(lf);
            for (int m = 0; m < 3; ++m) {
                if (lf.r.size() < 256 || (m == 2 && lf.stream != 1)) {
                    lf.bp[m] = INT64_MAX / 4;
                    continue;
                }
                Cfg c; c.mode = m;
                lf.bp[m] = bitplane_bits(lf, &t, c);
            }
            lf.adm = std::min({lf.other, lf.bp[0], lf.bp[1], lf.bp[2]});
        }
        std::fprintf(stderr, "baseline %s done\n", t.name.c_str());
    }
}

uint16_t warm_p(uint64_t n, uint64_t ones, int alpha, double prior = 0.5) {
    double f = ((double)ones + alpha * prior) / ((double)n + alpha);
    return (uint16_t)std::max(1, std::min(32767, (int)std::llround(f * 32768)));
}
void train_warm(std::vector<Track>& train, int alpha) {
    TrainAgg agg;
#pragma omp parallel
    {
        TrainAgg local;
#pragma omp for schedule(dynamic)
        for (size_t ti = 0; ti < train.size(); ++ti)
            for (auto& lf : train[ti].leaves) {
                if (lf.r.size() >= 256) {
                    Cfg c; c.mode = lf.stream == 1 ? 2 : 1;
                    bitplane_bits(lf, &train[ti], c, &local);
                    Cfg p; p.mode = 0;
                    bitplane_bits(lf, &train[ti], p, &local);
                }
                Cfg a;
                arith_bits(lf, a, &local);
            }
#pragma omp critical
        {
            auto add = [](uint64_t* d, uint64_t* s, size_t n) {
                for (size_t i = 0; i < n; ++i) d[i] += s[i];
            };
            add(&agg.ctx_n[0][0], &local.ctx_n[0][0], 24 * 8);
            add(&agg.ctx_1[0][0], &local.ctx_1[0][0], 24 * 8);
            add(&agg.ctx2_n[0][0], &local.ctx2_n[0][0], 24 * 8);
            add(&agg.ctx2_1[0][0], &local.ctx2_1[0][0], 24 * 8);
            add(&agg.sse_n[0][0], &local.sse_n[0][0], 24 * 16);
            add(&agg.sse_1[0][0], &local.sse_1[0][0], 24 * 16);
            add(&agg.isse_n[0][0][0], &local.isse_n[0][0][0], 24 * 16 * 8);
            add(&agg.isse_1[0][0][0], &local.isse_1[0][0][0], 24 * 16 * 8);
            add(&agg.cross_n[0][0], &local.cross_n[0][0], 24 * 17);
            add(&agg.cross_1[0][0], &local.cross_1[0][0], 24 * 17);
            add(agg.m1z_n, local.m1z_n, 28); add(agg.m1z_1, local.m1z_1, 28);
            add(agg.m1s_n, local.m1s_n, 28); add(agg.m1s_1, local.m1s_1, 28);
            add(&agg.m1l_n[0][0], &local.m1l_n[0][0], 28 * 12);
            add(&agg.m1l_1[0][0], &local.m1l_1[0][0], 28 * 12);
            add(agg.m1f_n, local.m1f_n, 16); add(agg.m1f_1, local.m1f_1, 16);
            for (int s = 0; s < 512; ++s) {
                agg.iw0_sum[s] += local.iw0_sum[s];
                agg.iw1_sum[s] += local.iw1_sum[s];
                agg.iw_leaves[s] += local.iw_leaves[s];
            }
        }
    }
    for (int b = 0; b < 24; ++b) {
        for (int j = 0; j < 8; ++j) {
            g_warm.ctx[b][j] = warm_p(agg.ctx_n[b][j], agg.ctx_1[b][j], alpha);
            g_warm.ctx2[b][j] = warm_p(agg.ctx2_n[b][j], agg.ctx2_1[b][j], alpha);
            g_warm.cs_ctx_freq[b][j] =
                ((double)agg.ctx_1[b][j] + alpha * 0.5) / (agg.ctx_n[b][j] + alpha);
            g_warm.cs_ctx2_freq[b][j] =
                ((double)agg.ctx2_1[b][j] + alpha * 0.5) / (agg.ctx2_n[b][j] + alpha);
        }
        for (int pb = 0; pb < 16; ++pb) {
            double prior = (pb * 2048 + 1024) / 32768.0;
            g_warm.sse[b][pb] = warm_p(agg.sse_n[b][pb], agg.sse_1[b][pb], alpha, prior);
            for (int h = 0; h < 8; ++h)
                g_warm.isse[b][pb][h] =
                    warm_p(agg.isse_n[b][pb][h], agg.isse_1[b][pb][h], alpha, prior);
        }
        for (int j = 0; j < 17; ++j)
            g_warm.cross[b][j] = warm_p(agg.cross_n[b][j], agg.cross_1[b][j], alpha);
    }
    for (int s = 0; s < 512; ++s) {
        if (agg.iw_leaves[s]) {
            g_warm.iw0[s] = (int32_t)std::llround(agg.iw0_sum[s] / agg.iw_leaves[s]);
            g_warm.iw1[s] = (int32_t)std::llround(agg.iw1_sum[s] / agg.iw_leaves[s]);
        } else { g_warm.iw0[s] = 65536; g_warm.iw1[s] = 0; }
    }
    for (int b = 0; b < 28; ++b) {
        g_warm.m1_zero[b] = warm_p(agg.m1z_n[b], agg.m1z_1[b], alpha);
        g_warm.m1_sign[b] = warm_p(agg.m1s_n[b], agg.m1s_1[b], alpha);
        for (int j = 0; j < 12; ++j)
            g_warm.m1_len[b][j] = warm_p(agg.m1l_n[b][j], agg.m1l_1[b][j], alpha);
    }
    for (int j = 0; j < 16; ++j)
        g_warm.m1_suf[j] = warm_p(agg.m1f_n[j], agg.m1f_1[j], alpha);
    g_warm.ready = true;
    std::fprintf(stderr, "warm tables trained alpha=%d\n", alpha);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr,
            "usage: adapt_probe splits.json dumpdir train|heldout cfg...\n");
        return 2;
    }
    std::string split = argv[3];
    // Load only the eval split up front (memory); train is loaded
    // lazily below only if a warm-start cfg needs it.
    auto train = split == "train" ? load(argv[1], argv[2], "train")
                                  : std::vector<Track>{};
    auto held = split == "heldout" ? load(argv[1], argv[2], "heldout")
                                   : std::vector<Track>{};
    auto& tracks = split == "train" ? train : held;
    std::fprintf(stderr, "eval %s tracks %zu\n", split.c_str(),
                 split == "train" ? train.size() : held.size());
    // Baseline cache: exact bits per leaf, keyed by split+track names.
    {
        std::string cache = "/tmp/adapt_base_" + split + ".bin";
        bool loaded = false;
        if (FILE* fh = std::fopen(cache.c_str(), "rb")) {
            loaded = true;
            for (auto& t : tracks) {
                char name[256] = {};
                if (!std::fread(name, 1, 256, fh) ||
                    t.name != name) { loaded = false; break; }
                for (auto& lf : t.leaves) {
                    int64_t v[5];
                    if (std::fread(v, 8, 5, fh) != 5) { loaded = false; break; }
                    lf.other = v[0]; lf.bp[0] = v[1]; lf.bp[1] = v[2];
                    lf.bp[2] = v[3]; lf.adm = v[4];
                }
                if (!loaded) break;
            }
            std::fclose(fh);
            if (loaded) std::fprintf(stderr, "baseline cache hit\n");
        }
        if (!loaded) {
            fill_baseline(tracks);
            if (FILE* fh = std::fopen(cache.c_str(), "wb")) {
                for (auto& t : tracks) {
                    char name[256] = {};
                    std::strncpy(name, t.name.c_str(), 255);
                    std::fwrite(name, 1, 256, fh);
                    for (auto& lf : t.leaves) {
                        int64_t v[5] = {lf.other, lf.bp[0], lf.bp[1],
                                        lf.bp[2], lf.adm};
                        std::fwrite(v, 8, 5, fh);
                    }
                }
                std::fclose(fh);
            }
        }
    }
    // Optional screening stride (after baseline cache load, so the
    // full-split cache is reused): ADAPT_STRIDE=2 evaluates every
    // 2nd track; warm training still uses full train.
    if (const char* e = getenv("ADAPT_STRIDE")) {
        int stride = std::max(1, atoi(e));
        if (stride > 1) {
            std::vector<Track> sub;
            for (size_t i = 0; i < tracks.size(); i += stride)
                sub.push_back(std::move(tracks[i]));
            tracks = std::move(sub);
        }
    }
    int64_t base_total = 0;
    uint64_t residuals = 0;
    std::vector<int64_t> base_per(tracks.size(), 0);
    for (size_t ti = 0; ti < tracks.size(); ++ti)
        for (auto& lf : tracks[ti].leaves) {
            base_total += lf.adm;
            base_per[ti] += lf.adm;
            residuals += lf.r.size();
        }
    std::printf("BASELINE %s tracks %zu residuals %llu adm_bits %lld bpr %.4f\n",
                split.c_str(), tracks.size(), (unsigned long long)residuals,
                (long long)base_total, (double)base_total / residuals);
    std::fflush(stdout);
    bool need_warm = false;
    int warm_alpha = 100;
    std::vector<std::pair<std::string, Cfg>> cfgs;
    for (int i = 4; i < argc; ++i) {
        std::string name;
        Cfg c = parse_cfg(argv[i], name);
        if (c.warm || c.m1_warm) { need_warm = true; warm_alpha = c.warm_alpha; }
        cfgs.push_back({name, c});
    }
    if (need_warm) {
        if (train.empty()) train = load(argv[1], argv[2], "train");
        train_warm(train, warm_alpha);
        if (split != "train") { train.clear(); train.shrink_to_fit(); }
    }
    for (auto& [name, c] : cfgs) {
        if (name == "baseline") continue;
        std::vector<std::array<int64_t, 3>> per(tracks.size());
#pragma omp parallel for schedule(dynamic)
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            int64_t extra = 0, replace = 0, var_only = 0;
            for (auto& lf : tracks[ti].leaves) {
                int64_t var = INT64_MAX / 4;
                if (c.mode == 9) {
                    var = arith_bits(lf, c);
                    int64_t others = std::min({lf.bp[0], lf.bp[1], lf.bp[2]});
                    // replace: arith variant vs rice/part inside other is
                    // approximated by min(other, var) since other<=old arith
                    replace += std::min({lf.other, others, var});
                } else if (lf.r.size() >= 256 &&
                           (c.mode != 2 || lf.stream == 1)) {
                    var = bitplane_bits(lf, &tracks[ti], c);
                    int64_t others = lf.other;
                    for (int m = 0; m < 3; ++m)
                        if (m != c.mode) others = std::min(others, lf.bp[m]);
                    replace += std::min(others, var);
                } else {
                    replace += lf.adm;
                }
                extra += std::min(lf.adm, var);
                var_only += var >= INT64_MAX / 8 ? lf.adm : var;
            }
            per[ti] = {extra, replace, var_only};
        }
        int64_t extra = 0, replace = 0, var_only = 0;
        int wins = 0, losses = 0;
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            extra += per[ti][0]; replace += per[ti][1]; var_only += per[ti][2];
            if (per[ti][0] < base_per[ti]) ++wins;
            if (per[ti][1] > base_per[ti]) ++losses;
        }
        std::printf("%-28s extra %+.4f%% (%lld bits) replace %+.4f%% "
                    "var_adm_capped %+.4f%% wins %d/%zu repl_loss_tracks %d\n",
                    name.c_str(), (extra / (double)base_total - 1) * 100,
                    (long long)(extra - base_total),
                    (replace / (double)base_total - 1) * 100,
                    (var_only / (double)base_total - 1) * 100, wins,
                    tracks.size(), losses);
        std::fflush(stdout);
    }
    return 0;
}
