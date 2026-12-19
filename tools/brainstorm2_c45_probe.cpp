// Brainstorm round-2 prototypes C5 (joint stereo residual pair coding)
// and C4 (outlier/impulse separation), docs/EXTREME.md.
//
// Original clean-room formulations, real corpus data only: effort-5
// residual dumps (3 s crops, extra3+extra4), frozen performer split
// (45 train / 33 held-out). Tables / global parameters are fitted on
// the train split only; every number reported for the eval split is
// held-out. Exact bits: the shipped entropy portfolio is replicated
// by including core/src/codec.cpp (same precedent as
// tools/persistence_probe.cpp) and calling its exact Rice /
// partitioned-Rice / arithmetic / bitplane (plain, enhanced,
// enhanced+cross) encoders with the shipped header accounting
// (7 / 5+5*partitions / 19 / 27 bits). Variants are exact-admission
// scored per leaf, min(baseline, variant), with all side information
// charged. KT (Krichevsky-Trofimov, alpha=1/2) prequential bits are
// exact arithmetic-coding lengths up to the +2 bit flush charged.
//
// C5 note: the shipped mode-2 cross context already conditions
// stream 1 on the same-sample stream-0 residual (magnitude bucket +
// same-plane bit), and wave-3 (tools/prob_primitives_wave3_probe.cpp)
// refined that key. C5 here tests the forms wave-3 did not:
//   - conditional-mean regression: side' = side - round(a*mid/128),
//     a per leaf (charged 8 bits), global per decorrelation mode
//     (train-fitted), and piecewise by |mid| magnitude bucket
//     (train-fitted); coded enhanced and enhanced+cross.
//   - direction swap: stream 0 conditioned on stream 1 instead,
//     chosen per frame (1 bit/frame charged).
//   - conditional-entropy audit: KT decomposition coding of the side
//     residual with vs without same-sample mid features (sign,
//     magnitude, exact small value), measuring remaining mutual
//     information in bits/pair against the 0.02 gate.
// C4 variants (per leaf, threshold searched, charged):
//   - zeroed remainder + position bitmap/gaps + signed excess values
//   - clipped remainder + positions + excess
//   - masked remainder: outlier positions are known-zero from the
//     bitmap, so their bitplane bits are not coded at all and do not
//     pollute context adaptation (original positions preserved)
//   - two thresholds (mid/high outlier value streams)
//   Position coding: exact unsigned-Rice gaps vs KT bitmap with
//   remainder-local-scale contexts (remainder decoded first).
//
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/brainstorm2_c45_probe.cpp -o /tmp/c45_probe -pthread
// Usage: c45_probe <splits.json> <dumpdir> [eval-split] [--self-test]
#include "../core/src/codec.cpp"

#include <cstdio>
#include <filesystem>
#include <map>
#include <unordered_map>

using namespace flitzsound;

namespace {

struct Leaf {
    int track = 0, frame = 0, stream = 0, decorr = 0;
    size_t seg_off = 0, seg_len = 0, warmup = 0;
    std::vector<int64_t> r;
    // Exact shipped-portfolio components (bits, headers included).
    int64_t other = INT64_MAX;   // min(rice, partitioned, arith, bp plain/enh)
    int64_t bp_enh = INT64_MAX;  // enhanced bitplane
    int64_t bp_cross = INT64_MAX;  // enhanced+cross (fwd for s1, rev for s0)
    int64_t base = INT64_MAX;    // shipped admission
    std::vector<int64_t> partner;  // same-sample other-stream residual
    std::vector<char> partner_known;
};
struct Track {
    std::string name, performer, split;
    std::vector<Leaf> leaves;
    // Per frame cross residuals (shipped CrossResiduals form).
    std::map<int, CrossResiduals> cross0, cross1;
};

int64_t get_int(const std::string& s, const char* key, int64_t dflt = 0) {
    std::string pat = std::string("\"") + key + "\":";
    size_t p = s.find(pat);
    if (p == std::string::npos) return dflt;
    return std::stoll(s.substr(p + pat.size()));
}
std::vector<int64_t> get_array(const std::string& s, const char* key) {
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

std::vector<Track> load(const std::string& splits_path,
                        const std::string& dir) {
    std::ifstream sf(splits_path);
    std::string sj((std::istreambuf_iterator<char>(sf)),
                   std::istreambuf_iterator<char>());
    // corpus_splits.py JSON: {"file.flac": {"performer": ..., "split": ...}}
    std::map<std::string, std::pair<std::string, std::string>> info;
    size_t pos = 0;
    while (true) {
        size_t q = sj.find(".flac\"", pos);
        if (q == std::string::npos) break;
        size_t f0 = sj.rfind('"', q - 1) + 1;
        std::string base = sj.substr(f0, q - f0);
        size_t pp = sj.find("\"performer\": \"", q);
        size_t sp = sj.find("\"split\": \"", q);
        if (pp == std::string::npos || sp == std::string::npos) break;
        size_t p0 = pp + 14, p1 = sj.find('"', p0);
        size_t s0 = sp + 10, s1 = sj.find('"', s0);
        info[base] = {sj.substr(p0, p1 - p0), sj.substr(s0, s1 - s0)};
        pos = s1;
    }
    std::vector<Track> tracks;
    std::vector<std::string> names;
    for (auto& e : std::filesystem::directory_iterator(dir)) {
        std::string name = e.path().filename().string();
        if (name.size() > 6 && name.substr(name.size() - 6) == ".jsonl")
            names.push_back(name);
    }
    std::sort(names.begin(), names.end());
    for (auto& name : names) {
        std::string base = name.substr(0, name.size() - 6);
        auto it = info.find(base);
        if (it == info.end()) continue;
        Track tr;
        tr.name = base;
        tr.performer = it->second.first;
        tr.split = it->second.second;
        std::ifstream fh(dir + "/" + name);
        std::string line;
        std::map<int, size_t> frame_len;
        while (std::getline(fh, line)) {
            if (line.find("\"type\":\"leaf\"") == std::string::npos) continue;
            Leaf lf;
            lf.track = static_cast<int>(tracks.size());
            lf.frame = static_cast<int>(get_int(line, "frame"));
            lf.stream = static_cast<int>(get_int(line, "stream"));
            lf.decorr = static_cast<int>(get_int(line, "decorrelation_mode"));
            lf.seg_off = static_cast<size_t>(get_int(line, "segment_offset"));
            lf.seg_len = static_cast<size_t>(get_int(line, "segment_len"));
            lf.warmup = static_cast<size_t>(get_int(line, "warmup"));
            lf.r = get_array(line, "coded_residuals");
            frame_len[lf.frame] =
                std::max(frame_len[lf.frame], lf.seg_off + lf.seg_len);
            tr.leaves.push_back(std::move(lf));
        }
        for (auto& [fr, len] : frame_len) {
            tr.cross0[fr].resize(len);
            tr.cross1[fr].resize(len);
        }
        for (auto& lf : tr.leaves) {
            auto& cross = lf.stream == 0 ? tr.cross0[lf.frame]
                                         : tr.cross1[lf.frame];
            for (size_t i = 0; i < lf.r.size(); ++i)
                cross.store(lf.seg_off + lf.warmup + i, lf.r[i]);
        }
        // Same-sample partner residuals (raw values) per leaf.
        std::map<int, std::vector<int64_t>> raw0, raw1;
        std::map<int, std::vector<char>> known0, known1;
        for (auto& [fr, len] : frame_len) {
            raw0[fr].assign(len, 0);
            raw1[fr].assign(len, 0);
            known0[fr].assign(len, 0);
            known1[fr].assign(len, 0);
        }
        for (auto& lf : tr.leaves) {
            auto& raw = lf.stream == 0 ? raw0[lf.frame] : raw1[lf.frame];
            auto& kn = lf.stream == 0 ? known0[lf.frame] : known1[lf.frame];
            for (size_t i = 0; i < lf.r.size(); ++i) {
                size_t idx = lf.seg_off + lf.warmup + i;
                if (idx < raw.size()) {
                    raw[idx] = lf.r[i];
                    kn[idx] = 1;
                }
            }
        }
        for (auto& lf : tr.leaves) {
            if (lf.stream != 1) continue;
            const auto& raw = raw0[lf.frame];
            const auto& kn = known0[lf.frame];
            lf.partner.assign(lf.r.size(), 0);
            lf.partner_known.assign(lf.r.size(), 0);
            for (size_t i = 0; i < lf.r.size(); ++i) {
                size_t idx = lf.seg_off + lf.warmup + i;
                if (idx < raw.size() && kn[idx]) {
                    lf.partner[i] = raw[idx];
                    lf.partner_known[i] = 1;
                }
            }
        }
        tracks.push_back(std::move(tr));
    }
    return tracks;
}

// ---- exact shipped-portfolio component bits ----
int64_t rice_bits(const std::vector<int64_t>& r) {
    int k = 0;
    return 7 + static_cast<int64_t>(best_rice_bits(r, k));
}
int64_t partitioned_bits(const std::vector<int64_t>& r) {
    if (r.size() < 256) return INT64_MAX;
    int64_t best = INT64_MAX;
    for (int order = 1; order <= 6; ++order) {
        size_t partitions = size_t{1} << order;
        if (r.size() / partitions < 32) break;
        size_t part_len = r.size() / partitions;
        int64_t bits = 2 + 3 + static_cast<int64_t>(partitions) * 5;
        for (size_t part = 0; part < partitions; ++part) {
            size_t begin = part * part_len;
            size_t end = part + 1 == partitions ? r.size()
                                                : begin + part_len;
            int k = 0;
            bits += static_cast<int64_t>(
                best_rice_bits(r.data() + begin, end - begin, k));
        }
        best = std::min(best, bits);
    }
    return best;
}
int64_t arith_bits(const std::vector<int64_t>& r) {
    if (r.empty()) return INT64_MAX;
    return 19 + 8 * static_cast<int64_t>(encode_residuals_arith(r).size());
}
int64_t bp_bits(const std::vector<int64_t>& r, bool enhanced,
                const CrossResiduals* cross = nullptr, size_t cross_off = 0) {
    if (r.size() < 256) return INT64_MAX;
    int max_plane = 0;
    auto bytes = encode_residuals_bitplane(r, max_plane, enhanced, SIZE_MAX,
                                           cross, cross_off);
    return 27 + 8 * static_cast<int64_t>(bytes.size());
}
// Unsigned Rice exact bits for values >= 0, k charged 5 bits.
int64_t unsigned_rice_bits(const std::vector<uint64_t>& v) {
    int64_t best = INT64_MAX;
    for (int k = 0; k <= 24; ++k) {
        __int128 bits = 5;
        for (uint64_t x : v) bits += (x >> k) + 1 + k;
        if (bits < best) best = static_cast<int64_t>(bits);
        if (k > 0 && bits > best && k > 20) break;
    }
    return best;
}

// KT prequential binary coding, alpha = 1/2 per context.
struct KT {
    // Contexts in this probe are < 32768 by construction.
    std::array<std::array<int, 2>, 32768> counts{};
    double bits = 0;
    void code(int64_t ctx, int bit) {
        auto& c = counts[size_t(ctx) & 32767];
        double p1 = (c[1] + 0.5) / (c[0] + c[1] + 1.0);
        bits += -std::log2(bit ? p1 : 1.0 - p1);
        c[bit]++;
    }
};

int mag_bucket(int64_t v, int cap = 7) {
    uint64_t m = v >= 0 ? static_cast<uint64_t>(v)
                        : static_cast<uint64_t>(-(v + 1)) + 1;
    return std::min(cap, std::bit_width(m));
}

// Masked bitplane encode: positions with mask[i]=1 are known-zero
// (bitmap decoded first); their bits are not coded and contexts are
// not updated by them. Original positions / neighbour significance /
// local-max window preserved. Returns exact bytes.
std::vector<uint8_t> encode_masked_bitplane(
    const std::vector<int64_t>& residuals, const std::vector<char>& mask,
    const CrossResiduals* cross, size_t cross_off) {
    std::vector<uint64_t> z(residuals.size());
    std::vector<int> bw(residuals.size());
    uint64_t max_z = 0;
    for (size_t i = 0; i < residuals.size(); ++i) {
        int64_t r = mask[i] ? 0 : residuals[i];
        z[i] = r >= 0 ? static_cast<uint64_t>(r) * 2
                      : static_cast<uint64_t>(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    BinaryRangeEncoder enc;
    enc.reserve(residuals.size());
    BitplaneModel model;
    model.enhanced = true;
    model.cross_enabled = cross != nullptr;
    std::vector<uint8_t> significant(residuals.size(), 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < z.size(); ++i) {
            if (!mask[i]) {
                const int bit = static_cast<int>((z[i] >> plane) & 1u);
                const int self_sig = significant[i];
                const int next_sig =
                    i + 1 < z.size() ? significant[i + 1] : 0;
                AdaptiveProb& prob =
                    model.ctx[bucket][self_sig][prev_sig][next_sig];
                const int pmb = BitplaneModel::prev_mag_bucket(prev_z, plane);
                AdaptiveProb& second = model.ctx2[bucket][pmb];
                const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
                enc.encode_bit(bit, model.probability(
                                        bucket, self_sig, cidx, pmb,
                                        wm.bucket(plane), prob, second,
                                        cross ? cross->bucket(cross_off + i,
                                                              plane)
                                              : 16));
                model.update(bit);
                if (bit) significant[i] = 1;
            }
            prev_sig = significant[i];
            prev_z = z[i];
            wm.advance(bw, static_cast<int>(i));
        }
    }
    return enc.finish();
}
std::vector<int64_t> decode_masked_bitplane(
    const std::vector<uint8_t>& data, size_t count, int max_plane,
    const std::vector<char>& mask, const CrossResiduals* cross,
    size_t cross_off) {
    BinaryRangeDecoder dec(data.data(), data.size());
    BitplaneModel model;
    model.enhanced = true;
    model.cross_enabled = cross != nullptr;
    std::vector<uint64_t> z(count, 0);
    std::vector<int> bw(count, 0);
    std::vector<uint8_t> significant(count, 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        int prev_bw = 0;
        for (size_t i = 0; i < count; ++i) {
            if (!mask[i]) {
                const int self_sig = significant[i];
                const int next_sig =
                    i + 1 < count ? significant[i + 1] : 0;
                AdaptiveProb& prob =
                    model.ctx[bucket][self_sig][prev_sig][next_sig];
                const int pmb = std::min(7, std::max(0, prev_bw - plane - 1));
                AdaptiveProb& second = model.ctx2[bucket][pmb];
                const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
                const int bit = dec.decode_bit_unchecked(
                    static_cast<uint32_t>(model.probability(
                        bucket, self_sig, cidx, pmb, wm.bucket(plane), prob,
                        second,
                        cross ? cross->bucket(cross_off + i, plane) : 16)));
                model.update(bit);
                if (bit) {
                    z[i] |= 1ull << plane;
                    if (!significant[i]) bw[i] = plane + 1;
                    significant[i] = 1;
                }
            }
            prev_sig = significant[i];
            prev_bw = bw[i];
            wm.advance(bw, static_cast<int>(i));
        }
    }
    std::vector<int64_t> out(count);
    for (size_t i = 0; i < count; ++i)
        out[i] = mask[i] ? 0
                         : (z[i] % 2 == 0
                                ? static_cast<int64_t>(z[i] / 2)
                                : -static_cast<int64_t>((z[i] + 1) / 2));
    return out;
}

struct Agg {
    int64_t base = 0, adm = 0, forced = 0, residuals = 0, leaves = 0,
            wins = 0;
    void add(int64_t b, int64_t variant, int64_t n) {
        base += b;
        forced += variant;
        adm += std::min(b, variant);
        residuals += n;
        leaves++;
        if (variant < b) wins++;
    }
    void merge(const Agg& o) {
        base += o.base; adm += o.adm; forced += o.forced;
        residuals += o.residuals; leaves += o.leaves; wins += o.wins;
    }
};
void print_agg(const char* name, const Agg& a) {
    std::printf(
        "{\"variant\":\"%s\",\"base_bits\":%lld,\"adm_bits\":%lld,"
        "\"forced_bits\":%lld,\"adm_pct\":%.4f,\"forced_pct\":%.4f,"
        "\"saved_bps\":%.5f,\"leaves\":%lld,\"wins\":%lld,"
        "\"residuals\":%lld}\n",
        name, (long long)a.base, (long long)a.adm, (long long)a.forced,
        a.base ? (double(a.adm) / a.base - 1) * 100 : 0,
        a.base ? (double(a.forced) / a.base - 1) * 100 : 0,
        a.residuals ? double(a.base - a.adm) / a.residuals : 0,
        (long long)a.leaves, (long long)a.wins, (long long)a.residuals);
}

bool transient_performer(const std::string& p) {
    return p == "Komiku" || p == "Cullah" || p == "Jesse Spillane";
}

int self_test() {
    // Masked bitplane round-trip (machinery only).
    std::vector<int64_t> r = {0, 5, -3, 100, -200, 0, 7, -1, 999, -999,
                              3, 3, -3, 0, 42, -42};
    r.resize(1024);
    uint64_t s = 12345;
    for (size_t i = 16; i < r.size(); ++i) {
        s = s * 6364136223846793005ull + 1;
        r[i] = static_cast<int64_t>((s >> 33) % 2001) - 1000;
    }
    std::vector<char> mask(r.size(), 0);
    for (size_t i = 0; i < r.size(); i += 7) mask[i] = 1;
    auto bytes = encode_masked_bitplane(r, mask, nullptr, 0);
    uint64_t max_z = 0;
    for (size_t i = 0; i < r.size(); ++i)
        if (!mask[i]) {
            uint64_t z = r[i] >= 0 ? uint64_t(r[i]) * 2
                                   : uint64_t(-r[i]) * 2 - 1;
            max_z = std::max(max_z, z);
        }
    int max_plane = std::bit_width(max_z) - 1;
    auto back = decode_masked_bitplane(bytes, r.size(), max_plane, mask,
                                       nullptr, 0);
    for (size_t i = 0; i < r.size(); ++i) {
        int64_t want = mask[i] ? 0 : r[i];
        if (back[i] != want) {
            std::printf("self-test FAIL masked round-trip at %zu\n", i);
            return 1;
        }
    }
    // Regression inverse exactness.
    for (int a = -128; a <= 127; a += 17)
        for (int64_t mid : {-1000, -7, 0, 3, 999}) {
            int64_t pred = (a * mid + (a * mid >= 0 ? 64 : -64)) / 128;
            int64_t side = 123, t = side - pred;
            if (t + pred != side) return 1;
        }
    std::printf("self-test OK\n");
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--self-test") return self_test();
    if (argc < 3) {
        std::fprintf(stderr, "usage: c45_probe <splits.json> <dumpdir> "
                             "[eval-split]\n");
        return 2;
    }
    std::string eval_split = argc > 3 ? argv[3] : "heldout";
    auto tracks = load(argv[1], argv[2]);
    int n_train = 0, n_eval = 0;
    for (auto& tr : tracks) {
        if (tr.split == "train") n_train++;
        if (tr.split == eval_split) n_eval++;
    }
    std::fprintf(stderr, "tracks train=%d eval(%s)=%d\n", n_train,
                 eval_split.c_str(), n_eval);

    // Fit C5 global/piecewise regression alphas on train pairs.
    // alpha = cov/var, quantized a/128, a in [-128,127].
    std::map<int, std::pair<double, double>> by_mode;   // decorr -> (sxy,sxx)
    std::array<std::pair<double, double>, 16> by_bucket{};
    for (auto& tr : tracks) {
        if (tr.split != "train") continue;
        for (auto& lf : tr.leaves) {
            if (lf.stream != 1) continue;
            for (size_t i = 0; i < lf.r.size(); ++i) {
                if (!lf.partner_known[i]) continue;
                double x = double(lf.partner[i]), y = double(lf.r[i]);
                by_mode[lf.decorr].first += x * y;
                by_mode[lf.decorr].second += x * x;
                int b = std::min(15, mag_bucket(lf.partner[i], 15));
                by_bucket[b].first += x * y;
                by_bucket[b].second += x * x;
            }
        }
    }
    auto quant_alpha = [](double sxy, double sxx) {
        if (sxx <= 0) return 0;
        double a = std::max(-1.0, std::min(127.0 / 128, sxy / sxx));
        return static_cast<int>(std::lround(a * 128));
    };
    std::map<int, int> alpha_mode;
    for (auto& [m, ss] : by_mode) alpha_mode[m] = quant_alpha(ss.first, ss.second);
    std::array<int, 16> alpha_bucket{};
    for (int b = 0; b < 16; ++b)
        alpha_bucket[b] = quant_alpha(by_bucket[b].first, by_bucket[b].second);
    std::fprintf(stderr, "train alpha by decorr mode:");
    for (auto& [m, a] : alpha_mode) std::fprintf(stderr, " %d:%d/128", m, a);
    std::fprintf(stderr, "\nby |mid| bucket:");
    for (int b = 0; b < 16; ++b) std::fprintf(stderr, " %d", alpha_bucket[b]);
    std::fprintf(stderr, "\n");

    // Free train residuals before the eval pass (memory bound).
    for (auto& tr : tracks) {
        if (tr.split == "train") {
            tr.leaves.clear();
            tr.leaves.shrink_to_fit();
            tr.cross0.clear();
            tr.cross1.clear();
        }
    }
    auto regress = [](const Leaf& lf, int a) {
        std::vector<int64_t> out(lf.r.size());
        for (size_t i = 0; i < lf.r.size(); ++i) {
            int64_t pred = 0;
            if (lf.partner_known[i]) {
                int64_t prod = int64_t(a) * lf.partner[i];
                pred = (prod + (prod >= 0 ? 64 : -64)) / 128;
            }
            out[i] = lf.r[i] - pred;
        }
        return out;
    };

    // Per-track aggregates (parallel over tracks, integer sums exact).
    struct TrackOut {
        std::map<std::string, Agg> agg;
        // C5 KT audit bits: [base, +mag, +signmag, +exact, +mag+prev]
        double kt[5] = {};
        int64_t kt_pairs = 0;
        // Direction swap per frame.
        int64_t dir_base = 0, dir_adm = 0, dir_frames = 0;
    };
    std::vector<TrackOut> outs(tracks.size());

#pragma omp parallel for schedule(dynamic)
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        Track& tr = tracks[ti];
        if (tr.split != eval_split) continue;
        TrackOut& out = outs[ti];
        // Baseline components per leaf.
        for (auto& lf : tr.leaves) {
            if (lf.r.empty()) continue;
            int64_t rice = rice_bits(lf.r);
            int64_t part = partitioned_bits(lf.r);
            int64_t arith = arith_bits(lf.r);
            int64_t bp_plain = bp_bits(lf.r, false);
            lf.bp_enh = bp_bits(lf.r, true);
            const CrossResiduals* cross = nullptr;
            if (lf.stream == 1) cross = &tr.cross0[lf.frame];
            else cross = &tr.cross1[lf.frame];
            lf.bp_cross = bp_bits(lf.r, true, cross, lf.seg_off + lf.warmup);
            lf.other = std::min({rice, part, arith, bp_plain, lf.bp_enh});
            lf.base = lf.stream == 1 ? std::min(lf.other, lf.bp_cross)
                                     : lf.other;
        }
        // Direction swap: per frame, shipped (s1|cross) vs swapped
        // (s0|cross, s1 plain), 1 bit/frame charged to admission.
        {
            std::map<int, std::pair<int64_t, int64_t>> frame_bits;
            for (auto& lf : tr.leaves) {
                if (lf.r.empty()) continue;
                int64_t shipped = lf.base;
                int64_t swapped = lf.stream == 0
                                      ? std::min(lf.other, lf.bp_cross)
                                      : lf.other;
                frame_bits[lf.frame].first += shipped;
                frame_bits[lf.frame].second += swapped;
            }
            for (auto& [fr, bs] : frame_bits) {
                out.dir_base += bs.first;
                out.dir_adm += std::min(bs.first, bs.second + 1);
                out.dir_frames++;
            }
        }
        for (auto& lf : tr.leaves) {
            if (lf.r.empty()) continue;
            const int64_t n = static_cast<int64_t>(lf.r.size());
            const CrossResiduals* cross0 = &tr.cross0[lf.frame];
            size_t cross_off = lf.seg_off + lf.warmup;
            out.agg["baseline_self"].add(lf.base, lf.base, n);
            if (lf.stream == 1) {
                // Shipped cross value vs enhanced-only admission.
                out.agg["c5_shipped_cross_vs_enh"].add(
                    lf.other, std::min(lf.other, lf.bp_cross), n);
                // C5 regression variants.
                auto eval_transform = [&](const char* name,
                                          const std::vector<int64_t>& t,
                                          int64_t charge) {
                    int64_t enh = bp_bits(t, true);
                    int64_t cr = bp_bits(t, true, cross0, cross_off);
                    int64_t v = std::min(enh, cr) + charge;
                    // Admission also against other methods on t.
                    v = std::min(v, std::min(rice_bits(t),
                                             partitioned_bits(t)) + charge);
                    out.agg[name].add(lf.base, v, n);
                    out.agg[std::string(name) + "_enhonly"].add(
                        lf.base, enh + charge, n);
                };
                int a_mode = alpha_mode.count(lf.decorr)
                                 ? alpha_mode[lf.decorr] : 0;
                eval_transform("c5_regress_global", regress(lf, a_mode), 0);
                {
                    std::vector<int64_t> t(lf.r.size());
                    for (size_t i = 0; i < lf.r.size(); ++i) {
                        int64_t pred = 0;
                        if (lf.partner_known[i]) {
                            int b = std::min(15, mag_bucket(lf.partner[i], 15));
                            int64_t prod =
                                int64_t(alpha_bucket[b]) * lf.partner[i];
                            pred = (prod + (prod >= 0 ? 64 : -64)) / 128;
                        }
                        t[i] = lf.r[i] - pred;
                    }
                    eval_transform("c5_regress_piecewise", t, 0);
                }
                // Per-leaf alpha: Rice-screen grid, exact top-2.
                {
                    std::vector<std::pair<int64_t, int>> cand;
                    for (int a = -128; a <= 127; a += 16) {
                        auto t = regress(lf, a);
                        cand.push_back({rice_bits(t), a});
                    }
                    std::sort(cand.begin(), cand.end());
                    int a0 = cand[0].second;
                    cand.clear();
                    for (int a = std::max(-128, a0 - 16);
                         a <= std::min(127, a0 + 16); a += 2) {
                        auto t = regress(lf, a);
                        cand.push_back({rice_bits(t), a});
                    }
                    std::sort(cand.begin(), cand.end());
                    int64_t best = INT64_MAX;
                    for (int j = 0; j < 2 && j < (int)cand.size(); ++j) {
                        auto t = regress(lf, cand[j].second);
                        int64_t v = std::min(bp_bits(t, true),
                                             bp_bits(t, true, cross0,
                                                     cross_off)) + 8;
                        v = std::min(v, rice_bits(t) + 8);
                        best = std::min(best, v);
                    }
                    out.agg["c5_regress_perleaf"].add(lf.base, best, n);
                }
                // KT conditional-entropy audit (pairs with known mid).
                {
                    KT kt[5];
                    int64_t prev_b = 0, prev_a = 0;
                    bool have_prev = false;
                    for (size_t i = 0; i < lf.r.size(); ++i) {
                        if (!lf.partner_known[i]) continue;
                        int64_t b = lf.r[i], a = lf.partner[i];
                        int pb = have_prev ? mag_bucket(prev_b) : 0;
                        int pa = have_prev ? mag_bucket(prev_a) : 0;
                        int am = mag_bucket(a);
                        int as = a < 0 ? 1 : 0;
                        int aexact = static_cast<int>(
                            std::max<int64_t>(-8, std::min<int64_t>(7, a))) + 8;
                        // Feature vectors per audit variant.
                        int64_t feat[5] = {pb,
                                           pb * 8 + am,
                                           (pb * 8 + am) * 2 + as,
                                           pb * 16 + aexact,
                                           (pb * 8 + am) * 8 + pa};
                        auto code_b = [&](int v) {
                            // zero / sign / length-unary / mantissa,
                            // stage in context.
                            int64_t f = feat[v];
                            kt[v].code(f * 64 + 0, b == 0 ? 1 : 0);
                            if (b != 0) {
                                kt[v].code(f * 64 + 1, b < 0 ? 1 : 0);
                                uint64_t m = b >= 0 ? uint64_t(b)
                                                    : uint64_t(-(b + 1)) + 1;
                                int len = std::bit_width(m) - 1;
                                for (int j = 0; j < len; ++j)
                                    kt[v].code(f * 64 + 2 + std::min(j, 20), 0);
                                kt[v].code(f * 64 + 2 + std::min(len, 20), 1);
                                for (int j = len - 1; j >= 0; --j)
                                    kt[v].code(f * 64 + 24 + std::min(j, 20),
                                               int((m >> j) & 1u));
                            }
                        };
                        for (int v = 0; v < 5; ++v) code_b(v);
                        prev_b = b;
                        prev_a = a;
                        have_prev = true;
                        out.kt_pairs++;
                    }
                    for (int v = 0; v < 5; ++v) out.kt[v] += kt[v].bits;
                }
            }
            // ---- C4 outlier separation (both streams) ----
            {
                // Candidate thresholds from |r| quantiles + powers.
                std::vector<int64_t> absr;
                absr.reserve(lf.r.size());
                for (int64_t v : lf.r) absr.push_back(v >= 0 ? v : -v);
                std::vector<int64_t> sorted = absr;
                std::sort(sorted.begin(), sorted.end());
                std::vector<int64_t> cand_t;
                for (double q : {0.90, 0.95, 0.975, 0.99, 0.995}) {
                    size_t idx = std::min(sorted.size() - 1,
                                          size_t(q * sorted.size()));
                    cand_t.push_back(sorted[idx]);
                }
                for (int64_t t : {2, 4, 8, 16, 32, 64, 128, 256, 512, 1024})
                    cand_t.push_back(t);
                std::sort(cand_t.begin(), cand_t.end());
                cand_t.erase(std::unique(cand_t.begin(), cand_t.end()),
                             cand_t.end());
                struct Screen { int64_t score, t; };
                std::vector<Screen> screens;
                for (int64_t t : cand_t) {
                    int64_t outliers = 0;
                    std::vector<int64_t> rem(lf.r.size()), vals;
                    std::vector<uint64_t> gaps;
                    int64_t last = -1;
                    for (size_t i = 0; i < lf.r.size(); ++i) {
                        if (absr[i] > t) {
                            outliers++;
                            rem[i] = 0;
                            vals.push_back((lf.r[i] < 0 ? -1 : 1) *
                                           (absr[i] - t));
                            gaps.push_back(uint64_t(int64_t(i) - last - 1));
                            last = int64_t(i);
                        } else rem[i] = lf.r[i];
                    }
                    if (outliers == 0 || outliers > int64_t(lf.r.size()) / 4)
                        continue;
                    int64_t score = rice_bits(rem) + rice_bits(vals) +
                                    unsigned_rice_bits(gaps);
                    screens.push_back({score, t});
                }
                if (!screens.empty()) {
                    std::sort(screens.begin(), screens.end(),
                              [](auto& x, auto& y) { return x.score < y.score; });
                    int64_t best_zero = INT64_MAX, best_clip = INT64_MAX,
                            best_mask = INT64_MAX, best_two = INT64_MAX;
                    const CrossResiduals* cross =
                        lf.stream == 1 ? cross0 : nullptr;
                    for (int j = 0; j < 3 && j < (int)screens.size(); ++j) {
                        int64_t t = screens[j].t;
                        std::vector<char> mask(lf.r.size(), 0);
                        std::vector<int64_t> rem_zero(lf.r.size()),
                            rem_clip(lf.r.size()), vals;
                        std::vector<uint64_t> gaps;
                        int64_t last = -1;
                        for (size_t i = 0; i < lf.r.size(); ++i) {
                            if (absr[i] > t) {
                                mask[i] = 1;
                                rem_zero[i] = 0;
                                rem_clip[i] = lf.r[i] < 0 ? -t : t;
                                vals.push_back((lf.r[i] < 0 ? -1 : 1) *
                                               (absr[i] - t));
                                gaps.push_back(
                                    uint64_t(int64_t(i) - last - 1));
                                last = int64_t(i);
                            } else {
                                rem_zero[i] = lf.r[i];
                                rem_clip[i] = lf.r[i];
                            }
                        }
                        // Position bits: gaps vs KT bitmap (context:
                        // prev outlier, remainder local scale, own
                        // remainder magnitude). Remainder first.
                        int64_t pos_gap = unsigned_rice_bits(gaps) + 13;
                        KT kt;
                        for (size_t i = 0; i < lf.r.size(); ++i) {
                            int64_t local = 0;
                            for (int d = -8; d <= 8; ++d) {
                                int64_t idx = int64_t(i) + d;
                                if (idx >= 0 && idx < int64_t(lf.r.size()))
                                    local = std::max(
                                        local, rem_zero[size_t(idx)] >= 0
                                                   ? rem_zero[size_t(idx)]
                                                   : -rem_zero[size_t(idx)]);
                            }
                            int ctx = (i && mask[i - 1] ? 64 : 0) +
                                      mag_bucket(local) * 8 +
                                      mag_bucket(rem_zero[i]);
                            kt.code(ctx, mask[i] ? 1 : 0);
                        }
                        int64_t pos = std::min(pos_gap,
                                               int64_t(std::ceil(kt.bits)) + 2);
                        int64_t val_bits =
                            std::min(rice_bits(vals), arith_bits(vals));
                        auto rem_bits = [&](const std::vector<int64_t>& rem) {
                            // Rice + enhanced/cross bitplane only:
                            // arith/partitioned trials omitted, so
                            // variant bits are a conservative upper
                            // bound (admission can only improve).
                            int64_t v = std::min(rice_bits(rem),
                                                 bp_bits(rem, true));
                            if (cross)
                                v = std::min(v, bp_bits(rem, true, cross,
                                                        cross_off));
                            return v;
                        };
                        // Syntax charge: threshold 12 + mode/flags 4.
                        best_zero = std::min(
                            best_zero,
                            rem_bits(rem_zero) + pos + val_bits + 16);
                        best_clip = std::min(
                            best_clip,
                            rem_bits(rem_clip) + pos + val_bits + 16);
                        int64_t masked = INT64_MAX;
                        if (lf.r.size() >= 256) {
                            auto bytes = encode_masked_bitplane(
                                lf.r, mask, cross, cross_off);
                            masked = 27 + 8 * int64_t(bytes.size());
                            best_mask = std::min(
                                best_mask, masked + pos + val_bits + 16);
                        }
                        // Two thresholds: T2 = 4*T (charged extra 12).
                        {
                            int64_t t2 = 4 * t + 1;
                            std::vector<int64_t> mid_vals, high_vals;
                            KT kt_high;
                            for (size_t i = 0; i < lf.r.size(); ++i) {
                                if (!mask[i]) continue;
                                int high = absr[i] > t2 ? 1 : 0;
                                kt_high.code(mag_bucket(rem_zero[i]), high);
                                int64_t s = (lf.r[i] < 0 ? -1 : 1) *
                                            (absr[i] - (high ? t2 : t));
                                (high ? high_vals : mid_vals).push_back(s);
                            }
                            int64_t vbits =
                                int64_t(std::ceil(kt_high.bits)) + 2;
                            if (!mid_vals.empty())
                                vbits += std::min(rice_bits(mid_vals),
                                                  arith_bits(mid_vals));
                            if (!high_vals.empty())
                                vbits += std::min(rice_bits(high_vals),
                                                  arith_bits(high_vals));
                            if (masked != INT64_MAX) {
                                best_two = std::min(
                                    best_two, masked + pos + vbits + 28);
                            }
                        }
                    }
                    out.agg["c4_zeroed"].add(lf.base, best_zero, n);
                    out.agg["c4_clipped"].add(lf.base, best_clip, n);
                    if (best_mask != INT64_MAX)
                        out.agg["c4_masked"].add(lf.base, best_mask, n);
                    if (best_two != INT64_MAX)
                        out.agg["c4_two_threshold"].add(lf.base, best_two, n);
                    int64_t best_any = std::min(
                        {best_zero, best_clip, best_mask, best_two});
                    out.agg["c4_best"].add(lf.base, best_any, n);
                }
            }
        }
    }

    std::map<std::string, Agg> total, transient, tonal;
    std::map<std::string, std::map<std::string, Agg>> by_perf;
    double kt[5] = {};
    int64_t kt_pairs = 0, dir_base = 0, dir_adm = 0, dir_frames = 0;
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        if (tracks[ti].split != eval_split) continue;
        for (auto& [name, a] : outs[ti].agg) {
            total[name].merge(a);
            by_perf[tracks[ti].performer][name].merge(a);
            (transient_performer(tracks[ti].performer) ? transient
                                                       : tonal)[name]
                .merge(a);
        }
        for (int v = 0; v < 5; ++v) kt[v] += outs[ti].kt[v];
        kt_pairs += outs[ti].kt_pairs;
        dir_base += outs[ti].dir_base;
        dir_adm += outs[ti].dir_adm;
        dir_frames += outs[ti].dir_frames;
    }
    std::printf("== %s total ==\n", eval_split.c_str());
    for (auto& [name, a] : total) print_agg(name.c_str(), a);
    std::printf("== transient performers (Komiku/Cullah/Jesse) ==\n");
    for (auto& [name, a] : transient) print_agg(name.c_str(), a);
    std::printf("== other performers ==\n");
    for (auto& [name, a] : tonal) print_agg(name.c_str(), a);
    std::printf("== by performer (c4_best, c5_regress_perleaf) ==\n");
    for (auto& [perf, m] : by_perf) {
        std::printf("-- %s\n", perf.c_str());
        for (const char* name : {"c4_best", "c4_masked",
                                 "c5_regress_perleaf", "c5_regress_global",
                                 "c5_shipped_cross_vs_enh"})
            if (m.count(name)) print_agg(name, m[name]);
    }
    std::printf("{\"variant\":\"c5_direction_swap\",\"base_bits\":%lld,"
                "\"adm_bits\":%lld,\"adm_pct\":%.4f,\"frames\":%lld}\n",
                (long long)dir_base, (long long)dir_adm,
                dir_base ? (double(dir_adm) / dir_base - 1) * 100 : 0,
                (long long)dir_frames);
    const char* kt_names[5] = {"kt_base_prevb", "kt_plus_midmag",
                               "kt_plus_signmag", "kt_plus_exactsmall",
                               "kt_plus_mag_prev"};
    for (int v = 0; v < 5; ++v)
        std::printf("{\"variant\":\"%s\",\"bits\":%.1f,\"bits_per_pair\":%.5f,"
                    "\"pairs\":%lld,\"gain_bps_vs_base\":%.5f}\n",
                    kt_names[v], kt[v],
                    kt_pairs ? kt[v] / kt_pairs : 0, (long long)kt_pairs,
                    kt_pairs ? (kt[0] - kt[v]) / kt_pairs : 0);
    return 0;
}
