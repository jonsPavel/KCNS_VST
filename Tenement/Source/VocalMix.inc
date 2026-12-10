// Inside Review. Calculated once at Result, never in processBlock.
struct VocalMix {
    struct Track {int id,rate;uint64_t signature;};
    struct Row {float before=0,after=0;float delta()const{return after-before;}};
    struct Result {
        Row lead,other;
        int voices=0,leads=0,instruments=0,rises=0,id=0,role=Off;
    } result;
    std::vector<Track> tracks;
    static constexpr float tolerance=.003f;
    static bool voice(int role){return role==Lead||role==Double;}
    static bool backing(int role){return role==Guitar||role==Synth||role==Drums||role==FX;}

    // This is the final consumer of both scratch captures on a baseline
    // pass. Reuse their storage instead of duplicating ten minutes of frames.
    void measure(std::vector<Stats>& dry,std::vector<Stats>& wet,
                 const std::vector<Plan>& matched,const std::vector<Source>& sources){
        result={};tracks.clear();
        if(dry.empty()||wet.size()!=dry.size()||matched.size()!=dry.size()||sources.size()!=dry.size())return;
        Result out;
        for(size_t i=0;i<dry.size();++i){
            const auto& s=sources[i];
            if(!s.span.valid()||s.rate<=0||s.rate!=sources[0].rate||
               s.span.first!=sources[0].span.first||s.span.end!=sources[0].span.end||
               s.start!=sources[0].start||s.power.size()!=sources[0].power.size())return;
            if(!dry[i].n)continue;
            if(dry[i].role==Lead)++out.leads;
            if(voice(dry[i].role))++out.voices;
            if(backing(dry[i].role))++out.instruments;
        }
        if(!out.leads||!out.instruments)return;
        // Both sides keep identical processed instruments. Only Lead and
        // Double switch between input and level-matched chain output.
        for(size_t i=0;i<dry.size();++i)
            if(!voice(dry[i].role))std::swap(dry[i],wet[i]);
        collective::Observation scratch;
        auto reference=optimise(dry,false,false,&scratch);
        float largest=0;
        for(size_t i=0;i<dry.size();++i){
            if(!dry[i].n)continue;
            Row row{reference[i].riskBefore,matched[i].riskBefore};
            if(dry[i].role==Lead){
                out.lead.before+=row.before/out.leads;
                out.lead.after+=row.after/out.leads;
            }
            if(!backing(dry[i].role)||std::max(row.before,row.after)<=0)continue;
            if(row.delta()>tolerance)++out.rises;
            // Prefer a rise, otherwise show the largest reduction.
            float rank=row.delta()>tolerance?2+row.delta():std::abs(row.delta());
            if(!out.id||rank>largest){
                largest=rank;out.other=row;out.role=dry[i].role;out.id=sources[i].id;
            }
        }
        if(!out.id)return;
        for(const auto& s:sources)tracks.push_back({s.id,s.rate,s.settings});
        result=out;
    }
} vocals;
