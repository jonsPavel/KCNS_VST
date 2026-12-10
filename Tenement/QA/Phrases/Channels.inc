{
    auto d=make(Desk,30);
    std::vector<std::unique_ptr<Node>> stems;
    for(int role:{Lead,Guitar,Synth,Double,Double,Bass,Drums,Synth})stems.push_back(make(role,30));
    d->set(Power,100);d->set(PhrasesOn,1);d->set(EnsembleOn,1);
    stems[7]->set(Limit,0);
    std::ifstream speech("voice.f32",std::ios::binary);
    std::vector<float> tts(48000*4);speech.read((char*)tts.data(),tts.size()*4);
    CHECK(speech.gcount()==tts.size()*4)
    std::unique_ptr<AudioProcessorEditor> ui(d->createEditor());
    auto snap=[&](String path){
        auto image=ui->createComponentSnapshot(ui->getLocalBounds());
        FileOutputStream f(File::getCurrentWorkingDirectory().getChildFile(path));
        f.setPosition(0);f.truncate();PNGImageFormat().writeImageToStream(image,f);
    };
    auto click=[&](int x,int y){
        ui->createComponentSnapshot(ui->getLocalBounds());
        Point<float> pos(x,y);auto now=Time::getCurrentTime();
        MouseEvent e(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,ui.get(),ui.get(),now,pos,now,1,false);
        ui->mouseDown(e);ui->mouseUp(e);
    };
    click(435,515);click(455,421);
    CHECK(!stems[1]->num(PhraseLocal)&&stems[2]->num(PhraseLocal))
    MemoryBlock saved;stems[1]->getStateInformation(saved);
    click(455,421);CHECK(stems[1]->num(PhraseLocal))
    stems[1]->setStateInformation(saved.getData(),int(saved.getSize()));
    CHECK(!stems[1]->num(PhraseLocal))
    click(455,421);click(812,514);click(455,476);
    CHECK(!stems[7]->num(PhraseLocal)&&stems[1]->num(PhraseLocal))
    click(455,476);click(590,515);
    CHECK(d->group(Node::Listen)==8)
    std::ofstream out("channels.f32",std::ios::binary);
    for(int pass=0;pass<4;pass++){
        if(pass==1){CHECK(d->group(Node::Build)==7)}
        for(auto& n:stems){n->reset();n->set(PhraseLocal,pass==1?0:1);}
        if(pass==3)stems[1]->set(PhraseLocal,0);
        bool seen=false,cut=false;
        for(int start=0;start<48000*8;start+=128){
            clk.t=start;float sum[128][2]{};
            for(int j=0;j<8;j++){
                for(int i=0;i<128;i++){
                    int k=start+i;float t=k/48000.f,u=std::fmod(t,.5f);
                    auto osc=[&](float hz){return std::sin(6.2831853f*hz*t);};
                    int s=k-96000-(j==3?1120:j==4?1940:0);
                    float x=s>=0&&s<int(tts.size())?tts[s]*(j==0?.13f:.04f):0;
                    if(j==1)x=.19f*(osc(220)+.5f*osc(880)+.32f*osc(1760))*std::exp(-2*u);
                    if(j==2)x=.09f*(osc(330)+.65f*osc(660));
                    if(j==5)x=.22f*std::tanh(5*osc(55))*std::exp(-2*u);
                    if(j==6)x=.19f*std::sin(340*u+14*(1-std::exp(-30*u)))*std::exp(-23*u);
                    if(j==7)x=.02f*osc(494);
                    buf.setSample(0,i,x);buf.setSample(1,i,j==4?-x:x);
                }
                stems[j]->processBlock(buf,midi);
                for(int i=0;i<128;i++)for(int c=0;c<2;c++)sum[i][c]+=buf.getSample(c,i);
            }
            if(stems[1]->phraseMeter.load()>.01f)seen=true;
            for(auto& m:stems[1]->relayMeter)if(m.load()>.01f)cut=true;
            if(pass==2&&start==48000){d->set(Language,0);snap("tracks-ru.png");}
            if(pass==2&&start==144000){
                snap("tracks-live.png");d->set(Language,1);snap("tracks-en.png");
                click(812,514);snap("tracks-more.png");click(590,514);
            }
            out.write((char*)sum,sizeof(sum));
        }
        if(pass){CHECK(seen==(pass==2)) CHECK(cut)}
    }
    CHECK(out.good())
    std::cout<<"PASS 8 stems, two pages, local bypass, reload, silent gaps, stereo fold fixture"<<std::endl;
}
