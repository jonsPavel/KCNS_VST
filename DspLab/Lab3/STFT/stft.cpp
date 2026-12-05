#define NOMINMAX
#include <windows.h>
#define FFTW_DLL
#include "fftw3.h"
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <array>
#include <random>
#include <vector>
#include <numbers>
#include <cstring>
extern "C" void* make_pair(size_t);
extern "C" void run_pair(void*,float*,fftwf_complex*,int);
extern "C" void destroy_pair(void*);
long long tick(){LARGE_INTEGER t; QueryPerformanceCounter(&t);return t.QuadPart;}
constexpr int frames=64, batches=300, passes=5;
int main(){
 LARGE_INTEGER hz; QueryPerformanceFrequency(&hz);
 fprintf(stderr,"QPC %lld Hz, MSVC %d\n",hz.QuadPart,_MSC_FULL_VER);
 puts("n,hop,library,pass,batch_size,observations,p50_us,p99_batch_us,max_batch_us,relative_l2,max_abs,pair_max_abs,checksum");
 std::mt19937 rng(4789);
 for(int n:{1024,2048,4096}){
  int hop=n/4, span=n+hop*(frames-1);
  std::vector<float> src(span),w(n),gain(n/2+1),out(span),baseline(span);
  std::vector<double> ref(span);
  for(auto&v:src)v=(int(rng()%20001)-10000)*0.00007f;
  for(int i=0;i<n;i++)w[i]=float(.5-.5*std::cos(2*std::numbers::pi*i/n));
  for(int i=0;i<=n/2;i++)gain[i]=float(.75+.25*std::cos(2*std::numbers::pi*i/n));
  // H[k]=.75+.25*cos(2*pi*k/N) corresponds to a circular 3-tap filter.
  // Periodic Hann squared sums to 1.5 over four adjacent shifts.
  for(int f=0;f<frames;f++){
    auto sample=[&](int j){j=(j+n)%n;return double(w[j])*src[f*hop+j];};
    for(int j=0;j<n;j++)ref[f*hop+j]+=(.75*sample(j)+.125*(sample(j-1)+sample(j+1)))*w[j]/1.5;
  }
  float* x=fftwf_alloc_real(n); auto y=fftwf_alloc_complex(n/2+1);
  if(!x||!y)return 2;
  auto fw=fftwf_plan_dft_r2c_1d(n,x,y,FFTW_MEASURE);
  auto inv=fftwf_plan_dft_c2r_1d(n,y,x,FFTW_MEASURE);
  auto pair=make_pair(n);
  if(!fw||!inv||!pair)return 3;
  const float norm=1.f/(1.5f*n);
  auto run=[&](int lib){
    std::fill(out.begin(),out.end(),0.f);
    for(int f=0;f<frames;f++){
      auto input=src.data()+f*hop;
      auto to=out.data()+f*hop;
      for(int i=0;i<n;i++)x[i]=input[i]*w[i];
      if(lib) run_pair(pair,x,y,0); else fftwf_execute(fw);
      for(int i=0;i<=n/2;i++){y[i][0]*=gain[i];y[i][1]*=gain[i];}
      if(lib) run_pair(pair,x,y,1); else fftwf_execute(inv);
      for(int i=0;i<n;i++)to[i]+=x[i]*(w[i]*norm);
    }
  };
  run(0); baseline=out;
  std::array<int,2> order={0,1};
  for(int pass=1;pass<=passes;pass++){
    std::swap(order[0],order[1]);
    for(int lib:order){
      for(int i=0;i<8;i++)run(lib);
      std::vector<double> times(batches);
      double check=0;
      for(int i=0;i<batches;i++){
        auto a=tick();run(lib);auto b=tick();
        times[i]=(b-a)*1e6/hz.QuadPart/frames;
        check+=out[(i*127)%span];
      }
      double err=0,power=0,peak=0,diff=0;
      for(int j=0;j<span;j++){
        double e=out[j]-ref[j];
        err+=e*e;power+=ref[j]*ref[j];peak=std::max(peak,std::abs(e));
        diff=std::max(diff,std::abs(double(out[j])-baseline[j]));
      }
      double l2=std::sqrt(err/power);
      if(!(l2<1e-5&&diff<1e-5&&peak<1e-5))return 4;
      std::sort(times.begin(),times.end());
      printf("%d,%d,%s,%d,%d,%d,%.8f,%.8f,%.8f,%.10g,%.10g,%.10g,%.12g\n",n,hop,lib?"RealFFT":"FFTW",pass,frames,batches,times[batches/2-1],times[batches*99/100-1],times.back(),l2,peak,diff,check);
      fflush(stdout);
    }
  }
  destroy_pair(pair);fftwf_destroy_plan(fw);fftwf_destroy_plan(inv);fftwf_free(x);fftwf_free(y);
 }
}
