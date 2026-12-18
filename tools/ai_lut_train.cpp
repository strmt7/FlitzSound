// Additive-LUT student trainer/evaluator (2026-12-18).
// Distillation target for the mlp64 correction model: delta =
// bias + sum of 1-D tables over all 64 decoder-causal features
// (16 bins each, finer for logit/plane features: feat0 64 bins,
// plane 24, component logits 32) + selected pair tables
// (32x8 for pairs against the shipped logit, else 16x16).
// Inference is
// table reads + adds, 0 MACs/row; int8 deltas at 1/1024 logit (1/64 measured too coarse).
// Torch embedding backward is the bottleneck on the throttled
// VM, so training is a small exact-gradient C++ loop (Adam,
// batch gradient accumulation over the 8,193 table entries),
// optionally with a soft-target distillation term against a
// teacher-delta file (float32 per training row, same order).
// Evaluation is per-leaf exact admission vs the shipped
// enhanced+cross probability, model flag +1 bit/leaf, identical
// accounting to tools/ai_distill_train.py.
//
// Build: g++ -O3 -std=c++20 tools/ai_lut_train.cpp -o /tmp/ai_lut_train
// Train: ai_lut_train train --out lut.bin [--epochs N] [--lr X]
//        [--wd X] [--bs N] [--seed S] [--init lut.bin]
//        [--teacher-delta file.f32 --distill L]
//        [--profile bits,stream] train_train.bin [more.bin...]
// Eval:  ai_lut_train eval --model lut.bin --leaves leaves.csv
//        [--int8] heldout_eval.bin
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

namespace {
constexpr int kFeat = 64;
int bins_for(int feat) {
    if (feat == 0) return 64;              // shipped logit / 2
    if (feat == 1) return 24;              // plane
    if (feat == 44 || feat == 46 || feat == 47 || feat == 40) return 32;
    return 16;
}
int pair_bins_a(int a) { return a == 0 ? 32 : 16; }
int pair_bins_b(int a, int b) {
    if (a != 0) return 16;
    if (b == 4) return 2;                  // self-significance
    if (b == 1) return 12;                 // plane
    return 8;
}
const int kPairs[][2] = {{0,1},{0,4},{0,12},{0,37},{0,38},{0,48},{0,50},
    {0,44},{0,46},{0,47},{1,12},{4,12},{15,16},{37,38},{40,38},{44,46},
    {49,50},{53,54},{9,12},{55,58},{0,15},{0,21},{0,59},{0,60},{0,17},
    {0,40},{1,4},{12,15}};
constexpr int kNPairs = sizeof(kPairs) / sizeof(kPairs[0]);
struct Layout {
    int feat_off[kFeat];
    int pair_off[kNPairs];
    int params;
    Layout() {
        int o = 1;
        for (int j = 0; j < kFeat; ++j) { feat_off[j] = o; o += bins_for(j); }
        for (int k = 0; k < kNPairs; ++k) {
            pair_off[k] = o;
            o += pair_bins_a(kPairs[k][0]) * pair_bins_b(kPairs[k][0], kPairs[k][1]);
        }
        params = o;
    }
};
const Layout kLayout;
const int kParams = kLayout.params;

struct Row {
    int8_t feat[kFeat];
    uint16_t p;
    uint8_t bit, pad;
    int32_t leaf;
};
static_assert(sizeof(Row) == 72, "row layout");

inline int bin_of(int8_t v, int bins) {
    int b = (v + 128) * bins / 256;
    return std::max(0, std::min(bins - 1, b));
}
// Feature-aware binning: uniform int8 bins waste most cells on
// the logit features (feat0 median -2, q99 2, min -127 in train
// rows) and on nonnegative density/binary features.
inline int bin_feat(int feat, int8_t v, int bins) {
    auto clamp_bin = [&](int b) { return std::max(0, std::min(bins - 1, b)); };
    switch (feat) {
        case 0:  // shipped logit/2, concentrated near 0
            return clamp_bin((std::max(-64, std::min(32, (int)v)) + 64) *
                             bins / 97);
        case 44: case 46: case 47:  // component logits/2
            return clamp_bin((std::max(-64, std::min(32, (int)v)) + 64) *
                             bins / 97);
        case 40: case 41: case 42:  // cross signed log-magnitude
            return clamp_bin((std::max(-64, std::min(64, (int)v)) + 64) *
                             bins / 129);
        case 1:  // plane, feat = 2*plane
            return clamp_bin(v / 2 * bins / 24);
        case 15: case 16: case 21: case 59: case 60:  // densities 0..32
            return clamp_bin(std::max(0, std::min(32, (int)v)) * bins / 33);
        case 4: case 5: case 6: case 7: case 8: case 17: case 18:
        case 19: case 20: case 24: case 30: case 32: case 33:
        case 36: case 38: case 39: case 62: case 63:  // binary
            return v > 0 ? bins - 1 : 0;
        default:
            return bin_of(v, bins);
    }
}
// Fill idx[92] with table-entry indices for a row; returns count.
inline int row_indices(const Row& r, int* idx) {
    int n = 0;
    idx[n++] = 0;  // bias
    for (int j = 0; j < kFeat; ++j)
        idx[n++] = kLayout.feat_off[j] + bin_feat(j, r.feat[j], bins_for(j));
    for (int k = 0; k < kNPairs; ++k) {
        int a = kPairs[k][0], b = kPairs[k][1];
        idx[n++] = kLayout.pair_off[k] +
                   bin_feat(a, r.feat[a], pair_bins_a(a)) * pair_bins_b(a, b) +
                   bin_feat(b, r.feat[b], pair_bins_b(a, b));
    }
    return n;
}
double sigmoid(double x) { return 1.0 / (1.0 + std::exp(-x)); }

bool save_model(const char* path, const std::vector<double>& w) {
    FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    std::fprintf(f, "FLUT2 params=%d\n", kParams);
    for (double v : w) {
        float fv = (float)v;
        std::fwrite(&fv, 4, 1, f);
    }
    std::fclose(f);
    return true;
}
bool load_model(const char* path, std::vector<double>& w) {
    FILE* f = std::fopen(path, "rb");
    if (!f) return false;
    char line[128];
    if (!std::fgets(line, sizeof line, f)) { std::fclose(f); return false; }
    w.assign(kParams, 0.0);
    for (int i = 0; i < kParams; ++i) {
        float fv;
        if (std::fread(&fv, 4, 1, f) != 1) { std::fclose(f); return false; }
        w[i] = fv;
    }
    std::fclose(f);
    return true;
}

struct Args {
    std::map<std::string, std::string> opt;
    std::vector<std::string> pos;
};
Args parse(int argc, char** argv, int start) {
    Args a;
    for (int i = start; i < argc; ++i) {
        std::string s = argv[i];
        if (s.rfind("--", 0) == 0 && s != "--int8" && i + 1 < argc &&
            std::string(argv[i + 1]).rfind("--", 0) != 0)
            a.opt[s] = argv[++i];
        else if (s.rfind("--", 0) == 0)
            a.opt[s] = "1";
        else
            a.pos.push_back(s);
    }
    return a;
}
double opt_d(const Args& a, const char* k, double dflt) {
    auto it = a.opt.find(k);
    return it == a.opt.end() ? dflt : std::atof(it->second.c_str());
}
long opt_l(const Args& a, const char* k, long dflt) {
    auto it = a.opt.find(k);
    return it == a.opt.end() ? dflt : std::atol(it->second.c_str());
}

int cmd_train(const Args& a) {
    int epochs = (int)opt_l(a, "--epochs", 4);
    double lr = opt_d(a, "--lr", 4e-3), wd = opt_d(a, "--wd", 3e-4);
    int bs = (int)opt_l(a, "--bs", 16384);
    uint64_t seed = (uint64_t)opt_l(a, "--seed", 42);
    double distill = opt_d(a, "--distill", 0.0);
    bool use_sgd = a.opt.count("--opt") && a.opt.at("--opt") == "sgd";
    int prof_bits = -1, prof_stream = -1;
    if (a.opt.count("--profile")) {
        std::sscanf(a.opt.at("--profile").c_str(), "%d,%d", &prof_bits,
                    &prof_stream);
    }
    std::vector<double> w(kParams, 0.0);
    if (a.opt.count("--init") &&
        !load_model(a.opt.at("--init").c_str(), w)) {
        std::fprintf(stderr, "cannot load init\n");
        return 1;
    }
    std::vector<float> teacher;
    if (distill > 0) {
        FILE* f = std::fopen(a.opt.at("--teacher-delta").c_str(), "rb");
        if (!f) { std::fprintf(stderr, "cannot load teacher delta\n"); return 1; }
        float v;
        while (std::fread(&v, 4, 1, f) == 1) teacher.push_back(v);
        std::fclose(f);
        std::fprintf(stderr, "teacher deltas %zu\n", teacher.size());
    }
    // Row counts per file (for teacher alignment + schedule).
    std::vector<size_t> counts;
    size_t total = 0;
    for (auto& path : a.pos) {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) { std::fprintf(stderr, "cannot open %s\n", path.c_str()); return 1; }
        std::fseek(f, 0, SEEK_END);
        size_t n = (size_t)std::ftell(f) / sizeof(Row);
        std::fclose(f);
        counts.push_back(n);
        total += n;
    }
    if (distill > 0 && teacher.size() != total) {
        std::fprintf(stderr, "teacher delta count %zu != rows %zu\n",
                     teacher.size(), total);
        return 1;
    }
    std::vector<double> m_adam(kParams, 0.0), v_adam(kParams, 0.0);
    std::vector<double> grad(kParams, 0.0);
    long step = 0;
    long total_steps = std::max(10L, (long)(epochs * (total / (size_t)bs)));
    const size_t chunk = 262144;
    std::vector<Row> block(chunk);
    std::vector<size_t> order;
    std::mt19937_64 rng(seed);
    for (int ep = 0; ep < epochs; ++ep) {
        double tot = 0;
        size_t cnt = 0;
        // Blocks: (file, start) shuffled; rows shuffled inside.
        struct Block { size_t file, start; };
        std::vector<Block> blocks;
        for (size_t fi = 0; fi < a.pos.size(); ++fi)
            for (size_t st = 0; st < counts[fi]; st += chunk)
                blocks.push_back({fi, st});
        std::shuffle(blocks.begin(), blocks.end(),
                     std::mt19937_64(seed * 100 + ep));
        std::vector<FILE*> files;
        for (auto& path : a.pos) files.push_back(std::fopen(path.c_str(), "rb"));
        size_t teacher_base = 0;
        std::vector<size_t> file_base(a.pos.size());
        for (size_t fi = 0; fi < a.pos.size(); ++fi) {
            file_base[fi] = teacher_base;
            teacher_base += counts[fi];
        }
        for (auto& bl : blocks) {
            size_t want = std::min(chunk, counts[bl.file] - bl.start);
            std::fseek(files[bl.file], (long)(bl.start * sizeof(Row)), SEEK_SET);
            size_t got = std::fread(block.data(), sizeof(Row), want,
                                    files[bl.file]);
            order.resize(got);
            for (size_t i = 0; i < got; ++i) order[i] = i;
            std::shuffle(order.begin(), order.end(),
                         std::mt19937_64(seed * 1000 + ep * 131 + bl.start));
            for (size_t s = 0; s < got; s += (size_t)bs) {
                size_t e = std::min(got, s + (size_t)bs);
                std::fill(grad.begin(), grad.end(), 0.0);
                size_t used = 0;
                for (size_t oi = s; oi < e; ++oi) {
                    const Row& r = block[order[oi]];
                    if (prof_bits >= 0) {
                        int bits = r.feat[25] > 26 ? 1 : 0;
                        int stream = r.feat[24] > 0 ? 1 : 0;
                        if (bits != prof_bits || stream != prof_stream)
                            continue;
                    }
                    int idx[1 + kFeat + kNPairs];
                    int ni = row_indices(r, idx);
                    double delta = 0;
                    for (int k = 0; k < ni; ++k) delta += w[idx[k]];
                    double p = r.p / 32768.0;
                    double logit = std::log(p / (1.0 - p)) + delta;
                    double prob = sigmoid(logit);
                    double g = prob - r.bit;
                    if (distill > 0) {
                        double td = teacher[file_base[bl.file] + bl.start +
                                            order[oi]];
                        double tprob = sigmoid(std::log(p / (1.0 - p)) + td);
                        g += distill * (prob - tprob);
                    }
                    for (int k = 0; k < ni; ++k) grad[idx[k]] += g;
                    tot += -(r.bit ? std::log(prob) : std::log(1.0 - prob));
                    ++cnt;
                    ++used;
                }
                if (!used) continue;
                ++step;
                double frac = std::min(1.0, (double)step / total_steps);
                double lr_now = lr * (0.05 + 0.95 * 0.5 *
                                      (1.0 + std::cos(3.14159265358979 * frac)));
                double bc1 = 1.0 - std::pow(0.9, (double)step);
                double bc2 = 1.0 - std::pow(0.999, (double)step);
                for (int i = 0; i < kParams; ++i) {
                    double g = grad[i] / used + wd * w[i];
                    if (use_sgd) {
                        // Momentum SGD: Adam over-steps rare bins
                        // (per-entry normalization on sparse grads).
                        m_adam[i] = 0.9 * m_adam[i] + g;
                        w[i] -= lr_now * m_adam[i];
                    } else {
                        m_adam[i] = 0.9 * m_adam[i] + 0.1 * g;
                        v_adam[i] = 0.999 * v_adam[i] + 0.001 * g * g;
                        w[i] -= lr_now * (m_adam[i] / bc1) /
                                (std::sqrt(v_adam[i] / bc2) + 1e-8);
                    }
                }
            }
        }
        for (FILE* f : files) std::fclose(f);
        std::fprintf(stderr, "  lut ep%d loss/row %.5f cnt=%zu\n", ep,
                     tot / cnt / std::log(2.0), cnt);
    }
    if (a.opt.count("--out") &&
        !save_model(a.opt.at("--out").c_str(), w)) {
        std::fprintf(stderr, "cannot save model\n");
        return 1;
    }
    return 0;
}

int cmd_eval(const Args& a) {
    std::vector<double> w;
    if (!load_model(a.opt.at("--model").c_str(), w)) {
        std::fprintf(stderr, "cannot load model\n");
        return 1;
    }
    if (a.opt.count("--int8")) {
        // Entries are ~0.003 std; 1/64 steps destroy the sum of
        // 92 entries. Default scale 1/1024 (int8 range +-0.125
        // covers trained entries), --int8-step overrides.
        double step = opt_d(a, "--int8-step", 1.0 / 1024.0);
        for (double& v : w) {
            double q = std::max(-127.0, std::min(127.0, std::round(v / step)));
            v = q * step;
        }
    }
    struct LeafInfo { std::string track, split; double current, enh; long n; };
    std::unordered_map<int32_t, LeafInfo> leaves;
    FILE* lf = std::fopen(a.opt.at("--leaves").c_str(), "r");
    if (!lf) { std::fprintf(stderr, "cannot open leaves\n"); return 1; }
    char line[1024];
    if (!std::fgets(line, sizeof line, lf)) return 1;
    while (std::fgets(line, sizeof line, lf)) {
        // leaf_id,track,split,stream,n,other,plain,enh,current
        char* save = nullptr;
        char* tok = strtok_r(line, ",", &save);
        if (!tok) continue;
        int32_t id = std::atoi(tok);
        LeafInfo info;
        info.track = strtok_r(nullptr, ",", &save);
        info.split = strtok_r(nullptr, ",", &save);
        strtok_r(nullptr, ",", &save);  // stream
        info.n = std::atol(strtok_r(nullptr, ",", &save));
        strtok_r(nullptr, ",", &save);  // other
        strtok_r(nullptr, ",", &save);  // plain
        info.enh = std::atof(strtok_r(nullptr, ",", &save));
        info.current = std::atof(strtok_r(nullptr, ",", &save));
        leaves[id] = info;
    }
    std::fclose(lf);
    std::unordered_map<int32_t, double> ce;
    const size_t chunk = 262144;
    std::vector<Row> block(chunk);
    for (auto& path : a.pos) {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) { std::fprintf(stderr, "cannot open %s\n", path.c_str()); return 1; }
        size_t got;
        while ((got = std::fread(block.data(), sizeof(Row), chunk, f)) > 0) {
            for (size_t i = 0; i < got; ++i) {
                const Row& r = block[i];
                int idx[1 + kFeat + kNPairs];
                int ni = row_indices(r, idx);
                double delta = 0;
                for (int k = 0; k < ni; ++k) delta += w[idx[k]];
                double p = r.p / 32768.0;
                double prob = sigmoid(std::log(p / (1.0 - p)) + delta);
                ce[r.leaf] += -(r.bit ? std::log(prob)
                                      : std::log(1.0 - prob)) /
                              std::log(2.0);
            }
        }
        std::fclose(f);
    }
    double cur = 0, adm = 0, enh = 0;
    long res = 0;
    std::map<std::string, std::pair<double, double>> per_track;
    for (auto& [id, c] : ce) {
        auto it = leaves.find(id);
        if (it == leaves.end()) {
            std::fprintf(stderr, "leaf %d not in leaves.csv\n", id);
            return 1;
        }
        double a_bits = std::min(it->second.current, 28.0 + c);
        cur += it->second.current;
        adm += a_bits;
        enh += it->second.enh;
        res += it->second.n;
        auto& t = per_track[it->second.track];
        t.first += it->second.current;
        t.second += a_bits;
    }
    int wins = 0;
    for (auto& [name, t] : per_track) {
        if (t.second < t.first - 0.5) ++wins;
        std::printf("track %s %+.4f%%\n", name.c_str(),
                    (t.second / t.first - 1.0) * 100.0);
    }
    std::printf("RESULT lut eval: %+.4f%% wins %d/%zu leaves %zu res %ld "
                "bpr %.4f enh %+.4f%% params %d macs/row 0\n",
                (adm / cur - 1.0) * 100.0, wins, per_track.size(), ce.size(),
                res, cur / res, (enh / cur - 1.0) * 100.0, kParams);
    return 0;
}
}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: %s train|eval ...\n", argv[0]);
        return 2;
    }
    Args a = parse(argc, argv, 2);
    if (std::string(argv[1]) == "train") return cmd_train(a);
    if (std::string(argv[1]) == "eval") return cmd_eval(a);
    std::fprintf(stderr, "unknown command %s\n", argv[1]);
    return 2;
}
