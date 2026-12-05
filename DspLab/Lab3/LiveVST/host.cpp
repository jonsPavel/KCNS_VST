#define NOMINMAX
#include <windows.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <functiondiscoverykeys_devpkey.h>
#include <wrl/client.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <vector>
#include <string>
#include <random>
#include <stdexcept>
using namespace Microsoft::WRL;
using namespace std;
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
long long tick(){LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart;}
void check(HRESULT hr,const char* step){if(FAILED(hr)){char p[200];snprintf(p,sizeof p,"%s HRESULT 0x%08lX",step,(unsigned long)hr);throw runtime_error(p);}}
string utf(LPCWSTR p){string s(4*wcslen(p)+4,' ');auto n=WideCharToMultiByte(CP_UTF8,0,p,-1,s.data(),int(s.size()),nullptr,nullptr);s.resize(n?n-1:0);replace(s.begin(),s.end(),'"',' ');return s;}
struct Event {HANDLE h=CreateEventW(nullptr,FALSE,FALSE,nullptr);~Event(){if(h)CloseHandle(h);}};
struct Row{unsigned n,pad;double interval,compute;};
int main(){
 ofstream log("endpoints.txt"),data("summary.csv");
 data<<"status,endpoint,copies,rate,channels,bits,default_period_us,buffer_frames,stream_latency_us,callbacks,min_frames,max_frames,interval_p50_us,interval_p99_us,dsp_p50_us,dsp_p99_us,dsp_max_us,dsp_over_frame_period,zero_padding,reason\n";
 string name;unsigned rate=0,ch=0,bits=0,cap=0;int count=0;REFERENCE_TIME per=0,lat=0;
 try{
  check(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED),"CoInitializeEx");
  ComPtr<IMMDeviceEnumerator> enumerator;
  check(CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,IID_PPV_ARGS(&enumerator)),"MMDeviceEnumerator");
  ComPtr<IMMDeviceCollection> col;
  check(enumerator->EnumAudioEndpoints(eRender,DEVICE_STATEMASK_ALL,&col),"EnumAudioEndpoints");
  UINT num=0;check(col->GetCount(&num),"GetCount");
  log<<"Render endpoints: "<<num<<endl;
  ComPtr<IMMDevice> target;
  for(UINT i=0;i<num;i++){
   ComPtr<IMMDevice> dev;check(col->Item(i,&dev),"Item");DWORD state=0;check(dev->GetState(&state),"GetState");
   ComPtr<IPropertyStore> props;if(FAILED(dev->OpenPropertyStore(STGM_READ,&props)))continue;
   PROPVARIANT val;PropVariantInit(&val);
   if(SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName,&val))&&val.vt==VT_LPWSTR){
     auto s=utf(val.pwszVal);log<<state<<" "<<s<<endl;
     auto low=s;for(auto& c:low)c=(char)tolower((unsigned char)c);
     if(state==DEVICE_STATE_ACTIVE && low.find("id14")!=string::npos && (!target||low.find("1/2")!=string::npos)){target=dev;name=s;}
   }
   PropVariantClear(&val);
  }
  if(!target)throw runtime_error("No active iD14 render endpoint");
  LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);double us=1e6/freq.QuadPart;
  for(int copies:{1,16}){
   count=copies;
   ComPtr<IAudioClient> client;check(target->Activate(__uuidof(IAudioClient),CLSCTX_ALL,nullptr,&client),"Activate");
   WAVEFORMATEX* fmt=nullptr;check(client->GetMixFormat(&fmt),"GetMixFormat");
   rate=fmt->nSamplesPerSec;ch=fmt->nChannels;bits=fmt->wBitsPerSample;
   check(client->GetDevicePeriod(&per,nullptr),"GetDevicePeriod");
   auto hr=client->Initialize(AUDCLNT_SHAREMODE_SHARED,AUDCLNT_STREAMFLAGS_EVENTCALLBACK|AUDCLNT_STREAMFLAGS_NOPERSIST,0,0,fmt,nullptr);CoTaskMemFree(fmt);check(hr,"Initialize");
   ::Event evt;if(!evt.h)throw runtime_error("Event failed");
   check(client->SetEventHandle(evt.h),"SetEventHandle");
   check(client->GetBufferSize(&cap),"GetBufferSize");
   check(client->GetStreamLatency(&lat),"GetStreamLatency");
   ComPtr<IAudioRenderClient> render;check(client->GetService(IID_PPV_ARGS(&render)),"RenderClient");
   HostApplication app; PluginContextFactory::instance().setPluginContext(&app);
   std::string error;
   auto module=VST3::Hosting::Module::create("../Lean/release/AiLab_artefacts/Release/VST3/AiLab.vst3",error);
   if(!module)throw runtime_error(error);
   auto factory=module->getFactory();
   vector<unique_ptr<Instance>> fx;
   for(auto& ci:factory.classInfos())if(ci.category()==kVstAudioEffectClass){
      for(int i=0;i<copies;i++) fx.emplace_back(make_unique<Instance>(factory,ci,cap,rate));
      break;
   }
   CHECK(fx.size()==copies);
   vector<float> x(cap*2),buf(cap*2);mt19937 rng(55);
   for(auto& a:x)a=int(rng()%1001-500)*0.0008f;
   auto work=[&](unsigned n){copy(x.begin(),x.end(),buf.begin());
      float* ptr[]={buf.data(),buf.data()+cap};
      AudioBusBuffers a{},b{};a.numChannels=b.numChannels=2;a.channelBuffers32=b.channelBuffers32=ptr;
      ProcessData d{};d.processMode=kRealtime;d.symbolicSampleSize=kSample32;d.numSamples=n;
      d.numInputs=d.numOutputs=1;d.inputs=&a;d.outputs=&b;
      for(auto& f:fx){
        a.silenceFlags=b.silenceFlags=0;
        CHECK(f->dsp->process(d)==kResultOk);
      }
      CHECK(isfinite(buf[0]));
   };
   for(int j=0;j<32;j++)work(cap);
   auto submit=[&](unsigned n){BYTE* audio=nullptr;check(render->GetBuffer(n,&audio),"GetBuffer");check(render->ReleaseBuffer(n,AUDCLNT_BUFFERFLAGS_SILENT),"ReleaseBuffer");};
   vector<Row> rows;rows.reserve(8192);
   submit(cap);check(client->Start(),"Start");auto begin=tick(),prev=begin;
   while((tick()-begin)*us<15000000 && rows.size()<8192){
     if(WaitForSingleObject(evt.h,1500)!=WAIT_OBJECT_0)throw runtime_error("Event timeout");
     auto start=tick();UINT pad=0;check(client->GetCurrentPadding(&pad),"GetCurrentPadding");
     if(pad>=cap)continue;
     unsigned n=cap-pad;
     auto t=tick();work(n);auto end=tick();submit(n);
     rows.push_back({n,pad,(start-prev)*us,(end-t)*us});prev=start;
   }
   check(client->Stop(),"Stop");
   if(rows.size()<30)throw runtime_error("Not enough callbacks");
   ofstream trace("events_"+to_string(copies)+".csv");trace<<"frames,padding,interval_us,compute_us\n";
   vector<double> ints,dsps;unsigned empty=0,late=0,lo=cap,hi=0;
   for(size_t i=0;i<rows.size();i++){
     auto r=rows[i];trace<<r.n<<','<<r.pad<<','<<r.interval<<','<<r.compute<<'\n';
     if(i<10)continue;
     ints.push_back(r.interval);dsps.push_back(r.compute);lo=min(lo,r.n);hi=max(hi,r.n);empty+=!r.pad;late+=r.compute>1.e6*r.n/rate;
   }
   sort(ints.begin(),ints.end());sort(dsps.begin(),dsps.end());auto N=ints.size();auto mid=(N-1)/2,p99=(N*99+99)/100-1;
   data<<"ok,\""<<name<<"\","<<copies<<','<<rate<<','<<ch<<','<<bits<<','<<per/10.<<','<<cap<<','<<lat/10.<<','<<N<<','<<lo<<','<<hi<<','<<ints[mid]<<','<<ints[p99]<<','<<dsps[mid]<<','<<dsps[p99]<<','<<dsps.back()<<','<<late<<','<<empty<<",\n";
  }
  return 0;
 }catch(const exception& e){
  log<<e.what()<<endl;fprintf(stderr,"%s\n",e.what());
  data<<"blocked,\""<<name<<"\","<<count<<','<<rate<<','<<ch<<','<<bits<<','<<per/10.<<','<<cap<<','<<lat/10.<<",0,,,,,,,,,,"<<e.what()<<"\n";return 2;
 }
}
