{
    int offers=0, forecasts=0, agreements=0;
    for(int variant=0;variant<12;++variant){
        auto panel=make(Desk,23),v=make(Kick,23),g=make(Bass,23);
        panel->set(Power,100);
        const double hz[]={55,65.406,48.999,41.203,55,73.416,65.406,48.999};
        const int style=variant%4;
        const int release=variant<4?9:variant<8?150:450;
        auto play=[&](){
            v->reset();g->reset();panel->reset();
            double phase=0;
            for(int k=0;k<1500;k++){
                clk.t=128*k;
                AudioBuffer<float> a(2,128),b(2,128);
                for(int i=0;i<128;i++){
                    int sample=128*k+i,note=sample/24000;
                    double u=(sample%24000)/48000.;
                    double glide=style>=2?std::min(1.,u/.12):1.;
                    double freq=hz[note]+(1-glide)*(hz[(note+7)%8]-hz[note]);
                    phase+=6.28318530718*freq/48000.;
                    double end=style==0?.5:style==1?.32:style==2?.36:note%2?.48:.24;
                    double fade=std::clamp(std::min(u,end-u)*100.,0.,1.);
                    double hit=style==3&&note%2==0?.135:0.;
                    double x=std::max(0.,u-hit);
                    double voice=.165*std::exp(-x*12)*std::sin(6.28318530718*(x*53+2*(1-std::exp(-x*48))));
                    double bed=.105*std::sin(phase)+.04*std::sin(2*phase)+.025*std::sin(3*phase);
                    for(int c=0;c<2;c++){a.setSample(c,i,float(voice));b.setSample(c,i,float(bed*fade));}
                }
                v->processBlock(a,midi);g->processBlock(b,midi);
                for(int c=0;c<2;c++)a.addFrom(c,0,b,c,0,128);
                panel->processBlock(a,midi);
            }
        };
        CHECK(panel->group(Node::Listen)==2)
        play();CHECK(panel->group(Node::Build)==2)
        for(int k=0;k<2;k++)g->set(RelRelease0+k,float(release));
        CHECK(panel->group(Node::Check)==2)
        play();CHECK(panel->group(Node::Report)==2)
        auto& rv=panel->review;
        std::cout<<"bass release="<<release<<" case="<<variant;
        if(rv.phase==Review::NoMove){std::cout<<" no-offer"<<std::endl;continue;}
        CHECK(rv.phase==Review::Offer)
        ++offers;
        auto prediction=rv.prediction;
        CHECK(prediction.complete()&&prediction.noPick()==(prediction.pick<0))
        if(variant==4||variant==10){
            CHECK(prediction.noPick())
            panel->set(Language,0);
            shot(*panel,variant==4?"forecast-small.png":"forecast-overlap.png");
            panel->set(Language,1);
            shot(*panel,variant==4?"forecast-small-en.png":"forecast-overlap-en.png");
        }
        CHECK(panel->group(Node::Series)==2)
        for(int j=0;j<3;j++){
            CHECK(rv.phase==Review::Playing)
            play();CHECK(panel->group(Node::Report)==2)
            auto& row=rv.series.items[j];
            CHECK(std::isfinite(row.risk))
            CHECK(row.passed==(row.finding.kind==Review::Finding::None))
            std::cout<<" "<<row.depth<<"/"<<prediction.rows[j].risk<<"/"<<row.risk<<"/"<<row.passed;
        }
        CHECK(rv.series.done==3&&!g->auditionOwner&&!g->sections.any())
        std::cout<<" predicted="<<prediction.pick<<" winner="<<rv.series.winner<<std::endl;
        CHECK(prediction.pick==rv.series.winner)
        if(variant==4||variant==10){
            CHECK(rv.phase==Review::Declined)
            std::unique_ptr<AudioProcessorEditor> editor(panel->createEditor());
            auto snapshot=[&](String name){
                auto image=editor->createComponentSnapshot(editor->getLocalBounds());
                FileOutputStream file(File::getCurrentWorkingDirectory().getChildFile(name));
                file.setPosition(0);file.truncate();PNGImageFormat().writeImageToStream(image,file);
            };
            Point<float> pos(762,174);auto now=Time::getCurrentTime();
            MouseEvent e(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(),1,0,0,0,0,editor.get(),editor.get(),now,pos,now,0,false);
            editor->mouseMove(e);
            panel->set(Language,0);snapshot(variant==4?"reason-small.png":"reason-overlap.png");
            panel->set(Language,1);snapshot(variant==4?"reason-small-en.png":"reason-overlap-en.png");
            CHECK(panel->group(Node::Keep)<0&&!g->sections.any())
        }
        if(prediction.pick>=0){++forecasts;agreements+=prediction.pick==rv.series.winner;}
    }
    std::cout<<"Bass offers="<<offers<<" predictions="<<forecasts<<" matches="<<agreements<<std::endl;
    CHECK(offers==12&&forecasts==5&&agreements==5)
}
