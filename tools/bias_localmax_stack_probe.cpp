// Bias ctx-EMA + local-max stack probe (2026-12-16, negative).
// Fresh effort-5 dumps, frozen split 45 train / 33 held-out, all
// leaves uncapped. Local-max W=8 alpha=100 tables trained on train
// split separately for original and bias-transformed residuals;
// per-leaf exact admission vs Rice/partitioned (exact) and
// arithmetic (ideal), flag bits charged. Derived from
// tools/localmax_table_probe.cpp.
// Build: g++ -O2 -std=c++20 -I core/include -o /tmp/stack_probe
//          tools/bias_localmax_stack_probe.cpp
// Usage: stack_probe train.list test.list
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


std::vector<int64_t> bias_transform(const std::vector<int64_t>& r, int shift=6, int shrink=8) {
    std::vector<int64_t> out(r.size());
    int64_t ema[17]={}; int cnt[17]={};
    auto trunc_shift=[](int64_t v,int sh){ return v>=0? v>>sh : -((-v)>>sh); };
    auto round_q8=[](int64_t q){ return q>=0? (q+128)>>8 : -((-q+128)>>8); };
    for(size_t i=0;i<r.size();++i){
        int64_t prev=i?r[i-1]:0;
        int b=std::min(7,(int)std::bit_width((uint64_t)(prev>=0?prev:-prev)));
        int key= prev>0?8+b:8-b;
        int64_t bias_q8=ema[key];
        if(shrink) bias_q8=bias_q8*cnt[key]/(cnt[key]+shrink);
        out[i]=r[i]-round_q8(bias_q8);
        int64_t d=(r[i]<<8)-ema[key];
        ema[key]+=trunc_shift(d,shift);
        cnt[key]++;
    }
    return out;
}
}  // namespace


int main(int argc,char**argv){
 if(argc<3){std::fprintf(stderr,"usage: probe train.list test.list\n");return 1;}
 auto train_files=read_list(argv[1]); auto test_files=read_list(argv[2]);
 static double cost1[32768],cost0[32768];
 for(int p=1;p<32768;++p){cost1[p]=-std::log2(p/32768.0);cost0[p]=-std::log2(1.0-p/32768.0);}
 // train lm W8 a100 on original and bias residuals
 std::vector<Agg> agg_o(kCells*8), agg_b(kCells*8);
 for(auto&path:train_files) for_each_leaf(path,[&](const std::vector<int64_t>&r){
   bitplane_rows(r,[&](int cell,int p_mix,int bit,const int lm[3]){
     int pc=corrected_p(p_mix,current_delta(cell));
     Agg&a=agg_o[cell*8+lm[2]];++a.n;a.ones+=bit;a.psum+=pc/32768.0;});
   auto rb=bias_transform(r);
   bitplane_rows(rb,[&](int cell,int p_mix,int bit,const int lm[3]){
     int pc=corrected_p(p_mix,current_delta(cell));
     Agg&a=agg_b[cell*8+lm[2]];++a.n;a.ones+=bit;a.psum+=pc/32768.0;});
 });
 int pop; auto lm_o=deltas_from(agg_o,100.0,pop); auto lm_b=deltas_from(agg_b,100.0,pop);
 std::fprintf(stderr,"trained\n");
 struct Res{double total[8]={};uint64_t residuals=0,leaves=0;std::vector<std::array<double,8>> per;};
 auto evaluate=[&](const std::vector<std::string>&files){
  Res ev;
  for(auto&path:files){ std::array<double,8> ft{}; ft.fill(0);
   for_each_leaf(path,[&](const std::vector<int64_t>&r){
    ++ev.leaves; ev.residuals+=r.size();
    auto rb=bias_transform(r);
    double other=other_method_bits(r), other_b=other_method_bits(rb);
    double plain=26,curr=26,lm=26,plain_b=26,curr_b=26,lm_b_bits=26;
    auto run=[&](const std::vector<int64_t>&x,double&pl,double&cu,double&lmb,const std::vector<int>&tab){
      bitplane_rows(x,[&](int cell,int p_mix,int bit,const int lmv[3]){
        pl+=bit?cost1[p_mix]:cost0[p_mix];
        int pc=corrected_p(p_mix,current_delta(cell));
        cu+=bit?cost1[pc]:cost0[pc];
        int plm=corrected_p(pc,tab[cell*8+lmv[2]]);
        lmb+=bit?cost1[plm]:cost0[plm];
      });};
    run(r,plain,curr,lm,lm_o); run(rb,plain_b,curr_b,lm_b_bits,lm_b);
    double v[8];
    if(r.size()>=256){
      v[0]=std::min({other,plain,curr});
      v[1]=1+std::min({other_b,plain_b,curr_b});          // bias
      v[2]=1+std::min({other,plain,lm});                  // lm
      v[3]=2+std::min({other_b,plain_b,lm_b_bits});       // stack 2 flags
      v[4]=1+std::min({other_b,plain_b,lm_b_bits});       // stack 1 flag
      v[5]=std::min({v[0],v[1],v[2],v[3]});               // oracle mode choice (flags charged in each)
      v[6]=2+lm_b_bits;                                    // stack always-on bitplane
      v[7]=1+curr_b;                                       // bias always-on
    } else { for(int i=0;i<8;++i)v[i]=other; }
    for(int i=0;i<8;++i){ev.total[i]+=v[i];ft[i]+=v[i];}
   });
   ev.per.push_back(ft); std::fprintf(stderr,"eval %s\n",path.c_str());
  }
  return ev;
 };
 const char*names[8]={"current","bias ctxEMA","localmax W8","stack 2flag","stack 1flag","oracle modes","stack always","bias always"};
 for(int which=0;which<2;++which){
  auto ev=evaluate(which?train_files:test_files);
  std::printf("\n== %s leaves %llu residuals %llu\n",which?"TRAIN":"HELD-OUT",(unsigned long long)ev.leaves,(unsigned long long)ev.residuals);
  for(int i=0;i<8;++i) std::printf("%-14s %.1f bits %.4f bpr %+.3f%%\n",names[i],ev.total[i],ev.total[i]/ev.residuals,(ev.total[i]/ev.total[0]-1)*100);
  if(!which){int imp=0;double worst=0;for(size_t i=0;i<test_files.size();++i){double g=(ev.per[i][3]/ev.per[i][0]-1)*100;if(g<0)imp++;worst=std::max(worst,g);std::printf("%-60s stack %+.3f%% bias %+.3f%% lm %+.3f%%\n",test_files[i].c_str(),g,(ev.per[i][1]/ev.per[i][0]-1)*100,(ev.per[i][2]/ev.per[i][0]-1)*100);}std::printf("stack improves %d/%zu files worst %+.3f%%\n",imp,test_files.size(),worst);}
 }
 return 0;
}
