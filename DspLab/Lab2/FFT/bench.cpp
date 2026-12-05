#define NOMINMAX
#include <windows.h>
#include <kfr/dft.hpp>
#define FFTW_DLL
#include "fftw3.h"
#include <cmath>
#include <cstdio>
#include <complex>
#include <algorithm>
#include <array>
#include <random>
#include <vector>
#include <cstring>
#include <numbers>
#include <memory>
using C=kfr::complex<float>;
using Z=std::complex<double>;
static_assert(sizeof(C)==8);
extern "C" void* rs_plan(size_t,bool);
extern "C" void rs_fft(void*,size_t,float*,C*);
extern "C" void rs_free(void*);
long long tick(){ LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart; }
int main(){
 LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);
 fprintf(stderr,"QPC=%lld, FFTW=3.3.5-win64, MSVC=%d\n",freq.QuadPart,_MSC_FULL_VER);
 std::mt19937 rng(12345);
 puts("n,library,pass,observations,p50_us,p95_us,p99_us,max_us,relative_l2,max_abs,checksum");
 for(int n:{960,1024,2048,4096}){
  kfr::univector<float> x(n),src(n);
  kfr::univector<C> out(n/2+1);
  const kfr::dft_plan_real<float> kplan(n);
  kfr::univector<kfr::u8> temp(kplan.temp_size);
  void* rs[2]={rs_plan(n,false),rs_plan(n,true)};
  auto plan=fftwf_plan_dft_r2c_1d(n,x.data(),reinterpret_cast<fftwf_complex*>(out.data()),FFTW_MEASURE);
  if(!plan)return 5;
  for(int j=0;j<n;j++)src[j]=float(.35*std::sin(j*.051)+.25*std::cos(.35*j)+.2*(int(rng()%20001)-10000)/10000.);
  std::vector<Z> ref(n/2+1);
  for(int k=0;k<=n/2;k++){
   auto step=std::polar(1.,-2.*std::numbers::pi*k/n);
   Z z=1;
   for(int j=0;j<n;j++){ref[k]+=z*double(src[j]);z*=step;}
  }
  auto run=[&](int m){
   if(m==0)fftwf_execute(plan);
   else if(m==1)kplan.execute(out.data(),x.data(),temp.data());
   else rs_fft(rs[m-2],n,x.data(),out.data());
  };
  std::array<int,4> order={0,1,2,3};
#ifdef BENCH_CLASSIC
  const char* labels[]={"FFTW","KFR_classic","RealFFT","RustFFT_full"};
#else
  const char* labels[]={"FFTW","KFR","RealFFT","RustFFT_full"};
#endif
  for(int pass=1;pass<=5;pass++){
   std::shuffle(order.begin(),order.end(),rng);
   for(int m:order){
    std::memcpy(x.data(),src.data(),4*n);
    std::memset(out.data(),0,8*(n/2+1));
    run(m);
    double e=0,s=0,mx=0;
    for(int k=0;k<=n/2;k++){
     float pair[2];std::memcpy(pair,&out[k],sizeof pair);
     Z diff=Z(pair[0],pair[1])-ref[k]; e+=std::norm(diff); s+=std::norm(ref[k]);mx=std::max(mx,std::abs(diff));
    }
    double l2=sqrt(e/s);
    if(!(l2<1e-5)){fprintf(stderr,"incorrect %s n=%d L2=%g max=%g\n",labels[m],n,l2,mx);return 3;}
    constexpr int count=6000;
    std::vector<double> d(count);
    double check=0;
    for(int i=-256;i<count;i++){
     std::memcpy(x.data(),src.data(),4*n);
     const auto start=tick();
     run(m);
     const auto end=tick();
     if(i<0)continue;
     d[i]=(end-start)*1e6/freq.QuadPart;
     float v; std::memcpy(&v,&out[i%(n/2+1)],4);check+=v;
    }
    std::sort(d.begin(),d.end());
    printf("%d,%s,%d,%d,%.6f,%.6f,%.6f,%.6f,%.10g,%.10g,%.12g\n",n,labels[m],pass,count,d[2999],d[5699],d[5939],d.back(),l2,mx,check);
    fflush(stdout);
   }
  }
  for(auto p:rs)rs_free(p);
  fftwf_destroy_plan(plan);
 }
}

