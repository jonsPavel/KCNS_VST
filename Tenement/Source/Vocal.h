#pragma once
#include "Modules.h"
#include "Whisper.h"
namespace home::vocal {
// Dry, Breath, Whisper and their series combination at two intensities.
// Analyse raw input only. Trial audio never goes into the monitor or project.
constexpr int paths=9;
inline bool whisperFirst(int id){return id==7||id==8;}
inline int profile(int id){return id==7?3:id==8?6:id;}
inline bool eligible(int role){return role==Lead||role==Double;}
inline Rack breath(int id){
    id=profile(id);
    Rack r;r.comp=id==1||id==3||id==4||id==6;
    r.threshold=id>3?-26.f:-22.f;r.ratio=id>3?2.f:1.6f;return r;
}
inline WhisperConfig whisper(int id){
    id=profile(id);
    return {id==2||id==3||id==5||id==6,id>3?-37.f:-33.f,id>3?4.f:2.5f,1.f};
}
struct Power{float level=0,high=0,peak=0;};
struct Row {std::array<Power,paths> p{};};
struct Decision{
    int id=-1,frames=0,bright=0;
    float spread=0,score=0,makeup=0;
    std::array<float,paths> contrast{},focus{},loss{},spill{},merit{};
};
inline float db(double x){return float(10*std::log10(std::max(x,1.e-15)));}
inline Decision choose(const Row* rows,int n){
    Decision d;if(n<25)return d;
    float peak=0;
    for(int i=0;i<n;i++)peak=std::max(peak,rows[i].p[0].level);
    float floor=std::max(1.e-7f,peak*.002f);
    std::vector<float> levels;levels.reserve(n);
    for(int i=0;i<n;i++)if(rows[i].p[0].level>=floor)levels.push_back(rows[i].p[0].level);
    d.frames=int(levels.size());if(d.frames<25)return d;
    d.id=0;std::sort(levels.begin(),levels.end());
    float mid=levels[4*d.frames/10],top=levels[9*d.frames/10];
    d.spread=db(top/mid);
    std::array<float,paths> peaks{};
    int loud=0,body=0,normal=0;
    std::array<double,paths> hi{},lo{},tone{},clear{},energy{};
    for(int i=0;i<n;i++){
        auto& p=rows[i].p;
        for(int k=0;k<paths;k++)peaks[k]=std::max(peaks[k],p[k].peak);
        auto base=p[0];if(base.level<floor)continue;
        float share=base.high/base.level;
        bool s=share>.32f&&base.high>1.e-5f;
        bool vowel=share<.17f;
        bool strong=vowel&&base.level>=top,plain=vowel&&base.level<=mid;
        loud+=strong;body+=plain;normal+=vowel;d.bright+=s;
        for(int k=0;k<paths;k++){
            auto v=p[k];
            energy[k]+=v.level;
            float drop=db(base.level)-db(v.level);
            float tilt=db(base.high)-db(v.high)-drop;
            if(strong)hi[k]+=drop;
            if(plain)lo[k]+=drop;
            if(s)tone[k]+=tilt;
            if(vowel)clear[k]+=std::abs(tilt);
        }
    }
    for(int k=1;k<paths;k++){
        d.contrast[k]=float(hi[k]/std::max(1,loud)-lo[k]/std::max(1,body));
        d.focus[k]=float(tone[k]/std::max(1,d.bright));
        d.spill[k]=float(clear[k]/std::max(1,normal));
        d.loss[k]=db(energy[0]/std::max(1.e-15,energy[k]));
        bool c=breath(k).comp,w=whisper(k).on;
        // Demand evidence for each stage. Uniform attenuation earns no credit.
        if(c&&(d.spread<4||loud<3||body<6||d.contrast[k]<.35f||d.contrast[k]>3))continue;
        if(w&&(d.bright<4||normal<12||d.bright*3>d.frames||d.focus[k]<.3f||d.spill[k]>.35f))continue;
        if(d.loss[k]>1.6f||!std::isfinite(d.loss[k]))continue;
        float gain=c?std::min(d.contrast[k],1.4f)-.18f:0;
        if(w)gain+=std::min(d.focus[k],1.45f)-.14f;
        d.merit[k]=gain-.45f*d.loss[k]-.8f*d.spill[k];
        if(d.merit[k]>d.score+.05f){d.id=k;d.score=d.merit[k];}
    }
    if(breath(d.id).comp){
        float safe=20*std::log10(.85f/std::max(.001f,peaks[d.id]));
        d.makeup=.01f*std::floor(100*std::max(0.f,std::min({1.5f,safe,d.loss[d.id]})));
    }
    return d;
}
struct Match {
    // At high rates a float step can round away before reaching unity.
    double gain=1;
    float target=1;
    void configure(float amount,float db,bool comp){
        target=comp?std::pow(10.f,.05f*sat(amount)*std::clamp(db,0.f,1.5f)):1.f;
    }
    void process(float& l,float& r,float pole){
        gain+=pole*(target-gain);
        if(std::abs(gain-target)<.00005f)gain=target;
        l*=float(gain);r*=float(gain);
    }
};
struct Probe {
    std::vector<Row> rows;
    std::atomic<int> published{0},pass{0};
    Modules comps[4];Whisper esses[4];
    Blade::Filter split[paths][2]{};
    Row current{};int tick=-1,samples=0;
    void reserve(){if(rows.empty())rows.resize(N);}
    void begin(double fs,int generation){
        published=0;current={};tick=-1;samples=0;
        for(auto& m:comps)m.prepare(fs);
        for(auto& w:esses)w.prepare(fs);
        for(auto& pair:split)for(auto& f:pair)f={};
        pass.store(generation);
    }
    void finish(){
        int idx=published.load(std::memory_order_relaxed);
        if(!samples||idx>=int(rows.size()))return;
        for(auto& v:current.p){v.level/=samples;v.high/=samples;}
        rows[idx]=current;current={};samples=0;published.store(idx+1,std::memory_order_release);
    }
    void observe(int j,float l,float r){
        auto& p=current.p[j];
        p.peak=std::max({p.peak,std::abs(l),std::abs(r)});
        p.level+=.5f*(l*l+r*r);
        float a=split[j][0].run(l,esses[0].band),b=split[j][1].run(r,esses[0].band);
        p.high+=.5f*(a*a+b*b);
    }
    void push(int t,float l,float r){
        if(t<0||published.load(std::memory_order_relaxed)>=N)return;
        if(t!=tick){finish();tick=t;}
        ++samples;observe(0,l,r);
        for(int j=0;j<2;j++){
            int k=1+j*3;
            float a=l,b=r,c=l,d=r;
            comps[j].process(a,b,1,breath(k));observe(k,a,b);
            esses[j*2].process(c,d,1,whisper(k+1),false);observe(k+1,c,d);
            // Reuse the standalone de-esser output, with independent compressor memory.
            comps[j+2].process(c,d,1,breath(7+j));observe(7+j,c,d);
            esses[j*2+1].process(a,b,1,whisper(k+2),false);observe(k+2,a,b);
        }
    }
    Decision result(int generation)const{
        if(generation<=0||pass.load()!=generation)return {};
        return choose(rows.data(),published.load(std::memory_order_acquire));
    }
};
}
