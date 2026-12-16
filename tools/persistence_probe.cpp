// Adaptation-persistence probe: carry NLMS/sign-sign cascade state and/or
// bitplane context model across leaves/frames (per stream, cascade state
// banked by config) vs per-leaf reset, on --dump-residuals JSONL.
// Exact bitplane payload bytes (range coder flush per leaf, correction
// on/off min) for every leaf; primary residuals / leaf specs are taken
// from the dump unchanged (no predictor re-selection).
// Build: g++ -O2 -std=c++20 -I core/include tools/persistence_probe.cpp -o /tmp/persistence_probe -pthread
// (includes core/src/codec.cpp for internal cascade/bitplane state types)
#include "../core/src/codec.cpp"
#include <cstdio>
#include <map>
#include <tuple>

using namespace flitzsound;

struct Leaf {
    int frame = 0, stream = 0, mode = 0, wasted = 0, method = -1;
    int seg_off = 0;
    bool use_nlms = false, use2 = false, use_ss = false;
    int o1 = 0, m1 = 0, o2 = 0, m2 = 0, oss = 0, sss = 0;
    std::vector<int64_t> primary, coded;
};

static int64_t get_int(const std::string& s, const char* key, int64_t dflt = 0) {
    std::string pat = std::string("\"") + key + "\":";
    size_t p = s.find(pat);
    if (p == std::string::npos) return dflt;
    return std::stoll(s.substr(p + pat.size()));
}
static bool get_bool(const std::string& s, const char* key) {
    std::string pat = std::string("\"") + key + "\":";
    size_t p = s.find(pat);
    return p != std::string::npos && s.compare(p + pat.size(), 4, "true") == 0;
}
static std::vector<int64_t> get_array(const std::string& s, const char* key) {
    std::vector<int64_t> out;
    std::string pat = std::string("\"") + key + "\":[";
    size_t p = s.find(pat);
    if (p == std::string::npos) return out;
    p += pat.size();
    size_t e = s.find(']', p);
    const char* cur = s.c_str() + p;
    const char* end = s.c_str() + e;
    while (cur < end) {
        char* nxt = nullptr;
        long long v = std::strtoll(cur, &nxt, 10);
        if (nxt == cur) break;
        out.push_back(v);
        cur = nxt;
        while (cur < end && (*cur == ',' || *cur == ' ')) ++cur;
    }
    return out;
}

// Sign-sign stage with external state (mirrors signsig_stage encode).
struct SignState {
    int32_t weights[256] = {};
    int64_t history[512] = {};
    int32_t history32[512] = {};
    uint64_t count = 0;
    uint64_t max_seen = 1;
    int64_t step_encode(int64_t v, int order, int step) {
        const int64_t* base = count == 0 ? &history[255]
                                         : &history[256 + ((count - 1) & 255)];
        const uint64_t max_mag = max_seen <= (1ull << 40)
                                     ? max_seen
                                     : cascade_max_mag(base, order);
        const bool fast32 = max_mag <= 0x7FFFFFFFull;
        const int32_t* past32 = nullptr;
        int64_t prediction;
        if (fast32) {
            const int32_t* base32 = count == 0
                                        ? &history32[255]
                                        : &history32[256 + ((count - 1) & 255)];
            past32 = base32 - (order - 1);
            prediction = cascade_prediction32(weights, past32, order);
        } else {
            prediction = cascade_prediction_rev(weights, base, order, max_mag);
        }
        const int64_t error = v - prediction;
        const int sign_err = (error > 0) - (error < 0);
        const int64_t clamp = order > 32 ? (1 << 17) * 32 / order : (1 << 17);
        if (sign_err != 0) {
            const int64_t signed_step = static_cast<int64_t>(step) * sign_err;
            if (fast32) {
#ifdef FLITZSOUND_HAVE_SIMD_KERNELS
                if (cpu_has_simd_kernels()) {
                    signsig_adapt_simd(weights, past32, order, signed_step, clamp);
                } else
#endif
                for (int j = 0; j < order; ++j) {
                    const int sign_past = (past32[j] > 0) - (past32[j] < 0);
                    weights[j] = static_cast<int32_t>(clamp_i64(
                        static_cast<int64_t>(weights[j]) + signed_step * sign_past,
                        -clamp, clamp));
                }
            } else {
                const int64_t* past = base - (order - 1);
                for (int j = 0; j < order; ++j) {
                    const int64_t sign_past = (past[j] > 0) - (past[j] < 0);
                    weights[j] = static_cast<int32_t>(clamp_i64(
                        static_cast<int64_t>(weights[j]) + signed_step * sign_past,
                        -clamp, clamp));
                }
            }
        }
        history[count & 255] = v;
        history[256 + (count & 255)] = v;
        const int32_t truncated = static_cast<int32_t>(static_cast<uint32_t>(v));
        history32[count & 255] = truncated;
        history32[256 + (count & 255)] = truncated;
        ++count;
        const uint64_t mag = v >= 0 ? static_cast<uint64_t>(v)
                                    : static_cast<uint64_t>(-(v + 1)) + 1;
        max_seen = std::max(max_seen, mag);
        return error;
    }
};

struct CascadeState {
    NlmsCascade c1, c2;
    SignState ss;
    bool init = false;
};

// Exact bitplane payload bytes with an external (possibly carried) model.
// State evolution is independent of use_correction, so trial both and
// restore the model snapshot between trials.
static size_t bitplane_bytes(const std::vector<int64_t>& residuals,
                             BitplaneModel& model) {
    if (residuals.empty()) return 0;
    std::vector<uint64_t> z(residuals.size());
    uint64_t max_z = 0;
    for (size_t i = 0; i < residuals.size(); ++i) {
        const int64_t r = residuals[i];
        z[i] = r >= 0 ? static_cast<uint64_t>(r) * 2
                      : static_cast<uint64_t>(-r) * 2 - 1;
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    size_t best = SIZE_MAX;
    BitplaneModel snapshot = model;
    for (int trial = 0; trial < 2; ++trial) {
        model = snapshot;
        model.use_correction = trial == 0;
        BinaryRangeEncoder enc;
        enc.reserve(residuals.size());
        std::vector<uint8_t> significant(residuals.size(), 0);
        for (int plane = max_plane; plane >= 0; --plane) {
            const int bucket = std::min(plane, 23);
            int prev_sig = 0;
            uint64_t prev_z = 0;
            for (size_t i = 0; i < z.size(); ++i) {
                const int bit = static_cast<int>((z[i] >> plane) & 1u);
                const int self_sig = significant[i];
                const int next_sig = i + 1 < z.size() ? significant[i + 1] : 0;
                AdaptiveProb& prob = model.ctx[bucket][self_sig][prev_sig][next_sig];
                AdaptiveProb* sse_prob;
                AdaptiveProb& second = model.ctx2[bucket][
                    BitplaneModel::prev_mag_bucket(prev_z, plane)];
                enc.encode_bit(bit, model.mixed_p1(bucket, self_sig, prob, sse_prob, &second));
                prob.update(bit);
                second.update(bit);
                sse_prob->update(bit);
                if (bit) significant[i] = 1;
                prev_sig = significant[i];
                prev_z = z[i];
            }
        }
        best = std::min(best, enc.finish().size());
    }
    // model now holds post-leaf state (identical for both trials).
    return best;
}

int main(int argc, char** argv) {
    for (int a = 1; a < argc; ++a) {
        std::ifstream in(argv[a]);
        std::string line;
        std::vector<Leaf> leaves;
        while (std::getline(in, line)) {
            if (line.find("\"type\":\"leaf\"") == std::string::npos) continue;
            Leaf lf;
            lf.frame = (int)get_int(line, "frame");
            lf.stream = (int)get_int(line, "stream");
            lf.mode = (int)get_int(line, "decorrelation_mode");
            lf.wasted = (int)get_int(line, "wasted_bits");
            lf.method = (int)get_int(line, "entropy_method", -1);
            lf.seg_off = (int)get_int(line, "segment_offset");
            lf.use_nlms = get_bool(line, "enabled");
            lf.o1 = (int)get_int(line, "order", 0); // first "order" is predictor; fix below
            // nlms sub-object parse:
            size_t np = line.find("\"nlms\":{");
            std::string sub = np == std::string::npos ? "" : line.substr(np);
            lf.use_nlms = get_bool(sub, "enabled");
            lf.o1 = (int)get_int(sub, "order");
            lf.m1 = (int)get_int(sub, "mu_q14");
            lf.use2 = get_bool(sub, "stage2_enabled");
            lf.o2 = (int)get_int(sub, "stage2_order");
            lf.m2 = (int)get_int(sub, "stage2_mu_q14");
            lf.use_ss = get_bool(sub, "signsign_enabled");
            lf.oss = (int)get_int(sub, "signsign_order");
            lf.sss = (int)get_int(sub, "signsign_step");
            lf.primary = get_array(line, "primary_residuals");
            lf.coded = get_array(line, "coded_residuals");
            if (!lf.coded.empty()) leaves.push_back(std::move(lf));
        }
        std::sort(leaves.begin(), leaves.end(), [](const Leaf& x, const Leaf& y) {
            return std::tie(x.frame, x.stream, x.seg_off) <
                   std::tie(y.frame, y.stream, y.seg_off);
        });
        // Variants: 0 reset/reset, 1 bitplane carry, 2 cascade carry,
        // 3 both carry, 4 both carry but reset at frame boundary
        // (within-frame leaf persistence only), 5 cascade carry only
        // across frames is impossible to isolate; instead 5 = both
        // carry with reset on decorrelation-mode/wasted change.
        const char* names[6] = {"reset", "bp-carry", "casc-carry", "both-carry",
                                "both-within-frame", "both-mode-reset"};
        for (int variant = 0; variant < 6; ++variant) {
            std::map<int, BitplaneModel> bp; // per stream
            std::map<std::tuple<int,int,int,int,int,int,int>, CascadeState> bank;
            std::map<int, std::pair<int,int>> last_mode; // stream -> (mode,wasted)
            size_t total = 0;
            size_t mismatch = 0;
            int cur_frame = -1;
            for (const Leaf& lf : leaves) {
                if (variant == 4 && lf.frame != cur_frame) {
                    bp.clear(); bank.clear();
                }
                cur_frame = lf.frame;
                if (variant == 5) {
                    auto key = std::make_pair(lf.mode, lf.wasted);
                    auto it = last_mode.find(lf.stream);
                    if (it != last_mode.end() && it->second != key) {
                        bp.erase(lf.stream);
                        for (auto bi = bank.begin(); bi != bank.end();) {
                            if (std::get<0>(bi->first) == lf.stream) bi = bank.erase(bi);
                            else ++bi;
                        }
                    }
                    last_mode[lf.stream] = key;
                }
                std::vector<int64_t> coded;
                if ((variant == 2 || variant == 3 || variant == 4 || variant == 5) &&
                    lf.use_nlms && !lf.primary.empty()) {
                    auto key = std::make_tuple(lf.stream, lf.o1, lf.m1,
                                               lf.use2 ? lf.o2 : 0, lf.use2 ? lf.m2 : 0,
                                               lf.use_ss ? lf.oss : 0, lf.use_ss ? lf.sss : 0);
                    CascadeState& st = bank[key];
                    if (!st.init) {
                        st.c1 = NlmsCascade(lf.o1, lf.m1);
                        if (lf.use2) st.c2 = NlmsCascade(lf.o2, lf.m2);
                        st.init = true;
                    }
                    coded.reserve(lf.primary.size());
                    for (int64_t r : lf.primary) {
                        int64_t v = st.c1.step_encode(r);
                        if (lf.use2) v = st.c2.step_encode(v);
                        if (lf.use_ss) v = st.ss.step_encode(v, lf.oss, lf.sss);
                        coded.push_back(v);
                    }
                } else {
                    coded = lf.coded;
                }
                if (variant == 0 && lf.use_nlms && !lf.primary.empty()) {
                    // Verify reset simulation reproduces dump coded residuals.
                    NlmsCascade c1(lf.o1, lf.m1);
                    NlmsCascade c2(lf.use2 ? lf.o2 : 0, lf.m2);
                    SignState ss;
                    for (size_t i = 0; i < lf.primary.size(); ++i) {
                        int64_t v = c1.step_encode(lf.primary[i]);
                        if (lf.use2) v = c2.step_encode(v);
                        if (lf.use_ss) v = ss.step_encode(v, lf.oss, lf.sss);
                        if (v != lf.coded[i]) ++mismatch;
                    }
                }
                if (variant == 1 || variant == 3 || variant == 4 || variant == 5) {
                    total += bitplane_bytes(coded, bp[lf.stream]);
                } else {
                    BitplaneModel fresh;
                    total += bitplane_bytes(coded, fresh);
                }
            }
            std::printf("%s variant=%s bitplane_payload_bytes=%zu leaves=%zu mismatch=%zu\n",
                        argv[a], names[variant], total, leaves.size(), mismatch);
            std::fflush(stdout);
        }
    }
    return 0;
}
