#include "../Source/Plugin.cpp"
#include <cstdio>
#include <vector>
struct Render { std::vector<float> audio,gr; };
static Render run(int fs,int front,bool rear,bool external,float mix,bool bypass=false,bool automate=false){
 Effect p;
 if(external&&!p.getBus(true,1)->enable(true))std::exit(2);
 p.setRateAndBufferSizeDetails(fs,128);p.prepareToPlay(fs,128);
 auto set=[&](int k,float f){p.state.getParameter(ids[k])->setValueNotifyingHost(f);};
 set(InputIron,float(front)/3);set(Iron,rear);set(Mix,mix);set(External,external);set(Bypass,bypass);
 set(Input,.56f);set(Reduction,.4f);set(Tube,0);set(Mood,0);set(Link,.75f);
 Render out;MidiBuffer midi;AudioBuffer<float>b(external?4:2,128);
 for(int k=0;k<fs;k+=128){
  if(automate&&k<fs/2)set(InputIron,float((k/128)%4)/3);
  if(automate&&k>=fs/2)set(InputIron,0);
  for(int i=0;i<128;i++){
   const double t=2.*MathConstants<double>::pi*(k+i)/fs;
   const float a=float((k<fs*.33?.83:.08)*sin(37*t)+.04*sin(2700*t));
   b.setSample(0,i,a);b.setSample(1,i,.7f*a);
   if(external){b.setSample(2,i,float(.16*sin(160*t)));b.setSample(3,i,float(.2*sin(160*t)));}
  }
  p.processBlock(b,midi);out.gr.push_back(p.meters[2].load());
  for(int i=0;i<128;i++){
   auto v=b.getSample(0,i);if(!std::isfinite(v)||std::abs(v)>10)std::exit(3);
   out.audio.push_back(v);
  }
 }
 return out;
}
int main(){
 ScopedJuceInitialiser_GUI init;
 for(int fs:{44100,48000,88200,96000,176400,192000}){
  auto ref=run(fs,0,false,false,1),ext=run(fs,0,false,true,1);
  if(ref.gr==ext.gr||run(fs,0,true,false,1).gr!=ref.gr)return 4;
  auto dry=run(fs,0,false,false,0);
  if(run(fs,3,true,false,0).audio!=dry.audio||run(fs,3,true,false,1,true).audio!=dry.audio)return 5;
  auto moving=run(fs,0,false,true,1,false,true);
  if(moving.gr!=ext.gr||moving.audio==ext.audio)return 6;
  for(int n=1;n<=3;n++){
   auto internal=run(fs,n,false,false,1),other=run(fs,n,false,true,1);
   if(other.gr!=ext.gr||other.audio==ext.audio||internal.gr==ref.gr)return 7;
   double diff=0;
   for(size_t i=0;i<ref.gr.size();i++)diff=std::max(diff,std::abs(double(ref.gr[i])-internal.gr[i]));
   printf("fs %d in %d max GR meter delta %.7f dB\n",fs,n,diff);
  }
 }
 puts("PASS external key isolation, internal GR, output independence, dry, bypass and rapid automation");
}
