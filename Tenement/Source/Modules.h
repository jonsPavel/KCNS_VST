#pragma once
#include <algorithm>
#include <cmath>
#include <complex>

namespace home {

struct Rack {
    float low=0, mid=0, high=0, threshold=-18, ratio=2, width=1;
    bool eq=false, comp=false, field=false;
};

// Three minimum-phase EQ stages, linked dynamics, then stereo width.
// Audio-thread state is private to one track. Copy meter values out once per block.
struct Modules {
    float gr=0, detectorDb=-120, correlation=0;

    void prepare(double rate) noexcept {
        fs=std::isfinite(rate) ? std::clamp(rate, 1000., 1536000.) : 48000.;
        rampSamples=std::max(1, int(fs*.012));
        rmsPole=pole(.008); attack=pole(.006); release=pole(.110);
        meterPole=pole(.150);
        for (int i=0;i<3;++i) basis[i]=frequency(i,fs);
        reset();
    }
    void reset() noexcept {
        for (int i=0;i<3;++i) {
            eq[i]={};
            eq[i].c=coeff(i,basis[i],0);
        }
        gr=correlation=power=ll=rr=lr=0; detectorDb=-120;
        gain=desiredGain=1; widthAdjust={}; phase=0; active=false;
    }
    // Static graphs share the actual coefficient and knee laws. No audio state access.
    static float responseDb(float hz,double rate,float amount,const Rack& rack) noexcept {
        if (!rack.eq || amount<=0 || rate<1000) return 0;
        const auto z=std::polar(1.,-2*pi*std::clamp(double(hz),0.,rate*.5)/rate);
        double mag2=1;
        const float db[]={rack.low,rack.mid,rack.high};
        for (int i=0;i<3;++i) {
            const auto c=coeff(i,frequency(i,rate),safe(db[i],-6,6)*safe(amount,0,1));
            mag2*=std::norm(c.b0+z*(c.b1+z*c.b2))/std::norm(1.+z*(c.a1+z*c.a2));
        }
        return float(10*std::log10(mag2));
    }
    static float reductionDb(float inputDb,float amount,const Rack& rack) noexcept {
        if (!rack.comp) return 0;
        float over=inputDb-safe(rack.threshold,-42,0);
        float knee=over<=-3 ? 0.f : over>=3 ? over : (over+3)*(over+3)/12;
        return safe(amount,0,1)*(1.f-1.f/safe(rack.ratio,1,6))*knee;
    }
    void process(float& l,float& r,float amount,const Rack& rack) noexcept {
        if (!std::isfinite(l) || std::abs(l)>1e8f) l=0;
        if (!std::isfinite(r) || std::abs(r)>1e8f) r=0;
        if (!phase) {
            const float q=safe(amount,0,1);
            const float w=rack.eq ? q : 0;
            eq[0].target(0,basis[0],w*safe(rack.low,-6,6),rampSamples);
            eq[1].target(1,basis[1],w*safe(rack.mid,-6,6),rampSamples);
            eq[2].target(2,basis[2],w*safe(rack.high,-6,6),rampSamples);
            widthAdjust.target(rack.field ? q*(safe(rack.width,0,1.6f)-1) : 0.f,rampSamples);
            active=rack.comp && q>0 && rack.ratio>1;
        }
        for (auto& section:eq) section.run(l,r);
        power+=rmsPole*(std::max(l*l,r*r)-power);
        if (power<1.e-24f) power=0;
        if (!phase) {
            detectorDb=10.f*std::log10(std::max(power,1.e-12f));
            const float attenuation=active ? reductionDb(detectorDb,amount,rack) : 0;
            desiredGain=attenuation>0 ? std::exp(-.11512925465f*attenuation) : 1.f;
        }
        if (gain!=desiredGain) {
            gain+=((desiredGain<gain || !active) ? attack : release)*(desiredGain-gain);
            if (std::abs(desiredGain-gain)<.000001) gain=desiredGain;
        }
        if (gain!=1) { l*=float(gain); r*=float(gain); }
        float delta=.5f*(l-r)*widthAdjust.next();
        if (delta!=0) { l+=delta; r-=delta; }
        ll+=meterPole*(l*l-ll); rr+=meterPole*(r*r-rr); lr+=meterPole*(l*r-lr);
        if (!phase) {
            gr=gain==1 ? 0.f : -20.f*std::log10(float(gain));
            correlation=ll>1e-15f && rr>1e-15f ?
                std::clamp(lr/std::sqrt(ll*rr),-1.f,1.f) : 0.f;
            if (ll+rr<1.e-24f) ll=rr=lr=0;
        }
        phase=(phase+1)&15;
    }
private:
    static constexpr double pi=3.14159265358979323846;
    static float safe(float v,float lower,float upper) noexcept {
        return std::isfinite(v) ? std::clamp(v,lower,upper) : lower;
    }
    struct Basis {double cosw=1,sinw=0;};
    struct Coeff {double b0=1,b1=0,b2=0,a1=0,a2=0;};
    static Basis frequency(int band,double rate) noexcept {
        constexpr double f[]={160,1800,7000};
        const double w=2*pi*std::min(f[band]/rate,.44);
        return {std::cos(w),std::sin(w)};
    }
    // RBJ Audio EQ Cookbook, bell Q=.85, shelves S=1. Double precision at low cutoffs.
    static Coeff coeff(int band,Basis f,double db) noexcept {
        const double A=std::exp(db*.05756462732485114), c=f.cosw;
        if (band==1) {
            const double a=f.sinw/1.7, k=1/(1+a/A);
            return {(1+a*A)*k,-2*c*k,(1-a*A)*k,-2*c*k,(1-a/A)*k};
        }
        const double s=band==0 ? 1. : -1., p=A+1,m=A-1, u=std::sqrt(2*A)*f.sinw;
        const double b=p-s*m*c, a=p+s*m*c, k=1/(a+u);
        return {A*(b+u)*k,2*A*(s*m-p*c)*k,A*(b-u)*k,-2*(s*m+p*c)*k,(a-u)*k};
    }
    struct Ramp {
        float value=0,step=0,end=0;
        int left=0;
        void target(float v,int n) noexcept {
            if (v!=end) { end=v;step=(v-value)/n;left=n; }
        }
        float next() noexcept {
            if (left>0) value=--left ? value+step : end;
            return value;
        }
    };
    struct Section {
        struct History {
            double x1=0,x2=0,y1=0,y2=0;
            void run(float& in,const Coeff& c,bool dry) noexcept {
                const double y=dry ? double(in) : c.b0*in+c.b1*x1+c.b2*x2-c.a1*y1-c.a2*y2;
                x2=x1;x1=in;y2=y1;y1=std::abs(y)<1e-30 ? 0. : y;
                if (!dry) in=float(y1);
            }
        } l,r;
        Coeff c,end,step;
        float db=0;
        int left=0;
        void target(int band,Basis f,float v,int n) noexcept {
            if (db==v) return;
            db=v;end=coeff(band,f,v);left=n;
            step={(end.b0-c.b0)/n,(end.b1-c.b1)/n,(end.b2-c.b2)/n,
                  (end.a1-c.a1)/n,(end.a2-c.a2)/n};
        }
        void run(float& a,float& b) noexcept {
            if (left>0) {
                if (--left==0) c=end;
                else { c.b0+=step.b0;c.b1+=step.b1;c.b2+=step.b2;c.a1+=step.a1;c.a2+=step.a2; }
            }
            const bool dry=!left && db==0;
            l.run(a,c,dry);r.run(b,c,dry);
        }
    };
    float pole(double seconds) const noexcept { return float(-std::expm1(-1/(fs*seconds))); }
    double fs=48000;
    int rampSamples=576,phase=0;
    double gain=1;
    float power=0,desiredGain=1,ll=0,rr=0,lr=0;
    float rmsPole=.0026f,attack=.00346f,release=.00019f,meterPole=.000139f;
    bool active=false;
    Ramp widthAdjust;
    Section eq[3];
    Basis basis[3];
};
}
