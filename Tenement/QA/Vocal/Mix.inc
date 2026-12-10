{
    auto d=make(Desk,25),v=make(Lead,25),b=make(Double,25),g=make(Guitar,25),s=make(Synth,25);
    for(auto n:{v.get(),b.get(),g.get(),s.get()}){
        n->set(Power,100);n->set(Then,0);n->set(Motion,0);n->set(Space,0);
    }
    auto checkMix=[&](int shift){
        for(auto n:{v.get(),b.get(),g.get(),s.get()})n->reset();
        if(d->group(Node::Check)!=4)return false;
        for(int k=0;k<750;k++){
            clk.t=k*128;
            for(int i=0;i<128;i++){
                double t=6.283185307*(clk.t+i)/48000;
                float x=.065f*(std::sin(t*300)+std::sin(t*1800));
                buf.setSample(0,i,x);buf.setSample(1,i,x);
            }
            v->processBlock(buf,midi);
            fill(900,.028f);b->processBlock(buf,midi);
            fill(1800,.08f);g->processBlock(buf,midi);
            clk.t+=shift;
            fill(300,.07f);s->processBlock(buf,midi);
        }
        return d->group(Node::Report)==4;
    };
    v->set(EqOn,1);v->set(MidGain,-6);
    CHECK(checkMix(0))
    auto result=d->vocalMixSnapshot();
    std::cout<<"Vocal mix lead="<<result.lead.before<<" -> "<<result.lead.after<<" instrument #"<<result.id
             <<" "<<result.other.before<<" -> "<<result.other.after<<" rises="<<result.rises<<std::endl;
    CHECK(result.id&&result.voices==2&&result.leads==1&&result.instruments==2)
    CHECK(result.rises>0&&result.other.delta()>Review::VocalMix::tolerance)
    shot(*v,"vocal-mix-en.png",4,false,true);
    b->set(Language,0);shot(*b,"vocal-mix-ru.png",4,false,true);
    g->set(Trim,-2);CHECK(!d->vocalMixSnapshot().id)
    CHECK(checkMix(1)&&!d->vocalMixSnapshot().id)
    CHECK(checkMix(0)&&d->vocalMixSnapshot().id)
    CHECK(d->group(Node::Listen)==4&&!d->vocalMixSnapshot().id)
    std::cout<<"PASS vocal mix report, shared snapshots, stale settings and one-sample offset"<<std::endl;
}
