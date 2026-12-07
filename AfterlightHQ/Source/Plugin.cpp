#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/Cell.h"
#include "DSP/PhraseMemory.h"
#include "DSP/MatchRms.h"
#include "DSP/StereoTrace.h"
#include "DSP/Linear.h"
#include "DSP/MatchedTone.h"
#include "DSP/Studio.h"
#include "DSP/InputIron.h"
#include "DSP/Detector.h"
using namespace juce;
#include "Bank.h"
enum Control {Reduction,Mid,Limit,Makeup,Tube,Mix,Link,Drive,Model,Treble,External,Response,Input,Bypass,Memory,Bias,Mood,Trace,Quality,Phrase,RangeGR,KeyHP,Iron,Matched,InputIron,TubeSplit,RateMode,PhraseContour,CoreLoad,Count};
static const char* ids[]={"reduction","mid","limiter","makeup","tube","mix","link","drive","model","treble","external","response","input","bypass","memory","bias","then","stereoTrace","hq4","phrase","rangeGR","keyHP","iron","matchedTone","inputIron","tubeSplit","rateMode","contour","coreLoad"};
static const char* titles[]={"Peak Reduction","Mid Presence","Limiter","MakeUp Gain","Tube","Mix","Link Mode","Drive","Model","Treble","External","Responsiveness","Input Gain","Bypass","Memory","Bias","Then","Stereo Trace","HQ 4x","Phrasing","Max Reduction","Key HPF","Iron","Match Tone","Input Iron","Tube Split","Lamp Rate","Contour","Core Load"};
static const StringArray models={"Flint","Grain","Prism","Patina","Slate","Ember","Velvet"};
static constexpr double ranges[]={96.,0.,1.,2.,3.,4.,6.,9.,12.,18.,24.};
static constexpr double cuts[]={0.,40.,60.,80.,100.,140.,180.,250.};
static const StringArray grOptions={"Off","0 dB","1 dB","2 dB","3 dB","4 dB","6 dB","9 dB","12 dB","18 dB","24 dB"};
static const StringArray ironOptions={"Off","Line","Steel","Rift"};
static const StringArray hpOptions={"Off","40 Hz","60 Hz","80 Hz","100 Hz","140 Hz","180 Hz","250 Hz"};
static const StringArray links={"Left","Right","Mono","Max Ch","Unlinked"};
static AudioProcessorValueTreeState::ParameterLayout layout(){
 AudioProcessorValueTreeState::ParameterLayout p;
 float defaults[]={.38f,0,0,.23,1,1,4,.5,4,1,0,.5,.5,0,.5,.5,1,1,1,0};
 for(int i=0;i<Count;i++){ParameterID id(ids[i],1);
 if(i==PhraseContour||i==CoreLoad)p.add(std::make_unique<AudioParameterBool>(id,titles[i],false));
 else if(i==RateMode)p.add(std::make_unique<AudioParameterChoice>(id,titles[i],StringArray{"HQ switch","8x","16x","Auto"},0));
 else if(i==TubeSplit)p.add(std::make_unique<AudioParameterChoice>(id,titles[i],StringArray{"Together","Split"},0));
 else if(i==Matched)p.add(std::make_unique<AudioParameterChoice>(id,titles[i],StringArray{"Legacy","Matched"},1));
 else if(i==Iron||i==InputIron)p.add(std::make_unique<AudioParameterChoice>(id,titles[i],ironOptions,0));
 else if(i==RangeGR||i==KeyHP)p.add(std::make_unique<AudioParameterChoice>(id,titles[i],i==RangeGR?grOptions:hpOptions,0));
 else if(i==Model||i==Link)p.add(std::make_unique<AudioParameterChoice>(id,titles[i],i==Model?models:links,int(defaults[i])));
 else if(i==Limit||i==Tube||i==Treble||i==External||i==Bypass||i==Mood||i==Trace||i==Quality||i==Phrase)p.add(std::make_unique<AudioParameterBool>(id,titles[i],defaults[i]>0));
 else p.add(std::make_unique<AudioParameterFloat>(id,titles[i],NormalisableRange<float>(0,1),defaults[i]));}return p;
}
class Effect final:public AudioProcessor {
public:
 AudioProcessorValueTreeState state{*this,nullptr,"Afterlight",layout()};
 std::array<std::atomic<float>*,Count> value{};
 std::array<std::atomic<float>,4> meters{};
 std::atomic<bool> processed{false};
 void loadPreset(int index){
  if(index<0||index>=int(std::size(recipes)))return;
  auto r=recipes[index];
  auto set=[&](int i,float x){auto* a=state.getParameter(ids[i]);a->beginChangeGesture();a->setValueNotifyingHost(x);a->endChangeGesture();};
  set(Model,r.model/6.f);set(Reduction,r.reduction);set(Mid,r.mid);set(Makeup,r.makeup);
  set(Drive,r.drive);set(Response,r.speed);set(Memory,r.memory);set(Bias,r.bias);
  set(Mix,r.mix);set(Limit,float(r.limit));set(Tube,1);set(Treble,1);set(Input,.5f);
  state.state.setProperty("preset",index,nullptr);
 }
 void selectBank(){
 auto& tree=state.state;
 bool armed=bool(tree.getProperty("bankArmed",false)),current=bool(tree.getProperty("bankB",false));
 for(int i=0;i<Count;i++){
 auto* par=state.getParameter(ids[i]);float now=par->getValue();String first=String(current?"bankB_":"bankA_")+ids[i],second=String(current?"bankA_":"bankB_")+ids[i];
 float prior=float(tree.getProperty(Identifier(second),now));tree.setProperty(Identifier(first),now,nullptr);
 if(armed){par->beginChangeGesture();par->setValueNotifyingHost(prior);par->endChangeGesture();}else tree.setProperty(Identifier(second),now,nullptr);
 }
 const auto own=current?"bPreset":"aPreset", other=current?"aPreset":"bPreset";
 int preset=tree.getProperty("preset",-1);
 tree.setProperty(own,preset,nullptr);
 if(armed)tree.setProperty("preset",tree.getProperty(other,-1),nullptr);
 else tree.setProperty(other,preset,nullptr);
 tree.setProperty("bankB",armed?!current:false,nullptr);tree.setProperty("bankArmed",true,nullptr);
 }
 PhraseMemory contour[2];std::atomic<bool> missingKey{false};std::atomic<unsigned> restoreSerial{0};
 QualityGate gate;std::atomic<int> qualityNow{4};InputIronStage front[2];StudioLamp lamps[2]; Phrasing shape[2];Detector detectors[2];
 SmoothedValue<double> ramps[Count];bool fresh=true;
 double shade[2]{},peakHold[2]{},grHold=0,light=0;
 MatchRms rms; unsigned nextTicket=0;
 StereoTrace stereoTrace;
 // Monitoring is momentary. It is never part of a project, preset or A/B bank.
 std::atomic<int> monitor{0};
 Align<StudioLamp::latency> removed[2],keyTap[2];
 SmoothedValue<double> audition[2],hpCoeff;
 double hpState[2]{};
 Cell cells[2];double ring[2][32]{},tail[2][2]{};int head=0;
 SmoothedValue<double,ValueSmoothingTypes::Linear> driveRamp;
 double driveTarget() const {return std::pow(10.,4*v(Drive)-2);}
 static double relativeMakeup(float position){
  constexpr double ratio=double(.00537f)/double(.001f);
  return std::pow(ratio,(100.*position-23.)/23.);
 }
 double fs=48000,powerCoeff=0;int rateIndex=1;const ToneFit* fit=&toneFits[1];
 Effect():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true).withInput("Sidechain",AudioChannelSet::stereo(),false)){for(int i=0;i<Count;i++)value[i]=state.getRawParameterValue(ids[i]);}
 float v(int i)const{return value[i]->load(std::memory_order_relaxed);}
 const String getName()const override{return "Afterlight Night HQ";}
 bool acceptsMidi()const override{return false;} bool producesMidi()const override{return false;} bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return .8;}
 int getNumPrograms()override{return 1;}int getCurrentProgram()override{return 0;}void setCurrentProgram(int)override{} const String getProgramName(int)override{return "Default";}void changeProgramName(int,const String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& b)const override{auto in=b.getMainInputChannelSet(),out=b.getMainOutputChannelSet();auto aux=b.getChannelSet(true,1);return in==out&&(in==AudioChannelSet::stereo()||in==AudioChannelSet::mono())&&(aux.isDisabled()||aux==AudioChannelSet::mono()||aux==AudioChannelSet::stereo());}
 void prepareToPlay(double hz,int)override{fs=hz;setLatencySamples(StudioLamp::latency);powerCoeff=-std::expm1(-1/(fs*.0018));int rates[]={44100,48000,88200,96000,192000};rateIndex=0;for(int i=1;i<5;i++)if(std::abs(fs-rates[i])<std::abs(fs-rates[rateIndex]))rateIndex=i;
 fit=&toneFits[1];
 for(const auto& f:toneFits)if(std::abs(hz-f.hz)<std::abs(hz-fit->hz))fit=&f;
 reset();}
 void releaseResources()override{}
 void reset()override{for(auto& c:cells)c={};for(auto& r:ring)std::fill_n(r,32,0.);for(auto& t:tail)std::fill_n(t,2,0.);head=0;
 monitor.store(0);
 for(int c=0;c<2;++c){
  removed[c]={};keyTap[c]={};hpState[c]=0;
  audition[c].reset(fs,.008);audition[c].setCurrentAndTargetValue(0.);
 }
 hpCoeff.reset(fs,.020);
 fresh=true;gate={};rms.reset();stereoTrace.prepare(fs);
 for(int c=0;c<2;c++){front[c]={};lamps[c].prepare(fs);shape[c].prepare(fs);contour[c].prepare(fs);detectors[c]={};shade[c]=peakHold[c]=0;}
 for(auto& m:meters)m.store(0);
 grHold=light=0;
 for(auto& r:ramps)r.reset(fs,.012);
 ramps[Mood].reset(fs,.09);ramps[Iron].reset(fs,.05);ramps[InputIron].reset(fs,.05);ramps[TubeSplit].reset(fs,.03);ramps[CoreLoad].reset(fs,.04);ramps[PhraseContour].reset(fs,.03);
 driveRamp.reset(fs,.1);driveRamp.setCurrentAndTargetValue(driveTarget());}
 AudioProcessorParameter* getBypassParameter()const override{return state.getParameter(ids[Bypass]);}
 void processBlock(AudioBuffer<float>& buf,MidiBuffer&)override{
 ScopedNoDenormals guard;auto main=getBusBuffer(buf,true,0);auto aux=getBusBuffer(buf,true,1);
 const int modelIndex=int(v(Model));
 
 const int ch=main.getNumChannels(),family=2*modelIndex+int(v(Limit)),link=int(v(Link));
 const auto* mem=calibration::memory+4*family;double tau=std::pow(10.,2*v(Response)-1);
 double rates[]={-std::expm1(-1/(fs*tau*mem[0])),-std::expm1(-1/(fs*tau*mem[1])),-std::expm1(-1/(fs*tau*mem[2])),mem[3]};
 auto set=[&](int k,double x){if(fresh)ramps[k].setCurrentAndTargetValue(x);else ramps[k].setTargetValue(x);};
 set(Input,std::pow(10.,2*v(Input)-1));set(Makeup,relativeMakeup(v(Makeup)));
 for(int k:{int(Mix),int(Reduction),int(Mid),int(Mood),int(Memory),int(Bias),int(Tube),int(Treble),int(Bypass)})set(k,v(k));
 const int hp=int(v(KeyHP)),range=int(v(RangeGR));
 set(RangeGR,ranges[range]);set(KeyHP,hp?1.:0.);
 const double coeff=-std::expm1(-2*MathConstants<double>::pi*cuts[hp?hp:1]/fs);
 if(fresh)hpCoeff.setCurrentAndTargetValue(coeff);else hpCoeff.setTargetValue(coeff);
 const bool offline=isNonRealtime();
 const int listen=(offline||v(Bypass)>.5f)?0:monitor.load(std::memory_order_relaxed);
 for(int c=0;c<2;++c){
    if(offline)audition[c].setCurrentAndTargetValue(0.);
    else audition[c].setTargetValue(listen==c+1?1.:0.);
 }
 constexpr double ironDrives[]={0.,1.,4.,12.};set(Iron,ironDrives[int(v(Iron))]);set(InputIron,ironDrives[int(v(InputIron))]);
 set(TubeSplit,v(TubeSplit));set(CoreLoad,v(CoreLoad));set(PhraseContour,v(PhraseContour));set(Matched,fs==48000.?0.:v(Matched));set(Phrase,v(Phrase));const int rateMode=int(v(RateMode));const bool highQuality=rateMode==3||v(Quality)>.5f;int requested=0;
 set(Trace,(ch==2&&link==3)?v(Trace):0.);
 if(fresh)driveRamp.setCurrentAndTargetValue(driveTarget());else driveRamp.setTargetValue(driveTarget());
 fresh=false;
 const bool measure=rms.begin(fs);
 const bool ext=v(External)>.5;
 const bool stereoSide=ext&&aux.getNumChannels()==2;
 missingKey.store(ext&&aux.getNumChannels()==0,std::memory_order_relaxed);
 auto* low=linearTaps+36*rateIndex;auto* high=low+18;
 const double toneCoeff=-std::expm1(-2*MathConstants<double>::pi*3500/fs);
 const double decay=std::exp(-1/(.14*fs)),fall=std::exp(-1/(.047*fs));
 for(int i=0;i<buf.getNumSamples();i++){double raw[2]{},key[2]{};
 const double split=ramps[TubeSplit].getNextValue(),matched=ramps[Matched].getNextValue();
 const double iron=ramps[Iron].getNextValue(),inputIron=ramps[InputIron].getNextValue();
 double program[2]{},reduced[2]{},deltas[2]{},senses[2]{};
 const double mood=ramps[Mood].getNextValue(),in=ramps[Input].getNextValue(),gain=ramps[Makeup].getNextValue();
 const double mix=ramps[Mix].getNextValue()*(1-ramps[Bypass].getNextValue()),pr=ramps[Reduction].getNextValue();
 const double mid=ramps[Mid].getNextValue()*(1-.22*mood),depth=ramps[Memory].getNextValue();
 const double memory=depth+(.35+.65*depth-depth)*mood;
 const double bias=std::lerp(ramps[Bias].getNextValue(),.36,.52*mood);
 const double tube=ramps[Tube].getNextValue(),air=ramps[Treble].getNextValue();
 const double drive=driveRamp.getNextValue()*(1-.14*mood);
 const double traceMix=ramps[Trace].getNextValue();
 const double preserve=ramps[Phrase].getNextValue();
 const double follow=ramps[PhraseContour].getNextValue(),loadMix=ramps[CoreLoad].getNextValue();
 auto phrased=[&](int channel,double signal,double loss){
   const double classic=shape[channel].tick(signal,loss,preserve);
   const double alt=contour[channel].tick(signal,loss);
   if(follow<=0.||preserve<=0.)return classic;
   return std::lerp(classic,std::lerp(loss,alt,preserve),follow);
 };
 const double cap=ramps[RangeGR].getNextValue(),hpMix=ramps[KeyHP].getNextValue(),hpK=hpCoeff.getNextValue();
 const double deltaMix=audition[0].getNextValue(),keyMix=audition[1].getNextValue();
 double frameGr=0,frameLight=0,linkedGR=0,sharedSense=0;
 peakHold[0]*=decay;peakHold[1]*=decay;
 for(int c=0;c<ch;c++){double x=main.getSample(c,i);raw[c]=std::isfinite(x)?std::clamp(x,-1000.,1000.):0.;
 const double frontOut=front[c].tick(raw[c]*in,inputIron,fs);
 program[c]=inputIron>0.?frontOut/in:raw[c];
 const double sample=ext && aux.getNumChannels()?aux.getSample(jmin(c,aux.getNumChannels()-1),i):program[c];
 key[c]=std::isfinite(sample)?sample:0.;
 hpState[c]+=hpK*(key[c]-hpState[c]);key[c]-=hpMix*hpState[c];
 peakHold[0]=jmax(peakHold[0],std::abs(raw[c]));}
 if(ch==1&&stereoSide){
  const double s=aux.getSample(1,i);key[1]=std::isfinite(s)?s:0.;
  hpState[1]+=hpK*(key[1]-hpState[1]);key[1]-=hpMix*hpState[1];
 }
 if((ch==2||stereoSide)&&link<4){
  double linked=key[0];
  if(link==1)linked=key[1];
  if(link==2)linked=.5*(key[0]+key[1]);
  if(link==3)linked=std::abs(key[0])>=std::abs(key[1])?key[0]:key[1];
  key[0]=key[1]=linked;
 }
 for(int c=0;c<ch;c++){
 double gr=linkedGR,sensed=sharedSense;
 if(!c || link==4){
 sensed=detectors[c].tick(key[c]*in,mid,fs,ch==2&&link==3);
 gr=cells[c].attenuate(sensed,powerCoeff,family,pr,rates,memory,fs);
 if(c==0){
  if(ch==2 && link==3){
   gr+=traceMix*stereoTrace.tick(key[0]*in,modelIndex,pr,memory,tau);
  } else if(traceMix>0.)gr+=traceMix*stereoTrace.depth*std::min(1.,pr*2.)*std::min(1.,memory*2.);
  else stereoTrace.recent=stereoTrace.average=stereoTrace.depth=0;
  gr=phrased(c,key[c]*in,gr);
  linkedGR=gr;sharedSense=sensed;
 }
 }
 if(c && link==4)gr=phrased(c,key[c]*in,gr);
 gr=cap<=0.?0.:std::min(cap,gr);
 frameGr=jmax(frameGr,gr);frameLight=jmax(frameLight,double(cells[link<4?0:c].glow));
 const double gainReduction=std::pow(10.,-gr/20.);
 deltas[c]=removed[c].next(program[c]*std::max(0.,1.-gainReduction)*mix);
 senses[c]=keyTap[c].next(.25*sensed);
 reduced[c]=program[c]*in*gainReduction;
 }
 requested=gate.choose(rateMode,tube>0.?drive*std::max(std::abs(reduced[0]),std::abs(reduced[1])):0.,fs);
 for(int c=0;c<ch;c++){
 const double delta=deltas[c],sense=senses[c];
 double x=lamps[c].tick(reduced[c],drive,bias,fs,tube,highQuality,iron,split,requested,loadMix);
 raw[c]=lamps[c].dry.next(raw[c]);
 const double delayed32=ring[c][head];
 ring[c][head]=x*gain;
 // Both recursive tails stay warm so a restored project or A/B can fade immediately.
 auto& rem=tail[c][1];rem=high[17]*rem+high[16]*ring[c][(head-16)&31];
 auto& r32=tail[c][0];r32=fit->bright[33]*r32+fit->bright[32]*delayed32;
 double wet=0.;
 if(matched<1.){
    double dark=0,bright=0;
    for(int t=0;t<16;t++){double z=ring[c][(head-t)&31];if(t<6)dark+=low[t]*z;bright+=high[t]*z;}
    bright+=rem;wet=std::lerp(dark,bright,air);
 }
 if(matched>0.){
    double dark=0.,bright=r32;
    if(air<1.)for(int t=0;t<32;++t)dark+=fit->dark[t]*ring[c][(head-t)&31];
    if(air>0.)for(int t=0;t<32;++t)bright+=fit->bright[t]*ring[c][(head-t)&31];
    wet=std::lerp(wet,std::lerp(dark,bright,air),matched);
 }
 shade[c]+=toneCoeff*(wet-shade[c]);
 wet+=std::lerp(.25,fit->shade,matched)*mood*(shade[c]-wet);
 if(measure)rms.push(raw[c],wet,mix);
 double y=std::lerp(raw[c],wet,mix);
 if(deltaMix>0.||keyMix>0.)y=y*(1.-deltaMix-keyMix)+deltaMix*delta+keyMix*sense;
 if(!std::isfinite(y))y=0;
 main.setSample(c,i,float(y));peakHold[1]=jmax(peakHold[1],std::abs(y));
 }
 if(measure)rms.frame();
 grHold=std::min(cap,jmax(frameGr,grHold*fall));light=frameLight;
 head=(head+1)&31;
 }
 if(ch==2 && link<4){shape[1]=shape[0];contour[1]=contour[0];cells[1]=cells[0];detectors[1]=detectors[0];}
 qualityNow.store(requested==2?16:requested==1?8:highQuality?4:2,std::memory_order_relaxed);
 processed.store(true,std::memory_order_relaxed);
 meters[0].store(float(peakHold[0]));meters[1].store(float(peakHold[1]));
 meters[2].store(float(grHold));meters[3].store(float(light));
 }
 bool hasEditor()const override{return true;}AudioProcessorEditor* createEditor()override;
 void getStateInformation(MemoryBlock& dest)override{auto tree=state.copyState();tree.setProperty("schema",2,nullptr);if(auto xml=tree.createXml())copyXmlToBinary(*xml,dest);}
 void setStateInformation(const void* data,int n)override{auto xml=getXmlFromBinary(data,n);if(xml&&xml->hasTagName("Afterlight")){auto t=ValueTree::fromXml(*xml);int schema=int(t["schema"]);if(schema==1||schema==2){
 if(schema==1){
  ValueTree q("PARAM");q.setProperty("id",ids[Trace],nullptr);q.setProperty("value",0.f,nullptr);t.addChild(q,-1,nullptr);
  for(auto name:{"bankA_stereoTrace","bankB_stereoTrace"})t.setProperty(name,0.f,nullptr);
 }
 for(int k:{int(RangeGR),int(KeyHP),int(Iron),int(Matched),int(InputIron),int(TubeSplit),int(RateMode),int(PhraseContour),int(CoreLoad)})if(!t.getChildWithProperty("id",ids[k]).isValid()){
  ValueTree param("PARAM");param.setProperty("id",ids[k],nullptr);param.setProperty("value",0.f,nullptr);t.addChild(param,-1,nullptr);
  for(auto prefix:{"bankA_","bankB_"})t.setProperty(String(prefix)+ids[k],0.f,nullptr);
 }
 monitor.store(0);rms.request.store(0);state.replaceState(t);++restoreSerial;}}}
};
#include "UI/Panel.h"
AudioProcessorEditor* Effect::createEditor(){return new Panel(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Effect();}
