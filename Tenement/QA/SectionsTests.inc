{
    auto panel=make(Desk,27),voice=make(Lead,27),bed=make(Guitar,27);
    panel->set(Power,100);
    auto pass=[&](int start,int blocks,int block=128){
        voice->reset();bed->reset();
        std::vector<float> out;
        for(int k=0;k<blocks;k++){
            clk.t=start+k*block;
            AudioBuffer<float> a(2,block),b(2,block);
            for(int j=0;j<block;j++){
                double time=(clk.t+j)/48000.,phase=time*6.28318530718,u=std::fmod(time,.5);
                auto lead=float(.125*std::sin(phase*1400)*std::clamp(std::min(u-.07,.29-u)*150.,0.,1.));
                auto guitar=float(.105*std::sin(phase*1400+.42)+.05*std::sin(phase*330));
                for(int c=0;c<2;c++){a.setSample(c,j,lead);b.setSample(c,j,guitar);}
            }
            voice->processBlock(a,midi);bed->processBlock(b,midi);
            out.insert(out.end(),b.getReadPointer(0),b.getReadPointer(0)+block);
        }
        return out;
    };
    const int sr=48000,begin=54*sr,mid=58*sr,after=62*sr;
    CHECK(panel->group(Node::Listen)==2)
    pass(begin,4500);
    CHECK(panel->group(Node::Build)==2)
    float base=bed->get(Cut);
    auto first=pass(begin,1500),last=pass(after,1500),all=pass(begin,4500);
    MemoryBlock oldState;bed->getStateInformation(oldState);
    CHECK(panel->group(Node::Check)==2)
    auto a=pass(mid,1500);CHECK(panel->group(Node::Report)==2)
    auto& r=panel->review;
    CHECK(r.phase==Review::Offer&&r.first==1450&&r.end==1549)
    CHECK(panel->group(Node::Try)==2)
    auto b=pass(mid,1500);CHECK(a!=b&&panel->group(Node::Report)==2)
    CHECK(r.phase==Review::Better)
    shot(*panel,"section-desk.png");
    CHECK(panel->group(Node::Keep)==1&&bed->get(Cut)==base)
    CHECK(pass(mid,1500)==b&&pass(begin,1500)==first&&pass(after,1500)==last)
    auto changed=pass(begin,4500);
    double before=0,inside=0,afterDiff=0;
    for(int i=0;i<12*sr;i++){
        auto& peak=i<4*sr?before:i<8*sr?inside:afterDiff;
        peak=std::max(peak,std::abs(double(changed[i]-all[i])));
    }
    std::cout<<"Local 58-61.96 continuous peak delta before / inside / after "<<before<<" "<<inside<<" "<<afterDiff<<std::endl;
    CHECK(before==0&&inside>.001&&afterDiff<.0001)
    int patches=0;
    for(int i=0;i<N;i++){
        auto value=bed->sections.entries[i].load();
        if(!value)continue;
        int tick=int(value>>32)-1;
        CHECK(tick>=1450&&tick<1549&&Sections::valid(value,i))
        CHECK(bed->sections.extra(tick,Guitar,3)>0&&bed->sections.extra(tick+N,Guitar,3)==0)
        CHECK(!bed->sections.extra(tick,Synth,3)&&!bed->sections.extra(tick,Guitar,2))
        ++patches;
    }
    CHECK(patches>0)
    CHECK(Sections::depth(.71f,90)==.75f&&Sections::depth(0,90)==0)
    MemoryBlock state;bed->getStateInformation(state);
    bed->setStateInformation(oldState.getData(),int(oldState.getSize()));
    CHECK(!bed->sections.any()&&pass(mid,1500)==a)
    bed->setStateInformation(state.getData(),int(state.getSize()));
    CHECK(bed->sections.any()&&pass(mid,1500)==b)
    CHECK(panel->group(Node::Check)==2)
    pass(mid,1500);CHECK(panel->group(Node::Report)==2&&r.phase==Review::NoMove)
    CHECK(panel->group(Node::Check)==2)
    auto a2=pass(after+800,1400);
    CHECK(panel->group(Node::Report)==2&&r.phase==Review::Offer&&r.first==1551)
    CHECK(panel->group(Node::Try)==2)
    auto b2=pass(after+800,1400);CHECK(a2!=b2&&panel->group(Node::Report)==2&&r.phase==Review::Better)
    CHECK(panel->group(Node::Keep)==1&&pass(mid,1500)==b&&pass(after+800,1400)==b2)
    CHECK(panel->group(Node::Undo)==2&&pass(mid,1500)==b&&pass(after+800,1400)==a2)
    CHECK(panel->group(Node::Undo)==2&&pass(after+800,1400)==b2)
    CHECK(bed->clearLocal()&&!bed->sections.any()&&pass(mid,1500)==a)
    CHECK(panel->group(Node::Undo)==2&&pass(mid,1500)==b)
    CHECK(panel->group(Node::Listen)==2)
    pass(begin,4500);CHECK(panel->group(Node::Build)==2&&!bed->sections.any())
    CHECK(panel->group(Node::Undo)==2&&pass(mid,1500)==b)
    bed->setStateInformation(state.getData(),int(state.getSize()));
    shot(*bed,"sections.png");
    std::cout<<"PASS "<<patches<<" local frames, boundary, two regions, restore, Compare, clear, Build, repeat protection"<<std::endl;
}
