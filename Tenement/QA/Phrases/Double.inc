{
    auto d=make(Desk,29),v=make(Lead,29),b=make(Double,29),g=make(Guitar,29);
    d->set(Power,100);d->set(PhrasesOn,1);d->set(EnsembleOn,1);
    CHECK(d->group(Node::Listen)==3)
    // Lead 2..4 and 14..16, double 3..6. Eight seconds clear.
    for(int pass=0;pass<3;++pass){
        if(pass==1){
            CHECK(d->group(Node::Build)==3)
            for(int t=50;t<150;++t)CHECK(!g->phraseLane[t].load())
            CHECK(g->phraseLane[25].load()&&g->phraseLane[250].load()&&!g->phraseLane[375].load())
        }
        for(auto p:{v.get(),b.get(),g.get()})p->reset();
        g->set(PhraseLocal,pass!=1);
        double stereo=0,mono=0,peak=0;
        for(int k=0;k<6000;k++){
            clk.t=k*128;int second=k/375;
            float sum[128][2]{};
            auto add=[&](Node& n,int hz,float amp){
                fill(hz,amp);n.processBlock(buf,midi);
                for(int i=0;i<128;i++)for(int c=0;c<2;c++)sum[i][c]+=buf.getSample(c,i);
            };
            add(*v,880,(second>=2&&second<4)||second>=14?.03f:0.f);
            add(*b,660,second>=3&&second<6?.023f:0.f);
            add(*g,880,.21f);
            if(pass){
                if(second==5||second==15)CHECK(g->phraseMeter.load()==0)
                if(second==10)CHECK((g->phraseMeter.load()>.01f)==(pass==2))
                for(auto& x:sum){
                    double l=x[0],r=x[1];
                    stereo+=(l*l+r*r)*.5;mono+=(l+r)*(l+r)*.25;
                    peak=std::max({peak,std::abs(l),std::abs(r)});
                }
            }
        }
        if(pass){
            CHECK(peak>0&&peak<1&&mono>0&&std::isfinite(stereo))
            std::cout<<"Double fixture pass="<<pass<<" peak dBFS="<<20*std::log10(peak)
                     <<" mono delta dB="<<10*std::log10(mono/stereo)<<std::endl;
        }
    }
    std::cout<<"PASS double tail, eight second pause, lead re-entry"<<std::endl;
}
