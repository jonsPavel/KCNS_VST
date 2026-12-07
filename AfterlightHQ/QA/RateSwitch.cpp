#include "../Source/Plugin.cpp"
#include <cstdio>
#include <vector>
#include <chrono>
using V=std::vector<float>;
static V run(int fs,int n,int mode,int split,bool tube=true,bool dry=false){
 Effect p;p.setRateAndBufferSizeDetails(fs,n);p.prepareToPlay(fs,n);
 auto set=[&](int k,float f){p.state.getParameter(ids[k])->setValueNotifyingHost(f);};
 set(Drive,.85f);set(RateMode,float(mode%4)/3);set(Tube,tube);set(TubeSplit,split);set(Quality,1);
 set(Mix,dry?0:1);set(RangeGR,.1f);set(Mood,0);set(Treble,1);
 V out;MidiBuffer midi;AudioBuffer<float>b(2,n);
 int changes=0,prev=4;
 for(int k=0;k<fs;k+=n){
  if(mode==5&&k%512==0){
    const int i=k/512;
    set(RangeGR,0);set(Reduction,.62f);set(Phrase,1);
    set(PhraseContour,float(i%2));set(CoreLoad,float((i/3)%2));
    set(Tube,float((i/7)%2));set(Iron,float((i/5)%4)/3);
    set(RateMode,float((i/4)%4)/3);
  }
  if(mode==4&&k%512==0){set(RateMode,float((k/512)%4)/3);set(Quality,(k/2048)%2);}
  for(int i=0;i<n;i++){
   double t=double(k+i)/fs;
   float x=float((t>.1&&t<.27?.72:.025)*sin(2.*MathConstants<double>::pi*9970*t));
   b.setSample(0,i,x);b.setSample(1,i,0.f);
  }
  p.processBlock(b,midi);
  if(mode==3&&prev!=p.qualityNow.load()){prev=p.qualityNow.load();++changes;}
  for(int i=0;i<n;i++){
   float x=b.getSample(0,i);
   if(!std::isfinite(x)||std::abs(x)>4||b.getSample(1,i)!=0)std::exit(3);
   out.push_back(x);
  }
 }
 if(mode==3&&tube&&(changes!=2||prev!=4))std::exit(4);
 out.resize(fs);return out;
}
int main(){
 ScopedJuceInitialiser_GUI init;
 for(int fs:{44100,48000,88200,96000,176400,192000}){
  for(int q:{0,1,2}){
   StudioLamp l;l.prepare(fs);double peak=0;int at=-1;
   for(int i=0;i<256;i++){
     double y=l.tick(i==0?.001:0.,1.,.5,fs,1.,true,0.,0.,q);
     if(std::abs(y)>peak){peak=std::abs(y);at=i;}
   }
   if(at!=56)return 5;
  }
  if(run(fs,128,2,1,false)!=run(fs,128,0,0,false))return 6;
  if(run(fs,128,2,1,true,true)!=run(fs,128,0,0,true,true))return 7;
  for(int split:{0,1}){
   if(run(fs,128,5,split)!=run(fs,32,5,split))return 11;
   auto a=run(fs,128,3,split),four=run(fs,128,0,split),eight=run(fs,128,1,split);
   if(a!=run(fs,32,3,split)||run(fs,128,4,split)!=run(fs,32,4,split))return 8;
   double delta=0,late=0,quiet=0;
   for(int i=0;i<fs;i++){
    double t=double(i)/fs;
    if(t<.09&&a[i]!=four[i])return 9;
    if(t>.18&&t<.25)late=std::max(late,std::abs(double(a[i])-eight[i]));
    if(t>.9)quiet=std::max(quiet,std::abs(double(a[i])-four[i]));
    if(t>.51&&t<.55)delta=std::max(delta,std::abs(double(a[i])-four[i]));
   }
   printf("fs %d split %d hot vs 8x %.8f quiet vs 4x %.8f return vs 4x %.8f\n",fs,split,late,quiet,delta);
   if(late>.001||quiet>.0001||delta>.001)return 10;
  }
 }
 puts("PASS 56 sample impulse peaks, dry, lamp off, finite, stereo silence, auto 4-8-4 and rapid automation 32/128 incl. Tube sleep, Core Load and Contour");
}
