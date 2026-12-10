{
    auto panel=make(Desk,24),v=make(Lead,24),g=make(Guitar,24);
    panel->set(Power,100);
    int busMode=0;
    auto play=[&](int shift=0,float gain=1.f,bool altered=false,int trimEnd=0){
        v->reset();g->reset();
        std::vector<float> out;
        for(int k=0;k<1500;k++){
            clk.t=128*k+shift;
            const int count=k==1499?128-trimEnd:128;
            AudioBuffer<float> a(2,count),b(2,count);
            for(int i=0;i<count;i++){
                const double t=(128*k+i)/48000.,u=std::fmod(t,.5);
                const double phase=6.28318530718*t;
                const double fade=std::min({1.,t*100,(4.-t)*100});
                float m=float(.125*std::sin(phase*1400)*std::clamp(std::min(u-.07,.29-u)*150.,0.,1.)*fade);
                float l=float(gain*(.105*std::sin(phase*(altered?1750:1400)+.42)+.05*std::sin(phase*330))*fade);
                for(int c=0;c<2;c++){a.setSample(c,i,m);b.setSample(c,i,l);}
            }
            v->processBlock(a,midi);g->processBlock(b,midi);
            if(busMode){
                AudioBuffer<float> sum(2,count);
                for(int c=0;c<2;c++)for(int j=0;j<count;j++){
                    float x=a.getSample(c,j)+b.getSample(c,j);
                    if(busMode==2&&c==1)x=-x;
                    if(busMode==7&&c==1&&clk.t+j>=48000&&clk.t+j<57600)x=-x;
                    if(busMode==8&&c==1){
                        int u=int(clk.t)+j-50400;
                        if(u>=0&&u<9600&&(u<2880||u>=6720))x=-x;
                    }
                    if(busMode==3&&k==749&&j==20)x=1.2f;
                    if(busMode==4)x*=.5f;
                    if(busMode==5)x=0;
                    sum.setSample(c,j,x);
                }
                if(busMode==6)clk.t+=1;
                panel->processBlock(sum,midi);
                float check=sum.getSample(1,std::min(40,count-1));
                if(!std::isfinite(check))throw std::runtime_error("bad Desk output");
            }
            for(int j=0;j<count;j++){
                out.push_back(a.getSample(0,j));out.push_back(b.getSample(0,j));
            }
        }
        return out;
    };
    CHECK(panel->group(Node::Listen)==2)
    play();CHECK(panel->group(Node::Build)==2)
    CHECK(panel->group(Node::Check)==2)
    auto a=play();CHECK(panel->group(Node::Report)==2)
    auto& rv=panel->review;
    std::cout<<"Review phase "<<rv.phase<<" Yield "<<rv.from<<" -> "<<rv.to<<" matched "<<rv.score<<" raw "<<rv.raw<<std::endl;
    CHECK(rv.phase==Review::Offer&&rv.role==Guitar&&rv.to>rv.from)
    float old=g->get(Cut);
    CHECK(panel->group(Node::Try)==2)
    auto b=play();CHECK(g->get(Cut)==old&&b!=a)
    CHECK(panel->group(Node::Report)==2)
    std::cout<<"Review trial phase "<<rv.phase<<" matched "<<rv.trial<<" raw "<<rv.trialRaw
             <<" level change "<<g->timbre.level-rv.original.level<<" shape change "<<g->timbre.change-rv.original.change<<std::endl;
    CHECK(rv.phase==Review::Better&&g->get(Cut)==old&&!g->auditionOwner.load())
    shot(*panel,"review.png");
    {
        auto rejected=rv;
        rejected.trial=rv.score;CHECK(!rejected.passes(g->timbre))
        rejected=rv;rejected.trialRaw=rv.raw;CHECK(!rejected.passes(g->timbre))
        auto changed=g->timbre;changed.level=rv.original.level-1.26f;CHECK(!rv.passes(changed))
        changed=g->timbre;changed.change=rv.original.change+.041f;CHECK(!rv.passes(changed))
        rejected=rv;rejected.original.onsets=3;changed=g->timbre;changed.onsets=3;
        changed.attack=rv.original.attack-1.51f;CHECK(!rejected.passes(changed))
        std::cout<<"PASS decline: no matched gain, no raw gain, level, timbre, attack"<<std::endl;
    }
    CHECK(rv.busVerdict==BusPass::Verdict::Unavailable)
    CHECK(play()==a)
    CHECK(panel->group(Node::Keep)==1&&g->get(Cut)==old&&g->sections.any())
    CHECK(play()==b)
    CHECK(panel->group(Node::Undo)==2&&g->get(Cut)==old)
    std::ofstream f("review.f32",std::ios::binary);
    for(auto* z:{&a,&b})f.write((const char*)z->data(),z->size()*sizeof(float));
    CHECK(f.good())
    #include "BusReview/Integration.inc"
    #include "Search/Integration.inc"
    // No Desk signal: stems alone must distinguish edits inside one 40 ms bin.
    CHECK(panel->group(Node::Check)==2&&play()==a)
    CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Offer)
    CHECK(panel->group(Node::Try)==2)
    for(auto [shift,trim]:std::array<std::pair<int,int>,3>{{{1,0},{0,1},{48,96}}}){
        play(shift,1,false,trim);
        CHECK(panel->group(Node::Report)==2&&rv.canRetry())
        CHECK(rv.issue==(shift?Review::Issue::Start:Review::Issue::Duration))
        CHECK(rv.offset.visible()&&rv.offset.rate==48000)
        CHECK(rv.offset.reference.first==0&&rv.offset.reference.end==192000)
        CHECK(rv.offset.actual.first==shift&&rv.offset.actual.end==192000+shift-trim)
        CHECK(!g->auditionOwner&&!g->sections.any())
        panel->set(Language,0);
        shot(*panel,trim==96?"range-both.png":trim?"range-end.png":"range-one.png");
        panel->set(Language,1);
        if(trim==96)shot(*panel,"range-both-en.png");
        CHECK(panel->group(Node::Retry)==2&&!rv.offset.visible())
    }
    CHECK(play()==b&&panel->group(Node::Report)==2&&rv.phase==Review::Better)
    CHECK(!rv.offset.visible()&&panel->group(Node::Cancel)==0)
    std::cout<<"PASS sample range, track only, one sample start/end, opposite edges, retry parity"<<std::endl;
    for(int kind=0;kind<5;kind++){
        CHECK(panel->group(Node::Check)==2)
        play();CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Offer)
        CHECK(panel->group(Node::Try)==2)
        if(kind==4){
            CHECK(panel->group(Node::Cancel)==0&&play()==a&&!g->auditionOwner.load()&&!v->audit&&!g->audit)
            continue;
        }
        if(kind==3)g->setNonRealtime(true);
        play(kind==0?1920:0,kind==1?.7f:1.f,kind==2);
        g->setNonRealtime(false);
        CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Mismatch)
        using I=Review::Issue;
        CHECK(rv.canRetry()&&!g->auditionOwner&&!g->audit&&!g->sections.any())
        if(kind==0){
            CHECK(rv.issue==I::Start)
            panel->set(Language,0);shot(*panel,"retry-start.png");panel->set(Language,1);
            CHECK(panel->group(Node::Retry)==2)
            play(1920);CHECK(panel->group(Node::Report)==2&&rv.canRetry()&&rv.issue==I::Start)
            CHECK(panel->group(Node::Retry)==2&&play()==b&&panel->group(Node::Report)==2)
            CHECK(rv.phase==Review::Better&&!rv.canRetry()&&!g->sections.any())
            continue;
        }
        if(kind==1){
            CHECK(rv.issue==I::Power&&rv.issueId==g->number)
            float original=g->get(Trim);g->set(Trim,original>0?-1.f:1.f);
            CHECK(panel->group(Node::Retry)<0&&!rv.canRetry()&&rv.issue==I::Setup&&!g->auditionOwner)
            g->set(Trim,original);
        }
        if(kind==2)CHECK(rv.issue==I::Power||rv.issue==I::Spectrum)
        if(kind==3)CHECK(rv.issue==I::NotHeard)
        CHECK(panel->group(Node::Keep)<0&&g->get(Cut)==old)
    }
    CHECK(panel->group(Node::Check)==2)
    play();CHECK(panel->group(Node::Report)==2)
    CHECK(panel->group(Node::Try)==2)
    CHECK(panel->group(Node::Report)<0&&!g->auditionOwner.load()&&!v->audit&&!g->audit)
    CHECK(rv.canRetry()&&rv.issue==Review::Issue::Capture)
    CHECK(panel->group(Node::Cancel)==0&&!rv.canRetry())
    std::cout<<"PASS repeat mismatch, missing pass, retry, changed setup, offline, cancel"<<std::endl;
    CHECK(panel->group(Node::Check)==2)
    play();CHECK(panel->group(Node::Report)==2)
    g->set(Trim,1.f);
    CHECK(panel->group(Node::Try)<0&&g->get(Cut)==old)
    // Verify scale invariance independently from the preview decision.
    std::vector<Stats> input(2);input[0].read(v->capture,Lead);input[1].read(g->capture,Guitar);
    auto refRisk=optimise(input)[0].riskBefore;
    auto& bg=input[1];CHECK(Review::matchPower(bg,1,4))
    auto quietRisk=optimise(input)[0].riskBefore;
    CHECK(Review::matchPower(bg,4,1))
    auto normRisk=optimise(input)[0].riskBefore;
    std::cout<<"Gain-only overlap "<<refRisk<<" quiet "<<quietRisk<<" matched "<<normRisk<<std::endl;
    CHECK(quietRisk<refRisk&&std::abs(normRisk-refRisk)<1.e-6&&!Review::matchPower(bg,1,0))
    std::cout<<"PASS preview, restore, commit, compare, timing, level, spectrum, offline, cancel, stale setup"<<std::endl;
}
