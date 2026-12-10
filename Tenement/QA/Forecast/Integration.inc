// Same two stems as the fully measured Series. Exercise actual mouse actions.
for(int mode:{1,3,2,6}){
    busMode=1;
    CHECK(panel->group(Node::Check)==2&&play()==a)
    CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Offer)
    auto& prediction=rv.prediction;
    std::cout<<"Forecast pick="<<prediction.pick<<" measured="<<fullSeries.winner<<std::endl;
    for(int j=0;j<3;j++){
        const auto& x=prediction.rows[j];
        std::cout<<"depth="<<x.depth<<" predicted="<<x.risk<<" measured="<<fullSeries.items[j].risk
                 <<" loss="<<x.loss<<" feasible="<<x.viable<<std::endl;
    }
    CHECK(prediction.pick==fullSeries.winner&&prediction.pick>=0)
    CHECK(prediction.rows[0].risk>prediction.rows[1].risk&&prediction.rows[1].risk>prediction.rows[2].risk)
    panel->set(Language,0);
    if(mode==1)frame("forecast-offer.png");
    click(85,516);
    CHECK(rv.phase==Review::Playing&&prediction.active&&rv.series.count==0)
    CHECK(!g->sections.any()&&rv.to==fullSeries.items[fullSeries.winner].depth)
    busMode=mode;
    auto preview=play();
    click(250,515);
    CHECK(!g->auditionOwner&&!g->audit&&!g->sections.any())
    if(mode==1){
        CHECK(rv.phase==Review::Better&&rv.trial==fullSeries.items[fullSeries.winner].risk)
        frame("forecast-result.png");panel->set(Language,1);frame("forecast-en.png");
        click(425,515);CHECK(rv.phase==Review::Saved&&play()==preview)
        CHECK(panel->group(Node::Undo)==2&&play()==a)
    }else{
        CHECK(rv.phase==(mode==6?Review::Mismatch:Review::Declined))
        if(mode==6){
            CHECK(rv.canRetry()&&panel->group(Node::Retry)==2)
            busMode=1;CHECK(play()==preview)
            CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Better&&rv.canExtend())
            CHECK(rv.trial==fullSeries.items[2].risk)
            continue;
        }
        CHECK(!rv.canRetry())
        if(mode==3)frame("forecast-peak.png");
        CHECK(panel->group(Node::Keep)<0&&!g->sections.any())
    }
}
// Reuse one measured result, including a veto. Never retry the same depth.
for(int scenario:{0,1,2,3,4,5}){
    panel->set(Language,scenario==0?1:0);
    busMode=1;CHECK(panel->group(Node::Check)==2&&play()==a)
    CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Offer)
    click(85,516);
    busMode=scenario==1?3:scenario==2?2:1;
    auto preview=play();click(250,515);
    CHECK(rv.canExtend()&&rv.prediction.pick==2)
    auto first=rv.trial;
    const float savedTrim=g->get(Trim);
    if(scenario==5)g->set(Trim,savedTrim>0?-1.f:1.f);
    click(250,515);
    if(scenario==5){
        CHECK(rv.phase==Review::Mismatch&&!g->auditionOwner&&!g->sections.any())
        g->set(Trim,savedTrim);CHECK(play()==a)
        break;
    }
    CHECK(!rv.canExtend()&&rv.phase==Review::Playing&&rv.series.done==1&&rv.series.current==0)
    CHECK(rv.series.items[2].measured&&rv.series.items[2].risk==first)
    if(scenario==1)frame("forecast-more.png");
    if(scenario==0)frame("forecast-more-en.png");
    if(scenario==3){
        click(605,515);CHECK(rv.phase==Review::Idle&&!g->auditionOwner&&play()==a)
        continue;
    }
    busMode=scenario==2?2:scenario==4?6:1;
    play();click(250,515);
    if(scenario==4){
        CHECK(rv.phase==Review::Mismatch&&!rv.canExtend()&&!g->auditionOwner&&!g->sections.any())
        CHECK(rv.canRetry()&&panel->group(Node::Retry)==2)
        CHECK(rv.series.current==0&&rv.series.done==1&&rv.series.items[2].risk==first)
        CHECK(panel->group(Node::Cancel)==0&&!g->auditionOwner&&!g->audit)
        continue;
    }
    CHECK(rv.series.current==1&&rv.series.done==2&&rv.phase==Review::Playing)
    auto middle=play();click(250,515);
    CHECK(rv.series.done==3&&!g->auditionOwner&&!g->sections.any())
    if(scenario==2){
        CHECK(rv.phase==Review::Declined&&rv.series.winner<0&&panel->group(Node::Keep)<0)
        continue;
    }
    CHECK(rv.phase==Review::Better&&rv.series.winner==(scenario==1?1:2))
    if(scenario==1){
        CHECK(rv.series.items[2].finding.kind==Review::Finding::Bus)
        CHECK(rv.series.items[2].verdict==BusPass::Verdict::Peak)
        CHECK(rv.finding.kind==Review::Finding::None)
        Point<float> pos(765,180);auto now=Time::getCurrentTime();
        MouseEvent e(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(),1,0,0,0,0,ui.get(),ui.get(),now,pos,now,0,false);
        ui->mouseMove(e);
        frame("forecast-recovered.png");
    }
    click(425,515);CHECK(rv.phase==Review::Saved&&play()==(scenario==1?middle:preview))
    CHECK(panel->group(Node::Undo)==2&&play()==a)
}
std::cout<<"PASS extend forecast, retained winner, peak recovery, all vetoed, cancel, timing, stale settings"<<std::endl;
panel->set(Language,1);
std::cout<<"PASS forecast one replay, measured series parity, peak, mono, time, keep, undo"<<std::endl;
