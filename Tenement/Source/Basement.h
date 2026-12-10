#pragma once
#include "Core.h"
namespace home {
struct BasementConfig {bool on=false;float sub=0,colour=0,mono=0;bool quick=false;};

// Frequency estimation runs on a decimated, band-limited mid channel.
// Sliding squared differences distribute the cost over time, without an FFT.
struct Basement {
    static constexpr double tau=6.283185307179586;
    struct Biquad{
        double b=0,b1=0,a1=0,a2=0,x=0,y=0;
        void set(double fs,double hz,double q,bool high){
            double w=tau*std::min(.42,hz/fs),co=std::cos(w),a=std::sin(w)/(2*q);
            b=(1+(high?co:-co))*.5/(1+a);b1=(high?-2:2)*b;
            a1=-2*co/(1+a);a2=(1-a)/(1+a);x=y=0;
        }
        float run(float v){double z=b*v+x;x=b1*v-a1*z+y;y=b*v-a2*z;return float(z);}
    };
    struct Filter {
        Biquad a,b;
        void set(double fs,double hz,bool high){a.set(fs,hz,.5411961,high);b.set(fs,hz,1.306563,high);}
        float run(float x){return b.run(a.run(x));}
    };
    Filter sense,extract,overtones,testIn,testOut;
    Biquad rumble;
    static constexpr int W=128,L=64;
    float samples[256]{},harm[5]{},window[W]{};
    double diff[L+1]{},energy=0;
    int pos=0,div=1,subTick=0,filled=0,step=0;
    float rate=0,lp=0,rms=0,glide=0,xfade=0,env=0,low=0,side=0;
    float f0=0,certainty=0,gate=0,level=0,subGain=0,mono=0,blend=0;
    float full=0,before=0,after=0,lowPower=0,sidePower=0;
    bool idle=true;
    // Optional early estimate. A short window only contributes when two
    // consecutive minima agree. The longer detector keeps its original path.
    static constexpr int Short=24;
    double brief[L+1]{},briefEnergy=0;
    int shortStep=0,shortAge=0,previousLag=0;
    float earlyGate=0;
    void resetShort(){
        shortStep=shortAge=previousLag=0;earlyGate=0;briefEnergy=0;
        for(auto& d:brief)d=0;
    }
    void updateShort(){
        int n=(pos-1)&255;
        double v=samples[n],old=samples[(n-Short)&255];
        // Fill incrementally, even when automation switches modes mid-note.
        if(shortAge<Short)old=0;
        briefEnergy+=v*v-old*old;
        for(int j=1;j<=L;j++){
            double a=v-samples[(n-j)&255],b=shortAge>=Short?old-samples[(n-Short-j)&255]:0.;
            brief[j]+=a*a-b*b;
        }
        shortAge=std::min(Short+L,shortAge+1);
        if(++shortStep<6)return;
        shortStep=0;earlyGate=0;
        int last=previousLag;previousLag=0;
        if(shortAge<Short||briefEnergy<Short*1.e-6)return;
        double total=0;
        for(int j=1;j<L;j++){
            double d=std::max(0.,brief[j]);total+=d;
            if(j<15||d>=brief[j-1]||d>brief[j+1]||d>.15*briefEnergy)continue;
            double error=d*j/(total+1.e-15);
            if(error>.095)continue;
            if(j>55||filled<Short+j)return;
            previousLag=j;
            if(last&&std::abs(j-last)<=2)
                earlyGate=.65f*sat(float((.095-error)/.065))*sat((105.f-rate/j)/20.f);
            return;
        }
    }
    void clear(){
        resetShort();
        for(auto* f:{&sense,&extract,&overtones,&testIn,&testOut})f->a.x=f->a.y=f->b.x=f->b.y=0;
        rumble.x=rumble.y=0;
        for(auto& v:samples)v=0;
        for(auto& v:diff)v=0;
        for(auto& v:harm)v=0;
        pos=subTick=filled=step=0;energy=0;
        env=low=side=f0=certainty=gate=level=subGain=mono=blend=0;
        full=before=after=lowPower=sidePower=0;idle=true;
    }
    void prepare(double fs){
        *this=Basement{};
        fs=std::max(fs,8000.);
        div=std::max(1,int(std::round(fs/1500.)));rate=float(fs/div);
        sense.set(fs,365,false);extract.set(fs,112,false);overtones.set(fs,125,true);
        testIn.set(fs,150,true);testOut.set(fs,150,true);rumble.set(fs,19,.7071,true);
        lp=float(-std::expm1(-tau*90/fs));rms=float(-std::expm1(-1./(.05*fs)));
        glide=float(-std::expm1(-1./(.012*fs)));xfade=float(1./(.005*fs));
        for(int i=0;i<W;i++)window[i]=float(.5-.5*std::cos(tau*i/W));
    }
    void analyse(float v){
        int n=pos;double old=samples[(n-W)&255];samples[n]=v;
        energy+=double(v)*v-old*old;
        for(int j=1;j<=L;j++){
            double a=double(v)-samples[(n-j)&255],b=old-samples[(n-W-j)&255];
            diff[j]+=a*a-b*b;
        }
        pos=(pos+1)&255;filled=std::min(W+L,filled+1);
        if(++step<30)return;
        step=0;gate=certainty=f0=0;for(float& h:harm)h=0;
        if(filled<W+L||energy<W*1.e-7)return;
        double sum=0,d[L+1]{};
        for(int i=1;i<=L;i++){sum+=std::max(0.,diff[i]);d[i]=std::max(0.,diff[i])*i/(sum+1.e-16);}
        for(int i=3;i<L;i++){
            if(d[i]>.17||d[i]>d[i-1]||d[i]>=d[i+1])continue;
            double denom=d[i-1]+d[i+1]-2*d[i];
            double lag=i+std::clamp(.5*(d[i-1]-d[i+1])/(denom+1.e-15),-.5,.5);
            double hz=rate/lag;
            if(hz<25||hz>130)return;
            f0=float(hz);certainty=sat(1.f-float(d[i]));
            for(int k=0;k<5;k++){
                double c=2*std::cos(tau*hz*(k+1)/rate),a=0,b=0;
                for(int j=0;j<W;j++){
                    double z=window[j]*samples[(pos-W+j)&255]+c*a-b;b=a;a=z;
                }
                harm[k]=float(4./W*std::sqrt(std::max(0.,a*a+b*b-c*a*b)));
            }
            float dominance=sat(harm[0]/std::sqrt(float(2*energy/W)+1.e-15f));
            gate=sat((certainty-.83f)/.13f)*sat((dominance-.42f)/.35f)*sat((120.f-f0)/30.f);
            return;
        }
    }
    // Rise only on stable, bass-dominant material. The mixed-in branch
    // contains high-passed harmonics, never a free-running oscillator.
    void process(float& l,float& r,float amount,const BasementConfig& c,bool listen){
        const bool active=c.on&&amount>0;
        if(!c.on&&idle)return;
        idle=false;
        float m=.5f*(l+r),s=.5f*(l-r);
        low+=lp*(m-low);side+=lp*(s-side);
        float clean=rumble.run(m);
        float sensed=sense.run(clean);
        if(++subTick>=div){
            subTick=0;analyse(sensed);
            if(c.quick&&active)updateShort();else if(shortAge)resetShort();
        }
        float x=extract.run(clean);
        env+=rms*(x*x-env);
        if(active){
            subGain+=glide*(c.sub-subGain);mono+=glide*(amount*c.mono-mono);
            level+=glide*(amount*c.colour*(c.quick?std::max(gate,earlyGate):gate)-level);
        }else if(subGain!=0||mono!=0||level!=0){
            subGain-=glide*subGain;mono-=glide*mono;level-=glide*level;
            // End the fade exactly, including when one input channel is
            // silent. Keep tracking pitch and levels during automation.
            if(std::abs(subGain)+mono+level<1.e-8f){
                subGain=mono=level=0;
                overtones.a.x=overtones.a.y=overtones.b.x=overtones.b.y=0;
            }
        }
        float amp=std::sqrt(2*env+1.e-10f);
        float u=std::clamp(x/std::max(.002f,amp),-1.f,1.f),sq=u*u;
        float t2=2*sq-1,t3=u*(4*sq-3),t4=2*t2*t2-1,t5=2*u*t4-t3;
        float colour=overtones.run(level*amp*(.23f*t2+.25f*t3+.18f*t4+.14f*t5));
        float out=m+low*subGain+colour;
        float h0=testIn.run(m),h1=testOut.run(out);
        full+=rms*(m*m-full);before+=rms*(h0*h0-before);after+=rms*(h1*h1-after);
        lowPower+=rms*(low*low-lowPower);sidePower+=rms*(side*side-sidePower);
        float target=listen&&c.on?1.f:0.f;blend+=std::clamp(target-blend,-xfade,xfade);
        float lift=out-m,shrink=mono*side;
        l+=(lift-shrink);r+=(lift+shrink);
        if(blend>0){l+=blend*(h1-l);r+=blend*(h1-r);}
        if(!c.on&&blend==0&&std::abs(subGain)+mono+level<1.e-6f&&std::abs(colour)<1.e-7f)clear();
    }
    struct Suggestion {float subDb=0,colour=0,mono=0;bool valid=false;};
    static Suggestion learn(const Stats& a,const Plan& p){
        Suggestion s;
        if(a.role!=Bass||a.n<10||a.amount<=0)return s;
        double base=0,upper=0,all=0,stereo=0;
        for(int i=0;i<a.n;i++){
            const auto& f=a.f[i];double lo=f.e[0];
            base+=lo;upper+=f.e[1]+f.e[2];stereo+=lo*(1-f.correlation);
            for(auto v:f.e)all+=v;
        }
        if(base<.12*all||base<1.e-7)return s;
        s.valid=true;
        s.subDb=-2.2f*sat((float(base/all)-.45f)/.4f)*sat((p.riskBefore-.12f)/.48f);
        s.colour=55*sat((.72f-float(upper/base))/.6f);
        s.mono=80*sat(float(stereo/base)*1.2f);
        return s;
    }
};
}
