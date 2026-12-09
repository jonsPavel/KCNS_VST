{
    auto mix=make(Desk,29),v=make(Lead,29),g=make(Guitar,29),locked=make(Synth,29);
    mix->set(Power,0);locked->set(Limit,0);locked->set(Trim,-2);
    locked->getStateInformation(locked->previous);
    locked->set(Trim,-4);
    locked->sections.entries[5]=Sections::encode(5,Synth,3,10);
    CHECK(mix->group(Node::Listen)==3)
    for(int k=0;k<750;k++){
        clk.t=k*128;
        for(auto p:{v.get(),g.get(),locked.get()}){
            fill(p==locked.get()?440:1400,p==v.get()&&k%150>65?0:.20f);
            p->processBlock(buf,midi);
        }
    }
    CHECK(mix->group(Node::Build)==2)
    CHECK(g->get(Power)==0&&g->get(Cut)>10&&g->num(Band)==3)
    CHECK(locked->get(Trim)<-3.99f&&locked->sections.any())
    clk.t=128;fill(1400,.2f);auto dry=buf.getSample(0,38);
    g->processBlock(buf,midi);CHECK(buf.getSample(0,38)==dry)
    CHECK(mix->group(Node::Undo)==3&&locked->get(Trim)<-3.99f&&locked->sections.any())
    CHECK(mix->group(Node::Undo)==3&&g->get(Cut)>10)
    mix->set(Power,100);CHECK(mix->group(Node::Send)==3)
    CHECK(g->get(Power)==100&&g->get(Cut)>10&&locked->sections.any())
    std::cout<<"PASS silent planning, deferred activation, local cap and Compare"<<std::endl;
}
