// Brainstorm round-2 wave-6 deeper prototypes: C2 scale-envelope
// warm-start transfer, C5 joint stereo revisit, C4/C5 stacking with
// the mode-3 bundle, C1/C12 coefficient inheritance/trajectory
// (separate replay section), docs/EXTREME.md.
//
// Original clean-room formulations, real corpus data only: effort-5
// residual dumps (extra3+extra4, 3 s crops), frozen performer split
// (45 train / 33 held-out). Unlike the wave-5 C4/C5 probe, the
// baseline here is the CURRENT shipped incumbent per leaf: the exact
// complete encoding chosen by write_residuals with entropy_effort=5
// and try_bundled=true (Rice / partitioned / arithmetic / bitplane
// plain+enhanced+cross / mode-3 bundle / bundled C4/C5), obtained by
// including core/src/codec.cpp (same precedent as
// tools/brainstorm2_c45_probe.cpp). Every variant is exact-admission
// scored per leaf, min(incumbent, variant), with all side
// information charged in bits. A variant that only beats the old
// pre-mode-3 portfolio therefore scores zero here, as it should.
//
// Variants:
//  C2 oracle: enhanced bitplane model pre-trained on the leaf itself
//    (1x / 2x passes, no bits coded) then encoding the leaf. Not
//    decodable; an upper bound on the whole adaptation-lag tax the
//    scale envelope could ever recover in the enhanced model.
//  C2 carry: enhanced model state carried from the previous leaf of
//    the same stream in the same frame (decoder-derivable, seek-safe
//    inside a frame), 1 flag bit/leaf charged for cold-vs-carry.
//    Also carry across frames within the track (breaks independent
//    frame decode; measured to bound the seek-safe form).
//  C2 envelope: leaf split into 256/512/1024-residual sub-blocks,
//    each an independent enhanced bitplane payload with its own
//    header (max plane + ue length charged per sub-block, sub-block
//    count charged), cold or warm-carried from the previous
//    sub-block. This is the transmitted-scale-envelope form with the
//    envelope realised as per-sub-block max-plane/header + optional
//    context seeding.
//  C5 bundle-stack: C5 regression transform coded with the mode-3
//    bundle payload instead of the bundled lane's enhanced payload
//    (alpha charged 8 bits, bundled syntax charged as shipped).
//  C4 bundle-stack: C4 masked remainder coded with a masked mode-3
//    bundle model (masked positions neither coded nor updating),
//    threshold/gaps/excess charged as shipped.
//  C4+C5 bundle-stack: both.
//  C5 piecewise: alpha per |partner| magnitude class (2/4 classes,
//    8 bits each), enhanced and bundle payloads.
//  C5 time: alpha per half / quarter leaf (8 bits each).
//  C5 nonlinear: alpha + sign term b*sign(partner) (b 8 bits), and
//    deadzone (prediction only when |partner| > T, T ue-charged).
//  C5 reverse: stream 0 conditioned on stream 1 (frame decode-order
//    swap; 1 bit/frame amortised as 1 bit/leaf here, conservative).
//
// Build: g++ -O3 -fopenmp -std=c++20 -I core/include
//          tools/brainstorm2_wave6_probe.cpp -o /tmp/wave6_probe
// Usage: wave6_probe <splits.json> <dumpdir> [eval-split] [--self-test]
#include "../core/src/codec.cpp"

#include <cstdio>
#include <filesystem>
#include <map>

using namespace flitzsound;

namespace {

struct Leaf {
    int frame = 0, stream = 0, decorr = 0, kind = 0, order = 0;
    int stream_bits = 16, wasted = 0, depth = 0;
    size_t seg_off = 0, seg_len = 0, warmup = 0;
    std::vector<int64_t> r;
    std::vector<int64_t> partner;      // same-sample other stream
    std::vector<char> partner_known;
    int64_t incumbent = INT64_MAX;     // exact shipped bits
};
struct Track {
    std::string name, performer, split;
    std::vector<Leaf> leaves;
    std::map<int, CrossResiduals> cross0, cross1;  // per frame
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
            lf.stream_bits =
                static_cast<int>(get_int(line, "stream_bits", 16));
            lf.wasted = static_cast<int>(get_int(line, "wasted_bits"));
            lf.depth = static_cast<int>(get_int(line, "depth"));
            lf.seg_off =
                static_cast<size_t>(get_int(line, "segment_offset"));
            lf.seg_len =
                static_cast<size_t>(get_int(line, "segment_len"));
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
        std::map<int, std::vector<int64_t>> raw0, raw1;
        std::map<int, std::vector<char>> known0, known1;
        for (auto& [fr, len] : frame_len) {
            raw0[fr].assign(len, 0);
            raw1[fr].assign(len, 0);
            known0[fr].assign(len, 0);
            known1[fr].assign(len, 0);
        }
        for (auto& lf : tr.leaves) {
            auto& cross =
                lf.stream == 0 ? tr.cross0[lf.frame] : tr.cross1[lf.frame];
            auto& raw = lf.stream == 0 ? raw0[lf.frame] : raw1[lf.frame];
            auto& kn =
                lf.stream == 0 ? known0[lf.frame] : known1[lf.frame];
            for (size_t i = 0; i < lf.r.size(); ++i) {
                size_t idx = lf.seg_off + lf.warmup + i;
                cross.store(idx, lf.r[i]);
                if (idx < raw.size()) {
                    raw[idx] = lf.r[i];
                    kn[idx] = 1;
                }
            }
        }
        for (auto& lf : tr.leaves) {
            const auto& raw =
                lf.stream == 0 ? raw1[lf.frame] : raw0[lf.frame];
            const auto& kn =
                lf.stream == 0 ? known1[lf.frame] : known0[lf.frame];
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

EntropyMeta meta_of(const Leaf& lf) {
    EntropyMeta m;
    m.stream = lf.stream;
    m.stream_bits = lf.stream_bits;
    m.wasted = lf.wasted;
    m.decorr = lf.decorr;
    m.depth = lf.depth;
    m.pred_kind = lf.kind;
    m.order = lf.order;
    return m;
}

// Exact shipped incumbent bits for one leaf (effort >= 5 form:
// mode-3 bundle trial + bundled C4/C5 trial on stream 1 leaves,
// where the cross residuals exist; stream 0 has no cross, matching
// the shipped frame encoder).
int64_t incumbent_bits(const Track& tr, const Leaf& lf) {
    BitWriter w;
    const CrossResiduals* cross = nullptr;
    size_t off = 0;
    if (lf.stream == 1) {
        auto it = tr.cross0.find(lf.frame);
        if (it != tr.cross0.end()) {
            cross = &it->second;
            off = lf.seg_off + lf.warmup;
        }
    }
    write_residuals(w, lf.r, true, cross, off, meta_of(lf),
                    /*entropy_effort=*/5, /*try_bundled=*/true);
    return static_cast<int64_t>(w.bit_count());
}

// Enhanced bitplane encode with an externally supplied model state
// (carry / oracle seeding). Mirrors encode_residuals_bitplane with
// enhanced=true; mask positions (optional) are known-zero and do not
// update contexts. Returns payload bytes; model is advanced in place
// to the post-leaf state (for carry chaining).
std::vector<uint8_t> encode_enh_model(
    const std::vector<int64_t>& residuals, BitplaneModel& model,
    int& max_plane_out, const CrossResiduals* cross = nullptr,
    size_t cross_offset = 0, const std::vector<char>* mask = nullptr,
    bool train_only = false) {
    const size_t n = residuals.size();
    std::vector<uint64_t> z(n);
    std::vector<int> bw(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
        const int64_t r = (mask && (*mask)[i]) ? 0 : residuals[i];
        z[i] = r >= 0 ? static_cast<uint64_t>(r) * 2
                      : static_cast<uint64_t>(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    max_plane_out = max_plane;
    BinaryRangeEncoder enc;
    enc.reserve(n);
    model.enhanced = true;
    model.cross_enabled = cross != nullptr;
    std::vector<uint8_t> significant(n, 0);
    WindowMax wm;
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        wm.reset(bw);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < n; ++i) {
            if (!mask || !(*mask)[i]) {
                const int bit = static_cast<int>((z[i] >> plane) & 1u);
                const int self_sig = significant[i];
                const int next_sig =
                    i + 1 < n ? significant[i + 1] : 0;
                AdaptiveProb& prob =
                    model.ctx[bucket][self_sig][prev_sig][next_sig];
                const int pmb =
                    BitplaneModel::prev_mag_bucket(prev_z, plane);
                AdaptiveProb& second = model.ctx2[bucket][pmb];
                const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
                const int p = model.probability(
                    bucket, self_sig, cidx, pmb, wm.bucket(plane), prob,
                    second,
                    cross ? cross->bucket(cross_offset + i, plane) : 16);
                if (!train_only) enc.encode_bit(bit, p);
                model.update(bit);
                if (bit) significant[i] = 1;
            }
            prev_sig = significant[i];
            prev_z = z[i];
            wm.advance(bw, static_cast<int>(i));
        }
    }
    return train_only ? std::vector<uint8_t>{} : enc.finish();
}

// Masked mode-3 bundle encode: masked positions are known-zero,
// neither coded nor updating the bundle model; neighbour
// significance / local-max / density windows keep original
// positions with masked samples contributing zero, mirroring the
// shipped masked enhanced coder. Cross context as in the bundle.
std::vector<uint8_t> encode_bundle_masked(
    const std::vector<int64_t>& residuals,
    const std::vector<char>* mask, int& max_plane_out,
    const CrossResiduals* cross = nullptr, size_t cross_offset = 0) {
    const size_t n = residuals.size();
    std::vector<uint64_t> z(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
        const int64_t r = (mask && (*mask)[i]) ? 0 : residuals[i];
        z[i] = r >= 0 ? static_cast<uint64_t>(r) * 2
                      : static_cast<uint64_t>(-r) * 2 - 1;
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    max_plane_out = max_plane;
    const bool cross_enabled = cross != nullptr;
    std::vector<uint64_t> cz_leaf(n, 0);
    std::vector<char> ck_leaf(n, 0);
    if (cross_enabled)
        for (size_t i = 0; i < n; ++i)
            if (cross->known_at(cross_offset + i)) {
                ck_leaf[i] = 1;
                cz_leaf[i] = cross->z_at(cross_offset + i);
            }
    Mode3BundleModel bundle;
    bundle.cross_enabled = cross_enabled;
    BinaryRangeEncoder enc;
    enc.reserve(n / 2 + 64);
    std::vector<uint8_t> significant(n, 0);
    std::vector<int> sig_pref(n + 1, 0);
    std::vector<uint8_t> hb(n, 0);
    std::vector<uint64_t> higher_val(n, 0);
    std::vector<uint8_t> lm8;
    std::vector<uint64_t> lm8_val;
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        sig_pref[0] = 0;
        for (size_t i = 0; i < n; ++i)
            sig_pref[i + 1] = sig_pref[i] + significant[i];
        for (size_t i = 0; i < n; ++i) {
            const uint64_t hv = z[i] >> (plane + 1);
            higher_val[i] = hv;
            hb[i] = static_cast<uint8_t>(
                std::min(7, std::bit_width(hv)));
        }
        mode3_window_max_excl(hb, 8, lm8);
        mode3_window_max_excl(higher_val, 8, lm8_val);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < n; ++i) {
            if (!mask || !(*mask)[i]) {
                const int self_sig = significant[i];
                const int next_sig =
                    i + 1 < n ? significant[i + 1] : 0;
                const int cidx = self_sig * 4 + prev_sig * 2 + next_sig;
                const uint64_t prev_higher = prev_z >> (plane + 1);
                const int pmb =
                    std::min(7, std::bit_width(prev_higher));
                const size_t lo = i > 8 ? i - 8 : 0;
                const size_t hi = std::min(n, i + 9);
                const int dens =
                    sig_pref[hi] - sig_pref[lo] - self_sig;
                const int dens_feat = std::min(8, dens / 2);
                const int p = bundle.probability(
                    bucket, self_sig, cidx, pmb,
                    mode3_mantissa_frac_q8(prev_higher), lm8[i],
                    mode3_mantissa_frac_q8(lm8_val[i]), dens_feat,
                    cross_enabled && ck_leaf[i] != 0, cz_leaf[i], plane);
                const int bit = static_cast<int>((z[i] >> plane) & 1u);
                enc.encode_bit(bit, static_cast<uint32_t>(p));
                bundle.update(bit);
                if (bit) significant[i] = 1;
            }
            prev_sig = significant[i];
            prev_z = z[i];
        }
    }
    return enc.finish();
}

struct Agg {
    int64_t base = 0, adm = 0, forced = 0, residuals = 0, leaves = 0,
            wins = 0;
    void add(int64_t b, int64_t variant, int64_t n) {
        if (variant >= INT64_MAX / 2) variant = b;  // inapplicable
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
        name, (long long)a.base, (long long)a.adm,
        (long long)a.forced,
        a.base ? (double(a.adm) / a.base - 1) * 100 : 0,
        a.base ? (double(a.forced) / a.base - 1) * 100 : 0,
        a.residuals ? double(a.base - a.adm) / a.residuals : 0,
        (long long)a.leaves, (long long)a.wins,
        (long long)a.residuals);
    std::fflush(stdout);
}

// Bundled-syntax header charge shared by the C4/C5 stack variants:
// method 2 + escape 6 + max plane 6 + flags 3 (+ payload-model flag
// 1 for the bundle stack) + alpha bits + C4 syntax, then ue(payload
// bytes) + payload. Returns total bits given payload byte count, or
// INT64_MAX when the form is inapplicable. Mirrors
// build_bundled_trial accounting exactly.
int64_t bundled_total(const std::vector<int64_t>& transformed,
                      bool has_c5, int alpha_bits, int64_t threshold,
                      size_t payload_bytes, int extra_flag_bits) {
    int64_t header = 2 + 6 + 6 + 3 + extra_flag_bits + alpha_bits;
    if (threshold >= 0) {
        std::vector<uint64_t> gaps;
        std::vector<int64_t> excess;
        int64_t last = -1;
        for (size_t i = 0; i < transformed.size(); ++i) {
            const int64_t r = transformed[i];
            const uint64_t mag =
                r >= 0 ? static_cast<uint64_t>(r)
                       : static_cast<uint64_t>(-(r + 1)) + 1;
            if (mag > static_cast<uint64_t>(threshold)) {
                gaps.push_back(static_cast<uint64_t>(
                    static_cast<int64_t>(i) - last - 1));
                last = static_cast<int64_t>(i);
                excess.push_back(
                    (r < 0 ? -1 : 1) *
                    static_cast<int64_t>(mag -
                                         static_cast<uint64_t>(threshold)));
            }
        }
        if (excess.empty() || excess.size() > transformed.size() / 4)
            return INT64_MAX;
        int ek = 0;
        size_t excess_bits = 1 + 5 + best_rice_bits(excess, ek);
        if (excess.size() >= 64) {
            auto ab = encode_residuals_arith(excess);
            if (!ab.empty())
                excess_bits = std::min(
                    excess_bits,
                    1 + ue_bits(ab.size()) + ab.size() * 8);
        }
        int gk = 0;
        const size_t gap_bits = unsigned_rice_bits(gaps, gk);
        header += static_cast<int64_t>(ue_bits(
                      static_cast<uint64_t>(threshold))) +
                  static_cast<int64_t>(ue_bits(excess.size())) + 5 +
                  static_cast<int64_t>(gap_bits) +
                  static_cast<int64_t>(excess_bits);
    }
    (void)has_c5;
    return header + static_cast<int64_t>(ue_bits(payload_bytes)) +
           static_cast<int64_t>(payload_bytes) * 8;
}

std::vector<char> mask_of(const std::vector<int64_t>& r,
                          int64_t threshold) {
    std::vector<char> mask(r.size(), 0);
    for (size_t i = 0; i < r.size(); ++i) {
        const uint64_t mag =
            r[i] >= 0 ? static_cast<uint64_t>(r[i])
                      : static_cast<uint64_t>(-(r[i] + 1)) + 1;
        if (mag > static_cast<uint64_t>(threshold)) mask[i] = 1;
    }
    return mask;
}

// Least-squares alpha (x128) for a subset selected by sel(i), or all.
int ls_alpha(const Leaf& lf, const std::vector<char>* sel) {
    double num = 0, den = 0;
    for (size_t i = 0; i < lf.r.size(); ++i) {
        if (!lf.partner_known[i]) continue;
        if (sel && !(*sel)[i]) continue;
        num += double(lf.r[i]) * double(lf.partner[i]);
        den += double(lf.partner[i]) * double(lf.partner[i]);
    }
    if (den <= 0) return 0;
    return static_cast<int>(std::max(
        -128.0, std::min(127.0, std::round(128.0 * num / den))));
}

int mag_class(int64_t v, int classes) {
    const uint64_t m =
        v >= 0 ? static_cast<uint64_t>(v)
               : static_cast<uint64_t>(-(v + 1)) + 1;
    const int bw = std::bit_width(m);  // 0..~32
    if (classes == 2) return bw >= 8 ? 1 : 0;
    // 4 classes by bit width quartiles of typical residual scale.
    return bw < 4 ? 0 : bw < 7 ? 1 : bw < 10 ? 2 : 3;
}

std::string g_group = "AB";
int g_stride = 1;
bool in_group(char g) { return g_group.find(g) != std::string::npos; }
struct Results {
    std::map<std::string, Agg> agg;
    void add(const char* name, int64_t base, int64_t var, int64_t n) {
        agg[name].add(base, var, n);
    }
    void merge(const Results& o) {
        for (auto& [k, v] : o.agg) agg[k].merge(v);
    }
};

void process_track(const Track& tr, Results& res) {
    // Leaves in dump order; carry state per stream, reset per frame
    // (seek-safe form) and persistent across frames (bound form).
    // The carry chain always advances with the carry encoding's
    // post-state, regardless of admission (decoder must reproduce
    // the state from the flag + payload it actually received; when
    // cold wins the leaf, the decoder's carry state for the next
    // leaf is the cold leaf's post-state -- modelled by advancing
    // the chain with whichever encoding was admitted).
    BitplaneModel carry_frame[2], carry_track[2];
    bool have_frame[2] = {false, false}, have_track[2] = {false, false};
    int cur_frame = -1;
    size_t leaf_idx = 0;
    for (const Leaf& lf : tr.leaves) {
        const bool scored = (leaf_idx++ % size_t(g_stride)) == 0;
        if (lf.frame != cur_frame) {
            cur_frame = lf.frame;
            have_frame[0] = have_frame[1] = false;
        }
        const int64_t base = lf.incumbent;
        const int64_t n = static_cast<int64_t>(lf.r.size());
        if (n < 1024) continue;
        if (!scored && !in_group('B')) continue;
        const CrossResiduals* cross = nullptr;
        size_t off = lf.seg_off + lf.warmup;
        if (lf.stream == 1) {
            auto it = tr.cross0.find(lf.frame);
            if (it != tr.cross0.end()) cross = &it->second;
        }
        const EntropyMeta meta = meta_of(lf);
        int mp = 0;

        // --- C2 oracle bounds (enhanced model) ---
        for (int passes : {1, 2}) {
            if (!scored) break;
            if (passes == 1 && !in_group('A')) continue;
            if (passes == 2 && !in_group('B')) continue;
            BitplaneModel model;
            for (int p = 0; p < passes; ++p)
                encode_enh_model(lf.r, model, mp, cross, off, nullptr,
                                 /*train_only=*/true);
            auto bytes = encode_enh_model(lf.r, model, mp, cross, off);
            const int64_t var =
                27 + 8 * static_cast<int64_t>(bytes.size());
            res.add(passes == 1 ? "c2_oracle1" : "c2_oracle2", base,
                    var, n);
        }
        // --- C2 carry (frame / track) ---
        if (in_group('B')) {
            // Cold post-state (also the chain advance when cold or
            // another method wins; approximated by the enhanced
            // cold encoding's post-state).
            BitplaneModel cold;
            encode_enh_model(lf.r, cold, mp, cross, off);
            for (int form = 0; form < 2; ++form) {
                BitplaneModel& chain =
                    form == 0 ? carry_frame[lf.stream]
                              : carry_track[lf.stream];
                bool& have =
                    form == 0 ? have_frame[lf.stream]
                              : have_track[lf.stream];
                int64_t var = INT64_MAX;
                BitplaneModel post = cold;
                if (have) {
                    BitplaneModel model = chain;
                    auto bytes =
                        encode_enh_model(lf.r, model, mp, cross, off);
                    var = 1 + 27 +
                          8 * static_cast<int64_t>(bytes.size());
                    if (var < base) post = model;
                }
                if (scored)
                    res.add(form == 0 ? "c2_carry_frame"
                                      : "c2_carry_track",
                            base, var, n);
                chain = post;
                have = true;
            }
        }
        // --- C2 envelope: sub-block payloads, cold / warm ---
        if (scored && in_group('B')) for (size_t sub : {size_t{256}, size_t{512}, size_t{1024}}) {
            if (lf.r.size() < 2 * sub) continue;
            for (int warm = 0; warm < 2; ++warm) {
                BitplaneModel model;
                int64_t total =
                    2 + static_cast<int64_t>(ue_bits(
                            (lf.r.size() + sub - 1) / sub));
                for (size_t b = 0; b < lf.r.size(); b += sub) {
                    const size_t len =
                        std::min(sub, lf.r.size() - b);
                    std::vector<int64_t> part(
                        lf.r.begin() + static_cast<long>(b),
                        lf.r.begin() + static_cast<long>(b + len));
                    if (!warm) model = BitplaneModel{};
                    auto bytes = encode_enh_model(
                        part, model, mp, cross, off + b);
                    total += 6 +
                             static_cast<int64_t>(
                                 ue_bits(bytes.size())) +
                             8 * static_cast<int64_t>(bytes.size());
                }
                char name[64];
                std::snprintf(name, sizeof name, "c2_env%zu_%s", sub,
                              warm ? "warm" : "cold");
                res.add(name, base, total, n);
            }
        }

        // --- C4 bundle-stack (thresholds screened like shipped) ---
        std::vector<int64_t> thresholds;
        {
            std::vector<int64_t> sorted(lf.r.size());
            for (size_t i = 0; i < lf.r.size(); ++i)
                sorted[i] = lf.r[i] >= 0 ? lf.r[i] : -lf.r[i];
            std::sort(sorted.begin(), sorted.end());
            for (double q : {0.95, 0.975, 0.99, 0.995})
                thresholds.push_back(sorted[std::min(
                    sorted.size() - 1,
                    static_cast<size_t>(q * sorted.size()))]);
            std::sort(thresholds.begin(), thresholds.end());
            thresholds.erase(
                std::unique(thresholds.begin(), thresholds.end()),
                thresholds.end());
        }
        int64_t best_c4_bundle = INT64_MAX;
        if (scored && in_group('A')) for (int64_t t : thresholds) {
            auto mask = mask_of(lf.r, t);
            auto payload =
                encode_bundle_masked(lf.r, &mask, mp, cross, off);
            best_c4_bundle = std::min(
                best_c4_bundle,
                bundled_total(lf.r, false, 0, t, payload.size(), 1));
        }
        if (scored && in_group('A')) res.add("c4_bundle_stack", base, best_c4_bundle, n);

        if (lf.stream != 1 || !cross) {
            // C5 reverse on stream 0: partner is stream 1.
            if (lf.stream == 0 && scored && in_group('B')) {
                const int alpha = ls_alpha(lf, nullptr);
                if (alpha != 0) {
                    std::vector<int64_t> t(lf.r.size());
                    for (size_t i = 0; i < lf.r.size(); ++i)
                        t[i] = lf.r[i] -
                               (lf.partner_known[i]
                                    ? c5_prediction(alpha, lf.partner[i])
                                    : 0);
                    BitplaneModel model;
                    auto bytes =
                        encode_enh_model(t, model, mp, nullptr, 0);
                    // Bundled syntax + alpha + 1 frame-order bit.
                    const int64_t var =
                        bundled_total(t, true, 8, -1, bytes.size(), 0) +
                        1;
                    res.add("c5_reverse", base, var, n);
                    auto bp = encode_residuals_mode3(
                        t, 0, nullptr, 0, meta, SIZE_MAX);
                    res.add("c5_reverse_bundle", base,
                            bundled_total(t, true, 8, -1, bp.size(), 1) +
                                1,
                            n);
                }
            }
            continue;
        }

        // --- C5 forms on stream 1 ---
        const int alpha = ls_alpha(lf, nullptr);
        auto transform = [&](const std::vector<int>& alphas,
                             const std::vector<int>& cls) {
            std::vector<int64_t> t(lf.r.size());
            for (size_t i = 0; i < lf.r.size(); ++i)
                t[i] = lf.r[i] -
                       (lf.partner_known[i]
                            ? c5_prediction(alphas[cls[i]],
                                            lf.partner[i])
                            : 0);
            return t;
        };
        std::vector<int> cls0(lf.r.size(), 0);
        if (alpha != 0) {
            auto t = transform({alpha}, cls0);
            // Bundle-stack payload.
            if (scored && in_group('A')) {
            auto bp = encode_residuals_mode3(t, 0, cross, off, meta,
                                             SIZE_MAX);
            res.add("c5_bundle_stack", base,
                    bundled_total(t, true, 8, -1, bp.size(), 1), n);
            // C4+C5 bundle-stack.
            int64_t best = INT64_MAX;
            for (int64_t thr : thresholds) {
                auto mask = mask_of(t, thr);
                auto payload =
                    encode_bundle_masked(t, &mask, mp, cross, off);
                best = std::min(best, bundled_total(t, true, 8, thr,
                                                    payload.size(), 1));
            }
            res.add("c45_bundle_stack", base, best, n);
            }
            // Nonlinear: sign term.
            if (scored && in_group('B')) {
                double num = 0, den = 0;
                for (size_t i = 0; i < lf.r.size(); ++i) {
                    if (!lf.partner_known[i] || lf.partner[i] == 0)
                        continue;
                    const int64_t resid =
                        t[i];  // after linear term
                    const int s = lf.partner[i] > 0 ? 1 : -1;
                    num += double(resid) * s;
                    den += 1;
                }
                const int b = den > 0
                                  ? static_cast<int>(std::max(
                                        -128.0,
                                        std::min(127.0,
                                                 std::round(num / den))))
                                  : 0;
                if (b != 0) {
                    std::vector<int64_t> t2 = t;
                    for (size_t i = 0; i < lf.r.size(); ++i)
                        if (lf.partner_known[i] && lf.partner[i] != 0)
                            t2[i] -= b * (lf.partner[i] > 0 ? 1 : -1);
                    BitplaneModel model;
                    auto bytes =
                        encode_enh_model(t2, model, mp, cross, off);
                    res.add("c5_sign_term", base,
                            bundled_total(t2, true, 16, -1, bytes.size(),
                                          0),
                            n);
                    auto bp2 = encode_residuals_mode3(
                        t2, 0, cross, off, meta, SIZE_MAX);
                    res.add("c5_sign_term_bundle", base,
                            bundled_total(t2, true, 16, -1, bp2.size(),
                                          1),
                            n);
                }
            }
            // Deadzone: prediction only above |partner| > T.
            if (scored && in_group('B')) for (int64_t T : {int64_t{16}, int64_t{64}, int64_t{256}}) {
                std::vector<char> sel(lf.r.size(), 0);
                for (size_t i = 0; i < lf.r.size(); ++i)
                    sel[i] = lf.partner_known[i] &&
                             (lf.partner[i] > T || lf.partner[i] < -T);
                const int a = ls_alpha(lf, &sel);
                if (a == 0) continue;
                std::vector<int64_t> t2(lf.r.size());
                for (size_t i = 0; i < lf.r.size(); ++i)
                    t2[i] = lf.r[i] -
                            (sel[i] ? c5_prediction(a, lf.partner[i])
                                    : 0);
                BitplaneModel model;
                auto bytes =
                    encode_enh_model(t2, model, mp, cross, off);
                char name[64];
                std::snprintf(name, sizeof name, "c5_deadzone%lld",
                              (long long)T);
                res.add(name, base,
                        bundled_total(t2, true,
                                      8 + static_cast<int>(ue_bits(
                                              static_cast<uint64_t>(T))),
                                      -1, bytes.size(), 0),
                        n);
            }
        }
        // Piecewise alpha by |partner| class.
        if (scored) for (int classes : {2, 4}) {
            std::vector<int> cls(lf.r.size(), 0);
            std::vector<int> alphas(classes, 0);
            for (int c = 0; c < classes; ++c) {
                std::vector<char> sel(lf.r.size(), 0);
                for (size_t i = 0; i < lf.r.size(); ++i) {
                    cls[i] = mag_class(lf.partner[i], classes);
                    sel[i] = lf.partner_known[i] && cls[i] == c;
                }
                alphas[c] = ls_alpha(lf, &sel);
            }
            auto t = transform(alphas, cls);
            char name[64];
            if (in_group('B')) {
                BitplaneModel model;
                auto bytes = encode_enh_model(t, model, mp, cross, off);
                std::snprintf(name, sizeof name, "c5_piecewise%d", classes);
                res.add(name, base,
                        bundled_total(t, true, 8 * classes, -1,
                                      bytes.size(), 0),
                        n);
            }
            if (in_group('A')) {
                auto bp = encode_residuals_mode3(t, 0, cross, off, meta,
                                                 SIZE_MAX);
                std::snprintf(name, sizeof name, "c5_piecewise%d_bundle",
                              classes);
                res.add(name, base,
                        bundled_total(t, true, 8 * classes, -1, bp.size(),
                                      1),
                        n);
            }
        }
        // Time-varying alpha (halves / quarters).
        if (scored) for (int parts : {2, 4}) {
            std::vector<int> cls(lf.r.size(), 0);
            std::vector<int> alphas(parts, 0);
            for (int c = 0; c < parts; ++c) {
                std::vector<char> sel(lf.r.size(), 0);
                for (size_t i = 0; i < lf.r.size(); ++i) {
                    cls[i] = static_cast<int>(
                        std::min<size_t>(parts - 1,
                                         i * parts / lf.r.size()));
                    sel[i] = lf.partner_known[i] && cls[i] == c;
                }
                alphas[c] = ls_alpha(lf, &sel);
            }
            auto t = transform(alphas, cls);
            BitplaneModel model;
            auto bytes = encode_enh_model(t, model, mp, cross, off);
            char name[64];
            std::snprintf(name, sizeof name, "c5_time%d", parts);
            res.add(name, base,
                    bundled_total(t, true, 8 * parts, -1, bytes.size(),
                                  0),
                    n);
            auto bp = encode_residuals_mode3(t, 0, cross, off, meta,
                                             SIZE_MAX);
            std::snprintf(name, sizeof name, "c5_time%d_bundle", parts);
            res.add(name, base,
                    bundled_total(t, true, 8 * parts, -1, bp.size(), 1),
                    n);
        }

        // Group C: alpha grids (time x magnitude), alpha refinement,
        // lagged partner term. Bundle payload, alphas charged 8 bits
        // each.
        if (scored && in_group('C')) {
            for (auto [parts, classes] :
                 {std::pair{2, 2}, {4, 2}, {4, 4}, {8, 1}, {1, 8},
                  {8, 2}}) {
                const int cells = parts * classes;
                std::vector<int> cls(lf.r.size(), 0);
                std::vector<int> alphas(cells, 0);
                for (size_t i = 0; i < lf.r.size(); ++i) {
                    const int tp = static_cast<int>(std::min<size_t>(
                        parts - 1, i * parts / lf.r.size()));
                    int mc;
                    if (classes == 8) {
                        const uint64_t m =
                            lf.partner[i] >= 0
                                ? static_cast<uint64_t>(lf.partner[i])
                                : static_cast<uint64_t>(
                                      -(lf.partner[i] + 1)) + 1;
                        mc = std::min(7, std::bit_width(m) * 8 / 12);
                    } else {
                        mc = classes == 1
                                 ? 0
                                 : mag_class(lf.partner[i], classes);
                    }
                    cls[i] = tp * classes + mc;
                }
                for (int c = 0; c < cells; ++c) {
                    std::vector<char> sel(lf.r.size(), 0);
                    for (size_t i = 0; i < lf.r.size(); ++i)
                        sel[i] = lf.partner_known[i] && cls[i] == c;
                    alphas[c] = ls_alpha(lf, &sel);
                }
                auto t = transform(alphas, cls);
                auto bp = encode_residuals_mode3(t, 0, cross, off,
                                                 meta, SIZE_MAX);
                char name[64];
                std::snprintf(name, sizeof name, "c5_grid%dx%d_bundle",
                              parts, classes);
                res.add(name, base,
                        bundled_total(t, true, 8 * cells, -1,
                                      bp.size(), 1),
                        n);
            }
            // Alpha refinement around LS centre (exact bundle trials).
            if (alpha != 0) {
                int64_t best = INT64_MAX;
                for (int da : {-4, -2, -1, 0, 1, 2, 4}) {
                    const int a =
                        std::max(-128, std::min(127, alpha + da));
                    auto t = transform({a}, cls0);
                    auto bp = encode_residuals_mode3(
                        t, 0, cross, off, meta, SIZE_MAX);
                    best = std::min(
                        best, bundled_total(t, true, 8, -1, bp.size(),
                                            1));
                }
                res.add("c5_alpha_refined_bundle", base, best, n);
            }
            // Lagged partner: side' = side - a0*mid/128 - a1*mid[-1]/128
            // (and +1 lookahead form; partner stream fully decoded
            // first, so both are decoder-causal).
            for (int lag : {-1, 1}) {
                double s00 = 0, s01 = 0, s11 = 0, t0 = 0, t1 = 0;
                for (size_t i = 0; i < lf.r.size(); ++i) {
                    const long j = static_cast<long>(i) + lag;
                    if (!lf.partner_known[i] || j < 0 ||
                        j >= static_cast<long>(lf.r.size()) ||
                        !lf.partner_known[static_cast<size_t>(j)])
                        continue;
                    const double x0 = lf.partner[i], x1 = lf.partner[j];
                    s00 += x0 * x0; s01 += x0 * x1; s11 += x1 * x1;
                    t0 += double(lf.r[i]) * x0;
                    t1 += double(lf.r[i]) * x1;
                }
                const double det = s00 * s11 - s01 * s01;
                if (det <= 0) continue;
                const int a0 = static_cast<int>(std::max(
                    -128.0, std::min(127.0, std::round(
                        128.0 * (t0 * s11 - t1 * s01) / det))));
                const int a1 = static_cast<int>(std::max(
                    -128.0, std::min(127.0, std::round(
                        128.0 * (t1 * s00 - t0 * s01) / det))));
                std::vector<int64_t> t(lf.r.size());
                for (size_t i = 0; i < lf.r.size(); ++i) {
                    const long j = static_cast<long>(i) + lag;
                    int64_t pred = lf.partner_known[i]
                                       ? c5_prediction(a0, lf.partner[i])
                                       : 0;
                    if (j >= 0 && j < static_cast<long>(lf.r.size()) &&
                        lf.partner_known[static_cast<size_t>(j)])
                        pred += c5_prediction(
                            a1, lf.partner[static_cast<size_t>(j)]);
                    t[i] = lf.r[i] - pred;
                }
                auto bp = encode_residuals_mode3(t, 0, cross, off,
                                                 meta, SIZE_MAX);
                char name[64];
                std::snprintf(name, sizeof name, "c5_lag%+d_bundle",
                              lag);
                res.add(name, base,
                        bundled_total(t, true, 16, -1, bp.size(), 1),
                        n);
            }
        }
    }
}


// Group D: C5 reverse at frame level. Swapping decode order makes
// stream 1 the first stream (it loses the cross context and the
// forward bundled C5) and stream 0 the second (it gains reverse
// C5 + cross context from stream 1). Per-leaf reverse gains are
// meaningless without the stream-1 loss, so admission is per frame:
// min(base frame bits, swapped frame bits + 1 order flag bit).
// Stream-0 leaves in a swapped frame may still fall back to their
// incumbent encoding (which needs no partner); stream-1 leaves must
// use the first-stream encoding. All bits exact shipped forms.
void process_track_d(const Track& tr, Results& res) {
    std::map<int, std::vector<const Leaf*>> by_frame;
    for (const Leaf& lf : tr.leaves)
        if (lf.r.size() >= 1024) by_frame[lf.frame].push_back(&lf);
    for (auto& [frame, leaves] : by_frame) {
        int64_t base = 0, s1_first = 0;
        int64_t s0_rev[4] = {0, 0, 0, 0};  // enh-cross, bundle-cross,
                                           // time4-bundle, grid4x2
        int64_t nres = 0;
        bool has0 = false, has1 = false;
        for (const Leaf* lfp : leaves) {
            const Leaf& lf = *lfp;
            base += lf.incumbent;
            nres += static_cast<int64_t>(lf.r.size());
            const size_t off = lf.seg_off + lf.warmup;
            if (lf.stream == 1) {
                has1 = true;
                BitWriter w;
                write_residuals(w, lf.r, true, nullptr, 0, meta_of(lf),
                                5, true);
                s1_first += static_cast<int64_t>(w.bit_count());
                continue;
            }
            has0 = true;
            const CrossResiduals* cross1 = nullptr;
            auto it = tr.cross1.find(frame);
            if (it != tr.cross1.end()) cross1 = &it->second;
            const int alpha = ls_alpha(lf, nullptr);
            std::vector<int> cls0(lf.r.size(), 0);
            auto transform = [&](const std::vector<int>& alphas,
                                 const std::vector<int>& cls) {
                std::vector<int64_t> t(lf.r.size());
                for (size_t i = 0; i < lf.r.size(); ++i)
                    t[i] = lf.r[i] -
                           (lf.partner_known[i]
                                ? c5_prediction(alphas[cls[i]],
                                                lf.partner[i])
                                : 0);
                return t;
            };
            int64_t var[4];
            for (int k = 0; k < 4; ++k) var[k] = lf.incumbent;
            if (alpha != 0 && cross1) {
                auto t = transform({alpha}, cls0);
                auto trial = build_bundled_trial(
                    t, true, alpha, -1, true, cross1, off,
                    static_cast<size_t>(lf.incumbent) / 8 + 64);
                if (trial.bits != SIZE_MAX)
                    var[0] = std::min(var[0],
                                      static_cast<int64_t>(trial.bits));
                auto bp = encode_residuals_mode3(
                    t, 0, cross1, off, meta_of(lf), SIZE_MAX);
                var[1] = std::min(
                    var[1], bundled_total(t, true, 8, -1, bp.size(), 1));
                // time4 alphas, bundle payload
                std::vector<int> cls(lf.r.size(), 0);
                std::vector<int> alphas(4, 0);
                for (int c = 0; c < 4; ++c) {
                    std::vector<char> sel(lf.r.size(), 0);
                    for (size_t i = 0; i < lf.r.size(); ++i) {
                        cls[i] = static_cast<int>(std::min<size_t>(
                            3, i * 4 / lf.r.size()));
                        sel[i] = lf.partner_known[i] && cls[i] == c;
                    }
                    alphas[c] = ls_alpha(lf, &sel);
                }
                auto t4 = transform(alphas, cls);
                auto bp4 = encode_residuals_mode3(
                    t4, 0, cross1, off, meta_of(lf), SIZE_MAX);
                var[2] = std::min(
                    var[2],
                    bundled_total(t4, true, 32, -1, bp4.size(), 1));
                // grid 4 time x 2 magnitude
                std::vector<int> gcls(lf.r.size(), 0);
                std::vector<int> galphas(8, 0);
                for (size_t i = 0; i < lf.r.size(); ++i) {
                    const int tp = static_cast<int>(std::min<size_t>(
                        3, i * 4 / lf.r.size()));
                    gcls[i] = tp * 2 + mag_class(lf.partner[i], 2);
                }
                for (int c = 0; c < 8; ++c) {
                    std::vector<char> sel(lf.r.size(), 0);
                    for (size_t i = 0; i < lf.r.size(); ++i)
                        sel[i] = lf.partner_known[i] && gcls[i] == c;
                    galphas[c] = ls_alpha(lf, &sel);
                }
                auto tg = transform(galphas, gcls);
                auto bpg = encode_residuals_mode3(
                    tg, 0, cross1, off, meta_of(lf), SIZE_MAX);
                var[3] = std::min(
                    var[3],
                    bundled_total(tg, true, 64, -1, bpg.size(), 1));
            }
            for (int k = 0; k < 4; ++k) s0_rev[k] += var[k];
        }
        if (!has0 || !has1) continue;
        const char* names[4] = {"c5_swap_enh_cross",
                                "c5_swap_bundle_cross",
                                "c5_swap_time4_bundle",
                                "c5_swap_grid4x2_bundle"};
        for (int k = 0; k < 4; ++k)
            res.add(names[k], base, 1 + s1_first + s0_rev[k], nres);
        // Stream-1 first-stream loss alone (diagnostic): base with
        // s1 replaced by first-stream form, s0 incumbent.
        int64_t s0_base = 0;
        for (const Leaf* lfp : leaves)
            if (lfp->stream == 0) s0_base += lfp->incumbent;
        res.add("c5_swap_s1_loss_only", base, s0_base + s1_first,
                nres);
    }
}

int self_test() {
    // Masked bundle vs shipped masked enhanced machinery check:
    // encode_bundle_masked with no mask must equal the shipped
    // mode-3 bundle payload byte for byte.
    std::vector<int64_t> r(4096);
    uint64_t s = 12345;
    for (auto& v : r) {
        s = s * 6364136223846793005ull + 1442695040888963407ull;
        v = static_cast<int64_t>((s >> 33) % 2000) - 1000;
    }
    int mp = 0;
    auto a = encode_bundle_masked(r, nullptr, mp, nullptr, 0);
    auto b = encode_residuals_mode3(r, 0, nullptr, 0, EntropyMeta{},
                                    SIZE_MAX);
    if (a != b) {
        std::printf("self-test FAIL bundle-masked != bundle\n");
        return 1;
    }
    // Enhanced model carry machinery: cold encode via model equals
    // shipped enhanced encode.
    BitplaneModel model;
    auto c = encode_enh_model(r, model, mp, nullptr, 0);
    int mp2 = 0;
    auto d = encode_residuals_bitplane(r, mp2, true, SIZE_MAX,
                                       nullptr, 0);
    if (c != d) {
        std::printf("self-test FAIL enh-model != shipped\n");
        return 1;
    }
    std::printf("self-test OK\n");
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc >= 2 && std::string(argv[1]) == "--self-test")
        return self_test();
    if (argc < 3) {
        std::fprintf(stderr,
                     "usage: %s <splits.json> <dumpdir> [split] [group A-D] [leaf-stride]\n",
                     argv[0]);
        return 2;
    }
    const std::string split = argc >= 4 ? argv[3] : "heldout";
    if (argc >= 5) g_group = argv[4];
    if (argc >= 6) g_stride = std::atoi(argv[5]);
    auto tracks = load(argv[1], argv[2]);
    std::vector<Track*> eval;
    for (auto& tr : tracks)
        if (tr.split == split) eval.push_back(&tr);
    std::printf("{\"split\":\"%s\",\"tracks\":%zu,\"group\":\"%s\","
                "\"stride\":%d}\n",
                split.c_str(), eval.size(), g_group.c_str(), g_stride);
    // Incumbent bits (parallel over tracks).
#pragma omp parallel for schedule(dynamic)
    for (size_t ti = 0; ti < eval.size(); ++ti) {
        size_t li = 0;
        for (auto& lf : eval[ti]->leaves) {
            const bool scored = (li++ % size_t(g_stride)) == 0;
            if (scored && lf.r.size() >= 1024)
                lf.incumbent = incumbent_bits(*eval[ti], lf);
        }
    }
    Results total;
#pragma omp parallel
    {
        Results local;
#pragma omp for schedule(dynamic)
        for (size_t ti = 0; ti < eval.size(); ++ti)
            if (g_group == "D")
                process_track_d(*eval[ti], local);
            else
                process_track(*eval[ti], local);
#pragma omp critical
        total.merge(local);
    }
    for (auto& [name, agg] : total.agg) print_agg(name.c_str(), agg);
    return 0;
}
