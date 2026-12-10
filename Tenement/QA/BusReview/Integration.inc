{
    using V=BusPass::Verdict;
    const V expected[]={V::Timing,V::Ok,V::Mono,V::Peak,V::Level,V::Silence,V::Timing,V::Mono,V::Mono};
    for(int mode:{1,2,3,4,5,6,7,8,0}){
        busMode=1;
        CHECK(panel->group(Node::Check)==2)
        CHECK(play()==a)
        CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Offer)
        CHECK(rv.mixBefore.present&&!rv.mixBefore.broken&&rv.mixBefore.end==192000)
        CHECK(panel->group(Node::Try)==2)
        busMode=mode;
        CHECK(play()==b)
        CHECK(panel->group(Node::Report)==2)
        std::cout<<"Bus mode "<<mode<<" verdict "<<int(rv.busVerdict)<<" phase "<<rv.phase
                 <<" peak "<<rv.mixBefore.peak()<<" -> "<<rv.mixAfter.peak()
                 <<" RMS "<<rv.mixBefore.rms()<<" -> "<<rv.mixAfter.rms()
                 <<" mono "<<rv.mixBefore.fold()<<" -> "<<rv.mixAfter.fold()<<std::endl;
        CHECK(rv.busVerdict==expected[mode])
        if(rv.phase==Review::Declined)CHECK(rv.finding.kind==Review::Finding::Bus)
        CHECK(rv.score>rv.trial&&rv.raw>rv.trialRaw)
        if(mode==1){
            CHECK(rv.phase==Review::Better)
            panel->set(Language,0);shot(*panel,"sum-ok.png");
            panel->set(Language,1);shot(*panel,"sum-ok-en.png");
            CHECK(panel->group(Node::Keep)==1&&g->sections.any())
            CHECK(panel->group(Node::Undo)==2&&!g->sections.any())
        }else{
            CHECK(rv.phase==(expected[mode]==V::Timing?Review::Mismatch:Review::Declined))
            if(mode==7||mode==8){
                CHECK(rv.mixAfter.fold()>rv.mixBefore.fold()-1.f)
                CHECK(rv.mixAfter.loss.start==(mode==7?48000:50400)&&rv.mixAfter.loss.before-rv.mixAfter.loss.after>3.f)
                panel->set(Language,0);shot(*panel,mode==7?"sum-local.png":"sum-split.png");
                panel->set(Language,1);shot(*panel,mode==7?"sum-local-en.png":"sum-split-en.png");
            }
            if(mode==2||mode==3){
                panel->set(Language,0);shot(*panel,mode==2?"sum-mono.png":"sum-peak.png");
                panel->set(Language,1);
            }
            CHECK(panel->group(Node::Keep)<0&&!g->sections.any()&&!g->auditionOwner.load())
        }
    }
    busMode=0;
    std::cout<<"PASS Desk sum, Keep and Compare, mono polarity, interposed peak, level, silence, shifted and missing bus"<<std::endl;
}
