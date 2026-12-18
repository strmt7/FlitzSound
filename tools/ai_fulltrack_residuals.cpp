// Fast full-track residual generation for AI correction training
// (2026-12-18). The real encoder's exact portfolio search costs
// >100 s for a 3 s crop at effort 5 on the throttled VM, so
// literal full-track effort-5 dumps for ~94 tracks are not
// feasible in-session. This generator instead runs a fixed,
// search-free predictor over the *entire* track (every position,
// optionally keeping every K-th segment to bound downstream
// extractor cost): mid/side decorrelation (mode 1), LPC-16
// (autocorrelation/Levinson, shift 12) per 16384-sample segment,
// then one NLMS stage (order 32, mu_q14 1024) exactly as
// specified in docs/FORMAT.md. Output is the same JSONL residual
// dump schema the encoder emits, so tools/ai_diverse_extract.cpp
// computes shipped enhanced+cross probabilities and decoder-
// causal features on these residuals unchanged.
//
// This is a *proxy* residual population: predictor choices are
// fixed, not portfolio-optimal, and segment/depth/wasted-bits
// distributions differ from effort-5 leaves. Its value is
// position/genre diversity from full tracks for pretraining,
// followed by fine-tuning on real effort-5 crop rows; transfer
// is measured on validation, never assumed.
//
// Build: g++ -O3 -std=c++20 tools/ai_fulltrack_residuals.cpp
//   -o /tmp/ai_fulltrack_residuals
// Usage: ai_fulltrack_residuals <in.wav> <out.jsonl>
//        [--keep-every K] [--segment N]
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {
int64_t floor_div_pow2(int64_t v, int s) {
    if (s == 0) return v;
    return v >= 0 ? (v >> s) : -(((-v - 1) >> s) + 1);
}
int64_t trunc_div(int64_t a, int64_t b) { return a / b; }  // C++ truncates

struct Wav {
    int sample_rate = 0, channels = 0, bits = 0;
    std::vector<uint8_t> raw;  // whole file; samples decoded per segment
    size_t data_off = 0;
    size_t frames = 0;
    int64_t sample(int c, size_t i) const {
        size_t bytes = bits / 8;
        size_t o = data_off + (i * channels + c) * bytes;
        if (bits == 16) return (int16_t)(raw[o] | (raw[o + 1] << 8));
        if (bits == 24) {
            int64_t v = raw[o] | (raw[o + 1] << 8) | (raw[o + 2] << 16);
            return v & 0x800000 ? v - 0x1000000 : v;
        }
        return (int32_t)((uint32_t)raw[o] | ((uint32_t)raw[o + 1] << 8) |
                         ((uint32_t)raw[o + 2] << 16) |
                         ((uint32_t)raw[o + 3] << 24));
    }
};
bool read_wav(const char* path, Wav& w) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    std::vector<uint8_t>& data = w.raw;
    uint8_t buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        data.insert(data.end(), buf, buf + n);
    std::fclose(f);
    if (data.size() < 44 || std::memcmp(data.data(), "RIFF", 4) ||
        std::memcmp(data.data() + 8, "WAVE", 4))
        return false;
    auto u32 = [&](size_t o) {
        return (uint32_t)data[o] | ((uint32_t)data[o + 1] << 8) |
               ((uint32_t)data[o + 2] << 16) | ((uint32_t)data[o + 3] << 24);
    };
    auto u16 = [&](size_t o) {
        return (uint16_t)(data[o] | (data[o + 1] << 8));
    };
    size_t pos = 12, data_off = 0, data_len = 0;
    int fmt = 0;
    while (pos + 8 <= data.size()) {
        uint32_t len = u32(pos + 4);
        if (!std::memcmp(data.data() + pos, "fmt ", 4)) {
            fmt = u16(pos + 8);
            w.channels = u16(pos + 10);
            w.sample_rate = (int)u32(pos + 12);
            w.bits = u16(pos + 22);
            if (fmt == 0xFFFE && len >= 40)  // extensible: subformat PCM
                fmt = u16(pos + 32);
        } else if (!std::memcmp(data.data() + pos, "data", 4)) {
            data_off = pos + 8;
            data_len = std::min<size_t>(len, data.size() - data_off);
        }
        pos += 8 + len + (len & 1);
    }
    if (fmt != 1 || (w.channels != 1 && w.channels != 2) ||
        (w.bits != 16 && w.bits != 24 && w.bits != 32) || !data_off)
        return false;
    w.data_off = data_off;
    w.frames = data_len / ((w.bits / 8) * w.channels);
    return true;
}

// LPC-16 via autocorrelation + Levinson-Durbin, coeffs Q12.
std::vector<int64_t> lpc_coeffs(const int64_t* x, size_t n, int order) {
    std::vector<double> r(order + 1, 0.0);
    for (int lag = 0; lag <= order; ++lag) {
        double s = 0;
        for (size_t i = lag; i < n; ++i) s += (double)x[i] * (double)x[i - lag];
        r[lag] = s;
    }
    std::vector<double> a(order, 0.0), a_prev(order, 0.0);
    double e = r[0];
    if (e <= 0) return std::vector<int64_t>(order, 0);
    for (int i = 0; i < order; ++i) {
        double acc = r[i + 1];
        for (int j = 0; j < i; ++j) acc -= a_prev[j] * r[i - j];
        double k = acc / e;
        k = std::max(-0.999, std::min(0.999, k));
        a[i] = k;
        for (int j = 0; j < i; ++j) a[j] = a_prev[j] - k * a_prev[i - 1 - j];
        e *= (1.0 - k * k);
        if (e <= 0) break;
        a_prev = a;
    }
    std::vector<int64_t> q(order);
    for (int i = 0; i < order; ++i)
        q[i] = std::max<int64_t>(-32768,
                                 std::min<int64_t>(32767, std::llround(a[i] * 4096.0)));
    return q;
}

// One NLMS stage, forward direction, FORMAT.md arithmetic.
std::vector<int64_t> nlms_forward(const std::vector<int64_t>& in, int order,
                                  int64_t mu_q14) {
    std::vector<int64_t> out(in.size());
    std::vector<int64_t> w(order, 0);
    const int64_t wclamp = order <= 32 ? 131072 : 131072 * 32 / order;
    for (size_t n = 0; n < in.size(); ++n) {
        auto past = [&](int i) -> int64_t {
            long idx = (long)n - 1 - i;
            return idx >= 0 ? in[(size_t)idx] : 0;
        };
        __int128 acc = 0;
        for (int i = 0; i < order; ++i) {
            int64_t p = std::max<int64_t>(-(1LL << 44),
                                          std::min<int64_t>(1LL << 44, past(i)));
            acc += (__int128)w[i] * p;
            if (acc > (__int128)1 << 62) acc = (__int128)1 << 62;
            if (acc < -((__int128)1 << 62)) acc = -((__int128)1 << 62);
        }
        int64_t pred = floor_div_pow2((int64_t)acc + 8192, 14);
        int64_t err = in[n] - pred;
        out[n] = err;
        int64_t max_mag = 1;
        for (int i = 0; i < order; ++i)
            max_mag = std::max(max_mag, past(i) >= 0 ? past(i) : -past(i));
        int x_shift = 0;
        while (x_shift < 40 && (max_mag >> x_shift) > 4096) ++x_shift;
        __int128 energy = 4096;
        std::vector<int64_t> xs(order);
        for (int i = 0; i < order; ++i) {
            xs[i] = floor_div_pow2(past(i), x_shift);
            energy += (__int128)xs[i] * xs[i];
        }
        int64_t e_scaled = std::max<int64_t>(
            -65536, std::min<int64_t>(65536, floor_div_pow2(err, x_shift)));
        int64_t factor_q12 = trunc_div(
            (int64_t)((__int128)mu_q14 * e_scaled * 4096 / energy), 1);
        for (int i = 0; i < order; ++i) {
            int64_t delta = trunc_div(factor_q12 * xs[i], 4096);
            w[i] = std::max(-wclamp, std::min(wclamp, w[i] + delta));
        }
    }
    return out;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s in.wav out.jsonl [--keep-every K] "
                             "[--segment N]\n", argv[0]);
        return 2;
    }
    int keep_every = 1;
    size_t segment = 16384;
    for (int i = 3; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--keep-every" && i + 1 < argc) keep_every = std::atoi(argv[++i]);
        else if (a == "--segment" && i + 1 < argc) segment = (size_t)std::atoll(argv[++i]);
        else { std::fprintf(stderr, "bad arg %s\n", a.c_str()); return 2; }
    }
    Wav w;
    if (!read_wav(argv[1], w)) {
        std::fprintf(stderr, "cannot read PCM wav %s\n", argv[1]);
        return 1;
    }
    size_t frames = w.frames;
    int decorr = w.channels == 2 ? 1 : 0;
    size_t n_streams = w.channels == 2 ? 2 : 1;
    FILE* out = std::fopen(argv[2], "w");
    if (!out) return 1;
    std::fprintf(out,
                 "{\"type\":\"header\",\"format\":\"flitzsound-residual-"
                 "dump\",\"version\":1,\"sample_rate\":%d,\"channels\":%d,"
                 "\"bits_per_sample\":%d,\"effort\":5,\"frame_samples\":%zu,"
                 "\"total_samples\":%zu}\n",
                 w.sample_rate, w.channels, w.bits, segment, frames);
    const int order = 16;
    size_t seg_index = 0;
    for (size_t base = 0; base + (size_t)order < frames; base += segment,
         ++seg_index) {
        if (keep_every > 1 && (seg_index % (size_t)keep_every) != 0) continue;
        size_t len = std::min(segment, frames - base);
        if (len <= (size_t)order + 256) continue;
        for (size_t s = 0; s < n_streams; ++s) {
            // Decode + decorrelate this segment only (bounded memory
            // on arbitrarily long tracks).
            std::vector<int64_t> seg(len);
            for (size_t i = 0; i < len; ++i) {
                if (w.channels == 2) {
                    int64_t l = w.sample(0, base + i);
                    int64_t r = w.sample(1, base + i);
                    int64_t side = l - r;
                    seg[i] = s == 0 ? r + floor_div_pow2(side, 1) : side;
                } else {
                    seg[i] = w.sample(0, base + i);
                }
            }
            const int64_t* x = seg.data();
            auto coeffs = lpc_coeffs(x, len, order);
            std::vector<int64_t> primary;
            primary.reserve(len - order);
            for (size_t n = order; n < len; ++n) {
                __int128 acc = 0;
                for (int i = 0; i < order; ++i)
                    acc += (__int128)coeffs[i] * x[n - 1 - i];
                int64_t pred = floor_div_pow2((int64_t)acc + 2048, 12);
                primary.push_back(x[n] - pred);
            }
            auto coded = nlms_forward(primary, 32, 1024);
            int stream_bits = w.bits + (s == 1 ? 1 : 0);
            std::fprintf(out,
                         "{\"type\":\"leaf\",\"frame\":%zu,\"frame_offset\":"
                         "%zu,\"stream\":%zu,\"decorrelation_mode\":%d,"
                         "\"generalized_k\":0,\"stream_bits\":%d,"
                         "\"wasted_bits\":0,\"segment_offset\":0,"
                         "\"segment_len\":%zu,\"depth\":0,"
                         "\"predictor_kind\":3,\"order\":%d,\"shift\":12,"
                         "\"coeffs\":[",
                         seg_index, base, s, decorr, stream_bits, len, order);
            for (int i = 0; i < order; ++i)
                std::fprintf(out, "%s%lld", i ? "," : "", (long long)coeffs[i]);
            std::fprintf(out,
                         "],\"cross_coeffs\":[],\"pitch_lag\":0,"
                         "\"pitch_gain_q10\":0,\"constant_value\":0,"
                         "\"nlms\":{\"enabled\":true,\"order\":32,"
                         "\"mu_q14\":1024,\"stage2_enabled\":false,"
                         "\"stage2_order\":0,\"stage2_mu_q14\":0,"
                         "\"signsign_enabled\":false,\"signsign_order\":0,"
                         "\"signsign_step\":0},\"entropy_method\":3,"
                         "\"warmup\":%d,\"warmup_values\":[],"
                         "\"primary_residuals\":[],\"coded_residuals\":[",
                         order);
            for (size_t i = 0; i < coded.size(); ++i)
                std::fprintf(out, "%s%lld", i ? "," : "", (long long)coded[i]);
            std::fprintf(out, "]}\n");
        }
    }
    std::fclose(out);
    return 0;
}
