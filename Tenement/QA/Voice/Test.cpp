#include "../../Source/Optimizer.h"
#include <cassert>
#include <iostream>
#include <memory>
using namespace home;
int main(){
    const Bands zero{};
    for(int t:{0,1499,1500,31337})for(int r:{Synth,Guitar})for(int b=1;b<=4;b++){
        Bands activity{};activity.fill(1);
        auto z=Voice::encode(t,r,b,activity);
        assert(z&&Voice::valid(z,t%N)&&!Voice::valid(z,(t+1)%N));
        assert(!Voice::valid(z|0xffffff,t%N));
        auto w=Voice::decode(z,t,r,b);
        float sum=0;for(float a:w)sum+=a;
        assert(sum>.85f&&sum<=.88f&&!w[b]&&!w[0]&&!w[5]);
        assert(Voice::decode(z,t+N,r,b)==zero);
        assert(Voice::decode(z,t,Lead,b)==zero);
        assert(Voice::decode(z,t,r,(b+1)%B)==zero);
        assert(Voice::decode(0,t,r,b)==zero);
    }
    std::vector<Stats> d(2);
    for(int j=0;j<2;j++){
        auto& a=d[j];a.role=j?Synth:Lead;a.level=.15f;a.n=60;
        for(int i=0;i<a.n;i++){
            auto& f=a.f[i];f.time=i+1490;f.shortPower.fill(.02f);
            f.e[2]=.02f;f.bands[3]=.02f;f.peak=.2f;
            if(i<30){f.e[3]=.005f;f.bands[7]=.005f;}
            if(!j)f.shortPower[1]=0;
        }
    }
    auto plans=optimise(d);auto& p=plans[1];
    assert(plans[0].voice.empty()&&p.band==2&&p.voice.size()==60);
    for(int i=0;i<60;i++){
        auto w=Voice::decode(p.voice[i],1490+i,Synth,2);
        assert(i<30?w[3]>.1f:w[3]==0);
        assert((p.fine[i]&0xff00)==0);
    }
    d[1].amount=0;assert(optimise(d)[1].voice.empty());
    d[1].amount=1;d[0].role=Off;assert(optimise(d)[1].voice.empty());
    auto cap=std::make_unique<Capture>();
    for(int fs:{44100,48000,96000}){
        Engine dsp;dsp.prepare(fs);Settings s;s.role=Synth;s.band=2;s.then=false;
        s.voice=Voice::decode(p.voice[0],1490,Synth,2);
        for(int phase=0;phase<4;phase++){
            s.cut=phase==2?0:.5f;s.amount=phase==0?0:1;
            for(int i=0;i<fs/4;i++){
                float a=.1f,b=.1f;
                dsp.process(a,b,0,s,phase==3?0:1,1,*cap,-1);
                assert(std::isfinite(a)&&a==b);
                if(!phase)assert(a==.1f);
            }
            if(phase==1)assert(dsp.cut[3]>.05f&&dsp.cut[2]>.49f);
            else for(float z:dsp.cut)assert(z<1.e-6f);
        }
    }
    std::cout<<"PASS tagged weights, budget, manual Band, vocal gap, authority, yield, release, 44.1/48/96 kHz\n";
}
