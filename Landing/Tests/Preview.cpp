#include "../Source/Editor.h"
#include <fstream>
#include <iostream>
#include <chrono>
using namespace landing;
int main(int argc,char**){
 ScopedJuceInitialiser_GUI init;auto p=std::make_unique<Processor>();p->prepareToPlay(48000,128);
 {Editor ed(*p);auto& u=ed.face;
 for(int j:{1,0}){p->params[13]->setValueNotifyingHost(float(j));p->lang=1-j;u.palette();
 auto f=File::getCurrentWorkingDirectory().getChildFile(j?"Previews/Then.png":"Previews/Now.png");
 FileOutputStream out(f);out.setPosition(0);out.truncate();if(!PNGImageFormat{}.writeImageToStream(u.createComponentSnapshot(u.getLocalBounds()),out))return 2;}}
 p->choose(34);p->generate();auto x=p->capture();p->step(-1);if(p->seed!=0)return 3;p->step(1);
 MemoryBlock state;p->getStateInformation(state);p->choose(0);p->params[13]->setValueNotifyingHost(1);p->setStateInformation(state.getData(),int(state.getSize()));
 if(p->values()!=x.v||p->seed!=x.id||p->current!=34||p->params[13]->getValue()!=0)return 4;
 if(p->params[14]->getValue()!=1)return 7;
 if(argc>1){
   auto* raw=static_cast<unsigned char*>(state.getData());raw[12]&=3;
   p->setStateInformation(state.getData(),int(state.getSize()));
   if(p->params[14]->getValue()!=0)return 8;
 }
 AudioBuffer<float> b(2,128);MidiBuffer midi;std::ofstream raw(argc>1?"build/restored.raw":"build/audio.raw",std::ios::binary);
 for(int i=0;i<48;i++)for(int j=0;j<3;j++){
 p->choose(i,j==2?23456:0);p->params[13]->setValueNotifyingHost(float(j!=0));p->reset();
 for(int k=0;k<1125;k++){if(!k)midi.addEvent(MidiMessage::noteOn(1,48,.84f),0);
 if(k==730)midi.addEvent(MidiMessage::noteOff(1,48),0);p->processBlock(b,midi);
 for(int c=0;c<2;c++)raw.write((char*)b.getReadPointer(c),512);}}
 std::cout<<"PASS state history and rendering 144 samples\n";
 for(int rate:{44100,48000,96000}){
 p->prepareToPlay(rate,128);p->choose(45);std::vector<double> times;
 for(int k=0;k<2400;k++){if(!k)for(int n=36;n<48;n++)midi.addEvent(MidiMessage::noteOn(1,n,.8f),0);
 if(k%24==0)p->params[13]->setValueNotifyingHost(float((k/24)%2));
 auto t=std::chrono::steady_clock::now();p->processBlock(b,midi);
 times.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count());
 for(int c=0;c<2;c++)for(int s=0;s<128;s++)if(!(std::abs(b.getSample(c,s))<=.981f))return 6;}
 std::sort(times.begin(),times.end());std::cout<<rate<<" Hz 12 voices 128 samples, 100 switches, p99 us "<<times[2376]<<" max "<<times.back()<<" budget "<<128e6/rate<<"\n";}
}
