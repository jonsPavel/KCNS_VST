{
    auto panel=make(Desk,30),v=make(Lead,30),g=make(Guitar,30),s=make(Synth,30);
    CHECK(panel->group(Node::Listen)==3)
    for(int k=0;k<7500;++k){
        clk.t=48*48000+k*128;
        int part=k/1875;
        float gain=part==2?.25f:1.f;
        fill(350,.08f*gain);v->processBlock(buf,midi);
        fill(1100,part%2==0?.14f*gain:0);g->processBlock(buf,midi);
        fill(part==1?210:5200,part%2?.16f:0);s->processBlock(buf,midi);
    }
    CHECK(panel->group(Node::Build)==3)
    auto& map=panel->form;
    std::cout<<"Map ";
    for(int j=0;j<map.count;j++)std::cout<<char(65+map.zones[j].letter)<<" "<<map.zones[j].first*.04<<".."<<map.zones[j].end*.04<<" ";
    std::cout<<std::endl;
    CHECK(panel->hasForm()&&map.count==4)
    for(int j=0;j<4;++j){
        CHECK(std::abs(map.zones[j].first-(48+5*j)*25)<=5)
        CHECK(map.zones[j].letter==(j==2?0:j==3?2:j))
    }
    shot(*panel,"structure.png");
    panel->set(Group,31);CHECK(!panel->hasForm())
    panel->set(Group,30);
    MemoryBlock saved;panel->getStateInformation(saved);
    panel->setStateInformation(saved.getData(),int(saved.getSize()));CHECK(!panel->hasForm())
    CHECK(panel->group(Node::Listen)==3&&map.count==0)
    auto track=std::make_unique<Capture>();
    track->arm();track->count=N;
    for(int i=0;i<N;++i){
        auto& f=track->frames[i];f.time=i+35;
        f.full=i==675?1.f:.0001f+.08f*i/N;f.bands[i==675?15:3]=f.full;
    }
    auto scan=[&](){return Structure::analyse({{track.get(),Guitar}},1,0);};
    CHECK(scan().count==1)
    for(int i=500;i<750;i++)track->frames[i].full=0;
    auto gap=scan();
    CHECK(gap.count==3&&gap.zones[1].letter==-1&&gap.zones[2].letter==0)
    track->frames[501].time+=1000;
    CHECK(!scan().count)
    track->frames[501].time-=1000;
    track->count=49;CHECK(!scan().count)
    track->count=N;
    for(int i=0;i<N;++i){
        auto& f=track->frames[i];f.full=.01f;f.bands={};f.bands[(i/75)%2?3:14]=f.full;
    }
    CHECK(scan().count==Structure::limit)
    std::cout<<"PASS texture map, repeated gain change, isolated hit, silence, seek, restore and cap"<<std::endl;
}
