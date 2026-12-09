#pragma once
#include "Core.h"
namespace home::drumkey {
// A low transient cue for Bass when no explicit Kick is assigned. This never
// creates an audio stem and never adds the drum bus twice to the mix.
struct Event {int slot;float confidence;};
inline std::vector<Event> detect(const Stats& drums){
    std::vector<Event> events;
    if(drums.role!=Drums||drums.n<2||drums.n>N)return events;
    const int first=drums.f[0].time;
    if(first<0||first>0x1fffffff-N)return events;
    int last=drums.f[drums.n-1].time;
    if(last<first||last>=first+N)return events;
    const int span=last-first+1;
    if(span<2||span>N)return events;
    std::vector<float> low(span*4),full(span*4),levels;
    for(int i=0;i<drums.n;i++){
        auto& f=drums.f[i];
        if(f.time<first||f.time-first>=span||(i&&f.time<=drums.f[i-1].time))return {};
        for(int q=0;q<4;q++){
            int u=4*(f.time-first)+q;
            low[u]=f.shortLow[q];full[u]=f.shortPower[q];
            if(!std::isfinite(low[u]+full[u])||low[u]<0||full[u]<0)return {};
            if(low[u]>1.e-9f)levels.push_back(low[u]);
        }
    }
    if(levels.size()<3)return events;
    auto it=levels.begin()+(levels.size()*95)/100;
    std::nth_element(levels.begin(),it,levels.end());
    float floor=std::max(1.e-8f,*it*.032f);
    for(int i=0;i+5<int(low.size());i++){
        if(low[i]<floor)continue;
        float prev=0,body=0,total=0,peak=0,late=0;
        for(int j=std::max(0,i-6);j<i;j++)prev+=low[j]/6;
        for(int j=i;j<i+6;j++){
            body+=low[j];total+=full[j];peak=std::max(peak,low[j]);
        }
        if(body<6*floor||body<30*prev||body<1.65f*peak||body<.45f*total)continue;
        // Ignore stable sub notes. A decline or a trough must actually be
        // visible before the end of capture. Allow a later kick to retrigger.
        bool decayed=false;
        for(int j=i+6;j+2<int(low.size())&&j<i+24;j++){
            late=(low[j]+low[j+1]+low[j+2])/3;
            if(late<.32f*peak){decayed=true;break;}
        }
        if(!decayed)continue;
        float confidence=.6f+.4f*sat((body/(total+1.e-16f)-.45f)/.3f);
        events.push_back({4*first+i,confidence});
        i+=10;
    }
    return events;
}
inline void apply(const std::vector<Stats>& data,std::vector<Plan>& plans){
    bool bass=false;
    for(auto& a:data){
        if(a.role==Kick)return;
        if(a.role==Bass&&a.n>0&&a.amount>0)bass=true;
    }
    if(!bass)return;
    std::vector<Event> hits;
    for(auto& a:data)if(a.role==Drums){
        auto detected=detect(a);
        hits.insert(hits.end(),detected.begin(),detected.end());
    }
    if(hits.empty())return;
    constexpr float envelope[]={.85f,1,1,1,.96f,.90f,.82f,.70f,.56f,.42f,.28f,.16f,.07f,.02f};
    for(size_t j=0;j<data.size();++j){
        const auto& a=data[j];auto& p=plans[j];
        if(a.role!=Bass||a.amount<=0||a.n<1||a.n>N||p.count||p.depth>0)continue;
        int first=a.f[0].time;
        if(first<0||first>0x1fffffff-N||a.f[a.n-1].time<first||a.f[a.n-1].time>=first+N)continue;
        std::vector<float> lane(4*N);
        for(auto h:hits)for(int k=0;k<14;k++){
            auto u=int64_t(h.slot)-first*4+k;
            if(u>=0&&u<4*N)lane[u]=std::max(lane[u],h.confidence*envelope[k]);
        }
        bool active=false;
        for(int i=0;i<a.n;i++){
            auto& f=a.f[i];
            if(f.time<first||f.time>=first+N)continue;
            int offset=f.time-first;
            p.tick[i]=f.time;
            for(int q=0;q<4;q++){
                float e=f.shortLow[q],power=f.shortPower[q];
                if(!(power>1.e-9f&&e>0))continue;
                float share=sat((e/power-.12f)/.4f);
                float strength=sat(e/(.045f*a.level*a.level+1.e-12f));
                int v=int(std::lround(255*lane[4*offset+q]*share*strength));
                active|=v>0;p.fine[i]|=uint32_t(v)<<(8*q);p.env[i]+=v;
            }
            p.env[i]=(p.env[i]+2)/4;
        }
        if(active){p.count=a.n;p.band=0;p.depth=.30f;}
    }
}
}
