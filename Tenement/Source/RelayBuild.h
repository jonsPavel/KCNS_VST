#pragma once
// Included in home::collective. All allocation and ranking happens on Build.
namespace relay {
struct Entry {int track,frame;};
struct Signal {Bands e{};float peak=0,gate=0;};
inline Signal measure(const Frame& f,int q,float reference){
    Signal s;s.e=f.slices[q];
    bool timed=false;
    for(float x:f.shortPower)timed|=x>0;
    float power=f.shortPower[q];
    if(!timed){
        auto spec=spread(f);
        for(int k=0;k<16;k++)s.e[broad[k]]+=spec[k];
        for(float x:f.e)power+=x;
    }
    for(float x:s.e)s.peak=std::max(s.peak,x);
    s.gate=sat((power/(reference*reference+1.e-15f)-.001f)/.03f);
    if(s.peak<1.e-12f)s.gate=0;
    return s;
}
inline bool target(int role){return role==Guitar||role==Double||role==Synth||role==FX||role==Drums;}
struct BandMix {
    double sum=0,focus=0,kick=0;
    float best=0;
    int leader=Off;
    void add(float x,int role){
        sum+=x;
        if(role==Lead)focus+=x;
        if(role==Kick)kick+=x;
        if(x>best||(x==best&&role<leader)){best=x;leader=role;}
    }
};
inline float presence(const Signal& s,int b){
    return s.gate*sat((s.e[b]/(s.peak+1.e-14f)-.020f)/.105f);
}
inline float decision(const Signal& s,const BandMix& m,int b,int role,int& why){
    float x=s.e[b]*presence(s,b);
    if(role==Bass){
        if(b>1||m.kick<=1.e-12||x<=1.e-12)return 0;
        why=Kick;
        return sat(std::sqrt(presence(s,b)*float(x/(x+m.kick)))*sat(float(m.kick)/(x*.03f)));
    }
    float others=float(m.sum-double(x));
    if(x<=1.e-12f||others<=1.e-12f)return 0;
    float own=presence(s,b);
    if(own<=0)return 0;
    float strength=0;
    if(m.focus>1.e-12){
        // All simultaneous layers enter the pressure estimate, including
        // locked tracks. The lead cannot trigger a cut when absent in this bin.
        float bed=std::max(0.f,float(m.sum-m.focus));
        float pressure=bed/(bed+float(m.focus)+1.e-14f);
        float share=x/(bed+1.e-14f);
        strength=std::sqrt(own*pressure)*(.55f+.45f*std::sqrt(share));
        strength*=sat(float(m.focus)/(x*.018f+1.e-15f));
        why=Lead;
    }
    // A clearly dominant instrument keeps its own band. Equal peers are
    // deliberately left alone. This also works in passages without a lead.
    if(m.best>1.4f*x&&m.leader!=Lead&&role!=Drums){
        float ratio=x/m.best;
        float crowd=sat(others/(2.f*m.best));
        float v=.34f*own*sat((1-ratio*1.4f)*2)*sat(ratio*14)*(.7f+.3f*crowd);
        if(v>strength){why=m.leader;strength=v;}
    }
    if(role==Drums)strength*=.48f;
    if(b==0||b==5)strength*=.6f;
    return sat(strength);
}
inline void build(const std::vector<Stats>& data,const std::vector<Lane>& lanes,
                  const std::vector<balance::Level>& levels,size_t count,std::vector<Plan>& plans){
    // A legacy timed fixture can lack all sub-band observations. Preserve
    // its existing plan rather than interpreting missing data as silence.
    bool timed=false,observed=false;
    for(auto& a:data)if(valid(a)&&!observed)for(int i=0;i<a.n&&!observed;i++){
        for(float v:a.f[i].shortPower)timed|=v>0;
        for(auto& slice:a.f[i].slices)for(float v:slice)observed|=v>0;
    }
    if(timed&&!observed)return;
    bool hasKick=false;
    for(auto& a:data)if(valid(a)&&a.role==Kick)hasKick=true;
    std::vector<std::vector<Entry>> grid(count);
    std::vector<Bands> burden(data.size());
    for(size_t j=0;j<data.size();j++)if(valid(data[j])){
        auto& a=data[j];
        for(int i=0;i<a.n;i++)grid[lanes[j].index[i]].push_back({int(j),i});
        if((target(a.role)||(hasKick&&a.role==Bass))&&a.amount>0)plans[j].relay.resize(a.n);
    }
    std::vector<Signal> signals(data.size());
    for(auto& group:grid){
        if(group.size()<2)continue;
        for(int q=0;q<4;q++){
            BandMix mix[B]{};
            for(auto [j,i]:group){
                auto& a=data[j];auto& s=signals[j];
                s=measure(a.f[i],q,levels[j].rms);
                for(int k=0;k<B;k++)mix[k].add(s.e[k]*presence(s,k),a.role);
            }
            for(auto [j,i]:group){
                auto& p=plans[j];if(p.relay.empty())continue;
                auto& row=p.relay[i];auto& a=data[j];auto& s=signals[j];
                for(int k=0;k<B;k++){
                    int reason=0;
                    float w=decision(s,mix[k],k,a.role,reason);
                    unsigned v=unsigned(std::lround(255*w));
                    if(!v)continue;
                    unsigned best=0;
                    for(int u=0;u<q;u++)best=std::max(best,(row.gains[k]>>(8*u))&255u);
                    if(v>best)row.header=(row.header&~(15ULL<<(4*k)))|(uint64_t(reason)<<(4*k));
                    row.gains[k]|=v<<(8*q);
                    burden[j][k]+=w*s.e[k];
                }
            }
        }
    }
    for(size_t j=0;j<data.size();j++){
        auto& a=data[j];auto& p=plans[j];
        if(p.relay.empty())continue;
        p.voice.clear();
        auto peak=std::max_element(burden[j].begin(),burden[j].end());
        std::fill(p.fine.begin(),p.fine.end(),0);std::fill(p.env.begin(),p.env.end(),0);p.count=0;
        if(*peak<=0){p.depth=0;p.relay.clear();continue;}
        p.band=int(peak-burden[j].begin());
        p.depth=a.role==Drums?.30f:a.role==Bass?.40f:.50f;
        p.count=a.n;
        for(int i=0;i<a.n;i++){
            auto& row=p.relay[i];p.tick[i]=a.f[i].time;
            row.header|=RelayFrame::tag(p.tick[i],a.role,p.band);
            p.fine[i]=row.gains[p.band];
            for(int q=0;q<4;q++){
                unsigned highest=0;
                for(auto v:row.gains)highest=std::max(highest,(v>>(8*q))&255u);
                p.env[i]+=int(highest);
            }
            p.env[i]=(p.env[i]+2)/4;
        }
    }
}
}
