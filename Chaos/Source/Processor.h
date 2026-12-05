#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include <atomic>
#include <array>
#include <cmath>
namespace chaos {
using namespace juce;
struct Processor final: AudioProcessor {
 enum Param{Seed,Mode,Inner,Shape,Length,Tone,Motion,Space,Output,Free,Then,Num};
 using Snap=std::array<float,Num>;
 std::array<RangedAudioParameter*,Num> p{};
 std::atomic<int> skin{3},lang{0},lastNote{60},octave{3};
 std::atomic<bool> animate{true},kill{false},clearKeys{false},lockTime{true};
 std::atomic<float> level{0};
 CriticalSection historyMutex;
 std::array<Snap,64> history{};
 int pos=0,total=1;
 Engine synth;
 double rate=48000;
 SmoothedValue<float> gain;
 std::array<bool,128> held{},deferred{};
 bool pedal=false;
 struct Key {int note;int state;};
 AbstractFifo queue{65};
 std::array<Key,65> input{};
 int preview=-1,remaining=0;
 Processor():AudioProcessor(BusesProperties().withOutput("Stereo",AudioChannelSet::stereo(),true)){
   auto param=[&](int i,RangedAudioParameter* ptr){p[i]=ptr;addParameter(ptr);};
   param(Seed,new AudioParameterInt(ParameterID("seed",1),"Seed",1,999999,394271));
   param(Mode,new AudioParameterChoice(ParameterID("engine",1),"Engine",StringArray{"Subtractive","Modal","Lattice","Absolute Chaos"},0));
   param(Inner,new AudioParameterChoice(ParameterID("source",1),"Source",StringArray{"Subtractive","Modal","Lattice","Random"},3));
   param(Shape,new AudioParameterChoice(ParameterID("envelope",1),"Envelope",StringArray{"One-shot","Sustain"},0));
   param(Length,new AudioParameterFloat(ParameterID("duration",1),"Duration",NormalisableRange<float>(.06f,12.f,.001f,.45f),1.2f));
   param(Tone,new AudioParameterFloat(ParameterID("tone",1),"Tone",0.f,1.f,.55f));
   param(Motion,new AudioParameterFloat(ParameterID("motion",1),"Motion",0.f,1.f,.38f));
   param(Space,new AudioParameterFloat(ParameterID("space",1),"Space",0.f,1.f,.42f));
   param(Output,new AudioParameterFloat(ParameterID("output",1),"Output",NormalisableRange<float>(-60.f,6.f,.1f),-6.f));
   param(Free,new AudioParameterBool(ParameterID("freeSound",1),"Free Sound",true));
   param(Then,new AudioParameterBool(ParameterID("then",1),"Then",true));
   history[0]=snapshot();
 }
 float val(int i)const{return p[i]->convertFrom0to1(p[i]->getValue());}
 int index(int i)const{return int(std::round(val(i)));}
 Snap snapshot() const {Snap s{};for(int i=0;i<Num;i++)s[i]=p[i]->getValue();return s;}
 void change(int i,float v){auto& a=*p[i];a.beginChangeGesture();a.setValueNotifyingHost(a.convertTo0to1(v));a.endChangeGesture();}
 void apply(const Snap& s,bool notify){
   for(int i=0;i<Num;i++)if(s[i]!=p[i]->getValue()){
     if(notify){p[i]->beginChangeGesture();p[i]->setValueNotifyingHost(s[i]);p[i]->endChangeGesture();}
     else {p[i]->setValueNotifyingHost(s[i]);}
   }
 }
 void mutate(){
   auto old=snapshot(),next=old;
   auto& r=Random::getSystemRandom();
   for(int i:{Tone,Motion,Space}){
     float d=.035f+r.nextFloat()*.079f;
     if(r.nextBool())d=-d;
     if(old[i]+d<0||old[i]+d>1)d=-d;
     next[i]=old[i]+d;
   }
   struct Parent {int seed,mode,inner,shape;float time,tone,motion,space;};
   static constexpr Parent presets[]={
   #include "Factory.inc"
   };
   if(!index(Free))for(auto& base:presets)if(base.seed==index(Seed)&&base.mode==index(Mode)&&base.shape==index(Shape)){
      const float centre[]={base.tone,base.motion,base.space};
      for(int i=Tone;i<=Space;i++)next[i]=jlimit(0.f,1.f,centre[i-Tone]+(r.nextFloat()-.5f)*.18f);
      break;
   }
   storeSound(old,next);
 }
 void generate(int specific=0){
   auto old=snapshot();auto next=old;
   int id=index(Seed),chosen=id;
   auto& rng=Random::getSystemRandom();
   if(specific>0)chosen=specific;
   else while(chosen==id)chosen=1+rng.nextInt(999999);
   next[Seed]=p[Seed]->convertTo0to1(float(chosen));
   if(!lockTime){
     Random timeRng(int64(chosen)*9719+33281);
     float u=timeRng.nextFloat();
     auto seconds=index(Shape)==0?.095f*std::pow(68.f,u):.35f*std::pow(24.f,u);
     next[Length]=p[Length]->convertTo0to1(seconds);
   }
   storeSound(old,next);
 }
 void storeSound(Snap old,Snap next){
   {const ScopedLock l(historyMutex);history[pos]=old;
    auto append=[&](const Snap& item){
      if(total==64){for(int i=1;i<64;i++)history[i-1]=history[i];--total;}
      pos=total++;history[pos]=item;
    };
    if(pos!=total-1)append(old);
    append(next);}
   apply(next,true);
 }
 bool recall(int delta){
   Snap s;
   {const ScopedLock l(historyMutex);if(pos+delta<0||pos+delta>=total)return false;
    history[pos]=snapshot();pos+=delta;s=history[pos];}
   s[Then]=p[Then]->getValue();apply(s,true);return true;
 }
 std::pair<int,int> cursor(){const ScopedLock l(historyMutex);return {pos,total};}
 Patch current()const{return {uint32_t(index(Seed)),index(Mode),index(Inner),index(Shape),val(Length),val(Tone),val(Motion),val(Space),index(Free)!=0};}
 void key(int n,int state){
   auto w=queue.write(1);if(w.blockSize1)input[size_t(w.startIndex1)]={n,state};else kill=true;
 }
 void silence(){synth.reset();held.fill(false);deferred.fill(false);pedal=false;preview=-1;remaining=0;level=0;}
 void reset() override{silence();}
 void prepareToPlay(double sr,int) override{
   rate=sr>0?sr:48000;synth.prepare(rate);silence();gain.reset(rate,.015);
   gain.setCurrentAndTargetValue(Decibels::decibelsToGain(val(Output),-60.f));
 }
 void releaseResources()override{silence();}
 void processBlock(AudioBuffer<float>& b,MidiBuffer& midi)override{
   ScopedNoDenormals nd;b.clear();
   if(b.getNumChannels()<2)return;
   if(kill.exchange(false)){silence();queue.finishedRead(queue.getNumReady());}
   auto patch=current();synth.setThen(index(Then)!=0);synth.controls(patch.tone,patch.motion,patch.space,patch.duration);
   gain.setTargetValue(Decibels::decibelsToGain(val(Output),-60.f));
   auto fire=[&](int n,float v){synth.noteOn(n,v,patch);lastNote.store(n,std::memory_order_relaxed);};
   auto endPreview=[&](){if(preview>=0)synth.noteOff(preview,true);preview=-1;remaining=0;};
   if(clearKeys.exchange(false))endPreview();
   {auto r=queue.read(queue.getNumReady());
    r.forEach([&](int i){auto k=input[size_t(i)];if(k.state>0){endPreview();if(k.state==2)synth.stopPreview();preview=k.note;synth.noteOn(preview,.83f,patch,true);lastNote=preview;
       remaining=k.state==2?int(rate*jlimit(.25f,3.0f,patch.duration)):0;}
       else if(preview==k.note)endPreview();});}
   float *l=b.getWritePointer(0),*rr=b.getWritePointer(1);int done=0;
   auto advance=[&](int end){while(done<end){
     auto count=end-done;if(remaining>0)count=jmin(count,remaining);
     synth.render(l+done,rr+done,count);done+=count;
     if(remaining>0 && (remaining-=count)==0)endPreview();
   }};
   for(auto meta:midi){
     advance(jlimit(done,b.getNumSamples(),meta.samplePosition));
     if(meta.numBytes<=0||meta.numBytes>3)continue;
     auto msg=meta.getMessage();int n=msg.getNoteNumber()&127;
     if(msg.isNoteOn()){held[n]=true;deferred[n]=false;fire(n,msg.getFloatVelocity());}
     else if(msg.isNoteOff()){held[n]=false;if(pedal)deferred[n]=true;else synth.noteOff(n);}
     else if(msg.isPitchWheel())synth.pitchBend((msg.getPitchWheelValue()-8192)/4096.f);
     else if(msg.isAllSoundOff())silence();
     else if(msg.isAllNotesOff()){synth.allNotesOff();held.fill(false);deferred.fill(false);preview=-1;remaining=0;}
     else if(msg.isController()&&msg.getControllerNumber()==64){
       pedal=msg.getControllerValue()>=64;
       if(!pedal)for(int i=0;i<128;i++)if(deferred[i]){deferred[i]=false;synth.noteOff(i);}
     }
   }
   advance(b.getNumSamples());midi.clear();
   float peak=0;
   for(int i=0;i<b.getNumSamples();i++){
     auto mul=gain.getNextValue();
     auto safe=[&](float x){x*=mul;if(!std::isfinite(x))return 0.f;
       float a=std::abs(x);return a<=.8f?x:std::copysign(.8f+.185f*std::tanh((a-.8f)/.185f),x);};
     l[i]=safe(l[i]);rr[i]=safe(rr[i]);peak=jmax(peak,std::abs(l[i]),std::abs(rr[i]));
   }
   level.store(peak,std::memory_order_relaxed);
 }
 bool isBusesLayoutSupported(const BusesLayout& x)const override{return x.getMainOutputChannelSet()==AudioChannelSet::stereo() && x.inputBuses.isEmpty();}
 void getStateInformation(MemoryBlock& b)override{
   MemoryOutputStream out(b,false);const ScopedLock l(historyMutex);
   out.writeInt(0x43485333);out.writeInt(total);out.writeInt(pos);out.writeInt(skin);out.writeInt(lang);out.writeInt((animate?1:0)|(lockTime?2:0));out.writeInt(octave);
   for(int i=0;i<total;i++)for(float v:i==pos?snapshot():history[i])out.writeFloat(v);
 }
 void setStateInformation(const void* ptr,int bytes)override{
   if(!ptr||bytes<28)return;
   MemoryInputStream in(ptr,size_t(bytes),false);int version=in.readInt();if(version!=0x43485331&&version!=0x43485332&&version!=0x43485333)return;int fields=version==0x43485331?9:version==0x43485332?10:Num;
   int count=in.readInt(),cur=in.readInt();if(count<1||count>64||cur<0||cur>=count||bytes!=28+count*4*fields)return;
   int look=in.readInt(),language=in.readInt(),anim=in.readInt(),oct=in.readInt();
   std::array<Snap,64> bank{};
   for(int i=0;i<count;i++)for(int j=0;j<fields;j++){auto& x=bank[i][j];x=in.readFloat();if(!std::isfinite(x)||x<0||x>1)return;}
   {const ScopedLock l(historyMutex);history=bank;pos=cur;total=count;}
   skin=3;lang=jlimit(0,1,language);animate=(anim&1)!=0;lockTime=(anim&2)!=0;octave=jlimit(0,6,oct);
   apply(bank[cur],false);
 }
 const String getName()const override{return "Chaos";}
 bool acceptsMidi()const override{return true;} bool producesMidi()const override{return false;}
 double getTailLengthSeconds()const override{return 14;}
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{} const String getProgramName(int)override{return "Chaos";}
 void changeProgramName(int,const String&)override{}
};
}
