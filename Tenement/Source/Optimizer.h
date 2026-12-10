#pragma once
#include "Core.h"
#include "RoleBalance.h"
#include "Ensemble.h"
#include "Phrases.h"
#include "DrumKey.h"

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
    Quarters hit{},vocal{},back{},bottom{};
    float vocalActivity=0,hitActivity=0;
    Spectrum& group(int role){
        return role==Lead?lead:role==Kick?kick:role==Bass?bass:bed;
    }
};
inline float keyActivity(const Frame& f,float rms){
    float framePower=0;for(float x:f.e)framePower+=x;
    float u=sat((framePower/(rms*rms+1.e-15f)-.001f)/.03062f);
    return u*u*(3.f-2.f*u);
}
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
// Smooth the low spectrum over up to 160 ms. Never bridge a rest or
// allow history to create energy in an empty bin.
inline Spectrum context(const Stats& a,int i){
    auto s=spread(a.f[i]);
    float sum[3]{};int n=0;
    for(int j=i;j>=0 && i-j<4 && a.f[j].time==a.f[i].time-(i-j);--j){
        auto b=spread(a.f[j]);
        for(int k=0;k<3;++k)sum[k]+=b[k];
        ++n;
    }
    for(int k=0;k<3;++k)s[k]=.6f*s[k]+.4f*std::min(1.6f*s[k],sum[k]/n);
    return s;
}
inline Quarters profile(const Frame& f){
    Quarters z=f.shortPower;float high=*std::max_element(z.begin(),z.end());
    if(high<=0)z.fill(1.f);
    else for(auto& v:z)v=sat((v/high-.001f)/.25f);
    return z;
}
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
    std::vector<Quarters> gates(build?a.n:0);
    // Up to 225,000 weighted terms per track. Accumulating in float can
    // move a repeated scene across the 0.002 review tolerance.
    std::array<double,B> burden{};
    std::array<double,3> conflict{},support{};
    double cost=0,total=0;
    for(int i=0;i<a.n;++i){
        auto& w=mix[lane.index[i]];
        auto& key=low?w.kick:w.lead;
        float active=low?w.hitActivity:w.vocalActivity;
        auto& background=low?w.bass:w.bed;
        auto e=context(a,i);
        auto gate=profile(a.f[i]);
        auto& pulse=low?w.hit:w.vocal;
        auto& bed=low?w.bottom:w.back;
        float overlap=0,weight=0;
        for(int q=0;q<4;++q){
            weight+=gate[q];
            gate[q]*=focus?bed[q]:pulse[q];
            overlap+=gate[q];
        }
        overlap/=std::max(1.e-9f,weight);
        if(build)gates[i]=gate;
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
            float value=e[k]*share*salience*overlap;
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
            float share=float(conflict[r]/(support[r]+1.e-12));
            float relevance=sat(float(support[r]/(.20*total)));
            p.eq[r]=-(low?.70f:1.85f)*relevance*sat((share-.21f)/.53f);
        }
        if(burden[p.band]>.008f*total){
            // Search six reductions plus bypass. Penalise pumping and damage
            // to drum attacks. Unmatched times are explicitly dry.
            double best=1.e30;
            for(int step=0;step<=6;++step){
                float d=.1f*step,last=0;
                double loss=0;
                for(int i=0;i<a.n;++i){
                    for(float presence:gates[i]){
                    float z=activity[i][p.band]*presence,cut=z*d*sat(a.amount);
                    float residual=z*(1-cut);
                    float penalty=a.role==Drums?2.1f:low?1.45f:1.08f;
                    float change=cut-last;
                    loss+=a.f[i].e[p.band]*(residual*residual+penalty*cut*cut+.14f*change*change);
                    last=cut;
                    }
                }
                if(loss<best){best=loss;p.depth=d;}
            }
            if(p.depth>0&&Voice::eligible(a.role))p.voice.resize(a.n);
            if(p.depth>0)for(int i=0;i<a.n;++i){
                p.tick[i]=a.f[i].time;
                for(int q=0;q<4;++q){
                    int v=int(std::lround(255.f*activity[i][p.band]*gates[i][q]));
                    p.fine[i]|=uint32_t(v)<<(8*q);p.env[i]+=v;
                }
                p.env[i]=(p.env[i]+2)/4;
                if(!p.voice.empty()&&p.fine[i])
                    p.voice[i]=Voice::encode(p.tick[i],a.role,p.band,activity[i]);
                ++p.count;
            }
        }
    }
    return sat(float(cost/(total+1.e-12)));
}
// Optional command-thread snapshot for evaluating changes to a measured mix.
struct Observation {std::vector<Window> mix;std::vector<Lane> lanes;};
#include "RelayBuild.h"
#include "PhraseBuild.h"
} // namespace collective

inline std::vector<Plan> optimise(const std::vector<Stats>& data,bool useEnsemble=false,bool usePhrases=false,collective::Observation* observed=nullptr){
    using namespace collective;
    std::vector<Plan> plans(data.size());
    std::vector<Lane> lanes(data.size());
    std::vector<int> times;
    balance::Reference reference;
    std::vector<balance::Level> levels(data.size());
    int sources=0;
    for(size_t i=0;i<data.size();++i)if(valid(data[i])){
        const auto& a=data[i];
        levels[i]=balance::estimate(a);
        reference.add(a.role,levels[i]);++sources;
        for(int i=0;i<a.n;++i)times.push_back(a.f[i].time);
    }
    if(sources<2)return plans;
    float centreDb=reference.centre();
    std::sort(times.begin(),times.end());
    times.erase(std::unique(times.begin(),times.end()),times.end());
    auto sharedTarget=rolePenalty(data,times,&levels);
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
                auto& value=a.role==Kick?mix[pos].hitActivity:mix[pos].vocalActivity;
                value=std::max(value,keyActivity(f,levels[j].rms));
            }
            lane.peak=std::max(lane.peak,f.peak);
            lane.coherence+=std::clamp(f.correlation,-1.f,1.f);
            auto& group=mix[pos].group(a.role);
            auto& w=mix[pos];
            auto& slots=a.role==Lead?w.vocal:a.role==Kick?w.hit:a.role==Bass?w.bottom:w.back;
            auto shape=profile(f);
            float activity=0;for(float z:f.e)activity+=z;
            float strength=sat((activity/(levels[j].rms*levels[j].rms+1.e-15f)-.001f)/.03062f);
            for(int q=0;q<4;++q)slots[q]=std::max(slots[q],shape[q]*strength);
            auto e=context(a,i);
            for(int k=0;k<16;++k)group[k]+=e[k];
        }
        lane.coherence/=a.n;
        if(a.amount<=0)continue;
        float delta=centreDb-20*std::log10(levels[j].rms/weight(a.role))-sharedTarget[j];
        float cap=std::clamp(20*std::log10(.89f/std::max(.01f,lane.peak)),0.f,1.25f);
        if(a.role==FX||levels[j].support<4)cap=0;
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
    if(observed){
        observed->mix=std::move(mix);observed->lanes=std::move(lanes);
        return plans; // only riskBefore is requested by the review
    }
    if(useEnsemble)ensemble::fit(data,levels,times,plans);
    drumkey::apply(data,plans);
    relay::build(data,lanes,levels,times.size(),plans);
    if(usePhrases)buildPhrases(data,lanes,times,levels,plans);
    // Estimate the combined result after all simultaneous controls. This
    // intentionally omits downstream non-linear processing and phase sums.
    for(auto& w:mix){w.lead={};w.bed={};w.kick={};w.bass={};}
    for(size_t j=0;j<data.size();++j){
        const auto& a=data[j];if(!valid(a))continue;
        auto& p=plans[j];float q=sat(a.amount);
        if(!useEnsemble&&a.role!=Lead&&a.role!=Kick&&p.riskBefore>.09f)p.trim=std::min(p.trim,0.f);
        Spectrum gain{};
        for(int k=0;k<16;++k){
            auto shape=response(centre[k]);float db=p.trim;
            for(int b=0;b<3;++b)db+=shape[b]*p.eq[b];
            gain[k]=power(q*db);
        }
        for(int i=0;i<a.n;++i){
            auto& group=mix[lanes[j].index[i]].group(a.role);
            auto e=context(a,i);
            auto weights=Voice::decode(p.voice.empty()?0:p.voice[i],a.f[i].time,a.role,p.band);
            weights[p.band]=1;
            Bands g2{};
            for(int u=0;u<4;++u){
                float d=q*p.depth*float((p.fine[i]>>(8*u))&255)/255.f;
                for(int j=0;j<B;j++){
                    float g=1-(p.relay.empty()?d*weights[j]:q*p.depth*p.relay[i].value(j,u));
                    g2[j]+=.25f*g*g;
                }
            }
            float restore=(!a.phraseEnabled||p.phrase.empty())?1.f:power(q*p.phrase[i]);
            for(int k=0;k<16;++k)group[k]+=e[k]*gain[k]*g2[broad[k]]*restore;
        }
    }
    for(size_t j=0;j<data.size();++j)if(valid(data[j]))
        plans[j].riskAfter=evaluate(data[j],lanes[j],mix,nullptr);
    return plans;
}
} // namespace home
