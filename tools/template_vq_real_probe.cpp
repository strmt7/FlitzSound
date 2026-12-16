// Template VQ stage on REAL codec coded residuals (prototype 4 follow-up).
// Decisive test: gain-shape templates clustered from training performers,
// applied on chosen-leaf coded residuals (--dump-residuals), performer-
// disjoint held-out, exact admission vs current entropy bits replicated
// exactly (bitplane incl. shipped correction table, arith ideal, Rice /
// partitioned exact). Per-block oracle admission by local Rice proxy
// (generous); leaf admission exact min(current, template). Model bytes
// charged amortized. Usage:
//   template_vq_real_probe <label> <B:K,...> <train.list> <held.list>
// Lists hold dump paths, one per line. Correction table parsed from
// core/include/flitzsound/correction_table.hpp relative to CWD repo root.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <random>
#include <string>
#include <vector>
using namespace std;

static int DELTA[1536];
static double EXPQ[255];

struct Leaf { int method; vector<int> r; };

static vector<string> read_list(const char* path) {
    ifstream in(path); vector<string> out; string s;
    while (getline(in, s)) if (!s.empty()) out.push_back(s);
    return out;
}

// Stream leaves from a dump file, invoking fn per leaf.
template <typename F>
static void iter_leaves(const string& path, F&& fn) {
    ifstream in(path); string line;
    while (getline(in, line)) {
        if (line.find("\"type\":\"leaf\"") == string::npos) continue;
        Leaf leaf; leaf.method = -1;
        auto mp = line.find("\"entropy_method\":");
        if (mp != string::npos) leaf.method = atoi(line.c_str() + mp + 17);
        auto rp = line.find("\"coded_residuals\":[");
        if (rp == string::npos) continue;
        const char* p = line.c_str() + rp + 19;
        while (*p && *p != ']') {
            char* end; long v = strtol(p, &end, 10);
            if (end == p) break;
            leaf.r.push_back((int)v); p = end;
            if (*p == ',') p++;
        }
        if (!leaf.r.empty()) fn(leaf);
    }
}

static inline int upd(int p, int bit) {
    if (bit) { p += (32768 - p) >> 5; return p > 32767 ? 32767 : p; }
    p -= p >> 5; return p ? p : 1;
}
static int corrected_p(int p_mix, int dq) {
    if (!dq) return p_mix;
    double f = EXPQ[dq + 127];
    double num = p_mix * f;
    int p = (int)(num * 32768.0 / (num + (32768 - p_mix) * 65536.0));
    return p < 1 ? 1 : p > 32767 ? 32767 : p;
}
static double bitplane_bits(const vector<int>& r, bool correction) {
    int n = r.size();
    vector<int> z(n); int max_plane = 0;
    for (int i = 0; i < n; i++) {
        z[i] = r[i] >= 0 ? r[i] * 2 : -r[i] * 2 - 1;
        int bl = 32 - __builtin_clz((unsigned)max(z[i], 1));
        max_plane = max(max_plane, bl - 1);
    }
    static int ctx[24][2][2][2], ctx2[24][8], sse[24][16];
    for (int b = 0; b < 24; b++) {
        for (int a = 0; a < 2; a++) for (int c = 0; c < 2; c++)
            for (int d = 0; d < 2; d++) ctx[b][a][c][d] = 16384;
        for (int a = 0; a < 8; a++) ctx2[b][a] = 16384;
        for (int pb = 0; pb < 16; pb++) sse[b][pb] = pb * 2048 + 1024;
    }
    vector<char> sig(n, 0);
    double bits = 25;  // header estimate
    for (int plane = max_plane; plane >= 0; plane--) {
        int bucket = min(plane, 23);
        for (int i = 0; i < n; i++) {
            int bit = (z[i] >> plane) & 1;
            int self = sig[i];
            int prev = i ? sig[i - 1] : 0;
            int next = i + 1 < n ? sig[i + 1] : 0;
            int prob = ctx[bucket][self][prev][next];
            int higher = (i ? z[i - 1] : 0) >> (plane + 1);
            int pmb = higher ? min(7, 32 - __builtin_clz((unsigned)higher)) : 0;
            int second = ctx2[bucket][pmb];
            int sse_idx = min(15, prob >> 11);
            int sse_p = sse[bucket][sse_idx];
            int p_mix = (2 * prob + second + sse_p) / 4;
            int cell = ((p_mix >> 10) * 24 + bucket) * 2 + self;
            int pq = correction ? corrected_p(p_mix, DELTA[cell]) : p_mix;
            double p = pq / 32768.0;
            bits += -log2(bit ? p : 1.0 - p);
            ctx[bucket][self][prev][next] = upd(prob, bit);
            ctx2[bucket][pmb] = upd(second, bit);
            sse[bucket][sse_idx] = upd(sse_p, bit);
            if (bit) sig[i] = 1;
        }
    }
    return bits;
}
static double arith_bits(const vector<int>& r) {
    static int zero_[28], sign_[28], len_[28][12], suf[16];
    for (int i = 0; i < 28; i++) { zero_[i] = sign_[i] = 16384;
        for (int j = 0; j < 12; j++) len_[i][j] = 16384; }
    for (int i = 0; i < 16; i++) suf[i] = 16384;
    long long ema = 256; double bits = 19;
    auto code = [&](int& prob, int bit) {
        double p = prob / 32768.0;
        bits += -log2(bit ? p : 1.0 - p);
        prob = upd(prob, bit);
    };
    for (int v : r) {
        long long vv = (ema >> 8) + 1;
        int b = min(27, 63 - __builtin_clzll((unsigned long long)vv));
        code(zero_[b], v == 0);
        if (v != 0) {
            code(sign_[b], v < 0);
            int a = abs(v), length = 31 - __builtin_clz((unsigned)a);
            for (int i = 0; i < length; i++) code(len_[b][min(i, 11)], 0);
            code(len_[b][min(length, 11)], 1);
            for (int i = length - 1; i >= 0; i--) code(suf[min(i, 15)], (a >> i) & 1);
        }
        ema += ((llabs((long long)v) << 8) - ema) >> 5;
        if (ema < 0) ema = 0;
    }
    return bits;
}
static long long rice_payload(const int* r, int n, int k) {
    long long bits = 0;
    for (int i = 0; i < n; i++) {
        unsigned z = r[i] >= 0 ? 2u * (unsigned)r[i] : (unsigned)(-2LL * r[i] - 1);
        bits += (z >> k) + 1 + k;
    }
    return bits;
}
static int best_rice_k(const int* r, int n) {
    if (!n) return 0;
    double mean = 0; for (int i = 0; i < n; i++) mean += fabs((double)r[i]);
    mean /= n;
    int k = mean > 0.5 ? (int)floor(log2(mean)) : 0;
    k = max(0, min(30, k));
    int best = k; long long bb = -1;
    for (int c = k - 1; c <= k + 1; c++) if (c >= 0 && c <= 30) {
        long long bits = rice_payload(r, n, c);
        if (bb < 0 || bits < bb) { bb = bits; best = c; }
    }
    return best;
}
static double rice_bits(const vector<int>& r) {
    return 7 + (double)rice_payload(r.data(), r.size(), best_rice_k(r.data(), r.size()));
}
static double partitioned_bits(const vector<int>& r) {
    int n = r.size(); double best = 1e100;
    for (int order = 1; order <= 6; order++) {
        int parts = 1 << order;
        if (n / parts < 32) break;
        int plen = n / parts;
        double bits = 2 + 3 + parts * 5;
        for (int part = 0; part < parts; part++) {
            int begin = part * plen;
            int end = part + 1 == parts ? n : begin + plen;
            bits += rice_payload(r.data() + begin, end - begin,
                                 best_rice_k(r.data() + begin, end - begin));
        }
        best = min(best, bits);
    }
    return best;
}
static double current_bits(const Leaf& leaf) {
    switch (leaf.method) {
        case 3: return min(bitplane_bits(leaf.r, true), bitplane_bits(leaf.r, false));
        case 1: return arith_bits(leaf.r);
        case 0: return rice_bits(leaf.r);
        case 2: return partitioned_bits(leaf.r);
        default: return 0;
    }
}
static double template_seq_bits(const vector<int>& r) {
    return min(bitplane_bits(r, true), rice_bits(r));
}
static long long rice_block(const int* r, int b) {
    long long best = -1;
    for (int k = 0; k < 24; k++) {
        long long bits = rice_payload(r, b, k);
        if (best < 0 || bits < best) best = bits;
    }
    return best + 5;
}

int main(int argc, char** argv) {
    if (argc < 5) { fprintf(stderr, "usage: label configs train.list held.list\n"); return 2; }
    const char* label = argv[1];
    // Parse correction table.
    {
        ifstream in("core/include/flitzsound/correction_table.hpp");
        string txt((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
        int idx = 0; const char* p = txt.c_str();
        while (idx < 1536 && (p = strchr(p, '{'))) {
            int a, b;
            if (sscanf(p, "{%d, %d}", &a, &b) == 2) { DELTA[idx++] = a; DELTA[idx++] = b; }
            p++;
        }
        if (idx != 1536) { fprintf(stderr, "delta parse %d\n", idx); return 2; }
    }
    for (int q = -127; q <= 127; q++) EXPQ[q + 127] = round(exp(q / 64.0) * 65536);
    auto train = read_list(argv[3]);
    auto held = read_list(argv[4]);
    printf("%s train dumps %zu held-out dumps %zu\n", label, train.size(), held.size());
    fflush(stdout);
    mt19937 rng(20261216);
    // Parse configs.
    vector<pair<int,int>> configs;
    {
        string s = argv[2]; size_t pos = 0;
        while (pos < s.size()) {
            int b, k; sscanf(s.c_str() + pos, "%d:%d", &b, &k);
            configs.push_back({b, k});
            auto comma = s.find(',', pos);
            if (comma == string::npos) break;
            pos = comma + 1;
        }
    }
    const double track_samples = 210.0 * 44100 * 2;
    for (auto [B, K] : configs) {
        // Train blocks: cap 400/file, rms>4, cap 12000.
        vector<vector<float>> blocks;
        for (auto& path : train) {
            vector<vector<float>> fb;
            iter_leaves(path, [&](const Leaf& leaf) {
                int nb = (int)leaf.r.size() / B;
                for (int i = 0; i < nb; i++) {
                    vector<float> bl(B);
                    for (int j = 0; j < B; j++) bl[j] = leaf.r[i * B + j];
                    fb.push_back(move(bl));
                }
            });
            shuffle(fb.begin(), fb.end(), rng);
            for (size_t i = 0; i < min<size_t>(fb.size(), 400); i++)
                blocks.push_back(move(fb[i]));
        }
        vector<vector<float>> usable;
        for (auto& bl : blocks) {
            double ss = 0; for (float v : bl) ss += (double)v * v;
            if (sqrt(ss / B) > 4) usable.push_back(bl);
        }
        shuffle(usable.begin(), usable.end(), rng);
        if (usable.size() > 12000) usable.resize(12000);
        for (auto& bl : usable) {
            double norm = 0; for (float v : bl) norm += (double)v * v;
            norm = sqrt(norm);
            for (float& v : bl) v /= (float)norm;
        }
        // k-means (cosine), 6 iters.
        vector<vector<float>> cent(K, vector<float>(B));
        for (int k = 0; k < K; k++) cent[k] = usable[rng() % usable.size()];
        vector<int> assign(usable.size());
        for (int iter = 0; iter < 6; iter++) {
            for (size_t i = 0; i < usable.size(); i++) {
                float best = -1e30f; int bi = 0;
                for (int k = 0; k < K; k++) {
                    float s = 0;
                    for (int j = 0; j < B; j++) s += usable[i][j] * cent[k][j];
                    if (s > best) { best = s; bi = k; }
                }
                assign[i] = bi;
            }
            vector<vector<double>> sums(K, vector<double>(B, 0));
            for (size_t i = 0; i < usable.size(); i++)
                for (int j = 0; j < B; j++) sums[assign[i]][j] += usable[i][j];
            for (int k = 0; k < K; k++) {
                double norm = 0; for (double v : sums[k]) norm += v * v;
                norm = sqrt(norm);
                if (norm > 0) for (int j = 0; j < B; j++) cent[k][j] = sums[k][j] / norm;
            }
        }
        // int8 templates, dequantized for matching.
        vector<vector<double>> t(K, vector<double>(B));
        vector<double> tt(K, 0);
        for (int k = 0; k < K; k++)
            for (int j = 0; j < B; j++) {
                int q = max(-128, min(127, (int)lrint(cent[k][j] * 127)));
                t[k][j] = q / 127.0; tt[k] += t[k][j] * t[k][j];
            }
        long long model_bytes = (long long)K * B;
        int overhead = (int)ceil(log2((double)K)) + 8;
        double base_tot = 0, always_tot = 0, oracle_tot = 0;
        long long residuals = 0, admitted = 0, total_blocks = 0;
        for (auto& path : held) {
            iter_leaves(path, [&](const Leaf& leaf) {
                int nb = (int)leaf.r.size() / B;
                if (!nb) return;
                residuals += leaf.r.size();
                total_blocks += nb;
                double base = current_bits(leaf);
                base_tot += base;
                vector<int> corr(leaf.r.size());
                copy(leaf.r.begin(), leaf.r.end(), corr.begin());
                vector<char> admit(nb, 0);
                for (int i = 0; i < nb; i++) {
                    const int* blk = leaf.r.data() + i * B;
                    double best_red = -1; int bk = 0; double bgain = 0;
                    for (int k = 0; k < K; k++) {
                        double s = 0;
                        for (int j = 0; j < B; j++) s += blk[j] * t[k][j];
                        double red = tt[k] > 0 ? s * s / tt[k] : 0;
                        if (red > best_red) { best_red = red; bk = k; bgain = tt[k] > 0 ? s / tt[k] : 0; }
                    }
                    double gq = bgain == 0 ? 0 :
                        copysign(exp(lrint(log(fabs(bgain)) * 64) / 64.0), bgain);
                    int* cb = corr.data() + i * B;
                    for (int j = 0; j < B; j++)
                        cb[j] = (int)lrint(blk[j] - gq * t[bk][j]);
                    admit[i] = rice_block(cb, B) + overhead < rice_block(blk, B);
                    admitted += admit[i];
                }
                double always = template_seq_bits(corr) + nb * (1 + overhead);
                always_tot += min(base, always);
                vector<int> chosen = leaf.r;
                int nadmit = 0;
                for (int i = 0; i < nb; i++) if (admit[i]) {
                    nadmit++;
                    copy(corr.begin() + i * B, corr.begin() + (i + 1) * B,
                         chosen.begin() + i * B);
                }
                double oracle = template_seq_bits(chosen) + nb + nadmit * overhead;
                oracle_tot += min(base, oracle);
            });
        }
        double base_bpr = base_tot / residuals;
        for (auto [name, tot] : {pair<const char*, double>{"always", always_tot},
                                 {"oracle", oracle_tot}}) {
            double bpr = tot / residuals;
            double gross = (base_bpr - bpr) * track_samples / 8;
            double base_track = base_bpr * track_samples / 8;
            printf("%s B=%d K=%d %s: %.4f bits/residual (%+.4f%% vs current %.4f); "
                   "model %lld B; admitted %lld/%lld blocks; net",
                   label, B, K, name, bpr, 100 * (bpr / base_bpr - 1), base_bpr,
                   model_bytes, admitted, total_blocks);
            for (int n : {10, 100, 1000})
                printf(" N=%d: %+.3f%%", n,
                       100 * (gross - model_bytes / (double)n) / base_track);
            printf("\n"); fflush(stdout);
        }
    }
    return 0;
}
