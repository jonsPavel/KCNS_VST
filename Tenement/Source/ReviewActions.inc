// Node methods. Group commands run under the registry lock. A trial stores
// instance numbers, never borrowed node pointers between commands.
void stopTrial(){
    for(auto* n:registry().nodes)if(n->auditionOwner.load()==number||n->auditDesk.load()==number){
        n->auditionOwner=0;n->auditDesk=0;n->audit=false;n->capture.enabled=false;
    }
}
bool sameSetup(const std::vector<Node*>& peers)const{
    if(review.target<0||size_t(review.target)>=peers.size()||num(Group)!=review.house||
       peers.size()!=review.baseline.size())return false;
    for(size_t i=0;i<peers.size();i++)
        if(peers[i]->number!=review.baseline[i].id||peers[i]->signature()!=review.baseline[i].settings)return false;
    return true;
}
void ratePass(const std::vector<Node*>& peers,const std::vector<Stats>& dry,
              std::vector<Stats>& wet,const std::vector<Plan>& raw){
    const bool trying=review.phase==Review::Playing;
    if(!trying)review={};
    review.phase=trying?Review::Mismatch:Review::NoMove;
    if(trying&&(!sameSetup(peers)||!peers[review.target]->heardTrial.load()))return;
    std::vector<Review::Source> sources(peers.size());
    for(size_t i=0;i<peers.size();i++){
        auto* p=peers[i];auto& s=sources[i];
        s.id=p->number;s.settings=p->signature();
        if(s.settings!=p->checkSettings.load()||p->automationChanged.load())return;
        auto& a=p->capture;auto& b=p->rendered;
        int n=a.count.load();
        if(n!=b.count.load()||n<5)return;
        s.start=a.frames[0].time;
        double sumA=0,sumB=0;
        for(int j=0;j<n;j++){
            const auto& x=a.frames[j];const auto& y=b.frames[j];
            if(x.time!=s.start+j||x.time!=y.time)return;
            s.power.push_back(x.full);sumA+=x.full;sumB+=y.full;
            for(int k=0;k<16;k++)s.bands[k]+=x.bands[k];
        }
        if(trying&&!review.baseline[i].matches(s))return;
        if(!dry[i].n&&!wet[i].n)continue;
        if(!dry[i].n||!p->timbreReady.load()||!Review::matchPower(wet[i],sumA,sumB))return;
    }
    auto matched=optimise(wet);
    if(trying){
        int key=review.role==Bass?Kick:Lead;
        review.trial=Review::meanRisk(wet,matched,key);
        review.trialRaw=Review::meanRisk(wet,raw,key);
        review.phase=Review::Declined;
        for(size_t i=0;i<wet.size();i++)if((wet[i].role==Lead||wet[i].role==Kick)&&
            matched[i].riskBefore>review.focus[i]+.003f)return;
        if(review.passes(peers[review.target]->timbre))review.phase=Review::Better;
        return;
    }
    float best=0;
    for(size_t i=0;i<peers.size();i++){
        auto* p=peers[i];int role=dry[i].role;
        if(role==Lead||role==Kick||dry[i].n<5||!p->timbreReady.load())continue;
        float authority=.01f*std::min(p->get(Power),p->get(Limit)),cut=p->get(Cut);
        if(authority<.1f||cut<.1f||cut>=74.5f||p->timbre.muted)continue;
        // Only use a learned curve that actually intersects this section.
        // A capture can begin halfway through a frame. Never apply that
        // frame before the first sample the musician actually checked.
        int start=sources[i].start,stop=start+int(sources[i].power.size());
        auto boundary=[&](int t){return int64_t(std::ceil(t*double(p->rate.load())/25.));};
        if(p->capture.frames[0].sampleCount<boundary(start+1)-boundary(start))++start;
        int hits=0;
        for(int j=0;j<dry[i].n;j++){
            int t=dry[i].f[j].time;if(t<0)continue;
            auto z=p->sectionCoverage(t);
            if(t>=start&&t<stop&&p->sections.eligible(z,t))hits++;
        }
        if(hits<3)continue;
        int key=role==Bass?Kick:Lead;
        float risk=Review::meanRisk(wet,matched,key);
        float burden=matched[i].riskBefore;
        if(risk<.08f||burden<.04f)continue;
        float rank=risk*burden*authority*std::sqrt(float(hits)/dry[i].n);
        if(rank<=best)continue;
        best=rank;review.target=int(i);review.band=p->num(Band);review.role=role;
        review.from=cut;review.to=std::min(75.f,cut+std::round(5+10*sat(risk)));
        review.score=risk;review.raw=Review::meanRisk(wet,raw,key);
        review.first=start;review.end=stop;
        review.original=p->timbre;
    }
    if(review.target>=0){
        review.phase=Review::Offer;review.house=num(Group);
        for(auto& p:matched)review.focus.push_back(p.riskBefore);
        review.baseline=std::move(sources);
    }
}
