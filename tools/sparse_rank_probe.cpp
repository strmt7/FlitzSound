// Offline sparse rank-remapping probe (docs/CODEC.md, gap 5).
//
// Reads --dump-residuals JSONL files and, per leaf/frame/file scope,
// rank-maps zigzag coded residuals against their occupied value set
// (full, or capped at 63/255/1023/4095/16383 with larger values
// shifted down by the unoccupied slots). Charges a realistic usage
// map (min of bitmap / gap Exp-Golomb / gap Rice, plus header and a
// 1-bit admission flag per leaf) and compares min-of-coders bits
// before/after with exact admission: Rice and partitioned Rice exact,
// arithmetic and bitplane (correction on/off) ideal -log2 p bits with
// the codec's exact integer adaptation. Also trials leaf-scope
// frequency-rank and magnitude-rank variants. Screening-grade: range
// coder flush overhead is not modelled, predictor re-selection under
// remapping is not modelled.
//
// Build: g++ -O2 -std=c++20 -I core/include
//          tools/sparse_rank_probe.cpp -o /tmp/sparse_rank_probe
// Usage: sparse_rank_probe dump.jsonl [...]
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <numeric>
#include <string>
#include <unordered_map>
#include <vector>
#include "flitzsound/correction_table.hpp"
using namespace std;

struct AP { uint32_t p1=16384; void update(int bit){ if(bit){p1+=(32768-p1)>>5; if(p1>32767)p1=32767;} else {p1-=p1>>5; if(!p1)p1=1;} } };
static double ideal(int bit, double p){ return -log2(bit?p:1-p); }

static uint64_t zig(int64_t r){ return r>=0? (uint64_t)r*2 : (uint64_t)(-r)*2-1; }
static int64_t unzig(uint64_t z){ return (z%2==0)? (int64_t)(z/2) : -(int64_t)((z+1)/2); }

static double rice_bits_z(const uint64_t* z, size_t n){
  if(!n) return 0;
  double mean=0; for(size_t i=0;i<n;i++) mean+=(double)z[i];
  mean=mean/n/2;
  int k0 = mean>0.5? (int)floor(log2(mean)):0; k0=max(0,min(30,k0));
  double best=1e100;
  for(int k=max(0,k0-2);k<=min(31,k0+2);k++){
    __int128 bits=0; for(size_t i=0;i<n;i++) bits+=(z[i]>>k)+1+k;
    best=min(best,(double)bits);
  }
  return best;
}
static double partitioned_bits_z(const vector<uint64_t>& z){
  size_t n=z.size(); if(n<256) return 1e100;
  double best=1e100;
  for(int order=1;order<=6;order++){
    size_t parts=1u<<order; if(n/parts<32) break;
    size_t plen=n/parts; double bits=2+3+parts*5;
    for(size_t p=0;p<parts;p++){
      size_t b=p*plen, e=(p+1==parts?n:b+plen);
      bits+=rice_bits_z(z.data()+b,e-b);
    }
    best=min(best,bits);
  }
  return best;
}
static double arith_bits(const vector<int64_t>& r){
  AP zero[28],sign[28],lenb[28][12],suf[16];
  int64_t ema=256; double bits=0;
  auto code=[&](AP&c,int bit){ bits+=ideal(bit,c.p1/32768.0); c.update(bit); };
  for(int64_t v:r){
    uint64_t bv=(uint64_t)(ema>>8)+1;
    int b=min(27,(int)bit_width(bv)-1);
    code(zero[b], v==0);
    if(v){
      code(sign[b], v<0);
      uint64_t cn=(uint64_t)(v>=0?v:-v);
      int length=(int)bit_width(cn)-1;
      for(int i=0;i<length;i++) code(lenb[b][min(i,11)],0);
      code(lenb[b][min(length,11)],1);
      for(int i=length-1;i>=0;i--) code(suf[min(i,15)],(cn>>i)&1);
    }
    int64_t mag=v>=0?v:-v;
    ema += ((mag<<8)-ema)>>5; if(ema<0)ema=0;
  }
  return bits;
}
static double bitplane_bits(const vector<uint64_t>& z, bool correction){
  if(z.empty()) return 0;
  uint64_t mx=*max_element(z.begin(),z.end());
  int max_plane=mx? (int)bit_width(mx)-1:0;
  AP ctx[24][2][2][2], ctx2[24][8], sse[24][16];
  for(int b=0;b<24;b++) for(int pb=0;pb<16;pb++) sse[b][pb].p1=pb*2048+1024;
  vector<uint8_t> sig(z.size(),0);
  double bits=0;
  for(int plane=max_plane;plane>=0;plane--){
    int bucket=min(plane,23);
    int prev_sig=0; uint64_t prev_z=0;
    for(size_t i=0;i<z.size();i++){
      int bit=(z[i]>>plane)&1;
      int self=sig[i], next=(i+1<z.size()?sig[i+1]:0);
      AP& prob=ctx[bucket][self][prev_sig][next];
      int pmb=min(7,(int)bit_width(prev_z>>(plane+1)));
      AP& second=ctx2[bucket][pmb];
      AP& ssep=sse[bucket][min(15,(int)(prob.p1>>11))];
      int p_mix=(2*(int)prob.p1+(int)second.p1+(int)ssep.p1)>>2;
      int p=p_mix;
      if(correction){
        int delta=flitzsound::detail::kCorrectionDeltaQ[p_mix>>10][bucket][self];
        if(delta!=0 && p_mix>0){
          uint64_t factor=flitzsound::detail::kCorrectionExpQ16[delta+127];
          uint64_t num=(uint64_t)p_mix*factor;
          uint64_t pp=(num*32768)/(num+(uint64_t)(32768-p_mix)*65536);
          p=(int)max<uint64_t>(1,min<uint64_t>(32767,pp));
        }
      }
      bits+=ideal(bit,p/32768.0);
      prob.update(bit); second.update(bit); ssep.update(bit);
      if(bit) sig[i]=1;
      prev_sig=sig[i]; prev_z=z[i];
    }
  }
  return bits;
}
static double coder_bits(const vector<uint64_t>& z){
  double best=2+5+rice_bits_z(z.data(),z.size());
  best=min(best,partitioned_bits_z(z));
  vector<int64_t> r(z.size());
  for(size_t i=0;i<z.size();i++) r[i]=unzig(z[i]);
  best=min(best,19+arith_bits(r));
  if(z.size()>=256){
    best=min(best,26+bitplane_bits(z,true));
    best=min(best,26+bitplane_bits(z,false));
  }
  return best;
}
static int eg_bits(uint64_t v){ return v? 2*(int)bit_width(v)-1:1; }
static double map_cost(const vector<uint64_t>& occ, int64_t cap){
  if(occ.empty()) return 20;
  vector<uint64_t> gaps; gaps.push_back(occ[0]);
  for(size_t i=1;i<occ.size();i++) gaps.push_back(occ[i]-occ[i-1]-1);
  double gap_eg=0; for(auto g:gaps) gap_eg+=eg_bits(g+1);
  double gap_rice=1e100;
  for(int k=0;k<24;k++){ double s=5; for(auto g:gaps)s+=(g>>k)+1+k; gap_rice=min(gap_rice,s); }
  double bitmap= cap>=0? (double)(cap+1) : (double)(occ.back()+1);
  return 5+eg_bits(occ.size())+min({bitmap,gap_eg,gap_rice});
}

int main(int argc,char**argv){
  const int64_t caps[]={63,255,1023,4095,16383,-1};
  for(int ai=1;ai<argc;ai++){
    ifstream in(argv[ai]); string line;
    vector<vector<int64_t>> leaves; vector<int> leaf_frame;
    while (getline(in,line)){
      int frame=0; { auto fp=line.find("\"frame\":"); if(fp!=string::npos) frame=atoi(line.c_str()+fp+8); }
      auto pos=line.find("\"coded_residuals\":[");
      if(pos==string::npos) continue;
      pos=line.find('[',pos)+1;
      vector<int64_t> r;
      const char* p=line.c_str()+pos;
      while(*p && *p!=']'){
        char* end; long long v=strtoll(p,&end,10);
        if(end==p) break;
        r.push_back(v); p=end;
        if(*p==',') p++;
      }
      if(!r.empty()){ leaves.push_back(move(r)); leaf_frame.push_back(frame); }
    }
    double cur=0; size_t tot=0; double occ_ratio_sum=0;
    size_t distinct_tot=0; uint64_t zmax_tot=0;
    struct LeafInfo{ vector<uint64_t> z; vector<uint64_t> occ; double cur; int frame; };
    vector<LeafInfo> infos;
    for(size_t li=0; li<leaves.size(); li++){
      auto& leaf=leaves[li]; tot+=leaf.size();
      LeafInfo inf; inf.frame=leaf_frame[li];
      inf.z.resize(leaf.size());
      for(size_t i=0;i<leaf.size();i++) inf.z[i]=zig(leaf[i]);
      inf.occ=inf.z; sort(inf.occ.begin(),inf.occ.end());
      inf.occ.erase(unique(inf.occ.begin(),inf.occ.end()),inf.occ.end());
      distinct_tot+=inf.occ.size(); zmax_tot=max(zmax_tot,inf.occ.back());
      occ_ratio_sum += (double)inf.occ.size()/(inf.occ.back()+1);
      inf.cur=coder_bits(inf.z); cur+=inf.cur;
      infos.push_back(move(inf));
    }
    // scopes: 0 leaf, 1 frame, 2 file
    double admitted[3][6]; double oracle[3][6]; int nadmit[3][6]={};
    for(int sc=0;sc<3;sc++) for(int ci=0;ci<6;ci++){ admitted[sc][ci]=cur; oracle[sc][ci]=cur; }
    for(int sc=0;sc<3;sc++){
      // group indices
      vector<vector<size_t>> groups;
      if(sc==0){ for(size_t i=0;i<infos.size();i++) groups.push_back({i}); }
      else if(sc==2){ vector<size_t> g; for(size_t i=0;i<infos.size();i++) g.push_back(i); groups.push_back(g); }
      else {
        unordered_map<int,size_t> idx;
        for(size_t i=0;i<infos.size();i++){
          auto it=idx.find(infos[i].frame);
          if(it==idx.end()){ idx[infos[i].frame]=groups.size(); groups.push_back({i}); }
          else groups[it->second].push_back(i);
        }
      }
      for(int ci=0;ci<6;ci++){
        int64_t cap=caps[ci];
        double saving=0, oracle_saving=0; int na=0;
        for(auto& g: groups){
          vector<uint64_t> occ_c;
          for(size_t li:g) for(auto v:infos[li].occ)
            if(cap<0||(int64_t)v<=cap) occ_c.push_back(v);
          sort(occ_c.begin(),occ_c.end());
          occ_c.erase(unique(occ_c.begin(),occ_c.end()),occ_c.end());
          double group_saving=0; int group_na=0;
          for(size_t li:g){
            auto& inf=infos[li];
            vector<uint64_t> rz(inf.z.size());
            for(size_t i=0;i<inf.z.size();i++){
              if(cap<0||(int64_t)inf.z[i]<=cap)
                rz[i]=lower_bound(occ_c.begin(),occ_c.end(),inf.z[i])-occ_c.begin();
              else
                rz[i]=inf.z[i]-((cap+1)-(int64_t)occ_c.size());
            }
            double payload=coder_bits(rz);
            if(payload<inf.cur){ group_saving+=inf.cur-payload; group_na++; }
          }
          oracle_saving+=group_saving;
          double mc=map_cost(occ_c,cap);
          if(group_saving>mc){ saving+=group_saving-mc; na+=group_na; }
        }
        admitted[sc][ci]=cur-saving+infos.size();
        oracle[sc][ci]=cur-oracle_saving+infos.size();
        nadmit[sc][ci]=na;
      }
    }
    double best_any=cur;
    for(int sc=0;sc<3;sc++) for(int ci=0;ci<6;ci++) best_any=min(best_any,admitted[sc][ci]);
    printf("%s: leaves=%zu residuals=%zu mean_occ_ratio=%.3f distinct_sum=%zu zmax=%llu\n",
      argv[ai],leaves.size(),tot,occ_ratio_sum/leaves.size(),distinct_tot,(unsigned long long)zmax_tot);
    printf("  current min-of-coders %.0f bits (%.4f bpr)\n",cur,cur/tot);
    const char* scope_names[3]={"leaf","frame","file"};
    for(int sc=0;sc<3;sc++){
      printf("  scope %s:\n",scope_names[sc]);
      for(int ci=0;ci<6;ci++){
        printf("    cap %5lld: admitted %+.3f%% oracle-map %+.3f%% leaves=%d\n",
          (long long)caps[ci],(admitted[sc][ci]/cur-1)*100,(oracle[sc][ci]/cur-1)*100,nadmit[sc][ci]);
      }
    }
    // Extra variants, leaf scope: frequency rank and magnitude rank.
    {
      double freq_adm=cur, mag_adm=cur, freq_oracle=cur, mag_oracle=cur;
      for(auto& inf: infos){
        unordered_map<uint64_t,size_t> cnt;
        for(auto v:inf.z) cnt[v]++;
        vector<uint64_t> byfreq=inf.occ;
        sort(byfreq.begin(),byfreq.end(),[&](uint64_t a,uint64_t b){
          return cnt[a]!=cnt[b]? cnt[a]>cnt[b] : a<b; });
        unordered_map<uint64_t,uint64_t> rank;
        for(size_t i=0;i<byfreq.size();i++) rank[byfreq[i]]=i;
        vector<uint64_t> rz(inf.z.size());
        for(size_t i=0;i<inf.z.size();i++) rz[i]=rank[inf.z[i]];
        double payload=coder_bits(rz);
        double mc=5+eg_bits(byfreq.size());
        for(auto v:byfreq) mc+=eg_bits(v+1);
        freq_adm+=min(0.0,payload+mc-inf.cur);
        freq_oracle+=min(0.0,payload-inf.cur);
        // magnitude rank, sign preserved
        vector<uint64_t> mags;
        for(auto v:inf.occ) mags.push_back((v+1)/2);
        sort(mags.begin(),mags.end());
        mags.erase(unique(mags.begin(),mags.end()),mags.end());
        for(size_t i=0;i<inf.z.size();i++){
          uint64_t mag=(inf.z[i]+1)/2;
          uint64_t rm=lower_bound(mags.begin(),mags.end(),mag)-mags.begin();
          int64_t r=unzig(inf.z[i]);
          rz[i]=zig(r<0? -(int64_t)rm : (int64_t)rm);
        }
        payload=coder_bits(rz);
        mc=map_cost(mags,-1);
        mag_adm+=min(0.0,payload+mc-inf.cur);
        mag_oracle+=min(0.0,payload-inf.cur);
      }
      printf("  freq-rank leaf: admitted %+.3f%% oracle-map %+.3f%%\n",
        ((freq_adm+infos.size())/cur-1)*100,((freq_oracle+infos.size())/cur-1)*100);
      printf("  magnitude-rank leaf: admitted %+.3f%% oracle-map %+.3f%%\n",
        ((mag_adm+infos.size())/cur-1)*100,((mag_oracle+infos.size())/cur-1)*100);
    }
    printf("  best scope/cap %+.3f%%\n",(best_any/cur-1)*100);
    fflush(stdout);
  }
}
