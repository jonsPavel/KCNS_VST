#pragma once
#include "Optimizer.h"
#include "Timbre.h"
#include "BusReview.h"

namespace home {
// All analysis here happens on Desk commands, outside processBlock.
struct PassRange {
    int64_t first=0,end=0;
    bool valid()const{return first>=0&&end>first;}
};
// One audio writer. Publish only complete blocks from the requested capture.
// The command thread rejects discontinuities and concurrent updates.
struct RangeCapture {
    static_assert(std::atomic<int64_t>::is_always_lock_free);
    std::atomic<unsigned> stamp{0};
    std::atomic<int> published{0};
    std::atomic<int64_t> first{0},end{0};
    std::atomic<bool> broken{false};
    void begin(int generation,int64_t position){
        ++stamp;
        if(published.load()!=generation){
            first=position;broken=false;
        }else if(end.load()!=position)broken=true;
    }
    void finish(int generation,int64_t stop){
        end=stop;published=generation;++stamp;
    }
    PassRange read(int generation)const{
        unsigned seq=stamp.load();
        if((seq&1)||!generation||published.load()!=generation||broken.load())return {};
        PassRange span{first.load(),end.load()};
        return stamp.load()==seq?span:PassRange{};
    }
};
struct Review {
    enum Phase { Idle, NoMove, Offer, Playing, Better, Declined, Mismatch, Saved };
    Phase phase=Idle;
    enum class Issue { None, Setup, Transport, Capture, NotHeard, Automation, Start,
                       Duration, Power, Spectrum, Signal, Bus };
    Issue issue=Issue::None;
    int issueId=0;
    struct Offset {
        PassRange reference,actual;
        int rate=0;
        bool visible()const{
            return rate>0&&reference.valid()&&actual.valid()&&
                (reference.first!=actual.first||reference.end!=actual.end);
        }
    } offset;
    void mismatch(Issue why,int id=0){
        phase=Mismatch;issue=why;issueId=id;offset={};
    }
    bool canRetry()const{
        return phase==Mismatch&&issue!=Issue::None&&issue!=Issue::Setup&&
            issue!=Issue::Automation&&target>=0&&size_t(target)<baseline.size()&&
            (!series.count||(series.current<series.count&&!series.items[series.current].measured));
    }
    BusPass mixBefore,mixAfter;
    BusPass::Verdict busVerdict=BusPass::Verdict::Unavailable;
    struct Source {
        int id=0;
        uint64_t settings=0;
        std::vector<float> power;
        Auditory bands{};
        PassRange span;
        int start=-1;
        int rate=0;
        Issue difference(const Source& b)const{
            if(id!=b.id||settings!=b.settings||rate!=b.rate)return Issue::Setup;
            if(span.valid()!=b.span.valid())return Issue::Capture;
            if(span.valid()){
                if(span.first!=b.span.first)return Issue::Start;
                if(span.end!=b.span.end)return Issue::Duration;
            }
            if(start!=b.start)return Issue::Start;
            if(power.size()!=b.power.size())return Issue::Duration;
            auto near=[](const auto& a,const auto& z){
                double total=0,diff=0;
                for(size_t j=0;j<a.size();j++){
                    total+=a[j]+z[j];diff+=std::abs(a[j]-z[j]);
                }
                return diff<=.005*total+1.e-12;
            };
            if(!near(power,b.power))return Issue::Power;
            return near(bands,b.bands)?Issue::None:Issue::Spectrum;
        }
        bool matches(const Source& b)const{return difference(b)==Issue::None;}
    };
    #include "VocalMix.inc"
    std::vector<Source> baseline;
    int target=-1,role=0,band=0,first=0,end=0,house=0;
    float from=0,to=0,score=0,trial=0,raw=0,trialRaw=0;
    Timbre original;
    struct Forecast {
        static constexpr float maxLoss=1.25f,minGain=.002f;
        struct Row {
            float depth=0,risk=0,loss=0;
            bool viable=false,computed=false;
            void assess(float initial){
                computed=std::isfinite(risk)&&std::isfinite(loss);
                viable=computed&&loss<=maxLoss&&initial-risk>=minGain;
            }
        };
        bool complete()const{return rows[0].computed&&rows[1].computed&&rows[2].computed;}
        bool noPick()const{return pick<0&&complete();}
        std::array<Row,3> rows{};
        int pick=-1;
        bool active=false;
    } prediction;
    struct Finding {
        enum Kind { None, Bus, Focus, Muted, Short, Gain, Raw, Level, Shape, Onsets, Attack };
        Kind kind=None;
        float before=0,after=0;
        int id=0,role=0;
    } finding;
    struct Series {
        struct Result {
            float depth=0,risk=0,rawRisk=0;
            BusPass bus;
            BusPass::Verdict verdict=BusPass::Verdict::Unavailable;
            bool passed=false,measured=false;
            Finding finding;
        };
        std::array<Result,3> items{};
        int count=0,done=0,winner=-1,current=0;
    } series;
    // Tenths of a percentage point, just like the saved section lane.
    void beginSeries(){
        series={};
        const int base=int(std::lround(from*10)),limit=std::min(150,750-base);
        const int step=std::clamp(int(std::lround(to*10))-base,1,limit);
        int hi=std::min(limit,(3*step+1)/2);
        int mid=std::min(step,hi-1);
        int lo=std::min((step+1)/2,mid-1);
        for(int x:{lo,mid,hi})if(x>0)series.items[series.count++].depth=(base+x)*.1f;
        to=series.items[0].depth;
    }
    bool canExtend()const{
        return prediction.active&&prediction.pick>=0&&prediction.pick<3&&!series.count&&
            (phase==Better||phase==Declined);
    }
    // Keep cards in depth order even when we measured the strongest cut first.
    bool extendForecast(){
        if(!canExtend())return false;
        series={};series.count=3;series.current=prediction.pick;
        for(int i=0;i<3;i++)series.items[i].depth=prediction.rows[i].depth;
        prediction.active=false;
        return recordTrial();
    }
    // Called once after each actual pass. Rank only trials that cleared all
    // of the single-pass checks. Use one absolute tolerance from the global
    // minimum to avoid order-dependent chains of near-ties.
    bool recordTrial(){
        if(series.done>=series.count||(phase!=Better&&phase!=Declined))return false;
        auto& row=series.items[series.current];
        if(row.measured)return false;
        row={to,trial,trialRaw,mixAfter,busVerdict,phase==Better,true,finding};
        if(++series.done<series.count){
            series.current=0;
            while(series.items[series.current].measured)++series.current;
            to=series.items[series.current].depth;
            phase=Offer;
            return true;
        }
        float minimum=2.f;
        for(auto& x:series.items)if(x.passed)minimum=std::min(minimum,x.risk);
        for(int i=0;i<series.count;i++){
            const auto& x=series.items[i];
            if(!x.passed||x.risk>minimum+.002f)continue;
            series.winner=i;to=x.depth;trial=x.risk;trialRaw=x.rawRisk;
            mixAfter=x.bus;busVerdict=x.verdict;finding=x.finding;phase=Better;
            break;
        }
        return false;
    }
    std::vector<float> focus;
    // Match total power on each stem independently. Uniform gain alone must
    // leave the competition metric unchanged. A silent output cannot win.
    static bool matchPower(Stats& wet,double dryPower,double wetPower){
        if(!(dryPower>0&&wetPower>1.e-8*dryPower)||!wet.n)return false;
        float ratio=float(dryPower/wetPower),amp=std::sqrt(ratio);
        wet.level*=amp;
        for(auto& v:wet.energy)v*=ratio;
        for(int j=0;j<wet.n;j++){
            auto& f=wet.f[j];
            for(auto& v:f.e)v*=ratio;
            for(auto& v:f.bands)v*=ratio;
            for(auto& v:f.shortPower)v*=ratio;
            for(auto& v:f.shortLow)v*=ratio;
            for(auto& row:f.slices)for(float& v:row)v*=ratio;
            f.peak*=amp;f.full*=ratio;f.hp*=ratio;
        }
        return true;
    }
    static float meanRisk(const std::vector<Stats>& data,const std::vector<Plan>& plans,int key){
        double sum=0;int n=0;
        for(size_t i=0;i<data.size();i++)if(data[i].role==key&&data[i].n){
            sum+=plans[i].riskBefore;n++;
        }
        return n?float(sum/n):0.f;
    }
    Finding assessTrack(const Timbre& t)const{
        using F=Finding;
        // Preserve the original order and fail closed on invalid comparisons.
        if(t.muted)return {F::Muted};
        if(t.active<5)return {F::Short,0,float(t.active)};
        if(!(score-trial>=.002f))return {F::Gain,score,trial};
        if(!(trialRaw<raw))return {F::Raw,raw,trialRaw};
        if(!(t.level>=original.level-1.25f))return {F::Level,original.level,t.level};
        if(!(t.change<=original.change+.04f))return {F::Shape,original.change,t.change};
        if(original.onsets){
            if(t.onsets!=original.onsets)return {F::Onsets,float(original.onsets),float(t.onsets)};
            if(!(t.attack>=original.attack-1.5f))return {F::Attack,original.attack,t.attack};
        }
        return {};
    }
    bool passes(const Timbre& t)const{return assessTrack(t).kind==Finding::None;}
};
}
