{
    auto panel=make(Desk,24),v=make(Lead,24),g=make(Guitar,24);
    panel->set(Power,100);
    auto play=[&](int shift=0,float gain=1.f,bool altered=false){
        v->reset();g->reset();
        std::vector<float> out;
        for(int k=0;k<1500;k++){
            clk.t=128*k+shift;
            AudioBuffer<float> a(2,128),b(2,128);
            for(int i=0;i<128;i++){
                const double t=(128*k+i)/48000.,u=std::fmod(t,.5);
                const double phase=6.28318530718*t;
                const double fade=std::min({1.,t*100,(4.-t)*100});
                float m=float(.125*std::sin(phase*1400)*std::clamp(std::min(u-.07,.29-u)*150.,0.,1.)*fade);
                float l=float(gain*(.105*std::sin(phase*(altered?1750:1400)+.42)+.05*std::sin(phase*330))*fade);
                for(int c=0;c<2;c++){a.setSample(c,i,m);b.setSample(c,i,l);}
            }
            v->processBlock(a,midi);g->processBlock(b,midi);
            for(int j=0;j<128;j++){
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
    CHECK(play()==a)
    CHECK(panel->group(Node::Keep)==1&&g->get(Cut)==old&&g->sections.any())
    CHECK(play()==b)
    CHECK(panel->group(Node::Undo)==2&&g->get(Cut)==old)
    std::ofstream f("review.f32",std::ios::binary);
    for(auto* z:{&a,&b})f.write((const char*)z->data(),z->size()*sizeof(float));
    CHECK(f.good())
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
        CHECK(panel->group(Node::Keep)<0&&g->get(Cut)==old)
    }
    CHECK(panel->group(Node::Check)==2)
    play();CHECK(panel->group(Node::Report)==2)
    CHECK(panel->group(Node::Try)==2)
    CHECK(panel->group(Node::Report)<0&&!g->auditionOwner.load()&&!v->audit&&!g->audit)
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
