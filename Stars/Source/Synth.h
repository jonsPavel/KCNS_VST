#pragma once
#include "Patch.h"
#include <cmath>
#include <cstdint>
#include <array>
#include <algorithm>
namespace prism {
namespace osc_detail {
inline float clip(float x, float lo=0.f, float hi=1.f) noexcept {
    return x>=lo ? (x<hi ? x : hi) : lo;
}
inline float wrap(float x) noexcept {return x-std::floor(x);}
constexpr float pi=3.14159265358979323846f;
struct Tables {
    static constexpr int n=1024, frames=9, levels=9;
    alignas(64) float data[levels][frames][n+1]{};
    static float coeff(int shape,int k) noexcept {
        float h=float(k);
        switch(shape){
          case 0:return k==1?1.f:0.f;
          case 1:return k==1?1.f:k==2?.65f:k==3?.38f:k==4?.49f:k==6?.12f:k==8?.19f:0.f;
          case 2:return k%2 ? ((k&2)?-1.f:1.f)/(h*h):0.f;
          case 4:return k%2 ? 1.f/h:0.f;
          case 3:return 1.f/h;
          case 5:return std::sin(.21f*pi*h)/h;
          case 8:return (k==1?.66f:0.f)+(.19f+std::cos(.55f*h)*.15f)/std::sqrt(h)*std::exp(-.018f*h);
          case 6:return k==1?.5f:k==5?.66f:k==7?.49f:k==11?.38f:k==13?.21f:k==23?.12f:0.f;
          default:return k==1?.72f: std::sin(h*2.76f)*(.9f*std::exp(-.15f*(h-4)*(h-4))+.62f*std::exp(-.06f*(h-11)*(h-11))+.38f*std::exp(-.02f*(h-22)*(h-22)));
        }
    }
    Tables() noexcept {
        float sine[n];
        for(int i=0;i<n;i++)sine[i]=float(std::sin(6.283185307179586*i/n));
        for(int j=0;j<frames;j++){
            float acc[n]{};
            int h=1;
            for(int level=0;level<levels;level++){
                for(;h<=(1<<level);h++){
                    const float c=coeff(j,h);
                    if(c!=0)for(int i=0;i<n;i++)acc[i]+=c*sine[(i*h)&(n-1)];
                }
                float peak=0,ss=0;
                for(float x:acc){ss+=x*x;peak=std::max(peak,std::abs(x));}
                const float scale=std::min(1.38f/peak,.65f/std::sqrt(ss/n));
                auto& dst=data[level][j];
                for(int i=0;i<n;i++)dst[i]=acc[i]*scale;
                dst[n]=dst[0];
            }
        }
    }
    static float sample(const float* table,float phase) noexcept {
        float x=phase*n; int i=int(x);
        float f=x-i; i&=n-1;
        return table[i]+(table[i+1]-table[i])*f;
    }
    static int band(float freq) noexcept {
        int b=0;while(b<levels-1 && freq*float(2<<b)<.46f)++b;return b;
    }
    float get(int b,float wt,float phase) const noexcept {
        float y=clip(wt)*(frames-1);
        int i=std::min(frames-2,int(y));
        const auto& a=data[b][i];const auto& c=data[b][i+1];
        float p=sample(a,phase);
        return p+(sample(c,phase)-p)*(y-i);
    }
};
inline const Tables& tables() noexcept {static const Tables t;return t;}
}
class Synth {
    using Tables=osc_detail::Tables;
    static float unit(float x)noexcept{return osc_detail::clip(x);}
    struct SVF {
        float x=0,y=0;
        float process(float in,float a1,float a2,float a3)noexcept{
            float v=in-y,b=a1*x+a2*v,low=y+a2*x+a3*v;
            x=2*b-x;y=2*low-y;
            return low;
        }
    };
    struct Pair {
        float a{},b{},da{},db{},pan{},l{},r{};
        int ba{},bb{};
    };
    struct Voice {
        bool active{},release{};
        int key{},count{},ctrl{};
        float noteHz{},velocity{},amp{},life{},attack{},releaseStep{},relGain{1},decay{1};
        float lfo{},low{},subStep{},bend{},lastL{},lastR{},tailL{},tailR{},fade{};
        float a1{},a2{},a3{},wtA{},wtB{},phaseMod{},mix{},noise{},sub{};
        float fadeB{},orbitDepth{},orbitPhase{};
        std::uint32_t rng{};
        Patch sm{};
        SVF L{},R{};
        Pair pair[5]{};
    };
    Voice bank[16]{};
    const Tables* table=&osc_detail::tables();
    float inv=1.f/48000.f,bend=0,smooth=.033f,kill=.01f;
    static float semis(float st)noexcept{return std::exp2(st/12.f);}
    void update(Voice& v,const Patch& p)noexcept{
        using namespace osc_detail;
        auto& s=v.sm;
        auto ramp=[&](float& x,float y){x+=smooth*(unit(y)-x);};
        ramp(s.a,p.a);ramp(s.b,p.b);ramp(s.mix,p.mix);ramp(s.detune,p.detune);
        ramp(s.fine,p.fine);ramp(s.fm,p.fm);ramp(s.sub,p.sub);ramp(s.noise,p.noise);
        ramp(s.scan,p.scan);ramp(s.rate,p.rate);ramp(s.depth,p.depth);
        ramp(s.sustain,p.sustain);ramp(s.cut,p.cut);ramp(s.res,p.res);ramp(s.env,p.env);
        v.bend+=smooth*(bend-v.bend);
        float root=v.noteHz*inv*semis(v.bend);
        float target=std::round(unit(p.oct)*48)-24;
        s.oct+=smooth*(target-s.oct);
        float pitch=s.oct+s.fine-.5f;
        v.orbitDepth+=smooth*(orbitTarget-v.orbitDepth);
        if(v.orbitDepth>1.e-6f) {
            v.orbitPhase=wrap(v.orbitPhase+8.f*inv*(.117f+.0091f*(v.key%11)));
            pitch+=v.orbitDepth*Tables::sample(table->data[0][0],v.orbitPhase)*1.0878566f;
        }
        float ratio=semis(pitch);
        float mod=Tables::sample(table->data[0][0],v.lfo)*1.0878566f;
        v.lfo=wrap(v.lfo+inv*8.f*(.05f+15.f*s.rate*s.rate));
        v.wtA=unit(s.a+.35f*s.scan*mod);v.wtB=unit(s.b-.35f*s.scan*mod);
        v.noise=.61f*s.noise;v.sub=.75f*s.sub;v.mix=s.mix;
        v.subStep=std::min(.45f,root*.5f);
        float maxF=root*std::max(1.f,ratio);
        v.phaseMod=.30f*s.fm*s.fm*unit(1.f-maxF*5.f);
        v.fadeB=unit((.456f-root*ratio)*20.f);
        float spread=semis(.40f*s.detune)-1;
        for(int k=0;k<v.count;k++){
            auto& q=v.pair[k];
            q.da=std::min(.45f,root*(1+spread*q.pan));
            q.db=std::min(.45f,root*ratio*(1+spread*q.pan));
            q.ba=Tables::band(q.da+v.phaseMod*2*q.db);
            q.bb=Tables::band(q.db);
        }
        float hz=30*std::exp2(9.22881869f*s.cut+5.f*s.env*v.amp+3.f*s.depth*mod);
        float g=std::tan(pi*std::min(hz*inv,.436f)),k=1.72f-1.50f*s.res;
        v.a1=1/(1+g*(g+k));v.a2=g*v.a1;v.a3=g*v.a2;
        v.ctrl=8;
    }
public:
    float orbitTarget=0;
    static float wave(float position,float phase01)noexcept{
        return osc_detail::tables().get(8,position,osc_detail::wrap(phase01));
    }
    void prepare(double sr)noexcept{
        inv=1.f/osc_detail::clip(float(sr),8000,768000);
        smooth=1.f-std::exp(-8.f*inv/.006f);kill=inv/.003f;
        reset();
    }
    void reset()noexcept{for(auto& v:bank)v=Voice{};bend=0;}
    void pitchBend(float semitones)noexcept{bend=osc_detail::clip(semitones,-24,24);}
    void noteOn(int midi,float velocity,const Patch& p)noexcept{
        if(!(velocity>0)){noteOff(midi);return;}
        auto* pick=&bank[0];float best=1e9f;
        for(auto& v:bank){
            if(!v.active){pick=&v;break;}
            float weight=v.amp*v.velocity+(v.release?0.f:1.f)+(v.life<.008f?.3f:0.f)-.01f*unit(v.life);
            if(weight<best){best=weight;pick=&v;}
        }
        auto& v=*pick;float l=v.active?v.lastL:0,r=v.active?v.lastR:0;
        v=Voice{};v.active=true;v.fade=1;v.tailL=l;v.tailR=r;
        v.key=std::clamp(midi,0,127);v.bend=bend;v.sm=p;
        v.sm.oct=std::round(unit(p.oct)*48)-24;
        v.rng=0x6af47819u^(std::uint32_t(v.key+1)*0x56b32c19u);
        v.noteHz=440.f*semis(float(v.key-69));
        v.count=1+int(unit(p.unison)*4+.5f);
        v.velocity=.275f*unit(velocity);
        float norm=1/std::sqrt(float(v.count));
        for(int k=0;k<v.count;k++){
            auto& q=v.pair[k];q.pan=v.count==1?0.f:(2.f*k/(v.count-1)-1);
            q.l=norm*std::sqrt(1-.73f*q.pan);q.r=norm*std::sqrt(1+.73f*q.pan);
            q.a=osc_detail::wrap(.27f*q.pan);q.b=osc_detail::wrap(.19f*q.pan);
        }
        v.attack=inv/(.002f+4.f*p.attack*p.attack);
        v.decay=std::exp(-5.f*inv/(.01f+3.f*p.decay*p.decay));
        v.releaseStep=inv/(.015f+6.f*p.release*p.release);
    }
    void noteOff(int midi)noexcept{
        for(auto& v:bank)if(v.active&&v.key==midi&&!v.release){
            v.release=true;v.relGain=1;
        }
    }
    void render(float* L,float* R,int n,const Patch& p)noexcept{
        using namespace osc_detail;
        for(auto& v:bank)if(v.active)for(int i=0;i<n;i++){
            if(!v.ctrl)update(v,p);
            --v.ctrl;
            if(v.release){
                v.relGain-=v.releaseStep;
                if(v.relGain<=0){v.active=false;break;}
            }else if(v.attack>0){
                v.amp+=v.attack;
                if(v.amp>=1){v.amp=1;v.attack=0;}
            }else v.amp=v.sm.sustain+(v.amp-v.sm.sustain)*v.decay;
            float l=0,r=0;
            for(int j=0;j<v.count;j++){
                auto& q=v.pair[j];
                float b=table->get(q.bb,v.wtB,q.b);
                float a=table->get(q.ba,v.wtA,wrap(q.a+b*v.phaseMod));
                float wt=a+v.mix*v.fadeB*(b-a);
                l+=q.l*wt;r+=q.r*wt;
                q.a+=q.da;if(q.a>=1)q.a-=1;
                q.b+=q.db;if(q.b>=1)q.b-=1;
            }
            auto& x=v.rng;x^=x<<13;x^=x>>17;x^=x<<5;
            float extra=v.sub*Tables::sample(table->data[0][0],v.low)+v.noise*(float(x>>8)*(1.f/8388608.f)-1);
            v.low+=v.subStep;if(v.low>=1)v.low-=1;
            float vol=v.velocity*v.amp*v.relGain*v.relGain;
            l=vol*v.L.process(l+extra,v.a1,v.a2,v.a3)+v.tailL*v.fade;
            r=vol*v.R.process(r+extra,v.a1,v.a2,v.a3)+v.tailR*v.fade;
            if(!std::isfinite(l)||!std::isfinite(r)){v.active=false;break;}
            v.fade=std::max(0.f,v.fade-kill);v.life+=inv;
            v.lastL=l;v.lastR=r;L[i]+=l;R[i]+=r;
        }
    }
};
} // namespace prism
