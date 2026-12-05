#define NOMINMAX
#include <windows.h>
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include "public.sdk/source/vst/hosting/parameterchanges.h"
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <random>
#include <vector>
#include <stdexcept>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define OK(x) do {if(!(x))throw std::runtime_error(#x);}while(false)
long long now(){LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart;}
int main(int argc,char**argv) try {
 OK(argc==5);
 int rate=atoi(argv[2]),scenario=atoi(argv[3]),mode=atoi(argv[4]);
 OK(rate>0 && scenario>=0 && scenario<=12 && mode>=0 && mode<=2);
 OK(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
 HostApplication app;
 PluginContextFactory::instance().setPluginContext(&app);
 std::string error;
 auto mod=VST3::Hosting::Module::create(argv[1],error);
 if(!mod)throw std::runtime_error(error);
 const auto& factory=mod->getFactory();
 for(auto& info:factory.classInfos()){
  if(info.category()!=kVstAudioEffectClass)continue;
  PlugProvider provider(factory,info);
  OK(provider.initialize());
  auto comp=provider.getComponentPtr();
  auto ctrl=provider.getControllerPtr();
  OK(comp && ctrl);
  FUnknownPtr<IAudioProcessor> proc(comp.get());
  OK(proc);
  ParamID pid=0;bool found=false;
  for(int i=0;i<ctrl->getParameterCount();i++){
   ParameterInfo p{};
   OK(ctrl->getParameterInfo(i,p)==kResultOk);
   if(std::u16string(p.title)==u"Implementation"){pid=p.id;found=true;break;}
  }
  OK(found);

  SpeakerArrangement stereo=SpeakerArr::kStereo;
  OK(proc->setBusArrangements(&stereo,1,&stereo,1)==kResultOk);
  OK(comp->activateBus(kAudio,kInput,0,true)==kResultOk);
  OK(comp->activateBus(kAudio,kOutput,0,true)==kResultOk);
  ProcessSetup setup{kRealtime,kSample32,512,double(rate)};
  OK(proc->setupProcessing(setup)==kResultOk);
  auto active=[&](bool on){
    if(on){OK(comp->setActive(true)==kResultOk);OK(proc->setProcessing(true)==kResultOk);}
    else{OK(proc->setProcessing(false)==kResultOk);OK(comp->setActive(false)==kResultOk);}
  };
  active(true);
  bool timed=(scenario>=7 && scenario<=8)||scenario==10;
  bool varied=scenario==1 || scenario==2 || scenario==3 || scenario==9;
  bool inplace=scenario==2||scenario==3;
  bool automate=scenario==3||scenario==8;
  bool diag=scenario==5||scenario==6;
  constexpr int warm=1000,nt=100000;
  int total=timed?(warm+nt)*64:scenario==4?40*rate:diag?rate*2:262144;
  std::vector<float> src(2*65536),out(1024);
  std::mt19937 rng(4242);
  for(float& v:src)v=float(int(rng()%20001)-10000)*0.00005f;
  std::vector<double> times;times.reserve(nt);
  std::vector<float> capture;
  if(!timed && !diag && scenario!=4)capture.resize(2*total);
  float left[512],right[512];
  float* ins[]={left,right}; float* outs[]={inplace?left:out.data(),inplace?right:out.data()+512};
  AudioBusBuffers in{},dest{};
  in.numChannels=dest.numChannels=2;
  in.channelBuffers32=ins;dest.channelBuffers32=outs;
  ProcessData d{};
  d.processMode=kRealtime;d.symbolicSampleSize=kSample32;
  d.numInputs=1;d.numOutputs=1;d.inputs=&in;d.outputs=&dest;
  LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);
  int late=0,bad=0,otherbad=0,after=0,peakIndex=-1,last120=-1,lastnz=-1,flushes=0;
  double peak=0,maxAfterTail=0,power=0;
  int sizes[]={1,31,127,512,3,2,7,8,15,17,63,64,65,129,255,511};
  auto tail=proc->getTailSamples();
  ParameterChanges changes(1);int32 index=0;
  int blocks=0;
  for(int pos=0;pos<total;){
    int len=varied?sizes[blocks%16]:timed?64:256;
    int n=std::min(len,total-pos);
    if(scenario==9 && blocks%16==0){
        changes.clearQueue();auto q=changes.addParameterData(pid,index);
        OK(q&&q->addPoint(0,((blocks/16+1)%3)*.5,index)==kResultOk);
        ProcessData empty{};empty.processMode=kRealtime;empty.symbolicSampleSize=kSample32;
        empty.inputParameterChanges=&changes;
        OK(proc->process(empty)==kResultOk);flushes++;
    }
    d.inputParameterChanges=nullptr;
    if(scenario!=9 && (blocks==0||automate)){
       changes.clearQueue();auto q=changes.addParameterData(pid,index);OK(q);
       int points=automate?std::min(n,15):1;
       for(int j=0;j<points;j++){
          int offset=points==1?0:j*(n-1)/(points-1);
          int value=automate?(blocks+j*2)%3:mode;
          OK(q->addPoint(offset,value*.5,index)==kResultOk);
       }
       d.inputParameterChanges=&changes;
    }
    for(int i=0;i<n;i++){
        left[i]=src[(pos+i)%65536];right[i]=src[65536+(pos+i)%65536];
        if(scenario==4 || diag)left[i]=right[i]=0;
    }
    if(pos==0){
        if(scenario==4)left[0]=1;
        if(diag)left[0]=scenario==5?std::numeric_limits<float>::quiet_NaN():std::numeric_limits<float>::infinity();
    }
    d.numSamples=n;dest.silenceFlags=0;
    in.silenceFlags=(scenario==4 && pos>0)?3:0;
    if(scenario==11 || scenario==12){
        if(pos==0){left[0]=0;right[0]=0;}
        if(pos==0 && scenario==11){left[0]=std::numeric_limits<float>::quiet_NaN();right[0]=std::numeric_limits<float>::infinity();}
    }
    auto t0=now();
    if(scenario==10||scenario==11){
        for(int channel=0;channel<2;channel++)
            for(int i=0;i<n;i++)if(!std::isfinite(ins[channel][i]))ins[channel][i]=0;
    }
    auto rc=proc->process(d);auto t1=now();OK(rc==kResultOk);
    if(timed && blocks>=warm){
        double us=(t1-t0)*1e6/hz.QuadPart;
        times.push_back(us);late+=us>n*1e6/rate;
    }
    for(int i=0;i<n;i++){
        float a=outs[0][i],b=outs[1][i];
        if(!std::isfinite(a))bad++;
        if(!std::isfinite(b))otherbad++;
        if(!capture.empty()){capture[pos+i]=a;capture[total+pos+i]=b;}
        if(std::isfinite(a)){
          double x=std::fabs(a);power+=x*x;
          if(x>peak){peak=x;peakIndex=pos+i;}
          if(x>=1.e-6)last120=pos+i;
          if(x>0)lastnz=pos+i;
          if(pos+i>=tail)maxAfterTail=std::max(maxAfterTail,x);
        }
    }
    pos+=n;blocks++;
  }
  active(false);
  if(diag){
    OK(proc->setupProcessing(setup)==kResultOk);active(true);
    d.inputParameterChanges=nullptr;d.numSamples=256;in.silenceFlags=dest.silenceFlags=0;
    std::fill_n(left,256,0.f);std::fill_n(right,256,0.f);left[0]=1;
    OK(proc->process(d)==kResultOk);
    for(int i=0;i<256;i++)after+=!std::isfinite(outs[0][i]);
    active(false);
  }
  if(!capture.empty()){
    FILE* f=fopen("signal.bin","wb");OK(f);
    OK(fwrite(capture.data(),sizeof(float),capture.size(),f)==capture.size());fclose(f);
  }
  if(!diag)OK(!bad&&!otherbad&&power>0);
  if(timed)OK(times.size()==nt);
  std::sort(times.begin(),times.end());
  printf("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%u,%.12g,%.6f,%.6f,%.6f,%.6f,%d\n",
    rate,scenario,mode,blocks,flushes,bad,otherbad,after,peakIndex,last120,lastnz,tail,maxAfterTail,
    timed?times[49999]:0,timed?times[98999]:0,timed?times[99899]:0,timed?times.back():0,late);
  return 0;
 }
 throw std::runtime_error("No audio class");
} catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
