{
    // Same TTS file used by Whisper. A deterministic, bright plucked backing
    // hits the central vocal bands while lower partials carry the chord.
    std::ifstream f("voice.f32",std::ios::binary);
    std::vector<float> voice(480000);f.read((char*)voice.data(),voice.size()*sizeof(float));
    CHECK(f.gcount()>100000)
    auto panel=make(Desk,26),v=make(Lead,26),bed=make(Guitar,26);
    panel->set(Power,100);
    auto play=[&](int start=0,int stop=480000){
        v->reset();bed->reset();
        std::vector<float> out;out.reserve(480000*4);
        for(int k=start;k<stop;k+=128){
            clk.t=k;AudioBuffer<float> a(2,128),b(2,128);
            for(int i=0;i<128;i++){
                int j=k+i;
                constexpr double notes[]={164.8138,196.,146.8324,130.8128,123.4708};
                double t=j/48000.,p=6.28318530718*t*notes[j/96000];
                double u=std::fmod(t,.25);
                double env=(1-std::exp(-350*u))*std::exp(-4*u)*std::min(1.,(.25-u)*120.);
                float z=float(.092*env*(std::sin(p)+.65*std::sin(2*p)+.45*std::sin(3*p)+
                     .55*std::sin(6*p)+.55*std::sin(8*p)+.4*std::sin(10*p)+.24*std::sin(13*p)));
                for(int c=0;c<2;c++){a.setSample(c,i,.55f*voice[j]);b.setSample(c,i,z);}
            }
            v->processBlock(a,midi);bed->processBlock(b,midi);
            for(int j=0;j<128;j++)for(int c=0;c<2;c++){
                out.push_back(a.getSample(c,j));out.push_back(b.getSample(c,j));
            }
        }
        return out;
    };
    CHECK(panel->group(Node::Listen)==2)
    play();CHECK(panel->group(Node::Build)==2)
    CHECK(panel->group(Node::Check)==2)
    auto a=play();CHECK(panel->group(Node::Report)==2)
    auto& rv=panel->review;
    std::cout<<"Speech phase "<<rv.phase<<" Yield "<<rv.from<<" -> "<<rv.to<<" band "<<rv.band<<" matched "<<rv.score<<" raw "<<rv.raw<<std::endl;
    CHECK(rv.phase==Review::Offer)
    if(rv.phase==Review::Offer){
        CHECK(panel->group(Node::Try)==2)
        auto b=play();CHECK(panel->group(Node::Report)==2)
        std::cout<<"Speech trial phase "<<rv.phase<<" matched "<<rv.trial<<" raw "<<rv.trialRaw
                 <<" level change "<<bed->timbre.level-rv.original.level<<" shape change "<<bed->timbre.change-rv.original.change<<std::endl;
        CHECK(rv.phase==Review::Better||rv.phase==Review::Declined)
        CHECK(a!=b&&play()==a)
        shot(*panel,"speech-review.png");
        std::ofstream out("review_speech.f32",std::ios::binary);
        for(auto* x:{&a,&b})out.write((const char*)x->data(),x->size()*sizeof(float));
        CHECK(out.good())
        CHECK(panel->group(Node::Check)==2)
        play(96000,384000);CHECK(panel->group(Node::Report)==2&&rv.phase==Review::Offer)
        CHECK(panel->group(Node::Try)==2)
        auto preview=play(96000,384000);CHECK(panel->group(Node::Report)==2)
        std::cout<<"Speech section "<<rv.first*.04<<" to "<<rv.end*.04<<" matched "<<rv.score<<" -> "<<rv.trial<<" phase "<<rv.phase<<std::endl;
        CHECK(rv.phase==Review::Better&&panel->group(Node::Keep)==1)
        CHECK(play(96000,384000)==preview)
        auto kept=play();
        CHECK(kept!=a)
        std::ofstream local("sections_speech.f32",std::ios::binary);
        for(auto* x:{&a,&kept})local.write((const char*)x->data(),x->size()*sizeof(float));
        CHECK(local.good())
    }
}
