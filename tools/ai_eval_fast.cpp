// Fast exact-admission evaluator: GELU and softplus via dense
// linear-interpolation LUTs (max err ~1e-6), cross-validated
// against erff/torch numbers on validation before held-out use.
// Model bin: int32 nlayers; per layer int32 in,out; float
// W[out*in], b[out] (exported from ai_distill_train.py
// checkpoints; int8 variants are fake-quantized weights).
// Build: g++ -O3 -march=native -ffast-math -fopenmp -std=c++20
//   tools/ai_eval_fast.cpp -o /tmp/ai_eval_fast
// Usage: ai_eval_fast <eval.bin> <leaves.csv> <split> name:model.bin[,...] ...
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
struct Layer { int in, out; std::vector<float> w, b; };
struct Model { std::vector<Layer> layers; };
Model load_model(const char* path) {
    FILE* f = fopen(path, "rb"); if (!f) { perror(path); exit(1); }
    int32_t nl; if (fread(&nl,4,1,f)!=1) exit(1); Model m;
    for (int i=0;i<nl;++i){ Layer L; int32_t in,out;
        if(fread(&in,4,1,f)!=1||fread(&out,4,1,f)!=1) exit(1);
        L.in=in; L.out=out; L.w.resize((size_t)in*out); L.b.resize(out);
        if(fread(L.w.data(),4,L.w.size(),f)!=L.w.size()) exit(1);
        if(fread(L.b.data(),4,out,f)!=(size_t)out) exit(1);
        m.layers.push_back(std::move(L)); }
    fclose(f); return m;
}
// GELU LUT on [-10,10], step 1/1024
static float gelu_lut[20481];
static inline float gelu_fast(float x){
    if (x<=-10.f) { return 0.f; }
    if (x>=10.f) { return x; }
    float t=(x+10.f)*1024.f; int i=(int)t; float fr=t-i;
    return gelu_lut[i]+fr*(gelu_lut[i+1]-gelu_lut[i]);
}
// softplus(-|logit|)+max(logit,0) pieces: CE numerator LUT on logit [-40,40] step 1/512, bit=1: sp(-l), bit=0: sp(l)
static float sp_lut[40961]; // softplus(v) for v in [-40,40]
static inline float softplus_fast(float v){
    if (v<=-40.f) { return 0.f; }
    if (v>=40.f) { return v; }
    float t=(v+40.f)*512.f; int i=(int)t; float fr=t-i;
    return sp_lut[i]+fr*(sp_lut[i+1]-sp_lut[i]);
}
float delta(const Model& m, const float* x, float* b1, float* b2){
    const float* in=x; float* outs[2]={b1,b2};
    for (size_t li=0;li<m.layers.size();++li){
        const Layer& L=m.layers[li]; float* out=outs[li%2];
        for (int o=0;o<L.out;++o){
            const float* w=&L.w[(size_t)o*L.in]; float s=L.b[o];
            for (int i=0;i<L.in;++i) s+=w[i]*in[i];
            out[o]=(li+1<m.layers.size())?gelu_fast(s):s;
        }
        in=out;
    }
    return in[0];
}
struct Leaf{ std::string track,split; double current,enh; long n; };
int main(int argc,char**argv){
    if (argc < 5) {
        fputs("usage: ai_eval_fast <eval.bin> <leaves.csv> <split> name:model.bin[,...] ...\n", stderr);
        return 1;
    }
    for(int i=0;i<=20480;++i){ double x=-10.0+i/1024.0;
        gelu_lut[i]=(float)(0.5*x*(1.0+erf(x*0.7071067811865476))); }
    for(int i=0;i<=40960;++i){ double v=-40.0+i/512.0;
        sp_lut[i]=(float)(v>0?v+log1p(exp(-v)):log1p(exp(v))); }
    const char* eval_path=argv[1]; const char* leaves_path=argv[2];
    std::string split=argv[3];
    struct Spec{ std::string name; std::vector<Model> models; };
    std::vector<Spec> specs;
    for(int i=4;i<argc;++i){ std::string a=argv[i]; auto c=a.find(':');
        Spec sp; sp.name=a.substr(0,c); std::string rest=a.substr(c+1);
        size_t pos=0; while(true){ auto cm=rest.find(',',pos);
            sp.models.push_back(load_model(rest.substr(pos,cm-pos).c_str()));
            if (cm==std::string::npos) { break; }
            pos=cm+1; }
        specs.push_back(std::move(sp)); }
    std::unordered_map<int32_t,Leaf> leaves;
    FILE* lf=fopen(leaves_path,"r");
    if (!lf) { perror(leaves_path); return 1; }
    char line[1024];
    if(!fgets(line,sizeof line,lf)) return 1;
    while(fgets(line,sizeof line,lf)){ char* save=nullptr;
        char* tok=strtok_r(line,",",&save); if(!tok) continue;
        int32_t id=atoi(tok); Leaf info;
        info.track=strtok_r(nullptr,",",&save);
        info.split=strtok_r(nullptr,",",&save);
        strtok_r(nullptr,",",&save); info.n=atol(strtok_r(nullptr,",",&save));
        strtok_r(nullptr,",",&save); info.enh=atof(strtok_r(nullptr,",",&save));
        info.current=atof(strtok_r(nullptr,",",&save)); leaves[id]=info; }
    fclose(lf);
    std::vector<std::unordered_map<int32_t,double>> ce(specs.size());
    FILE* f=fopen(eval_path,"rb"); if(!f){perror(eval_path);return 1;}
    const size_t chunk=262144; std::vector<Row> block(chunk);
    long total=0; size_t got; const double invln2=1.0/log(2.0);
    while((got=fread(block.data(),sizeof(Row),chunk,f))>0){
        #pragma omp parallel
        { std::vector<std::unordered_map<int32_t,double>> local(specs.size());
          float x[64],buf1[128],buf2[128];
          #pragma omp for schedule(static)
          for(size_t i=0;i<got;++i){ const Row& r=block[i];
            for(int k=0;k<64;++k) x[k]=r.feat[k]/32.0f;
            double p=r.p/32768.0; double base=log(p/(1.0-p));
            for(size_t si=0;si<specs.size();++si){ double d=0;
              for(auto& m:specs[si].models) d+=delta(m,x,buf1,buf2);
              d/=specs[si].models.size(); float logit=(float)(base+d);
              double c=softplus_fast(r.bit?-logit:logit)*invln2;
              local[si][r.leaf]+=c; } }
          #pragma omp critical
          for(size_t si=0;si<specs.size();++si)
            for(auto& [id,v]:local[si]) ce[si][id]+=v; }
        total+=got;
        if(total%(chunk*20)<(long)chunk){fprintf(stderr,"%ld rows\n",total);fflush(stderr);} }
    fclose(f);
    for(size_t si=0;si<specs.size();++si){
        double cur=0,adm=0,enh=0; long res=0;
        std::map<std::string,std::pair<double,double>> per;
        for(auto& [id,c]:ce[si]){ auto it=leaves.find(id);
            if(it==leaves.end()||it->second.split!=split){
                fprintf(stderr,"bad leaf %d\n",id); return 1; }
            double a=fmin(it->second.current,28.0+c);
            cur+=it->second.current; adm+=a; enh+=it->second.enh;
            res+=it->second.n;
            auto& t=per[it->second.track]; t.first+=it->second.current; t.second+=a; }
        int wins=0; double best=1e9,worst=-1e9; std::string bt,wt;
        for(auto& [name,t]:per){ if(t.second<t.first-0.5) ++wins;
            double pct=(t.second/t.first-1)*100;
            if(pct<best){best=pct;bt=name;} if(pct>worst){worst=pct;wt=name;} }
        printf("RESULT %s eval=%s: %+.4f%% wins %d/%zu range %+.3f%% (%s) .. %+.3f%% (%s) bpr %.4f leaves %zu res %ld rows %ld\n",
            specs[si].name.c_str(),split.c_str(),(adm/cur-1)*100,wins,per.size(),
            best,bt.c_str(),worst,wt.c_str(),cur/res,ce[si].size(),res,total);
        fflush(stdout); }
    return 0;
}
