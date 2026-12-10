#include "Review.h"
#include <cassert>
#include <iostream>
using namespace home;
int main(){
    {
        // Gain matching must remove a pure fader change. Use two different
        // instrumental spectra to verify isolation of the backing.
        std::vector<Stats> dry(3);
        std::vector<Review::Source> sources(3);
        for(int j=0;j<3;j++){
            auto& a=dry[j];a.n=20;a.role=j==0?Lead:j==1?Guitar:Synth;
            a.amount=0;a.level=.1f;
            for(int i=0;i<a.n;i++){
                auto& f=a.f[i];f.time=i;f.e[3]=.01f;f.bands[6]=.01f;
                f.shortPower.fill(.01f);
            }
            auto& src=sources[j];src.id=j+1;src.rate=48000;src.span={0,38400};src.power.resize(20);
        }
        auto wet=dry;
        for(int i=0;i<20;i++){
            auto& f=wet[0].f[i];f.e[3]*=4;f.bands[6]*=4;f.shortPower.fill(.04f);
            dry[1].f[i].bands[6]=0;dry[1].f[i].bands[12]=.01f;
        }
        wet[0].level*=2;
        assert(Review::matchPower(wet[0],1,4));
        auto matched=optimise(wet);
        Review::VocalMix report;
        auto base=dry;
        report.measure(base,wet,matched,sources);
        assert(report.result.id&&report.result.rises==0);
        assert(std::abs(report.result.lead.delta())<1.e-6f&&std::abs(report.result.other.delta())<1.e-6f);
        sources[1].span.end--;
        report.measure(base,wet,matched,sources);
        assert(!report.result.id&&report.tracks.empty());
        std::cout<<"PASS vocal mix gain matching, fixed backing and range rejection"<<std::endl;
    }
    {
        using I=Review::Issue;
        RangeCapture range;
        assert(!range.read(0).valid());
        int token=0;
        for(int fs:{44100,48000,96000}){
            ++token;
            const int64_t begin=5000000000LL+fs;
            range.begin(token,begin);
            assert(!range.read(token).valid());
            range.finish(token,begin+511);
            range.begin(token,begin+511);
            assert(!range.read(token).valid());
            range.finish(token,begin+575);
            auto span=range.read(token);
            assert(span.first==begin&&span.end==begin+575&&!range.read(token+1).valid());
            Review::Source a;a.span=span;a.rate=fs;
            auto b=a;b.span.first++;
            assert(a.difference(b)==I::Start);
            b=a;b.span.end--;
            assert(a.difference(b)==I::Duration);
            range.begin(token,begin+576);range.finish(token,begin+600);
            assert(!range.read(token).valid());
            Review r;r.offset={span,b.span,fs};
            assert(r.offset.visible());r.mismatch(I::Setup);assert(!r.offset.visible());
        }
        std::cout<<"PASS sample ranges, partial reads, skipped samples, 64-bit positions and stale tokens"<<std::endl;
    }
    {
        using I=Review::Issue;
        Review::Source a;
        a.id=12;a.settings=77;a.rate=48000;a.start=4;a.power={1,2};a.bands[2]=1;
        auto b=a;
        assert(a.matches(b)&&a.difference(b)==I::None);
        b.start++;assert(a.difference(b)==I::Start);
        b=a;b.power.pop_back();assert(a.difference(b)==I::Duration);
        b=a;b.power[0]=1.001f;assert(a.matches(b));
        b.power[0]=1.2f;assert(a.difference(b)==I::Power);
        b=a;b.bands[3]=.25f;assert(a.difference(b)==I::Spectrum);
        b=a;b.rate=44100;assert(a.difference(b)==I::Setup);
        b=a;b.id++;assert(a.difference(b)==I::Setup);
        b=a;b.settings++;assert(a.difference(b)==I::Setup);
        Review r;r.target=0;r.baseline.push_back(a);
        for(auto issue:{I::None,I::Setup,I::Automation}){
            r.mismatch(issue);assert(!r.canRetry());
        }
        for(auto issue:{I::Start,I::Transport,I::Capture,I::NotHeard,I::Bus,I::Duration,I::Power,I::Signal,I::Spectrum}){
            r.mismatch(issue);assert(r.canRetry());
            r.phase=Review::Declined;assert(!r.canRetry());
        }
        std::cout<<"PASS trial mismatch diagnostics, timeline, identity, rate and retry eligibility"<<std::endl;
    }
    {
        using F=Review::Finding;
        Review x;x.score=.3f;x.raw=.35f;x.original.onsets=4;
        unsigned seen=0;
        for(int mask=0;mask<256;mask++){
            Timbre t;t.muted=mask&1;t.active=mask&2?4:5;
            x.trial=mask&4?.299f:.297f;
            x.trialRaw=mask&8?.35f:.34f;
            t.level=mask&16?-1.251f:-1.25f;
            t.change=mask&32?.0401f:.04f;
            t.onsets=mask&64?3:4;
            t.attack=mask&128?-1.501f:-1.5f;
            auto f=x.assessTrack(t);
            F::Kind kinds[]={F::Muted,F::Short,F::Gain,F::Raw,F::Level,F::Shape,F::Onsets,F::Attack};
            F::Kind expected=F::None;
            for(int bit=0;bit<8;bit++)if(mask&(1<<bit)){expected=kinds[bit];break;}
            assert(f.kind==expected&&x.passes(t)==(mask==0));
            ++seen;
        }
        x.original.onsets=0;x.trial=.25f;x.trialRaw=.32f;
        Timbre t;t.active=5;t.onsets=4;t.attack=-10;
        assert(x.passes(t));
        x.phase=Review::Declined;x.prediction.active=true;x.prediction.pick=1;
        x.finding={F::Focus,.3f,.31f,25,Kick};
        assert(x.extendForecast());
        x.finding={F::Gain,.3f,.3f};x.phase=Review::Declined;assert(x.recordTrial());
        x.finding={};x.phase=Review::Better;assert(!x.recordTrial());
        assert(x.series.items[1].finding.id==25&&x.series.items[1].finding.role==Kick);
        assert(x.series.items[0].finding.kind==F::Gain&&x.finding.kind==F::None);
        std::cout<<"PASS measured reasons, "<<seen<<" gate combinations, priority and retention"<<std::endl;
    }
    Review r;
    r.from=50;r.to=58;r.beginSeries();
    assert(r.series.count==3&&r.to==54);
    auto add=[&](float risk,bool ok){
        r.trial=risk;r.trialRaw=risk*.5f;r.mixAfter.high=r.to*.01f;
        r.busVerdict=ok?BusPass::Verdict::Ok:BusPass::Verdict::Mono;
        r.phase=ok?Review::Better:Review::Declined;
        return r.recordTrial();
    };
    assert(add(.303f,true)&&r.to==58);
    assert(add(.302f,true)&&r.to==62);
    assert(!add(.270f,false));
    assert(r.series.winner==0&&r.to==54&&r.trial==.303f&&r.phase==Review::Better);
    assert(r.busVerdict==BusPass::Verdict::Ok&&r.mixAfter.high==54*.01f);
    r.to=58;r.beginSeries();
    assert(add(.305f,true)&&add(.3035f,true)&&!add(.302f,true));
    assert(r.series.winner==1&&r.to==58);
    r.from=74.4f;r.to=75;r.beginSeries();
    assert(r.to>r.from&&r.series.count==3);
    assert(add(.3f,false)&&add(.28f,false)&&!add(.27f,false));
    assert(r.series.winner==-1&&r.phase==Review::Declined&&r.to==75);
    for(int i=1;i<3;i++)assert(r.series.items[i].depth>r.series.items[i-1].depth);
    r.from=40;r.to=55;r.beginSeries();
    assert(r.series.items[2].depth==55);
    for(int pick=0;pick<3;pick++){
        Review x;x.phase=Review::Better;x.prediction.active=true;x.prediction.pick=pick;
        for(int i=0;i<3;i++)x.prediction.rows[i].depth=54.f+i*4;
        x.to=x.prediction.rows[pick].depth;x.trial=.301f;
        assert(x.extendForecast()&&!x.canExtend()&&x.series.items[pick].measured);
        for(int j=1;j<=2;j++){
            assert(x.series.current!=pick&&!x.series.items[x.series.current].measured);
            x.phase=Review::Better;x.trial=.300f;
            assert(x.recordTrial()==(j==1));
        }
        assert(x.series.winner==0&&x.to==54&&x.series.done==3);
    }
    std::cout<<"PASS series, feasible minimum, tolerance, veto, restoration, all declined, depth limits\n";
}
