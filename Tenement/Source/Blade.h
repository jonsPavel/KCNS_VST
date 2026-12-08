#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
namespace home {
struct BladeSettings {
    bool on=false,external=false;
    float threshold[3]{-24,-26,-32},range[3]{3,3,3};
};
// Unity-peak bandpass subtraction in cascade. Detectors share a single
// envelope across channels. Nothing in this class allocates while playing.
struct Blade {
    static constexpr double pi=3.141592653589793;
    static constexpr double hz[3]={95,1850,7200},q[3]={1.1,1.35,1.65};
    struct Coeff{double b=0,a1=0,a2=0;};
    static Coeff design(int i,double fs){
        double w=2*pi*std::min(.44,hz[i]/std::max(1000.,fs));
        double alpha=std::sin(w)/(2*q[i]),r=1/(1+alpha);
        return {alpha*r,-2*std::cos(w)*r,(1-alpha)*r};
    }
    struct Filter{
        double s=0,t=0;
        float run(float x,const Coeff& c){
            double v=x*c.b,y=v+s;
            s=t-c.a1*y;t=-v-c.a2*y;
            return float(y);
        }
    };
    struct Stage {
        Coeff c;
        Filter signal[2],key[2];
        float energy=0,cut=0,target=0,pole=0,attack=0,release=0;
    };
    Stage bands[3];
    int phase=0;
    bool idle=true,external=false;
    void reset(){
        for(auto& b:bands){
            for(auto& f:b.signal)f={};
            for(auto& f:b.key)f={};
            b.energy=b.cut=b.target=0;
        }
        phase=0;idle=true;external=false;
    }
    void prepare(double fs){
        reset();
        auto pole=[fs](double ms){return float(-std::expm1(-1000./(ms*fs)));};
        for(int i=0;i<3;i++){
            auto& b=bands[i];b.c=design(i,fs);
            b.pole=pole(i==0?15:i==1?6:2);
            b.attack=pole(i==0?9:i==1?4:1.5);
            b.release=pole(i==0?145:i==1?90:55);
        }
    }
    static float response(float freq,double fs,const std::array<float,3>& cuts){
        auto z=std::polar(1.,-2*pi*std::min(double(freq)/fs,.499));
        double mag=1;
        for(int i=0;i<3;i++){
            auto c=design(i,fs);
            mag*=std::norm(1.-double(cuts[i])*c.b*(1.-z*z)/(1.+c.a1*z+c.a2*z*z));
        }
        return float(10*std::log10(std::max(mag,1.e-16)));
    }
    void process(float& l,float& r,float kl,float kr,bool connected,float amount,const BladeSettings& cfg){
        bool active=cfg.on&&amount>0&&(!cfg.external||connected);
        if(!active&&idle)return;
        if(external!=cfg.external){
            external=cfg.external;
            for(auto& b:bands){b.energy=0;b.target=0;for(auto& f:b.key)f={};}
        }
        idle=false;bool settled=true;
        for(int i=0;i<3;i++){
            auto& b=bands[i];
            float x=b.signal[0].run(l,b.c),y=b.signal[1].run(r,b.c);
            float u=external?b.key[0].run(kl,b.c):x,v=external?b.key[1].run(kr,b.c):y;
            b.energy+=b.pole*(std::max(u*u,v*v)-b.energy);
            if(!active)b.target=0;
            else if(!phase){
                float over=10.f*std::log10(std::max(b.energy,1.e-18f))-cfg.threshold[i];
                float knee=over<=-3?0:over>=3?over:(over+3)*(over+3)/12;
                float db=amount*std::min(cfg.range[i],knee*.5f);
                b.target=1.f-std::exp(-.11512925465f*db);
            }
            b.cut+=((b.target>b.cut||!active)?b.attack:b.release)*(b.target-b.cut);
            if(b.cut<1.e-6f&&b.target==0)b.cut=0;
            settled&=b.cut==0;
            l-=x*b.cut;r-=y*b.cut;
        }
        phase=(phase+1)&15;
        if(!active&&settled)reset();
    }
};
}
