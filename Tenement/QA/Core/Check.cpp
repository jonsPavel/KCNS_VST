#include "Optimizer.h"
#include "Modules.h"
#include <iostream>
#include <memory>
#include <fstream>
#include <cassert>
#include <iomanip>
using namespace home;
#include "Source.inc"
#ifdef UPDATED
void tests(){
    assert(buildAmount(0,100)==1 && buildAmount(100,0)==0 && buildAmount(0,0)==0);
    assert(std::abs(buildAmount(0,45)-.45f)<1.e-6f && std::abs(buildAmount(35,80)-.35f)<1.e-6f);
    std::vector<Stats> d(2);std::vector<int> times;
    for(int i=0;i<200;i++)times.push_back(i);
    for(auto& a:d){
        a.role=Double;a.level=.1f;a.n=100;
        for(int i=0;i<a.n;i++){a.f[i].time=i;a.f[i].e[3]=.01f;}
    }
    auto read=[&]{return rolePenalty(d,times);};
    assert(std::abs(read()[0]-3.0103)<.001);
    assert(std::abs(optimise(d)[0].trim+1.0235)<.001);
    for(int i=0;i<100;i++)d[1].f[i].time+=50;
    assert(std::abs(read()[0]-1.50515)<.001);
    for(int i=0;i<100;i++)d[1].f[i].time+=50;
    assert(read()[0]==0 && read()[1]==0);
    d[1]=d[0];for(int i=0;i<100;i++)d[1].f[i].e[3]*=.001f;
    assert(read()[0]<.01f);
    d[1]=d[0];d[1].amount=0;assert(!read()[1]&&optimise(d)[1].trim==0);
    for(int r:{Lead,Kick,Drums,Bass}){d[0].role=d[1].role=r;assert(!read()[0]);}
    std::cerr<<"PASS equal, alternating, half overlap, quiet, opt-out, protected roles\n";
}
#endif
void capture(std::vector<Stats>& data,std::vector<float>& stems){
    auto c=std::make_unique<Capture>();
    for(int j=0;j<T;j++){
        Engine e;e.prepare(fs);c->arm();c->begin();c->ear.prepare(fs);
        for(int i=0;i<=n;i++){
            float l=i<n?stems[(i*T+j)*2]:0,r=i<n?stems[(i*T+j)*2+1]:0;
            auto x=e.split(l,0),y=e.split(r,1);
            c->record(i/1920,x,y,l,r,i/480%4);
        }
        data[j].read(*c,roles[j]);
    }
}
int main(int argc,char**argv){
    if(argc!=2 && argc!=3)return 1;
#ifdef UPDATED
    tests();
#endif
    std::vector<float> raw(n*T*2),out(raw.size());
    for(int i=0;i<n;++i){auto x=music(i);
        if(argc==3){
            // Vocal takes end after 3 s. Keep a low deterministic noise floor
            // in the lead stem, identical to the input for both builds.
            if(i>=3*fs)x[0]=x[1]=x[2]=0;
            if(i>=3*fs&&argv[2][0]=='n'){
                uint32_t z=uint32_t(i)*2654435761u;
                z^=z>>16;z*=0x7feb352du;z^=z>>15;
                x[0]+=.00072f*(float(z)/2147483648.f-1.f);
            }
        }
        for(int j=0;j<T;j++)raw[(i*T+j)*2]=raw[(i*T+j)*2+1]=x[j];}
    std::vector<Stats> dry(T),wet(T);
    capture(dry,raw);
    auto plans=optimise(dry);
    // Same centred-input panning rule as Desk Build with YardLearn.
    std::vector<int> order;
    for(int i=0;i<T;i++)if(plans[i].pan)order.push_back(i);
    std::stable_sort(order.begin(),order.end(),[&](int i,int j){return dry[i].level>dry[j].level;});
    float bias=0;
    for(int i:order){plans[i].pan=std::abs(plans[i].pan)*(bias>0?-1.f:1.f);bias+=dry[i].level*plans[i].pan;}
    auto cap=std::make_unique<Capture>();
    for(int j=0;j<T;j++){
        auto& p=plans[j];
        Engine e;e.prepare(fs);Modules rack;rack.prepare(fs);
        Settings s;s.amount=1;s.role=roles[j];s.then=false;s.scene=0;
        s.pan=p.pan;s.band=p.band;s.cut=p.depth;
        Rack chain;chain.field=chain.eq=true;chain.width=p.width;
        auto snap=[](float v,float step){return std::round(v/step)*step;};
        chain.low=snap(p.eq[0],.05f);chain.mid=snap(p.eq[1],.05f);chain.high=snap(p.eq[2],.05f);
        float gain=std::pow(10.f,.05f*snap(p.trim,.01f));
        std::array<uint32_t,300> map{};
        std::array<RelayFrame,300> relay{};
        if(!p.relay.empty())for(int k=0;k<p.count;k++)relay.at(p.tick[k])=p.relay[k];
        std::array<uint64_t,300> voice{};
        if(!p.voice.empty())for(int k=0;k<p.count;k++)voice.at(p.tick[k])=p.voice[k];
        for(int k=0;k<p.count;k++)map.at(p.tick[k])=p.fine[k];
        for(int i=0;i<n;i++){
            int k=(i*T+j)*2;
            float l=raw[k],r=raw[k+1],g=((map[i/1920]>>(8*((i/480)%4)))&255)/255.f;
            if(i%1920==0)s.voice=Voice::decode(voice[i/1920],i/1920,s.role,s.band);
            if(i%480==0)s.select(relay[i/1920],i/1920,(i/480)%4);
            e.process(l,r,0,s,g,gain,*cap,-1);rack.process(l,r,1,chain);
            assert(std::isfinite(l)&&std::isfinite(r));out[k]=l;out[k+1]=r;
        }
    }
    capture(wet,out);
    auto measured=optimise(wet);
    std::cout<<"role,trim_db,pan,low_db,mid_db,high_db,band,depth,pre,post\n";
    for(int j=0;j<T;++j){
        auto& p=plans[j];std::cout<<roles[j]<<","<<p.trim<<","<<p.pan<<","<<p.eq[0]<<","<<p.eq[1]<<","<<p.eq[2]<<","<<p.band<<","<<p.depth<<","<<p.riskBefore<<","<<measured[j].riskBefore<<"\n";
    }
    std::ofstream f(argv[1],std::ios::binary);
    for(auto* v:{&raw,&out})f.write(reinterpret_cast<const char*>(v->data()),v->size()*sizeof(float));
    return !f.good();
}
