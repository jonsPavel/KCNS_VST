#include "BusReview.h"
#include "Meter.h"
#include <cassert>
#include <iostream>
using namespace home;
int main(){
    BusCapture capture;
    BusMeter m;m.prepare(48000);
    auto pass=[&](int size,float amp,float right,int offset=0,bool seek=false){
        capture.arm();
        for(int i=0;i<6001;i+=size){
            auto id=capture.request.load();
            auto t=offset+i+(seek&&i>=3000?2048:0);
            if(capture.begin(id,t,48000,2))m.reset();
            int n=std::min(size,6001-i);
            for(int j=0;j<n;j++){m.push(amp,amp*right,true);capture.observe(m);}
            capture.publish(id,t+n,m.high,m.totalStereo+m.stereo,m.totalMono+m.mono);
        }
        auto result=capture.read();capture.cancel();return result;
    };
    using V=BusPass::Verdict;
    auto a=pass(128,.25f,1);
    auto b=pass(511,.25f,1);
    assert(a.end==6001&&a.compare(b)==V::Ok);
    assert(std::abs(a.rms()+12.0412f)<.001f&&std::abs(a.fold())<.001f);
    assert(a.compare(pass(64,.25f,-1))==V::Mono);
    assert(a.compare(pass(64,.125f,1))==V::Level);
    assert(a.compare(pass(64,.25f,1,1))==V::Timing);
    assert(a.compare(pass(64,.25f,1,0,true))==V::Timing);
    assert(a.compare({})==V::Timing&&BusPass{}.compare({})==V::Unavailable);
    assert(a.compare(pass(128,0,1))==V::Silence);
    b.high=1.01f;assert(a.compare(b)==V::Peak);
    b=a;b.high*=1.30f;assert(a.compare(b)==V::Crest);
    b=a;b.rate=44100;assert(a.compare(b)==V::Timing);
    auto music=[&](int fs,int block,int flips,float level,int extra=0){
        m.prepare(fs);capture.arm();
        int hop=m.hop,stop=40*hop+extra;
        for(int k=0;k<stop;k+=block){
            unsigned token=capture.request.load();
            int end=std::min(stop,k+block);
            if(capture.begin(token,123+k,fs,2))m.reset();
            for(int i=k;i<end;i++){
                bool spot=i>=13*hop&&i<15*hop;
                float x=spot?level:.1f;
                bool invert=spot&&i<(13+flips)*hop;
                int u=i-10*hop-hop/2;
                if(flips==-1)invert=u>=0&&u<2*hop&&(u<6*hop/10||u>=14*hop/10);
                if(flips==-2)invert=i>=stop-13*hop/10;
                m.push(x,invert?-x:x,true);
                capture.observe(m);
            }
            capture.publish(token,123+end,m.high,m.totalStereo+m.stereo,m.totalMono+m.mono);
        }
        return capture.read();
    };
    for(int fs:{44100,48000,96000,22050}){
        auto ref=music(fs,511,0,.1f),bad=music(fs,128,2,.1f);
        BusPass::Loss detail;
        assert(bad.hops.size()==80&&bad.fold()>-1.f);
        assert(ref.compare(bad,&detail)==V::Mono&&detail.start==13*m.hop);
        assert(bad.compare(bad,&detail)==V::Ok&&detail.start==-1);
        assert(ref.compare(music(fs,64,0,.1f))==V::Ok);
        assert(music(fs,128,0,.0001f).compare(music(fs,511,2,.0001f))==V::Ok);
        assert(music(fs,128,0,.002f).compare(music(fs,511,2,.002f))==V::Ok);
        assert(music(fs,128,0,0).compare(music(fs,511,0,0))==V::Ok);
    }
    for(int fs:{44100,48000,96000,22050}){
        int h=int(std::round(fs*.1));
        auto ref=music(fs,511,0,.1f),split=music(fs,128,-1,.1f);
        BusPass::Loss loss;
        assert(ref.compare(split,&loss)==V::Mono&&loss.start==10*h+h/2&&loss.length==2*h);
        assert(split.fold()>-1.f);
        int extra=4*h/10;
        ref=music(fs,64,0,.1f,extra);
        auto tail=music(fs,511,-2,.1f,extra);
        assert(ref.compare(tail,&loss)==V::Mono&&loss.start==38*h&&loss.length==2*h+extra);
        assert(ref.compare(music(fs,128,0,.1f,extra))==V::Ok);
        assert(ref.compare(music(fs,511,-2,.1f,extra-1))==V::Timing);
        std::cout<<"PASS fs="<<fs<<" split and tail samples="<<loss.length<<" local="<<loss.after<<" dB\n";
    }
    // Raw power ratios on both sides of the 3 dB threshold.
    auto flat=music(48000,128,0,.1f),trial=flat;
    for(int i:{3,4,5,6})trial.hops[i].centreEnergy*=.51f;
    assert(flat.compare(trial)==V::Ok);
    for(int i:{3,4,5,6})trial.hops[i].centreEnergy=.50f*trial.hops[i].stereoEnergy;
    BusPass::Loss spot;
    assert(flat.compare(trial,&spot)==V::Mono&&spot.start==7200);
    for(int i:{76,77,78,79})trial.hops[i].centreEnergy*=.25f;
    assert(flat.compare(trial,&spot)==V::Mono&&spot.start==38*4800);
    trial.high=1.2f;
    assert(flat.compare(trial,&spot)==V::Peak&&spot.start==-1);
    trial=flat;trial.hops.pop_back();
    assert(flat.compare(trial)==V::Timing);
    capture.arm();unsigned id=capture.request.load();capture.begin(id,0,48000,2);
    for(int i=0;i<12002;i++)capture.checkpoint(i*.1,i*.1);
    capture.publish(id,12002*2400,.1f,1,1);
    assert(capture.read().hops.size()==12000);
    m.prepare(48000);assert(pass(511,.1f,1).hops.size()==2);
    std::cout<<"PASS short mono loss, variable blocks, silence gates, 10 minute cap and reset\n";
    capture.arm();assert(!capture.read().present);
    std::cout<<"PASS Desk bus, variable blocks, partial hop, missing, silence, fold, peak, crest, level, seek, rate, rearm\n";
}
