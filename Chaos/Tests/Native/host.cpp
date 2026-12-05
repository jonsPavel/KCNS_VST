// A headless host. No audio device, no host scan, and no write to the module.
#define NOMINMAX
#include <windows.h>
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "pluginterfaces/vst/ivstmidicontrollers.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include "public.sdk/source/vst/hosting/eventlist.h"
#include "public.sdk/source/common/memorystream.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <memory>
#include <map>
#include <vector>
#include <string>
#include <stdexcept>
using namespace Steinberg;
using namespace Steinberg::Vst;
using Floats = std::vector<float>;
#define REQUIRE(c) do{if(!(c))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+" : "+#c);}while(false)
static int fails=0;
static void check(bool ok,const char* what){
  if(!ok){fprintf(stderr,"FAIL %s\n",what);++fails;}
}
long long ticks(){LARGE_INTEGER t; QueryPerformanceCounter(&t);return t.QuadPart;}
static double usPerTick;
static double peak(const Floats& x,int from=0,int to=-1){
  float p=0;
  if(to<0)to=(int)x.size()/2;
  for(int i=2*from;i<2*to;i++){REQUIRE(std::isfinite(x[i]));p=std::max(p,std::fabs(x[i]));}
  return p;
}
struct Params {
  int seed=871439, mode=0, source=0, hold=0;
  double length=.20;
  double gain=.70;
};
struct Host {
  PlugProvider pp;
  IPtr<IComponent> comp;
  IPtr<IEditController> ctrl;
  FUnknownPtr<IAudioProcessor> fx;
  std::map<std::u16string,ParamID> ids;
  int rate=0,n=0;
  float buf[2][512]{};
  float* ptr[2]{buf[0],buf[1]};
  AudioBusBuffers bus{};
  EventList events{64};
  ParameterChanges changes{12};
  ProcessData d{};
  Host(const VST3::Hosting::PluginFactory& f,const VST3::Hosting::ClassInfo& ci,bool list=false):pp(f,ci){
    REQUIRE(pp.initialize());
    comp=pp.getComponentPtr();ctrl=pp.getControllerPtr();
    REQUIRE(ctrl&&comp);
    fx=FUnknownPtr<IAudioProcessor>(comp.get());REQUIRE(fx);
    REQUIRE(comp->getBusCount(kAudio,kInput)==0);
    REQUIRE(comp->getBusCount(kAudio,kOutput)==1);
    REQUIRE(comp->getBusCount(kEvent,kInput)>=1);
    for(int i=0;i<ctrl->getParameterCount();i++){
      ParameterInfo p{};
      REQUIRE(ctrl->getParameterInfo(i,p)==kResultOk);
      std::u16string name(p.title);ids.emplace(name,p.id);
      if(list&&i<24)printf("parameter %d %s id %u steps %d default %.6g\n",i,std::string(name.begin(),name.end()).c_str(),p.id,p.stepCount,p.defaultNormalizedValue);
    }
    for(const char16_t* name:{u"Seed",u"Engine",u"Source",u"Envelope",u"Duration",u"Tone",u"Motion",u"Space",u"Output"}) REQUIRE(ids.count(name)>0);
    SpeakerArrangement stereo=SpeakerArr::kStereo;
    REQUIRE(fx->setBusArrangements(nullptr,0,&stereo,1)==kResultOk);
    REQUIRE(comp->activateBus(kAudio,kOutput,0,true)==kResultOk);
    REQUIRE(comp->activateBus(kEvent,kInput,0,true)==kResultOk);
    bus.numChannels=2;bus.channelBuffers32=ptr;
    d.processMode=kRealtime;d.symbolicSampleSize=kSample32;
    d.numInputs=0;d.numOutputs=1;d.outputs=&bus;d.inputEvents=&events;
  }
  void start(int sampleRate,int frames){
    REQUIRE(!rate&&frames>0&&frames<=512);
    ProcessSetup setup{kRealtime,kSample32,frames,double(sampleRate)};
    REQUIRE(fx->setupProcessing(setup)==kResultOk);
    REQUIRE(comp->setActive(true)==kResultOk);
    REQUIRE(fx->setProcessing(true)==kResultOk);
    n=frames;rate=sampleRate;
  }
  void stop(){
    REQUIRE(rate);
    REQUIRE(fx->setProcessing(false)==kResultOk);
    REQUIRE(comp->setActive(false)==kResultOk);
    n=rate=0;
  }
  ~Host(){if(rate){fx->setProcessing(false);comp->setActive(false);}}
  void load(MemoryStream& s){
    REQUIRE(!rate);
    REQUIRE(s.seek(0,IBStream::kIBSeekSet,nullptr)==kResultOk);
    REQUIRE(comp->setState(&s)==kResultOk);
    REQUIRE(s.seek(0,IBStream::kIBSeekSet,nullptr)==kResultOk);
    REQUIRE(ctrl->setComponentState(&s)==kResultOk);
  }
  void save(MemoryStream& s){
    REQUIRE(!rate);
    REQUIRE(comp->getState(&s)==kResultOk);
    REQUIRE(s.getSize()>0);
  }
  void set(const char16_t* name,double norm){
    int32 i=0; auto q=changes.addParameterData(ids.at(name),i);
    REQUIRE(q&&q->addPoint(0,norm,i)==kResultOk);
  }
  void patch(const Params& p){
    set(u"Seed",double(p.seed-1)/999998.0);set(u"Engine",p.mode/3.0);set(u"Source",p.source/3.0);
    set(u"Envelope",p.hold);set(u"Duration",p.length);set(u"Tone",.56);
    set(u"Motion",.39);set(u"Space",.32);set(u"Output",p.gain);
  }
  void note(bool on,int offset,int pitch,float velocity=.76f){
    Event e{};e.busIndex=0;e.sampleOffset=offset;
    if(on){
      e.type=Event::kNoteOnEvent;e.noteOn.channel=0;e.noteOn.pitch=(int16)pitch;
      e.noteOn.velocity=velocity;e.noteOn.noteId=pitch;
    }else{
      e.type=Event::kNoteOffEvent;e.noteOff.channel=0;e.noteOff.pitch=(int16)pitch;
      e.noteOff.velocity=.5f;e.noteOff.noteId=pitch;
    }
    REQUIRE(events.addEvent(e)==kResultOk);
  }
  void cc(CtrlNumber number,double value,int at=0){
    FUnknownPtr<IMidiMapping> mm(ctrl.get());REQUIRE(mm);
    ParamID id{}; REQUIRE(mm->getMidiControllerAssignment(0,0,number,id)==kResultTrue);
    int32 k=0;auto q=changes.addParameterData(id,k);
    REQUIRE(q&&q->addPoint(at,value,k)==kResultOk);
  }
  Floats controllers(int test){
    Params p;p.hold=1;p.mode=0;
    start(48000,128);prime(&p);
    constexpr int blocks=960;
    Floats result(blocks*n*2);
    for(int i=0;i<blocks;i++){
      if(i==0)note(true,37,55);
      if(i==2&&(test==1||test==2))cc(kCtrlSustainOnOff,1.0);
      if(i==4&&(test==1||test==2))note(false,5,55);
      if(i==8&&test==2)note(true,10,55);
      if(i==11&&test==2)note(false,96,55);
      if(i==320&&(test==1||test==2))cc(kCtrlSustainOnOff,0.0);
      if(i==111&&test==3)cc(kPitchBend,.891);
      if(i==320&&test==3)cc(kPitchBend,.5);
      if(i==200&&test==4)cc(kCtrlAllSoundsOff,1.,17);
      if(i==200&&test==5)cc(kCtrlAllNotesOff,1.,17);
      block(n);
      for(int j=0;j<n;j++)for(int c=0;c<2;c++)result[2*(i*n+j)+c]=ptr[c][j];
    }
    stop();peak(result);return result;
  }
  double block(int len){
    d.numSamples=len;
    bus.silenceFlags=0;
    d.inputParameterChanges=changes.getParameterCount()?&changes:nullptr;
    std::fill_n(ptr[0],len,0.f);std::fill_n(ptr[1],len,0.f);
    auto t=ticks();auto rc=fx->process(d);auto end=ticks();
    REQUIRE(rc==kResultOk);changes.clearQueue();events.clear();
    return (end-t)*usPerTick;
  }
  void prime(const Params* p){
    if(p)patch(*p);
    for(int k=0;k<rate/10;k+=n)block(n);
  }
  Floats render(const Params* p,int sampleRate,int frames,int off,int pitch=60,int startAt=37,double secs=1.25){
    start(sampleRate,frames);
    prime(p);
    const int total=int(sampleRate*secs);
    Floats out(2*total);
    for(int i=0;i<total;i+=n){
      int size=std::min(n,total-i);
      if(startAt>=i&&startAt<i+size)note(true,startAt-i,pitch);
      if(off>=i&&off<i+size)note(false,off-i,pitch);
      block(size);
      for(int j=0;j<size;j++)for(int c=0;c<2;c++)out[(i+j)*2+c]=ptr[c][j];
    }
    stop();peak(out);
    return out;
  }
};
// Time the first block of a new chord while the previous voices are still active.
// This exercises the allocator for voices (including stealing), parameter changes
// and the note-on path that steady-state measurements deliberately exclude.
static void attacks(Host& h){
  FILE* f=fopen("attacks.csv","w");REQUIRE(f);
  fprintf(f,"sample_rate,frames,mode,notes,blocks,p50_us,p99_us,max_us,late,p99_budget_pct,peak,ceiling_hits\n");
  for(int rate:{48000,96000})for(int mode:{0,1,2,3})for(int count:{1,16,32}){
    constexpr int frames=64;
    constexpr int cycles=200;
    Params p;p.mode=mode;p.hold=1;p.source=3;p.gain=1;
    h.start(rate,frames);h.prime(&p);
    std::vector<double> times(cycles);
    double signal=0,limit=frames*1.e6/rate;
    int late=0,hits=0;
    for(int i=0;i<cycles;i++){
      h.set(u"Seed",(i&1)?1.:0.);
      h.set(u"Duration",(i>>1)&1);
      h.set(u"Tone",(i>>2)&1);
      h.set(u"Motion",(i>>3)&1);
      h.set(u"Space",(i>>4)&1);
      const int first=(i&1)?128-count:0;
      for(int k=0;k<count;k++)h.note(true,0,first+k,1.f);
      times[i]=h.block(frames);
      late+=times[i]>limit;
      for(int c=0;c<2;c++)for(int j=0;j<frames;j++){
        float v=std::fabs(h.ptr[c][j]);REQUIRE(std::isfinite(v)&&v<=.985001f);
        signal=std::max(signal,double(v));hits+=v>=.984999f;
      }
      for(int k=0;k<count;k++)h.note(false,frames-1,first+k);
      h.block(frames);
    }
    h.cc(kCtrlAllSoundsOff,1.);
    h.block(frames);h.block(frames);
    for(int c=0;c<2;c++)for(int j=0;j<frames;j++)REQUIRE(h.ptr[c][j]==0.f);
    h.stop();
    check(signal>1e-5,"stress silent");
    std::sort(times.begin(),times.end());
    fprintf(f,"%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%d,%.5f,%.6g,%d\n",rate,frames,mode,count,cycles,times[99],times[197],times.back(),late,times[197]*100/limit,signal,hits);
    fflush(f);
  }
  fclose(f);
}
static void performance(Host& h,FILE* f,int rate,int frames,int m,int voices){
  Params p;p.hold=1;p.mode=m;p.source=1;p.length=.65;
  h.start(rate,frames);h.prime(&p);
  for(int v=0;v<voices;v++)h.note(true,0,45+v);
  for(int i=0;i<32;i++)h.block(frames);
  constexpr int count=1000;
  std::vector<double> data(count);
  int late=0;double signal=0;double limit=frames*1.e6/rate;
  for(int i=0;i<count;i++){
    data[i]=h.block(frames);
    late+=data[i]>limit;
    for(int c=0;c<2;c++)for(int j=0;j<frames;j++){
      float x=h.ptr[c][j];REQUIRE(std::isfinite(x));signal=std::max(signal,std::abs(double(x)));
    }
  }
  for(int v=0;v<voices;v++)h.note(false,0,45+v);
  h.block(frames);h.stop();
  check(signal>1e-5,"sustained voices silent");
  std::sort(data.begin(),data.end());
  fprintf(f,"%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%d,%.5f,%.6g\n",rate,frames,m,voices,count,data[499],data[989],data[998],data.back(),late,data[989]*100/limit,signal);
  fflush(f);
}
int main(int argc,char**argv)try {
  REQUIRE(argc>=2);
  REQUIRE(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
  LARGE_INTEGER hz; QueryPerformanceFrequency(&hz);usPerTick=1e6/hz.QuadPart;
  HostApplication app;PluginContextFactory::instance().setPluginContext(&app);
  std::string err;auto module=VST3::Hosting::Module::create(argv[1],err);
  if(!module){fprintf(stderr,"%s\n",err.c_str());return 1;}
  auto factory=module->getFactory();
  for(auto& ci:factory.classInfos()){
    if(ci.category()!=kVstAudioEffectClass)continue;
    printf("Using %s\n",ci.name().c_str());
    Host h(factory,ci,true);
    printf("QPC hz=%lld\n",hz.QuadPart);
    FILE* f=fopen("checks.csv","w");REQUIRE(f);
    fprintf(f,"mode,source,shape,peak,pre_event_peak,first_nonzero,repeat_equal,seed_diff,pitch_diff,short_vs_held_equal,short_tail_peak,held_tail_peak,offset_equal,state_equal,block127_equal,state_bytes\n");
    const int fs=48000;
    for(int i=0;i<7;i++)for(int shape:{0,1}){
      Params p;p.mode=std::min(3,i);p.source=i<3?0:i-3;p.hold=shape;
      auto a=h.render(&p,fs,128,121);
      MemoryStream state;h.save(state);
      auto held=h.render(&p,fs,128,-1);
      auto other=p;other.seed=251127;
      auto b=h.render(&other,fs,128,121);
      auto repeat=h.render(&p,fs,128,121);
      auto pitch=h.render(&p,fs,128,121,72);
      auto var=h.render(&p,fs,127,121);
      auto shifted=h.render(&p,fs,128,84,60,0);
      Host fresh(factory,ci);fresh.load(state);
      auto restored=fresh.render(nullptr,fs,128,121);
      int onset=0;while(onset<int(a.size()/2)&&a[2*onset]==0&&a[2*onset+1]==0)onset++;
      bool offset=std::equal(a.begin()+74,a.end(),shifted.begin());
      double v=peak(a),before=peak(a,0,37),tail=peak(a,fs),heldTail=peak(held,fs);
      fprintf(f,"%d,%d,%d,%.9g,%.9g,%d,%d,%d,%d,%d,%.9g,%.9g,%d,%d,%d,%lld\n",p.mode,p.source,p.hold,v,before,onset,a==repeat,a!=b,a!=pitch,a==held,tail,heldTail,offset,a==restored,a==var,(long long)state.getSize());fflush(f);
      fprintf(stderr,"mode %d source %d shape %d peak %.5f onset %d tail %.4g held %.4g\n",p.mode,p.source,p.hold,v,onset,tail,heldTail);
      check(v>1e-5,"no audible output");check(before==0,"audio before note");
      check(a==repeat,"repeat differs");check(a!=b,"seed insensitive");check(a!=pitch,"pitch insensitive");
      check((a==held)==!shape,"note off behaviour");
      check(tail<1e-4&&((heldTail>1e-5)==bool(shape)),"end of shot / sustained behaviour");
      check(offset,"note offset mismatch");check(a==restored,"state recall mismatch");
      check(a==var,"block-size mismatch");
    }
    fclose(f);
    {
      auto normal=h.controllers(0);
      f=fopen("controllers.csv","w");REQUIRE(f);
      fprintf(f,"controller_test,early_peak,sustain_window_peak,end_peak,first_difference,pass\n");
      const char* labels[]={"none","CC64_hold","CC64_retrigger","pitch_bend","CC120","CC123"};
      for(int i=1;i<=5;i++){
        auto test=h.controllers(i);
        auto early=peak(test,5000,11000),window=peak(test,30000,36000),end=peak(test,100000);
        int diff=int(std::mismatch(test.begin(),test.end(),normal.begin()).first-test.begin())/2;
        bool pass=early>1.e-5;
        if(i<=2)pass&=window>1.e-5&&end<1.e-5;
        if(i==3)pass&=diff>=111*128&&diff<150*128;
        if(i==4)pass&=peak(test,200*128+17)<1.e-5;
        if(i==5)pass&=end<1.e-5;
        check(pass,labels[i]);fprintf(f,"%s,%.9g,%.9g,%.9g,%d,%d\n",labels[i],early,window,end,diff,pass);
      }
      fclose(f);
    }
    if(argc<3||std::string(argv[2])!="quick"){
      attacks(h);
      f=fopen("timings.csv","w");REQUIRE(f);
      fprintf(f,"sample_rate,frames,mode,voices,blocks,p50_us,p99_us,p999_us,max_us,late,p99_budget_pct,peak\n");
      for(int rate:{44100,48000,96000})for(int frames:{64,128})for(int mode:{0,1,2,3})for(int voices:{1,8,16})
          performance(h,f,rate,frames,mode,voices);
      fclose(f);
    }
    printf("Failures: %d\n",fails);return fails?2:0;
  }
  throw std::runtime_error("no instrument class");
}catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
