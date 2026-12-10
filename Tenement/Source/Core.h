#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdint>
namespace home {
constexpr int LegacyFrames=1500, N=10*LegacyFrames, B=6; // 10 minutes, 40 ms per frame
enum Role {Off,Lead,Double,Guitar,Kick,Drums,Bass,Synth,FX,Desk,Watch};
using Bands=std::array<float,B>;
using Curve=std::vector<int>;
using Auditory=std::array<float,16>;
using Quarters=std::array<float,4>;
struct Frame{int time=-1; Bands e{}; Auditory bands{}; float peak=0,correlation=0,balance=0; Quarters shortPower{}; float full=0,hp=0;int sampleCount=0;Quarters shortLow{};std::array<Bands,4> slices{};};
// Broad overlapping analysis channels on an ERB-number grid. Not an SPL model.
struct Ear{
    Auditory g{},a1{},a2{},z1[2]{},z2[2]{},power{};
    float ll=0,rr=0,lr=0,peak=0;
    static double center(int i){
        return (std::exp(std::log(1+.00437*60)+i*std::log((1+.00437*15000)/(1+.00437*60))/15)-1)/.00437;
    }
    void prepare(double fs){
        *this=Ear{};
        for(int i=0;i<16;++i){
            double f=center(i),w=6.283185307179586*std::min(.455,f/fs);
            double bw=(center(i+1)-center(i-1))*.5;
            double v=.5*w*bw/f;
            g[i]=float(v/(1+v));a1[i]=float(2*std::cos(w)/(1+v));a2[i]=float((v-1)/(1+v));
        }
    }
    void clear(){power={};peak=ll=rr=lr=0;}
    void restart(){clear();for(int c=0;c<2;c++){z1[c]={};z2[c]={};}}
    void push(float l,float r){
        ll+=l*l;rr+=r*r;lr+=l*r;peak=std::max(peak,std::max(std::abs(l),std::abs(r)));
        for(int c=0;c<2;c++){
            float s=c?r:l;
            for(int b=0;b<16;b++){
                float x=g[b]*s,y=x+z1[c][b];
                z1[c][b]=a1[b]*y+z2[c][b];z2[c][b]=a2[b]*y-x;
                power[b]+=y*y;
            }
        }
    }
};
struct Capture{
    Ear ear;
    std::vector<Frame> frames; // allocated on first arm, outside the audio callback
    std::atomic<int> count{0}, request{0};
    std::atomic<int> seen{0}; int last=-1, samples=0;
    double highEnergy=0;
    Bands acc{};std::array<Bands,4> slices{};
    Auditory snapshot{};
    int slice=-1;
    void closeSlice(){
        if(slice<0)return;
        constexpr int group[]={0,1,1,2,2,3,3,3,4,4,4,4,5,5,5,5};
        for(int b=0;b<16;b++){
            slices[slice][group[b]]+=.5f*(ear.power[b]-snapshot[b]);
            snapshot[b]=ear.power[b];
        }
    }
    Quarters energy{},lowEnergy{};
    std::array<int,4> lengths{};
    std::atomic<bool> enabled{false},interrupted{false};
    void arm(){if(frames.empty())frames.resize(N);request.fetch_add(1);enabled.store(true);}
    void begin(){
        int r=request.load();
        if(r!=seen){interrupted=false;count.store(0);last=-1;samples=0;acc={};ear.restart();seen=r;}
    }
    // Audio thread only. Publish a pending final partial frame once.
    void finish(){
            if(samples&&count.load(std::memory_order_relaxed)<N){
                int i=count.load(std::memory_order_relaxed);
                for(float& x:acc)x/=samples;
                auto& f=frames[i];f={last,acc};f.sampleCount=samples;
                for(int q=0;q<4;q++){f.shortPower[q]=energy[q]/std::max(1,lengths[q]);f.shortLow[q]=lowEnergy[q]/std::max(1,lengths[q]);}
                closeSlice();
                for(int q=0;q<4;q++)for(int j=0;j<B;j++)f.slices[q][j]=slices[q][j]/std::max(1,lengths[q]);
                f.full=.5f*(ear.ll+ear.rr)/samples;f.hp=float(highEnergy/samples);
                f.balance=(ear.rr-ear.ll)/(ear.ll+ear.rr+1.e-20f);f.peak=ear.peak;f.correlation=std::clamp(ear.lr/std::sqrt(ear.ll*ear.rr+1.e-22f),-1.f,1.f);
                for(int b=0;b<16;++b)f.bands[b]=ear.power[b]*.5f/samples;
                samples=0;
                count.store(i+1,std::memory_order_release);
            }
    }
    void record(int tick, const Bands& l,const Bands& r,float left,float right,int quarter=-1,float high=0){
        if(!seen||tick<0||count.load(std::memory_order_relaxed)>=N)return;
        if(last!=tick||samples==0){
            finish();
            if(count.load(std::memory_order_relaxed)>=N)return;
            int written=count.load(std::memory_order_relaxed);
            if(written&&(tick<=last||tick-frames[0].time>=N)){
                interrupted.store(true,std::memory_order_release);
                return;
            }
            if(last+1!=tick)ear.restart();else ear.clear();
            acc={};slice=-1;snapshot={};slices={};energy={};lowEnergy={};lengths={};highEnergy=0;samples=0;last=tick;
        }
        if(quarter>=0&&quarter<4){
            if(quarter!=slice){closeSlice();slice=quarter;}
            lowEnergy[quarter]+=.5f*(l[0]*l[0]+r[0]*r[0]);energy[quarter]+=.5f*(left*left+right*right);++lengths[quarter];}
        highEnergy+=high;ear.push(left,right);
        for(int i=0;i<B;++i)acc[i]+=.5f*(l[i]*l[i]+r[i]*r[i]);
        ++samples;
    }
};
struct Stats{
    float amount=1;
    bool phraseEnabled=true;
    std::vector<Frame> f=std::vector<Frame>(LegacyFrames);
    int role=0,n=0;
    float level=0;
    Bands energy{};
    void read(const Capture& c,int roleIn){
        role=roleIn;n=0;level=0;energy={};
        int k=c.count.load(std::memory_order_acquire);
        if(k<0||k>N||size_t(k)>c.frames.size())return;
        if(size_t(k)>f.size())f.resize(k);
        for(int i=0;i<k;++i){
            auto v=c.frames[i];
            if(i && v.time<=c.frames[i-1].time){n=0;level=0;energy={};}
            float p=0;for(float z:v.e)p+=z;
            if(p<1.e-8f)continue;
            f[n++]=v;level+=p;
            for(int b=0;b<B;++b)energy[b]+=v.e[b];
        }
        if(n)level=std::sqrt(level/n);
    }
};
#include "Relay.h"
struct Plan{
    std::array<float,3> eq{};
    float width=1,riskBefore=0,riskAfter=0;
    float trim=0,pan=0,depth=0; int band=0;
    Curve tick=Curve(N),env=Curve(N);int count=0;
    std::vector<uint32_t> fine=std::vector<uint32_t>(N);
    std::vector<uint64_t> voice;
    std::vector<RelayFrame> relay;
    std::vector<float> phrase; // dB returned per captured frame, independent of Relay
};
inline float sat(float x){return std::clamp(x,0.f,1.f);}
#include "Voice.h"
inline float weight(int role){
    constexpr float w[]={1,1,.46f,.72f,.94f,.77f,.86f,.65f,.42f,1,1};
    return w[role];
}
// Directional competition. Each frame is compared only at identical project time.
inline Plan solve(const std::vector<Stats>& data,int idx,int rank){
    const auto& a=data[idx];Plan p;
    if(!a.n||a.role<=Off||a.role>=Desk)return p;
    float ref=0;int refs=0;
    for(auto& b:data)if(b.n&&b.role>Off&&b.role<Desk){
        ref+=std::log(b.level/weight(b.role));++refs;
    }
    p.trim=std::clamp(3.8f*(ref/refs-std::log(a.level/weight(a.role))),-4.f,1.5f);
    if(a.role==Double||a.role==Guitar||a.role==Synth||a.role==FX)
        p.pan=(rank%2?-1.f:1.f)*(a.role==Double?.47f:.23f);
    Bands sum{};std::vector<Bands> collision(a.n);
    bool low=a.role==Bass;
    for(const auto& b:data){
        if(!b.n||&a==&b||b.role!=(low?Kick:Lead)||a.role==Lead||a.role==Kick)continue;
        int k=0;
        for(int i=0;i<a.n;++i){
            while(k<b.n&&b.f[k].time<a.f[i].time)++k;
            if(k==b.n||b.f[k].time!=a.f[i].time)continue;
            for(int j=low?0:1;j<(low?2:B);++j){
                float x=a.f[i].e[j],y=b.f[k].e[j];
                float z=std::min(x,y);
                sum[j]+=z;
                collision[i][j]=std::max(collision[i][j],sat(std::sqrt(z)/(b.level*.34f+1e-8f)));
            }
        }
    }
    p.band=int(std::max_element(sum.begin(),sum.end())-sum.begin());
    // Compare a bypass and six depths. Only the overlapping stem pays the cost.
    // Score is a proxy on captured energies, not a listening or loudness metric.
    float best=1e30f;
    for(int step=0;step<=6;++step){
        float depth=.1f*step,cost=0;
        for(int i=0;i<a.n;++i){
            float z=collision[i][p.band],change=z*depth;
            float residual=z*(1-change);
            cost+=a.f[i].e[p.band]*(residual*residual+1.4f*change*change);
        }
        if(cost<best){p.depth=depth;best=cost;}
    }
    if(p.depth>.001f)for(int i=0;i<a.n;++i){
        p.tick[i]=a.f[i].time;p.env[i]=int(std::lround(255*collision[i][p.band]));p.count++;
    }
    return p;
}
#include "Courtyard.h"
#include "RelayControls.h"
struct Settings{
    int role=0,scene=0,seed=0,band=0;
    float amount=0,trim=0,pan=0,cut=0,space=0,motion=0,key=0;
    float early=0,guard=0;bool roomKey=false;
    bool then=true;
    Bands voice{},independent{};
    bool splitYield=false;
    unsigned enabledBands=63;
    std::array<RelayControl,B> controls{};
    void select(const RelayFrame& f,int tick,int q){
        splitYield=f.matches(tick,role,band);
        if(splitYield)for(int j=0;j<B;j++)independent[j]=f.value(j,q);
    }
};
struct Engine{
    Courtyard yard;
    float removedL=0,removedR=0;
    Bands externalCut{};
    float sr=48000,alpha[5]{},lp[2][5]{},smooth=0,env=0,sc=0,wetLP[2]{},phase=0;
    float trim=1,pan=0,cut[B]{},room=0,move=0,width=1,tone=0,pole=0;
    float allpass[2][4]{},phMix=0,echoDelay[2]{.14f,.19f},feedback=.38f,shade=.25f;
    int pos=0,len=0,age=0;
    void clearFx(){
        for(auto& row:allpass)for(auto& z:row)z=0;
        yard.reset();phMix=0;echoDelay[0]=.14f;echoDelay[1]=.19f;feedback=.38f;shade=.25f;
    }
    void clear(){
        clearFx();for(auto& row:lp)for(auto& z:row)z=0;
        pos=age=0;smooth=env=sc=phase=room=move=tone=pan=wetLP[0]=wetLP[1]=0;
        trim=width=1;externalCut={};for(auto& z:cut)z=0;
    }
    std::vector<float> mem[2];
    void prepare(double fs){
        *this=Engine{};sr=float(fs);len=int(.48*sr)+2;
        for(auto& v:mem)v.resize(len);
        yard.prepare(sr);
        constexpr float hz[]={105,280,750,2050,5700};
        for(int i=0;i<5;++i)alpha[i]=1-std::exp(-6.2831853f*std::min(.42f,hz[i]/sr));
        pole=1-std::exp(-1.f/(.009f*sr));
    }
    Bands split(float x,int c){
        Bands a;float prev=0;
        for(int j=0;j<5;++j){float& f=lp[c][j]; f+=alpha[j]*(x-f);a[j]=f-prev;prev=f;}
        a[5]=x-prev;return a;
    }
    float tap(int c,float seconds){
        float d=seconds*sr;int i=int(d);if(i+1>=age)return 0;
        int a=pos-i;if(a<0)a+=len;
        return mem[c][a]+(d-i)*(mem[c][a?a-1:len-1]-mem[c][a]);
    }
    void process(float& L,float& R,float key,const Settings& s,float curve,float gain,
                 Capture& cap,int tick,int quarter=-1,float eventGain=1.f,float high=0){
        removedL=removedR=0;
        Bands a=split(L,0),b=split(R,1);
        cap.record(tick,a,b,L,R,quarter,high);
        float q=s.amount;
        smooth+=pole*(q-smooth);
        if(q==0 && smooth<.00001f){
            if(age)clearFx();
            smooth=0;age=0;sc=env=room=move=tone=0;trim=width=1;pan=0;
            wetLP[0]=wetLP[1]=0;for(float& z:cut)z=0;return;
        }
        int scene=s.scene;
        bool low=s.role==Bass||s.role==Kick;
        float near=s.role==Lead?.52f:(s.role==Drums?.36f:1.f);
        float energy=std::max(std::abs(L),std::abs(R));
        env+=(energy>env?pole*3:pole*.10f)*(energy-env);
        sc+=(key>sc?pole*3:pole*.09f)*(key-sc);
        float duck=s.key*sat(sc*6);
        float reduction=s.cut*curve;
        float dyn=1.f-.23f*sat((env-.19f)*2.3f);
        trim+=pole*(gain*(1-q*(1-dyn))-trim);
        pan+=pole*(q*s.pan-pan);
        float darkness=(s.then?.084f:0)+(scene==2?.19f:0);
        tone+=pole*(darkness*q-tone);
        float beforeL=L,beforeR=R;
        for(int j=0;j<B;++j){
            float learned=s.splitYield?s.cut*s.independent[j]:(j==s.band?reduction:reduction*s.voice[j]);
            if(!(s.enabledBands&(1u<<j)))learned=0;
            const auto& control=s.controls[j];
            float ext=q*(duck*(low?(j<2?1.f:0.f):1.f));
            cut[j]=control.step(cut[j],externalCut[j],ext,q*control.target(learned),pole);
            L-=a[j]*cut[j];R-=b[j]*cut[j];
        }
        removedL=beforeL-L;removedR=beforeR-R;
        L-=tone*a[5];R-=tone*b[5];
        L*=eventGain;R*=eventGain;
        float m=.5f*(L+R),d=.5f*(L-R);
        width+=pole*(1+q*(low?-.28f:scene==3?.24f:.05f)-width);
        L=(m+d*width)*trim*std::sqrt(1-pan);
        R=(m-d*width)*trim*std::sqrt(1+pan);
        constexpr float shape[]={0,.58f,.42f,.96f,.67f,.32f};
        float wet=q*q*near*(low?0.f:s.space)*shape[scene];
        room+=pole*(wet-room);
        move+=pole*(q*q*(low||!scene?0.f:s.motion)*near*(scene==4?.85f:.29f)-move);
        float wave=phase<.5f?4*phase-1:3-4*phase;
        phase+=(.15f+.022f*(s.seed%13))/sr;if(phase>=1)phase-=1;
        phMix+=pole*((scene==4?.42f:0.f)*move-phMix);
        auto sweep=[&](float signal,int channel,float coeff){
            float a=signal;
            for(auto& z:allpass[channel]){
                float y=z-coeff*a;z=a+coeff*y;a=y;
            }
            return signal+(a-signal)*phMix;
        };
        if(phMix>1e-6f){L=sweep(L,0,.55f+.24f*wave);R=sweep(R,1,.55f-.24f*wave);}
        echoDelay[0]+=pole*(.137f+.003f*(s.seed%7)-echoDelay[0]);
        echoDelay[1]+=pole*(.191f+.004f*(s.seed%5)-echoDelay[1]);
        float x=tap(0,echoDelay[0]),y=tap(1,echoDelay[1]);
        float u=tap(0,.023f+.003f*wave),v=tap(1,.018f-.003f*wave);
        shade+=pole*((s.then?.23f:.46f)-shade);
        float k=shade;
        wetLP[0]+=k*(x-wetLP[0]);wetLP[1]+=k*(y-wetLP[1]);
        feedback+=pole*((scene==3?.57f:.38f)-feedback);
        float fb=feedback;
        mem[0][pos]=L+fb*wetLP[1];mem[1][pos]=R+fb*wetLP[0];
        float w=room*(1-.84f*sat(env*5));
        float el=0,er=0;
        if(s.early||s.guard||yard.level||yard.duck){
            float cue=s.roomKey?sat((sc-.003f)*10.f):curve;
            yard.process(L,R,low?0.f:q*s.early,q*s.guard,cue,el,er);
            w*=1-yard.duck;
        }
        L+=move*(u-.38f*L)+w*(wetLP[0]+.38f*tap(1,.337f));
        R+=move*(v-.38f*R)+w*(wetLP[1]+.38f*tap(0,.375f));
        L+=el*(1-yard.duck);R+=er*(1-yard.duck);
        if(++pos==len)pos=0;if(age<len)++age;
    }
};
}
