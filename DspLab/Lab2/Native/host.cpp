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
 int rate=atoi(argv[2]),n=atoi(argv[3]),mode=atoi(argv[4]);
 OK(rate>0 && n>0 && n<=512 && mode>=0 && mode<=2);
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
  ParameterChanges changes(1);
  int32 index=0;
  auto q=changes.addParameterData(pid,index);
  OK(q && q->addPoint(0,mode/2.0,index)==kResultOk);
  SpeakerArrangement stereo=SpeakerArr::kStereo;
  OK(proc->setBusArrangements(&stereo,1,&stereo,1)==kResultOk);
  OK(comp->activateBus(kAudio,kInput,0,true)==kResultOk);
  OK(comp->activateBus(kAudio,kOutput,0,true)==kResultOk);
  ProcessSetup setup{kRealtime,kSample32,n,double(rate)};
  OK(proc->setupProcessing(setup)==kResultOk);
  OK(comp->setActive(true)==kResultOk);
  OK(proc->setProcessing(true)==kResultOk);
  constexpr int warm=256,N=4000;
  std::vector<float> src(65536*2),out((warm+N)*2*n);
  std::mt19937 rng(4242);
  for(float& v:src)v=float(int(rng()%20001)-10000)*0.00005f;
  std::vector<double> times(N);
  float* inptr[2];float* outptr[2];
  AudioBusBuffers in{},dest{};
  in.numChannels=dest.numChannels=2;
  in.channelBuffers32=inptr;dest.channelBuffers32=outptr;
  ProcessData d{};
  d.processMode=kRealtime;d.symbolicSampleSize=kSample32;d.numSamples=n;
  d.numInputs=1;d.numOutputs=1;d.inputs=&in;d.outputs=&dest;
  LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);
  int late=0;
  for(int i=0;i<warm+N;++i){
   int offset=i*n%65536;
   inptr[0]=src.data()+offset;inptr[1]=src.data()+65536+offset;
   outptr[0]=out.data()+2*n*i;outptr[1]=outptr[0]+n;
   dest.silenceFlags=in.silenceFlags=0;
   d.inputParameterChanges=i==0?&changes:nullptr;
   auto start=now();
   auto rc=proc->process(d);
   auto end=now();
   OK(rc==kResultOk);
   if(i>=warm){auto us=(end-start)*1e6/hz.QuadPart;times[i-warm]=us;late+=us>n*1e6/rate;}
  }
  auto latency=proc->getLatencySamples();
  OK(proc->setProcessing(false)==kResultOk);
  OK(comp->setActive(false)==kResultOk);
  double power=0;
  for(float v:out){OK(std::isfinite(v));power+=double(v)*v;}
  OK(power>0);
  auto file=fopen("output.f32","wb");OK(file);
  OK(fwrite(out.data(),sizeof(float),out.size(),file)==out.size());fclose(file);
  std::sort(times.begin(),times.end());
  printf("%d,%d,%d,%d,%.4f,%.4f,%.4f,%d,%u,%.9f\n",rate,n,mode,N,times[N/2-1],times[N*99/100-1],times.back(),late,latency,sqrt(power/out.size()));
  return 0;
 }
 throw std::runtime_error("No audio class");
} catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
