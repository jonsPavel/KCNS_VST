#include "driver.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivsteditcontroller.h"
#include "public.sdk/source/vst/hosting/plugprovider.h"
#include "public.sdk/source/vst/hosting/hostclasses.h"
#include <atomic>
#include <algorithm>
#include <memory>
#include <vector>
#include <cmath>
using namespace Steinberg;
using namespace Steinberg::Vst;
#define CHECK(x) if(!(x))throw std::runtime_error(#x)
struct Instance{
 PlugProvider provider; IPtr<IComponent> comp; FUnknownPtr<IAudioProcessor> dsp;
 Instance(const VST3::Hosting::PluginFactory& f,const VST3::Hosting::ClassInfo& ci,int n,double rate):provider(f,ci){
   CHECK(provider.initialize());comp=provider.getComponentPtr();CHECK(comp);
   dsp=FUnknownPtr<IAudioProcessor>(comp.get());CHECK(dsp);
   SpeakerArrangement a=SpeakerArr::kStereo;
   CHECK(dsp->setBusArrangements(&a,1,&a,1)==kResultOk);
   CHECK(comp->activateBus(kAudio,kInput,0,true)==kResultOk);
   CHECK(comp->activateBus(kAudio,kOutput,0,true)==kResultOk);
   ProcessSetup setup{kRealtime,kSample32,n,rate};
   CHECK(dsp->setupProcessing(setup)==kResultOk);
   CHECK(comp->setActive(true)==kResultOk);
   CHECK(dsp->setProcessing(true)==kResultOk);
 }
 ~Instance(){if(dsp){dsp->setProcessing(false);comp->setActive(false);}}
};
struct Record{long long start,end; int count;float probe;};
constexpr int cap=60000;
Record rows[cap]{};
static ASIOBufferInfo info[2]{};
static long width[2]{};
static IASIO* asio=nullptr;
static bool ready=false;
static int n=0;
static float input[2][8192]{},work[2][8192]{};
static IAudioProcessor* chain[16]{};
std::atomic<int> errors{0},overloads{0},resync{0},change{0},nb{0};
int phase=0;
long long tick(){LARGE_INTEGER t; QueryPerformanceCounter(&t);return t.QuadPart;}
void fill(long idx){
 for(int c=0;c<2;c++) memset(info[c].buffers[idx],0,n*width[c]);
}
void swapBuffer(long idx,ASIOBool){
 auto begin=tick();
 if(idx<0||idx>1){++errors;return;}
 fill(idx);
 int k=nb.load(std::memory_order_relaxed);
 int count=k<phase?1:16;
 float* ptr[]={work[0],work[1]};
 memcpy(work[0],input[0],sizeof(float)*n);memcpy(work[1],input[1],sizeof(float)*n);
 AudioBusBuffers a{},b{};a.numChannels=b.numChannels=2;a.channelBuffers32=b.channelBuffers32=ptr;
 ProcessData d{}; d.processMode=kRealtime; d.symbolicSampleSize=kSample32;d.numSamples=n;
 d.numInputs=d.numOutputs=1;d.inputs=&a;d.outputs=&b;
 for(int i=0;i<count;i++){
  a.silenceFlags=b.silenceFlags=0;
  if(chain[i]->process(d)!=kResultOk)++errors;
 }
 if(ready)asio->outputReady();
 if(k<cap)rows[k]={begin,tick(),count,work[0][0]};
 nb.store(k+1,std::memory_order_release);
}
ASIOTime* timecallback(ASIOTime* t,long idx,ASIOBool direct){swapBuffer(idx,direct);return t;}
void rateChanged(ASIOSampleRate){++change;}
long message(long what,long val,void*,double*){
 if(what==kAsioSelectorSupported)return val==kAsioEngineVersion||val==kAsioOverload||val==kAsioResyncRequest||val==kAsioResetRequest||val==kAsioBufferSizeChange;
 if(what==kAsioEngineVersion)return 2;
 if(what==kAsioOverload){++overloads;return 1;}
 if(what==kAsioResyncRequest){++resync;return 1;}
 if(what==kAsioResetRequest||what==kAsioBufferSizeChange){++change;return 1;}
 return 0;
}
int wmain(int argc,wchar_t**argv)try{
 CHECK(argc==3); CHECK(SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)));
 HostApplication app;PluginContextFactory::instance().setPluginContext(&app);
 std::string error;
 auto mod=VST3::Hosting::Module::create("../../Lab2/Host/release/AiLab_artefacts/Release/VST3/AiLab.vst3",error);
 if(!mod){puts(error.c_str());return 3;}
 auto factory=mod->getFactory();
 std::vector<std::unique_ptr<Instance>> plugins;
 ASIOCallbacks cb{swapBuffer,rateChanged,message,timecallback};
 Card card;card.init(argv[1]);asio=card.dev;n=card.size;
 CHECK(n>0&&n<=8192&&card.rate>=8000&&card.rate<=192000);
 phase=int(std::ceil(6.0*card.rate/n)); CHECK(phase*2<cap-100);
 for(auto& ci:factory.classInfos())if(ci.category()==kVstAudioEffectClass){
  for(int i=0;i<16;i++){
    plugins.emplace_back(std::make_unique<Instance>(factory,ci,n,card.rate));
    chain[i]=plugins.back()->dsp.get();
  }break;
 }
 CHECK(plugins.size()==16);
 for(int i=0;i<n;i++){input[0][i]=float(.07*sin(.039*i+.1));input[1][i]=float(.06*cos(.04*i));}
 for(int c=0;c<2;c++){
   info[c].isInput=ASIOFalse;info[c].channelNum=c;
   ASIOChannelInfo x{};x.isInput=ASIOFalse;x.channel=c;CHECK(asio->getChannelInfo(&x)==ASE_OK);
   switch(x.type){
    case ASIOSTInt16LSB:width[c]=2;break;
    case ASIOSTInt24LSB:width[c]=3;break;
    case ASIOSTInt32LSB:case ASIOSTFloat32LSB:case ASIOSTInt32LSB16:case ASIOSTInt32LSB18:case ASIOSTInt32LSB20:case ASIOSTInt32LSB24:width[c]=4;break;
    case ASIOSTFloat64LSB:width[c]=8;break;default:throw std::runtime_error("unsupported format");
   }
 }
 ready=asio->outputReady()==ASE_OK;
 CHECK(asio->createBuffers(info,2,n,&cb)==ASE_OK);card.buffers=true;
 fill(0);fill(1);
 long in=-1,out=-1;asio->getLatencies(&in,&out);
 LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);
 CHECK(asio->start()==ASE_OK);card.active=true;
 auto start=tick();
 while(nb.load()<phase*2 && tick()-start<22*hz.QuadPart && !change.load()){
   MSG m;while(PeekMessage(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessage(&m);}
   Sleep(2);
 }
 CHECK(asio->stop()==ASE_OK);card.active=false;
 CHECK(asio->disposeBuffers()==ASE_OK);card.buffers=false;
 printf("callbacks=%d outputLatency=%ld samples rateChangeOrReset=%d error=%d overload=%d resync=%d\n",nb.load(),out,change.load(),errors.load(),overloads.load(),resync.load());fflush(stdout);
 CHECK(nb.load()>=phase*2&&errors.load()==0&&change.load()==0);
 auto f=_wfopen(argv[2],L"w"); CHECK(f);
 fprintf(f,"index,rate,frames,instances,us,interval_us,probe,reported_output_samples,overloads,resync\n");
 for(int j=0;j<phase*2;j++){
    auto& x=rows[j];CHECK(std::isfinite(x.probe));
    fprintf(f,"%d,%.0f,%d,%d,%.4f,%.4f,%.9g,%ld,%d,%d\n",j,card.rate,n,x.count,(x.end-x.start)*1e6/hz.QuadPart,j?(x.start-rows[j-1].start)*1e6/hz.QuadPart:0.,x.probe,out,overloads.load(),resync.load());
 }
 fclose(f);return 0;
}catch(const std::exception&e){fprintf(stderr,"Error: %s\n",e.what());return 2;}
