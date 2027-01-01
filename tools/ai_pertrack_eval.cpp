// Per-track adapter evaluator: adapters are affine in h2
// (delta = h2.u_track + c_track), converted from
// ai_pertrack_finetune.py val_adapters.json by
// tools/ai_convert_adapters.py. Zero-adapter control
// reproduces the generic model exactly.
// Build: g++ -O3 -march=native -ffast-math -fopenmp -std=c++20
//   tools/ai_pertrack_eval.cpp -o /tmp/ai_pertrack_eval
// Usage: ai_pertrack_eval <eval.bin> <leaves.csv> <split>
//        <base_model.bin> <adapters.txt>
// adapters.txt: KIND <name> / TRACK <name> <raw> <ent> <c> <u[64]>
//               POOL <raw> <ent> <c> <u[64]> / END
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>
struct Row { int8_t feat[64]; uint16_t p; uint8_t bit, pad; int32_t leaf; };
static_assert(sizeof(Row) == 72);
static float gelu_lut[20481], sp_lut[40961];
static inline float gelu_fast(float x){
    if (x<=-10.f) { return 0.f; }
    if (x>=10.f) { return x; }
    float t=(x+10.f)*1024.f; int i=(int)t; float fr=t-i;
    return gelu_lut[i]+fr*(gelu_lut[i+1]-gelu_lut[i]); }
static inline float softplus_fast(float v){
    if (v<=-40.f) { return 0.f; }
    if (v>=40.f) { return v; }
    float t=(v+40.f)*512.f; int i=(int)t; float fr=t-i;
    return sp_lut[i]+fr*(sp_lut[i+1]-sp_lut[i]); }
struct Head { float u[64]; float c; double raw, ent; };
struct Kind { std::string name; std::unordered_map<std::string,Head> per;
              bool has_pool=false; Head pool; };
struct Leaf { std::string track, split; double current; long n; };
int main(int argc, char** argv){
    if (argc != 6) {
        fputs("usage: ai_pertrack_eval <eval.bin> <leaves.csv> <split> <base_model.bin> <adapters.txt>\n", stderr);
        return 1;
    }
    for(int i=0;i<=20480;++i){ double x=-10.0+i/1024.0;
        gelu_lut[i]=(float)(0.5*x*(1.0+erf(x*0.7071067811865476))); }
    for(int i=0;i<=40960;++i){ double v=-40.0+i/512.0;
        sp_lut[i]=(float)(v>0?v+log1p(exp(-v)):log1p(exp(v))); }
    // base model bin: 3 layers 64->64->64->1
    FILE* mf=fopen(argv[4],"rb"); if(!mf){perror(argv[4]);return 1;}
    int32_t nl; if(fread(&nl,4,1,mf)!=1||nl!=3) return 1;
    struct L{int in,out; std::vector<float> w,b;} layers[3];
    for(int i=0;i<3;++i){ int32_t in,out;
        if(fread(&in,4,1,mf)!=1||fread(&out,4,1,mf)!=1) return 1;
        layers[i].in=in; layers[i].out=out;
        layers[i].w.resize((size_t)in*out); layers[i].b.resize(out);
        if(fread(layers[i].w.data(),4,layers[i].w.size(),mf)!=layers[i].w.size()) return 1;
        if(fread(layers[i].b.data(),4,out,mf)!=(size_t)out) return 1; }
    fclose(mf);
    // adapters text
    std::vector<Kind> kinds; FILE* af=fopen(argv[5],"r");
    if(!af){perror(argv[5]);return 1;}
    char tok[256];
    while(fscanf(af,"%255s",tok)==1){
        if(!strcmp(tok,"KIND")){ Kind k; if(fscanf(af,"%255s",tok)!=1) return 1;
            k.name=tok; kinds.push_back(std::move(k)); }
        else if(!strcmp(tok,"TRACK")||!strcmp(tok,"POOL")){
            bool pool=!strcmp(tok,"POOL"); Head h; std::string name;
            if(!pool){ if(fscanf(af,"%255s",tok)!=1) return 1; name=tok; }
            if(fscanf(af,"%lf %lf %f",&h.raw,&h.ent,&h.c)!=3) return 1;
            for(int i=0;i<64;++i) if(fscanf(af,"%f",&h.u[i])!=1) return 1;
            if(pool){ kinds.back().pool=h; kinds.back().has_pool=true; }
            else kinds.back().per[name]=h; }
        else if(!strcmp(tok,"END")) break;
        else { fprintf(stderr,"bad token %s\n",tok); return 1; } }
    fclose(af);
    // leaves
    std::unordered_map<int32_t,Leaf> leaves;
    FILE* lf=fopen(argv[2],"r");
    if (!lf) { perror(argv[2]); return 1; }
    char line[1024];
    if(!fgets(line,sizeof line,lf)) return 1;
    while(fgets(line,sizeof line,lf)){ char* save=nullptr;
        char* t=strtok_r(line,",",&save); if(!t) continue;
        int32_t id=atoi(t); Leaf info;
        info.track=strtok_r(nullptr,",",&save);
        info.split=strtok_r(nullptr,",",&save);
        strtok_r(nullptr,",",&save); info.n=atol(strtok_r(nullptr,",",&save));
        strtok_r(nullptr,",",&save); strtok_r(nullptr,",",&save);
        info.current=atof(strtok_r(nullptr,",",&save)); leaves[id]=info; }
    fclose(lf);
    std::string split=argv[3];
    // specs: 0 generic, 1..K pertrack, K+1.. pool
    int K=kinds.size(), NS=1+2*K;
    std::vector<std::unordered_map<int32_t,double>> ce(NS);
    FILE* f=fopen(argv[1],"rb"); if(!f){perror(argv[1]);return 1;}
    const size_t chunk=262144; std::vector<Row> block(chunk);
    long total=0; size_t got; const double invln2=1.0/log(2.0);
    while((got=fread(block.data(),sizeof(Row),chunk,f))>0){
        #pragma omp parallel
        { std::vector<std::unordered_map<int32_t,double>> local(NS);
          float x[64],h1[64],h2[64];
          #pragma omp for schedule(static)
          for(size_t i=0;i<got;++i){ const Row& r=block[i];
            for(int k=0;k<64;++k) x[k]=r.feat[k]/32.0f;
            for(int o=0;o<64;++o){ const float* w=&layers[0].w[o*64];
                float s=layers[0].b[o];
                for (int k=0;k<64;++k) { s+=w[k]*x[k]; }
                h1[o]=gelu_fast(s); }
            for(int o=0;o<64;++o){ const float* w=&layers[1].w[o*64];
                float s=layers[1].b[o];
                for (int k=0;k<64;++k) { s+=w[k]*h1[k]; }
                h2[o]=gelu_fast(s); }
            double p=r.p/32768.0; double base=log(p/(1.0-p));
            const std::string& track=leaves[r.leaf].track;
            float bd=layers[2].b[0];
            for(int k=0;k<64;++k) bd+=layers[2].w[k]*h2[k];
            auto add=[&](int si,float d){ float logit=(float)(base+d);
                local[si][r.leaf]+=softplus_fast(r.bit?-logit:logit)*invln2; };
            add(0,bd);
            for(int ki=0;ki<K;++ki){
                auto it=kinds[ki].per.find(track);
                if(it==kinds[ki].per.end()){ fprintf(stderr,"no adapter %s %s\n",kinds[ki].name.c_str(),track.c_str()); exit(1); }
                float d=it->second.c;
                for(int k=0;k<64;++k) d+=it->second.u[k]*h2[k];
                add(1+ki,d);
                if(kinds[ki].has_pool){ float dp=kinds[ki].pool.c;
                    for(int k=0;k<64;++k) dp+=kinds[ki].pool.u[k]*h2[k];
                    add(1+K+ki,dp); } }
          }
          #pragma omp critical
          for(int si=0;si<NS;++si)
            for(auto& [id,v]:local[si]) ce[si][id]+=v; }
        total+=got;
        if(total%(chunk*20)<(long)chunk){fprintf(stderr,"%ld rows\n",total);fflush(stderr);} }
    fclose(f);
    auto admitted=[&](int si, std::map<std::string,std::pair<double,double>>* per){
        double cur=0,adm=0;
        for(auto& [id,c]:ce[si]){ auto& info=leaves[id];
            if(info.split!=split){fprintf(stderr,"bad split leaf %d\n",id);exit(1);}
            double a=fmin(info.current,28.0+c); cur+=info.current; adm+=a;
            if(per){ auto& t=(*per)[info.track]; t.first+=info.current; t.second+=a; } }
        return std::pair<double,double>(cur,adm); };
    std::map<std::string,std::pair<double,double>> gen_per;
    auto [cur,gen]=admitted(0,&gen_per);
    printf("GENERIC eval=%s: %+.4f%% tracks %zu rows %ld cur_bits %.1f\n",
           split.c_str(),(gen/cur-1)*100,gen_per.size(),total,cur);
    for(int ki=0;ki<K;++ki){
        std::map<std::string,std::pair<double,double>> per;
        auto [c2,adm]=admitted(1+ki,&per);
        double raw=0,ent=0; int wins=0;
        for(auto& [track,t]:per){ auto& h=kinds[ki].per[track];
            raw+=h.raw; ent+=h.ent;
            if(t.second+h.ent<gen_per[track].second-0.5) ++wins; }
        printf("VAL %s: pertrack gross %+.4fpp net_ent %+.4fpp net_raw %+.4fpp total_vs_current %+.4f%% wins %d/%zu charge_ent %.0f charge_raw %.0f\n",
               kinds[ki].name.c_str(),(adm-gen)/cur*100,(adm+ent-gen)/cur*100,
               (adm+raw-gen)/cur*100,(adm+ent)/cur*100-100,wins,per.size(),ent,raw);
        if(kinds[ki].has_pool){ auto [c3,padm]=admitted(1+K+ki,nullptr);
            printf("VAL %s pool: gross %+.4fpp net_ent %+.4fpp charge_ent %.0f\n",
                   kinds[ki].name.c_str(),(padm-gen)/cur*100,
                   (padm+kinds[ki].pool.ent-gen)/cur*100,kinds[ki].pool.ent); }
        fflush(stdout); }
    return 0;
}
