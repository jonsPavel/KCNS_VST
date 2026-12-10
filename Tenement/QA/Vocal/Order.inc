{
    auto d=make(Desk,27),v=make(Lead,27),g=make(Guitar,27);
    d->set(Power,100);v->set(VocalAuto,1);
    CHECK(d->group(Node::Listen)==2)
    VocalFixture input;
    for(int k=0;k<751;k++){
        clk.t=k*128;
        for(int i=0;i<128;i++){
            float x=input.sample(k*128+i);
            buf.setSample(0,i,x);buf.setSample(1,i,x);
        }
        v->processBlock(buf,midi);
        fill(440,.09f);g->processBlock(buf,midi);
    }
    CHECK(d->group(Node::Build)==2)
    std::cout<<"Vocal Build id="<<v->lastVocal.load()<<std::endl;
    CHECK(v->lastVocal==7&&v->earlyWhisper&&v->num(CompOn)&&v->num(WhisperOn))
    shot(*v,"order-en.png",2);v->set(Language,0);shot(*v,"order-ru.png",2);
    MemoryBlock chosen;v->getStateInformation(chosen);
    CHECK(d->group(Node::Undo)==2&&!v->earlyWhisper)
    CHECK(d->group(Node::Undo)==2&&v->earlyWhisper)
    auto render=[&](Node& node,bool delta){
        node.reset();node.monitorRemoved=delta;
        VocalFixture signal;
        std::vector<float> out;
        for(int k=0;k<750;k++){
            clk.t=k*128;
            for(int i=0;i<128;i++){
                float x=signal.sample(k*128+i);
                buf.setSample(0,i,x);buf.setSample(1,i,x);
            }
            node.processBlock(buf,midi);
            out.insert(out.end(),buf.getReadPointer(0),buf.getReadPointer(0)+128);
        }
        return out;
    };
    auto expected=render(*v,false);
    auto restored=make(Off,0);
    restored->setStateInformation(chosen.getData(),int(chosen.getSize()));
    CHECK(restored->earlyWhisper&&render(*restored,false)==expected)
    CHECK(render(*restored,true)!=expected)
    restored->setNonRealtime(true);
    CHECK(render(*restored,true)==expected)
    auto legacy=make(Off,0);
    MemoryBlock normal;legacy->getStateInformation(normal);
    restored->setStateInformation(normal.getData(),int(normal.getSize()));
    CHECK(!restored->earlyWhisper)
    restored->setStateInformation(chosen.getData(),int(chosen.getSize()));
    CHECK(restored->earlyWhisper)
    restored->earlyWhisper=false;
    auto forward=render(*restored,false);
    float delta=0;
    for(size_t i=0;i<expected.size();i++){
        CHECK(std::isfinite(expected[i])&&std::isfinite(forward[i]))
        delta=std::max(delta,std::abs(expected[i]-forward[i]));
    }
    CHECK(delta>.00001f)
    std::cout<<"PASS vocal order, Compare, recall, Delta, offline, peak difference="<<delta<<std::endl;
}
