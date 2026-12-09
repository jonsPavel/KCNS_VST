#include "../../Source/Optimizer.h"
#include <cassert>
#include <iostream>
#include <memory>
using namespace home;
constexpr double tau=6.283185307179586;
enum Signal{Kit,Snare,Hat,Click,Long,Low,High,Silent};
void fill(Stats& stats,int sr,int role,Signal type,int offset=1450){
    auto c=std::make_unique<Capture>();c->arm();c->begin();c->ear.prepare(sr);
    Engine e;e.prepare(sr);
    for(int i=0;i<=sr*3;i++){
        double t=double(i)/sr,b=std::fmod(t,.5);
        double kick=b<.21?.21*std::sin(tau*(50*b+1.8*(1-std::exp(-90*b))))*std::exp(-17*b):0;
        double w=std::fmod(t+.25,.5);
        double snare=.19*std::sin(tau*193*w)*std::exp(-21*w);
        double h=std::fmod(t,.125),hat=.08*std::sin(tau*6900*h)*std::exp(-85*h);
        float x=type==Kit?kick+snare+hat:type==Snare?snare:type==Hat?hat:type==Click?float(i%(sr/2)==0)*.8f:
            type==Long?.16*std::sin(tau*52*t):type==Low?.12*std::sin(tau*71*t):type==High?.2*std::sin(tau*1300*t):0;
        auto l=e.split(x,0),r=e.split(x,1);
        int sub=int(100LL*i/sr);
        c->record(offset+sub/4,l,r,x,x,sub%4);
    }
    stats.read(*c,role);
}
int main(){
    for(int sr:{44100,48000,96000}){
        std::vector<Stats> d(2);
        for(Signal type:{Snare,Hat,Click,Long,Silent}){
            fill(d[0],sr,Drums,type);
            auto ev=drumkey::detect(d[0]);assert(ev.empty());
        }
        fill(d[0],sr,Drums,Kit);fill(d[1],sr,Bass,Low);
        auto h=drumkey::detect(d[0]);
        std::cout<<sr<<" Hz, detected "<<h.size()<<" hits"<<std::endl;
        assert(h.size()==6);
        for(int i=0;i<6;i++)assert(std::abs(h[i].slot-5800-50*i)<=1);
        auto old=optimise(d);auto& p=old[1];
        assert(p.band==0&&p.depth==.30f&&p.count==75&&old[0].depth==0);
        for(int i=0;i<75;i++)for(int q=0;q<4;q++){
            int step=(i*4+q)%50,v=(p.fine[i]>>(8*q))&255;
            if(step>=16)assert(!v);
            if(step==3)assert(v>80);
        }
        // Multiple drum buses must not add attenuation.
        d.reserve(3);d.push_back(d[0]);assert(optimise(d)[1].fine==p.fine);
        d[2].role=Kick;d[2].n=0;
        assert(optimise(d)[1].depth==0);
        fill(d[2],sr,Kick,Kit,1700);assert(optimise(d)[1].depth==0);
        fill(d[2],sr,Kick,Kit);
        auto with=optimise(d);d[0].role=Off;auto solo=optimise(d);
        assert(with[1].depth>0&&with[1].depth==solo[1].depth&&with[1].fine==solo[1].fine);
        d[0].role=Drums;d.resize(2);d[1].amount=0;assert(optimise(d)[1].count==0);
        d[1].amount=1;fill(d[1],sr,Bass,High);assert(optimise(d)[1].count==0);
        fill(d[1],sr,Bass,Low,2950);assert(optimise(d)[1].count==0);
        d[0].f[2].time=d[0].f[0].time;assert(drumkey::detect(d[0]).empty());
    }
    std::cout<<"PASS hit alignment, release, snare, hats, clicks, sustained sub, silence, explicit priority, parallel kits, lock, upper register, timeline isolation\n";
}
