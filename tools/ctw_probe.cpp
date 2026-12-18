// B10 context-tree weighting (CTW) over bitplane states probe.
//
// Question: does context-tree weighting -- Bayesian averaging over
// all prunings of a context tree, instead of committing to one
// context depth / one state partition -- buy compression on top of
// the shipped enhanced(+cross) bitplane probability, measured
// held-out with per-leaf exact admission, and does an integerized
// version keep the gain? Original clean-room implementation of the
// published CTW idea (Willems/Shtarkov/Tjalkens); no third-party
// code. Three families, all final-stage on the shipped probability
// p_final (rows from the adapter_probe cache: exact shipped
// mode-1/mode-2 probabilities in coding order, effort-5 dumps,
// 3 s crops, extra3+extra4, frozen performer split):
//
//  H  Online history CTW. Per stream key, a binary context tree
//     over previous coded bits (spatial lags within a plane, or
//     previous bits of the same context subsequence). Each node is
//     a KT estimator (alpha); node weight ratio
//     R = (1-beta)*Pw_children / (beta*Pe_node) is maintained in
//     log2 domain, updated by log2(pw_child(bit)/pe_node(bit)) --
//     the exact CTW recursion (float version evaluates the log
//     increments and sigmoid through Q15 / 1/64-step LUTs; the
//     selftest mode verifies it against the brute-force weighted
//     marginal likelihood). Prediction mixes bottom-up:
//     pw = (pe + R*pw_child)/(1+R). Optional count cap with
//     halving (forgetting variant; cap >= leaf rows = exact KT).
//     Final probability blends p_final with pw by weight w.
//  S/T Online state-tree CTW. Multiway tree over decoder-causal
//     state features (S: plane>sig>local-max>prob-bucket>
//     prev/next-sig; T: plane>prob-bucket>sig>local-max>
//     prev/next-sig), KT node estimators, same weighting
//     recursion (multiway generalisation), blended by w.
//  O  Offline state-tree CTW. Each node expert is p_final with a
//     logit delta (int8, 1/64 steps, as shipped tables) fitted on
//     the train split only (penalised ML from per-node probability
//     histograms); node marginal likelihood by BIC approximation;
//     CTW recursion over train marginal likelihoods gives static
//     per-node mixture weights a_node (probability of the deeper
//     model). Prediction mixes expert probabilities bottom-up.
//     Deepest-only experts (key 2/3) are the no-weighting control.
//
// Integerized variants (intflag=1): H/S/T use Q23 node
// probabilities (incremental KT update with a Q24 reciprocal
// table; Q15 node probabilities freeze once counts grow because
// the update truncates to zero -- measured, hence Q23), Q12 log2
// weight ratios, Q15 sigmoid LUT for mixture weights, integer
// mixture, Q15 output; O uses int8 deltas, exact integer
// odds scaling (LUT), Q15 mixture weights, integer mixture. No
// floating point in the integer prediction path (CE accounting
// only). This is the form that could enter the normative decoder.
//
// Protocol: per-leaf exact admission min(current, 28 + variant CE)
// vs current min(other, 27+plain, 27+enhanced, 27+cross) from the
// cache LeafRec (Rice/partitioned exact, arithmetic ideal bits,
// bitplane only >= 256 residuals); variant charged +1 header bit
// per leaf (mode-3 signalling would make it free; charged anyway).
// Hyperparameters are screened on the train split; held-out is
// evaluated for finalists. Pre-committed integration gate: >=
// 0.25% held-out admitted gain with a majority of tracks winning
// (the standing entropy-model gate in docs/NEURAL.md). This probe
// is tools/docs only; integration would be a separate change.
//
// Usage:
//   ctw_probe eval <cachedir> <split> <stride> <threads> <spec>...
//   spec = type:key:depth:alpha_q20:beta_logR0_milli:cap:w_num:w_den:int[:blend]
 //     blend 0 = probability blend (default), 1 = logit blend
 //     type C composite: key 0 = H0+S, 1 = H1+S, 2 = H0+H1, each
 //       component blended at w/2 (probability blend only)
//     H keys: 0 spatial/plane, 1 subseq plane*cidx, 2 spatial
//       plane*sig, 3 subseq plane*sig, 4 subseq plane*prob16,
//       5 subseq plane*localmax, 6 spatial single stream,
//       7 subseq cidx, 8 spatial plane*localmax
//     S/T key ignored; depth = tree levels used (1..5)
//     O keys: 0 S-tree CTW, 1 T-tree CTW, 2 S deepest-only,
//       3 T deepest-only; cap field = delta shrink penalty,
//       alpha field unused
//     alpha_q20: KT alpha * 20 (10 = 0.5, 1 = 0.05)
//     beta_logR0_milli: log2((1-beta)/beta) * 1000 (0 = beta 0.5)
// Build: g++ -O3 -fopenmp -std=c++20 -Wall -Wextra -I core/include
//          tools/ctw_probe.cpp -o /tmp/ctw_probe
#include "flitzsound/correction_table.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace detail = flitzsound::detail;
namespace {

// ---------- cache records (adapter_probe format) ----------
struct Row {
    uint16_t p;
    uint16_t leaf;
    uint8_t bit;
    uint8_t plane;
    uint8_t sigpack;  // sig | prev<<1 | next<<2 | stream<<3
    uint8_t lm;
};
struct LeafRec {
    double other, plain_i, corr_i, enh_i, cross_i;
    uint32_t n;
    uint32_t frame;
    uint32_t seg_off;
    uint8_t stream;
    uint8_t pad[3];
    double baseline() const {
        if (n < 256) return other;
        return std::min({other, 27.0 + plain_i, 27.0 + enh_i,
                         27.0 + cross_i});
    }
};
struct Track {
    std::string name, performer, split;
    std::vector<LeafRec> leaves;
    std::vector<Row> rows;
    uint64_t residuals = 0;
    double baseline_bits = 0;
};

std::vector<Track> load_meta(const std::string& cachedir,
                             const std::string& split, int stride) {
    std::ifstream index(cachedir + "/index.tsv");
    std::vector<Track> all;
    std::string line;
    while (std::getline(index, line)) {
        size_t t1 = line.find('\t'), t2 = line.find('\t', t1 + 1);
        Track tc;
        tc.name = line.substr(0, t1);
        tc.split = line.substr(t1 + 1, t2 - t1 - 1);
        tc.performer = line.substr(t2 + 1);
        if (tc.split != split) continue;
        std::ifstream in(cachedir + "/" + tc.name + ".bin",
                         std::ios::binary);
        uint64_t nl = 0, nr = 0;
        in.read((char*)&nl, 8);
        in.read((char*)&nr, 8);
        tc.leaves.resize(nl);
        in.read((char*)tc.leaves.data(), nl * sizeof(LeafRec));
        for (auto& lf : tc.leaves) {
            tc.residuals += lf.n;
            tc.baseline_bits += lf.baseline();
        }
        all.push_back(std::move(tc));
    }
    std::sort(all.begin(), all.end(),
              [](const Track& a, const Track& b) { return a.name < b.name; });
    std::vector<Track> out;
    for (size_t i = 0; i < all.size(); ++i)
        if ((int)(i % (size_t)stride) == 0) out.push_back(std::move(all[i]));
    return out;
}
void load_rows(const std::string& cachedir, Track& tc) {
    std::ifstream in(cachedir + "/" + tc.name + ".bin", std::ios::binary);
    uint64_t nl = 0, nr = 0;
    in.read((char*)&nl, 8);
    in.read((char*)&nr, 8);
    in.seekg((std::streamoff)(nl * sizeof(LeafRec)), std::ios::cur);
    tc.rows.resize(nr);
    in.read((char*)tc.rows.data(), nr * sizeof(Row));
}

// ---------- LUTs ----------
float LOGCOST[32768][2];
float LOG2P[32768];       // log2(q/32768)
int32_t LOG2P_Q12[32768];
float SIGMOID_F[2048];    // a = 1/(1+2^(-i/64)), i in [-1024,1023]
uint16_t SIGMOID_Q15[2048];
uint16_t* ODDS_LUT = nullptr;
float LOGIT_F[32768];
int32_t LOGIT_Q12[32768];
float EXPIT_F[8192];      // logit in [-16,16), step 1/256, Q15 units
uint16_t EXPIT_Q15[8192];  // [p][dq+128] exact integer odds scale
std::map<int, std::vector<float>> INV_F;     // by alpha_q20
std::map<int, std::vector<int32_t>> INV_Q24;
constexpr int kInvMax = 1 << 20;

int odds_scale(int p, int delta_q) {
    if (delta_q == 0 || p == 0) return p;
    const uint64_t factor = detail::kCorrectionExpQ16[delta_q + 127];
    const uint64_t num = (uint64_t)p * factor;
    uint64_t out = (num * 32768) / (num + (uint64_t)(32768 - p) * 65536);
    return (int)std::max<uint64_t>(1, std::min<uint64_t>(32767, out));
}
void init_luts(const std::vector<int>& alphas, bool need_odds) {
    for (int p = 1; p < 32768; ++p) {
        LOGCOST[p][1] = (float)-std::log2(p / 32768.0);
        LOGCOST[p][0] = (float)-std::log2(1.0 - p / 32768.0);
        LOG2P[p] = (float)std::log2(p / 32768.0);
        LOG2P_Q12[p] = (int32_t)std::llround(4096.0 * std::log2(p / 32768.0));
    }
    LOGCOST[0][0] = LOGCOST[0][1] = 15.0f;
    for (int p = 1; p < 32768; ++p) {
        double l = std::log((double)p / (32768 - p));
        LOGIT_F[p] = (float)l;
        LOGIT_Q12[p] = (int32_t)std::llround(l * 4096.0);
    }
    LOGIT_F[0] = LOGIT_F[1];
    LOGIT_Q12[0] = LOGIT_Q12[1];
    for (int i = 0; i < 8192; ++i) {
        double l = (i - 4096) / 256.0;
        double q = 32768.0 / (1.0 + std::exp(-l));
        EXPIT_F[i] = (float)q;
        EXPIT_Q15[i] = (uint16_t)std::llround(q);
    }
    LOG2P[0] = -15.0f;
    LOG2P_Q12[0] = -15 * 4096;
    for (int i = 0; i < 2048; ++i) {
        double a = 1.0 / (1.0 + std::pow(2.0, -(i - 1024) / 64.0));
        SIGMOID_F[i] = (float)a;
        SIGMOID_Q15[i] = (uint16_t)std::llround(a * 32768.0);
    }
    if (need_odds) {
        ODDS_LUT = new uint16_t[32768 * 256];
        for (int p = 0; p < 32768; ++p)
            for (int dq = -127; dq <= 127; ++dq)
                ODDS_LUT[p * 256 + dq + 128] = (uint16_t)odds_scale(
                    std::max(1, p), dq);
    }
    for (int aq : alphas) {
        if (INV_F.count(aq)) continue;
        double alpha = aq / 20.0;
        auto& vf = INV_F[aq];
        auto& vi = INV_Q24[aq];
        vf.resize(kInvMax + 1);
        vi.resize(kInvMax + 1);
        for (int n = 0; n <= kInvMax; ++n) {
            double d = n + 1 + 2 * alpha;
            vf[n] = (float)(1.0 / d);
            vi[n] = (int32_t)std::llround(16777216.0 / d);
        }
    }
}
inline float sigmoid_f(float logR) {
    int i = (int)(logR * 64.0f) + 1024;
    i = std::max(0, std::min(2047, i));
    return SIGMOID_F[i];
}
inline float log2prob_f(float p, int bit) {
    int q = (int)(p * 32768.0f);
    q = std::max(1, std::min(32767, q));
    return bit ? LOG2P[q] : LOG2P[32768 - q];
}

inline double blend_f(int pf, float pw_q, float w, int mode) {
    if (mode == 0) return pf + w * (pw_q - pf);
    int qw = std::max(1, std::min(32767, (int)std::llround(pw_q)));
    float l = LOGIT_F[pf] + w * (LOGIT_F[qw] - LOGIT_F[pf]);
    int i = (int)(l * 256.0f) + 4096;
    i = std::max(0, std::min(8191, i));
    return EXPIT_F[i];
}
inline int32_t blend_i(int pf, int32_t pw_q, int w_num, int w_den,
                       int mode) {
    if (mode == 0) return pf + w_num * (pw_q - pf) / w_den;
    int qw = std::max(1, std::min(32767, pw_q));
    int32_t l = LOGIT_Q12[pf] +
                w_num * (LOGIT_Q12[qw] - LOGIT_Q12[pf]) / w_den;
    int i = (l >> 4) + 4096;
    i = std::max(0, std::min(8191, i));
    return EXPIT_Q15[i];
}

// ---------- variant spec ----------
struct Spec {
    std::string text;
    char type = 'H';
    int key = 0, depth = 6, alpha_q20 = 10, beta_milli = 0;
    int cap = 1 << 22, w_num = 1, w_den = 4, integer = 0, blend = 0;
    double alpha() const { return alpha_q20 / 20.0; }
    float logR0() const { return beta_milli / 1000.0f; }
    float w() const { return (float)w_num / (float)w_den; }
};
Spec parse_spec(const std::string& s) {
    Spec sp;
    sp.text = s;
    sp.type = s[0];
    int vals[8] = {};
    size_t pos = 2;
    for (int i = 0; i < 8; ++i) {
        size_t colon = s.find(':', pos);
        vals[i] = std::stoi(s.substr(pos, colon - pos));
        pos = colon == std::string::npos ? s.size() : colon + 1;
    }
    sp.key = vals[0]; sp.depth = vals[1]; sp.alpha_q20 = vals[2];
    sp.beta_milli = vals[3]; sp.cap = vals[4]; sp.w_num = vals[5];
    sp.w_den = vals[6]; sp.integer = vals[7];
    if (pos < s.size()) sp.blend = std::stoi(s.substr(pos));
    return sp;
}

// State-tree geometry: levels 0..5, branch factors per level.
constexpr int kBranchS[6] = {1, 24, 2, 8, 16, 4};
constexpr int kBranchT[6] = {1, 24, 16, 2, 8, 4};
constexpr int kLevelOff[6] = {0, 1, 25, 73, 457, 6601};
constexpr int kTreeNodes = 31177;
inline void state_path(int order, const Row& r, int path[6]) {
    int plane = r.plane, sig = r.sigpack & 1, prev = (r.sigpack >> 1) & 1,
        next = (r.sigpack >> 2) & 1, pb = r.p >> 11, lm = r.lm;
    int pn = prev * 2 + next;
    int id = 0;
    path[0] = 0;
    if (order == 0) {  // S
        id = plane;                 path[1] = kLevelOff[1] + id;
        id = id * 2 + sig;          path[2] = kLevelOff[2] + id;
        id = id * 8 + lm;           path[3] = kLevelOff[3] + id;
        id = id * 16 + pb;          path[4] = kLevelOff[4] + id;
        id = id * 4 + pn;           path[5] = kLevelOff[5] + id;
    } else {           // T
        id = plane;                 path[1] = kLevelOff[1] + id;
        id = id * 16 + pb;          path[2] = kLevelOff[2] + id;
        id = id * 2 + sig;          path[3] = kLevelOff[3] + id;
        id = id * 8 + lm;           path[4] = kLevelOff[4] + id;
        id = id * 4 + pn;           path[5] = kLevelOff[5] + id;
    }
}

// ---------- online CTW node state ----------
struct NodeF {
    float pe = 0.5f, logR = 0.0f;
    uint32_t c0 = 0, c1 = 0, epoch = 0;
};
struct NodeI {
    int32_t pe_q = 1 << 22, logR_q = 0;  // pe_q is Q23
    uint32_t c0 = 0, c1 = 0, epoch = 0;
};

// Offline expert model (per O variant).
struct OfflineModel {
    std::vector<int8_t> dq;      // per node
    std::vector<float> a;        // mixture weight of deeper model
    std::vector<uint16_t> a_q15;
    int order = 0, depth = 5;
    bool deepest_only = false;
};

// Per-node train histograms for offline fitting.
struct Hist {
    uint32_t n[64] = {};
    uint32_t ones[64] = {};
    uint64_t psum[64] = {};
};

OfflineModel fit_offline(const std::vector<Hist>& hist, const Spec& sp) {
    OfflineModel m;
    m.order = sp.key % 2;
    m.deepest_only = sp.key >= 2;
    m.depth = std::min(sp.depth, 5);
    m.dq.assign(kTreeNodes, 0);
    m.a.assign(kTreeNodes, 0.0f);
    m.a_q15.assign(kTreeNodes, 0);
    const double shrink = sp.cap;  // delta prior precision
    const double beta_logR0 = sp.beta_milli / 1000.0;  // log2((1-b)/b)
    std::vector<double> log_ml(kTreeNodes, 0.0), log_pw(kTreeNodes, 0.0);
    // Fit delta per node (penalised ML, Newton on histogram with
    // bucket mean probabilities), then BIC marginal likelihood.
    for (int node = 0; node < kTreeNodes; ++node) {
        const Hist& h = hist[node];
        uint64_t ntot = 0;
        for (int b = 0; b < 64; ++b) ntot += h.n[b];
        if (ntot == 0) continue;
        double delta = 0.0;
        for (int it = 0; it < 25; ++it) {
            double grad = -shrink * delta, hess = -shrink;
            for (int b = 0; b < 64; ++b) {
                if (!h.n[b]) continue;
                double pbar = (double)h.psum[b] / h.n[b] / 32768.0;
                pbar = std::max(1e-6, std::min(1 - 1e-6, pbar));
                double odds = pbar / (1 - pbar) * std::exp(delta);
                double q = odds / (1 + odds);
                grad += (double)h.ones[b] - q * h.n[b];
                hess -= q * (1 - q) * h.n[b];
            }
            double step = grad / hess;
            delta -= step;
            delta = std::max(-2.0, std::min(2.0, delta));
            if (std::abs(step) < 1e-10) break;
        }
        int dq = (int)std::llround(delta * 64.0);
        dq = std::max(-127, std::min(127, dq));
        m.dq[node] = (int8_t)dq;
        double d = dq / 64.0, ll = 0.0;
        for (int b = 0; b < 64; ++b) {
            if (!h.n[b]) continue;
            double pbar = (double)h.psum[b] / h.n[b] / 32768.0;
            pbar = std::max(1e-6, std::min(1 - 1e-6, pbar));
            double odds = pbar / (1 - pbar) * std::exp(d);
            double q = odds / (1 + odds);
            q = std::max(1e-12, std::min(1 - 1e-12, q));
            ll += h.ones[b] * std::log(q) +
                  (h.n[b] - h.ones[b]) * std::log(1 - q);
        }
        log_ml[node] = ll - 0.5 * std::log((double)std::max<uint64_t>(ntot, 1));
    }
    // CTW recursion bottom-up. Work in log2 domain:
    // logPw = logaddexp(log2(beta)+logML/ln2,
    //                   log2(1-beta)+sum logPw_children)
    const int* branch = m.order == 0 ? kBranchS : kBranchT;
    auto level_of = [](int node) {
        int l = 0;
        while (l < 5 && node >= kLevelOff[l + 1]) ++l;
        return l;
    };
    for (int node = kTreeNodes - 1; node >= 0; --node) {
        int l = level_of(node);
        double self = log_ml[node] / std::log(2.0);
        if (l >= m.depth || l == 5) {
            log_pw[node] = self;
            m.a[node] = 0.0f;
            continue;
        }
        int id = node - kLevelOff[l];
        int nb = branch[l + 1];
        double child_sum = 0.0;
        for (int c = 0; c < nb; ++c)
            child_sum += log_pw[kLevelOff[l + 1] + id * nb + c];
        // log2(beta) = -log2(1+2^logR0); log2(1-beta) = logR0+log2(beta)
        double log_beta = -std::log2(1.0 + std::pow(2.0, beta_logR0));
        double x = log_beta + self;
        double y = log_beta + beta_logR0 + child_sum;
        double mx = std::max(x, y);
        log_pw[node] = mx + std::log2(std::pow(2.0, x - mx) +
                                      std::pow(2.0, y - mx));
        double a = std::pow(2.0, y - log_pw[node]);
        m.a[node] = (float)std::max(0.0, std::min(1.0, a));
    }
    if (m.deepest_only)
        for (int node = 0; node < kTreeNodes; ++node)
            m.a[node] = level_of(node) < m.depth ? 1.0f : 0.0f;
    for (int node = 0; node < kTreeNodes; ++node)
        m.a_q15[node] = (uint16_t)std::llround(m.a[node] * 32768.0);
    return m;
}

// ---------- per-variant runtime ----------
struct Variant {
    Spec sp;
    std::vector<NodeF> nodes_f, nodes_f2;
    std::vector<NodeI> nodes_i, nodes_i2;
    int streams = 0, stride = 0;  // H geometry
    OfflineModel offline;         // O only
    // results (accumulated over tracks, guarded by caller)
    double admitted = 0, ce_var = 0, ce_base_rows = 0;
    int tracks_win = 0;
};

int h_streams(int key) {
    switch (key) {
        case 0: return 24;    // plane
        case 1: return 192;   // plane*cidx
        case 2: return 48;    // plane*sig
        case 3: return 48;
        case 4: return 384;   // plane*prob16
        case 5: return 192;   // plane*lm
        case 6: return 1;
        case 7: return 8;     // cidx
        case 8: return 192;   // plane*lm spatial
    }
    return 1;
}


// One online CTW step over path idx[0..D] (root first): returns the
// weighted probability of bit=1 (float, or Q15 for integer), then
// updates weight ratios, KT estimates and counts with the coded bit.
inline float ctw_step_f(std::vector<NodeF>& nodes, const int* idx, int D,
                        int bit, const Spec& sp, uint32_t epoch) {
    NodeF* nd[10];
    float pe[10] = {}, pw[10] = {};
    for (int d = 0; d <= D; ++d) {
        nd[d] = &nodes[idx[d]];
        if (nd[d]->epoch != epoch) {
            nd[d]->pe = 0.5f;
            nd[d]->logR = sp.logR0();
            nd[d]->c0 = nd[d]->c1 = 0;
            nd[d]->epoch = epoch;
        }
        pe[d] = nd[d]->pe;
    }
    pw[D] = pe[D];
    for (int d = D - 1; d >= 0; --d) {
        float a = sigmoid_f(nd[d]->logR);
        pw[d] = pe[d] + a * (pw[d + 1] - pe[d]);
    }
    const auto& inv = INV_F[sp.alpha_q20];
    for (int d = 0; d <= D; ++d) {
        if (d < D) {
            float inc = log2prob_f(pw[d + 1], bit) - log2prob_f(pe[d], bit);
            nd[d]->logR = std::max(-24.0f, std::min(24.0f, nd[d]->logR + inc));
        }
        uint32_t n = nd[d]->c0 + nd[d]->c1;
        nd[d]->pe += ((bit ? 1.0f : 0.0f) - pe[d]) *
                     inv[std::min<uint32_t>(n, kInvMax)];
        if (bit) ++nd[d]->c1; else ++nd[d]->c0;
        if ((int)(nd[d]->c0 + nd[d]->c1) > sp.cap) {
            nd[d]->c0 >>= 1;
            nd[d]->c1 >>= 1;
            double a = sp.alpha();
            nd[d]->pe = (float)((nd[d]->c1 + a) /
                                (nd[d]->c0 + nd[d]->c1 + 2 * a));
        }
    }
    return pw[0];
}
inline int32_t ctw_step_i(std::vector<NodeI>& nodes, const int* idx, int D,
                          int bit, const Spec& sp, uint32_t epoch) {
    NodeI* nd[10];
    int32_t pe[10] = {}, pw[10] = {};  // Q23
    for (int d = 0; d <= D; ++d) {
        nd[d] = &nodes[idx[d]];
        if (nd[d]->epoch != epoch) {
            nd[d]->pe_q = 1 << 22;
            nd[d]->logR_q = (int32_t)std::llround(sp.logR0() * 4096.0);
            nd[d]->c0 = nd[d]->c1 = 0;
            nd[d]->epoch = epoch;
        }
        pe[d] = nd[d]->pe_q;
    }
    pw[D] = pe[D];
    for (int d = D - 1; d >= 0; --d) {
        int si = (nd[d]->logR_q >> 6) + 1024;
        si = std::max(0, std::min(2047, si));
        int32_t a = SIGMOID_Q15[si];
        pw[d] = pe[d] + (int32_t)(((int64_t)a * (pw[d + 1] - pe[d])) >> 15);
    }
    const auto& inv = INV_Q24[sp.alpha_q20];
    for (int d = 0; d <= D; ++d) {
        if (d < D) {
            int qw = std::max(1, std::min(32767, pw[d + 1] >> 8));
            int qe = std::max(1, std::min(32767, pe[d] >> 8));
            int32_t inc = bit ? LOG2P_Q12[qw] - LOG2P_Q12[qe]
                              : LOG2P_Q12[32768 - qw] - LOG2P_Q12[32768 - qe];
            nd[d]->logR_q =
                std::max(-24 * 4096, std::min(24 * 4096, nd[d]->logR_q + inc));
        }
        uint32_t n = nd[d]->c0 + nd[d]->c1;
        int32_t target = bit ? (1 << 23) : 0;
        nd[d]->pe_q += (int32_t)(((int64_t)(target - pe[d]) *
                                  inv[std::min<uint32_t>(n, kInvMax)]) >> 24);
        nd[d]->pe_q = std::max(1, std::min((1 << 23) - 1, nd[d]->pe_q));
        if (bit) ++nd[d]->c1; else ++nd[d]->c0;
        if ((int)(nd[d]->c0 + nd[d]->c1) > sp.cap) {
            nd[d]->c0 >>= 1;
            nd[d]->c1 >>= 1;
            double a = sp.alpha();
            nd[d]->pe_q = (int32_t)std::llround(
                (nd[d]->c1 + a) * (1 << 23) /
                (nd[d]->c0 + nd[d]->c1 + 2 * a));
            nd[d]->pe_q = std::max(1, std::min((1 << 23) - 1, nd[d]->pe_q));
        }
    }
    return std::max(1, std::min(32767, pw[0] >> 8));
}

// Evaluate all variants on one track; returns per-variant admitted
// bits for this track and fills ce sums via arrays.
void eval_track(Track& tc, std::vector<Variant>& vars,
                std::vector<double>& track_admitted,
                std::vector<double>& track_ce,
                double& track_ce_base) {
    const int V = (int)vars.size();
    // Fresh node state per track (epoch restarts at 1 per leaf).
    for (auto& v : vars) {
        if (v.sp.type == 'O') continue;
        size_t nn = (v.sp.type == 'H' || v.sp.type == 'C')
                        ? (size_t)v.streams * v.stride
                        : (size_t)kTreeNodes;
        if (v.sp.integer) v.nodes_i.assign(nn, NodeI{});
        else v.nodes_f.assign(nn, NodeF{});
        if (v.sp.type == 'C') {
            size_t nn2 = v.sp.key == 2 ? (size_t)192 * v.stride
                                       : (size_t)kTreeNodes;
            if (v.sp.integer) v.nodes_i2.assign(nn2, NodeI{});
            else v.nodes_f2.assign(nn2, NodeF{});
        }
    }
    std::vector<double> leaf_ce(V, 0.0);
    track_admitted.assign(V, 0.0);
    track_ce.assign(V, 0.0);
    track_ce_base = 0.0;
    // Leaves without rows contribute baseline to every variant.
    std::vector<char> leaf_has_rows(tc.leaves.size(), 0);
    for (auto& r : tc.rows) leaf_has_rows[r.leaf] = 1;
    for (size_t li = 0; li < tc.leaves.size(); ++li)
        if (!leaf_has_rows[li])
            for (int vi = 0; vi < V; ++vi)
                track_admitted[vi] += tc.leaves[li].baseline();

    uint32_t epoch = 1;
    int cur_leaf = -1, cur_plane = -1;
    uint8_t hist_spatial = 0;
    uint8_t hist_sub_ctx[192] = {}, hist_sub_psig[48] = {},
            hist_sub_ppb[384] = {}, hist_sub_plm[192] = {},
            hist_sub_cidx[8] = {};
    auto flush_leaf = [&]() {
        if (cur_leaf < 0) return;
        double base = tc.leaves[cur_leaf].baseline();
        for (int vi = 0; vi < V; ++vi) {
            track_admitted[vi] += std::min(base, 28.0 + leaf_ce[vi]);
            track_ce[vi] += leaf_ce[vi];
            leaf_ce[vi] = 0.0;
        }
    };
    for (const Row& r : tc.rows) {
        if ((int)r.leaf != cur_leaf) {
            flush_leaf();
            cur_leaf = r.leaf;
            ++epoch;
            cur_plane = -1;
            hist_spatial = 0;
            std::memset(hist_sub_ctx, 0, sizeof hist_sub_ctx);
            std::memset(hist_sub_psig, 0, sizeof hist_sub_psig);
            std::memset(hist_sub_ppb, 0, sizeof hist_sub_ppb);
            std::memset(hist_sub_plm, 0, sizeof hist_sub_plm);
            std::memset(hist_sub_cidx, 0, sizeof hist_sub_cidx);
        }
        if ((int)r.plane != cur_plane) {
            cur_plane = r.plane;
            hist_spatial = 0;
        }
        const int sig = r.sigpack & 1, prev = (r.sigpack >> 1) & 1,
                  next = (r.sigpack >> 2) & 1;
        const int cidx = sig * 4 + prev * 2 + next;
        const int pb = r.p >> 11;
        const int pf = std::max(1, (int)r.p);
        track_ce_base += LOGCOST[pf][r.bit];
        int path_s[6], path_t[6];
        bool have_s = false, have_t = false;

        for (int vi = 0; vi < V; ++vi) {
            Variant& v = vars[vi];
            const Spec& sp = v.sp;
            double p_mix_q;  // Q15 units
            if (sp.type == 'O') {
                const OfflineModel& m = v.offline;
                int path[6];
                state_path(m.order, r, path);
                if (sp.integer) {
                    int32_t pw = ODDS_LUT[pf * 256 + m.dq[path[m.depth]] + 128];
                    for (int l = m.depth - 1; l >= 0; --l) {
                        int32_t expert =
                            ODDS_LUT[pf * 256 + m.dq[path[l]] + 128];
                        int32_t a = m.a_q15[path[l]];
                        pw = expert + (int32_t)(((int64_t)a * (pw - expert)) >> 15);
                    }
                    p_mix_q = blend_i(pf, pw, sp.w_num, sp.w_den, sp.blend);
                } else {
                    float pw = (float)ODDS_LUT[pf * 256 + m.dq[path[m.depth]] + 128];
                    for (int l = m.depth - 1; l >= 0; --l) {
                        float expert =
                            (float)ODDS_LUT[pf * 256 + m.dq[path[l]] + 128];
                        float a = m.a[path[l]];
                        pw = expert + a * (pw - expert);
                    }
                    p_mix_q = blend_f(pf, pw, sp.w(), sp.blend);
                }
            } else if (sp.type == 'H' || sp.type == 'S' || sp.type == 'T') {
                // Node indices along the path, root first.
                int idx[10];
                const int D = sp.type == 'H' ? sp.depth
                                             : std::min(sp.depth, 5);
                if (sp.type == 'H') {
                    int stream, hist;
                    switch (sp.key) {
                        case 0: stream = r.plane; hist = hist_spatial; break;
                        case 1: stream = r.plane * 8 + cidx;
                                hist = hist_sub_ctx[stream]; break;
                        case 2: stream = r.plane * 2 + sig;
                                hist = hist_spatial; break;
                        case 3: stream = r.plane * 2 + sig;
                                hist = hist_sub_psig[stream]; break;
                        case 4: stream = r.plane * 16 + pb;
                                hist = hist_sub_ppb[stream]; break;
                        case 5: stream = r.plane * 8 + r.lm;
                                hist = hist_sub_plm[stream]; break;
                        case 6: stream = 0; hist = hist_spatial; break;
                        case 7: stream = cidx;
                                hist = hist_sub_cidx[stream]; break;
                        default: stream = r.plane * 8 + r.lm;
                                 hist = hist_spatial; break;
                    }
                    int code = 1;
                    idx[0] = stream * v.stride + code;
                    for (int d = 1; d <= D; ++d) {
                        code = code * 2 + ((hist >> (d - 1)) & 1);
                        idx[d] = stream * v.stride + code;
                    }
                } else {
                    if (sp.type == 'S') {
                        if (!have_s) { state_path(0, r, path_s); have_s = true; }
                        for (int l = 0; l <= D; ++l) idx[l] = path_s[l];
                    } else {
                        if (!have_t) { state_path(1, r, path_t); have_t = true; }
                        for (int l = 0; l <= D; ++l) idx[l] = path_t[l];
                    }
                }
                if (sp.integer) {
                    int32_t pw0 = ctw_step_i(v.nodes_i, idx, D, r.bit, sp,
                                             epoch);
                    p_mix_q = blend_i(pf, pw0, sp.w_num, sp.w_den, sp.blend);
                } else {
                    float pw0 = ctw_step_f(v.nodes_f, idx, D, r.bit, sp,
                                           epoch);
                    p_mix_q = blend_f(pf, pw0 * 32768.0f, sp.w(), sp.blend);
                }
            } else if (sp.type == 'C') {
                // Component A: history CTW (key 0/2 -> H0, key 1 -> H1).
                // Component B: S state tree (key 0/1) or H1 (key 2).
                const int D = sp.depth;
                int idx_a[10], idx_b[10];
                {
                    int stream, hist;
                    if (sp.key == 1) {
                        stream = r.plane * 8 + cidx;
                        hist = hist_sub_ctx[stream];
                    } else {
                        stream = r.plane;
                        hist = hist_spatial;
                    }
                    int code = 1;
                    idx_a[0] = stream * v.stride + code;
                    for (int d = 1; d <= D; ++d) {
                        code = code * 2 + ((hist >> (d - 1)) & 1);
                        idx_a[d] = stream * v.stride + code;
                    }
                }
                int depth_b;
                if (sp.key == 2) {
                    int stream = r.plane * 8 + cidx;
                    int hist = hist_sub_ctx[stream];
                    int code = 1;
                    idx_b[0] = stream * v.stride + code;
                    for (int d = 1; d <= D; ++d) {
                        code = code * 2 + ((hist >> (d - 1)) & 1);
                        idx_b[d] = stream * v.stride + code;
                    }
                    depth_b = D;
                } else {
                    if (!have_s) { state_path(0, r, path_s); have_s = true; }
                    for (int l = 0; l <= 5; ++l) idx_b[l] = path_s[l];
                    depth_b = 5;
                }
                if (sp.integer) {
                    int32_t pa = ctw_step_i(v.nodes_i, idx_a, D, r.bit, sp,
                                            epoch);
                    int32_t pb2 = ctw_step_i(v.nodes_i2, idx_b, depth_b,
                                             r.bit, sp, epoch);
                    p_mix_q = pf + sp.w_num * (pa - pf) / (2 * sp.w_den) +
                              sp.w_num * (pb2 - pf) / (2 * sp.w_den);
                } else {
                    float pa = ctw_step_f(v.nodes_f, idx_a, D, r.bit, sp,
                                          epoch) * 32768.0f;
                    float pb2 = ctw_step_f(v.nodes_f2, idx_b, depth_b,
                                           r.bit, sp, epoch) * 32768.0f;
                    p_mix_q = pf + 0.5f * sp.w() * (pa - pf) +
                              0.5f * sp.w() * (pb2 - pf);
                }
            } else {
                p_mix_q = pf;
            }
            int q = (int)std::llround(p_mix_q);
            q = std::max(1, std::min(32767, q));
            leaf_ce[vi] += LOGCOST[q][r.bit];
        }
        // Update history registers (lag1 = bit0): new bit0 is the
        // just-coded bit, old lag k becomes lag k+1.
        hist_spatial = (uint8_t)((hist_spatial << 1) | r.bit);
        auto upd = [&](uint8_t& h) { h = (uint8_t)((h << 1) | r.bit); };
        upd(hist_sub_ctx[r.plane * 8 + cidx]);
        upd(hist_sub_psig[r.plane * 2 + sig]);
        upd(hist_sub_ppb[r.plane * 16 + pb]);
        upd(hist_sub_plm[r.plane * 8 + r.lm]);
        upd(hist_sub_cidx[cidx]);
    }
    flush_leaf();
}


// Verification only (no compression claim): online CTW predictive
// log-probability on a deterministic synthetic sequence must equal
// the brute-force weighted marginal likelihood Pw_root computed
// from final node counts via KT marginals (lgamma) and the tree
// recursion. Integer version must stay close.
int selftest() {
    init_luts({10}, false);
    const int D = 3, N = 4000;
    Spec sp;
    sp.alpha_q20 = 10;
    sp.cap = 1 << 20;
    std::vector<int> seq(N);
    uint32_t rng = 12345;
    int hist = 0;
    for (int i = 0; i < N; ++i) {
        rng = rng * 1664525u + 1013904223u;
        double u = (rng >> 8) / 16777216.0;
        double p = (hist & 1) ? 0.8 : ((hist & 2) ? 0.3 : 0.55);
        seq[i] = u < p ? 1 : 0;
        hist = ((hist << 1) | seq[i]) & 7;
    }
    auto path_idx = [&](int h, int idx[10]) {
        int code = 1;
        idx[0] = code;
        for (int d = 1; d <= D; ++d) {
            code = code * 2 + ((h >> (d - 1)) & 1);
            idx[d] = code;
        }
    };
    std::vector<NodeF> nf(16);
    std::vector<NodeI> ni(16);
    double logp_f = 0, logp_i = 0;
    hist = 0;
    for (int i = 0; i < N; ++i) {
        int idx[10];
        path_idx(hist, idx);
        float pw = ctw_step_f(nf, idx, D, seq[i], sp, 1);
        int32_t pwq = ctw_step_i(ni, idx, D, seq[i], sp, 1);
        logp_f += std::log2(seq[i] ? pw : 1 - pw);
        double pqi = pwq / 32768.0;
        logp_i += std::log2(seq[i] ? pqi : 1 - pqi);
        hist = ((hist << 1) | seq[i]) & 7;
    }
    // Brute force from counts.
    double log_pe[16], log_pw[16];
    for (int node = 15; node >= 1; --node) {
        double c0 = nf[node].c0, c1 = nf[node].c1, a = 0.5;
        log_pe[node] = (std::lgamma(c1 + a) + std::lgamma(c0 + a) -
                        std::lgamma(c0 + c1 + 2 * a) -
                        (2 * std::lgamma(a) - std::lgamma(2 * a))) /
                       std::log(2.0);
        if (node >= 8) {
            log_pw[node] = log_pe[node];
        } else {
            double x = -1 + log_pe[node];
            double y = -1 + log_pw[node * 2] + log_pw[node * 2 + 1];
            double mx = std::max(x, y);
            log_pw[node] = mx + std::log2(std::pow(2.0, x - mx) +
                                          std::pow(2.0, y - mx));
        }
    }
    std::printf("selftest online_float %.6f brute_force %.6f diff %.2e "
                "integer %.6f int_diff_per_bit %.2e\n",
                logp_f, log_pw[1], std::abs(logp_f - log_pw[1]), logp_i,
                std::abs(logp_i - logp_f) / N);
    bool ok = std::abs(logp_f - log_pw[1]) < 0.01 &&
              std::abs(logp_i - logp_f) / N < 0.001;
    std::printf("selftest %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IOLBF, 0);
    if (argc >= 2 && std::string(argv[1]) == "selftest") return selftest();
    if (argc < 7 || std::string(argv[1]) != "eval") {
        std::fprintf(stderr,
                     "usage: ctw_probe eval <cache> <split> <stride> "
                     "<threads> <spec>...\n");
        return 2;
    }
    std::string cachedir = argv[2], split = argv[3];
    int stride = std::atoi(argv[4]);
    int threads = std::atoi(argv[5]);
    std::vector<Variant> vars;
    std::vector<int> alphas;
    bool need_offline[2] = {false, false};
    for (int i = 6; i < argc; ++i) {
        Variant v;
        v.sp = parse_spec(argv[i]);
        if (v.sp.type == 'H') {
            v.streams = h_streams(v.sp.key);
            v.stride = 1 << (v.sp.depth + 1);
        }
        if (v.sp.type == 'C') {
            v.streams = v.sp.key == 1 ? 192 : 24;
            v.stride = 1 << (v.sp.depth + 1);
        }
        if (v.sp.type == 'O') need_offline[v.sp.key % 2] = true;
        else alphas.push_back(v.sp.alpha_q20);
        vars.push_back(std::move(v));
    }
    init_luts(alphas, need_offline[0] || need_offline[1]);

    // Offline models: aggregate train histograms once per order.
    if (need_offline[0] || need_offline[1]) {
        std::vector<Hist> hist_s, hist_t;
        if (need_offline[0]) hist_s.assign(kTreeNodes, Hist{});
        if (need_offline[1]) hist_t.assign(kTreeNodes, Hist{});
        auto train = load_meta(cachedir, "train", 1);
        std::fprintf(stderr, "offline: aggregating %zu train tracks\n",
                     train.size());
#pragma omp parallel for schedule(dynamic) num_threads(threads)
        for (size_t ti = 0; ti < train.size(); ++ti) {
            Track tc = train[ti];
            load_rows(cachedir, tc);
            // Thread-local histograms merged under critical section
            // would need 32 MB per thread; instead aggregate with
            // atomic-free partitioning by node is complex -- use
            // per-thread copies.
            std::vector<Hist> ls, lt;
            if (need_offline[0]) ls.assign(kTreeNodes, Hist{});
            if (need_offline[1]) lt.assign(kTreeNodes, Hist{});
            for (const Row& r : tc.rows) {
                int b = r.p >> 9;
                if (need_offline[0]) {
                    int path[6];
                    state_path(0, r, path);
                    for (int l = 0; l < 6; ++l) {
                        Hist& h = ls[path[l]];
                        ++h.n[b];
                        h.ones[b] += r.bit;
                        h.psum[b] += r.p;
                    }
                }
                if (need_offline[1]) {
                    int path[6];
                    state_path(1, r, path);
                    for (int l = 0; l < 6; ++l) {
                        Hist& h = lt[path[l]];
                        ++h.n[b];
                        h.ones[b] += r.bit;
                        h.psum[b] += r.p;
                    }
                }
            }
#pragma omp critical
            {
                auto merge = [](std::vector<Hist>& dst,
                                const std::vector<Hist>& src) {
                    if (src.empty()) return;
                    for (int node = 0; node < kTreeNodes; ++node)
                        for (int b = 0; b < 64; ++b) {
                            dst[node].n[b] += src[node].n[b];
                            dst[node].ones[b] += src[node].ones[b];
                            dst[node].psum[b] += src[node].psum[b];
                        }
                };
                merge(hist_s, ls);
                merge(hist_t, lt);
            }
            std::fprintf(stderr, "offline: %s done\n", tc.name.c_str());
        }
        for (auto& v : vars)
            if (v.sp.type == 'O')
                v.offline = fit_offline(
                    v.sp.key % 2 == 0 ? hist_s : hist_t, v.sp);
    }

    auto tracks = load_meta(cachedir, split, stride);
    double baseline = 0;
    uint64_t residuals = 0;
    for (auto& tc : tracks) {
        baseline += tc.baseline_bits;
        residuals += tc.residuals;
    }
    std::fprintf(stderr, "eval %s stride %d tracks %zu residuals %llu "
                         "baseline %.1f bits (%.4f/residual)\n",
                 split.c_str(), stride, tracks.size(),
                 (unsigned long long)residuals, baseline,
                 baseline / (double)residuals);

    struct TrackResult {
        std::string name;
        double baseline = 0, ce_base = 0;
        std::vector<double> admitted, ce;
    };
    std::vector<TrackResult> results(tracks.size());
    FILE* checkpoint = nullptr;
    if (const char* cp = std::getenv("CTW_CHECKPOINT"))
        checkpoint = std::fopen(cp, "a");
#pragma omp parallel for schedule(dynamic) num_threads(threads)
    for (size_t ti = 0; ti < tracks.size(); ++ti) {
        Track tc = tracks[ti];
        load_rows(cachedir, tc);
        // Per-thread variant copies (node state is per-track anyway;
        // offline models are shared read-only copies).
        std::vector<Variant> local = vars;
        TrackResult res;
        res.name = tc.name;
        res.baseline = tc.baseline_bits;
        eval_track(tc, local, res.admitted, res.ce, res.ce_base);
        if (checkpoint) {
#pragma omp critical
            {
                std::fprintf(checkpoint, "%s\t%.4f\t%.4f", res.name.c_str(),
                             res.baseline, res.ce_base);
                for (size_t vi = 0; vi < vars.size(); ++vi)
                    std::fprintf(checkpoint, "\t%.4f\t%.4f",
                                 res.admitted[vi], res.ce[vi]);
                std::fprintf(checkpoint, "\n");
                std::fflush(checkpoint);
            }
        }
        results[ti] = std::move(res);
        std::fprintf(stderr, "eval %s done\n", tc.name.c_str());
    }
    double ce_base_total = 0;
    for (auto& r : results) ce_base_total += r.ce_base;
    std::printf("split\t%s\ttracks\t%zu\tresiduals\t%llu\tbaseline_bits\t"
                "%.1f\tbaseline_per_residual\t%.4f\n",
                split.c_str(), tracks.size(),
                (unsigned long long)residuals, baseline,
                baseline / (double)residuals);
    for (size_t vi = 0; vi < vars.size(); ++vi) {
        double admitted = 0, ce = 0;
        int wins = 0;
        for (auto& r : results) {
            admitted += r.admitted[vi];
            ce += r.ce[vi];
            if (r.admitted[vi] < r.baseline - 0.5) ++wins;
        }
        std::printf("%s\tadmitted_pct\t%+.4f\twins\t%d/%zu\tce_rows_pct\t"
                    "%+.4f\n",
                    vars[vi].sp.text.c_str(),
                    100.0 * (admitted - baseline) / baseline, wins,
                    tracks.size(),
                    100.0 * (ce - ce_base_total) / ce_base_total);
    }
    if (std::getenv("CTW_PERTRACK")) {
        for (auto& r : results) {
            std::printf("track\t%s\tbaseline\t%.1f", r.name.c_str(),
                        r.baseline);
            for (size_t vi = 0; vi < vars.size(); ++vi)
                std::printf("\t%s\t%+.4f", vars[vi].sp.text.c_str(),
                            100.0 * (r.admitted[vi] - r.baseline) /
                                r.baseline);
            std::printf("\n");
        }
    }
    return 0;
}
