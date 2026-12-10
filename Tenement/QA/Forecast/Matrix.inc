{
    int offers=0, forecasts=0, agreements=0;
    for(int role:{Guitar,Synth,Bass})for(int variant=0;variant<8;++variant){
        auto panel=make(Desk,23),v=make(role==Bass?Kick:Lead,23),g=make(role,23);
        panel->set(Power,100);
        const double hz=role==Bass?(variant%2?63:92):(variant%2?780:1400);
        auto play=[&](){
            v->reset();g->reset();panel->reset();
            for(int k=0;k<1500;k++){
                clk.t=128*k;
                AudioBuffer<float> a(2,128),b(2,128);
                for(int i=0;i<128;i++){
                    double t=(128*k+i)/48000.,u=std::fmod(t,variant==2?.25:.5);
                    double p=6.28318530718*t;
                    double gate=std::clamp(std::min(u-.03,(variant==2?.12:variant==3?.45:.29)-u)*150.,0.,1.);
                    if(variant==4&&t>1&&t<3)gate=0;
                    double fade=std::min({1.,t*100,(4.-t)*100});
                    double voice=.125*std::sin(p*hz)*gate*fade;
                    double bed=(variant==5?.055:.105)*std::sin(p*hz+.42)+.05*std::sin(p*(role==Bass?180:330));
                    if(variant==6)bed+=.065*std::sin(p*(hz+3.7));
                    if(variant==7)bed*=.5+.45*std::cos(p*2);
                    for(int c=0;c<2;c++){a.setSample(c,i,float(voice));b.setSample(c,i,float(bed*fade));}
                }
                v->processBlock(a,midi);g->processBlock(b,midi);
                for(int c=0;c<2;c++)a.addFrom(c,0,b,c,0,128);
                panel->processBlock(a,midi);
            }
        };
        CHECK(panel->group(Node::Listen)==2)
        play();CHECK(panel->group(Node::Build)==2)
        CHECK(panel->group(Node::Check)==2)
        play();CHECK(panel->group(Node::Report)==2)
        auto& rv=panel->review;
        std::cout<<"matrix role="<<role<<" case="<<variant;
        if(rv.phase==Review::NoMove){std::cout<<" no-offer"<<std::endl;continue;}
        CHECK(rv.phase==Review::Offer)
        ++offers;
        auto prediction=rv.prediction;
        CHECK(panel->group(Node::Series)==2)
        for(int j=0;j<3;j++){
            CHECK(rv.phase==Review::Playing)
            play();CHECK(panel->group(Node::Report)==2)
            auto& row=rv.series.items[j];
            CHECK(std::isfinite(row.risk))
            std::cout<<" "<<row.depth<<"/"<<prediction.rows[j].risk<<"/"<<row.risk<<"/"<<row.passed;
        }
        CHECK(rv.series.done==3&&!g->auditionOwner&&!g->sections.any())
        std::cout<<" predicted="<<prediction.pick<<" winner="<<rv.series.winner<<std::endl;
        if(prediction.pick>=0){++forecasts;agreements+=prediction.pick==rv.series.winner;}
    }
    std::cout<<"Matrix offers="<<offers<<" predictions="<<forecasts<<" matches="<<agreements<<std::endl;
    CHECK(offers==24&&forecasts==24&&agreements==24)
}
