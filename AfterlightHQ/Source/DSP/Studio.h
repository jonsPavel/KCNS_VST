#pragma once
#include "Lamp.h"
#include "LampRate.h"
#include "IronCore.h"
#include "LoadedCore.h"
#include <array>
#include <utility>
// Symmetric Blackman-windowed half band. Center is the only even tap.
// N odd-phase taps give exactly N base samples of round-trip delay.
template<int N> struct HalfBand {
    std::array<double,N> coeff{};
    double up[2*N]{}, even[2*N]{}, odd[2*N]{};
    int i=0,j=0;
    void prepare(){
        double total=0;
        for(int k=0;k<N;k++){
            const double pi=3.141592653589793, t=pi*(2*k+1)/N;
            int m=2*k+1-N;
            coeff[k]=std::sin(.5*pi*m)/(.5*pi*m)*(.42-.5*std::cos(t)+.08*std::cos(2*t));
            total+=coeff[k];
        }
        for(auto& v:coeff)v/=total;
    }
    double dot(const double* z) const noexcept {
        double a=0,b=0;
        for(int k=0;k<N/2;k+=2){
            a+=coeff[k]*(z[k]+z[N-1-k]);
            b+=coeff[k+1]*(z[k+1]+z[N-2-k]);
        }
        return a+b;
    }
    std::pair<double,double> interpolate(double x) noexcept {
        if(--i<0)i=N-1;
        up[i]=up[i+N]=x;
        return {up[i+N/2],dot(up+i)};
    }
    double decimate(double a,double b) noexcept {
        const double v=dot(odd+j);
        if(--j<0)j=N-1;
        even[j]=even[j+N]=a;odd[j]=odd[j+N]=b;
        return .5*(even[j+N/2]+v);
    }
};
template<int N> struct Align {
    double buf[N]{};int i=0;
    double next(double x) noexcept {double y=buf[i];buf[i]=x;if(++i==N)i=0;return y;}
};
struct StudioLamp {
    static constexpr int latency=56;
    LoadedCore loaded;bool loadedActive=false,slept=false;
    IronCore core;bool wasIron=false;HalfBand<48> ironFilter;
    HalfBand<48> first;HalfBand<16> second;
    Align<16> pad;
    LampRate<4> eight;
    LampRate<8> sixteen;
    double weights[3]{1.,0.,0.},startWeights[3]{};
    int target=-1,prime=0,fade=0,fadeLength=1;
    void select(int q,double fs) noexcept {
        if(q==target)return;
        if(target<0){
            for(int i=0;i<3;++i)weights[i]=i==q?1.:0.;
            prime=fade=0;
        }else{
            for(int i=0;i<3;++i)startWeights[i]=weights[i];
            prime=weights[q]==0.?std::max(32,int(.002*fs)):0;
            fade=fadeLength=std::max(1,int(.006*fs));
        }
        target=q;
    }
    Align<latency> direct,dry;
    double dc=0,blend=0;int warm=0,flush=0;bool fresh=true;
    // Complementary TPT split. Each rate has its own state, including during HQ changes.
    struct Band {
        double coeff=0.,s=0.;
        void prepare(double hz) noexcept {
            const double g=std::tan(3.141592653589793*600./hz);
            coeff=g/(1.+g);
        }
        double tick(double x) noexcept {
            const double v=(x-s)*coeff,low=s+v;
            s=low+v;return low;
        }
    } two,four;
    void prepare(double fs=48000.){*this={};loaded.prepare(2.*fs);ironFilter.prepare();first.prepare();second.prepare();two.prepare(2*fs);four.prepare(4*fs);eight.prepare(fs);sixteen.prepare(fs);}
    double tick(double x,double drive,double bias,double fs,double tube,bool high,double iron=0.,double split=0.,int qMode=0,double loadMix=0.) noexcept {
        const double straight=direct.next(x);
        if(fresh){blend=high?1.:0.;fresh=false;}
        if(tube>0.||iron>0.)flush=128;
        else if(flush){--flush;x=0.;}
        else {dc=0;warm=0;two.s=four.s=eight.state=sixteen.state=0.;return straight;}
        if(tube<=0.&&!slept){
            std::fill_n(second.up,32,0.);std::fill_n(second.even,32,0.);std::fill_n(second.odd,32,0.);
            second.i=second.j=warm=0;eight.clearHistory();sixteen.clearHistory();
            two.s=four.s=dc=0.;slept=true;
        }
        if(tube>0.&&slept){slept=false;target=-1;blend=high?1.:0.;}
        select(qMode,fs);
        if(prime>0)--prime;
        else if(fade>0){
            const double t=1.-double(--fade)/fadeLength;
            for(int i=0;i<3;++i)weights[i]=std::lerp(startWeights[i],i==target?1.:0.,t);
        }
        const double b=2*bias-1;
        auto sat=[&](double z){return Lamp::triode(z*drive,b)/drive;};
        auto shape=[&](double z,double low){
            if(split<=0.)return sat(z);
            const double separate=sat(low)+sat(z-low);
            return split>=1.?separate:std::lerp(sat(z),separate,split);
        };
        const auto [a,c]=first.interpolate(x);
        auto original=[&](double z,double aligned){
           const double low=two.tick(aligned);
           if(!high && blend==0.){warm=0;four.s=two.s;return shape(aligned,low);}
           auto [p,q]=second.interpolate(z);
           const double lp=four.tick(p);
           const double lq=four.tick(q);
           const double y=second.decimate(shape(p,lp),shape(q,lq));
           if(warm<40)++warm;
           if(!high||warm==40)blend=std::clamp(blend+(high?1.:-1.)/(.024*fs),0.,1.);
           return blend==1.?y:std::lerp(shape(aligned,low),y,blend);
        };
        auto inner=[&](double z,double& ref){
            ref=pad.next(z);
            if(tube<=0.)return 0.;
            if(!fade && !prime){
                if(target==0)return original(z,ref);
                if(target==1)return eight.tick(z,shape);
                return sixteen.tick(z,shape);
            }
            double v=0.;
            if(weights[0]>0.||target==0)v+=weights[0]*original(z,ref);
            if(weights[1]>0.||target==1)v+=weights[1]*eight.tick(z,shape);
            if(weights[2]>0.||target==2)v+=weights[2]*sixteen.tick(z,shape);
            return v;
        };
        double ar,cr;
        const double p=inner(a,ar),q=inner(c,cr);
        // The residual uses the existing 2x time grid in both quality modes.
        double extra=0.;
        if(iron>0.){
            const double d=std::max(1.,iron);
            const double ia=std::lerp(ar,p,tube),ib=std::lerp(cr,q,tube);
            double u=core.residual(ia,d,.5/fs),v=core.residual(ib,d,.5/fs);
            if(loadMix>0.){
                u+=loadMix*loaded.tick(ia,d);v+=loadMix*loaded.tick(ib,d);loadedActive=true;
            }else if(loadedActive){loaded.reset();loadedActive=false;}
            extra=std::min(1.,iron)*ironFilter.decimate(u,v);
            wasIron=true;
        }else if(wasIron){
            core={};loaded.reset();loadedActive=false;wasIron=false;
            std::fill_n(ironFilter.even,96,0.);
            std::fill_n(ironFilter.odd,96,0.);
            ironFilter.j=0;
        }
        const double y=first.decimate(p,q);
        dc+=(12.56637061435917/fs)*(y-dc);
        return std::lerp(straight,y-dc,tube)+extra;
    }
};
// Preserve the outline of a phrase without classifying or recording the voice.
struct Phrasing {
    double fast=0,syllable=0,body=0,slowGR=0,k[4]{};
    void prepare(double fs){
        *this={};double t[]={.004,.075,.55,1.4};
        for(int i=0;i<4;++i) k[i]=-std::expm1(-1./(fs*t[i]));
    }
    double tick(double key,double gr,double amount) noexcept {
        double e=std::min(16.,key*key);
        fast+=k[0]*(e-fast);syllable+=k[1]*(e-syllable);
        body+=k[2]*(e-body); slowGR+=k[3]*(std::max(0.,gr)-slowGR);
        const double onset=std::clamp((fast-1.6*syllable)/(fast+syllable+1e-6),0.,1.);
        const double phrase=std::clamp((body-.7*syllable)/(body+syllable+1e-6),0.,1.);
        const double restore=.38*onset*gr+(.32+.30*phrase)*std::min(slowGR,gr);
        return gr-amount*std::clamp(restore,0.,std::min(4.,.65*std::max(0.,gr)));
    }
};
