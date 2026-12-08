#pragma once
#include "Core.h"

// Called by Build, never by processBlock. All stored energies are linear powers.
// The 16 positions sample the ERB-number axis sparsely. This is a relative
// competition model, not a calibrated hearing threshold or a loudness meter.
namespace home {
namespace collective {
using Spectrum=std::array<float,16>;
constexpr int broad[16]={0,1,1,2,2,3,3,3,4,4,4,4,5,5,5,5};
constexpr float centre[16]={60,147,261,410,603,854,1182,1609,2165,2889,3832,5061,6662,8747,11463,15000};
struct Window {
    Spectrum lead{},bed{},kick{},bass{};
    float vocalActivity=0,hitActivity=0;
    Spectrum& group(int role){
        return role==Lead?lead:role==Kick?kick:role==Bass?bass:bed;
    }
};
inline bool valid(const Stats& a){
    return a.n>0 && a.role>Off && a.role<Desk && a.level>1.e-7f && std::isfinite(a.level);
}
inline Spectrum spread(const Frame& f){
    Spectrum out{};
    float sum=0;
    for(float z:f.bands)sum+=z;
    // Fallback for old six-band captures. One interpolation cell either side,
    // slightly more upward spread. Coefficients are tunable engineering priors.
    if(sum<=1.e-15f){
        constexpr float divisor[B]={1,2,2,3,4,4};
        for(int k=0;k<16;++k)out[k]=f.e[broad[k]]/divisor[broad[k]];
    }else for(int k=0;k<16;++k){
        out[k]=.83f*f.bands[k]+.115f*f.bands[k?k-1:0]+.055f*f.bands[k<15?k+1:15];
    }
    return out;
}
inline float power(float db){return std::pow(10.f,db*.1f);}
// Approximate broad filter shapes for ranking only. The actual display and
// processor use their own exact digital response.
inline std::array<float,3> response(float hz){
    float lo=hz/160.f,hi=7000.f/hz,t=.85f*(hz/1800.f-1800.f/hz);
    return {1/(1+lo*lo*lo*lo),1/(1+t*t),1/(1+hi*hi*hi*hi)};
}
struct Lane {
    std::vector<int> index;
    float peak=0,coherence=0;
};
// Weighted fraction of competing power in the key's bands. On background
// tracks the denominator uses THIS track's original energy. On the focus
// track it uses key energy. Fixed weights allow before/after comparison.
inline float evaluate(const Stats& a,const Lane& lane,const std::vector<Window>& mix,
                      Plan* fit){
    bool low=a.role==Kick||a.role==Bass,focus=a.role==Kick||a.role==Lead;
    const bool build=fit&&!focus&&a.amount>0;
    std::vector<Bands> activity(build?a.n:0);
    Bands burden{};
    std::array<float,3> conflict{},support{};
    float cost=0,total=0;
    for(int i=0;i<a.n;++i){
        auto& w=mix[lane.index[i]];
        auto& key=low?w.kick:w.lead;
        float active=low?w.hitActivity:w.vocalActivity;
        auto& background=low?w.bass:w.bed;
        auto e=spread(a.f[i]);
        float keyPeak=0,ownPeak=0;
        for(int k=0;k<16;++k){
            keyPeak=std::max(keyPeak,key[k]);
            ownPeak=std::max(ownPeak,e[k]);
        }
        for(int k=low?0:1;k<(low?3:16);++k){
            int j=broad[k];
            if(e[k]<ownPeak*.005f||e[k]<=1.e-14f)continue;
            total+=e[k];
            auto shape=response(centre[k]);
            if(build)for(int r=0;r<3;++r)support[r]+=e[k]*shape[r];
            if(key[k]<.008f*keyPeak||key[k]<=1.e-13f)continue;
            float share=background[k]/(key[k]+background[k]+1.e-14f);
            float salience=active*sat(key[k]/(.18f*keyPeak+1.e-14f));
            float value=e[k]*share*salience;
            cost+=value;
            if(!build)continue;
            burden[j]+=value;
            float motion=std::sqrt(share*salience*sat(e[k]/(.14f*ownPeak+1.e-14f)));
            activity[i][j]=std::max(activity[i][j],motion);
            for(int r=0;r<3;++r)conflict[r]+=value*shape[r];
        }
    }
    if(build&&total>0){
        auto& p=*fit;
        p.band=int(std::max_element(burden.begin(),burden.end())-burden.begin());
        // Static EQ is reserved for persistent collisions. Avoid carving a
        // sustained bass for a short kick, or cutting untouched registers.
        for(int r=0;r<3;++r){
            float share=conflict[r]/(support[r]+1.e-12f);
            float relevance=sat(support[r]/(.20f*total));
            p.eq[r]=-(low?.70f:1.85f)*relevance*sat((share-.21f)/.53f);
        }
        if(burden[p.band]>.008f*total){
            // Search six reductions plus bypass. Penalise pumping and damage
            // to drum attacks. Unmatched times are explicitly dry.
            float best=1.e30f;
            for(int step=0;step<=6;++step){
                float d=.1f*step,loss=0,last=0;
                for(int i=0;i<a.n;++i){
                    float z=activity[i][p.band],cut=z*d*sat(a.amount);
                    float residual=z*(1-cut);
                    float penalty=a.role==Drums?2.1f:low?1.45f:1.08f;
                    float change=cut-last;
                    loss+=a.f[i].e[p.band]*(residual*residual+penalty*cut*cut+.14f*change*change);
                    last=cut;
                }
                if(loss<best){best=loss;p.depth=d;}
            }
            if(p.depth>0)for(int i=0;i<a.n;++i){
                p.tick[i]=a.f[i].time;
                p.env[i]=int(std::lround(255.f*activity[i][p.band]));
                ++p.count;
            }
        }
    }
    return sat(cost/(total+1.e-12f));
}
} // namespace collective

inline std::vector<Plan> optimise(const std::vector<Stats>& data){
    using namespace collective;
    std::vector<Plan> plans(data.size());
    std::vector<Lane> lanes(data.size());
    std::vector<int> times;
    std::vector<float> refs;
    for(auto& a:data)if(valid(a)){
        refs.push_back(20*std::log10(a.level/weight(a.role)));
        for(int i=0;i<a.n;++i)times.push_back(a.f[i].time);
    }
    if(refs.size()<2)return plans;
    std::sort(refs.begin(),refs.end());
    float centreDb=.5f*(refs[(refs.size()-1)/2]+refs[refs.size()/2]);
    std::sort(times.begin(),times.end());
    times.erase(std::unique(times.begin(),times.end()),times.end());
    std::vector<Window> mix(times.size());
    int ranks[Desk]{};
    for(size_t j=0;j<data.size();++j){
        auto& a=data[j];if(!valid(a))continue;
        auto& p=plans[j];auto& lane=lanes[j];
        lane.index.reserve(a.n);
        for(int i=0;i<a.n;++i){
            auto& f=a.f[i];
            int pos=int(std::lower_bound(times.begin(),times.end(),f.time)-times.begin());
            lane.index.push_back(pos);
            // Ignore key tails below -30 dB relative to active RMS.
            // Smoothly reach full salience at -15 dB.
            if(a.role==Kick||a.role==Lead){
                float framePower=0;for(float x:f.e)framePower+=x;
                float u=sat((framePower/(a.level*a.level+1.e-15f)-.001f)/.03062f);
                auto& value=a.role==Kick?mix[pos].hitActivity:mix[pos].vocalActivity;
                value=std::max(value,u*u*(3.f-2.f*u));
            }
            lane.peak=std::max(lane.peak,f.peak);
            lane.coherence+=std::clamp(f.correlation,-1.f,1.f);
            auto& group=mix[pos].group(a.role);
            auto e=spread(f);
            for(int k=0;k<16;++k)group[k]+=e[k];
        }
        lane.coherence/=a.n;
        if(a.amount<=0)continue;
        float delta=centreDb-20*std::log10(a.level/weight(a.role));
        float cap=std::clamp(20*std::log10(.89f/std::max(.01f,lane.peak)),0.f,1.25f);
        if(a.role==FX||a.n<4)cap=0;
        p.trim=std::clamp(.34f*delta,-3.5f,cap);
        if(a.role==Double||a.role==Guitar||a.role==Synth||a.role==FX){
            float side=(ranks[a.role]++%2?-1.f:1.f);
            p.pan=side*(a.role==Double?.44f:.19f)*sat((lane.coherence+.15f)*1.4f);
        }
        p.width=1.f-.26f*sat((.24f-lane.coherence)*2);
        if(a.role==Bass||a.role==Kick)p.width=std::min(.91f,p.width);
    }
    for(size_t j=0;j<data.size();++j)if(valid(data[j]))
        plans[j].riskBefore=evaluate(data[j],lanes[j],mix,&plans[j]);
    // Estimate the combined result after all simultaneous controls. This
    // intentionally omits downstream non-linear processing and phase sums.
    for(auto& w:mix){w.lead={};w.bed={};w.kick={};w.bass={};}
    for(size_t j=0;j<data.size();++j){
        const auto& a=data[j];if(!valid(a))continue;
        auto& p=plans[j];float q=sat(a.amount);
        if(a.role!=Lead&&a.role!=Kick&&p.riskBefore>.09f)p.trim=std::min(p.trim,0.f);
        Spectrum gain{};
        for(int k=0;k<16;++k){
            auto shape=response(centre[k]);float db=p.trim;
            for(int b=0;b<3;++b)db+=shape[b]*p.eq[b];
            gain[k]=power(q*db);
        }
        for(int i=0;i<a.n;++i){
            auto& group=mix[lanes[j].index[i]].group(a.role);
            auto e=spread(a.f[i]);
            float g=1-q*p.depth*(p.env[i]/255.f);
            for(int k=0;k<16;++k)group[k]+=e[k]*gain[k]*(broad[k]==p.band?g*g:1.f);
        }
    }
    for(size_t j=0;j<data.size();++j)if(valid(data[j]))
        plans[j].riskAfter=evaluate(data[j],lanes[j],mix,nullptr);
    return plans;
}
} // namespace home
