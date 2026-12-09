#include "../Source/Basement.h"
#include <iostream>
#include <cassert>
#include <random>
#include <memory>
using namespace home;
int main(){
    for(int rate:{44100,48000,96000,192000}){
        for(double freq:{27.5,32.7032,41.2034,55.,82.4069,110.,124.}){
            Basement z;z.prepare(rate);BasementConfig cfg{true,0,.65f,0};
            double x=0,y=0,s0=0,s1=0;
            for(int j=0;j<rate;++j){
                double t=j*Basement::tau*freq/rate;
                float a=.28f*std::sin(t),l=a,r=a;
                z.process(l,r,1,cfg,false);
                assert(std::isfinite(l)&&l==r);
                if(j>=rate/2){x+=a*std::sin(t);y+=l*std::sin(t);s0+=z.before;s1+=z.after;}
            }
            double cents=1200*std::log2(z.f0/freq),fund=20*std::log10(y/x),hp=10*std::log10(s1/s0);
            std::cout<<rate<<" "<<freq<<" F0="<<z.f0<<" cents="<<cents<<" fundamental change="<<fund<<" HP150 gain="<<hp<<std::endl;
            assert(std::abs(cents)<18&&std::abs(fund)<.25);
            if(freq<=82.5)assert(hp>1);
        }
        for(int test=0;test<4;test++){
            Basement z;z.prepare(rate);std::mt19937 rng(901);std::normal_distribution<float> noise(0,.1f);
            float highest=0;
            for(int i=0;i<rate*2;i++){
                float l=test==0?noise(rng):test==1?0.f:test==2?(i==rate/3?.8f:0.f):
                    float(.25*std::sin(Basement::tau*55*i/rate));
                float r=test==3?-l:l;
                z.process(l,r,1,{true,0,1,0,true},false);
                highest=std::max(highest,z.earlyGate);
                assert(std::isfinite(l)&&std::isfinite(r));
            }
            std::cout<<"short "<<rate<<" noise/silence/impulse/anti "<<test<<" max gate "<<highest<<std::endl;
            assert(highest==0);
        }
        for(int test=0;test<5;test++){
            Basement z;z.prepare(rate);std::mt19937 rng(70);std::normal_distribution<float> noise(0,.1f);
            float highest=0;double a=0,b=0;
            for(int i=0;i<rate;i++){
                float v=.2f*std::sin(55*Basement::tau*i/rate);
                float l=test==0?noise(rng):test==1?0:v,r=test==2?-l:l,orig=l;
                BasementConfig cfg{true,0,test==4?0.f:1.f,test==2?1.f:0.f};
                z.process(l,r,test==3?0:1,cfg,false);
                highest=std::max(highest,z.gate);
                if(test==1||test==3||test==4)assert(l==orig);
                if(test==2&&i>rate/2){a+=v*v;b+=l*l;assert(std::abs(l+r)<1.e-6);}
            }
            if(test<3)assert(highest==0);
            if(test==2)assert(b<a*.4);
        }
    }
    auto s=std::make_unique<Stats>();s->role=Bass;s->n=50;
    for(int i=0;i<50;i++){s->f[i].e[0]=.8f;s->f[i].e[1]=.1f;s->f[i].correlation=1;}
    Plan p;auto solo=Basement::learn(*s,p);p.riskBefore=.7f;
    auto paired=Basement::learn(*s,p);
    assert(solo.valid&&solo.colour>30&&solo.subDb==0&&paired.subDb<-1&&paired.mono==0);
    s->amount=0;assert(!Basement::learn(*s,p).valid);
    s->amount=1;s->role=Kick;assert(!Basement::learn(*s,p).valid);
    std::cout<<"PASS pitch, high pass, noise, silence, mono, zero amount, neutral, learning"<<std::endl;
}