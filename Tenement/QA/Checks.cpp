#include "../Source/Plugin.cpp"
#include <chrono>
#include <iostream>
using namespace home;
#define CHECK(x) if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<" "<<#x<<std::endl;return 1;}
struct Clock:AudioPlayHead{
    int64_t t=0;
    Optional<PositionInfo> getPosition()const override{PositionInfo p;p.setTimeInSamples(t);p.setIsPlaying(true);return p;}
};
#include "Demo.h"
#include "Vocal/Fixture.h"
void shot(Node& p,String path,int page=0,bool timbre=false,bool mix=false){
    std::unique_ptr<AudioProcessorEditor> ui(p.createEditor());
    static_cast<View*>(ui.get())->showPage(page,timbre,mix);
    auto image=ui->createComponentSnapshot(ui->getLocalBounds());
    FileOutputStream file(File::getCurrentWorkingDirectory().getChildFile(path));
    file.setPosition(0);file.truncate();PNGImageFormat().writeImageToStream(image,file);
}
int main(int argc,char** argv){
    ScopedJuceInitialiser_GUI init;
    Clock clk;MidiBuffer midi;
    auto make=[&](int role,int group=1){
        auto p=std::make_unique<Node>();p->setPlayHead(&clk);p->setRateAndBufferSizeDetails(48000,128);
        p->prepareToPlay(48000,128);p->set(RoleId,float(role));p->set(Group,float(group));return p;};
    if(argc>1&&String(argv[1])=="--bass"){
        #include "Forecast/BassLines.inc"
        return 0;
    }
    auto desk=make(Desk),lead=make(Lead),bed=make(Guitar),kick=make(Kick),bass=make(Bass),other=make(Synth,2);
    {
        CHECK(bed->num(Language)==1)
        std::unique_ptr<AudioProcessorEditor> ui(bed->createEditor());
        auto click=[&](float x,float y,int mods){
            ui->createComponentSnapshot(ui->getLocalBounds());
            Point<float> pos(x,y);auto now=Time::getCurrentTime();
            MouseEvent event(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(mods|ModifierKeys::leftButtonModifier),1,0,0,0,0,ui.get(),ui.get(),now,pos,now,1,false);
            ui->mouseDown(event);ui->mouseUp(event);
        };
        int both=ModifierKeys::ctrlModifier|ModifierKeys::shiftModifier;
        click(83,59,0);click(83,59,ModifierKeys::ctrlModifier);click(83,59,ModifierKeys::shiftModifier);click(85,22,both);
        CHECK(bed->num(Language)==1)
        click(83,59,both);CHECK(bed->num(Language)==0)
        MemoryBlock prefs;bed->getStateInformation(prefs);
        auto tmp=make(Off,0);tmp->setStateInformation(prefs.getData(),int(prefs.getSize()));
        CHECK(tmp->num(Language)==0)
        click(83,59,both);CHECK(bed->num(Language)==1)
        click(314,330,0);click(631,382,0);click(768,382,0);
        CHECK(bed->num(YardLearn)&&bed->num(RoomKey))
        click(631,382,0);click(768,382,0);
        click(480,330,0);click(510,386,0);CHECK(bed->num(BladeOn)==1)
        click(710,386,0);CHECK(bed->num(BladeKey)==1)
        click(710,386,0);click(510,386,0);CHECK(!bed->num(BladeKey)&&!bed->num(BladeOn))
        click(646,330,0);click(510,386,0);click(630,386,0);
        CHECK(bed->num(PulseOn)&&bed->num(PulseLearn))
        click(510,386,0);click(630,386,0);
        click(563,330,0);click(510,386,0);click(630,386,0);
        CHECK(bed->num(WhisperOn)&&bed->num(WhisperLearn))
        bed->set(Power,80);
        Point<float> pos(762,383);auto now=Time::getCurrentTime();
        MouseEvent down(Desktop::getInstance().getMainMouseSource(),pos,ModifierKeys(ModifierKeys::leftButtonModifier),1,0,0,0,0,ui.get(),ui.get(),now,pos,now,1,false);
        ui->mouseDown(down);CHECK(bed->monitorRemoved.load())
        ui->mouseUp(down);CHECK(!bed->monitorRemoved.load())
        click(729,330,0);click(510,386,0);click(630,386,0);
        CHECK(bed->num(BasementOn)&&bed->num(BasementLearn))
        click(530,525,0);CHECK(bed->num(QuickBass))
        click(530,525,0);CHECK(!bed->num(QuickBass))
        ui->mouseDown(down);CHECK(bed->smallSpeaker.load())
        ui->mouseUp(down);CHECK(!bed->smallSpeaker.load())
        ui->mouseDown(down);ui.reset();CHECK(!bed->smallSpeaker.load())
        bed->set(BasementOn,0);bed->set(BasementLearn,0);
        bed->set(Power,0);bed->set(WhisperOn,0);bed->set(WhisperLearn,0);
        std::cout<<"PASS display gesture, state recall and DEQ controls"<<std::endl;
    }
    bed->set(YardLearn,1);
    desk->set(Power,85);desk->set(Scene,3);
    CHECK(desk->group(Node::Listen)==4)
    AudioBuffer<float> buf(2,128);
    auto fill=[&](int hz,float a){for(int i=0;i<128;i++){
        float z=a*std::sin((clk.t+i)*6.283185307179586*hz/48000);
        buf.setSample(0,i,z);buf.setSample(1,i,z);}};
    #include "Vocal/Order.inc"
    #include "Vocal/Mix.inc"
    #include "Phrases/Desk.inc"
    #include "Phrases/Double.inc"
    #include "Phrases/Residual.inc"
    #include "Phrases/Channels.inc"
    for(int k=0;k<750;k++){
        clk.t=k*128;
        for(auto p:{lead.get(),bed.get(),kick.get(),bass.get()}){
            bool low=p==kick.get()||p==bass.get();
            fill(low?63:1400,((p==kick.get()||p==lead.get())&&k%150>65)?0:.25f);
            auto before=buf.getSample(0,89);p->processBlock(buf,midi);CHECK(buf.getSample(0,89)==before)
        }
    }
    CHECK(desk->group(Node::Build)==4)
    CHECK(bed->get(Early)>0&&bed->get(RoomGuard)>0)
    std::cout<<"Courtyard learned "<<bed->get(Early)<<" guard "<<bed->get(RoomGuard)<<std::endl;
    CHECK(bed->get(Cut)>10 && bass->get(Cut)>10 && other->get(Power)==0)
    CHECK(lead->get(Cut)==0 && kick->get(Cut)==0)
    CHECK(bed->num(Band)==3 && bass->num(Band)==0)
    CHECK(bed->timeline[3].load()%256>0 && bed->timeline[7].load()%256==0)
    std::cout<<"linked 4 tracks. active frames="<<bed->capture.count.load()<<" bands="<<bed->num(Band)<<","<<bass->num(Band)<<std::endl;
    std::vector<double> busTimes;
    for(int k=0;k<1500;k++){
        clk.t=k*128;fill(1000,.1f);
        float prev=buf.getSample(1,35);
        auto start=std::chrono::steady_clock::now();
        desk->processBlock(buf,midi);
        busTimes.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());
        CHECK(prev==buf.getSample(1,35))
    }
    std::sort(busTimes.begin(),busTimes.end());
    std::cout<<"Desk 48k/128 p99 us "<<busTimes[1484]<<" 1k stereo LUFS "<<desk->bus.integrated.load()<<" dBTP "<<desk->bus.tp.load()<<std::endl;
    CHECK(std::abs(desk->bus.integrated.load()+20)<.1f && std::abs(desk->bus.tp.load()+20)<.02f)
    CHECK(std::abs(desk->bus.fold.load())<.001f)
    shot(*desk,"desk.png");shot(*bed,"track.png");
    CHECK(desk->group(Node::Check)==4)
    for(int k=0;k<750;k++){
        clk.t=k*128;
        for(auto p:{lead.get(),bed.get(),kick.get(),bass.get()}){
            bool low=p==kick.get()||p==bass.get();
            fill(low?63:1400,((p==kick.get()||p==lead.get())&&k%150>65)?0:.25f);
            p->processBlock(buf,midi);
        }
    }
    CHECK(desk->group(Node::Report)==4)
    for(auto* n:{lead.get(),kick.get()}){
        std::cout<<"role "<<n->num(RoleId)<<" estimate "<<n->riskIn.load()<<" -> "<<n->riskOut.load()<<" replay "<<n->measuredIn.load()<<" -> "<<n->measuredOut.load()<<std::endl;
        CHECK(n->measuredIn.load()>0 && n->measuredOut.load()<n->measuredIn.load())
    }
    CHECK(bed->timbreReady&&lead->timbreReady&&bass->timbreReady)
    CHECK(lead->timbre.tails>0)
    std::cout<<"Lead gap fraction "<<lead->timbre.tails<<" onsets "<<lead->timbre.onsets<<std::endl;
    shot(*lead,"ear.png",4);
    shot(*bed,"glass.png",1);
    shot(*bed,"yard.png",3);shot(*bed,"courtyard.png",3);
    bed->set(CompOn,1);bed->set(Thresh,-24);bed->set(Ratio,3);
    for(int i=0;i<100;++i){fill(1400,.5);bed->processBlock(buf,midi);}
    CHECK(bed->reduction.load()>1)
    shot(*bed,"breath.png",2);
    bed->set(BladeOn,1);bed->set(DepthMid,6);bed->set(BladeMid,-38);
    for(int k=0;k<180;k++){clk.t=k*128;fill(1850,.38f);bed->processBlock(buf,midi);}
    CHECK(bed->attenuation[1].load()>.25f)
    shot(*bed,"blade.png",5);
    bed->set(WhisperOn,1);bed->set(WhisperRange,7);
    bed->set(PulseOn,1);bed->set(PulseAttack,3);bed->set(PulseTail,-4);
    bed->set(BasementOn,1);bed->set(Translate,32);bed->set(SubDb,-1);
    MemoryBlock b;bed->getStateInformation(b);
    auto restored=make(Off,0);restored->setStateInformation(b.getData(),int(b.getSize()));
    CHECK(restored->timeline[3].load()==bed->timeline[3].load())
    CHECK(restored->num(RoleId)==Guitar && restored->num(Power)==85)
    CHECK(restored->num(BladeOn)==1&&restored->num(DepthMid)==6)
    CHECK(restored->num(WhisperOn)==1&&restored->num(WhisperRange)==7)
    CHECK(restored->num(PulseOn)&&restored->num(PulseAttack)==3&&restored->num(PulseTail)==-4)
    CHECK(restored->num(BasementOn)&&restored->num(Translate)==32&&restored->num(SubDb)==-1)
    restored->set(Group,0);restored->reset();bed->reset();
    double diff=0;
    for(int k=0;k<750;k++){
        clk.t=k*128;fill(1400,.25f);AudioBuffer<float> copy(buf);
        bed->processBlock(buf,midi);restored->processBlock(copy,midi);
        for(int i=0;i<128;i++)for(int c=0;c<2;c++){
            CHECK(std::abs(buf.getSample(c,i)-copy.getSample(c,i))<.000001f)
            diff+=std::abs(buf.getSample(c,i)-.25f*std::sin((clk.t+i)*6.283185307179586*1400/48000));
        }
    }
    CHECK(diff>50)
    {
        auto xml=AudioProcessor::getXmlFromBinary(b.getData(),int(b.getSize()));
        MemoryOutputStream bytes;
        for(int i=0;i<LegacyFrames;i++)bytes.writeInt64(i==77?((78LL<<8)|173):0);
        xml->setAttribute("curve",bytes.getMemoryBlock().toBase64Encoding());
        xml->setAttribute("version",2);
        MemoryBlock legacy;AudioProcessor::copyXmlToBinary(*xml,legacy);
        restored->setStateInformation(legacy.getData(),int(legacy.getSize()));
        CHECK(restored->timeline[77].load()==((78LL<<32)|0xadadadadLL))
        CHECK(restored->timeline[3].load()==0)
        restored->set(Group,0);
        std::cout<<"PASS migration of nonzero 40 ms curve to 4 x 10 ms"<<std::endl;
    }
    CHECK(desk->group(Node::Undo)==4 && bed->get(Power)==0)
    CHECK(desk->group(Node::Undo)==4 && bed->get(Power)==85)
    auto duplicate=make(Desk);CHECK(desk->group(Node::Send)==-2)
    duplicate.reset();desk->set(Power,0);CHECK(desk->group(Node::Send)==4)
    for(int k=0;k<80;k++){fill(1400,.25f);bed->processBlock(buf,midi);}
    AudioBuffer<float> dry(buf);fill(1400,.25f);for(int i=0;i<128;++i)CHECK(dry.getSample(0,i)==buf.getSample(0,i))
    desk.reset();std::cout<<"PASS recall, null, isolation, collision, A/B, desk removal"<<std::endl;
    {
        auto node=make(Guitar,0);CHECK(node->getBus(true,1)->enable(true))
        node->set(Power,100);node->set(FieldOn,1);node->set(RoomKey,1);
        auto render=[&](float early,float guard,int channel,int scene){
            node->reset();node->set(Early,early);node->set(RoomGuard,guard);
            node->set(Scene,float(scene));node->set(Motion,0);node->set(Space,100);
            AudioBuffer<float> x(4,128);std::vector<float> y;
            for(int k=0;k<300;k++){
                x.clear();clk.t=k*128;
                for(int i=0;i<128;i++){
                    float a=.12f*std::sin((clk.t+i)*.123f);
                    x.setSample(0,i,a);x.setSample(1,i,a);
                    if(channel>=0)x.setSample(channel,i,.5f);
                }
                node->processBlock(x,midi);
                if(k>170)for(int i=0;i<128;i++)y.push_back(x.getSample(0,i));
            }
            return y;
        };
        auto dry=render(0,0,-1,0);
        CHECK(render(0,12,2,0)==dry)
        for(int scene:{0,3}){
            auto wet=render(75,0,-1,scene),guarded=render(75,12,2,scene);
            CHECK(render(75,12,3,scene)==guarded&&render(75,12,-1,scene)==wet)
            double a=0,b=0;
            for(size_t j=0;j<dry.size();j++){
                a+=std::pow(wet[j]-dry[j],2);b+=std::pow(guarded[j]-dry[j],2);
            }
            double change=10*std::log10(b/a);
            std::cout<<"Room return scene "<<scene<<" dB "<<change<<std::endl;
            CHECK(a>.01&&std::abs(change+12)<.02)
        }
    }
    {
        auto desk2=make(Desk,25),a=make(Guitar,25),b=make(Synth,25),c=make(Double,25);
        desk2->set(Power,100);CHECK(desk2->group(Node::Listen)==3)
        for(auto n:{a.get(),b.get(),c.get()}){
            n->set(YardLearn,1);
            for(int k=0;k<400;k++){
                clk.t=k*128;fill(880,n==a.get()?.13f:.1f);
                if(n==a.get())buf.applyGain(0,0,128,.2f);
                n->processBlock(buf,midi);
            }
        }
        CHECK(desk2->group(Node::Build)==3)
        std::cout<<"Pan right-heavy, centre, centre "<<a->get(Pan)<<" "<<b->get(Pan)<<" "<<c->get(Pan)<<std::endl;
        CHECK(a->get(Pan)==0&&b->get(Pan)<0&&c->get(Pan)<0)
        CHECK(desk2->group(Node::Undo)==3&&b->get(Early)==0)
        CHECK(desk2->group(Node::Undo)==3&&b->get(Early)>0)
    }
    auto side=make(Bass,0);CHECK(side->getBus(true,1)->enable(true))
    side->set(Power,100);side->set(Key,100);
    auto keyEnergy=[&](int source,bool bladeTest=false){
        side->reset();AudioBuffer<float> x(4,128);double total=0;
        for(int block=0;block<180;++block){
            clk.t=block*128;x.clear();
            for(int j=0;j<128;++j){
                float a=.1f*std::sin((bladeTest?float(2*Blade::pi*95/48000):.006f)*float(clk.t+j));
                x.setSample(0,j,a);x.setSample(1,j,a);
                if(source>=0)x.setSample(source,j,bladeTest?2*a:.7f);
            }
            side->processBlock(x,midi);
            if(block>80)total+=std::pow(x.getRMSLevel(0,0,128),2);
        }
        return total;
    };
    double unkeyed=keyEnergy(-1),left=keyEnergy(2),right=keyEnergy(3);
    CHECK(left<.6*unkeyed && std::abs(left-right)<1e-7)
    std::cout<<"PASS processor sidechain L/R dB "<<10*std::log10(left/unkeyed)<<std::endl;
    side->set(Key,0);side->set(BladeKey,1);side->set(BladeOn,1);side->set(BladeLow,-38);
    side->set(DepthLow,6);side->set(DepthMid,0);side->set(DepthHigh,0);
    unkeyed=keyEnergy(-1,true);left=keyEnergy(2,true);right=keyEnergy(3,true);
    CHECK(std::abs(10*std::log10(left/unkeyed)+6)<.05 && std::abs(left-right)<1e-7)
    std::cout<<"PASS Blade processor external key L/R dB "<<10*std::log10(left/unkeyed)<<std::endl;
    {
        std::ifstream in("voice.f32",std::ios::binary);
        CHECK(in.good())
        auto vocal=make(Lead,28),guitar=make(Guitar,28),panel=make(Desk,28);
        panel->set(Power,100);vocal->set(WhisperOn,1);vocal->set(WhisperLearn,1);
        vocal->set(WhisperThreshold,-55);vocal->set(WhisperRange,7);
        CHECK(panel->group(Node::Listen)==2)
        std::vector<float> voice;float v;
        while(in.read((char*)&v,4))voice.push_back(v);
        CHECK(voice.size()>120000)
        {
            auto room=make(Guitar,0);CHECK(room->getBus(true,1)->enable(true))
            room->set(FieldOn,1);room->set(Power,100);room->set(RoomKey,1);
            room->set(Motion,0);room->set(Space,75);
            std::ofstream output("courtyard.f32",std::ios::binary);
            AudioBuffer<float> io(4,128);
            for(int pass=0;pass<3;pass++){
                room->reset();room->set(Scene,pass?3:0);room->set(Early,pass?55:0);
                room->set(RoomGuard,pass==2?10:0);
                for(int k=0;k<480000;k+=128){
                    clk.t=k;io.clear();
                    for(int j=0;j<128;j++){
                        int t=k+j,n=t/24000;
                        constexpr int notes[]={52,59,64,67,48,55,59,64,45,52,59,60,47,54,59,62};
                        double dt=(t%24000)/48000.;
                        double ph=6.28318530718*440*std::pow(2.,(notes[n%16]-69)/12.)*dt;
                        float pluck=n<16?float(.19*(1-std::exp(-290*dt))*std::exp(-6*dt)*
                            std::min(1.,(.5-dt)*100)*(std::sin(ph)+.40*std::sin(2.003*ph)+.25*std::sin(3*ph))):0;
                        io.setSample(0,j,pluck);io.setSample(1,j,pluck);
                        io.setSample(2,j,t<int(voice.size())?voice[t]:0);
                    }
                    room->processBlock(io,midi);
                    for(int j=0;j<128;j++)for(int ch=0;ch<2;ch++)
                        output.write((const char*)(io.getReadPointer(ch)+j),sizeof(float));
                }
            }
            CHECK(output.good())
        }
        for(int pass=0;pass<2;++pass){
            for(int k=0;k+128<=int(voice.size());k+=128){
                clk.t=k;for(int i=0;i<128;i++)for(int c=0;c<2;c++)buf.setSample(c,i,voice[k+i]);
                vocal->processBlock(buf,midi);
                if(!pass){fill(330,.1f);guitar->processBlock(buf,midi);}
                if(pass&&k==115200)shot(*vocal,"whisper.png",6);
            }
            if(!pass){
                CHECK(panel->group(Node::Build)==2)
                CHECK(vocal->get(WhisperThreshold)>=-46&&vocal->get(WhisperThreshold)<=-16)
                vocal->reset();
            }
        }
        std::cout<<"PASS Whisper Learn from TTS, threshold "<<vocal->get(WhisperThreshold)<<std::endl;
    }
    {
        auto hit=make(Kick,29),bassNote=make(Bass,29),panel=make(Desk,29);
        bassNote->set(BasementOn,1);bassNote->set(BasementLearn,1);
        panel->set(Power,100);
        for(auto* n:{hit.get(),bassNote.get()}){
            n->set(PulseOn,1);n->set(PulseLearn,1);n->set(PulseTail,-9);
        }
        CHECK(panel->group(Node::Listen)==2)
        for(int block=0;block<1500;block++){
            clk.t=block*128;
            for(auto* n:{hit.get(),bassNote.get()}){
                for(int i=0;i<128;i++){
                    double t=double((clk.t+i)%24000)/48000;
                    float x=n==hit.get()?.54*std::sin(360*t+9*(1-std::exp(-70*t)))*std::exp(-6*t):
                         (t<.425?.23*std::sin(2*Blade::pi*40*t)*std::exp(-.45*t):0.);
                    for(int c=0;c<2;c++)buf.setSample(c,i,x);
                }
                n->processBlock(buf,midi);
            }
        }
        CHECK(panel->group(Node::Build)==2)
        for(auto* n:{hit.get(),bassNote.get()}){
            std::cout<<"Pulse learned role="<<n->num(RoleId)<<" hits="<<n->pulseHits.load()<<" dB "<<n->get(PulseAttack)<<" "<<n->get(PulseBody)<<" "<<n->get(PulseTail)<<std::endl;
            CHECK(n->pulseHits.load()>=6)
        }
        CHECK(bassNote->get(PulseTail)==0&&hit->get(PulseTail)>-3)
        std::cout<<"Basement learned Sub="<<bassNote->get(SubDb)<<" harmonics="<<bassNote->get(Translate)<<" centre="<<bassNote->get(CenterBass)<<std::endl;
        CHECK(bassNote->get(Translate)>5&&bassNote->get(SubDb)<=0)
        bassNote->reset();
        for(int k=0;k<375;k++){
            clk.t=k*128;
            for(int i=0;i<128;i++){
                double t=(clk.t+i)*Blade::pi*2*41.2034/48000;
                float v=.28*std::sin(t)+.041*std::sin(2*t)+.018*std::sin(3*t);
                for(int c=0;c<2;c++)buf.setSample(c,i,v);
            }
            bassNote->processBlock(buf,midi);
        }
        CHECK(std::abs(bassNote->bassReadout[0].load()-41.2034)<.5)
        shot(*bassNote,"basement.png",8);
        hit->set(PulseLearn,0);hit->set(PulseAttack,4);hit->set(PulseBody,-1.5);hit->set(PulseTail,-6);
        hit->reset();
        for(int block=0;block<900;block++){
            clk.t=block*128;
            for(int i=0;i<128;i++){
                double t=double((clk.t+i)%24000)/48000;
                float x=.54*std::sin(360*t+9*(1-std::exp(-70*t)))*std::exp(-9*t);
                for(int c=0;c<2;c++)buf.setSample(c,i,x);
            }
            hit->processBlock(buf,midi);
        }
        shot(*hit,"pulse.png",7);
    }
    {
        auto panel=make(Desk,23),ref=make(Guitar,23),note=make(Bass,23);
        note->set(Power,100);note->set(BasementOn,1);note->set(Translate,55);
        constexpr int notes[]={28,28,31,26,24,24,26,23};
        auto run=[&](int block){
            ref->reset();note->reset();
            panel->group(Node::Check);
            for(int k=0;k<8*48000+128;k+=block){
                clk.t=k;AudioBuffer<float> x(2,block);
                for(int j=0;j<block;j++){
                    double t=((k+j)%48000)/48000.;
                    double f=440*std::pow(2.,(notes[((k+j)/48000)%8]-69)/12.);
                    double ph=6.28318530718*(t*f+.45*(1-std::exp(-48*t)));
                    double env=(1-std::exp(-170*t))*std::exp(-.94*t)*std::clamp((.95-t)*16,0.,1.);
                    float a=float(.36*env*(std::sin(ph)+.105*std::sin(2*ph)+.05*std::sin(3*ph)));
                    for(int c=0;c<2;c++)x.setSample(c,j,a);
                }
                ref->processBlock(x,midi);note->processBlock(x,midi);
            }
            return panel->group(Node::Report);
        };
        CHECK(run(128)==2)
        CHECK(ref->timbreReady&&ref->timbre.change==0&&ref->timbre.level==0&&ref->timbre.translation==0)
        auto z=note->timbre;
        std::cout<<"Bass shape % "<<100*z.change<<" peak % "<<100*z.maximum<<" at s "<<.04*z.worst
                 <<" level dB "<<z.level<<" HP relative dB "<<z.translation<<" attack dB "<<z.attack
                 <<" events "<<z.onsets<<std::endl;
        CHECK(note->timbreReady&&z.change>.01f&&z.hpValid&&z.translation>10&&z.onsets==7)
        CHECK(run(511)==2&&std::abs(z.translation-note->timbre.translation)<.001)
        shot(*note,"timbre.png",4,true);
        auto& frames=ref->rendered.frames;
        for(auto& v:frames){
            for(float& b:v.bands)b*=4;
            for(float& q:v.shortPower)q*=4;
            v.full*=4;v.hp*=4;
        }
        auto gainOnly=Timbre::compare(ref->capture,ref->rendered);
        std::cout<<"Gain-only level "<<gainOnly.level<<" shape "<<gainOnly.change<<" HP "<<gainOnly.translation<<std::endl;
        CHECK(std::abs(gainOnly.level-6.0206f)<.001f&&gainOnly.change==0&&gainOnly.translation==0&&gainOnly.attack==0)
        frames[7].time++;
        CHECK(Timbre::compare(ref->capture,ref->rendered).active==0)
        frames[7].time--;
        for(auto& v:frames){v.bands={};v.full=v.hp=0;}
        auto mute=Timbre::compare(ref->capture,ref->rendered);
        CHECK(mute.muted&&!mute.hpValid&&mute.change>.99f)
        CHECK(panel->group(Node::Check)==2&&!note->timbreReady)
        CHECK(panel->group(Node::Report)<0)
        std::cout<<"PASS gain invariance, mute, mismatched timing, rearm, block sizes, HP 150"<<std::endl;
    }

    #include "Core/DeskTests.inc"
    #include "StructureTests.inc"
    #include "SectionsTests.inc"
    #include "ReviewTests.inc"
    #include "Forecast/Matrix.inc"
    #include "SpeechReview.inc"
    demo(clk);std::vector<std::unique_ptr<Node>> nodes;
    for(int j=0;j<32;++j){auto n=make(Guitar);n->set(Power,100);n->set(Scene,3);nodes.push_back(std::move(n));}
    for(int mode:{0,1,2})for(int size:{64,128,512}){
        for(auto& n:nodes){
            n->set(Trim,-3);
            for(int t=0;t<170;t++)n->phraseLane[t]=phrase::encode(t,Guitar,(t%30)*.05f);
            n->set(EqOn,1);n->set(CompOn,1);n->set(FieldOn,1);n->set(BladeOn,1);n->set(WhisperOn,1);n->set(PulseOn,1);n->set(PulseBody,-.5f);n->set(MidGain,-1.5f);n->set(Spread,135);n->set(Early,40);n->set(RoomGuard,9);
            n->set(BasementOn,1);n->set(Translate,50);n->set(QuickBass,1);
            n->audit=mode==2;
            if(mode)n->capture.arm();
            if(mode==2)n->rendered.arm();
        }
        AudioBuffer<float> input(2,size);
        std::vector<double> times;int misses=0;
        for(int k=0;k<600;++k){
            clk.t=k*size;
            for(int i=0;i<size;++i)for(int c=0;c<2;++c)input.setSample(c,i,.05f*std::sin((k*size+i)*.14));
            auto start=std::chrono::steady_clock::now();
            for(auto& node:nodes)node->processBlock(input,midi);
            double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
            if(k>=100){times.push_back(us);if(us>size*1e6/48000)++misses;}
        }
        std::sort(times.begin(),times.end());
        std::cout<<"mode="<<mode<<" 32 serial processors, 48k/"<<size<<" n=500 us median="<<times[249]<<" p99="<<times[494]<<" max="<<times.back()<<" missed="<<misses<<std::endl;
    }
}
