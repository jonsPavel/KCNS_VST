#pragma once
#include "Blade.h"
#include "Core.h"
namespace home {
struct WhisperConfig {
    bool on=false;
    float threshold=-32,range=5,guard=.8f;
};
// Stereo-linked split-band de-esser. Detector and subtraction use the same
// unity-peak band. No lookahead or buffering of the audio path.
struct Whisper {
    Blade::Coeff band{};
    Blade::Filter split[2]{};
    float delay[2][64]{};
    int pos=0,lag=1,phase=0;
    float power=0,full=0,yy=0,xy=0,xx=0;
    float cut=0,target=0,score=0,mix=0;
    float avg=0,attack=0,release=0,ramp=0;
    bool idle=true;
    void reset(){
        for(auto& f:split)f={};
        for(auto& row:delay)for(float& v:row)v=0;
        pos=phase=0;power=full=yy=xy=xx=cut=target=score=mix=0;idle=true;
    }
    void prepare(double fs){
        reset();fs=std::max(1000.,fs);
        double w=2*Blade::pi*std::min(.40,6200./fs),a=std::sin(w)/(2*1.03),r=1/(1+a);
        band={a*r,-2*std::cos(w)*r,(1-a)*r};
        lag=std::clamp(int(std::round(fs/24000.)),1,31);
        auto pole=[fs](double ms){return float(-std::expm1(-1000./(fs*ms)));};
        avg=pole(4);attack=pole(1.6);release=pole(49);ramp=float(1./(.004*fs));
    }
    // Command thread only. Estimate an input threshold from the upper tail
    // of active vocal frames. Ambiguous / very short captures keep the setting.
    static float learn(const Stats& s,float previous){
        if((s.role!=Lead&&s.role!=Double)||s.n<10)return previous;
        std::array<float,N> levels{};int n=0;
        for(int i=0;i<s.n;i++){
            const auto& f=s.f[i];float total=0;
            for(float z:f.bands)total+=z;
            float hi=f.bands[11]+f.bands[12]+f.bands[13];
            if(hi>.16f*total&&hi>1.e-6f)levels[n++]=hi;
        }
        if(n<4)return previous;
        int k=(n-1)*9/10;
        std::nth_element(levels.begin(),levels.begin()+k,levels.begin()+n);
        return std::clamp(10.f*std::log10(levels[k])-8.f,-46.f,-16.f);
    }
    void process(float& l,float& r,float amount,const WhisperConfig& cfg,bool audition,bool deferMonitor=false){
        bool active=cfg.on&&amount>0;
        if(!active&&idle)return;
        idle=false;
        float x=split[0].run(l,band),y=split[1].run(r,band);
        float u=x+delay[0][(pos+64-2*lag)&63],v=y+delay[1][(pos+64-2*lag)&63];
        float m=delay[0][(pos+64-lag)&63],n=delay[1][(pos+64-lag)&63];
        delay[0][pos]=x;delay[1][pos]=y;pos=(pos+1)&63;
        full+=avg*(std::max(l*l,r*r)-full);
        power+=avg*(std::max(x*x,y*y)-power);
        yy+=avg*(u*u+v*v-yy);xy+=avg*(u*m+v*n-xy);xx+=avg*(m*m+n*n-xx);
        if(!active)target=score=0;
        else if(!phase){
            // A sinusoid satisfies y[t]+y[t-2d] = a*y[t-d]. Least squares
            // error rejects a sustained bright partial, even a stereo one.
            float error=std::max(0.f,yy-xy*xy/(xx+1.e-20f))/(xx+1.e-20f);
            float noise=sat((error-.014f)/.18f);
            float focus=sat((power/(full+1.e-20f)-.045f)/.25f);
            score=focus*(1.f-cfg.guard*(1.f-noise));
            float over=10.f*std::log10(std::max(1.e-18f,power))-cfg.threshold;
            float knee=over<=-2?0:over>=2?over:(over+2)*(over+2)/8;
            float db=amount*score*std::min(cfg.range,.7f*knee);
            target=1.f-std::exp(-.11512925465f*db);
        }
        phase=(phase+1)&15;
        cut+=((target>cut||!active)?attack:release)*(target-cut);
        if(target==0&&cut<1.e-6f)cut=0;
        float dest=active&&audition?1.f:0.f;
        mix+=std::clamp(dest-mix,-ramp,ramp);
        // Complementary difference audition, with a short crossfade.
        float dl=x*cut,dr=y*cut;
        if(deferMonitor){l-=dl;r-=dr;}
        else {l=(l-dl)*(1-mix)+dl*mix;r=(r-dr)*(1-mix)+dr*mix;}
        if(!active&&cut==0&&mix==0)reset();
    }
};
}
