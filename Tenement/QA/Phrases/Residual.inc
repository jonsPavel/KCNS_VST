{
    auto d=make(Desk,28),v=make(Lead,28),b=make(Double,28),g=make(Guitar,28);
    d->set(Power,100);d->set(PhrasesOn,1);d->set(EnsembleOn,1);
    CHECK(d->group(Node::Listen)==3)
    // 16 s, strong voice for 400 ms. Quiet lead at 6 s, doubles at 10 and 13 s.
    for(int k=0;k<6000;k++){
        clk.t=k*128;
        bool loud=k>=750&&k<900,reply=k>=3750&&k<4125;
        fill(880,loud?.03f:(k>=2250&&k<2625)?.0015f:.0009f);v->processBlock(buf,midi);
        fill(660,loud?.02f:reply?.002f:(k>=4875&&k<5250)?.001f:.0006f);
        // A low burst between the first line and the response, over
        // the same continuous background used for the quiet double.
        if(k>=1500&&k<1875)for(int i=0;i<128;i++){
            float rumble=.0006f*std::sin(6.283185307179586*25*(clk.t+i)/48000);
            for(int c=0;c<2;c++)buf.addSample(c,i,rumble);
        }
        b->processBlock(buf,midi);
        fill(880,.21f);g->processBlock(buf,midi);
    }
    CHECK(d->group(Node::Build)==3)
    MemoryBlock state;g->getStateInformation(state);
    auto restored=make(Off,0);
    restored->setStateInformation(state.getData(),int(state.getSize()));
    for(int tick:{25,55,112,125,162,200,262,300,337,375}){
        auto word=g->phraseLane[tick].load();
        CHECK(word==restored->phraseLane[tick].load())
        bool clear=tick!=55&&tick!=162&&tick!=262&&tick!=337;
        CHECK(bool(word)==clear)
        clk.t=tick*1920;fill(880,.21f);restored->processBlock(buf,midi);
        CHECK((restored->phraseMeter.load()>0)==clear)
        std::cout<<"Residual tick="<<tick<<" return dB="<<restored->phraseMeter.load()<<std::endl;
    }
    std::cout<<"PASS residual floor, soft reply and reloaded phrase curve"<<std::endl;
}
