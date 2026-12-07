#ifdef FLEET_BASELINE
#include "../v100/oldSource/Plugin.cpp"
#else
#include "../../Source/Plugin.cpp"
#endif
#include <chrono>
#include <vector>
#include <memory>
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <numeric>

namespace fleet {
using Watch=std::chrono::steady_clock;
constexpr int fs=48000, n=128, cycle=fs/n, cycles=6;
constexpr double budget=1.e6*n/fs;
struct Instance {
 Effect fx;
 AudioBuffer<float> buf{2,n};
 MidiBuffer events;
 int last=4;
 explicit Instance(int mode){
  fx.setRateAndBufferSizeDetails(fs,n);fx.prepareToPlay(fs,n);
  auto set=[this](int id,float v){fx.state.getParameter(ids[id])->setValueNotifyingHost(v);};
  set(Quality,1);set(RateMode,std::min(mode,3)/3.f);set(TubeSplit,1);
  set(Drive,.85f);set(InputIron,1);set(Iron,1);set(Tube,1);set(Treble,1);
  set(Input,.5f);set(Reduction,.38f);set(RangeGR,.3f);set(Mix,1);
  set(Mood,0);set(Phrase,1);set(Link,.75f);set(Trace,1);set(Matched,1);
 }
};
struct Stats {
 std::vector<double> v;
 int misses=0;
 void add(double t){v.push_back(t);misses+=t>budget;}
 double pct(double p)const{return v[static_cast<size_t>(std::ceil(p*v.size()))-1];}
 void report(FILE* file,int count,const char* mode,const char* group,int changes,int maxTogether,double check){
  if(v.empty())return;
  std::sort(v.begin(),v.end());
  double median=(v[v.size()/2]+v[(v.size()-1)/2])/2.;
  double mean=std::accumulate(v.begin(),v.end(),0.)/v.size();
  std::fprintf(file,"%d,%s,%s,%zu,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%d,%.9g\n",count,mode,group,v.size(),budget,mean,median,pct(.99),v.back(),pct(.99)/budget*100,misses,changes,maxTogether,check);
  if(group[0]=='a')std::printf("%2d %-10s median/p99/max %.1f/%.1f/%.1f us misses %d\n",count,mode,median,pct(.99),v.back(),misses);
 }
};
int run(int count,int mode,FILE* file){
 constexpr const char* labels[]={"4x","8x","16x","auto_sync","auto_offset"};
 std::vector<std::unique_ptr<Instance>> slots;
 for(int i=0;i<count;++i)slots.push_back(std::make_unique<Instance>(mode));
 std::vector<float> left(fs),right(fs);
 for(int j=0;j<fs;j++){
  const double t=double(j)/fs;
  const double env=t>=.20&&t<.35?.76:.016;
  left[j]=float(env*(.79*std::sin(2*juce::MathConstants<double>::pi*9970*t)+.21*std::sin(2*juce::MathConstants<double>::pi*53*t)));
  right[j]=float(.91*left[j]);
 }
 Stats all,edge,steady;
 int changes=0,maxTogether=0,until=-1;
 double check=0;
 for(int j=-cycle;j<cycle*cycles;++j){
  for(int i=0;i<count;i++){
   int off=((j+cycle+(mode==4?cycle*i/count:0))%cycle)*n;
   slots[i]->buf.copyFrom(0,0,left.data()+off,n);
   slots[i]->buf.copyFrom(1,0,right.data()+off,n);
  }
  auto a=Watch::now();
  for(auto& p:slots)p->fx.processBlock(p->buf,p->events);
  const auto us=std::chrono::duration<double,std::micro>(Watch::now()-a).count();
  int now=0;
  for(auto& p:slots){
   int q=p->fx.qualityNow.load(std::memory_order_relaxed);
   if(q!=p->last)++now;
   if(mode<3&&q!=(4<<mode))return 10;
   if(mode>=3&&q!=4&&q!=8)return 11;
   p->last=q;
   for(int c=0;c<2;++c){
    const auto* x=p->buf.getReadPointer(c);
    for(int k=0;k<n;++k)if(!std::isfinite(x[k]))return 12;
    check+=x[n-1];
   }
  }
  if(now)until=j+3;
  if(j<0)continue;
  maxTogether=std::max(maxTogether,now);changes+=now;
  all.add(us);
  (j<=until?edge:steady).add(us);
 }
 if(mode==3&&maxTogether!=count)return 13;
 if(mode>=3&&changes!=2*count*cycles)return 14;
 if(!std::isfinite(check)||std::abs(check)<1.e-8)return 15;
 all.report(file,count,labels[mode],"all",changes,maxTogether,check);
 if(mode>=3){
  edge.report(file,count,labels[mode],"transition",changes,maxTogether,check);
  steady.report(file,count,labels[mode],"steady",changes,maxTogether,check);
 }
 std::fflush(file);std::fflush(stdout);return 0;
}
}
int main(int argc,char** argv){
 if(argc!=2)return 1;
 ScopedJuceInitialiser_GUI init;
 auto f=std::fopen(argv[1],"w");
 if(!f)return 2;
 std::fputs("instances,mode,window,blocks,budget_us,mean_us,median_us,p99_us,max_us,p99_budget_pct,over_budget_blocks,total_instance_switches,peak_coincident_switches,checksum\n",f);
 for(int count:{1,4,8,16})for(int m:{0,1,2,3,4}){
  if(count==1&&m==4)continue;
  if(int code=fleet::run(count,m,f)){std::fprintf(stderr,"FAILED count=%d mode=%d code=%d\n",count,m,code);std::fclose(f);return code;}
 }
 std::fclose(f);std::puts("PASS all 19 conditions");return 0;
}
