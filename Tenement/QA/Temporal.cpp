#include <cassert>
#include <iostream>
#include <memory>
#include "../Source/Meter.h"
#define home baseline
#include "v020/src/Tenement/Source/Optimizer.h"
#undef home
#include "../Source/Optimizer.h"
using namespace home;
constexpr double pi=3.141592653589793;
int main(){
    std::cout<<"sizeof(Frame)="<<sizeof(Frame)<<" Capture="<<sizeof(Capture)<<std::endl;
    for(int fs:{44100,48000,96000}){
        BusMeter bus;bus.prepare(fs);
        for(int i=0;i<4*fs;++i){
            float v=.1f*std::sin(2*pi*1000*i/fs);
            bus.push(v,-v,true);
        }
        std::cout<<fs<<" stereo "<<bus.integrated.load()<<" mono loss "<<bus.fold.load()<<std::endl;
        assert(std::abs(bus.moment.load()+20)<.1&&std::abs(bus.shortTerm.load()+20)<.1&&bus.fold.load()<-80);
        bus.reset();
        for(int i=0;i<fs;++i){float v=.1f*std::sin(2*pi*1000*i/fs);bus.push(v,v,false);}
        assert(std::abs(bus.integrated.load()+23)<.1 && bus.shortTerm.load()<-150);
        for(int i=0;i<4*fs;++i)bus.push(0,0,false);
        assert(bus.moment.load()<-120 && bus.integrated.load()>-26);
        bus.reset();
        for(int i=0;i<fs;++i){
            float v=.8f*std::sin(.5*pi*i+pi*.25)*std::min(1.,double(i)/400.);
            bus.push(v,v,true);
        }
        std::cout<<"inter-sample peak "<<bus.tp.load()<<" expected "<<20*std::log10(.8)<<std::endl;
        assert(std::abs(bus.tp.load()-20*std::log10(.8))<.04);
        for(int hz:{63,1400})for(int mode:{0,1,2}){
            std::vector<Stats> a(2);std::vector<baseline::Stats> b(2);
            for(int j=0;j<2;++j){
                auto x=std::make_unique<Capture>();auto old=std::make_unique<baseline::Capture>();
                x->ear.prepare(fs);old->ear.prepare(fs);x->arm();old->arm();x->begin();old->begin();
                Engine e;e.prepare(fs);
                for(int i=0;i<fs*2;++i){
                    int u=i*100/fs,q=u%4;
                    bool on=j?(mode==0?q==3:mode==1?q==0:true):q==0;
                    float v=on?.25f*std::sin(2*pi*hz*i/fs):0;
                    auto bands=e.split(v,0);
                    x->record(u/4,bands,bands,v,v,q);old->record(u/4,bands,bands,v,v);
                }
                int role=hz==63?(j?Bass:Kick):(j?Guitar:Lead);
                a[j].read(*x,role);b[j].read(*old,role);
            }
            auto p=optimise(a);auto ref=baseline::optimise(b);
            std::cout<<fs<<" Hz="<<hz<<" mode="<<mode<<" depth "<<ref[1].depth<<" -> "<<p[1].depth<<" index "<<ref[0].riskBefore<<" -> "<<p[0].riskBefore<<std::endl;
            if(!mode){assert(ref[1].depth>0&&p[1].depth==0&&p[0].riskBefore==0);}
            else {assert(p[1].depth>0&&p[0].riskBefore>0);assert((p[1].fine[3]&255)>0&&(p[1].fine[3]>>8)==0);}
        }
    }
    Stats low;low.n=5;
    for(int i=0;i<5;i++){low.f[i].time=i;low.f[i].bands[0]=i%2?2.f:1.f;}
    assert(collective::context(low,3)[0]<collective::spread(low.f[3])[0]);
    low.f[3].time=20;
    assert(std::abs(collective::context(low,3)[0]-collective::spread(low.f[3])[0])<1.e-5);
    std::cout<<"PASS timing, history, LUFS, phase, intersample peaks"<<std::endl;
}
