// Fast exact-cost DP segmentation, bit-identical scoring to
// tools/brainstorm2_c7812_probe.py exact_dp_track (OLS-16, shift-12
// quantized coefficients charged 192 bits, exact optimal Rice,
// 512 lattice, lengths {1024..16384}, 4-bit length code, inherit
// post-process). Mid channel, 10 s crop at 2 s, 32 history samples.
// Usage: brainstorm2_c7812_fast exactdp <corpus_dir> <name>...
//        brainstorm2_c7812_fast c12 <corpus_dir> <splits.json>
//   name = excerpt base name; searched in extra3/extra4-excerpts.
// C12 mode: pool coefficient codebook (see brainstorm2_c7812_probe.py
// for the reference formulation; identical OLS/residual/Rice scoring
// and charges; own-coefficient baseline reproduces the python
// probe within 155 bits over 190.6M, exact-DP totals match it
// bit-for-bit on the validated tracks). Candidate
// selection within each form is screened by exact residual energy
// from the block Gram matrix, then the best candidate per form is
// scored with exact Rice bits; admission vs own coefficients caps
// every block. K-means++ is deterministic (mt19937_64 seed 42), so
// centres differ from the numpy reference run; the formulation,
// charges and held-out split are the same.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <string>
#include <vector>

static int64_t floor_div(int64_t a, int64_t b) {
    int64_t q = a / b, r = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) q--;
    return q;
}

static bool read_mid(const std::string& path, std::vector<int64_t>& x) {
    FILE* f = fopen(path.c_str(), "rb");
    if (!f) return false;
    std::vector<uint8_t> buf;
    uint8_t tmp[65536];
    size_t n;
    while ((n = fread(tmp, 1, sizeof tmp, f)) > 0)
        buf.insert(buf.end(), tmp, tmp + n);
    fclose(f);
    auto u32 = [&](size_t o) {
        return uint32_t(buf[o]) | (uint32_t(buf[o + 1]) << 8) |
               (uint32_t(buf[o + 2]) << 16) | (uint32_t(buf[o + 3]) << 24);
    };
    auto u16 = [&](size_t o) {
        return int(buf[o]) | (int(buf[o + 1]) << 8);
    };
    if (buf.size() < 44 || memcmp(buf.data(), "RIFF", 4)) return false;
    int channels = 0, sr = 0, bits = 0;
    size_t data_off = 0;
    uint32_t data_len = 0;
    for (size_t o = 12; o + 8 <= buf.size();) {
        uint32_t len = u32(o + 4);
        if (!memcmp(buf.data() + o, "fmt ", 4)) {
            channels = u16(o + 10);
            sr = int(u32(o + 12));
            bits = u16(o + 22);
        } else if (!memcmp(buf.data() + o, "data", 4)) {
            data_off = o + 8;
            data_len = len;
            break;
        }
        o += 8 + len + (len & 1);
    }
    if (!channels || !sr || !data_off) return false;
    int sw = bits / 8;
    size_t frames = data_len / (size_t(sw) * channels);
    std::vector<int64_t> mid(frames);
    for (size_t i = 0; i < frames; i++) {
        int64_t s = 0;
        for (int c = 0; c < std::min(channels, 2); c++) {
            size_t o = data_off + (i * channels + c) * sw;
            int64_t v = 0;
            if (sw == 2) {
                v = int16_t(u16(o));
            } else if (sw == 3) {
                v = buf[o] | (buf[o + 1] << 8) | (buf[o + 2] << 16);
                if (v >= (1 << 23)) v -= (1 << 24);
            } else if (sw == 4) {
                v = int32_t(u32(o));
            } else return false;
            s += v;
        }
        mid[i] = channels >= 2 ? floor_div(s, 2) : s;
    }
    size_t a = size_t(2.0 * sr);
    size_t len = size_t(10.0 * sr);
    if (a < 32 || a + len > frames) len = frames - a;
    x.assign(mid.begin() + (a - 32), mid.begin() + (a + len));
    return true;
}

struct Seg {
    std::vector<int64_t> xi;
    // P[d][t] = sum_{s<t} x[s] x[s+d], d=0..16
    std::vector<std::vector<double>> P;
    explicit Seg(std::vector<int64_t> x) : xi(std::move(x)) {
        size_t n = xi.size();
        P.assign(17, std::vector<double>(n + 1, 0.0));
        for (int d = 0; d <= 16; d++) {
            double acc = 0;
            P[d][0] = 0;
            for (size_t t = 0; t < n; t++) {
                if (t + d < n) acc += double(xi[t]) * double(xi[t + d]);
                P[d][t + 1] = acc;
            }
        }
    }
    // OLS-16 coefficients for [a,b), quantized shift-12.
    void coef_full(int a, int b, double coef_out[16], int64_t q[16]) const {
        double A[16][17];
        double trace = 0;
        for (int i = 0; i < 16; i++) {
            for (int j = 0; j < 16; j++) {
                int d = std::abs(i - j);
                int m = std::max(i, j) + 1;
                A[i][j] = P[d][b - m] - P[d][a - m];
            }
            A[i][16] = P[i + 1][b - (i + 1)] - P[i + 1][a - (i + 1)];
            trace += A[i][i];
        }
        double ridge = 1e-9 * (trace / 16.0 + 1.0);
        for (int i = 0; i < 16; i++) A[i][i] += ridge;
        for (int col = 0; col < 16; col++) {
            int piv = col;
            for (int r = col + 1; r < 16; r++)
                if (std::fabs(A[r][col]) > std::fabs(A[piv][col])) piv = r;
            if (piv != col)
                for (int j = col; j < 17; j++) std::swap(A[piv][j], A[col][j]);
            double d = A[col][col];
            for (int r = col + 1; r < 16; r++) {
                double f = A[r][col] / d;
                for (int j = col; j < 17; j++) A[r][j] -= f * A[col][j];
            }
        }
        double coef[16];
        for (int i = 15; i >= 0; i--) {
            double s = A[i][16];
            for (int j = i + 1; j < 16; j++) s -= A[i][j] * coef[j];
            coef[i] = s / A[i][i];
        }
        for (int i = 0; i < 16; i++) {
            coef_out[i] = coef[i];
            q[i] = int64_t(std::nearbyint(coef[i] * 4096.0));
        }
    }
    void coef_q(int a, int b, int64_t q[16]) const {
        double c[16];
        coef_full(a, b, c, q);
    }
    void gram(int a, int b, double XtX[16][16], double Xty[16],
              double& yty) const {
        for (int i = 0; i < 16; i++) {
            for (int j = 0; j < 16; j++) {
                int d = std::abs(i - j);
                int m = std::max(i, j) + 1;
                XtX[i][j] = P[d][b - m] - P[d][a - m];
            }
            Xty[i] = P[i + 1][b - (i + 1)] - P[i + 1][a - (i + 1)];
        }
        yty = P[0][b] - P[0][a];
    }
    // Exact optimal-Rice bits of residuals with given coef_q.
    int64_t rice_bits(int a, int b, const int64_t q[16]) const {
        int len = b - a;
        // First pass: mean |r| for k0 (as in python probe).
        // Store zigzag u to avoid recomputing predictions.
        static thread_local std::vector<uint64_t> u;
        u.resize(len);
        double mean = 0;
        for (int t = a; t < b; t++) {
            int64_t pred_q = 0;
            for (int j = 0; j < 16; j++) pred_q += q[j] * xi[t - 1 - j];
            int64_t r = xi[t] - floor_div(pred_q + 2048, 4096);
            u[t - a] = r >= 0 ? uint64_t(r) * 2 : uint64_t(-r) * 2 - 1;
            mean += std::fabs(double(r));
        }
        mean /= len;
        int k0 = mean > 0.5 ? int(std::floor(std::log2(mean))) : 0;
        k0 = std::max(0, std::min(30, k0));
        int64_t best = INT64_MAX;
        for (int k = std::max(0, k0 - 3); k <= std::min(30, k0 + 3); k++) {
            __int128 bits = 0;
            for (int i = 0; i < len; i++) bits += (u[i] >> k) + 1 + k;
            if (bits < best) best = int64_t(bits);
        }
        return best;
    }
    int64_t exact_cost(int a, int b, int64_t q_out[16]) const {
        coef_q(a, b, q_out);
        return rice_bits(a, b, q_out) + 192 + 4;
    }
};

int exactdp_main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: exactdp <corpus> <name>...\n");
        return 2;
    }
    std::string corpus = argv[1];
    const int lengths[] = {1024, 1536, 2048, 3072, 4096, 6144, 8192, 12288, 16384};
    for (int ai = 2; ai < argc; ai++) {
        std::string name = argv[ai];
        std::vector<int64_t> x;
        bool ok = false;
        for (const char* extra : {"extra3", "extra4"}) {
            if (read_mid(corpus + "/" + extra + "-excerpts/" + name + ".wav", x)) {
                ok = true;
                break;
            }
        }
        if (!ok) {
            fprintf(stderr, "missing %s\n", name.c_str());
            return 1;
        }
        Seg seg(std::move(x));
        int start = 32, end = int(seg.xi.size());
        std::vector<int> pos;
        for (int p = start; p < end; p += 512) pos.push_back(p);
        pos.push_back(end);
        int np = pos.size();
        const int64_t INF = INT64_MAX / 4;
        std::vector<int64_t> dp(np, INF);
        std::vector<int> back(np, -1);
        dp[0] = 0;
        int64_t q[16];
        for (int i = 0; i < np; i++) {
            int a = pos[i];
            if (dp[i] == INF || a >= end) continue;
            for (int L : lengths) {
                int b = a + L;
                if (b > end) {
                    if (end - a >= 1024 && L == 16384) b = end;
                    else continue;
                }
                int j = int(std::lower_bound(pos.begin(), pos.end(), b) - pos.begin());
                if (j >= np || pos[j] != b) continue;
                int64_t c = seg.exact_cost(a, b, q);
                if (dp[i] + c < dp[j]) {
                    dp[j] = dp[i] + c;
                    back[j] = i;
                }
            }
        }
        std::vector<int> bounds;
        for (int j = np - 1; j > 0; j = back[j]) bounds.push_back(pos[j]);
        bounds.push_back(start);
        std::reverse(bounds.begin(), bounds.end());
        int64_t total = 0, total_inh = 0;
        int64_t prev_q[16];
        bool have_prev = false;
        for (size_t s = 0; s + 1 < bounds.size(); s++) {
            int64_t qq[16];
            int64_t bits = seg.exact_cost(bounds[s], bounds[s + 1], qq);
            total += bits;
            int64_t bi = bits;
            if (have_prev) {
                int64_t ib = seg.rice_bits(bounds[s], bounds[s + 1], prev_q) + 1 + 4;
                bi = std::min(bi, ib);
            }
            total_inh += bi;
            memcpy(prev_q, qq, sizeof qq);
            have_prev = true;
        }
        printf("{\"name\": \"%s\", \"exact_dp\": %lld, \"exact_dp_segments\": %zu, "
               "\"exact_dp_inherit\": %lld}\n",
               name.c_str(), (long long)total, bounds.size() - 1,
               (long long)total_inh);
        fflush(stdout);
    }
    return 0;
}

// ---------------- C12 pool coefficient codebook ----------------
namespace {

int64_t rice_signed_bits(const int64_t* v, int n) {
    // Exact optimal Rice bits (zigzag), k searched near mean, as in
    // the python probe's rice_bits.
    double mean = 0;
    for (int i = 0; i < n; i++) mean += std::fabs(double(v[i]));
    mean /= std::max(n, 1);
    int k0 = mean > 0.5 ? int(std::floor(std::log2(mean))) : 0;
    k0 = std::max(0, std::min(30, k0));
    int64_t best = INT64_MAX;
    for (int k = std::max(0, k0 - 3); k <= std::min(30, k0 + 3); k++) {
        __int128 bits = 0;
        for (int i = 0; i < n; i++) {
            uint64_t u = v[i] >= 0 ? uint64_t(v[i]) * 2
                                   : uint64_t(-v[i]) * 2 - 1;
            bits += (u >> k) + 1 + k;
        }
        if (bits < best) best = int64_t(bits);
    }
    return best;
}

struct TrackInfo {
    std::string name, performer, split;
};

std::vector<TrackInfo> load_splits(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb");
    std::string s;
    char tmp[65536];
    size_t n;
    while ((n = fread(tmp, 1, sizeof tmp, f)) > 0) s.append(tmp, n);
    fclose(f);
    std::vector<TrackInfo> out;
    size_t pos = 0;
    while (true) {
        size_t q = s.find(".flac\"", pos);
        if (q == std::string::npos) break;
        size_t f0 = s.rfind('"', q - 1) + 1;
        TrackInfo t;
        t.name = s.substr(f0, q - f0);
        size_t pp = s.find("\"performer\": \"", q);
        size_t sp = s.find("\"split\": \"", q);
        size_t p1 = s.find('"', pp + 14);
        size_t s1 = s.find('"', sp + 10);
        t.performer = s.substr(pp + 14, p1 - (pp + 14));
        t.split = s.substr(sp + 10, s1 - (sp + 10));
        out.push_back(t);
        pos = s1;
    }
    return out;
}

bool load_seg(const std::string& corpus, const std::string& name, Seg& seg) {
    std::vector<int64_t> x;
    for (const char* extra : {"extra3", "extra4"})
        if (read_mid(corpus + "/" + extra + "-excerpts/" + name + ".wav", x)) {
            seg = Seg(std::move(x));
            return true;
        }
    return false;
}

struct Block {
    int track = 0, a = 0;
    double coef[16];
    int64_t coef_q[16];
    double XtX[16][16], Xty[16], yty = 0;
    int64_t own_resid = 0;
};

double energy(const Block& b, const int64_t q[16]) {
    double c[16];
    for (int i = 0; i < 16; i++) c[i] = q[i] / 4096.0;
    double e = b.yty;
    for (int i = 0; i < 16; i++) {
        double s = 0;
        for (int j = 0; j < 16; j++) s += b.XtX[i][j] * c[j];
        e += c[i] * s - 2.0 * c[i] * b.Xty[i];
    }
    return e;
}

// Deterministic k-means++ (seed 42), 60 iterations, as in probe.
std::vector<std::array<double, 16>> kmeans(
    const std::vector<std::array<double, 16>>& X, int k) {
    std::mt19937_64 rng(42);
    int n = int(X.size());
    std::vector<std::array<double, 16>> C;
    C.push_back(X[rng() % n]);
    std::vector<double> d2(n);
    auto dist2 = [](const std::array<double, 16>& a,
                    const std::array<double, 16>& b) {
        double s = 0;
        for (int i = 0; i < 16; i++) s += (a[i] - b[i]) * (a[i] - b[i]);
        return s;
    };
    for (int i = 0; i < n; i++) d2[i] = dist2(X[i], C[0]);
    while (int(C.size()) < k) {
        double sum = 0;
        for (double v : d2) sum += v;
        double r = std::uniform_real_distribution<double>(0, sum)(rng);
        int idx = n - 1;
        for (int i = 0; i < n; i++) {
            r -= d2[i];
            if (r <= 0) { idx = i; break; }
        }
        C.push_back(X[idx]);
        for (int i = 0; i < n; i++) d2[i] = std::min(d2[i], dist2(X[i], C.back()));
    }
    std::vector<int> assign(n);
    for (int it = 0; it < 60; it++) {
        for (int i = 0; i < n; i++) {
            int best = 0;
            double bd = dist2(X[i], C[0]);
            for (int j = 1; j < k; j++) {
                double d = dist2(X[i], C[j]);
                if (d < bd) { bd = d; best = j; }
            }
            assign[i] = best;
        }
        std::vector<std::array<double, 16>> nc(k);
        std::vector<int> cnt(k, 0);
        for (auto& c : nc) c.fill(0);
        for (int i = 0; i < n; i++) {
            cnt[assign[i]]++;
            for (int j = 0; j < 16; j++) nc[assign[i]][j] += X[i][j];
        }
        bool same = true;
        for (int j = 0; j < k; j++) {
            if (cnt[j])
                for (int t = 0; t < 16; t++) nc[j][t] /= cnt[j];
            else
                nc[j] = C[j];
            if (nc[j] != C[j]) same = false;
        }
        C = nc;
        if (same) break;
    }
    return C;
}

}  // namespace

int c12_main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "usage: c12 <corpus> <splits.json>\n");
        return 2;
    }
    std::string corpus = argv[1];
    auto tracks = load_splits(argv[2]);
    std::vector<TrackInfo> train_t, held_t;
    for (auto& t : tracks)
        (t.split == "train" ? train_t : held_t).push_back(t);
    fprintf(stderr, "# tracks train=%zu heldout=%zu\n", train_t.size(),
            held_t.size());
    // Held segs kept for exact residual scoring.
    std::vector<Seg> held_segs;
    held_segs.reserve(held_t.size());
    for (auto& t : held_t) {
        Seg seg(std::vector<int64_t>{});
        if (!load_seg(corpus, t.name, seg)) return 1;
        held_segs.push_back(std::move(seg));
    }
    double wgt[16];
    for (int i = 0; i < 16; i++) wgt[i] = std::pow(0.85, i);
    const char* forms[] = {"entry", "entry_scale", "entry_sparse2",
                           "entry_sparse4", "entry_delta"};
    for (int block : {4096, 16384}) {
        std::vector<std::array<double, 16>> train_coefs;
        for (auto& t : train_t) {
            Seg seg(std::vector<int64_t>{});
            if (!load_seg(corpus, t.name, seg)) return 1;
            int n = int(seg.xi.size());
            for (int a = 32; a + block <= n; a += block) {
                std::array<double, 16> c;
                int64_t q[16];
                seg.coef_full(a, a + block, c.data(), q);
                train_coefs.push_back(c);
            }
        }
        std::vector<Block> blocks;
        for (size_t ti = 0; ti < held_t.size(); ti++) {
            const Seg& seg = held_segs[ti];
            int n = int(seg.xi.size());
            for (int a = 32; a + block <= n; a += block) {
                Block b;
                b.track = int(ti);
                b.a = a;
                seg.coef_full(a, a + block, b.coef, b.coef_q);
                seg.gram(a, a + block, b.XtX, b.Xty, b.yty);
                b.own_resid = seg.rice_bits(a, a + block, b.coef_q);
                blocks.push_back(b);
            }
        }
        printf("== C12 block %d: train vectors %zu, held-out blocks %zu ==\n",
               block, train_coefs.size(), blocks.size());
        int64_t base_own = 0, base_rice = 0, base_delta = 0;
        int cur_track = -1;
        int64_t prev_q[16] = {};
        for (auto& b : blocks) {
            base_own += b.own_resid + 192;
            base_rice += b.own_resid + rice_signed_bits(b.coef_q, 16) + 5;
            if (b.track != cur_track) {
                base_delta += b.own_resid + 192;
                cur_track = b.track;
            } else {
                int64_t d[16];
                for (int i = 0; i < 16; i++) d[i] = b.coef_q[i] - prev_q[i];
                base_delta += b.own_resid + rice_signed_bits(d, 16) + 5;
            }
            memcpy(prev_q, b.coef_q, sizeof prev_q);
        }
        printf("{\"variant\": \"c12_b%d_own192\", \"bits\": %lld}\n", block,
               (long long)base_own);
        printf("{\"variant\": \"c12_b%d_own_ricecoef\", \"bits\": %lld, "
               "\"pct_vs_own192\": %.4f}\n",
               block, (long long)base_rice,
               (double(base_rice) / base_own - 1) * 100);
        printf("{\"variant\": \"c12_b%d_delta_prev\", \"bits\": %lld, "
               "\"pct_vs_own192\": %.4f}\n",
               block, (long long)base_delta,
               (double(base_delta) / base_own - 1) * 100);
        fflush(stdout);
        for (int k : {64, 256, 1024}) {
            if (k > int(train_coefs.size())) continue;
            for (int weighted = 0; weighted < 2; weighted++) {
                if (block == 16384 && !(k == 256 && !weighted)) continue;
                std::vector<std::array<double, 16>> X = train_coefs;
                if (weighted)
                    for (auto& c : X)
                        for (int i = 0; i < 16; i++) c[i] *= wgt[i];
                auto centers = kmeans(X, k);
                if (weighted)
                    for (auto& c : centers)
                        for (int i = 0; i < 16; i++) c[i] /= wgt[i];
                int index_bits = int(std::ceil(std::log2(k)));
                int64_t codebook_bits = int64_t(k) * 16 * 12;
                int64_t totals[5] = {}, totals_adm[5] = {};
                for (auto& b : blocks) {
                    // Top-8 entries by (weighted) distance.
                    std::vector<std::pair<double, int>> dist;
                    for (int j = 0; j < k; j++) {
                        double s = 0;
                        for (int i = 0; i < 16; i++) {
                            double d = (b.coef[i] - centers[j][i]) *
                                       (weighted ? wgt[i] : 1.0);
                            s += d * d;
                        }
                        dist.push_back({s, j});
                    }
                    std::partial_sort(dist.begin(), dist.begin() + 8,
                                      dist.end());
                    // Candidate (coef_q, charge) per form, energy-screened.
                    struct Cand { int64_t q[16]; int64_t charge; double e; };
                    Cand best[5];
                    for (auto& c : best) c.e = 1e300;
                    int64_t best_delta = INT64_MAX;
                    for (int t = 0; t < 8; t++) {
                        auto& cen = centers[dist[t].second];
                        int64_t entry_q[16];
                        for (int i = 0; i < 16; i++)
                            entry_q[i] = int64_t(std::nearbyint(cen[i] * 4096));
                        auto consider = [&](int form, const int64_t q[16],
                                            int64_t charge) {
                            double e = energy(b, q);
                            if (e < best[form].e) {
                                memcpy(best[form].q, q, sizeof best[form].q);
                                best[form].charge = charge;
                                best[form].e = e;
                            }
                        };
                        consider(0, entry_q, index_bits);
                        for (int gi = 0; gi < 9; gi++) {
                            double g = 0.8 + 0.05 * gi;
                            int64_t q[16];
                            for (int i = 0; i < 16; i++)
                                q[i] = int64_t(std::nearbyint(cen[i] * g * 4096));
                            consider(1, q, index_bits + 6);
                        }
                        int64_t delta[16];
                        int order_idx[16];
                        for (int i = 0; i < 16; i++) {
                            delta[i] = b.coef_q[i] - entry_q[i];
                            order_idx[i] = i;
                        }
                        std::sort(order_idx, order_idx + 16, [&](int x, int y) {
                            return std::llabs(delta[x]) > std::llabs(delta[y]);
                        });
                        for (int fi = 0; fi < 2; fi++) {
                            int qq = fi ? 4 : 2;
                            int64_t corr[16];
                            memcpy(corr, entry_q, sizeof corr);
                            int64_t top[4];
                            for (int i = 0; i < qq; i++) {
                                corr[order_idx[i]] = b.coef_q[order_idx[i]];
                                top[i] = delta[order_idx[i]];
                            }
                            consider(2 + fi, corr,
                                     index_bits + qq * 4 +
                                         rice_signed_bits(top, qq) + 5);
                        }
                        int64_t dd = b.own_resid + index_bits +
                                     rice_signed_bits(delta, 16) + 5;
                        best_delta = std::min(best_delta, dd);
                    }
                    int64_t own = b.own_resid + 192;
                    const Seg& seg = held_segs[b.track];
                    for (int fi = 0; fi < 5; fi++) {
                        int64_t bits = fi == 4
                            ? best_delta
                            : seg.rice_bits(b.a, b.a + block, best[fi].q) +
                                  best[fi].charge;
                        totals[fi] += bits;
                        totals_adm[fi] += std::min(own + 1, bits);
                    }
                }
                for (int fi = 0; fi < 5; fi++) {
                    for (int adm = 0; adm < 2; adm++) {
                        int64_t total = adm ? totals_adm[fi] : totals[fi];
                        printf("{\"variant\": \"c12_b%d_k%d%s_%s%s\", \"bits\": "
                               "%lld, \"pct_vs_own192\": %.4f, "
                               "\"codebook_bytes\": %lld",
                               block, k, weighted ? "_weighted" : "",
                               forms[fi], adm ? "_adm" : "",
                               (long long)total,
                               (double(total) / base_own - 1) * 100,
                               (long long)(codebook_bits / 8));
                        for (int pool : {33, 100, 1000}) {
                            double charged = total + double(codebook_bits) *
                                                         held_t.size() / pool;
                            printf(", \"pct_pool%d\": %.4f", pool,
                                   (charged / base_own - 1) * 100);
                        }
                        printf("}\n");
                    }
                }
                fflush(stdout);
            }
        }
        // Leave-one-track-out same-performer pool codebooks (entry, adm).
        if (block == 4096) {
            for (int k : {64, 256}) {
                int64_t total_entry = 0, total_base = 0;
                double codebook_charge = 0;
                std::map<std::string, std::vector<int>> by_perf;
                for (size_t ti = 0; ti < held_t.size(); ti++)
                    by_perf[held_t[ti].performer].push_back(int(ti));
                for (auto& [perf, tis] : by_perf) {
                    if (tis.size() < 2) continue;
                    for (int ti : tis) {
                        std::vector<std::array<double, 16>> pool_coefs;
                        for (auto& b : blocks)
                            if (b.track != ti &&
                                held_t[b.track].performer == perf) {
                                std::array<double, 16> c;
                                memcpy(c.data(), b.coef, sizeof b.coef);
                                pool_coefs.push_back(c);
                            }
                        if (int(pool_coefs.size()) < k) continue;
                        auto centers = kmeans(pool_coefs, k);
                        int index_bits = int(std::ceil(std::log2(k)));
                        for (auto& b : blocks) {
                            if (b.track != ti) continue;
                            int64_t own = b.own_resid + 192;
                            total_base += own;
                            // Energy-screen top-8 entries, exact best.
                            std::vector<std::pair<double, int>> dist;
                            for (int j = 0; j < k; j++) {
                                double s = 0;
                                for (int i = 0; i < 16; i++) {
                                    double d = b.coef[i] - centers[j][i];
                                    s += d * d;
                                }
                                dist.push_back({s, j});
                            }
                            std::partial_sort(dist.begin(), dist.begin() + 8,
                                              dist.end());
                            int64_t best = own + 1;
                            for (int t = 0; t < 8; t++) {
                                int64_t q[16];
                                for (int i = 0; i < 16; i++)
                                    q[i] = int64_t(std::nearbyint(
                                        centers[dist[t].second][i] * 4096));
                                int64_t bits =
                                    held_segs[ti].rice_bits(b.a, b.a + block, q) +
                                    index_bits;
                                best = std::min(best, bits);
                            }
                            total_entry += best;
                        }
                        codebook_charge +=
                            double(k) * 16 * 12 / tis.size();
                    }
                }
                if (total_base)
                    printf("{\"variant\": \"c12_b%d_loto_pool_k%d_entry_adm\", "
                           "\"bits\": %lld, \"base_bits\": %lld, "
                           "\"pct_vs_own192\": %.4f, \"pct_charged\": %.4f}\n",
                           block, k, (long long)total_entry,
                           (long long)total_base,
                           (double(total_entry) / total_base - 1) * 100,
                           ((total_entry + codebook_charge) / total_base - 1) *
                               100);
                fflush(stdout);
            }
        }
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "c12")
        return c12_main(argc - 1, argv + 1);
    if (argc > 1 && std::string(argv[1]) == "exactdp")
        return exactdp_main(argc - 1, argv + 1);
    fprintf(stderr, "usage: brainstorm2_c7812_fast exactdp|c12 ...\n");
    return 2;
}
