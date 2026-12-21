// Fast MLP correction trainer (docs/NEURAL.md wave-6 round).
// Same model/loss/rows as tools/ai_distill_train.py
// mlp mode: 64 int8 features /32, logit delta on shipped p, BCE,
// AdamW + OneCycle, chunk-shuffled rows, zero-init head.
// Training GELU uses x*sigmoid(1.702x) (inference GELU is the
// exact LUT in the integer export; mismatch is training-only).
// Weights init: PyTorch Linear default bound 1/sqrt(fan_in).
// Output: binary weights (magic FLSMLPW1: int32 hidden, depth;
// per layer int32 in,out, float W[out*in], b[out]) for raw and
// EMA models, plus per-epoch checkpoints. Convert with
// tools/ai_mlp_weights_to_pt.py for tools/ai_mlp_int_export.py.
// Build: g++ -O3 -march=native -ffast-math -fopenmp -std=c++20
//   tools/ai_mlp_train_fast.cpp -o /tmp/ai_mlp_train_fast
#include <algorithm>
#include <chrono>
#include <numeric>
#ifdef _OPENMP
#include <omp.h>
#endif
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

struct Row {
    int8_t feat[64];
    uint16_t p;
    uint8_t bit, pad;
    int32_t leaf;
};
static_assert(sizeof(Row) == 72);

struct Layer {
    int in, out;
    std::vector<float> w, b;      // w[out*in]
    std::vector<float> gw, gb;
    std::vector<float> mw, vw, mb, vb;  // Adam moments
    std::vector<float> ew, eb;    // EMA (decay --ema)
    std::vector<float> ew2, eb2;  // EMA decay 0.998
    std::vector<float> ew3, eb3;  // EMA decay 0.9995
};

// LUT GELU (x*sigmoid(1.702x)) + derivative over [-8,8] step
// 1/256 with linear interpolation; sigmoid LUT over [-16,16];
// logit0 LUT by Q15 p. Removes ~130 exp/row (the bottleneck).
static float gelu_lut[4097], gelu_d_lut[4097], sig_lut[8193];
static float logit0_lut[32768];
static bool init_luts() {
    for (int i = 0; i <= 4096; ++i) {
        float x = -8.0f + i / 256.0f;
        float sg = 1.0f / (1.0f + std::exp(-1.702f * x));
        gelu_lut[i] = x * sg;
        gelu_d_lut[i] = sg + x * 1.702f * sg * (1.0f - sg);
    }
    for (int i = 0; i <= 8192; ++i) {
        float x = -16.0f + i / 256.0f;
        sig_lut[i] = 1.0f / (1.0f + std::exp(-x));
    }
    for (int p = 1; p < 32768; ++p) {
        float pf = p / 32768.0f;
        logit0_lut[p] = std::log(pf / (1.0f - pf));
    }
    return true;
}
static const bool luts_once = init_luts();
static inline float lut_interp(const float* lut, float x, float lo,
                               int n) {
    float t = (x - lo) * 256.0f;
    if (t <= 0) return lut[0];
    if (t >= n) return lut[n];
    int i = (int)t;
    float fr = t - i;
    return lut[i] + fr * (lut[i + 1] - lut[i]);
}
static inline float gelu(float x) {
    return lut_interp(gelu_lut, x, -8.0f, 4096);
}
static inline float gelu_d(float x) {
    return lut_interp(gelu_d_lut, x, -8.0f, 4096);
}
static inline float sigmoid_fast(float x) {
    return lut_interp(sig_lut, x, -16.0f, 8192);
}

int main(int argc, char** argv) {
    int hidden = 32, depth = 2, epochs = 8, bs = 16384;
    int seed = 42, start_epoch = 0;
    double lr = 2.8e-3, wd = 1e-4, ema_decay = 0.999;
    std::string files_arg, out, init, init_ema;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() { return std::string(argv[++i]); };
        if (a == "--hidden") hidden = std::stoi(next());
        else if (a == "--depth") depth = std::stoi(next());
        else if (a == "--epochs") epochs = std::stoi(next());
        else if (a == "--bs") bs = std::stoi(next());
        else if (a == "--seed") seed = std::stoi(next());
        else if (a == "--start-epoch") start_epoch = std::stoi(next());
        else if (a == "--lr") lr = std::stod(next());
        else if (a == "--wd") wd = std::stod(next());
        else if (a == "--ema") ema_decay = std::stod(next());
        else if (a == "--files") files_arg = next();
        else if (a == "--out") out = next();
        else if (a == "--init") init = next();
        else if (a == "--init-ema") init_ema = next();
        else { std::fprintf(stderr, "bad arg %s\n", a.c_str()); return 2; }
    }
    if (files_arg.empty() || out.empty()) {
        std::fprintf(stderr, "need --files and --out\n");
        return 2;
    }
    // Load row files (mmap).
    struct Rows { const Row* data; size_t n; };
    std::vector<Rows> row_files;
    size_t total = 0;
    for (size_t pos = 0;;) {
        size_t comma = files_arg.find(',', pos);
        std::string path = files_arg.substr(
            pos, comma == std::string::npos ? comma : comma - pos);
        int fd = open(path.c_str(), O_RDONLY);
        if (fd < 0) { std::perror(path.c_str()); return 1; }
        struct stat st;
        fstat(fd, &st);
        const Row* d = (const Row*)mmap(nullptr, st.st_size,
                                        PROT_READ, MAP_PRIVATE, fd, 0);
        if (d == MAP_FAILED) { std::perror("mmap"); return 1; }
        madvise((void*)d, st.st_size, MADV_RANDOM);
        row_files.push_back({d, (size_t)st.st_size / sizeof(Row)});
        total += row_files.back().n;
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    // Model.
    std::vector<Layer> layers;
    {
        std::mt19937 rng(seed);
        int d = 64;
        for (int li = 0; li <= depth; ++li) {
            int o = li < depth ? hidden : 1;
            Layer L;
            L.in = d; L.out = o;
            L.w.resize((size_t)o * d);
            L.b.resize(o);
            float bound = 1.0f / std::sqrt((float)d);
            std::uniform_real_distribution<float> u(-bound, bound);
            for (auto& v : L.w) v = u(rng);
            for (auto& v : L.b) v = u(rng);
            if (li == depth) {
                std::fill(L.w.begin(), L.w.end(), 0.0f);
                std::fill(L.b.begin(), L.b.end(), 0.0f);
            }
            L.gw.assign(L.w.size(), 0); L.gb.assign(o, 0);
            L.mw.assign(L.w.size(), 0); L.vw.assign(L.w.size(), 0);
            L.mb.assign(o, 0); L.vb.assign(o, 0);
            L.ew = L.w; L.eb = L.b;
            L.ew2 = L.w; L.eb2 = L.b;
            L.ew3 = L.w; L.eb3 = L.b;
            layers.push_back(std::move(L));
            d = o;
        }
    }
    auto load_weights = [&](const std::string& path, int ema) {
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) { std::perror(path.c_str()); std::exit(1); }
        char magic[8];
        int32_t h, dep;
        if (std::fread(magic, 1, 8, f) != 8 ||
            std::memcmp(magic, "FLSMLPW1", 8) ||
            std::fread(&h, 4, 1, f) != 1 ||
            std::fread(&dep, 4, 1, f) != 1 || h != hidden ||
            dep != depth) {
            std::fprintf(stderr, "bad weights %s\n", path.c_str());
            std::exit(1);
        }
        for (auto& L : layers) {
            int32_t in, o;
            if (std::fread(&in, 4, 1, f) != 1 ||
                std::fread(&o, 4, 1, f) != 1 || in != L.in ||
                o != L.out) std::exit(1);
            auto& w = ema == 1 ? L.ew : ema == 2 ? L.ew2
                      : ema == 3 ? L.ew3 : L.w;
            auto& b = ema == 1 ? L.eb : ema == 2 ? L.eb2
                      : ema == 3 ? L.eb3 : L.b;
            if (std::fread(w.data(), 4, w.size(), f) != w.size() ||
                std::fread(b.data(), 4, b.size(), f) != b.size())
                std::exit(1);
        }
        std::fclose(f);
    };
    if (!init.empty()) {
        load_weights(init, 0);
        for (auto& L : layers) { L.ew = L.w; L.eb = L.b;
            L.ew2 = L.w; L.eb2 = L.b;
            L.ew3 = L.w; L.eb3 = L.b; }
    }
    if (!init_ema.empty()) {
        load_weights(init_ema, 1);
        load_weights(init_ema, 2);
        load_weights(init_ema, 3);
    }
    auto save_weights = [&](const std::string& path, int ema) {
        FILE* f = std::fopen(path.c_str(), "wb");
        if (!f) { std::perror(path.c_str()); std::exit(1); }
        std::fwrite("FLSMLPW1", 1, 8, f);
        int32_t h = hidden, dep = depth;
        std::fwrite(&h, 4, 1, f);
        std::fwrite(&dep, 4, 1, f);
        for (auto& L : layers) {
            int32_t in = L.in, o = L.out;
            std::fwrite(&in, 4, 1, f);
            std::fwrite(&o, 4, 1, f);
            const auto& w = ema == 1 ? L.ew : ema == 2 ? L.ew2
                            : ema == 3 ? L.ew3 : L.w;
            const auto& b = ema == 1 ? L.eb : ema == 2 ? L.eb2
                            : ema == 3 ? L.eb3 : L.b;
            std::fwrite(w.data(), 4, w.size(), f);
            std::fwrite(b.data(), 4, b.size(), f);
        }
        std::fclose(f);
    };
    long macs = 0;
    for (auto& L : layers) macs += (long)L.in * L.out;
    std::printf("train rows %zu h%d depth%d ep%d lr%g wd%g bs%d "
                "seed%d ema%g macs %ld\n",
                total, hidden, depth, epochs, lr, wd, bs, seed,
                ema_decay, macs);
    std::fflush(stdout);
    // OneCycle (PyTorch defaults: pct_start 0.3, div 25,
    // final_div 1e4, cosine anneal).
    long steps_total = std::max(10L, (long)(epochs * (double)total / bs));
    auto lr_at = [&](long step) {
        double pct = 0.3;
        double max_lr = lr, init_lr = lr / 25.0;
        double final_lr = init_lr / 1e4;
        double s = (double)step / steps_total;
        if (s < pct) {
            double t = s / pct;
            return final_lr + (max_lr - final_lr) * 0.5 *
                       (1 - std::cos(M_PI * t)) * 0 + init_lr +
                   (max_lr - init_lr) * 0.5 * (1 - std::cos(M_PI * t));
        }
        double t = (s - pct) / (1 - pct);
        return final_lr + (max_lr - final_lr) * 0.5 *
                   (1 + std::cos(M_PI * t));
    };
    long step = (long)(start_epoch * (double)total / bs);
    std::vector<std::vector<float>> wT(layers.size());
    for (size_t li = 0; li < layers.size(); ++li)
        wT[li].resize(layers[li].w.size());
    auto refresh_wT = [&]() {
        for (size_t li = 0; li < layers.size(); ++li) {
            Layer& L = layers[li];
            for (int o = 0; o < L.out; ++o)
                for (int i = 0; i < L.in; ++i)
                    wT[li][(size_t)i * L.out + o] =
                        L.w[(size_t)o * L.in + i];
        }
    };
    const size_t chunk = 262144;
    std::vector<uint32_t> perm(chunk);
    // Per-thread gradient buffers.
    int nthreads = 1;
#pragma omp parallel
    {
#pragma omp single
        nthreads =
#ifdef _OPENMP
            omp_get_num_threads();
#else
            1;
#endif
    }
    struct GradBuf {
        std::vector<std::vector<float>> gw, gb;
    };
    std::vector<GradBuf> gbufs(nthreads);
    for (auto& g : gbufs)
        for (auto& L : layers) {
            g.gw.emplace_back(L.w.size());  // transposed [in*out]
            g.gb.emplace_back(L.out);
        }
    for (int ep = start_epoch; ep < epochs; ++ep) {
        double tot_loss = 0;
        long cnt = 0;
        auto t0 = std::chrono::steady_clock::now();
        struct Block { int fi; size_t st; };
        std::vector<Block> blocks;
        for (int fi = 0; fi < (int)row_files.size(); ++fi)
            for (size_t st = 0; st < row_files[fi].n; st += chunk)
                blocks.push_back({fi, st});
        std::mt19937 brng(seed * 100 + ep);
        std::shuffle(blocks.begin(), blocks.end(), brng);
        for (size_t bi = 0; bi < blocks.size(); ++bi) {
            const Rows& rf = row_files[blocks[bi].fi];
            size_t st = blocks[bi].st;
            size_t bn = std::min(chunk, rf.n - st);
            std::iota(perm.begin(), perm.begin() + bn, 0u);
            std::mt19937 prng(seed * 1000003 + ep * 1315423911u +
                              (unsigned)bi);
            std::shuffle(perm.begin(), perm.begin() + bn, prng);
            for (size_t s = 0; s < bn; s += bs) {
                size_t nb = std::min((size_t)bs, bn - s);
                for (auto& g : gbufs)
                    for (size_t li = 0; li < layers.size(); ++li) {
                        std::fill(g.gw[li].begin(), g.gw[li].end(), 0);
                        std::fill(g.gb[li].begin(), g.gb[li].end(), 0);
                    }
                refresh_wT();
                double batch_loss = 0;
#pragma omp parallel reduction(+ : batch_loss)
                {
                    int tid =
#ifdef _OPENMP
                        omp_get_thread_num();
#else
                        0;
#endif
                    GradBuf& g = gbufs[tid];
                    // Activations: a[0]=input(64), pre/post per layer.
                    float x[64];
                    float pre[3][256], post[3][256];
                    float dpre[3][256];
#pragma omp for schedule(static)
                    for (size_t r = 0; r < nb; ++r) {
                        const Row& row = rf.data[st + perm[s + r]];
                        for (int i = 0; i < 64; ++i)
                            x[i] = row.feat[i] * (1.0f / 32.0f);
                        const float* in = x;
                        int in_n = 64;
                        for (size_t li = 0; li < layers.size(); ++li) {
                            Layer& L = layers[li];
                            float* pr = pre[li];
                            for (int o = 0; o < L.out; ++o) pr[o] = L.b[o];
                            const float* wt = wT[li].data();
                            for (int i = 0; i < in_n; ++i) {
                                float xi = in[i];
                                const float* wr = wt + (size_t)i * L.out;
                                for (int o = 0; o < L.out; ++o)
                                    pr[o] += xi * wr[o];
                            }
                            for (int o = 0; o < L.out; ++o)
                                post[li][o] =
                                    li + 1 < layers.size() ? gelu(pr[o])
                                                           : pr[o];
                            in = post[li];
                            in_n = L.out;
                        }
                        float logit = logit0_lut[row.p] +
                                      post[layers.size() - 1][0];
                        float y = row.bit;
                        float sp = std::log1p(std::exp(-std::fabs(logit))) +
                                   std::max(logit, 0.0f);
                        batch_loss += sp - logit * y;
                        float dlogit = (sigmoid_fast(logit) - y) / nb;
                        // Backward.
                        float dout[256];
                        dout[0] = dlogit;
                        for (int li = (int)layers.size() - 1; li >= 0;
                             --li) {
                            Layer& L = layers[li];
                            const float* lin =
                                li == 0 ? x : post[li - 1];
                            for (int o = 0; o < L.out; ++o) {
                                float d = dout[o];
                                if (li + 1 < (int)layers.size())
                                    d *= gelu_d(pre[li][o]);
                                dpre[li][o] = d;
                                g.gb[li][o] += d;
                            }
                            {
                                float* gw = g.gw[li].data();
                                const float* wt = wT[li].data();
                                for (int i = 0; i < L.in; ++i) {
                                    float li_v = lin[i];
                                    float* gr = gw + (size_t)i * L.out;
                                    const float* wr =
                                        wt + (size_t)i * L.out;
                                    float acc = 0;
                                    for (int o = 0; o < L.out; ++o) {
                                        gr[o] += li_v * dpre[li][o];
                                        acc += wr[o] * dpre[li][o];
                                    }
                                    if (li > 0) dout[i] = acc;
                                }
                            }
                        }
                    }
                }
                // Reduce grads + AdamW step.
                double cur_lr = lr_at(step);
                ++step;
                double bc1 = 1 - std::pow(0.9, (double)step);
                double bc2 = 1 - std::pow(0.999, (double)step);
                for (size_t li = 0; li < layers.size(); ++li) {
                    Layer& L = layers[li];
                    for (int t = 1; t < nthreads; ++t) {
                        for (size_t i = 0; i < L.w.size(); ++i)
                            gbufs[0].gw[li][i] += gbufs[t].gw[li][i];
                        for (int o = 0; o < L.out; ++o)
                            gbufs[0].gb[li][o] += gbufs[t].gb[li][o];
                    }
                    {
                        std::vector<float> tmp(L.w.size());
                        for (int o = 0; o < L.out; ++o)
                            for (int i = 0; i < L.in; ++i)
                                tmp[(size_t)o * L.in + i] =
                                    gbufs[0].gw[li][(size_t)i * L.out + o];
                        gbufs[0].gw[li] = tmp;
                    }
                    auto adam = [&](std::vector<float>& par,
                                    std::vector<float>& grad,
                                    std::vector<float>& m,
                                    std::vector<float>& v,
                                    std::vector<float>& ema,
                                    std::vector<float>& ema2,
                                    std::vector<float>& ema3) {
                        for (size_t i = 0; i < par.size(); ++i) {
                            float gr = grad[i];
                            m[i] = 0.9f * m[i] + 0.1f * gr;
                            v[i] = 0.999f * v[i] + 0.001f * gr * gr;
                            float mh = m[i] / (float)bc1;
                            float vh = v[i] / (float)bc2;
                            par[i] -= (float)(cur_lr * wd) * par[i];
                            par[i] -= (float)cur_lr * mh /
                                      (std::sqrt(vh) + 1e-8f);
                            if (ema_decay > 0) {
                                ema[i] = (float)ema_decay * ema[i] +
                                         (1 - (float)ema_decay) * par[i];
                                ema2[i] = 0.998f * ema2[i] +
                                          0.002f * par[i];
                                ema3[i] = 0.9995f * ema3[i] +
                                          0.0005f * par[i];
                            }
                        }
                    };
                    adam(L.w, gbufs[0].gw[li], L.mw, L.vw, L.ew, L.ew2, L.ew3);
                    adam(L.b, gbufs[0].gb[li], L.mb, L.vb, L.eb, L.eb2, L.eb3);
                }
                tot_loss += batch_loss;
                cnt += nb;
            }
        }
        double secs = std::chrono::duration<double>(
                          std::chrono::steady_clock::now() - t0)
                          .count();
        std::printf("ep%d loss/row %.5f cnt=%ld %.0fs\n", ep,
                    tot_loss / cnt / std::log(2.0), cnt, secs);
        std::fflush(stdout);
        save_weights(out + ".ep" + std::to_string(ep) + ".bin", 0);
        if (ema_decay > 0) {
            save_weights(out + ".ema.ep" + std::to_string(ep) + ".bin",
                         1);
            save_weights(out + ".ema2.ep" + std::to_string(ep) +
                             ".bin",
                         2);
            save_weights(out + ".ema3.ep" + std::to_string(ep) +
                             ".bin",
                         3);
        }
    }
    save_weights(out, 0);
    if (ema_decay > 0) {
        std::string e = out;
        size_t p = e.rfind(".bin");
        if (p != std::string::npos) e = e.substr(0, p) + "_ema.bin";
        else e += "_ema.bin";
        save_weights(e, 1);
    }
    std::printf("DONE %s\n", out.c_str());
    return 0;
}
