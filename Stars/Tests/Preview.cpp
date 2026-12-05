#include "../Source/Editor.h"
#include <fstream>
#include <iostream>
#include <iomanip>
using namespace prism;
int main(){
 ScopedJuceInitialiser_GUI init;
 auto p=std::make_unique<Processor>();p->prepareToPlay(48000,128);Editor ed(*p);auto& u=ed.face;
 auto save=[&](String n){auto d=File::getCurrentWorkingDirectory().getChildFile("Previews");d.createDirectory();FileOutputStream f(d.getChildFile(n+".png"));f.setPosition(0);f.truncate();if(!PNGImageFormat{}.writeImageToStream(u.createComponentSnapshot(u.getLocalBounds()),f))std::exit(2);};
 std::ofstream o("Demo/patches.csv");o<<std::setprecision(9)<<"index,seed,category,name,a,b,mix,oct,fine,unison,detune,sub,noise,fm,cut,res,env,attack,decay,sustain,release,rate,depth,scan,drive,chorus,delay,time,feedback,reverb,size,damp,gain\n";
 for(int i=0;i<prism::count;i++)for(int s:{0,12345,67890}){
   o<<i<<","<<s<<","<<prism::bank[i].categoryEn<<","<<prism::bank[i].nameEn;for(float f:vals(variant(i,s)))o<<","<<f;o<<"\n";}
 o.close();
 auto click=[&](int id){auto pt=u.area(id).getCentre(); if(id==Face::Lever)pt.x=228;auto t=Time::getCurrentTime();
 if(u.hit(pt)!=id){std::cout<<"hit error "<<id;std::exit(3);}
 MouseEvent e(Desktop::getInstance().getMainMouseSource(),pt,ModifierKeys::leftButtonModifier,1,0,0,0,0,&u,&u,t,pt,t,1,false);u.mouseDown(e);u.mouseUp(e);};
 if(p->params[29]->getValue()!=1.f)return 12;
 save("Stars");click(Face::Lever);if(p->params[29]->getValue()!=0.f)return 13;save("Now");click(Face::Lever);click(Face::Library);save("Bank");
 for(int i=0;i<48;i++){if(!u.browse)click(Face::Library);click(Face::Cat+i/3);click(Face::Slot+i%3);
 if(p->current!=i||p->values()!=vals(prism::bank[i].patch))return 4;}
 p->choose(0);click(Face::Generate);auto varied=p->values();if(varied==vals(prism::bank[0].patch))return 5;
 click(Face::Undo);if(p->seed!=0)return 6;click(Face::Redo);if(p->values()!=varied)return 7;
 MemoryBlock data;p->getStateInformation(data);auto q=std::make_unique<Processor>();q->setStateInformation(data.getData(),int(data.getSize()));
 if(q->values()!=varied||q->seed!=p->seed||q->cursor()!=p->cursor())return 8;
 if(q->params[29]->getValue()!=1.f)return 14;
 // PRS1 chunks omit the appended 4-byte mode after the first 20 bytes.
 auto legacy=data;legacy.removeSection(20,4);static_cast<char*>(legacy.getData())[0]='1';
 q->setStateInformation(legacy.getData(),int(legacy.getSize()));
 if(q->params[29]->getValue()!=0.f||q->values()!=varied||q->seed!=p->seed||vals(q->effectivePatch())!=varied||q->cursor()!=p->cursor())return 15;
 std::cout<<"PASS: PRS1 legacy history in Now, PRS2 Then and lever\n";
 click(Face::Lang);p->choose(10,12345);save("EN");for(int i=0;i<29;i++){click(i);u.hover=i;u.since=Time::getMillisecondCounterHiRes()-5100;u.deep=false;u.timerCallback();if(!u.deep)return 9;}
 click(Face::Play);AudioBuffer<float> buf(2,128);MidiBuffer midi;float peak=0;for(int i=0;i<800;i++){p->processBlock(buf,midi);peak=jmax(peak,buf.getMagnitude(0,128));}
 if(peak<.001f)return 10;
 click(Face::Stop);p->processBlock(buf,midi);if(buf.getMagnitude(0,128)>0)return 11;
 std::ofstream audio("build/pairs.raw",std::ios::binary);q->prepareToPlay(48000,128);
 for(int i=0;i<48;++i){
    q->choose(i,0);auto original=q->values();
    for(int sw=0;sw<2;sw++){
        q->params[29]->setValueNotifyingHost(float(sw));q->reset();
        for(int k=0;k<1125;++k){
            if(k==0)midi.addEvent(MidiMessage::noteOn(1,52,.82f),0);
            if(k==750)midi.addEvent(MidiMessage::noteOff(1,52),0);
            q->processBlock(buf,midi);for(int c=0;c<2;c++)audio.write((char*)buf.getReadPointer(c),128*4);
        }
    }
    q->params[29]->setValueNotifyingHost(0);if(q->values()!=original||vals(q->effectivePatch())!=original)return 16;
 }
 for(int hz:{44100,48000,96000}){
   q->prepareToPlay(hz,128);q->choose(10,1234);
   for(int n=48;n<56;n++)midi.addEvent(MidiMessage::noteOn(1,n,.75f),0);
   for(int k=0;k<2400;k++){
     if(k%24==0)q->params[29]->setValueNotifyingHost(float(k/24%2));
     q->processBlock(buf,midi);
     for(int j=0;j<128;++j)for(int c=0;c<2;++c)if(!(std::abs(buf.getSample(c,j))<=.981f))return 17;
   }
   std::cout<<"PASS: 100 changes over held chord "<<hz<<" Hz\n";
 }
 std::cout<<"PASS: 48 preset selections, 29 controls, variations, undo/redo, state, preview and stop. Peak "<<peak<<"\n";
}

