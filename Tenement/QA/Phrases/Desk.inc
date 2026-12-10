{
    auto d=make(Desk,31),v=make(Lead,31),g=make(Guitar,31);
    CHECK(!d->num(PhrasesOn))
    d->set(Power,100);d->set(EnsembleOn,1);d->set(PhrasesOn,1);
    shot(*d,"phrases-en.png");d->set(Language,0);shot(*d,"phrases-ru.png");
    CHECK(d->group(Node::Listen)==2)
    for(int k=0;k<2250;k++){
        clk.t=k*128;
        fill(880,k>=750&&k<1500?.03f:0.f);v->processBlock(buf,midi);
        fill(880,.21f);g->processBlock(buf,midi);
    }
    CHECK(d->group(Node::Build)==2)
    auto w=g->phraseLane[20].load();
    CHECK(w&&g->phraseLane[120].load()&&!g->phraseLane[70].load())
    CHECK(d->group(Node::Undo)==2&&!g->phraseLane[20].load())
    CHECK(d->group(Node::Undo)==2&&g->phraseLane[20].load()==w)
    MemoryBlock state13;g->getStateInformation(state13);
    d->set(PhrasesOn,0);CHECK(d->group(Node::Build)==2&&!g->phraseLane[20].load())
    MemoryBlock base;g->getStateInformation(base);
    auto run=[&](const MemoryBlock& b,float authority){
        auto node=make(Off,0);node->setStateInformation(b.getData(),int(b.getSize()));
        node->set(Power,authority);std::array<double,3> energy{};
        for(int k=0;k<2250;k++){
            clk.t=k*128;fill(880,.21f);node->processBlock(buf,midi);
            if(k%750>=300&&k%750<500){
                double x=buf.getRMSLevel(0,0,128);energy[k/750]+=x*x;
            }
        }
        return energy;
    };
    auto a=run(base,100),b=run(state13,100);
    CHECK(run(base,0)==run(state13,0))
    for(int i=0;i<3;i++){
        double db=10*std::log10(b[i]/a[i]);
        std::cout<<"Phrase delta dB "<<i<<" "<<db<<std::endl;
        CHECK(std::abs(db-(i==1?0:2))<.02)
    }
    std::cout<<"PASS Phrases Build, Compare, reload, clear, Authority zero"<<std::endl;
}
