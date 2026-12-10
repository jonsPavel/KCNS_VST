#include "Optimizer.h"
#include "TimelineState.h"
#include <cassert>
#include <iostream>
using namespace home;
static Stats signal(int role,float rms,int first,int end){
    Stats a;a.role=role;a.level=rms;
    for(int t=first;t<end;t++){
        auto& f=a.f[a.n++];f.time=t+14980;f.e[3]=rms*rms;f.peak=rms*1.5f;
    }
    return a;
}
int main(){
    #include "Rumble.inc"
    auto lead=signal(Lead,.02f,40,140),bed=signal(Guitar,.16f,0,180);
    auto off=optimise({lead,bed},true);
    assert(off[1].phrase.empty());
    auto on=optimise({lead,bed},true,true);
    auto& p=on[1];assert(on[0].phrase.empty()&&p.phrase.size()==180);
    assert(p.trim==off[1].trim&&p.fine==off[1].fine);
    for(int i=0;i<180;i++){
        auto v=p.phrase[i];
        assert(v>=0&&v<=2&&v+p.trim<=0);
        if(i>=40&&i<140)assert(!v);
        if(i)assert(std::abs(v-p.phrase[i-1])<=.51f);
    }
    assert(p.phrase[18]==2&&p.phrase[160]==2);
    // Lead stops at 140. A double continues into the gap.
    auto tail=signal(Double,.013f,135,155);
    auto guarded=optimise({lead,bed,tail},true,true);
    auto& curve=guarded[1].phrase;
    assert(curve.size()==180);
    std::cout<<"Return under double at 150: "<<curve[150]<<" dB"<<std::endl;
    for(int i=140;i<155;i++)assert(curve[i]==0);
    assert(curve[165]>0&&guarded[2].phrase.empty());
    assert(optimise({bed,tail},true,true)[0].phrase.empty());
    auto blips=optimise({lead,bed,signal(Double,.013f,149,152),signal(Double,.012f,152,155)},true,true);
    assert(blips[1].phrase[150]>0);
    auto quiet=signal(Double,.02f,135,160);
    for(int i=5;i<quiet.n;i++)quiet.f[i].e[3]=1.e-10f;
    assert(optimise({lead,bed,quiet},true,true)[1].phrase[150]>0);
    auto four=signal(Double,.013f,153,157);
    auto synth=bed;synth.role=Synth;
    auto response=optimise({lead,synth,four},true,true);
    assert(response[1].phrase.size()==180);
    for(int i=153;i<157;++i)assert(!response[1].phrase[i]);
    assert(response[1].phrase[146]>0&&response[1].phrase[164]>0);
    for(int i=2;i<4;++i)++four.f[i].time;
    auto broken=optimise({lead,synth,four},true,true);
    assert(broken[1].phrase[154]>0);
    std::cout<<"PASS double tail, isolated blips, low bleed, four frames and time gap on synth\n";
    // 400 ms of voice, then 12 s of residual sound at -30.46 dB.
    for(int role:{Double,Lead}){
        auto longBed=signal(Guitar,.16f,0,400);
        auto low=signal(role,.02f,130,440);
        for(int i=10;i<low.n;i++)low.f[i].e[3]=.0006f*.0006f;
        auto result=optimise({lead,longBed,low},true,true);
        auto& ret=result[1].phrase;
        assert(ret.size()==400);
        std::cout<<"Residual role="<<role<<" return="<<ret[300]<<" dB"<<std::endl;
        assert(ret[300]>0);
        // A quiet phrase after the residual must still close the return.
        for(int i=170;i<190;i++)low.f[i].e[3]=.002f*.002f;
        auto again=optimise({lead,longBed,low},true,true);
        assert(again[1].phrase[240]>0&&again[1].phrase[310]==0&&again[1].phrase[360]>0);
    }
    // Document the boundary for a soft reply on the same track.
    for(int db:{-18,-20,-22,-24,-26,-28,-30}){
        auto reply=signal(Double,.02f,130,440);
        for(int i=10;i<reply.n;i++)
            reply.f[i].e[3]=.0004f*(i>=170&&i<190?std::pow(10.f,db*.1f):.0009f);
        auto result=optimise({lead,signal(Guitar,.16f,0,400),reply},true,true);
        float ret=result[1].phrase.at(310);
        std::cout<<"Soft reply relative dB="<<db<<" return dB="<<ret<<std::endl;
        if(db>=-26)assert(ret==0);
        if(db<=-28)assert(ret>0);
    }
    // A quiet response may hold a return, never qualify a new track.
    for(int role:{Lead,Double}){
        auto probe=signal(role,.02f,130,440);
        auto bed2=signal(Synth,.16f,0,400);
        auto check=[&](int length,bool gap=false,bool decay=false){
            for(int i=10;i<probe.n;i++){
                auto& f=probe.f[i];f.time=14980+130+i+(gap&&i>=172);
                float x=i>=170&&i<170+length?.001f:.0006f;
                if(decay)x=.0006f+.0194f*std::exp(-.024f*(i-10));
                f.e[3]=x*x;
            }
            auto p=optimise({lead,bed2,probe},true,true);
            if(decay){
                assert(p[1].phrase.at(301)==0); // still above the normal release threshold
                std::vector<unsigned char> held;
                collective::Lane lane;
                for(int i=0;i<probe.n;++i)lane.index.push_back(i);
                collective::markQuietReplies(probe,lane,.008f,held,probe.n);
                assert(held.empty()); // the decay itself never triggers a local reply
            }
            float value=p[1].phrase.at(decay?365:301);
            std::cout<<"Reply role="<<role<<" frames="<<length<<" gap="<<gap<<" decay="<<decay<<" return="<<value<<std::endl;
            return value;
        };
        assert(check(4)==0&&check(20)==0&&check(50)==0);
        assert(check(3)>0&&check(51)>0&&check(20,true)>0&&check(0,false,true)>0);
    }
    std::cout<<"PASS local contrast, short burst, sustained step, time gap and decay\n";
    auto isolated=signal(Double,.001f,0,80);
    for(int i=20;i<23;i++)isolated.f[i].e[3]=.04f;
    assert(collective::phraseReference(isolated,.001f)==.001f);
    isolated.f[23].e[3]=.04f;
    for(int i=22;i<80;i++)++isolated.f[i].time;
    assert(collective::phraseReference(isolated,.001f)==.001f);
    auto faint=signal(Double,.0004f,145,170);
    auto soft=optimise({lead,bed,faint},true,true);
    assert(soft[1].phrase[150]==0&&soft[1].phrase[15]>0);
    std::cout<<"PASS residuals, quiet re-entry, faint double, short peaks and sparse time\n";
    auto word=phrase::encode(14998,Guitar,2);
    using namespace timelineState;
    std::vector<uint64_t> lane(N);
    assert(insert(lane,word,12,0,Kind::Phrase)&&lane[14998]==word);
    assert(!insert(lane,word,12,1,Kind::Phrase));
    assert(!insert(lane,word+1+(1ull<<32),12,0,Kind::Phrase));
    assert(phrase::read(word,14998,Guitar,-.5f)==.5f);
    assert(!phrase::read(word,14998,Synth,-5)&&!phrase::read(word,14998+N,Guitar,-5));
    assert(!phrase::read(word,14998,Guitar,1));
    bed.phraseEnabled=false;
    auto muted=optimise({lead,bed},true,true);
    assert(muted[1].phrase==p.phrase&&muted[0].riskAfter==off[0].riskAfter);
    bed.phraseEnabled=true;
    auto blip=signal(Lead,.02f,18,19);
    assert(optimise({lead,blip,bed},true,true)[2].phrase[18]==2);
    auto sparse=lead;
    for(int i=40;i<45;i++)sparse.f[i].e={};
    auto shortGap=optimise({sparse,bed},true,true);
    for(int i=80;i<85;i++)assert(!shortGap[1].phrase[i]);
    assert(optimise({signal(Lead,.02f,40,43),bed},false,true)[1].phrase.empty());
    assert(optimise({signal(Lead,.02f,180,280),bed},true,true)[1].phrase.empty());
    for(int r:{Bass,Drums,Kick,Double,FX}){
        bed.role=r;assert(optimise({lead,bed},true,true)[1].phrase.empty());
    }
    bed.role=Synth;assert(optimise({lead,bed},true,true)[1].phrase[18]>0);
    bed.amount=0;assert(optimise({lead,bed},true,true)[1].phrase.empty());
    std::cout<<"PASS phrase solo/lead/solo, sparse gap, quiet lead, relay, locks, state, wrap, trim cap\n";
}
