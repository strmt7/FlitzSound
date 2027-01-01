// Wave-3 probability-primitives probe (2026-12-18).
//
// New primitives on top of / replacing parts of the shipped
// enhanced (mode 1) + enhanced+cross (mode 2) bitplane model,
// evaluated as a hypothetical mode 3 (the free u2 slot, same
// 27-bit header accounting as the shipped modes):
//   - per-class adaptation: fractional (non-power-of-two) rates,
//     asymmetric bit-0/bit-1 rates, rates by significance / plane
//     class / local-max class / cross magnitude class / visit age
//   - count-state primitives: fractional prior alpha, per-class
//     cap, soft (fractional) forgetting instead of halving,
//     fractional pseudo-count warm starts
//   - warm starts: per-component shrinkage alpha and strength,
//     hierarchical shrinkage toward parent contexts, ISSE-logit
//     warm weights scaled toward the shipped init
//   - quantization audit: Q20 state, rounded updates, delta-table
//     step/cap (uncapped), probability floor, sigmoid LUT
//     granularity + interpolation, logit quantization, mix /
//     count-state / odds-scale rounding, final-p quantization
//   - uncapped local-max refinements: windows 2/4/16/32, bucket
//     cap 15 instead of 7, left/right asymmetry, significance
//     density, mantissa-fraction interpolation, retrained
//     correction / local-max / combined tables (prob bucket 64,
//     local-max bucket 16) on the diverse-corpus train split
//   - cross refinements: magnitude cap 15, sign, bits above/below
//     the plane, lags -1/+1, mantissa-fraction soft contexts,
//     per-class cross mixing weight, cross-context keys
//     (cross_key: 1 = mag15, 2 = mag7 x self_sig, 7 = mag15 x
//     self_sig with soft interpolation, 8 = mag7 x self_sig soft,
//     9 = mag15 x local-max class, 10/13 = mag15 x self_sig x
//     prev_sig, 11 = mag15 x self_sig x local-max, 12 = mag15 x
//     self_sig x sign), integer 1/512-logit odds scaling
//     (odds512) for the interpolated local-max delta
//   - fractional contexts: soft (interpolated) probability-bucket
//     ISSE contexts, soft prev-magnitude count states, soft cross
//     contexts, interpolated correction/local-max deltas,
//     fractional mixing weights, evidence/confidence-weighted
//     mixing (component weight grows with its visit count)
//
// Protocol (real data only, clean-room): diverse corpus residual
// dumps (effort 5, 3 s crops, all leaves uncapped), frozen
// performer split (effective, dumps present) train 82 /
// validation 11 / held-out 46 tracks.
// Tables and warm starts are fitted on train only; variants are
// screened on validation; only shortlisted bundles are confirmed
// on held-out. Exact scoring: real BinaryRangeEncoder byte counts
// (+27 header bits bitplane, exact Rice/partitioned/arithmetic
// for the other methods), per-leaf admission
//   extra   = min(baseline admission, variant)   [mode-3 slot]
//   replace = min(other, plain, variant)         [takes over 1/2]
// Baseline replicates the shipped codec exactly (modes 0/1/2);
// the default variant config must reproduce min(enhanced, cross)
// admission bit-for-bit (extra = 0), which is the replication
// check printed for cfg "repl".
//
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/prob_primitives_wave3_probe.cpp -o /tmp/wave3_probe
// Usage: wave3_probe <splits.json> <dumpdir> <split> <cfg...>
//   cfg = name:key=value,key=value,...  (see Cfg fields)
//   split = train | validation | heldout (eval split; train is
//   loaded additionally only when a cfg needs fitted tables)
// Revival stacking (2026-12-19): warm bit 128 = correct key-7
// cross warm start fitted directly on the 65 key-7 contexts
// (train only, hierarchical shrinkage toward the parent
// mag15 x bit frequency); s0_* cfg keys override mixing/soft/
// rate parameters on stream 0 only (decoder knows the stream,
// so mode 3 may specialize stream 0, where no cross model
// exists and the bundle was weakest on mono/classical).
// Best bundle found (docs/ADAPTATION.md wave-3 section) was NOT
// integrated: held-out gain -0.133% missed the 0.15% gate. cfg
// names starting with "final" also print per-track rows.
// Row dump (for stacking tests against the MLP correction
// candidate, docs/NEURAL.md): with WAVE3_DUMP=<path> and
// WAVE3_LEAVES=<ai-diverse leaves.csv> set, a cfg named
// "dump..." additionally writes per-row variant probabilities
// for the MLP eval leaves (hash-selected, cap 35k residuals per
// track, exactly as tools/ai_diverse_extract.cpp) as
// {uint16 p; uint8 bit; uint8 pad; int32 leaf_id} in track /
// leaf-ordinal / coding order, plus <path>.leaves.csv with
// per-leaf exact baseline/variant bits for every leaf. Leaf
// identity is verified against leaves.csv (track, ordinal,
// stream, n) and the run aborts on any mismatch.
// WAVE3_DUMP_ALL=1 dumps every leaf >= 256 residuals instead
// of only the MLP eval leaves (full-population stack/union).
// WAVE3_EXPORT_TABLES=<path> writes the fitted warm-start and
// feature-delta tables of the first warm+feat cfg as text ints
// (input to tools/gen_mode3_tables.py for mode-3 integration).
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
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using flitzsound::BinaryRangeEncoder;
namespace {

struct Leaf {
    std::vector<int64_t> r;
    int frame = 0, stream = 0, warmup = 0, method = -1;
    size_t seg_off = 0;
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
        // Key is "<name>.<ext>": { ... "split": ... }; ext is
        // .flac or .wav (corpus round 9). Same parse as
        // ai_diverse_extract.cpp split_map.
        size_t brace = sj.rfind(": {", q);
        size_t f1 = sj.rfind('"', brace - 1);
        size_t f0 = sj.rfind('"', f1 - 1) + 1;
        std::string file = sj.substr(f0, f1 - f0);
        size_t dot = file.rfind('.');
        if (dot != std::string::npos) file = file.substr(0, dot);
        split_of[file] = sj.substr(v0, v1 - v0);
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
// Rates are alpha numerators over 256 (shipped: ctx enhanced 4,
// ISSE/cross 8). -1 = shipped/default for that class.
struct Cfg {
    int mode = 3;  // 0/1/2 shipped replication, 3 variant
    int frac = 0, rounded = 0;
    int ctx_num = -1, ctx_num_sig1 = -1;
    int isse_num = -1, isse_num_sig1 = -1, isse_num_lo = -1,
        isse_num_hi = -1, isse_num_pbext = -1, isse_num_lmhi = -1;
    int cross_num = -1, cross_num_sig1 = -1, cross_num_maghi = -1,
        cross_num_mag0 = -1, cross_num_bit1 = -1, cross_num_hi = -1;
    int asym0 = 256, asym1 = 256;
    int isse_asym0 = -1, isse_asym1 = -1;
    int cross_asym0 = -1, cross_asym1 = -1;
    int early_visits = 0, early_mult = 256;
    int late_visits = 0, late_mult = 256;
    int cs_general = 0;
    int cs_cap = 256, cs_cap_sig1 = -1, cs_cap_hi = -1, cs_cap_lo = -1;
    int cs_alpha_milli = 50, cs_alpha_sig1 = -1, cs_alpha_hi = -1;
    int cs_decay = 128, cs_round = 0;
    int lr_den = 50, lr_mult_sig1 = 256, lr_mult_hi = 256;
    int lr_asym0 = 256, lr_asym1 = 256;
    int iw_clamp = 262144, iw_round = 0, logit_off = 0;
    int logit_shift = 4, sigmoid_interp = 0, logit_quant = 0;
    int w_primary = 512, w_second = 256, w_isse = 256, w_cross = 512;
    int cross_w_maghi = -1, cross_w_mag0 = -1, cross_w_bit1 = -1,
        cross_w_sig1 = -1, cross_w_hi = -1, cross_w_unknown = -1;
    int conf_k = 0, mix_round = 0;
    int conf_k_primary = -1, conf_k_second = -1, conf_k_isse = -1,
        conf_k_cross = -1, conf_pow = 0;
    int soft_pb = 0, soft_cross = 0, soft_pmb = 0;
    int soft_lm = 0, soft_corr = 0;
    int cross_key = 0, cross_lag_w = 128;
    int lm_window = 8;
    int warm = 0;
    int warm_alpha = 100, warm_alpha_isse = -1, warm_alpha_cross = -1;
    int warm_strength = 256, warm_hier = 0;
    int cs_warm_k_milli = 4000, iw_warm_strength = 256;
    int table_mode = 0;
    int table_alpha = 100, table_cap_milli = 1984, table_step_milli = 16;
    int feat_delta = -1, feat_delta2 = -1, feat_delta3 = -1;
    int feat_alpha = 100, feat_cap_milli = 1984, feat_step_milli = 16;
    int p_floor = 1, p_quant = 0, odds_round = 0, combine_delta = 0, odds512 = 0;
    int delta512 = 0;  // integerize feat/table milli deltas to 1/512 logit
    // Stream-0 overrides (-1 = same as stream 1 / base cfg).
    int s0_conf_k = -1, s0_w_primary = -1, s0_w_second = -1,
        s0_w_isse = -1, s0_soft_pb = -1, s0_soft_pmb = -1,
        s0_soft_lm = -1, s0_isse_num = -1, s0_ctx_num = -1,
        s0_early_mult = -1, s0_conf_k_primary = -2,
        s0_conf_k_second = -2, s0_conf_k_isse = -2;
    bool needs_fit() const {
        return warm || table_mode || feat_delta >= 0 || feat_delta2 >= 0 ||
               feat_delta3 >= 0;
    }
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
        bool hit = false;
        auto set = [&](const char* n, int& f) {
            if (k == n) { f = v; hit = true; }
        };
#define S(f) set(#f, c.f)
        S(mode); S(frac); S(rounded);
        S(ctx_num); S(ctx_num_sig1);
        S(isse_num); S(isse_num_sig1); S(isse_num_lo); S(isse_num_hi);
        S(isse_num_pbext); S(isse_num_lmhi);
        S(cross_num); S(cross_num_sig1); S(cross_num_maghi);
        S(cross_num_mag0); S(cross_num_bit1); S(cross_num_hi);
        S(asym0); S(asym1); S(isse_asym0); S(isse_asym1);
        S(cross_asym0); S(cross_asym1);
        S(early_visits); S(early_mult); S(late_visits); S(late_mult);
        S(cs_general); S(cs_cap); S(cs_cap_sig1); S(cs_cap_hi);
        S(cs_cap_lo); S(cs_alpha_milli); S(cs_alpha_sig1);
        S(cs_alpha_hi); S(cs_decay); S(cs_round);
        S(lr_den); S(lr_mult_sig1); S(lr_mult_hi);
        S(lr_asym0); S(lr_asym1); S(iw_clamp); S(iw_round);
        S(logit_off); S(logit_shift); S(sigmoid_interp); S(logit_quant);
        S(w_primary); S(w_second); S(w_isse); S(w_cross);
        S(cross_w_maghi); S(cross_w_mag0); S(cross_w_bit1);
        S(cross_w_sig1); S(cross_w_hi); S(cross_w_unknown);
        S(conf_k); S(mix_round); S(conf_k_primary); S(conf_k_second); S(conf_k_isse); S(conf_k_cross); S(conf_pow);
        S(soft_pb); S(soft_cross); S(soft_pmb); S(soft_lm); S(soft_corr);
        S(cross_key); S(cross_lag_w); S(lm_window);
        S(warm); S(warm_alpha); S(warm_alpha_isse); S(warm_alpha_cross);
        S(warm_strength); S(warm_hier); S(cs_warm_k_milli);
        S(iw_warm_strength);
        S(table_mode); S(table_alpha); S(table_cap_milli);
        S(table_step_milli); S(feat_delta); S(feat_delta2);
        S(feat_delta3); S(feat_alpha); S(feat_cap_milli);
        S(feat_step_milli);
        S(p_floor); S(p_quant); S(odds_round); S(combine_delta); S(odds512); S(delta512);
        S(s0_conf_k); S(s0_w_primary); S(s0_w_second); S(s0_w_isse);
        S(s0_soft_pb); S(s0_soft_pmb); S(s0_soft_lm);
        S(s0_isse_num); S(s0_ctx_num); S(s0_early_mult);
        S(s0_conf_k_primary); S(s0_conf_k_second); S(s0_conf_k_isse);
#undef S
        if (!hit) {
            std::fprintf(stderr, "unknown cfg key %s\n", k.c_str());
            std::exit(2);
        }
        if (k.find("_num") != std::string::npos ||
            (k.find("asym") != std::string::npos &&
             k.find("lr_") == std::string::npos) ||
            k.rfind("soft_", 0) == 0 || k == "s0_isse_num" ||
            k == "s0_ctx_num" || k == "early_visits" ||
            k == "late_visits")
            c.frac = 1;
        if ((k.rfind("cs_", 0) == 0 && k != "cs_warm_k_milli") ||
            k == "soft_pmb")
            c.cs_general = 1;
        if (comma == std::string::npos) break;
        i = comma + 1;
    }
    return c;
}

// ---------------- adaptive probability ----------------
struct AP {
    uint32_t p1 = 16384;
    uint32_t state = 16384u << 5;  // Q20
    uint32_t visits = 0;
    void set_p(uint32_t p) { p1 = p; state = p << 5; }
    // Shipped integer update.
    void update_shift(int bit, int rate) {
        ++visits;
        if (bit) {
            p1 += (32768 - p1) >> rate;
            if (p1 > 32767) p1 = 32767;
        } else {
            p1 -= p1 >> rate;
            if (!p1) p1 = 1;
        }
        state = p1 << 5;
    }
    // Fractional rate alpha = num/256, optional soft weight w/256.
    void update_frac(int bit, int num, int weight, const Cfg& c) {
        ++visits;
        int64_t target = bit ? (32768LL << 5) : 0;
        int64_t diff = target - (int64_t)state;
        int64_t step = diff * num * weight;  // /65536
        if (c.rounded)
            step = step >= 0 ? (step + 32768) >> 16
                             : -((-step + 32768) >> 16);
        else
            step = step >= 0 ? step >> 16 : -((-step) >> 16);
        state = (uint32_t)((int64_t)state + step);
        p1 = std::max(1u, std::min(32767u, state >> 5));
    }
};
struct CountState {
    // Exact shipped counts (c0/c1) and generalized Q8 counts.
    uint16_t c0 = 0, c1 = 0;
    int32_t q0 = 0, q1 = 0;  // counts * 256
    int total() const { return c0 + c1; }
    int total_q() const { return q0 + q1; }
    int prob_exact() const {
        const uint64_t num = (20ull * c1 + 1) * 32768;
        const uint64_t den = 20ull * (c0 + c1) + 2;
        return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, num / den));
    }
    int prob_general(int alpha_milli, const Cfg& c) const {
        // p = (c1 + alpha) / (c0 + c1 + 2 alpha), counts Q8.
        int64_t num = (int64_t)q1 * 1000 + (int64_t)alpha_milli * 256;
        int64_t den = (int64_t)(q0 + q1) * 1000 +
                      (int64_t)alpha_milli * 512;
        int64_t v = c.cs_round ? (num * 32768 + den / 2) / den
                               : (num * 32768) / den;
        return (int)std::max<int64_t>(1, std::min<int64_t>(32767, v));
    }
    void update_exact(int bit, int cap) {
        if (bit) { if (c1 < 60000) ++c1; }
        else { if (c0 < 60000) ++c0; }
        if (c0 + c1 > cap) { c0 >>= 1; c1 >>= 1; }
        q0 = c0 << 8; q1 = c1 << 8;
    }
    void update_general(int bit, int weight, int cap, const Cfg& c) {
        if (bit) q1 += weight; else q0 += weight;
        if (q0 + q1 > cap * 256) {
            q0 = q0 * c.cs_decay >> 8;
            q1 = q1 * c.cs_decay >> 8;
        }
        c0 = (uint16_t)std::min(60000, q0 >> 8);
        c1 = (uint16_t)std::min(60000, q1 >> 8);
    }
    int state_id(int last) const {
        return (std::min<int>(c0, 15) * 16 +
                std::min<int>(c1, 15)) * 2 + last;
    }
};
// Odds scaling by exp(delta_q/64), shipped LUT; generalized delta
// in milli-logit with optional rounding of the final division.
uint16_t g_delta_lut[255][32768];
bool g_delta_init = [] {
    for (int dq = -127; dq <= 127; ++dq)
        for (int p = 0; p < 32768; ++p) {
            if (dq == 0 || p == 0) { g_delta_lut[dq + 127][p] = (uint16_t)p; continue; }
            const uint64_t factor =
                flitzsound::detail::kCorrectionExpQ16[dq + 127];
            const uint64_t num = (uint64_t)p * factor;
            const uint64_t out =
                (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
            g_delta_lut[dq + 127][p] = (uint16_t)std::max<uint64_t>(
                1, std::min<uint64_t>(32767, out));
        }
    return true;
}();
inline int odds_scale_q(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    delta_q = std::max(-127, std::min(127, delta_q));
    return g_delta_lut[delta_q + 127][p];
}
inline int odds_scale_milli(int p, int delta_milli, const Cfg& c) {
    if (delta_milli == 0 || p == 0) return p;
    // exp(delta) in Q16 via the shipped table at 1/64 steps plus
    // a first-order fractional correction: exact enough for a
    // probe, and the shipped-step case (multiple of 1000/64)
    // reduces to the LUT when odds_round is off.
    if (!c.odds_round && delta_milli % 125 == 0) {
        int dq = delta_milli * 64 / 1000;
        if (dq >= -127 && dq <= 127 && dq * 1000 == delta_milli * 64)
            return odds_scale_q(p, dq);
    }
    double factor = std::exp(delta_milli / 1000.0);
    double num = p * factor;
    double out = num * 32768.0 / (num + (32768 - p));
    long v = c.odds_round ? std::lround(out) : (long)out;
    return (int)std::max<long>(1, std::min<long>(32767, v));
}
inline int odds_scale_512(int p, int d512) {
    if (d512 == 0 || p == 0) return p;
    d512 = std::max(-2048, std::min(2048, d512));
    static uint64_t lut[4097];
    static bool init = [] {
        for (int d = -2048; d <= 2048; ++d)
            lut[d + 2048] = (uint64_t)std::llround(
                std::exp(d / 512.0) * 65536.0);
        return true;
    }();
    (void)init;
    const uint64_t factor = lut[d512 + 2048];
    const uint64_t num = (uint64_t)p * factor;
    const uint64_t out =
        (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
// Milli-logit delta application, optionally integerized to the
// 1/512-logit odds table (decoder-realizable form).
inline int odds_scale_delta(int p, int delta_milli, const Cfg& c) {
    if (c.delta512) {
        int d512 = delta_milli >= 0
            ? (delta_milli * 512 + 500) / 1000
            : -((-delta_milli * 512 + 500) / 1000);
        return odds_scale_512(p, d512);
    }
    return odds_scale_milli(p, delta_milli, c);
}
// Mantissa fraction Q8 of v>0: v = 2^(k-1) * (1 + f), f in [0,1).
inline int mantissa_frac_q8(uint64_t v) {
    if (v == 0) return 0;
    int k = std::bit_width(v);  // v in [2^(k-1), 2^k)
    if (k <= 1) return 0;
    uint64_t base = 1ull << (k - 1);
    return (int)(((v - base) << 8) >> (k - 1));
}
struct WindowMax {
    int counts[64] = {};
    int cur_max = 0;
    int w = 8;
    void reset(const std::vector<int>& bw, int window) {
        w = window;
        std::memset(counts, 0, sizeof counts);
        cur_max = 0;
        const int n = (int)bw.size();
        for (int j = 1; j <= w && j < n; ++j) add(bw[j]);
    }
    void add(int v) { ++counts[v]; if (v > cur_max) cur_max = v; }
    void remove(int v) {
        if (--counts[v] == 0 && v == cur_max)
            while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
    }
    void advance(const std::vector<int>& bw, int i) {
        const int n = (int)bw.size();
        if (i - w >= 0) remove(bw[i - w]);
        add(bw[i]);
        if (i + 1 < n) remove(bw[i + 1]);
        if (i + 1 + w < n) add(bw[i + 1 + w]);
    }
    int bucket(int plane, int cap = 7) const {
        return std::max(0, std::min(cap, cur_max - plane - 1));
    }
};
// Sliding window maximum of bw over neighbours (excluding centre)
// for several windows, precomputed once per leaf.
std::vector<uint8_t> window_max_bw(const std::vector<int>& bw, int w) {
    const int n = (int)bw.size();
    std::vector<uint8_t> out(n, 0);
    std::deque<int> dq;
    auto push = [&](int j) {
        while (!dq.empty() && bw[dq.back()] <= bw[j]) dq.pop_back();
        dq.push_back(j);
    };
    for (int j = 1; j <= w && j < n; ++j) push(j);
    for (int i = 0; i < n; ++i) {
        out[i] = dq.empty() ? 0 : (uint8_t)bw[dq.front()];
        // move centre i -> i+1: window (i+1-w .. i+w) excl i+1
        if (!dq.empty() && dq.front() == i - w) dq.pop_front();
        if (!dq.empty() && dq.front() == i + 1) dq.pop_front();
        push(i);
        if (i + 1 + w < n) push(i + 1 + w);
        // i may now be front but is a valid neighbour of i+1;
        // i+1 itself was removed above and never re-added.
        while (!dq.empty() && dq.front() < i + 1 - w) dq.pop_front();
    }
    return out;
}

// ---------------- fitted tables / aggregates ----------------
struct Agg {
    uint64_t n = 0, ones = 0;
    double psum = 0.0;
};
// Feature-delta stages: delta keyed by
// (streamclass, prob32, bucket, sig, feature bucket), trained on
// the shipped final probability.
constexpr int kFeatCount = 31;
constexpr int kFeatSize[kFeatCount] = {
    8,   // 0 lm8 cap7
    16,  // 1 lm8 cap15 (uncapped)
    8,   // 2 lm2
    8,   // 3 lm4
    8,   // 4 lm16
    8,   // 5 lm32
    8,   // 6 lm left8
    8,   // 7 lm right8
    9,   // 8 lm asym (left-right+4 clamp)
    9,   // 9 sig density8 /2
    8,   // 10 prev mag
    8,   // 11 next mag
    4,   // 12 prev/next sig
    17,  // 13 cross mag7 x bit (+unknown)
    33,  // 14 cross mag15 x bit (+unknown)
    17,  // 15 cross sign x mag7 (+unknown)
    9,   // 16 cross bit/up/down (+unknown)
    17,  // 17 cross lag-1 mag7 x bit
    17,  // 18 cross lag+1 mag7 x bit
    5,   // 19 cross mantissa quartile (+unknown)
    4,   // 20 lm mantissa quartile
    4,   // 21 position quartile
    4,   // 22 leaf max-plane class
    16,  // 23 relative plane cap15
    4,   // 24 prob-bucket fraction quartile
    8,   // 25 count-state total log bucket
    8,   // 26 ISSE visits log bucket
    8,   // 27 cross visits log bucket
    8,   // 28 ISSE history 3
    16,  // 29 count-state class (c0cap4 x c1cap4)
    8,   // 30 local-max count-at-max / density of max
};
struct FitAgg {
    // feature deltas [feat][streamclass][32][24][2][size]
    std::vector<Agg> feat[kFeatCount];
    // combined table [streamclass][64][24][2][16] on p_logit
    std::vector<Agg> combined;
    // correction retrain [streamclass][64][24][2] on p_logit
    std::vector<Agg> corr;
    // local-max retrain [streamclass][64][24][2][16] on p_corr
    std::vector<Agg> lm;
    // warm-start context frequencies
    uint64_t ctx_n[24][8] = {}, ctx_1[24][8] = {};
    uint64_t ctx2_n[24][8] = {}, ctx2_1[24][8] = {};
    uint64_t sse_n[24][16] = {}, sse_1[24][16] = {};
    uint64_t isse_n[24][16][8] = {}, isse_1[24][16][8] = {};
    uint64_t cross_n[24][17] = {}, cross_1[24][17] = {};
    // Key-7 cross contexts: (min(15,mag_raw)*2+bit)*2+self_sig,
    // 64 = unknown.
    uint64_t cross7_n[24][65] = {}, cross7_1[24][65] = {};
    double iw0_sum[512] = {}, iw1_sum[512] = {};
    uint64_t iw_leaves[512] = {};
    FitAgg() {
        for (int f = 0; f < kFeatCount; ++f)
            feat[f].assign(2 * 32 * 24 * 2 * kFeatSize[f], Agg{});
        combined.assign(2 * 64 * 24 * 2 * 16, Agg{});
        corr.assign(2 * 64 * 24 * 2, Agg{});
        lm.assign(2 * 64 * 24 * 2 * 16, Agg{});
    }
    void add(const FitAgg& o) {
        auto addv = [](std::vector<Agg>& d, const std::vector<Agg>& s) {
            for (size_t i = 0; i < d.size(); ++i) {
                d[i].n += s[i].n; d[i].ones += s[i].ones;
                d[i].psum += s[i].psum;
            }
        };
        for (int f = 0; f < kFeatCount; ++f) addv(feat[f], o.feat[f]);
        addv(combined, o.combined); addv(corr, o.corr); addv(lm, o.lm);
        auto addu = [](uint64_t* d, const uint64_t* s, size_t n) {
            for (size_t i = 0; i < n; ++i) d[i] += s[i];
        };
        addu(&ctx_n[0][0], &o.ctx_n[0][0], 24 * 8);
        addu(&ctx_1[0][0], &o.ctx_1[0][0], 24 * 8);
        addu(&ctx2_n[0][0], &o.ctx2_n[0][0], 24 * 8);
        addu(&ctx2_1[0][0], &o.ctx2_1[0][0], 24 * 8);
        addu(&sse_n[0][0], &o.sse_n[0][0], 24 * 16);
        addu(&sse_1[0][0], &o.sse_1[0][0], 24 * 16);
        addu(&isse_n[0][0][0], &o.isse_n[0][0][0], 24 * 16 * 8);
        addu(&isse_1[0][0][0], &o.isse_1[0][0][0], 24 * 16 * 8);
        addu(&cross_n[0][0], &o.cross_n[0][0], 24 * 17);
        addu(&cross_1[0][0], &o.cross_1[0][0], 24 * 17);
        addu(&cross7_n[0][0], &o.cross7_n[0][0], 24 * 65);
        addu(&cross7_1[0][0], &o.cross7_1[0][0], 24 * 65);
        for (int s = 0; s < 512; ++s) {
            iw0_sum[s] += o.iw0_sum[s]; iw1_sum[s] += o.iw1_sum[s];
            iw_leaves[s] += o.iw_leaves[s];
        }
    }
};
FitAgg g_fit;
bool g_fit_ready = false;
// Delta table from aggregates: shrinkage alpha toward cell mean p,
// cap and quantization step in milli-logit.
std::vector<int> deltas_from(const std::vector<Agg>& agg, double alpha,
                             int cap_milli, int step_milli) {
    std::vector<int> d(agg.size(), 0);
    for (size_t i = 0; i < agg.size(); ++i) {
        if (agg[i].n == 0) continue;
        double mean_p = agg[i].psum / (double)agg[i].n;
        mean_p = std::min(1 - 1e-6, std::max(1e-6, mean_p));
        double freq = ((double)agg[i].ones + alpha * mean_p) /
                      ((double)agg[i].n + alpha);
        freq = std::min(1 - 1e-6, std::max(1e-6, freq));
        double delta = std::log(freq / (1 - freq)) -
                       std::log(mean_p / (1 - mean_p));
        int dm = (int)std::llround(delta * 1000.0);
        dm = std::max(-cap_milli, std::min(cap_milli, dm));
        if (step_milli > 1)
            dm = (int)std::llround((double)dm / step_milli) * step_milli;
        d[i] = dm;
    }
    return d;
}
std::map<std::string, std::vector<int>> g_table_cache;
const std::vector<int>& get_table(const std::string& key,
                                  const std::vector<Agg>& agg,
                                  double alpha, int cap, int step) {
    auto it = g_table_cache.find(key);
    if (it != g_table_cache.end()) return it->second;
    auto [ins, _] = g_table_cache.emplace(
        key, deltas_from(agg, alpha, cap, step));
    return ins->second;
}
// Warm-start tables derived from g_fit for one cfg.
struct Warm {
    uint16_t ctx[24][8], ctx2[24][8], sse[24][16], isse[24][16][8],
        cross[24][17];
    uint16_t cross7[24][65];
    double cs_ctx_freq[24][8], cs_ctx2_freq[24][8];
    int32_t iw0[512], iw1[512];
};
std::map<std::string, Warm> g_warm_cache;
uint16_t warm_p(uint64_t n, uint64_t ones, double alpha, double prior,
                int strength_q8, uint32_t shipped) {
    double f = ((double)ones + alpha * prior) / ((double)n + alpha);
    double p = f * 32768.0;
    p = shipped + (p - shipped) * strength_q8 / 256.0;
    return (uint16_t)std::max(1.0, std::min(32767.0, std::round(p)));
}
const Warm& get_warm(const Cfg& c) {
    std::string key = std::to_string(c.warm_alpha) + "/" +
        std::to_string(c.warm_alpha_isse) + "/" +
        std::to_string(c.warm_alpha_cross) + "/" +
        std::to_string(c.warm_strength) + "/" +
        std::to_string(c.warm_hier) + "/" +
        std::to_string(c.iw_warm_strength);
    auto it = g_warm_cache.find(key);
    if (it != g_warm_cache.end()) return it->second;
    Warm w;
    const FitAgg& a = g_fit;
    int a_isse = c.warm_alpha_isse >= 0 ? c.warm_alpha_isse : c.warm_alpha;
    int a_cross = c.warm_alpha_cross >= 0 ? c.warm_alpha_cross
                                          : c.warm_alpha;
    for (int b = 0; b < 24; ++b) {
        for (int j = 0; j < 8; ++j) {
            w.ctx[b][j] = warm_p(a.ctx_n[b][j], a.ctx_1[b][j],
                                 c.warm_alpha, 0.5, c.warm_strength, 16384);
            w.ctx2[b][j] = warm_p(a.ctx2_n[b][j], a.ctx2_1[b][j],
                                  c.warm_alpha, 0.5, c.warm_strength, 16384);
            w.cs_ctx_freq[b][j] =
                ((double)a.ctx_1[b][j] + c.warm_alpha * 0.5) /
                (a.ctx_n[b][j] + c.warm_alpha);
            w.cs_ctx2_freq[b][j] =
                ((double)a.ctx2_1[b][j] + c.warm_alpha * 0.5) /
                (a.ctx2_n[b][j] + c.warm_alpha);
        }
        for (int pb = 0; pb < 16; ++pb) {
            double prior = (pb * 2048 + 1024) / 32768.0;
            uint32_t shipped = (uint32_t)(pb * 2048 + 1024);
            w.sse[b][pb] = warm_p(a.sse_n[b][pb], a.sse_1[b][pb],
                                  c.warm_alpha, prior, c.warm_strength,
                                  shipped);
            // Parent (bucket,pb) frequency for hierarchical shrinkage.
            uint64_t pn = 0, p1 = 0;
            for (int h = 0; h < 8; ++h) {
                pn += a.isse_n[b][pb][h]; p1 += a.isse_1[b][pb][h];
            }
            double parent = pn ? (double)p1 / pn : prior;
            for (int h = 0; h < 8; ++h) {
                if (c.warm_hier > 0) {
                    // Shrink cell toward parent, parent toward prior:
                    // effective prior is the hierarchically shrunk
                    // parent frequency.
                    double hp = ((double)p1 + c.warm_hier * prior) /
                                (pn + c.warm_hier);
                    (void)parent;
                    w.isse[b][pb][h] = warm_p(a.isse_n[b][pb][h],
                        a.isse_1[b][pb][h], a_isse, hp,
                        c.warm_strength, shipped);
                } else {
                    w.isse[b][pb][h] = warm_p(a.isse_n[b][pb][h],
                        a.isse_1[b][pb][h], a_isse, prior,
                        c.warm_strength, shipped);
                }
            }
        }
        for (int j = 0; j < 17; ++j) {
            double prior = 0.5;
            if (c.warm_hier > 0 && j < 16) {
                // Parent: same magnitude, both bits.
                uint64_t pn = a.cross_n[b][j & ~1] + a.cross_n[b][j | 1];
                uint64_t p1 = a.cross_1[b][j & ~1] + a.cross_1[b][j | 1];
                prior = ((double)p1 + c.warm_hier * 0.5) /
                        (pn + c.warm_hier);
            }
            w.cross[b][j] = warm_p(a.cross_n[b][j], a.cross_1[b][j],
                                   a_cross, prior, c.warm_strength, 16384);
        }
    }
    for (int b = 0; b < 24; ++b)
        for (int j = 0; j < 65; ++j) {
            // Hierarchical prior: parent mag15 x bit (both sig
            // classes), itself shrunk toward 0.5 by warm_hier
            // (default 100 when unset for this table).
            double prior = 0.5;
            if (j < 64) {
                int hier = c.warm_hier > 0 ? c.warm_hier : 100;
                uint64_t pn = a.cross7_n[b][j & ~1] +
                              a.cross7_n[b][j | 1];
                uint64_t p1 = a.cross7_1[b][j & ~1] +
                              a.cross7_1[b][j | 1];
                prior = ((double)p1 + hier * 0.5) / (pn + hier);
            }
            w.cross7[b][j] = warm_p(a.cross7_n[b][j],
                                    a.cross7_1[b][j], a_cross, prior,
                                    c.warm_strength, 16384);
        }
    for (int s = 0; s < 512; ++s) {
        if (a.iw_leaves[s]) {
            double m0 = a.iw0_sum[s] / a.iw_leaves[s];
            double m1 = a.iw1_sum[s] / a.iw_leaves[s];
            w.iw0[s] = (int32_t)std::llround(
                65536 + (m0 - 65536) * c.iw_warm_strength / 256.0);
            w.iw1[s] = (int32_t)std::llround(
                m1 * c.iw_warm_strength / 256.0);
        } else { w.iw0[s] = 65536; w.iw1[s] = 0; }
    }
    auto [ins, _] = g_warm_cache.emplace(key, w);
    return ins->second;
}

// Delta-table resolution (populated single-threaded before eval).
struct ResolvedTables {
    const std::vector<int>* table = nullptr;  // combined/corr/lm
    int table_prob = 32, table_lm = 8;        // layout dims
    const std::vector<int>* feat[3] = {nullptr, nullptr, nullptr};
    const Warm* warm = nullptr;
};
ResolvedTables resolve_tables(const Cfg& c);  // defined below

int rate_num(int base, int override_v) {
    return override_v >= 0 ? override_v : base;
}
int apply_mults(int num, int asym_q8, uint32_t visits, const Cfg& c) {
    int64_t n = (int64_t)num * asym_q8 / 256;
    if (c.early_visits && (int)visits < c.early_visits)
        n = n * c.early_mult / 256;
    if (c.late_visits && (int)visits >= c.late_visits)
        n = n * c.late_mult / 256;
    return (int)std::max<int64_t>(1, std::min<int64_t>(96, n));
}

struct DumpRow {
    uint16_t p;
    uint8_t bit, pad;
    int32_t leaf_id;
};
static_assert(sizeof(DumpRow) == 8);
uint64_t hash64_mlp(const std::string& s, uint64_t x) {
    uint64_t h = 1469598103934665603ull ^ x * 1099511628211ull;
    for (char c : s) { h ^= (uint8_t)c; h *= 1099511628211ull; }
    h ^= h >> 33; h *= 0xff51afd7ed558ccdull; h ^= h >> 33;
    return h;
}
// Confidence-weight tables w*visits/(visits+k) (exact same
// integer formula as the inline computation; probe speed only).
const std::vector<int>* conf_table(int w, int k, int conf_pow) {
    if (k <= 0 || conf_pow != 0) return nullptr;
    static std::mutex mu;
    static std::map<int64_t, std::vector<int>> cache;
    int64_t key = ((int64_t)w << 32) | (uint32_t)k;
    std::lock_guard<std::mutex> lock(mu);
    auto it = cache.find(key);
    if (it != cache.end()) return &it->second;
    std::vector<int> t(65536);
    for (int v = 0; v < 65536; ++v)
        t[v] = (int)((int64_t)w * v / (v + k));
    auto [ins, _] = cache.emplace(key, std::move(t));
    return &ins->second;
}

// Exact bitplane bits (27 + payload bytes*8) for one leaf.
// mode 0 plain, 1 enhanced, 2 enhanced+cross (shipped replication
// when cfg is default), 3 variant (enhanced on stream 0,
// enhanced+cross on stream 1). If agg != nullptr, collect
// train-fit aggregates under the shipped pipeline.
int64_t bitplane_bits(const Leaf& lf, const Track* track,
                      const Cfg& c_in, FitAgg* agg = nullptr,
                      std::vector<DumpRow>* dump = nullptr,
                      int32_t dump_leaf_id = -1) {
    Cfg c_owned = c_in;
    if (lf.stream == 0 && !agg) {
        if (c_owned.s0_conf_k >= 0) c_owned.conf_k = c_owned.s0_conf_k;
        if (c_owned.s0_w_primary >= 0)
            c_owned.w_primary = c_owned.s0_w_primary;
        if (c_owned.s0_w_second >= 0)
            c_owned.w_second = c_owned.s0_w_second;
        if (c_owned.s0_w_isse >= 0) c_owned.w_isse = c_owned.s0_w_isse;
        if (c_owned.s0_soft_pb >= 0)
            c_owned.soft_pb = c_owned.s0_soft_pb;
        if (c_owned.s0_soft_pmb >= 0)
            c_owned.soft_pmb = c_owned.s0_soft_pmb;
        if (c_owned.s0_soft_lm >= 0)
            c_owned.soft_lm = c_owned.s0_soft_lm;
        if (c_owned.s0_isse_num >= 0)
            c_owned.isse_num = c_owned.s0_isse_num;
        if (c_owned.s0_ctx_num >= 0) c_owned.ctx_num = c_owned.s0_ctx_num;
        if (c_owned.s0_early_mult >= 0)
            c_owned.early_mult = c_owned.s0_early_mult;
        if (c_owned.s0_conf_k_primary >= -1)
            c_owned.conf_k_primary = c_owned.s0_conf_k_primary;
        if (c_owned.s0_conf_k_second >= -1)
            c_owned.conf_k_second = c_owned.s0_conf_k_second;
        if (c_owned.s0_conf_k_isse >= -1)
            c_owned.conf_k_isse = c_owned.s0_conf_k_isse;
    }
    const Cfg& c = c_owned;
    const bool enhanced = c.mode >= 1;
    const bool cross_enabled =
        (c.mode == 2 || c.mode == 3) && track && lf.stream == 1;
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
    const bool need_feat = agg || c.feat_delta >= 0 ||
                           c.feat_delta2 >= 0 || c.feat_delta3 >= 0;
    const bool need_wmax = need_feat || c.lm_window != 8;
    std::vector<uint8_t> wmax2, wmax4, wmax8, wmax16, wmax32;
    std::vector<uint8_t> lmax8, rmax8;
    if (need_wmax) {
        wmax2 = window_max_bw(bw, 2);
        wmax4 = window_max_bw(bw, 4);
        wmax8 = window_max_bw(bw, 8);
        wmax16 = window_max_bw(bw, 16);
        wmax32 = window_max_bw(bw, 32);
        lmax8.assign(n, 0); rmax8.assign(n, 0);
        for (size_t i = 0; i < n; ++i) {
            int l = 0, r = 0;
            for (int j = 1; j <= 8; ++j) {
                if (i >= (size_t)j) l = std::max(l, bw[i - j]);
                if (i + j < n) r = std::max(r, bw[i + j]);
            }
            lmax8[i] = (uint8_t)l; rmax8[i] = (uint8_t)r;
        }
    }
    ResolvedTables rt;
    if (!agg && c.needs_fit()) rt = resolve_tables(c);
    const Warm* warm = rt.warm;
    AP ctx[24][2][2][2], ctx2[24][8], sse[24][16], cross[24][144];
    AP isse[24][16][8], cross_lagm[24][17], cross_lagp[24][17];
    for (int b = 0; b < 24; ++b)
        for (int pb = 0; pb < 16; ++pb) {
            sse[b][pb].set_p((uint32_t)(pb * 2048 + 1024));
            for (int h = 0; h < 8; ++h)
                isse[b][pb][h].set_p((uint32_t)(pb * 2048 + 1024));
        }
    if (warm && (c.warm & 1))
        for (int b = 0; b < 24; ++b)
            for (int s = 0; s < 2; ++s)
                for (int p = 0; p < 2; ++p)
                    for (int x = 0; x < 2; ++x)
                        ctx[b][s][p][x].set_p(warm->ctx[b][s * 4 + p * 2 + x]);
    if (warm && (c.warm & 2))
        for (int b = 0; b < 24; ++b)
            for (int j = 0; j < 8; ++j) ctx2[b][j].set_p(warm->ctx2[b][j]);
    if (warm && (c.warm & 64))
        for (int b = 0; b < 24; ++b)
            for (int j = 0; j < 16; ++j) sse[b][j].set_p(warm->sse[b][j]);
    if (warm && (c.warm & 4))
        for (int b = 0; b < 24; ++b)
            for (int pb = 0; pb < 16; ++pb)
                for (int h = 0; h < 8; ++h)
                    isse[b][pb][h].set_p(warm->isse[b][pb][h]);
    if (warm && (c.warm & 128) && c.cross_key == 7)
        for (int b = 0; b < 24; ++b)
            for (int j = 0; j < 65; ++j)
                cross[b][j].set_p(warm->cross7[b][j]);
    else if (warm && (c.warm & 8))
        for (int b = 0; b < 24; ++b)
            for (int j = 0; j < 144; ++j) {
                int src = j < 17 ? j : 16;
                if (c.cross_key == 1) src = std::min(7, j / 2) * 2 + (j & 1);
                if (c.cross_key >= 2 && j < 32) src = j / 2;
                cross[b][j].set_p(warm->cross[b][src]);
            }
    CountState cs_ctx[24][8], cs_ctx2[24][8];
    const bool cs_general = c.cs_general || (warm && (c.warm & 16));
    if (warm && (c.warm & 16)) {
        double k = c.cs_warm_k_milli / 1000.0;
        for (int b = 0; b < 24; ++b)
            for (int j = 0; j < 8; ++j) {
                cs_ctx[b][j].q1 = (int32_t)std::llround(
                    warm->cs_ctx_freq[b][j] * k * 256);
                cs_ctx[b][j].q0 = (int32_t)std::llround(k * 256) -
                                  cs_ctx[b][j].q1;
                cs_ctx2[b][j].q1 = (int32_t)std::llround(
                    warm->cs_ctx2_freq[b][j] * k * 256);
                cs_ctx2[b][j].q0 = (int32_t)std::llround(k * 256) -
                                   cs_ctx2[b][j].q1;
                cs_ctx[b][j].c1 = (uint16_t)(cs_ctx[b][j].q1 >> 8);
                cs_ctx[b][j].c0 = (uint16_t)(cs_ctx[b][j].q0 >> 8);
                cs_ctx2[b][j].c1 = (uint16_t)(cs_ctx2[b][j].q1 >> 8);
                cs_ctx2[b][j].c0 = (uint16_t)(cs_ctx2[b][j].q0 >> 8);
            }
    }
    uint16_t hist_ctx[24][8] = {};
    uint8_t last_ctx[24][8] = {};
    int32_t iw0[512], iw1[512];
    for (int i = 0; i < 512; ++i) { iw0[i] = 65536; iw1[i] = 0; }
    if (warm && (c.warm & 32))
        for (int i = 0; i < 512; ++i) {
            iw0[i] = warm->iw0[i]; iw1[i] = warm->iw1[i];
        }
    bool iw_seen[512] = {};
    // Sigmoid LUTs at shift 3/5 (shipped is shift 4).
    static uint16_t sig_lut[3][16385];
    static bool sig_init = [] {
        for (int s = 0; s < 3; ++s) {
            int shift = 3 + s;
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
    auto sigmoid = [&](int64_t a_q12) {
        a_q12 = std::max<int64_t>(-32768, std::min<int64_t>(32768, a_q12));
        if (c.logit_shift == 4 && !c.sigmoid_interp)
            return (int)flitzsound::detail::kSigmoidQ15[(a_q12 >> 4) + 2048];
        int shift = c.logit_shift;
        int half = 32768 >> shift;
        int idx = (int)(a_q12 >> shift) + half;
        int s = shift - 3;
        int v0 = sig_lut[s][std::max(0, std::min(2 * half, idx))];
        if (!c.sigmoid_interp) return v0;
        int v1 = sig_lut[s][std::max(0, std::min(2 * half, idx + 1))];
        int frac = (int)(a_q12 & ((1 << shift) - 1));
        return v0 + (v1 - v0) * frac / (1 << shift);
    };
    // Cross residual accessors.
    const std::vector<uint64_t>* czv = nullptr;
    const std::vector<char>* ckv = nullptr;
    if (cross_enabled) {
        auto it = track->cross_z.find(lf.frame);
        if (it != track->cross_z.end()) {
            czv = &it->second;
            ckv = &track->cross_known.at(lf.frame);
        }
    }
    auto cross_at = [&](size_t idx, uint64_t& cz) {
        if (!czv || idx >= czv->size() || !(*ckv)[idx]) return false;
        cz = (*czv)[idx];
        return true;
    };
    BinaryRangeEncoder enc;
    enc.reserve(n);
    std::vector<uint8_t> sig(n, 0);
    WindowMax wm;
    const int leaf_class = max_plane <= 10 ? 0 : max_plane <= 13 ? 1
                           : max_plane <= 16 ? 2 : 3;
    auto tbl_for = [&](int w, int k_override) {
        int k = k_override >= 0 ? k_override : c.conf_k;
        return conf_table(w, k, c.conf_pow);
    };
    const std::vector<int>* tbl_prim = tbl_for(c.w_primary,
                                               c.conf_k_primary);
    const std::vector<int>* tbl_second = tbl_for(c.w_second,
                                                 c.conf_k_second);
    const std::vector<int>* tbl_isse = tbl_for(c.w_isse,
                                               c.conf_k_isse);
    // Possible cross weights (class overrides), small linear set.
    struct CrossTbl { int w; const std::vector<int>* t; };
    CrossTbl cross_tbls[8];
    int n_cross_tbls = 0;
    for (int w : {c.w_cross, c.cross_w_maghi, c.cross_w_mag0,
                  c.cross_w_bit1, c.cross_w_sig1, c.cross_w_hi,
                  c.cross_w_unknown}) {
        if (w < 0) continue;
        bool dup = false;
        for (int j = 0; j < n_cross_tbls; ++j)
            if (cross_tbls[j].w == w) dup = true;
        if (!dup && n_cross_tbls < 8)
            cross_tbls[n_cross_tbls++] = {w, tbl_for(w, c.conf_k_cross)};
    }
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        wm.reset(bw, 8);
        // Significance density W8 (feature 9) sliding sum.
        int dens = 0;
        std::vector<uint8_t> sig_plane;
        if (need_feat) {
            sig_plane = sig;  // higher-plane significance snapshot
            for (int j = 1; j <= 8 && j < (int)n; ++j)
                dens += sig_plane[j];
        }
        // Local-max mantissa: sliding max of higher values W8.
        const bool need_lmfrac = agg || c.soft_lm ||
            c.feat_delta == 20 || c.feat_delta2 == 20 ||
            c.feat_delta3 == 20;
        std::deque<int> hdeque;
        auto hval = [&](int j) { return z[j] >> (plane + 1); };
        if (need_lmfrac)
            for (int j = 1; j <= 8 && j < (int)n; ++j) {
                while (!hdeque.empty() && hval(hdeque.back()) <= hval(j))
                    hdeque.pop_back();
                hdeque.push_back(j);
            }
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < n; ++i) {
            const int bit = (int)((z[i] >> plane) & 1u);
            const int self_sig = sig[i];
            const int next_sig = i + 1 < n ? sig[i + 1] : 0;
            const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
            AP& prob = ctx[bucket][self_sig][prev_sig][next_sig];
            const uint64_t prev_higher = prev_z >> (plane + 1);
            const int pmb = std::min(7, std::bit_width(prev_higher));
            AP& second = ctx2[bucket][pmb];
            const int pb = std::min(15, (int)(prob.p1 >> 11));
            AP& sse_prob = sse[bucket][pb];
            const int lm = wm.bucket(plane);
            const int lm_w = need_wmax
                ? std::max(0, std::min(7, (int)(c.lm_window == 2 ? wmax2[i]
                    : c.lm_window == 4 ? wmax4[i]
                    : c.lm_window == 16 ? wmax16[i]
                    : c.lm_window == 32 ? wmax32[i] : wmax8[i])
                    - plane - 1))
                : lm;
            const int lm_frac = need_lmfrac && !hdeque.empty()
                ? mantissa_frac_q8(hval(hdeque.front())) : 0;
            // Cross state.
            uint64_t cz = 0;
            const bool cross_known = cross_enabled &&
                cross_at(lf.seg_off + lf.warmup + i, cz);
            const uint64_t cross_higher = cz >> (plane + 1);
            const int cross_mag_raw = std::bit_width(cross_higher);
            const int cross_mag = std::min(7, cross_mag_raw);
            const int cross_bit = (int)((cz >> plane) & 1u);
            const int cb = cross_known ? cross_mag * 2 + cross_bit : 16;
            int cross_ctx_idx = cb;
            if (c.cross_key == 1)
                cross_ctx_idx = cross_known
                    ? std::min(15, cross_mag_raw) * 2 + cross_bit : 32;
            else if (c.cross_key == 2)
                cross_ctx_idx = cross_known ? cb * 2 + self_sig : 32;
            else if (c.cross_key == 3)
                cross_ctx_idx = cross_known ? cb * 2 + (lm >= 4) : 32;
            else if (c.cross_key == 4)
                cross_ctx_idx = cross_known
                    ? cb * 2 + (int)(cz & 1u) : 32;
            else if (c.cross_key == 6)
                cross_ctx_idx = cross_known
                    ? (std::min(15, cross_mag_raw) * 2 + cross_bit) * 2 +
                          (int)(cz & 1u)
                    : 64;
            else if (c.cross_key == 7)
                cross_ctx_idx = cross_known
                    ? (std::min(15, cross_mag_raw) * 2 + cross_bit) * 2 +
                          self_sig
                    : 64;
            else if (c.cross_key == 8)
                cross_ctx_idx = cross_known ? cb * 2 + self_sig : 32;
            else if (c.cross_key == 9)
                cross_ctx_idx = cross_known
                    ? (std::min(15, cross_mag_raw) * 2 + cross_bit) * 2 +
                          (lm >= 4)
                    : 64;
            else if (c.cross_key == 10)
                cross_ctx_idx = cross_known
                    ? ((std::min(15, cross_mag_raw) * 2 + cross_bit) * 2 +
                       self_sig) * 2 + prev_sig
                    : 128;
            else if (c.cross_key == 11)
                cross_ctx_idx = cross_known
                    ? ((std::min(15, cross_mag_raw) * 2 + cross_bit) * 2 +
                       self_sig) * 2 + (lm >= 4)
                    : 128;
            else if (c.cross_key == 12)
                cross_ctx_idx = cross_known
                    ? ((std::min(15, cross_mag_raw) * 2 + cross_bit) * 2 +
                       self_sig) * 2 + (int)(cz & 1u)
                    : 128;
            else if (c.cross_key == 13)
                cross_ctx_idx = cross_known
                    ? (std::min(15, cross_mag_raw) * 2 + cross_bit) * 4 +
                          cidx / 2
                    : 128;
            AP* isse_prob = nullptr;
            AP* isse_prob2 = nullptr;
            int soft_pb_frac = 0;
            AP* cross_prob = nullptr;
            AP* cross_prob2 = nullptr;
            int soft_cross_frac = 0;
            AP* lagm_prob = nullptr;
            AP* lagp_prob = nullptr;
            int p_mix;
            int sid = 0;
            int32_t ix_q12 = 0;
            int p_primary = 0, p_second = 0, p_isse = 0, p_cross = 0;
            const int cs_alpha = rate_num(c.cs_alpha_milli,
                self_sig ? c.cs_alpha_sig1
                         : (bucket >= 12 ? c.cs_alpha_hi : -1));
            if (!enhanced) {
                p_mix = (int)((2 * prob.p1 + second.p1 + sse_prob.p1) >> 2);
            } else {
                isse_prob = &isse[bucket][pb][hist_ctx[bucket][cidx] & 7];
                p_isse = (int)isse_prob->p1;
                if (c.soft_pb && pb < 15) {
                    soft_pb_frac = (int)((prob.p1 & 2047) >> 3);  // Q8
                    isse_prob2 =
                        &isse[bucket][pb + 1][hist_ctx[bucket][cidx] & 7];
                    p_isse = ((256 - soft_pb_frac) * p_isse +
                              soft_pb_frac * (int)isse_prob2->p1) >> 8;
                }
                p_primary = cs_general
                    ? cs_ctx[bucket][cidx].prob_general(cs_alpha, c)
                    : cs_ctx[bucket][cidx].prob_exact();
                if (c.soft_pmb && pmb < 7) {
                    int f = mantissa_frac_q8(prev_higher);
                    int pa = cs_ctx2[bucket][pmb].prob_general(cs_alpha, c);
                    int pbv = cs_ctx2[bucket][pmb + 1].prob_general(
                        cs_alpha, c);
                    p_second = ((256 - f) * pa + f * pbv) >> 8;
                } else {
                    p_second = cs_general
                        ? cs_ctx2[bucket][pmb].prob_general(cs_alpha, c)
                        : cs_ctx2[bucket][pmb].prob_exact();
                }
                int64_t wsum = 0, psum = 0;
                auto add_comp = [&](int p, int w, uint32_t visits,
                                    int k_override = -1,
                                    const std::vector<int>* tbl = nullptr) {
                    int k = k_override >= 0 ? k_override : c.conf_k;
                    if (tbl && visits < tbl->size()) {
                        w = (*tbl)[visits];
                    } else if (k > 0) {
                        int64_t num = (int64_t)visits, den = visits + k;
                        if (c.conf_pow == 2) {
                            num = num * num; den = den * den;
                        }
                        w = (int)((int64_t)w * num / den);
                        if (c.conf_pow == 1 && num > 0) {
                            // sqrt evidence: w*sqrt(visits/(visits+k))
                            double base = (double)w * den / num;
                            w = (int)(base * std::sqrt((double)num / den));
                        }
                    }
                    psum += (int64_t)w * p;
                    wsum += w;
                };
                uint32_t prim_visits = cs_general
                    ? (uint32_t)(cs_ctx[bucket][cidx].total_q() >> 8)
                    : (uint32_t)cs_ctx[bucket][cidx].total();
                uint32_t sec_visits = cs_general
                    ? (uint32_t)(cs_ctx2[bucket][pmb].total_q() >> 8)
                    : (uint32_t)cs_ctx2[bucket][pmb].total();
                add_comp(p_primary, c.w_primary, prim_visits, c.conf_k_primary, tbl_prim);
                add_comp(p_second, c.w_second, sec_visits, c.conf_k_second, tbl_second);
                add_comp(p_isse, c.w_isse, isse_prob->visits, c.conf_k_isse, tbl_isse);
                if (cross_enabled) {
                    cross_prob = &cross[bucket][cross_ctx_idx];
                    p_cross = (int)cross_prob->p1;
                    if (c.soft_cross && cross_known &&
                        ((c.cross_key == 0 && cross_mag < 7) ||
                         (c.cross_key == 1 && cross_mag_raw < 15) ||
                         (c.cross_key == 8 && cross_mag < 7) ||
                         (c.cross_key >= 7 && cross_mag_raw < 15))) {
                        soft_cross_frac = mantissa_frac_q8(cross_higher);
                        cross_prob2 = &cross[bucket][cross_ctx_idx +
                            (c.cross_key >= 10 ? 8
                             : c.cross_key >= 7 ? 4 : 2)];
                        p_cross = ((256 - soft_cross_frac) * p_cross +
                                   soft_cross_frac *
                                       (int)cross_prob2->p1) >> 8;
                    }
                    int wc = c.w_cross;
                    if (!cross_known && c.cross_w_unknown >= 0)
                        wc = c.cross_w_unknown;
                    if (cross_known && cross_mag >= 4 &&
                        c.cross_w_maghi >= 0) wc = c.cross_w_maghi;
                    if (cross_known && cross_mag == 0 &&
                        c.cross_w_mag0 >= 0) wc = c.cross_w_mag0;
                    if (cross_known && cross_bit && c.cross_w_bit1 >= 0)
                        wc = c.cross_w_bit1;
                    if (self_sig && c.cross_w_sig1 >= 0) wc = c.cross_w_sig1;
                    if (bucket >= 12 && c.cross_w_hi >= 0) wc = c.cross_w_hi;
                    const std::vector<int>* tbl_cross = nullptr;
                    for (int j = 0; j < n_cross_tbls; ++j)
                        if (cross_tbls[j].w == wc)
                            tbl_cross = cross_tbls[j].t;
                    add_comp(p_cross, wc, cross_prob->visits,
                             c.conf_k_cross, tbl_cross);
                    if (c.cross_key == 5) {
                        uint64_t lcz = 0;
                        int lcb = 16, rcb = 16;
                        if (i > 0 && cross_at(lf.seg_off + lf.warmup + i - 1,
                                              lcz))
                            lcb = std::min(7, std::bit_width(
                                      lcz >> (plane + 1))) * 2 +
                                  (int)((lcz >> plane) & 1u);
                        if (cross_at(lf.seg_off + lf.warmup + i + 1, lcz))
                            rcb = std::min(7, std::bit_width(
                                      lcz >> (plane + 1))) * 2 +
                                  (int)((lcz >> plane) & 1u);
                        lagm_prob = &cross_lagm[bucket][lcb];
                        lagp_prob = &cross_lagp[bucket][rcb];
                        add_comp((int)lagm_prob->p1, c.cross_lag_w,
                                 lagm_prob->visits);
                        add_comp((int)lagp_prob->p1, c.cross_lag_w,
                                 lagp_prob->visits);
                    }
                }
                p_mix = wsum ? (int)((psum + (c.mix_round ? wsum / 2 : 0)) /
                                     wsum)
                             : 16384;
                p_mix = std::max(1, std::min(32767, p_mix));
                if (!c.logit_off) {
                    sid = cs_ctx[bucket][cidx].state_id(
                        last_ctx[bucket][cidx]);
                    iw_seen[sid] = true;
                    ix_q12 = flitzsound::detail::kLogitQ12[p_mix];
                    if (c.logit_quant > 1)
                        ix_q12 = ix_q12 / c.logit_quant * c.logit_quant;
                    int64_t a_q12 = ((int64_t)iw0[sid] * ix_q12 >> 16) +
                                    (iw1[sid] >> 4);
                    p_mix = sigmoid(a_q12);
                }
            }
            const int p_logit = p_mix;
            int p_final;
            int p_corr_shipped = p_logit;
            if (!enhanced) {
                p_final = p_mix;
            } else {
                const int pb32 = p_logit >> 10;
                int d_corr_q = flitzsound::detail::kCorrectionDeltaQ
                    [pb32][bucket][self_sig];
                int d_lm_q = cross_enabled
                    ? flitzsound::detail::kCrossLocalMaxDeltaQ
                          [pb32][bucket][self_sig][lm_w]
                    : flitzsound::detail::kLocalMaxDeltaQ
                          [pb32][bucket][self_sig][lm_w];
                p_corr_shipped = odds_scale_q(p_logit, d_corr_q);
                const int sc = cross_enabled ? 1 : 0;
                if (c.table_mode == 1 || c.table_mode == 2) {
                    int tpb = rt.table_prob == 64 ? p_logit >> 9 : pb32;
                    int tlm = std::min(rt.table_lm - 1,
                                       std::max(0, wm.cur_max - plane - 1));
                    int idx = (((sc * rt.table_prob + tpb) * 24 + bucket) *
                               2 + self_sig) * rt.table_lm + tlm;
                    p_final = odds_scale_delta(p_logit,
                                               (*rt.table)[idx], c);
                } else if (c.table_mode == 3) {
                    int idx = ((sc * 64 + (p_logit >> 9)) * 24 + bucket) *
                              2 + self_sig;
                    int p_corr = odds_scale_delta(p_logit,
                                                  (*rt.table)[idx], c);
                    p_final = odds_scale_q(p_corr, d_lm_q);
                } else if (c.table_mode == 4 || c.table_mode == 5) {
                    int tpb = rt.table_prob == 64 ? p_logit >> 9 : pb32;
                    int tlm = std::min(rt.table_lm - 1,
                                       std::max(0, wm.cur_max - plane - 1));
                    int idx = (((sc * rt.table_prob + tpb) * 24 + bucket) *
                               2 + self_sig) * rt.table_lm + tlm;
                    p_final = odds_scale_delta(p_corr_shipped,
                                               (*rt.table)[idx], c);
                } else if (c.soft_corr || c.soft_lm || c.combine_delta) {
                    int d_corr_milli = d_corr_q * 125 / 8;
                    int d_lm_milli = d_lm_q * 125 / 8;
                    if (c.soft_corr && pb32 < 31) {
                        int d2 = flitzsound::detail::kCorrectionDeltaQ
                            [pb32 + 1][bucket][self_sig] * 125 / 8;
                        int f = (p_logit & 1023) >> 2;  // Q8
                        d_corr_milli = ((256 - f) * d_corr_milli +
                                        f * d2) >> 8;
                    }
                    if (c.soft_lm && lm_w < 7) {
                        int d2q = cross_enabled
                            ? flitzsound::detail::kCrossLocalMaxDeltaQ
                                  [pb32][bucket][self_sig][lm_w + 1]
                            : flitzsound::detail::kLocalMaxDeltaQ
                                  [pb32][bucket][self_sig][lm_w + 1];
                        int d2 = d2q * 125 / 8;
                        d_lm_milli = ((256 - lm_frac) * d_lm_milli +
                                      lm_frac * d2) >> 8;
                    }
                    if (c.odds512) {
                        int dc = d_corr_q * 8, dl = d_lm_q * 8;
                        if (c.soft_corr && pb32 < 31) {
                            int d2 = flitzsound::detail::
                                kCorrectionDeltaQ[pb32 + 1][bucket]
                                                 [self_sig] * 8;
                            int f = (p_logit & 1023) >> 2;
                            dc = ((256 - f) * dc + f * d2) >> 8;
                        }
                        if (c.soft_lm && lm_w < 7) {
                            int d2q = cross_enabled
                                ? flitzsound::detail::
                                      kCrossLocalMaxDeltaQ[pb32][bucket]
                                                          [self_sig]
                                                          [lm_w + 1]
                                : flitzsound::detail::kLocalMaxDeltaQ
                                      [pb32][bucket][self_sig][lm_w + 1];
                            dl = ((256 - lm_frac) * dl +
                                  lm_frac * d2q * 8) >> 8;
                        }
                        p_final = c.combine_delta
                            ? odds_scale_512(p_logit, dc + dl)
                            : odds_scale_512(
                                  odds_scale_512(p_logit, dc), dl);
                    } else
                    p_final = c.combine_delta
                        ? odds_scale_milli(p_logit,
                                           d_corr_milli + d_lm_milli, c)
                        : odds_scale_milli(
                              odds_scale_milli(p_logit, d_corr_milli, c),
                              d_lm_milli, c);
                } else {
                    p_final = odds_scale_q(p_corr_shipped, d_lm_q);
                }
            }
            // Feature values (training aggregates / delta stages).
            int feat[kFeatCount] = {};
            if (need_feat && enhanced) {
                auto lmb = [&](const std::vector<uint8_t>& wmarr,
                               int cap) {
                    return std::max(0, std::min(cap,
                        (int)wmarr[i] - plane - 1));
                };
                feat[0] = lm;
                feat[1] = std::max(0, std::min(15, wm.cur_max - plane - 1));
                feat[2] = lmb(wmax2, 7);
                feat[3] = lmb(wmax4, 7);
                feat[4] = lmb(wmax16, 7);
                feat[5] = lmb(wmax32, 7);
                feat[6] = std::max(0, std::min(7, (int)lmax8[i] - plane - 1));
                feat[7] = std::max(0, std::min(7, (int)rmax8[i] - plane - 1));
                feat[8] = std::max(0, std::min(8,
                    (int)lmax8[i] - (int)rmax8[i] + 4));
                feat[9] = std::min(8, dens / 2);
                feat[10] = pmb;
                feat[11] = i + 1 < n
                    ? std::min(7, std::bit_width(z[i + 1] >> (plane + 1)))
                    : 0;
                feat[12] = prev_sig + 2 * next_sig;
                feat[13] = cross_enabled ? cb : 16;
                feat[14] = cross_known
                    ? std::min(15, cross_mag_raw) * 2 + cross_bit : 32;
                feat[15] = cross_known
                    ? (int)(cz & 1u) * 8 + cross_mag : 16;
                feat[16] = cross_known
                    ? cross_bit + 2 * (int)((cz >> (plane + 1)) & 1u) +
                          4 * (plane > 0 ? (int)((cz >> (plane - 1)) & 1u)
                                         : 0)
                    : 8;
                uint64_t lcz = 0;
                feat[17] = 16; feat[18] = 16;
                if (cross_enabled && i > 0 &&
                    cross_at(lf.seg_off + lf.warmup + i - 1, lcz))
                    feat[17] = std::min(7, std::bit_width(
                                   lcz >> (plane + 1))) * 2 +
                               (int)((lcz >> plane) & 1u);
                if (cross_enabled &&
                    cross_at(lf.seg_off + lf.warmup + i + 1, lcz))
                    feat[18] = std::min(7, std::bit_width(
                                   lcz >> (plane + 1))) * 2 +
                               (int)((lcz >> plane) & 1u);
                feat[19] = cross_known
                    ? mantissa_frac_q8(cross_higher) >> 6 : 4;
                feat[20] = lm_frac >> 6;
                feat[21] = (int)(i * 4 / n);
                feat[22] = leaf_class;
                feat[23] = std::min(15, max_plane - plane);
                feat[24] = (p_logit & 1023) >> 8;
                feat[25] = std::min(7, std::bit_width(
                    (uint32_t)cs_ctx[bucket][cidx].total()));
                feat[26] = std::min(7, std::bit_width(
                    isse_prob ? isse_prob->visits : 0u));
                feat[27] = std::min(7, std::bit_width(
                    cross_prob ? cross_prob->visits : 0u));
                feat[28] = hist_ctx[bucket][cidx] & 7;
                feat[29] = std::min(3, (int)cs_ctx[bucket][cidx].c0) * 4 +
                           std::min(3, (int)cs_ctx[bucket][cidx].c1);
                feat[30] = std::min(7, wm.counts[wm.cur_max]);
                const int sc = cross_enabled ? 1 : 0;
                const int pb32 = p_final >> 10;
                const int feat_ids[3] = {c.feat_delta, c.feat_delta2,
                                         c.feat_delta3};
                for (int t = 0; t < 3; ++t) {
                    int fid = feat_ids[t];
                    if (fid < 0 || !rt.feat[t]) continue;
                    int idx = (((sc * 32 + pb32) * 24 + bucket) * 2 +
                               self_sig) * kFeatSize[fid] + feat[fid];
                    p_final = odds_scale_delta(p_final,
                                               (*rt.feat[t])[idx], c);
                }
                if (agg) {
                    const int pb64 = p_logit >> 9;
                    const int lm16 = feat[1];
                    auto add_agg = [&](Agg& a, int p) {
                        ++a.n; a.ones += bit; a.psum += p / 32768.0;
                    };
                    for (int f = 0; f < kFeatCount; ++f) {
                        int idx = (((sc * 32 + (p_final >> 10)) * 24 +
                                    bucket) * 2 + self_sig) *
                                      kFeatSize[f] + feat[f];
                        // p_final here is the shipped final (agg pass
                        // runs the default cfg).
                        add_agg(agg->feat[f][idx], p_final);
                    }
                    add_agg(agg->combined[(((sc * 64 + pb64) * 24 + bucket) *
                                           2 + self_sig) * 16 + lm16],
                            p_logit);
                    add_agg(agg->corr[((sc * 64 + pb64) * 24 + bucket) * 2 +
                                      self_sig], p_logit);
                    add_agg(agg->lm[(((sc * 64 + pb64) * 24 + bucket) * 2 +
                                     self_sig) * 16 + lm16],
                            p_corr_shipped);
                    agg->ctx_n[bucket][cidx]++;
                    agg->ctx_1[bucket][cidx] += bit;
                    agg->ctx2_n[bucket][pmb]++;
                    agg->ctx2_1[bucket][pmb] += bit;
                    agg->sse_n[bucket][pb]++;
                    agg->sse_1[bucket][pb] += bit;
                    int h = hist_ctx[bucket][cidx] & 7;
                    agg->isse_n[bucket][pb][h]++;
                    agg->isse_1[bucket][pb][h] += bit;
                    if (cross_prob) {
                        agg->cross_n[bucket][cb]++;
                        agg->cross_1[bucket][cb] += bit;
                        int k7 = cross_known
                            ? (std::min(15, cross_mag_raw) * 2 +
                               cross_bit) * 2 + self_sig
                            : 64;
                        agg->cross7_n[bucket][k7]++;
                        agg->cross7_1[bucket][k7] += bit;
                    }
                }
            }
            if (c.p_quant > 1)
                p_final = (p_final + c.p_quant / 2) / c.p_quant * c.p_quant;
            p_final = std::max(c.p_floor,
                               std::min(32768 - c.p_floor, p_final));
            enc.encode_bit(bit, (uint32_t)p_final);
            if (dump)
                dump->push_back({(uint16_t)p_final, (uint8_t)bit, 0,
                                 dump_leaf_id});
            // ---- updates ----
            const int asym0 = c.asym0, asym1 = c.asym1;
            if (c.frac) {
                int ctxn = rate_num(4, c.ctx_num);
                if (self_sig) ctxn = rate_num(ctxn, c.ctx_num_sig1);
                prob.update_frac(bit, apply_mults(ctxn, 256,
                                                  prob.visits, c),
                                 256, c);
                second.update_frac(bit, apply_mults(4, 256,
                                                    second.visits, c),
                                   256, c);
                sse_prob.update_frac(bit, apply_mults(4, 256,
                                                      sse_prob.visits, c),
                                     256, c);
            } else {
                const int rate = enhanced ? 6 : 5;
                prob.update_shift(bit, rate);
                second.update_shift(bit, rate);
                sse_prob.update_shift(bit, rate);
            }
            if (enhanced) {
                const int a0 = c.isse_asym0 >= 0 ? c.isse_asym0 : asym0;
                const int a1 = c.isse_asym1 >= 0 ? c.isse_asym1 : asym1;
                if (c.frac) {
                    int num = rate_num(8, c.isse_num);
                    if (bucket < 6) num = rate_num(num, c.isse_num_lo);
                    if (bucket >= 12) num = rate_num(num, c.isse_num_hi);
                    if (pb <= 1 || pb >= 14)
                        num = rate_num(num, c.isse_num_pbext);
                    if (lm >= 4) num = rate_num(num, c.isse_num_lmhi);
                    if (self_sig) num = rate_num(num, c.isse_num_sig1);
                    const int isse_rate = apply_mults(num, bit ? a1 : a0,
                                                      isse_prob->visits, c);
                    if (isse_prob2) {
                        isse_prob->update_frac(bit, isse_rate,
                                               256 - soft_pb_frac, c);
                        isse_prob2->update_frac(bit, isse_rate, soft_pb_frac, c);
                    } else {
                        isse_prob->update_frac(bit, isse_rate, 256, c);
                    }
                } else {
                    isse_prob->update_shift(bit, 5);
                }
                if (cross_prob) {
                    const int ca0 = c.cross_asym0 >= 0 ? c.cross_asym0
                                                       : asym0;
                    const int ca1 = c.cross_asym1 >= 0 ? c.cross_asym1
                                                       : asym1;
                    if (c.frac) {
                        int num = rate_num(8, c.cross_num);
                        if (bucket >= 12)
                            num = rate_num(num, c.cross_num_hi);
                        if (cross_known && cross_mag >= 4)
                            num = rate_num(num, c.cross_num_maghi);
                        if (cross_known && cross_mag == 0)
                            num = rate_num(num, c.cross_num_mag0);
                        if (cross_known && cross_bit)
                            num = rate_num(num, c.cross_num_bit1);
                        if (self_sig)
                            num = rate_num(num, c.cross_num_sig1);
                        const int cross_rate = apply_mults(num, bit ? ca1 : ca0,
                                                           cross_prob->visits, c);
                        if (cross_prob2) {
                            cross_prob->update_frac(
                                bit, cross_rate, 256 - soft_cross_frac, c);
                            cross_prob2->update_frac(
                                bit, cross_rate, soft_cross_frac, c);
                        } else {
                            cross_prob->update_frac(bit, cross_rate, 256, c);
                        }
                        if (lagm_prob) lagm_prob->update_frac(bit, cross_rate, 256, c);
                        if (lagp_prob) lagp_prob->update_frac(bit, cross_rate, 256, c);
                    } else {
                        cross_prob->update_shift(bit, 5);
                        if (lagm_prob) lagm_prob->update_shift(bit, 5);
                        if (lagp_prob) lagp_prob->update_shift(bit, 5);
                    }
                }
                if (!c.logit_off) {
                    const int64_t err_q12 = (p_logit >> 3) -
                                            (bit ? 4096 : 0);
                    int64_t mult = (int64_t)(self_sig ? c.lr_mult_sig1
                                                      : 256) *
                                   (bucket >= 12 ? c.lr_mult_hi : 256) /
                                   256;
                    mult = mult * (bit ? c.lr_asym1 : c.lr_asym0) / 256;
                    auto divr = [&](int64_t num, int64_t den) {
                        if (!c.iw_round) return num / den;
                        return num >= 0 ? (num + den / 2) / den
                                        : -((-num + den / 2) / den);
                    };
                    if (mult == 256 && c.lr_den == 50 && !c.iw_round) {
                        iw1[sid] -= (int32_t)(err_q12 * 1024 / 12800);
                        iw0[sid] -= (int32_t)(err_q12 * ix_q12 * 256 /
                                              13107200LL);
                    } else {
                        iw1[sid] -= (int32_t)divr(err_q12 * 4 * mult,
                                                  (int64_t)c.lr_den * 256);
                        iw0[sid] -= (int32_t)divr(
                            err_q12 * ix_q12 * mult,
                            1024LL * c.lr_den * 256);
                    }
                    iw0[sid] = std::max(0, std::min(c.iw_clamp, iw0[sid]));
                    iw1[sid] = std::max(-c.iw_clamp,
                                        std::min(c.iw_clamp, iw1[sid]));
                }
                int cap = c.cs_cap;
                if (bucket < 6 && c.cs_cap_lo >= 0) cap = c.cs_cap_lo;
                if (bucket >= 12 && c.cs_cap_hi >= 0) cap = c.cs_cap_hi;
                if (self_sig && c.cs_cap_sig1 >= 0) cap = c.cs_cap_sig1;
                if (cs_general) {
                    cs_ctx[bucket][cidx].update_general(bit, 256, cap, c);
                    if (c.soft_pmb && pmb < 7) {
                        int f = mantissa_frac_q8(prev_higher);
                        cs_ctx2[bucket][pmb].update_general(
                            bit, 256 - f, cap, c);
                        cs_ctx2[bucket][pmb + 1].update_general(
                            bit, f, cap, c);
                    } else {
                        cs_ctx2[bucket][pmb].update_general(bit, 256, cap,
                                                            c);
                    }
                } else {
                    cs_ctx[bucket][cidx].update_exact(bit, cap);
                    cs_ctx2[bucket][pmb].update_exact(bit, cap);
                }
                last_ctx[bucket][cidx] = (uint8_t)bit;
                hist_ctx[bucket][cidx] = (uint16_t)(
                    ((hist_ctx[bucket][cidx] << 1) | bit) & 0xFFFF);
            }
            if (bit) sig[i] = 1;
            prev_sig = sig[i];
            prev_z = z[i];
            wm.advance(bw, (int)i);
            if (need_feat) {
                // density window slide: centre i -> i+1
                if (i >= 8) dens -= sig_plane[i - 8];
                dens += sig_plane[i];
                if (i + 1 < n) dens -= sig_plane[i + 1];
                if (i + 9 < n) dens += sig_plane[i + 9];
            }
            if (need_lmfrac) {
                if (!hdeque.empty() && hdeque.front() == (int)i - 8)
                    hdeque.pop_front();
                if (!hdeque.empty() && hdeque.front() == (int)i + 1)
                    hdeque.pop_front();
                while (!hdeque.empty() &&
                       hval(hdeque.back()) <= hval((int)i))
                    hdeque.pop_back();
                hdeque.push_back((int)i);
                if (i + 9 < n) {
                    while (!hdeque.empty() &&
                           hval(hdeque.back()) <= hval((int)i + 9))
                        hdeque.pop_back();
                    hdeque.push_back((int)i + 9);
                }
                while (!hdeque.empty() &&
                       hdeque.front() < (int)i + 1 - 8)
                    hdeque.pop_front();
            }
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

// ---------------- table resolution ----------------
// Down-aggregate [2][64][24][2][16] to prob/lm dims (prob32 sums
// prob64 pairs; lm8 sums lm16 buckets >=7 into bucket 7).
std::vector<Agg> down_agg(const std::vector<Agg>& src, int prob,
                          int lm) {
    std::vector<Agg> dst(2 * prob * 24 * 2 * lm);
    for (int sc = 0; sc < 2; ++sc)
        for (int pb = 0; pb < 64; ++pb)
            for (int b = 0; b < 24; ++b)
                for (int s = 0; s < 2; ++s)
                    for (int l = 0; l < 16; ++l) {
                        const Agg& a = src[(((sc * 64 + pb) * 24 + b) * 2 +
                                            s) * 16 + l];
                        int dpb = prob == 64 ? pb : pb / 2;
                        int dlm = lm == 16 ? l : std::min(7, l);
                        Agg& d = dst[(((sc * prob + dpb) * 24 + b) * 2 +
                                      s) * lm + dlm];
                        d.n += a.n; d.ones += a.ones; d.psum += a.psum;
                    }
    return dst;
}
ResolvedTables resolve_tables(const Cfg& c) {
    ResolvedTables rt;
    if (c.warm) rt.warm = &get_warm(c);
    if (c.table_mode) {
        int prob = (c.table_mode == 2 || c.table_mode == 5) ? 64 : 32;
        int lm = (c.table_mode == 2 || c.table_mode == 5) ? 16 : 8;
        if (c.table_mode == 3) { prob = 64; lm = 1; }
        rt.table_prob = prob;
        rt.table_lm = lm;
        std::string key = "table" + std::to_string(c.table_mode) + "/" +
            std::to_string(c.table_alpha) + "/" +
            std::to_string(c.table_cap_milli) + "/" +
            std::to_string(c.table_step_milli);
        auto it = g_table_cache.find(key);
        if (it == g_table_cache.end()) {
            std::vector<Agg> agg;
            if (c.table_mode == 1 || c.table_mode == 2)
                agg = down_agg(g_fit.combined, prob, lm);
            else if (c.table_mode == 3)
                agg = g_fit.corr;
            else
                agg = down_agg(g_fit.lm, prob, lm);
            it = g_table_cache.emplace(
                key, deltas_from(agg, c.table_alpha,
                                 c.table_cap_milli,
                                 c.table_step_milli)).first;
        }
        rt.table = &it->second;
    }
    const int fids[3] = {c.feat_delta, c.feat_delta2, c.feat_delta3};
    for (int t = 0; t < 3; ++t) {
        if (fids[t] < 0) continue;
        std::string key = "feat" + std::to_string(fids[t]) + "/" +
            std::to_string(c.feat_alpha) + "/" +
            std::to_string(c.feat_cap_milli) + "/" +
            std::to_string(c.feat_step_milli);
        rt.feat[t] = &get_table(key, g_fit.feat[fids[t]], c.feat_alpha,
                                c.feat_cap_milli, c.feat_step_milli);
    }
    return rt;
}

// ---------------- other methods (exact) ----------------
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
int64_t arith_bits(const Leaf& lf) {
    struct AProb {
        uint32_t p1 = 16384;
        void update(int bit) {
            if (bit) {
                p1 += (32768 - p1) >> 5;
                if (p1 > 32767) p1 = 32767;
            } else {
                p1 -= p1 >> 5;
                if (!p1) p1 = 1;
            }
        }
    };
    AProb zero[28], sign[28], length_bit[28][12], suffix_bit[16];
    int64_t ema_q8 = 256;
    BinaryRangeEncoder enc;
    enc.reserve(lf.r.size());
    for (int64_t r : lf.r) {
        const uint64_t v = (uint64_t)(ema_q8 >> 8) + 1;
        const int b = std::min(27, std::bit_width(v) - 1);
        const int is_zero = r == 0 ? 1 : 0;
        enc.encode_bit(is_zero, zero[b].p1);
        zero[b].update(is_zero);
        if (!is_zero) {
            const int sign_bit = r < 0 ? 1 : 0;
            enc.encode_bit(sign_bit, sign[b].p1);
            sign[b].update(sign_bit);
            const uint64_t code_num = (uint64_t)(r >= 0 ? r : -r);
            const int length = std::bit_width(code_num) - 1;
            for (int i = 0; i < length; ++i) {
                AProb& ctx = length_bit[b][std::min(i, 11)];
                enc.encode_bit(0, ctx.p1);
                ctx.update(0);
            }
            AProb& ctx = length_bit[b][std::min(length, 11)];
            enc.encode_bit(1, ctx.p1);
            ctx.update(1);
            for (int i = length - 1; i >= 0; --i) {
                const int bit = (int)((code_num >> i) & 1u);
                AProb& sctx = suffix_bit[std::min(i, 15)];
                enc.encode_bit(bit, sctx.p1);
                sctx.update(bit);
            }
        }
        uint64_t mag = r >= 0 ? (uint64_t)r : (uint64_t)(-(r + 1)) + 1;
        if (mag > (1ull << 54)) mag = 1ull << 54;
        ema_q8 += ((int64_t)(mag << 8) - ema_q8) >> 5;
        if (ema_q8 < 0) ema_q8 = 0;
    }
    return 19 + (int64_t)enc.finish().size() * 8;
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
                bits += (int64_t)best_rice_bits(lf.r.data() + begin,
                                                end - begin);
            }
            best = std::min(best, bits);
        }
    }
    return std::min(best, arith_bits(lf));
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
void train_fit(std::vector<Track>& train) {
#pragma omp parallel
    {
        FitAgg local;
#pragma omp for schedule(dynamic)
        for (size_t ti = 0; ti < train.size(); ++ti)
            for (auto& lf : train[ti].leaves) {
                if (lf.r.size() < 256) continue;
                Cfg c;  // default variant = shipped pipeline
                bitplane_bits(lf, &train[ti], c, &local);
            }
#pragma omp critical
        g_fit.add(local);
    }
    g_fit_ready = true;
    std::fprintf(stderr, "fit aggregates trained on %zu tracks\n",
                 train.size());
}


// Export fitted tables for mode-3 integration: warm ctx/ctx2/sse/
// isse/cross7 probabilities, count-state warm q1 pseudo-counts
// (Q8, total 1024), ISSE logit warm weights, and the feat-delta
// milli-logit table, as whitespace-separated ints with section
// headers. Values are exactly those resolve_tables() returns.
bool export_tables(const Cfg& c, const char* path) {
    ResolvedTables rt = resolve_tables(c);
    if (!rt.warm || !rt.feat[0]) return false;
    FILE* f = std::fopen(path, "w");
    if (!f) return false;
    auto section = [&](const char* name) {
        std::fprintf(f, "%s\n", name);
    };
    auto put = [&](long long v) { std::fprintf(f, "%lld ", v); };
    const Warm& w = *rt.warm;
    section("warm_ctx");
    for (auto& row : w.ctx) for (auto v : row) put(v);
    section("\nwarm_ctx2");
    for (auto& row : w.ctx2) for (auto v : row) put(v);
    section("\nwarm_sse");
    for (auto& row : w.sse) for (auto v : row) put(v);
    section("\nwarm_isse");
    for (auto& a : w.isse) for (auto& row : a) for (auto v : row) put(v);
    section("\nwarm_cross7");
    for (auto& row : w.cross7) for (auto v : row) put(v);
    const double k = c.cs_warm_k_milli / 1000.0;
    section("\ncs_ctx_q1");
    for (auto& row : w.cs_ctx_freq)
        for (double fr : row) put(std::llround(fr * k * 256));
    section("\ncs_ctx2_q1");
    for (auto& row : w.cs_ctx2_freq)
        for (double fr : row) put(std::llround(fr * k * 256));
    section("\niw0");
    for (auto v : w.iw0) put(v);
    section("\niw1");
    for (auto v : w.iw1) put(v);
    section("\nfeat_delta_milli");
    for (int v : *rt.feat[0]) put(v);
    std::fprintf(f, "\n");
    std::fclose(f);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 5) {
        std::fprintf(stderr,
            "usage: wave3_probe splits.json dumpdir split cfg...\n");
        return 2;
    }
    std::string split = argv[3];
    std::vector<std::pair<std::string, Cfg>> cfgs;
    bool need_fit = false;
    for (int i = 4; i < argc; ++i) {
        std::string name;
        Cfg c = parse_cfg(argv[i], name);
        if (c.needs_fit()) need_fit = true;
        cfgs.push_back({name, c});
    }
    if (need_fit) {
        auto train = load(argv[1], argv[2], "train");
        std::fprintf(stderr, "fit train tracks %zu\n", train.size());
        train_fit(train);
        // Resolve all fitted tables single-threaded.
        for (auto& [name, c] : cfgs)
            if (c.needs_fit()) (void)resolve_tables(c);
        if (const char* exp = std::getenv("WAVE3_EXPORT_TABLES")) {
            bool done = false;
            for (auto& [name, c] : cfgs)
                if (!done && c.warm && c.feat_delta >= 0)
                    done = export_tables(c, exp);
            std::fprintf(stderr, "export tables %s\n",
                         done ? "ok" : "FAILED");
            if (!done) return 1;
        }
    }
    auto tracks = load(argv[1], argv[2], split);
    std::fprintf(stderr, "eval %s tracks %zu\n", split.c_str(),
                 tracks.size());
    // Baseline cache, validated by a fingerprint over track
    // names, leaf shapes and every residual value, so regenerated
    // dumps at the same path can never hit a stale cache.
    {
        uint64_t fingerprint = 1469598103934665603ull;
        auto mix = [&](uint64_t v) {
            fingerprint ^= v + 0x9e3779b97f4a7c15ull +
                           (fingerprint << 6) + (fingerprint >> 2);
        };
        for (auto& t : tracks) {
            for (char ch : t.name) mix((uint8_t)ch);
            mix(t.leaves.size());
            for (auto& lf : t.leaves) {
                mix(lf.r.size());
                mix((uint64_t)lf.stream + 4ull * (uint64_t)lf.frame);
                for (int64_t r : lf.r) mix((uint64_t)r);
            }
        }
        std::string cache = "/tmp/wave3_prob_base_" + split + "_" +
                            std::to_string(fingerprint) + ".bin";
        bool loaded = false;
        if (FILE* fh = std::fopen(cache.c_str(), "rb")) {
            loaded = true;
            for (auto& t : tracks) {
                char name[256] = {};
                int64_t meta[2] = {};
                if (!std::fread(name, 1, 256, fh) || t.name != name ||
                    std::fread(meta, 8, 2, fh) != 2 ||
                    meta[0] != (int64_t)t.leaves.size()) {
                    loaded = false; break;
                }
                int64_t res = 0;
                for (auto& lf : t.leaves) res += (int64_t)lf.r.size();
                if (meta[1] != res) { loaded = false; break; }
                for (auto& lf : t.leaves) {
                    int64_t v[5];
                    if (std::fread(v, 8, 5, fh) != 5) {
                        loaded = false; break;
                    }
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
                    int64_t res = 0;
                    for (auto& lf : t.leaves) res += (int64_t)lf.r.size();
                    int64_t meta[2] = {(int64_t)t.leaves.size(), res};
                    std::fwrite(meta, 8, 2, fh);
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
    int64_t base_total = 0;
    uint64_t residuals = 0;
    std::vector<int64_t> base_per(tracks.size(), 0);
    size_t leaves = 0;
    for (size_t ti = 0; ti < tracks.size(); ++ti)
        for (auto& lf : tracks[ti].leaves) {
            base_total += lf.adm;
            base_per[ti] += lf.adm;
            residuals += lf.r.size();
            ++leaves;
        }
    std::printf("BASELINE %s tracks %zu leaves %zu residuals %llu "
                "adm_bits %lld bpr %.4f\n",
                split.c_str(), tracks.size(), leaves,
                (unsigned long long)residuals, (long long)base_total,
                (double)base_total / residuals);
    std::fflush(stdout);
    // Optional row dump for stacking tests (see header).
    const char* dump_path = std::getenv("WAVE3_DUMP");
    const char* leaves_path = std::getenv("WAVE3_LEAVES");
    // Per track, per leaf ordinal: leaf_id or -2 (not an MLP
    // eval leaf); empty when dumping is off.
    std::vector<std::vector<int32_t>> dump_leaf_id(tracks.size());
    std::vector<std::vector<char>> dump_is_eval(tracks.size());
    const bool dump_all = std::getenv("WAVE3_DUMP_ALL") != nullptr;
    if (dump_path && leaves_path) {
        struct Meta { int32_t id; int stream; long n; };
        std::map<std::string, std::vector<Meta>> by_track;
        std::ifstream lf(leaves_path);
        std::string line;
        std::getline(lf, line);
        while (std::getline(lf, line)) {
            // leaf_id,track,split,stream,n,...
            std::vector<std::string> f;
            size_t pos = 0;
            while (f.size() < 5) {
                size_t q = line.find(',', pos);
                f.push_back(line.substr(pos, q - pos));
                pos = q + 1;
            }
            if (f[2] != split) continue;
            by_track[f[1]].push_back(
                {std::stoi(f[0]), std::stoi(f[3]), std::stol(f[4])});
        }
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            auto& tr = tracks[ti];
            auto it = by_track.find(tr.name);
            if (it == by_track.end() ||
                it->second.size() != tr.leaves.size()) {
                std::fprintf(stderr,
                             "dump leaf mismatch track %s\n",
                             tr.name.c_str());
                return 1;
            }
            dump_leaf_id[ti].assign(tr.leaves.size(), -2);
            dump_is_eval[ti].assign(tr.leaves.size(), 0);
            for (size_t li = 0; li < tr.leaves.size(); ++li) {
                dump_leaf_id[ti][li] = it->second[li].id;
                if (it->second[li].stream != tr.leaves[li].stream ||
                    it->second[li].n != (long)tr.leaves[li].r.size()) {
                    std::fprintf(stderr,
                                 "dump leaf mismatch %s ordinal "
                                 "%zu\n", tr.name.c_str(), li);
                    return 1;
                }
            }
            std::vector<int> order(tr.leaves.size());
            for (size_t i = 0; i < order.size(); ++i) order[i] = (int)i;
            std::sort(order.begin(), order.end(), [&](int a, int b) {
                return hash64_mlp(tr.name, a) <
                       hash64_mlp(tr.name, b);
            });
            size_t eval_res = 0;
            for (int idx : order) {
                const auto& meta = it->second[idx];
                const auto& leaf = tr.leaves[idx];
                if (meta.stream != leaf.stream ||
                    meta.n != (long)leaf.r.size()) {
                    std::fprintf(stderr,
                                 "dump leaf mismatch %s ordinal "
                                 "%d\n", tr.name.c_str(), idx);
                    return 1;
                }
                if (leaf.r.size() < 256) continue;
                if (eval_res >= 35000) break;
                dump_is_eval[ti][idx] = 1;
                eval_res += leaf.r.size();
            }
        }
        std::fprintf(stderr, "dump leaf identity verified\n");
    }
    for (auto& [name, c] : cfgs) {
        if (name == "baseline") continue;
        const bool dumping = dump_path && leaves_path &&
                             name.rfind("dump", 0) == 0;
        std::vector<std::array<int64_t, 3>> per(tracks.size());
        std::vector<std::vector<DumpRow>> dump_rows(tracks.size());
        std::vector<std::vector<int64_t>> dump_var(tracks.size());
#pragma omp parallel for schedule(dynamic)
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            int64_t extra = 0, replace = 0, var_only = 0;
            if (dumping) dump_var[ti].assign(
                tracks[ti].leaves.size(), INT64_MAX / 4);
            for (size_t li = 0; li < tracks[ti].leaves.size();
                 ++li) {
                auto& lf = tracks[ti].leaves[li];
                int64_t var = INT64_MAX / 4;
                if (lf.r.size() >= 256) {
                    bool want = dumping &&
                                (dump_all || dump_is_eval[ti][li]);
                    var = bitplane_bits(
                        lf, &tracks[ti], c, nullptr,
                        want ? &dump_rows[ti] : nullptr,
                        want ? dump_leaf_id[ti][li] : -1);
                }
                if (dumping) dump_var[ti][li] = var;
                int64_t others = std::min(lf.other, lf.bp[0]);
                replace += std::min(others, var);
                extra += std::min(lf.adm, var);
                var_only += var >= INT64_MAX / 8 ? lf.adm : var;
            }
            per[ti] = {extra, replace, var_only};
        }
        if (dumping) {
            FILE* df = std::fopen(dump_path, "wb");
            std::string csv_path = std::string(dump_path) +
                                   ".leaves.csv";
            FILE* cf = std::fopen(csv_path.c_str(), "w");
            std::fprintf(cf, "leaf_id,track,ordinal,stream,n,adm,"
                             "var,eval\n");
            int64_t rows_written = 0;
            for (size_t ti = 0; ti < tracks.size(); ++ti) {
                if (!dump_rows[ti].empty())
                    std::fwrite(dump_rows[ti].data(), sizeof(DumpRow),
                                dump_rows[ti].size(), df);
                rows_written += (int64_t)dump_rows[ti].size();
                for (size_t li = 0;
                     li < tracks[ti].leaves.size(); ++li) {
                    const auto& lf = tracks[ti].leaves[li];
                    std::fprintf(
                        cf, "%d,%s,%zu,%d,%zu,%lld,%lld,%d\n",
                        dump_leaf_id[ti][li], tracks[ti].name.c_str(),
                        li, lf.stream, lf.r.size(),
                        (long long)lf.adm,
                        (long long)dump_var[ti][li],
                        dump_is_eval[ti][li] ? 1 : 0);
                }
            }
            std::fclose(df);
            std::fclose(cf);
            std::fprintf(stderr, "dump wrote %lld rows to %s\n",
                         (long long)rows_written, dump_path);
        }
        int64_t extra = 0, replace = 0, var_only = 0;
        int wins = 0, losses = 0, repl_wins = 0;
        double worst = -1e9, best = 1e9;
        for (size_t ti = 0; ti < tracks.size(); ++ti) {
            extra += per[ti][0]; replace += per[ti][1];
            var_only += per[ti][2];
            if (per[ti][0] < base_per[ti]) ++wins;
            if (per[ti][1] > base_per[ti]) ++losses;
            if (per[ti][1] < base_per[ti]) ++repl_wins;
            double pct = (per[ti][0] / (double)base_per[ti] - 1) * 100;
            worst = std::max(worst, pct);
            best = std::min(best, pct);
        }
        if (name.rfind("final", 0) == 0)
            for (size_t ti = 0; ti < tracks.size(); ++ti)
                std::printf("  TRACK %s extra %+.4f%% replace %+.4f%%\n",
                    tracks[ti].name.c_str(),
                    (per[ti][0] / (double)base_per[ti] - 1) * 100,
                    (per[ti][1] / (double)base_per[ti] - 1) * 100);
        std::printf("%-34s extra %+.4f%% (%lld bits) replace %+.4f%% "
                    "var_only %+.4f%% wins %d/%zu repl_wins %d "
                    "repl_loss %d track_range [%+.3f,%+.3f]\n",
                    name.c_str(), (extra / (double)base_total - 1) * 100,
                    (long long)(extra - base_total),
                    (replace / (double)base_total - 1) * 100,
                    (var_only / (double)base_total - 1) * 100, wins,
                    tracks.size(), repl_wins, losses, best, worst);
        std::fflush(stdout);
    }
    return 0;
}
