#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Bank.h"
#include "Trace.h"
#include "Synth.h"
#include "Effects.h"
#include <bit>
#include <atomic>
namespace landing {
using namespace juce;
inline constexpr int count=int(std::size(bank));
inline constexpr const char* labels[]={"Beat","Metal","Noise","Bend","Pulse","Drift","Attack","Release","Tone","Drive","Echo","Space","Gain","Then"};
struct Processor final:AudioProcessor {
 std::array<RangedAudioParameter*,15> params{};
 Trace trace; Synth synth;Effects fx;SmoothedValue<float> volume;
 std::atomic<int> current{0},seed{0},lang{0},note{-1},octave{3};
 std::atomic<float> peak{0};
 std::atomic<bool> panic{false},stopPreview{false};
 struct Entry {int index=0,id=0;Values v{};};
 std::array<Entry,32> history{};
 int pos=0,total=1;
 CriticalSection lock;
 struct Key {int n,on;};
 AbstractFifo queue{65};std::array<Key,65> events{};
 int preview=-1,remain=0;double sr=48000;
 bool sustain=false;std::array<bool,128> held{},defer{};
 Processor():AudioProcessor(BusesProperties().withOutput("Stereo",AudioChannelSet::stereo(),true)){
   auto v=vals(bank[0].patch);
   for(int i=0;i<13;i++){auto* p=new AudioParameterFloat(ParameterID("landing_"+String(i),1),labels[i],NormalisableRange<float>(0.f,1.f),v[i]);addParameter(p);params[i]=p;}
   params[13]=new AudioParameterBool(ParameterID("then",1),"Then",true);addParameter(params[13]);params[14]=new AudioParameterBool(ParameterID("trace",1),"Trace",true);addParameter(params[14]);history[0]=capture();
 }
 Values values()const{Values v;for(int i=0;i<13;i++)v[i]=params[i]->getValue();return v;}
 Entry capture()const{return {current.load(),seed.load(),values()};}
 void restore(const Entry& item,bool gesture){
   current=item.index;seed=item.id;
   for(int i=0;i<13;i++){auto& p=*params[i];if(item.v[i]==p.getValue())continue;
    if(gesture)p.beginChangeGesture();p.setValueNotifyingHost(item.v[i]);if(gesture)p.endChangeGesture();}
   if(gesture)changed();
 }
 void changed(){updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));}
 void choose(int i,int id=0){
   i=jlimit(0,count-1,i);id=jlimit(0,999999,id);
   Entry next{i,id,vals(variant(i,uint32_t(id)))};
   {ScopedLock l(lock);history[pos]=capture();total=pos+1;
    if(total==32){for(int j=1;j<32;j++)history[j-1]=history[j];--total;}
    pos=total++;history[pos]=next;}
   restore(next,true);
 }
 void generate(){int id;do{id=1+Random::getSystemRandom().nextInt(999999);}while(id==seed);choose(current,id);}
 void step(int d){Entry next;{ScopedLock l(lock);if(pos+d<0||pos+d>=total)return;history[pos]=capture();pos+=d;next=history[pos];}restore(next,true);}
 std::pair<int,int> cursor(){ScopedLock l(lock);return {pos,total};}
 void key(int n,int on){auto w=queue.write(1);if(w.blockSize1)events[w.startIndex1]={n,on};else panic=true;}
 Values smooth{};float blend=1;bool fresh=true; void clear(){fresh=true;trace.reset();synth.reset();fx.reset();held.fill(false);defer.fill(false);sustain=false;preview=-1;remain=0;note=-1;peak=0;}
 void prepareToPlay(double r,int)override{sr=r>0?r:48000;synth.prepare(sr);fx.prepare(sr);trace.prepare(sr);clear();volume.reset(sr,.015);volume.setCurrentAndTargetValue(params[12]->getValue()/.7f);}
 void reset() override{clear();}
 void releaseResources()override{clear();}
 void processBlock(AudioBuffer<float>& buf,MidiBuffer& midi)override{
    ScopedNoDenormals no;buf.clear();if(buf.getNumChannels()<2)return;
    if(panic.exchange(false)){clear();queue.finishedRead(queue.getNumReady());}
    int idx=current.load(),fam=bank[idx].family,id=seed.load();bool then=params[13]->getValue()>=.5f; auto p=mood(std::bit_cast<Patch>(values()),fam,then,idx,id);auto target=vals(p);if(fresh){smooth=target;blend=float(then);fresh=false;}volume.setTargetValue(p.gain/.7f);
    auto* a=buf.getWritePointer(0);auto* b=buf.getWritePointer(1);int done=0;
    auto on=[&](int n,float v){synth.noteOn(n,v,fam,id);note=n;};
    auto off=[&](){if(preview>=0&&!held[preview])synth.noteOff(preview);preview=-1;remain=0;};
    {auto r=queue.read(queue.getNumReady());r.forEach([&](int j){auto e=events[j];if(e.on){off();preview=e.n;on(e.n,.78f);remain=e.on==2?int(sr*(.75+4*p.attack*p.attack)):0;}else if(preview==e.n)off();});}
    if(stopPreview.exchange(false))off();
    auto render=[&](int end){while(done<end){int n=end-done;if(remain>0)n=jmin(n,remain);
      n=jmin(n,16);float u=1.f-std::exp(-float(n)/(.018f*float(sr)));
      for(int k=0;k<13;k++)smooth[k]+=u*(target[k]-smooth[k]);blend+=u*(float(then)-blend);
      auto q=std::bit_cast<Patch>(smooth);
      synth.render(a+done,b+done,n,q,blend);
      trace.add(a+done,b+done,n,params[14]->getValue()*(.06f+.23f*blend)*q.space,blend);
      fx.process(a+done,b+done,n,q.drive,q.drift*.58f,q.echo,.11f+.49f*p.pulse,.19f+.59f*q.echo,q.space,.25f+.67f*q.space,.13f+.74f*(1-q.tone));
      done+=n;if(remain>0&&(remain-=n)==0)off();}};
    for(auto e:midi){
      if(e.numBytes<1||e.numBytes>3)continue;
      render(jlimit(done,buf.getNumSamples(),e.samplePosition));auto m=e.getMessage();
      if(m.isNoteOn()){int n=m.getNoteNumber()&127;held[n]=true;defer[n]=false;on(n,m.getFloatVelocity());}
      else if(m.isNoteOff()){int n=m.getNoteNumber()&127;held[n]=false;if(sustain)defer[n]=true;else if(n!=preview)synth.noteOff(n);}
      else if(m.isPitchWheel())synth.pitchBend((m.getPitchWheelValue()-8192)/4096.f);
      else if(m.isAllSoundOff())clear();
      else if(m.isAllNotesOff()){for(int i=0;i<128;i++)synth.noteOff(i);held.fill(false);defer.fill(false);sustain=false;preview=-1;remain=0;}
      else if(m.isController()&&m.getControllerNumber()==64){sustain=m.getControllerValue()>=64;if(!sustain)for(int i=0;i<128;i++)if(defer[i]){defer[i]=false;if(i!=preview)synth.noteOff(i);}}
    }
    render(buf.getNumSamples());midi.clear();float pk=0;
    for(int i=0;i<done;i++){float mul=volume.getNextValue();auto safe=[&](float x){x*=mul;if(!std::isfinite(x))return 0.f;float h=std::abs(x);return h<.8f?x:std::copysign(.8f+.18f*std::tanh((h-.8f)/.18f),x);};
      a[i]=safe(a[i]);b[i]=safe(b[i]);pk=jmax(pk,std::abs(a[i]),std::abs(b[i]));}
    peak=pk;
 }
 void getStateInformation(MemoryBlock& data)override{
   MemoryOutputStream o(data,false);ScopedLock l(lock);
   for(int n:{0x4c414e31,total,pos,lang.load()+4*int(params[14]->getValue()>.5f)+2*int(params[13]->getValue()>.5f),octave.load()})o.writeInt(n);
   for(int i=0;i<total;i++){auto t=i==pos?capture():history[i];o.writeInt(t.index);o.writeInt(t.id);for(float v:t.v)o.writeFloat(v);}
 }
 void setStateInformation(const void* data,int n)override{
   if(!data||n<20)return;MemoryInputStream in(data,size_t(n),false);if(in.readInt()!=0x4c414e31)return;
   int k=in.readInt(),j=in.readInt(),language=in.readInt(),oct=in.readInt();
   if(k<1||k>32||j<0||j>=k||n!=20+60*k)return;
   std::array<Entry,32> tmp{};
   for(int i=0;i<k;i++){auto& t=tmp[i];t.index=in.readInt();t.id=in.readInt();if(t.index<0||t.index>=count||t.id<0||t.id>999999)return;
    for(float& v:t.v){v=in.readFloat();if(!std::isfinite(v)||v<0||v>1)return;}}
   {ScopedLock l(lock);pos=j;total=k;history=tmp;}
   params[13]->setValueNotifyingHost(float((language>>1)&1));params[14]->setValueNotifyingHost(float((language>>2)&1));lang=language&1;octave=jlimit(0,6,oct);restore(tmp[j],false);
 }
 bool isBusesLayoutSupported(const BusesLayout& x)const override{return x.getMainOutputChannelSet()==AudioChannelSet::stereo()&&x.inputBuses.isEmpty();}
 const String getName()const override{return "Landing";}
 bool acceptsMidi()const override{return true;}bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 45;}
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{}
 const String getProgramName(int)override{return "Landing";}void changeProgramName(int,const String&)override{}
};
}

