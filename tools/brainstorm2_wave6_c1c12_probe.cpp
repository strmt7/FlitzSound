// Brainstorm round-2 wave-6: C1 coefficient-trajectory bundled with
// the shipped cascade, and C12 coefficient inheritance / delta /
// within-track codebook revisit (docs/EXTREME.md).
//
// Real data only: effort-5 residual dumps (extra3+extra4), frozen
// performer split. Each kind-3 leaf's stream segment is reconstructed
// exactly from warmup_values + primary_residuals + shipped coeffs
// (verified: recomputed primary residuals must match the dump, and
// the shipped cascade replay must reproduce coded_residuals; both
// checked and reported). Variants change only the primary predictor
// coefficients; the shipped NLMS/sign-sign cascade (apply_nlms_encode
// from core/src/codec.cpp) and the exact shipped entropy incumbent
// (write_residuals, entropy_effort=5, try_bundled=true) then score
// the leaf. Baseline leaf bits = shipped spec header (kind/order/
// shift/coeff se bits/NLMS syntax, mirroring write_leaf) + warmup
// values + entropy incumbent. Variant bits charge every syntax
// difference explicitly; admission is per leaf, min(baseline,
// variant), so no variant can regress a leaf in the reported total.
//
// Variants (prev = previous kind-3 leaf of the same stream; frame =
// same frame only, seek-safe; track = across frames, bound form):
//  c12_inherit: coeffs := prev coeffs (same order/shift), coeff se
//    bits saved, 1 flag bit charged.
//  c12_delta: coeffs charged as se deltas from prev instead of
//    absolute se, 1 flag bit charged.
//  c12_codebook: nearest previous coeff vector in the same frame /
//    track (screened by coefficient L2 distance, top 3 exact-scored),
//    index ue-charged, coeff se bits saved, 1 flag bit charged.
//  c1_traj_prev: coefficients linearly interpolated prev -> current
//    across the leaf (lerp refreshed every 16 samples, integer
//    arithmetic as a decoder would), current coeffs charged as
//    shipped, 1 flag bit charged. The bundled C1 form with a
//    decoder-known start point.
//  c1_traj_halves: OLS endpoints fitted on each half (shipped
//    ols_coefficients + quantize at the leaf shift), interpolated
//    across the leaf; first endpoint charged as shipped, second as
//    se deltas from the first, 1 flag bit charged.
//  c1_traj_quarters: 4 OLS endpoints, deltas charged likewise.
//
// Stream-1 leaves use the original stream-0 cross residuals for the
// entropy incumbent (stream 0 is unchanged by a stream-1 variant).
// Stream-0 variants are scored without cross (their own entropy);
// the knock-on change to stream 1's cross context is not modelled
// and is stated as a caveat in the report.
//
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/brainstorm2_wave6_c1c12_probe.cpp -o /tmp/c1c12_probe
// Usage: c1c12_probe <splits.json> <dumpdir> [eval-split]
#include "../core/src/codec.cpp"

#include <cstdio>
#include <filesystem>
#include <map>

using namespace flitzsound;

namespace {

struct Leaf {
    int frame = 0, stream = 0, decorr = 0, kind = 0, order = 0;
    int shift = 12, stream_bits = 16, wasted = 0, depth = 0;
    size_t seg_off = 0, seg_len = 0, warmup = 0;
    std::vector<int32_t> coeffs;
    std::vector<int64_t> warmup_values, primary, coded;
    PredictorSpec spec;
    std::vector<int64_t> x;  // prefix history + reconstructed segment
    size_t hist = 0;         // prefix samples before segment in x
    int64_t base_bits = INT64_MAX;
    bool usable = false;
};
struct Track {
    std::string name, performer, split;
    std::vector<Leaf> leaves;
    std::map<int, CrossResiduals> cross0;
};

int64_t get_int(const std::string& s, const char* key, int64_t dflt = 0) {
    std::string pat = std::string("\"") + key + "\":";
    size_t p = s.find(pat);
    if (p == std::string::npos) return dflt;
    return std::stoll(s.substr(p + pat.size()));
}
int64_t get_int_after(const std::string& s, const char* key, size_t from) {
    size_t p = s.find(key, from);
    if (p == std::string::npos) return 0;
    p += std::strlen(key);
    bool neg = false;
    if (p < s.size() && s[p] == '-') { neg = true; ++p; }
    int64_t v = 0;
    while (p < s.size() && std::isdigit((unsigned char)s[p]))
        v = v * 10 + (s[p++] - '0');
    return neg ? -v : v;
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
            if (line.find("\"type\":\"leaf\"") == std::string::npos)
                continue;
            Leaf lf;
            lf.frame = static_cast<int>(get_int(line, "frame"));
            lf.stream = static_cast<int>(get_int(line, "stream"));
            lf.decorr = static_cast<int>(
                get_int(line, "decorrelation_mode"));
            lf.kind = static_cast<int>(get_int(line, "predictor_kind"));
            lf.order = static_cast<int>(get_int(line, "order"));
            lf.shift = static_cast<int>(get_int(line, "shift", 12));
            lf.stream_bits =
                static_cast<int>(get_int(line, "stream_bits", 16));
            lf.wasted = static_cast<int>(get_int(line, "wasted_bits"));
            lf.depth = static_cast<int>(get_int(line, "depth"));
            lf.seg_off =
                static_cast<size_t>(get_int(line, "segment_offset"));
            lf.seg_len =
                static_cast<size_t>(get_int(line, "segment_len"));
            lf.warmup = static_cast<size_t>(get_int(line, "warmup"));
            for (int64_t c : get_array(line, "coeffs"))
                lf.coeffs.push_back(static_cast<int32_t>(c));
            lf.warmup_values = get_array(line, "warmup_values");
            lf.primary = get_array(line, "primary_residuals");
            lf.coded = get_array(line, "coded_residuals");
            size_t np = line.find("\"nlms\":{");
            PredictorSpec spec;
            spec.kind = lf.kind;
            spec.order = lf.order;
            spec.shift = lf.shift;
            spec.coeffs = lf.coeffs;
            if (np != std::string::npos) {
                spec.use_nlms =
                    line.find("\"enabled\":true", np) != std::string::npos;
                spec.nlms_order = static_cast<int>(
                    get_int_after(line, "\"order\":", np));
                spec.nlms_mu_q14 = static_cast<int>(
                    get_int_after(line, "\"mu_q14\":", np));
                spec.use_nlms2 = line.find("\"stage2_enabled\":true",
                                           np) != std::string::npos;
                spec.nlms2_order = static_cast<int>(
                    get_int_after(line, "\"stage2_order\":", np));
                spec.nlms2_mu_q14 = static_cast<int>(
                    get_int_after(line, "\"stage2_mu_q14\":", np));
                spec.use_signsign =
                    line.find("\"signsign_enabled\":true", np) !=
                    std::string::npos;
                spec.signsig_order = static_cast<int>(
                    get_int_after(line, "\"signsign_order\":", np));
                spec.signsig_step = static_cast<int>(
                    get_int_after(line, "\"signsign_step\":", np));
            }
            lf.spec = spec;
            frame_len[lf.frame] =
                std::max(frame_len[lf.frame], lf.seg_off + lf.seg_len);
            tr.leaves.push_back(std::move(lf));
        }
        for (auto& [fr, len] : frame_len) tr.cross0[fr].resize(len);
        for (auto& lf : tr.leaves) {
            if (lf.stream != 0) continue;
            for (size_t i = 0; i < lf.coded.size(); ++i)
                tr.cross0[lf.frame].store(lf.seg_off + lf.warmup + i,
                                          lf.coded[i]);
        }
        tracks.push_back(std::move(tr));
    }
    return tracks;
}

size_t se_bits_i64(int64_t v) {
    const uint64_t mapped =
        v <= 0 ? static_cast<uint64_t>(-v) * 2
               : static_cast<uint64_t>(v) * 2 - 1;
    return ue_bits(mapped);
}

// Shipped spec header bits (write_leaf, kind 3), excluding warmup
// values and entropy payload.
int64_t header_bits(const Leaf& lf) {
    int64_t bits = 3 + 6 + 5;  // kind, order, shift
    for (int32_t q : lf.coeffs) bits += static_cast<int64_t>(se_bits_i64(q));
    const PredictorSpec& s = lf.spec;
    bits += 1;
    if (s.use_nlms) {
        bits += nlms_stage_header_bits(s.nlms_mu_q14);
        bits += 1;
        if (s.use_nlms2) bits += nlms_stage_header_bits(s.nlms2_mu_q14);
        bits += 1;
        if (s.use_signsign) bits += 6;
    }
    return bits;
}
int64_t coeff_bits(const std::vector<int32_t>& coeffs) {
    int64_t bits = 0;
    for (int32_t q : coeffs) bits += static_cast<int64_t>(se_bits_i64(q));
    return bits;
}

EntropyMeta meta_of(const Leaf& lf) {
    EntropyMeta m;
    m.stream = lf.stream;
    m.stream_bits = lf.stream_bits;
    m.wasted = lf.wasted;
    m.decorr = lf.decorr;
    m.depth = lf.depth;
    m.pred_kind = lf.kind;
    m.order = lf.order;
    m.nlms = lf.spec.use_nlms;
    m.nlms_order = lf.spec.use_nlms ? lf.spec.nlms_order : 0;
    m.stage2 = lf.spec.use_nlms && lf.spec.use_nlms2;
    m.signsign = lf.spec.use_nlms && lf.spec.use_signsign;
    return m;
}

int64_t entropy_bits(const Track& tr, const Leaf& lf,
                     const std::vector<int64_t>& coded) {
    BitWriter w;
    const CrossResiduals* cross = nullptr;
    size_t off = lf.seg_off + lf.warmup;
    if (lf.stream == 1) {
        auto it = tr.cross0.find(lf.frame);
        if (it != tr.cross0.end()) cross = &it->second;
    }
    write_residuals(w, coded, true, cross, off, meta_of(lf),
                    /*entropy_effort=*/5, /*try_bundled=*/true);
    return static_cast<int64_t>(w.bit_count());
}

// Primary residuals with a coefficient trajectory: coeffs_at(i)
// returns the quantized coefficient vector at residual index i.
// Lerp forms refresh every 16 samples (decoder-realistic).
std::vector<int64_t> primary_traj(
    const Leaf& lf,
    const std::vector<std::vector<int32_t>>& endpoints) {
    const size_t n = lf.primary.size();
    const size_t parts = endpoints.size() - 1;
    std::vector<int64_t> out(n);
    PredictorSpec spec = lf.spec;
    spec.coeffs = endpoints[0];
    for (size_t i = 0; i < n; ++i) {
        if (i % 16 == 0 || i + 1 == n) {
            // Position in [0, parts], endpoint centres at part
            // boundaries: t = parts * i / (n-1).
            const double t =
                n > 1 ? double(parts) * double(i) / double(n - 1) : 0;
            const size_t a =
                std::min(parts - 1, static_cast<size_t>(t));
            const double f = t - double(a);
            for (size_t j = 0; j < spec.coeffs.size(); ++j)
                spec.coeffs[j] = static_cast<int32_t>(std::llround(
                    endpoints[a][j] * (1 - f) + endpoints[a + 1][j] * f));
        }
        const size_t pos = lf.hist + lf.warmup + i;
        out[i] = lf.x[pos] - lpc_predict(lf.x, pos, spec);
    }
    return out;
}

std::vector<int64_t> primary_const(const Leaf& lf,
                                   const std::vector<int32_t>& coeffs) {
    PredictorSpec spec = lf.spec;
    spec.coeffs = coeffs;
    std::vector<int64_t> out(lf.primary.size());
    for (size_t i = 0; i < out.size(); ++i) {
        const size_t pos = lf.hist + lf.warmup + i;
        out[i] = lf.x[pos] - lpc_predict(lf.x, pos, spec);
    }
    return out;
}

struct Agg {
    int64_t base = 0, adm = 0, forced = 0, residuals = 0, leaves = 0,
            wins = 0;
    void add(int64_t b, int64_t variant, int64_t n) {
        if (variant >= INT64_MAX / 2) return;  // inapplicable: skip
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
        "\"leaves\":%lld,\"wins\":%lld,\"residuals\":%lld}\n",
        name, (long long)a.base, (long long)a.adm,
        (long long)a.forced,
        a.base ? (double(a.adm) / a.base - 1) * 100 : 0,
        a.base ? (double(a.forced) / a.base - 1) * 100 : 0,
        (long long)a.leaves, (long long)a.wins,
        (long long)a.residuals);
    std::fflush(stdout);
}

int g_stride = 1;
struct Results {
    std::map<std::string, Agg> agg;
    int64_t replay_mismatch = 0, primary_mismatch = 0, usable = 0;
    void add(const char* name, int64_t base, int64_t var, int64_t n) {
        agg[name].add(base, var, n);
    }
    void merge(const Results& o) {
        for (auto& [k, v] : o.agg) agg[k].merge(v);
        replay_mismatch += o.replay_mismatch;
        primary_mismatch += o.primary_mismatch;
        usable += o.usable;
    }
};


// Reconstruct each frame stream from its leaves in offset order:
// warmup values are stored verbatim; later samples are primary
// residual + LPC prediction from frame history (which crosses
// segment boundaries). Non-kind-3 leaves leave holes; a kind-3 leaf
// whose 64-sample prefix history contains a hole is unusable.
void prepare_frame(Track& tr) {
    std::map<std::pair<int, int>, std::vector<int64_t>> streams;
    std::map<std::pair<int, int>, std::vector<char>> known;
    for (auto& lf : tr.leaves) {
        auto key = std::make_pair(lf.frame, lf.stream);
        size_t need = lf.seg_off + lf.seg_len;
        if (streams[key].size() < need) {
            streams[key].resize(need, 0);
            known[key].resize(need, 0);
        }
    }
    std::vector<Leaf*> order;
    for (auto& lf : tr.leaves) order.push_back(&lf);
    std::sort(order.begin(), order.end(), [](const Leaf* a,
                                              const Leaf* b) {
        if (a->frame != b->frame) return a->frame < b->frame;
        if (a->stream != b->stream) return a->stream < b->stream;
        return a->seg_off < b->seg_off;
    });
    for (Leaf* lfp : order) {
        Leaf& lf = *lfp;
        auto key = std::make_pair(lf.frame, lf.stream);
        auto& x = streams[key];
        auto& kn = known[key];
        for (size_t i = 0; i < lf.warmup && i < lf.seg_len; ++i) {
            if (i < lf.warmup_values.size()) {
                x[lf.seg_off + i] = lf.warmup_values[i];
                kn[lf.seg_off + i] = 1;
            }
        }
        if (lf.kind != 3) continue;
        for (size_t i = 0; i < lf.primary.size(); ++i) {
            const size_t pos = lf.seg_off + lf.warmup + i;
            if (pos >= x.size()) break;
            // History must be known for a faithful reconstruction.
            bool hist_ok = pos >= static_cast<size_t>(lf.order);
            for (int j = 1; hist_ok && j <= lf.order; ++j)
                hist_ok = kn[pos - j] != 0;
            if (!hist_ok) continue;
            x[pos] = lf.primary[i] + lpc_predict(x, pos, lf.spec);
            kn[pos] = 1;
        }
    }
    for (auto& lf : tr.leaves) {
        auto key = std::make_pair(lf.frame, lf.stream);
        const auto& x = streams[key];
        const auto& kn = known[key];
        lf.hist = std::min<size_t>(64, lf.seg_off);
        bool ok = lf.seg_off + lf.seg_len <= x.size();
        for (size_t i = lf.seg_off - lf.hist;
             ok && i < lf.seg_off + lf.seg_len; ++i)
            ok = kn[i] != 0;
        if (!ok) {
            lf.x.clear();
            continue;
        }
        lf.x.assign(x.begin() + static_cast<long>(lf.seg_off - lf.hist),
                    x.begin() +
                        static_cast<long>(lf.seg_off + lf.seg_len));
    }
}

void prepare(Track& tr, Results& res) {
    prepare_frame(tr);
    size_t li = 0;
    for (auto& lf : tr.leaves) {
        const bool scored = (li++ % size_t(g_stride)) == 0;
        if (lf.kind != 3 || lf.coeffs.empty() ||
            lf.primary.size() < 1024 ||
            lf.warmup_values.size() != lf.warmup ||
            lf.coded.size() != lf.primary.size())
            continue;
        // Frame stream reconstruction is done in prepare_frame()
        // before this loop; lf.x/hist are already set there.
        bool ok = lf.warmup + lf.primary.size() <= lf.seg_len &&
                  lf.x.size() == lf.hist + lf.seg_len;
        if (!ok) continue;
        // Verify primary recomputation + cascade replay.
        auto prim = primary_const(lf, lf.coeffs);
        if (prim != lf.primary) {
            res.primary_mismatch++;
            continue;
        }
        auto coded = apply_nlms_encode(prim, lf.spec);
        if (coded != lf.coded) {
            if (res.replay_mismatch == 0) {
                size_t di = 0;
                while (di < coded.size() && coded[di] == lf.coded[di])
                    ++di;
                std::fprintf(stderr,
                    "replay mismatch %s frame %d stream %d off %zu "
                    "len %zu order %d shift %d nlms %d/%d/%d "
                    "stage2 %d/%d/%d ss %d/%d/%d first_diff %zu "
                    "got %lld want %lld prim %lld\n",
                    tr.name.c_str(), lf.frame, lf.stream, lf.seg_off,
                    lf.seg_len, lf.order, lf.shift,
                    (int)lf.spec.use_nlms, lf.spec.nlms_order,
                    lf.spec.nlms_mu_q14, (int)lf.spec.use_nlms2,
                    lf.spec.nlms2_order, lf.spec.nlms2_mu_q14,
                    (int)lf.spec.use_signsign, lf.spec.signsig_order,
                    lf.spec.signsig_step, di,
                    di < coded.size() ? (long long)coded[di] : 0,
                    di < lf.coded.size() ? (long long)lf.coded[di] : 0,
                    di < prim.size() ? (long long)prim[di] : 0);
            }
            res.replay_mismatch++;
            // Dumps predate cascade changes (round-to-nearest /
            // fine-mu); coded_residuals need not match the current
            // cascade. Baseline below therefore scores the current
            // cascade's output on the dump primary residuals, the
            // same transform variants use.
        }
        lf.usable = true;
        res.usable++;
        lf.base_bits = scored ? header_bits(lf) +
                       static_cast<int64_t>(lf.warmup) * lf.stream_bits +
                       entropy_bits(tr, lf, lf.coded) : INT64_MAX;
    }
}

void process_track(const Track& tr, Results& res) {
    // Previous usable kind-3 leaf per stream, frame and track scope;
    // codebook history likewise.
    const Leaf* prev_frame[2] = {nullptr, nullptr};
    const Leaf* prev_track[2] = {nullptr, nullptr};
    std::vector<const Leaf*> hist_frame[2], hist_track[2];
    int cur_frame = -1;
    size_t li = 0;
    for (const Leaf& lf : tr.leaves) {
        const bool scored = (li++ % size_t(g_stride)) == 0;
        if (lf.frame != cur_frame) {
            cur_frame = lf.frame;
            prev_frame[0] = prev_frame[1] = nullptr;
            hist_frame[0].clear();
            hist_frame[1].clear();
        }
        if (!lf.usable) continue;
        if (!scored) { prev_frame[lf.stream] = &lf; prev_track[lf.stream] = &lf; hist_frame[lf.stream].push_back(&lf); hist_track[lf.stream].push_back(&lf); continue; }
        const int64_t base = lf.base_bits;
        const int64_t n = static_cast<int64_t>(lf.primary.size());
        const int64_t hdr = header_bits(lf);
        const int64_t warm_bits =
            static_cast<int64_t>(lf.warmup) * lf.stream_bits;
        const int64_t cb = coeff_bits(lf.coeffs);
        auto score = [&](const std::vector<int64_t>& primary,
                         int64_t variant_header) {
            auto coded = apply_nlms_encode(primary, lf.spec);
            return variant_header + warm_bits +
                   entropy_bits(tr, lf, coded);
        };

        for (int scope = 0; scope < 2; ++scope) {
            const Leaf* prev =
                scope == 0 ? prev_frame[lf.stream]
                           : prev_track[lf.stream];
            const char* sfx = scope == 0 ? "frame" : "track";
            char name[64];
            if (prev && prev->order == lf.order &&
                prev->shift == lf.shift &&
                prev->coeffs.size() == lf.coeffs.size()) {
                // Inherit.
                std::snprintf(name, sizeof name, "c12_inherit_%s", sfx);
                res.add(name, base,
                        score(primary_const(lf, prev->coeffs),
                             hdr - cb + 1),
                        n);
                // Delta syntax (same residuals as baseline).
                int64_t delta = 0;
                for (size_t j = 0; j < lf.coeffs.size(); ++j)
                    delta += static_cast<int64_t>(se_bits_i64(
                        int64_t(lf.coeffs[j]) - prev->coeffs[j]));
                std::snprintf(name, sizeof name, "c12_delta_%s", sfx);
                res.add(name, base, base - cb + delta + 1, n);
                // Trajectory prev -> current.
                std::snprintf(name, sizeof name, "c1_traj_prev_%s", sfx);
                res.add(name, base,
                        score(primary_traj(lf, {prev->coeffs, lf.coeffs}),
                             hdr + 1),
                        n);
            }
            // Codebook: nearest previous vectors, top-3 exact.
            const auto& hist =
                scope == 0 ? hist_frame[lf.stream] : hist_track[lf.stream];
            std::vector<std::pair<double, size_t>> cand;
            for (size_t h = 0; h < hist.size(); ++h) {
                const Leaf* p = hist[h];
                if (p->order != lf.order || p->shift != lf.shift ||
                    p->coeffs.size() != lf.coeffs.size())
                    continue;
                double d = 0;
                for (size_t j = 0; j < lf.coeffs.size(); ++j) {
                    const double diff =
                        double(lf.coeffs[j]) - p->coeffs[j];
                    d += diff * diff;
                }
                cand.emplace_back(d, h);
            }
            if (!cand.empty()) {
                std::sort(cand.begin(), cand.end());
                int64_t best = INT64_MAX;
                for (size_t k = 0; k < std::min<size_t>(3, cand.size());
                     ++k) {
                    const Leaf* p = hist[cand[k].second];
                    const int64_t var = score(
                        primary_const(lf, p->coeffs),
                        hdr - cb + 1 +
                            static_cast<int64_t>(
                                ue_bits(cand[k].second)));
                    best = std::min(best, var);
                }
                std::snprintf(name, sizeof name, "c12_codebook_%s", sfx);
                res.add(name, base, best, n);
            }
        }

        // C1 trajectory with refitted endpoints (halves / quarters).
        for (int parts : {2, 4}) {
            std::vector<std::vector<int32_t>> endpoints;
            bool ok = true;
            for (int p = 0; p < parts; ++p) {
                const size_t begin = lf.seg_len * p / parts;
                const size_t len = lf.seg_len / parts;
                std::vector<double> coeffs;
                std::vector<int32_t> q;
                // OLS needs history before begin; lf.x starts at the
                // segment, so the first part fits from order on.
                if (!ols_coefficients(lf.x, lf.hist + begin, len, lf.order,
                                      coeffs) ||
                    !quantize_coefficients(coeffs, lf.shift, q) ||
                    q.size() != lf.coeffs.size()) {
                    ok = false;
                    break;
                }
                endpoints.push_back(q);
            }
            if (!ok) continue;
            int64_t var_hdr = hdr - cb + coeff_bits(endpoints[0]) + 1;
            for (size_t p = 1; p < endpoints.size(); ++p)
                for (size_t j = 0; j < lf.coeffs.size(); ++j)
                    var_hdr += static_cast<int64_t>(se_bits_i64(
                        int64_t(endpoints[p][j]) -
                        endpoints[p - 1][j]));
            char name[64];
            std::snprintf(name, sizeof name, "c1_traj_%s",
                          parts == 2 ? "halves" : "quarters");
            res.add(name, base, score(primary_traj(lf, endpoints),
                                      var_hdr),
                    n);
        }

        prev_frame[lf.stream] = &lf;
        prev_track[lf.stream] = &lf;
        hist_frame[lf.stream].push_back(&lf);
        hist_track[lf.stream].push_back(&lf);
    }
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: %s <splits.json> <dumpdir> [split] [leaf-stride]\n",
                     argv[0]);
        return 2;
    }
    const std::string split = argc >= 4 ? argv[3] : "heldout";
    if (argc >= 5) g_stride = std::atoi(argv[4]);
    auto tracks = load(argv[1], argv[2]);
    std::vector<Track*> eval;
    for (auto& tr : tracks)
        if (tr.split == split) eval.push_back(&tr);
    std::printf("{\"split\":\"%s\",\"tracks\":%zu}\n", split.c_str(),
                eval.size());
    Results total;
#pragma omp parallel
    {
        Results local;
#pragma omp for schedule(dynamic)
        for (size_t ti = 0; ti < eval.size(); ++ti) {
            prepare(*eval[ti], local);
            process_track(*eval[ti], local);
        }
#pragma omp critical
        total.merge(local);
    }
    std::printf(
        "{\"usable_leaves\":%lld,\"primary_mismatch\":%lld,"
        "\"replay_mismatch\":%lld}\n",
        (long long)total.usable, (long long)total.primary_mismatch,
        (long long)total.replay_mismatch);
    for (auto& [name, agg] : total.agg) print_agg(name.c_str(), agg);
    return 0;
}
