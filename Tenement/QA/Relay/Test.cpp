#include "Optimizer.h"
#include <iostream>
#include <cassert>
#include <memory>
using namespace home;
static void tone(Stats& a,int role,int band,float e){
    a.role=role;a.amount=1;a.n=8;a.level=std::sqrt(e);
    for(int i=0;i<a.n;i++){
        auto& f=a.f[i];f={};f.time=1498+i;f.e[band]=e;f.shortPower.fill(e);
        for(auto& q:f.slices)q[band]=e;
    }
}
int main(){
    std::vector<Stats> d(3);
    tone(d[0],Lead,2,.01f);tone(d[1],Guitar,2,.01f);
    for(int i=0;i<8;i++){
        auto& f=d[0].f[i];f.slices[1]={};f.slices[1][4]=.01f;
        f.slices[2]={};f.shortPower[2]=0;f.slices[3][4]=.01f;
        for(auto& q:d[1].f[i].slices)q[4]=.01f;
    }
    auto plans=optimise(d);
    auto& p=plans[1];assert(p.relay.size()==8&&plans[0].relay.empty());
    for(int i=0;i<8;i++){
        auto f=p.relay[i];int t=i+1498;
        assert(f.valid(t%N)&&!f.valid((t+1)%N));
        assert(f.matches(t,Guitar,p.band)&&!f.matches(t+N,Guitar,p.band));
        assert(!f.matches(t,Guitar,(p.band+1)%B)&&!f.matches(t,Synth,p.band));
        assert(f.value(2,0)>.5f&&f.value(4,0)==0);
        assert(f.value(2,1)==0&&f.value(4,1)>.5f);
        assert(f.value(2,2)==0&&f.value(4,2)==0);
        assert(f.value(2,3)>.5f&&f.value(4,3)>.5f);
        assert(f.coverage(0,t,Guitar,p.band,16)&0xff00);
        assert(!(f.coverage(0,t,Guitar,p.band,4)&0xff00));
        assert(!f.coverage(1,t,Lead,p.band,63));
        assert(!f.coverage(1,t,Guitar,p.band,0));
        RelaySlot slot;slot.store(f);auto read=slot.load();
        assert(read.header==f.header&&read.gains==f.gains);
        read.header|=15;assert(!read.valid(t%N));
        slot.seq=3;assert(!slot.load().header);
    }
    // Muting a third source or shifting it out of time must restore the pair.
    tone(d[2],Synth,4,.04f);d[2].amount=0;
    auto other=optimise(d);assert(other[2].relay.empty());
    assert(other[1].relay[0].gains[4]!=p.relay[0].gains[4]);
    assert(other[1].relay[0].gains[2]==p.relay[0].gains[2]);
    std::swap(d[0],d[2]);assert(optimise(d)[1].relay[0].gains==other[1].relay[0].gains);
    for(auto& f:d[0].f)f.time+=100;
    assert(optimise(d)[1].relay[0].gains==p.relay[0].gains);
    d[2].role=Off;assert(optimise(d)[1].relay.empty());
    tone(d[0],Synth,4,.04f);auto inst=optimise(d);
    assert(inst[1].relay[0].driver(4)==Synth&&inst[0].relay.empty());
    auto cap=std::make_unique<Capture>();
    for(int sr:{44100,48000,96000}){
        Settings s;s.role=Guitar;s.band=p.band;s.amount=1;s.cut=.5f;s.then=false;
        auto row=p.relay[0];s.select(row,1498,1);assert(s.splitYield);
        for(auto mask:{0,63,63-16}){
            s.enabledBands=mask;
            Engine e;e.prepare(sr);
            double power=0;
            for(int i=0;i<sr/4;i++){
                float a=.12f*std::sin(6.2831853*3000*i/sr),b=a,orig=a;
                e.process(a,b,0,s,0,1,*cap,-1);
                assert(std::abs(a+e.removedL-orig)<1.e-6f);power+=e.removedL*e.removedL;
                assert(std::isfinite(a)&&a==b);
            }
            assert(e.cut[2]==0);
            if(mask==63)assert(e.cut[4]>.25f&&power>.01);else assert(power==0);
        }
        // Real input. Move a key by more than two octaves between quarters.
        cap->arm();cap->begin();cap->ear.prepare(sr);Engine e;e.prepare(sr);
        for(int i=0;i<=sr/25;i++){
            int q=i*100/sr;float hz=q%2?3800:400;
            float x=.1f*std::sin(6.2831853*hz*i/sr);auto b=e.split(x,0);
            cap->record(q/4,b,b,x,x,q%4);
        }
        auto& r=cap->frames[0].slices;
        assert(r[0][2]>r[0][4]*5&&r[1][4]>r[1][2]*5);
    }
    std::cout<<"PASS 6-band independence, 10 ms timing, collective input, role lock, slot wrap, mask, delta, 44.1/48/96 kHz\n";
}
