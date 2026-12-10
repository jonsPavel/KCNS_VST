// Node methods. Group commands run under the registry lock. A trial stores
// instance numbers, never borrowed node pointers between commands.
void stopTrial(){
    busCapture.cancel();
    for(auto* n:registry().nodes)if(n->auditionOwner.load()==number||n->auditDesk.load()==number){
        n->auditionOwner=0;n->auditDesk=0;n->audit=false;n->capture.enabled=false;
    }
}
bool sameSetup(const std::vector<Node*>& peers)const{
    if(review.target<0||size_t(review.target)>=peers.size()||num(Group)!=review.house||
       peers.size()!=review.baseline.size())return false;
    for(size_t i=0;i<peers.size();i++)
        if(peers[i]->number!=review.baseline[i].id||
           int(std::round(peers[i]->rate.load()))!=review.baseline[i].rate||peers[i]->signature()!=review.baseline[i].settings)return false;
    return true;
}
void ratePass(const std::vector<Node*>& peers,std::vector<Stats>& dry,
              std::vector<Stats>& wet,const std::vector<Plan>& raw){
    const bool trying=review.phase==Review::Playing;
    if(!trying)review={};
    review.phase=trying?Review::Mismatch:Review::NoMove;
    using I=Review::Issue;
    auto reject=[&](I why,int id=0){if(trying)review.mismatch(why,id);};
    if(trying&&!sameSetup(peers))return reject(I::Setup);
    if(trying)for(auto* node:peers)if(node->automationChanged.load())
        return reject(I::Automation,node->number);
    std::vector<Review::Source> sources(peers.size());
    for(size_t i=0;i<peers.size();i++){
        auto* p=peers[i];auto& s=sources[i];
        s.id=p->number;s.settings=p->signature();s.rate=int(std::round(p->rate.load()));
        if(s.settings!=p->checkSettings.load()||p->automationChanged.load())return reject(I::Automation,s.id);
        auto& a=p->capture;auto& b=p->rendered;
        int n=a.count.load();
        if(n!=b.count.load()||n<5)return reject(I::Capture,s.id);
        s.span=p->rangeCapture.read(a.request.load());
        if(!s.span.valid())return reject(I::Transport,s.id);
        s.start=a.frames[0].time;
        double sumA=0,sumB=0;
        for(int j=0;j<n;j++){
            const auto& x=a.frames[j];const auto& y=b.frames[j];
            if(x.time!=s.start+j||x.time!=y.time)return reject(I::Transport,s.id);
            s.power.push_back(x.full);sumA+=x.full;sumB+=y.full;
            for(int k=0;k<16;k++)s.bands[k]+=x.bands[k];
        }
        if(trying){
            auto issue=review.baseline[i].difference(s);
            if(issue!=I::None){
                reject(issue,s.id);
                if(issue==I::Start||issue==I::Duration)
                    review.offset={review.baseline[i].span,s.span,s.rate};
                return;
            }
        }
        if(!dry[i].n&&!wet[i].n)continue;
        if(!dry[i].n||!p->timbreReady.load()||!Review::matchPower(wet[i],sumA,sumB))return reject(I::Signal,s.id);
    }
    if(trying&&!peers[review.target]->heardTrial.load())
        return reject(I::NotHeard,peers[review.target]->number);
    auto sum=busCapture.read();
    // A continuous bus pass can still disagree with the completed stem
    // frames. Keep its own boundaries for diagnostics, never for acceptance.
    const bool busContiguous=sum.present&&!sum.broken;
    if(sum.present){
        // Stems publish completed 40 ms frames. The last partial frame can
        // still be pending if the host stops callbacks on transport stop.
        for(size_t i=0;i<sources.size();++i){
            const auto& src=sources[i];
            int64_t startTick=sum.first*25/std::max(1,sum.rate);
            int64_t lastTick=(sum.end-1)*25/std::max(1,sum.rate);
            int64_t next=src.start+int64_t(src.power.size());
            if(startTick!=src.start||lastTick<next-1||lastTick>next||
               sum.rate!=int(std::round(peers[i]->rate.load())))sum.broken=true;
        }
    }
    collective::Observation obs;
    auto matched=optimise(wet,false,false,trying?nullptr:&obs);
    if(trying){
        int key=review.role==Bass?Kick:Lead;
        review.trial=Review::meanRisk(wet,matched,key);
        review.trialRaw=Review::meanRisk(wet,raw,key);
        review.mixAfter=sum;
        review.busVerdict=review.mixBefore.compare(sum,&review.mixAfter.loss);
        if(review.busVerdict==BusPass::Verdict::Timing){
            reject(I::Bus);
            const auto& ref=review.mixBefore;
            if(ref.present&&!ref.broken&&busContiguous&&ref.rate==sum.rate)
                review.offset={{ref.first,ref.end},{sum.first,sum.end},sum.rate};
            return;
        }
        review.phase=Review::Declined;
        if(review.busVerdict!=BusPass::Verdict::Ok&&review.busVerdict!=BusPass::Verdict::Unavailable){
            review.finding={Review::Finding::Bus};return;
        }
        for(size_t i=0;i<wet.size();i++)if((wet[i].role==Lead||wet[i].role==Kick)&&
            matched[i].riskBefore>review.focus[i]+.003f){
            review.finding={Review::Finding::Focus,review.focus[i],matched[i].riskBefore,
                            review.baseline[i].id,wet[i].role};
            return;
        }
        review.finding=review.assessTrack(peers[review.target]->timbre);
        if(review.finding.kind==Review::Finding::None)review.phase=Review::Better;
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
        auto* node=peers[review.target];
        Settings s;s.role=review.role;s.band=review.band;s.enabledBands=node->relayMask();
        s.amount=.01f*std::min(node->get(Power),node->get(Limit));
        for(int k=0;k<B;k++)s.controls[k].set(node->rate.load(),node->get(RelDepth0+k),
            node->get(RelRange0+k),node->get(RelAttack0+k),node->get(RelRelease0+k));
        if(!node->keyConnected.load()||node->get(Key)<=0)
            review.prediction=forecast(review,wet,obs,s,[&](int t){
                ForecastFrame f;
                auto row=node->relayLane[t%N].load();
                auto z=node->timeline[t%N].load();
                auto covered=row.coverage(z,t,s.role,s.band,s.enabledBands);
                f.editable=node->sections.eligible(covered,t);
                f.extra=std::min(75.f-review.from,.1f*node->sections.extra(t,s.role,s.band));
                if(row.matches(t,s.role,s.band)){
                    for(int k=0;k<B;k++)for(int q=0;q<4;q++)f.curve[k][q]=row.value(k,q);
                }else if(Sections::covered(covered,t)){
                    auto weights=Voice::decode(node->voiceLane[t%N].load(),t,s.role,s.band);
                    weights[s.band]=1;
                    for(int k=0;k<B;k++)for(int q=0;q<4;q++)
                        f.curve[k][q]=weights[k]*float((z>>(8*q))&255)/255.f;
                }
                return f;
            });
        review.mixBefore=sum;
        review.phase=Review::Offer;review.house=num(Group);
        for(auto& p:matched)review.focus.push_back(p.riskBefore);
    }
    review.vocals.measure(dry,wet,matched,sources);
    if(review.target>=0){
        review.baseline=std::move(sources);
    }
}
