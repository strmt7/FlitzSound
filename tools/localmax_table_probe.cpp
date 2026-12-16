// Full-corpus uncapped correction / local-max table probe.
// Reads --dump-residuals JSONL files (train list, test list), replicates
// the bitplane coder exactly (integer adaptation, current correction
// table), trains:
//   - a retrained base correction table (1536 cells) on all train rows
//   - local-max subcell tables (1536 x 8) on top of the current and
//     the retrained base, windows +-2/+-4/+-8, alpha 100/500
// and evaluates held-out ideal bits with per-leaf exact admission
// against Rice / partitioned Rice (exact) and arithmetic (ideal).
// Build: g++ -O2 -std=c++20 -I core/include -o /tmp/localmax_probe
//          tools/localmax_table_probe.cpp
// Usage: localmax_probe train.list test.list [out-prefix]
//   (lists of --dump-residuals JSONL paths, one per line)
// Local-max bucket: max over neighbours j!=i, |j-i|<=W of
// min(7, bit_width(z_j >> (plane+1))) -- decoder-causal because
// higher planes of the whole segment decode first.
#include "flitzsound/correction_table.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace {

constexpr int kCells = 32 * 24 * 2;
constexpr int kWindows[3] = {2, 4, 8};

struct Agg {
    uint64_t n = 0;
    uint64_t ones = 0;
    double psum = 0.0;
};

struct AdaptiveProb {
    uint32_t p1 = 16384;
    void update(int bit) {
        const int32_t delta = bit ? static_cast<int32_t>((32768 - p1) >> 5)
                                  : -static_cast<int32_t>(p1 >> 5);
        p1 = static_cast<uint32_t>(static_cast<int32_t>(p1) + delta);
    }
};

int corrected_p(int p_mix, int delta_q) {
    if (delta_q == 0 || p_mix == 0) return p_mix;
    const uint64_t factor =
        flitzsound::detail::kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = static_cast<uint64_t>(p_mix) * factor;
    uint64_t p = (num * 32768) /
                 (num + static_cast<uint64_t>(32768 - p_mix) * 65536);
    if (p < 1) p = 1;
    if (p > 32767) p = 32767;
    return static_cast<int>(p);
}

int current_delta(int cell) {
    const int sig = cell & 1;
    const int bucket = (cell >> 1) % 24;
    const int pb = cell / 48;
    return flitzsound::detail::kCorrectionDeltaQ[pb][bucket][sig];
}

std::vector<std::string> read_list(const char* path) {
    std::vector<std::string> out;
    FILE* fh = std::fopen(path, "r");
    if (!fh) { std::perror(path); std::exit(1); }
    char buf[4096];
    while (std::fgets(buf, sizeof buf, fh)) {
        std::string s(buf);
        while (!s.empty() && (s.back() == '\n' || s.back() == '\r'))
            s.pop_back();
        if (!s.empty()) out.push_back(s);
    }
    std::fclose(fh);
    return out;
}

// Invoke fn(residuals) for every leaf with non-empty coded_residuals.
template <typename Fn>
void for_each_leaf(const std::string& path, Fn&& fn) {
    FILE* fh = std::fopen(path.c_str(), "rb");
    if (!fh) { std::perror(path.c_str()); std::exit(1); }
    std::fseek(fh, 0, SEEK_END);
    const long size = std::ftell(fh);
    std::fseek(fh, 0, SEEK_SET);
    std::string data(static_cast<size_t>(size), '\0');
    if (std::fread(data.data(), 1, data.size(), fh) != data.size()) {
        std::fprintf(stderr, "short read %s\n", path.c_str());
        std::exit(1);
    }
    std::fclose(fh);
    static const char kKey[] = "\"coded_residuals\":[";
    const size_t klen = std::strlen(kKey);
    size_t pos = 0;
    std::vector<int64_t> residuals;
    while (true) {
        pos = data.find(kKey, pos);
        if (pos == std::string::npos) break;
        pos += klen;
        residuals.clear();
        const char* p = data.data() + pos;
        const char* end = data.data() + data.size();
        while (p < end && *p != ']') {
            bool neg = false;
            if (*p == '-') { neg = true; ++p; }
            int64_t v = 0;
            while (p < end && *p >= '0' && *p <= '9') {
                v = v * 10 + (*p - '0');
                ++p;
            }
            residuals.push_back(neg ? -v : v);
            if (p < end && *p == ',') ++p;
        }
        pos = static_cast<size_t>(p - data.data());
        if (!residuals.empty()) fn(residuals);
    }
}

// Sliding-window max of bw[] excluding centre, for the three windows.
struct WindowMax {
    int w;
    int counts[64] = {};
    int cur_max = 0;
    void reset(const std::vector<int>& bw, int window) {
        w = window;
        std::memset(counts, 0, sizeof counts);
        cur_max = 0;
        const int n = static_cast<int>(bw.size());
        for (int j = 1; j <= w && j < n; ++j) add(bw[j]);
    }
    void add(int v) {
        ++counts[v];
        if (v > cur_max) cur_max = v;
    }
    void remove(int v) {
        if (--counts[v] == 0 && v == cur_max) {
            while (cur_max > 0 && counts[cur_max] == 0) --cur_max;
        }
    }
    // Advance centre i -> i+1.
    void advance(const std::vector<int>& bw, int i) {
        const int n = static_cast<int>(bw.size());
        if (i - w >= 0) remove(bw[i - w]);
        add(bw[i]);                       // old centre joins window
        if (i + 1 < n) remove(bw[i + 1]); // new centre leaves window
        if (i + 1 + w < n) add(bw[i + 1 + w]);
    }
    int bucket(int plane) const {
        int b = cur_max - plane - 1;
        if (b < 0) b = 0;
        if (b > 7) b = 7;
        return b;
    }
};

// Iterate bitplane rows of one leaf: fn(cell, p_mix, bit, lm[3]).
template <typename Fn>
void bitplane_rows(const std::vector<int64_t>& residuals, Fn&& fn) {
    const size_t n = residuals.size();
    std::vector<uint64_t> z(n);
    std::vector<int> bw(n);
    uint64_t max_z = 0;
    for (size_t i = 0; i < n; ++i) {
        const int64_t r = residuals[i];
        z[i] = r >= 0 ? static_cast<uint64_t>(r) * 2
                      : static_cast<uint64_t>(-r) * 2 - 1;
        bw[i] = std::bit_width(z[i]);
        max_z = std::max(max_z, z[i]);
    }
    const int max_plane = max_z == 0 ? 0 : std::bit_width(max_z) - 1;
    AdaptiveProb ctx[24][2][2][2];
    AdaptiveProb ctx2[24][8];
    AdaptiveProb sse[24][16];
    for (int b = 0; b < 24; ++b)
        for (int pb = 0; pb < 16; ++pb)
            sse[b][pb].p1 = static_cast<uint32_t>(pb * 2048 + 1024);
    std::vector<uint8_t> sig(n, 0);
    WindowMax wm[3];
    for (int plane = max_plane; plane >= 0; --plane) {
        const int bucket = std::min(plane, 23);
        for (int k = 0; k < 3; ++k) wm[k].reset(bw, kWindows[k]);
        int prev_sig = 0;
        uint64_t prev_z = 0;
        for (size_t i = 0; i < n; ++i) {
            const int bit = static_cast<int>((z[i] >> plane) & 1u);
            const int self_sig = sig[i];
            const int next_sig = i + 1 < n ? sig[i + 1] : 0;
            AdaptiveProb& prob = ctx[bucket][self_sig][prev_sig][next_sig];
            AdaptiveProb& second = ctx2[bucket][std::min(
                7, std::bit_width(prev_z >> (plane + 1)))];
            AdaptiveProb& sse_prob = sse[bucket][std::min(
                15, static_cast<int>(prob.p1 >> 11))];
            const int p_mix = static_cast<int>(
                (2 * prob.p1 + second.p1 + sse_prob.p1) >> 2);
            const int cell = ((p_mix >> 10) * 24 + bucket) * 2 + self_sig;
            const int lm[3] = {wm[0].bucket(plane), wm[1].bucket(plane),
                               wm[2].bucket(plane)};
            fn(cell, p_mix, bit, lm);
            prob.update(bit);
            second.update(bit);
            sse_prob.update(bit);
            if (bit) sig[i] = 1;
            prev_sig = sig[i];
            prev_z = z[i];
            for (int k = 0; k < 3; ++k)
                wm[k].advance(bw, static_cast<int>(i));
        }
    }
}

size_t best_rice_bits(const int64_t* data, size_t count) {
    if (count == 0) return 0;
    double mean = 0;
    for (size_t i = 0; i < count; ++i) {
        const int64_t r = data[i];
        mean += static_cast<double>(
            r >= 0 ? static_cast<uint64_t>(r)
                   : static_cast<uint64_t>(-(r + 1)) + 1);
    }
    mean /= static_cast<double>(count);
    int k = mean > 0.5 ? static_cast<int>(std::floor(std::log2(mean))) : 0;
    k = std::max(0, std::min(30, k));
    size_t best = SIZE_MAX;
    for (int cand = k - 1; cand <= k + 1; ++cand) {
        if (cand < 0 || cand > 30) continue;
        size_t bits = 0;
        for (size_t i = 0; i < count; ++i) {
            const int64_t r = data[i];
            const uint64_t mag = r >= 0 ? static_cast<uint64_t>(r)
                                        : static_cast<uint64_t>(-(r + 1)) + 1;
            const uint64_t mapped = mag * 2 - (r < 0 ? 1 : 0);
            bits += static_cast<size_t>(mapped >> cand) + 1 +
                    static_cast<size_t>(cand);
        }
        best = std::min(best, bits);
    }
    return best;
}

double other_method_bits(const std::vector<int64_t>& r) {
    double best = 7.0 + static_cast<double>(best_rice_bits(r.data(), r.size()));
    if (r.size() >= 256) {
        for (int order = 1; order <= 6; ++order) {
            const size_t partitions = size_t{1} << order;
            if (r.size() / partitions < 32) break;
            const size_t part_len = r.size() / partitions;
            double bits = 2 + 3 + static_cast<double>(partitions) * 5;
            for (size_t part = 0; part < partitions; ++part) {
                const size_t begin = part * part_len;
                const size_t end = part + 1 == partitions
                                       ? r.size()
                                       : begin + part_len;
                bits += static_cast<double>(
                    best_rice_bits(r.data() + begin, end - begin));
            }
            best = std::min(best, bits);
        }
    }
    // Arithmetic ideal bits + 19 header.
    AdaptiveProb zero[28], sign[28], length_bit[28][12], suffix_bit[16];
    int64_t ema_q8 = 256;
    double bits = 19.0;
    auto cost = [](uint32_t p1, int bit) {
        const double p = p1 / 32768.0;
        return -std::log2(bit ? p : 1.0 - p);
    };
    for (int64_t v : r) {
        const uint64_t bv = static_cast<uint64_t>(ema_q8 >> 8) + 1;
        const int b = std::min(27, std::bit_width(bv) - 1);
        const int is_zero = v == 0 ? 1 : 0;
        bits += cost(zero[b].p1, is_zero);
        zero[b].update(is_zero);
        if (!is_zero) {
            const int sign_bit = v < 0 ? 1 : 0;
            bits += cost(sign[b].p1, sign_bit);
            sign[b].update(sign_bit);
            const uint64_t code_num =
                static_cast<uint64_t>(v >= 0 ? v : -v);
            const int length = std::bit_width(code_num) - 1;
            for (int i = 0; i < length; ++i) {
                AdaptiveProb& c = length_bit[b][std::min(i, 11)];
                bits += cost(c.p1, 0);
                c.update(0);
            }
            AdaptiveProb& c = length_bit[b][std::min(length, 11)];
            bits += cost(c.p1, 1);
            c.update(1);
            for (int i = length - 1; i >= 0; --i) {
                const int bit = static_cast<int>((code_num >> i) & 1u);
                AdaptiveProb& s = suffix_bit[std::min(i, 15)];
                bits += cost(s.p1, bit);
                s.update(bit);
            }
        }
        uint64_t mag = v >= 0 ? static_cast<uint64_t>(v)
                              : static_cast<uint64_t>(-(v + 1)) + 1;
        if (mag > (1ull << 54)) mag = 1ull << 54;
        ema_q8 += (static_cast<int64_t>(mag << 8) - ema_q8) >> 5;
        if (ema_q8 < 0) ema_q8 = 0;
    }
    return std::min(best, bits);
}

std::vector<int> deltas_from(const std::vector<Agg>& agg, double alpha,
                             int& populated) {
    std::vector<int> dq(agg.size(), 0);
    populated = 0;
    for (size_t i = 0; i < agg.size(); ++i) {
        if (agg[i].n == 0) continue;
        ++populated;
        double mean_p = agg[i].psum / static_cast<double>(agg[i].n);
        mean_p = std::min(1 - 1e-6, std::max(1e-6, mean_p));
        double freq = (static_cast<double>(agg[i].ones) + alpha * mean_p) /
                      (static_cast<double>(agg[i].n) + alpha);
        freq = std::min(1 - 1e-6, std::max(1e-6, freq));
        double delta = std::log(freq / (1 - freq)) -
                       std::log(mean_p / (1 - mean_p));
        delta = std::max(-2.0, std::min(2.0, delta));
        dq[i] = std::max(-127, std::min(127,
                                        static_cast<int>(std::round(delta * 64))));
    }
    return dq;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) {
        std::fprintf(stderr, "usage: probe train.list test.list [out-prefix]\n");
        return 1;
    }
    const auto train_files = read_list(argv[1]);
    const auto test_files = read_list(argv[2]);
    const std::string out_prefix = argc > 3 ? argv[3] : "";

    // -log2 tables for q15 probabilities.
    static double cost1[32768], cost0[32768];
    for (int p = 1; p < 32768; ++p) {
        cost1[p] = -std::log2(p / 32768.0);
        cost0[p] = -std::log2(1.0 - p / 32768.0);
    }
    cost1[0] = cost0[0] = 0;  // p_mix can be 0 only if all contexts are

    // Pass 1 (train): base aggregates + subcell aggregates on current.
    std::vector<Agg> base_agg(kCells);
    std::vector<Agg> sub_agg[3];
    for (int k = 0; k < 3; ++k) sub_agg[k].assign(kCells * 8, Agg{});
    uint64_t train_rows = 0, train_residuals = 0, train_leaves = 0;
    for (const auto& path : train_files) {
        for_each_leaf(path, [&](const std::vector<int64_t>& r) {
            ++train_leaves;
            train_residuals += r.size();
            bitplane_rows(r, [&](int cell, int p_mix, int bit,
                                 const int lm[3]) {
                ++train_rows;
                Agg& a = base_agg[cell];
                ++a.n; a.ones += bit; a.psum += p_mix / 32768.0;
                const int p_corr = corrected_p(p_mix, current_delta(cell));
                for (int k = 0; k < 3; ++k) {
                    Agg& s = sub_agg[k][cell * 8 + lm[k]];
                    ++s.n; s.ones += bit; s.psum += p_corr / 32768.0;
                }
            });
        });
        std::fprintf(stderr, "train pass1 %s done\n", path.c_str());
    }
    int pop_base = 0;
    const auto new_base = deltas_from(base_agg, 100.0, pop_base);
    // Delta tables: sub[k][alpha_idx], alpha 100 / 500.
    std::vector<int> sub_delta[3][2];
    int pop_sub[3];
    for (int k = 0; k < 3; ++k) {
        sub_delta[k][0] = deltas_from(sub_agg[k], 100.0, pop_sub[k]);
        int dummy;
        sub_delta[k][1] = deltas_from(sub_agg[k], 500.0, dummy);
    }
    std::printf("train files %zu leaves %llu residuals %llu rows %llu\n",
                train_files.size(), (unsigned long long)train_leaves,
                (unsigned long long)train_residuals,
                (unsigned long long)train_rows);
    std::printf("populated base %d/%d subcells w2 %d w4 %d w8 %d /%d\n",
                pop_base, kCells, pop_sub[0], pop_sub[1], pop_sub[2],
                kCells * 8);
    int changed = 0, maxdiff = 0;
    for (int c = 0; c < kCells; ++c) {
        const int d = std::abs(new_base[c] - current_delta(c));
        if (d) ++changed;
        maxdiff = std::max(maxdiff, d);
    }
    std::printf("new base vs current: %d cells changed, max |dq| %d\n",
                changed, maxdiff);

    // Pass 2 (train): subcell aggregates on retrained base.
    std::vector<Agg> sub_agg_new[3];
    for (int k = 0; k < 3; ++k) sub_agg_new[k].assign(kCells * 8, Agg{});
    for (const auto& path : train_files) {
        for_each_leaf(path, [&](const std::vector<int64_t>& r) {
            bitplane_rows(r, [&](int cell, int p_mix, int bit,
                                 const int lm[3]) {
                const int p_corr = corrected_p(p_mix, new_base[cell]);
                for (int k = 0; k < 3; ++k) {
                    Agg& s = sub_agg_new[k][cell * 8 + lm[k]];
                    ++s.n; s.ones += bit; s.psum += p_corr / 32768.0;
                }
            });
        });
    }
    std::vector<int> sub_delta_new[3][2];
    for (int k = 0; k < 3; ++k) {
        int dummy;
        sub_delta_new[k][0] = deltas_from(sub_agg_new[k], 100.0, dummy);
        sub_delta_new[k][1] = deltas_from(sub_agg_new[k], 500.0, dummy);
    }
    std::fprintf(stderr, "train pass2 done\n");

    // Evaluation. Variants:
    // 0 current, 1 newbase, 2..7 curr+lm (w,alpha), 8..13 newbase+lm
    struct Eval {
        double total[14] = {};
        uint64_t leaves = 0, residuals = 0, rows = 0;
        std::vector<std::array<double, 14>> per_file;
    };
    auto evaluate = [&](const std::vector<std::string>& files) {
        Eval ev;
        for (const auto& path : files) {
            std::array<double, 14> file_total{};
            file_total.fill(0);
            for_each_leaf(path, [&](const std::vector<int64_t>& r) {
                ++ev.leaves;
                ev.residuals += r.size();
                const double other = other_method_bits(r);
                double plain = 26.0, curr = 26.0, nb = 26.0;
                double lm_bits[3][2], lm_new_bits[3][2];
                for (int k = 0; k < 3; ++k)
                    for (int a = 0; a < 2; ++a)
                        lm_bits[k][a] = lm_new_bits[k][a] = 26.0;
                bitplane_rows(r, [&](int cell, int p_mix, int bit,
                                     const int lm[3]) {
                    ++ev.rows;
                    auto add = [&](double& acc, int p) {
                        acc += bit ? cost1[p] : cost0[p];
                    };
                    add(plain, p_mix);
                    const int p_curr =
                        corrected_p(p_mix, current_delta(cell));
                    add(curr, p_curr);
                    const int p_nb = corrected_p(p_mix, new_base[cell]);
                    add(nb, p_nb);
                    for (int k = 0; k < 3; ++k) {
                        for (int a = 0; a < 2; ++a) {
                            add(lm_bits[k][a],
                                corrected_p(p_curr,
                                            sub_delta[k][a][cell * 8 + lm[k]]));
                            add(lm_new_bits[k][a],
                                corrected_p(p_nb, sub_delta_new[k][a]
                                                      [cell * 8 + lm[k]]));
                        }
                    }
                });
                double var[14];
                if (r.size() >= 256) {
                    var[0] = std::min({other, plain, curr});
                    var[1] = std::min({other, plain, nb});
                    for (int k = 0; k < 3; ++k)
                        for (int a = 0; a < 2; ++a) {
                            var[2 + k * 2 + a] =
                                std::min({other, plain, lm_bits[k][a]});
                            var[8 + k * 2 + a] =
                                std::min({other, plain, lm_new_bits[k][a]});
                        }
                } else {
                    for (int v = 0; v < 14; ++v) var[v] = other;
                }
                for (int v = 0; v < 14; ++v) {
                    ev.total[v] += var[v];
                    file_total[v] += var[v];
                }
            });
            ev.per_file.push_back(file_total);
            std::fprintf(stderr, "eval %s done\n", path.c_str());
        }
        return ev;
    };

    const char* names[14] = {
        "current", "newbase",
        "curr+lm w2 a100", "curr+lm w2 a500",
        "curr+lm w4 a100", "curr+lm w4 a500",
        "curr+lm w8 a100", "curr+lm w8 a500",
        "newbase+lm w2 a100", "newbase+lm w2 a500",
        "newbase+lm w4 a100", "newbase+lm w4 a500",
        "newbase+lm w8 a100", "newbase+lm w8 a500",
    };
    for (int which = 0; which < 2; ++which) {
        const Eval ev = evaluate(which == 0 ? test_files : train_files);
        std::printf("\n== %s: files %zu leaves %llu residuals %llu rows %llu\n",
                    which == 0 ? "HELD-OUT" : "TRAIN (in-sample)",
                    which == 0 ? test_files.size() : train_files.size(),
                    (unsigned long long)ev.leaves,
                    (unsigned long long)ev.residuals,
                    (unsigned long long)ev.rows);
        for (int v = 0; v < 14; ++v) {
            std::printf("%-22s %14.1f bits  %.4f bpr  %+.3f%% vs current\n",
                        names[v], ev.total[v],
                        ev.total[v] / static_cast<double>(ev.residuals),
                        (ev.total[v] / ev.total[0] - 1) * 100);
        }
        if (which == 0) {
            std::printf("\nper-file held-out gain %% (newbase, curr+lm w4 a100,"
                        " newbase+lm w4 a100):\n");
            for (size_t i = 0; i < test_files.size(); ++i) {
                const auto& f = ev.per_file[i];
                std::printf("%-60s %+.3f %+.3f %+.3f\n",
                            test_files[i].c_str(),
                            (f[1] / f[0] - 1) * 100,
                            (f[4] / f[0] - 1) * 100,
                            (f[10] / f[0] - 1) * 100);
            }
        }
    }

    if (!out_prefix.empty()) {
        auto dump = [&](const std::string& name,
                        const std::vector<int>& table) {
            FILE* fh = std::fopen((out_prefix + name).c_str(), "w");
            for (int v : table) std::fprintf(fh, "%d\n", v);
            std::fclose(fh);
        };
        dump("newbase.txt", new_base);
        dump("lm_curr_w4_a100.txt", sub_delta[1][0]);
        dump("lm_curr_w4_a500.txt", sub_delta[1][1]);
        dump("lm_new_w4_a100.txt", sub_delta_new[1][0]);
        dump("lm_new_w2_a100.txt", sub_delta_new[0][0]);
        dump("lm_new_w8_a100.txt", sub_delta_new[2][0]);
    }
    return 0;
}
