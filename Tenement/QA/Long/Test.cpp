#include "TimelineState.h"
#include "Optimizer.h"
#include "Structure.h"
#include <cassert>
#include <iostream>
using namespace home;
int main(){
    using namespace timelineState;
    static_assert(N==15000);
    std::vector<uint64_t> lane(N);
    constexpr int start=14973;
    for(int t:{1527,3027,15030,31077}){
        int old=t%LegacyFrames,slot=t%N;
        assert(insert(lane,((uint64_t(t)+1)<<8)|173,2,old,Kind::Curve));
        assert(lane[slot]==((uint64_t(t)+1)<<32|0xadadadadULL));
        lane[slot]=0;
        auto section=Sections::encode(t,Guitar,3,100);
        assert(insert(lane,section,8,old,Kind::Section)&&lane[slot]==section);
        lane[slot]=0;
        Bands activity;activity.fill(1);
        auto voice=Voice::encode(t,Guitar,3,activity);
        assert(insert(lane,voice,9,old,Kind::Voice)&&lane[slot]==voice);
        lane[slot]=0;
        assert(!insert(lane,voice,9,old+1,Kind::Voice));
        assert(insert(lane,voice,11,0,Kind::Voice));
        assert(!insert(lane,voice,11,1,Kind::Voice));
        lane[slot]=0;
    }
    assert(length(12000,10)&&!length(12008,10)&&length(8,11)&&!length(9,11));
    assert(!insert(lane,17,11,0,Kind::Curve));
    Capture c;assert(c.frames.empty());c.arm();c.begin();c.ear.prepare(44100);
    auto ptr=c.frames.data();Bands b{};b[3]=.1f;
    float period[441];
    for(int i=0;i<441;i++)period[i]=.1f*std::sin(6.283185307179586*12*i/441);
    for(int i=0;i<N;i++)for(int q=0;q<4;q++)for(float x:period)c.record(start+i,b,b,x,x,q);
    c.finish();c.finish();
    c.record(start+N,b,b,.1f,.1f,0);
    assert(c.count==N&&!c.interrupted&&ptr==c.frames.data());
    std::vector<Stats> a(2);a[0].read(c,Lead);a[1].read(c,Guitar);
    assert(a[1].n==N);
    auto p=optimise(a);auto& plan=p[1];assert(plan.count==N&&plan.relay.size()==N);
    std::vector<RelayFrame> saved(N);
    for(int i=0;i<N;i++){
        int tick=start+i,slot=tick%N;
        assert(c.frames[i].time==tick&&c.frames[i].sampleCount==1764);
        auto r=plan.relay[i];
        assert(r.valid(slot)&&r.matches(tick,Guitar,plan.band)&&!saved[slot].header);
        saved[slot]=r;
        assert(insert(lane,((uint64_t(tick)+1)<<32)|plan.fine[i],11,i,Kind::Curve));
    }
    for(int i=1;i<N;i++){
        int tick=start+i;
        auto& r=saved[tick%N];
        assert(r.matches(tick,Guitar,plan.band)&&!r.matches(tick+N,Guitar,plan.band));
        assert(r.gains[3]&&r.gains[3]==saved[start%N].gains[3]);
        assert(Sections::covered(int64_t(lane[tick%N]),tick));
    }
    auto map=Structure::analyse({{&c,Guitar}},1,0);
    assert(map.count==1&&map.zones[0].end==start+N);
    c.arm();c.begin();c.record(10,b,b,.1f,.1f,0);c.record(9,b,b,.1f,.1f,0);
    assert(c.interrupted);c.arm();c.begin();assert(!c.interrupted&&c.count==0&&ptr==c.frames.data());
    c.record(0,b,b,.1f,.1f,0);c.record(N,b,b,.1f,.1f,0);assert(c.interrupted);
    c.arm();c.begin();c.record(15,b,b,.1f,.1f,0);c.finish();c.finish();
    assert(c.count==1&&c.frames[0].sampleCount==1);
    std::cout<<"PASS 26460000 samples, 15000 frames, 60000 quarters, absolute time wrap, legacy relocation, final frame, rearm, reverse seek and gap\n";
}
