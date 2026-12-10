{
    std::unique_ptr<AudioProcessorEditor> ui(panel->createEditor());
    auto click=[&](float x,float y){
        ui->createComponentSnapshot(ui->getLocalBounds());
        Point<float> pos(x,y);auto now=Time::getCurrentTime();
        MouseEvent e(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,ui.get(),ui.get(),now,pos,now,1,false);
        ui->mouseDown(e);ui->mouseUp(e);
    };
    auto frame=[&](String name){
        auto image=ui->createComponentSnapshot(ui->getLocalBounds());
        FileOutputStream file(File::getCurrentWorkingDirectory().getChildFile(name));
        file.setPosition(0);file.truncate();PNGImageFormat().writeImageToStream(image,file);
    };
    panel->set(Language,0);
    Review::Series fullSeries;
    for(int scenario=0;scenario<5;scenario++){
        busMode=1;CHECK(panel->group(Node::Check)==2)
        CHECK(play()==a&&panel->group(Node::Report)==2&&rv.phase==Review::Offer)
        if(scenario==0)frame("series-offer.png");
        click(250,515);
        CHECK(rv.phase==Review::Playing&&rv.series.count==3)
        std::array<std::vector<float>,3> sound;
        for(int j=0;j<3;j++){
            CHECK(rv.phase==Review::Playing&&rv.series.done==j&&!g->sections.any())
            CHECK(g->get(Cut)==old&&g->auditionOwner==panel->number)
            if(scenario==3&&j==1){
                click(605,515);
                CHECK(rv.phase==Review::Idle&&!g->auditionOwner&&!g->audit&&play()==a)
                break;
            }
            busMode=scenario==2?2:scenario==1&&j==2?3:scenario==4&&j==1?6:1;
            sound[j]=play();
            if(j==1)CHECK(sound[j]==b)
            click(250,515);
            if(scenario==4&&j==1){
                CHECK(rv.phase==Review::Mismatch&&!g->auditionOwner&&!g->sections.any())
                CHECK(rv.canRetry()&&rv.issue==Review::Issue::Bus&&rv.series.done==1)
                CHECK(rv.offset.visible()&&rv.offset.actual.first-rv.offset.reference.first==1)
                CHECK(rv.offset.actual.end-rv.offset.reference.end==1)
                auto retained=rv.series.items[0];
                panel->set(Language,0);frame("retry-bus.png");
                panel->set(Language,1);frame("retry-bus-en.png");
                click(250,515);
                CHECK(rv.phase==Review::Playing&&rv.series.current==1&&rv.series.done==1)
                busMode=1;CHECK(play()==b)
                click(250,515);
                CHECK(rv.phase==Review::Playing&&rv.series.current==2&&rv.series.done==2)
                auto finalAudio=play();click(250,515);
                CHECK(rv.phase==Review::Better&&rv.series.done==3&&rv.series.winner==fullSeries.winner)
                CHECK(rv.series.items[0].risk==retained.risk&&rv.series.items[0].bus.high==retained.bus.high)
                CHECK(!rv.canRetry()&&panel->group(Node::Keep)==1&&play()==finalAudio)
                CHECK(panel->group(Node::Undo)==2&&play()==a)
                std::cout<<"PASS retry interrupted second trial, retain first, verify winner, save and undo"<<std::endl;
                break;
            }
            if(scenario==0&&j==0)frame("series-next.png");
        }
        if(scenario>=3)continue;
        CHECK(rv.series.done==3&&!g->auditionOwner&&!g->sections.any())
        std::cout<<"Series "<<scenario;
        for(auto& x:rv.series.items)std::cout<<" depth="<<x.depth<<" matched="<<x.risk<<" raw="<<x.rawRisk<<" pass="<<x.passed;
        std::cout<<" winner="<<rv.series.winner<<std::endl;
        if(scenario==0)fullSeries=rv.series;
        if(scenario==2){
            CHECK(rv.phase==Review::Declined&&rv.series.winner==-1&&panel->group(Node::Keep)<0)
            continue;
        }
        CHECK(rv.phase==Review::Better&&rv.series.winner==(scenario==0?2:1))
        int winner=rv.series.winner;
        CHECK(rv.busVerdict==BusPass::Verdict::Ok&&rv.mixAfter.high==rv.series.items[winner].bus.high)
        if(scenario==1){
            frame("series-veto.png");panel->set(Language,1);frame("series-veto-en.png");
        }else frame("series.png");
        busMode=1;
        CHECK(play()==a)
        click(425,515);
        CHECK(rv.phase==Review::Saved&&g->sections.any()&&play()==sound[winner])
        MemoryBlock state;g->getStateInformation(state);
        CHECK(panel->group(Node::Undo)==2&&play()==a)
        g->setStateInformation(state.getData(),int(state.getSize()));CHECK(play()==sound[winner])
        CHECK(g->clearLocal()&&play()==a)
    }
    #include "../Forecast/Integration.inc"
    busMode=0;
    std::cout<<"PASS series UI, peak veto, all declined, cancel, mismatch, winner audio, Compare, reload"<<std::endl;
}
