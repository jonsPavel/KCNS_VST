#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include <cstdio>
#include <cmath>
#include <stdexcept>
#include <vector>
#include <memory>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define OK(x) do {if(!(x))throw std::runtime_error(#x);}while(false)
struct Mark {const char* stage; SIZE_T priv,ws; long long qpc;};
Mark marks[16]{};
int used=0;
void snap(const char* stage){
 LARGE_INTEGER t; QueryPerformanceCounter(&t);
 PROCESS_MEMORY_COUNTERS_EX info{};
 OK(GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&info),sizeof(info)));
 marks[used++]={stage,info.PrivateUsage,info.WorkingSetSize,t.QuadPart};
}
int main(int argc,char**argv) try{
 OK(argc==3); const int count=atoi(argv[2]); OK(count>0&&count<=64);
 OK(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
 HostApplication app; PluginContextFactory::instance().setPluginContext(&app);
 std::vector<std::unique_ptr<PlugProvider>> providers;providers.reserve(64);
 std::vector<FUnknownPtr<IAudioProcessor>> procs;procs.reserve(64);
 LARGE_INTEGER freq; QueryPerformanceFrequency(&freq);
 constexpr int n=128;
 float a[n]{},b[n]{},c[n]{},d[n]{}; a[0]=.15f;b[0]=-.23f;
 float* x[2]={a,b}; float* y[2]={c,d};
 AudioBusBuffers in{},out{}; in.numChannels=out.numChannels=2;
 in.channelBuffers32=x;out.channelBuffers32=y;
 ProcessData block{}; block.numInputs=block.numOutputs=1;block.inputs=&in;block.outputs=&out;
 block.processMode=kRealtime;block.symbolicSampleSize=kSample32;block.numSamples=n;
 std::string error;
 double power=0;
 snap("warmup");used=0;
 snap("base");
 {
 auto m=VST3::Hosting::Module::create(argv[1],error);if(!m)throw std::runtime_error(error);
 const auto& factory=m->getFactory();auto infos=factory.classInfos();
 snap("load_scan");
 for(auto &info:infos)if(info.category()==kVstAudioEffectClass){
    for(int i=0;i<count;i++){
        auto p=std::make_unique<PlugProvider>(factory,info);
        OK(p->initialize());auto comp=p->getComponentPtr();
        OK(comp&&p->getControllerPtr());
        procs.emplace_back(comp.get());OK(procs.back());
        providers.emplace_back(std::move(p));
    }
    break;
 }
 OK(int(providers.size())==count);
 snap("initialized");
 for(int i=0;i<count;i++){
    auto comp=providers[i]->getComponentPtr();auto& proc=procs[i];
    SpeakerArrangement stereo=SpeakerArr::kStereo;
    OK(proc->setBusArrangements(&stereo,1,&stereo,1)==kResultOk);
    OK(comp->activateBus(kAudio,kInput,0,true)==kResultOk);
    OK(comp->activateBus(kAudio,kOutput,0,true)==kResultOk);
    ProcessSetup setup{kRealtime,kSample32,n,48000.};
    OK(proc->setupProcessing(setup)==kResultOk);OK(comp->setActive(true)==kResultOk);
    OK(proc->setProcessing(true)==kResultOk);
 }
 snap("active");
 for(int j=0;j<256;j++)for(auto& proc:procs){
   in.silenceFlags=out.silenceFlags=0; OK(proc->process(block)==kResultOk);
   power+=c[39]*c[39]+d[39]*d[39];
 }
 OK(std::isfinite(power)&&power>0);
 snap("processed");
 for(int i=0;i<count;i++){
    OK(procs[i]->setProcessing(false)==kResultOk);
    OK(providers[i]->getComponentPtr()->setActive(false)==kResultOk);
 }
 procs.clear();providers.clear();snap("released");
 }
 snap("unloaded");
 for(int i=0;i<used;i++){
   auto& a=marks[i];printf("%s,%llu,%llu,%.6f,%.12g\n",a.stage,(unsigned long long)a.priv,(unsigned long long)a.ws,(a.qpc-marks[i?i-1:0].qpc)*1000.0/freq.QuadPart,power/count);
 }
 return 0;
}catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
