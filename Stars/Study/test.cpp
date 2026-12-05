#include "../Source/Synth.h"
#include "../Source/Effects.h"
#include "../Source/Bank.h"
#include <cmath>
#include <cstdio>
#include <array>
#include <algorithm>
#include <memory>
#include <cstring>
#include <bit>
#include <immintrin.h>
using namespace prism;
constexpr int hz=48000,N=hz*2,on=hz;
struct Window {
 double e=0,d=0,s=0,m=0,early=0,body=0,tail=0,peak=0,pl=0,pr=0;
 void add(float* l,float* r,int at,int count){
  for(int i=0;i<count;i++){
    double x=l[i],y=r[i],z=(x*x+y*y)*.5;
    if(!std::isfinite(z)){std::fprintf(stderr,"nonfinite\n");std::exit(12);}
    peak=std::max({peak,std::abs(x),std::abs(y)});
    int t=at+i;
    if(t<on){
       e+=z;d+=.5*((x-pl)*(x-pl)+(y-pr)*(y-pr));s+=(x-y)*(x-y);m+=(x+y)*(x+y);
       if(t<4800)early+=z;
       if(t>=33600)body+=z;
    }else tail+=z;
    pl=x;pr=y;
  }
 }
 void print(FILE* f)const{
   auto db=[](double x){return 10*std::log10(1.e-12+x);};
   std::fprintf(f,",%.8g,%.8g,%.8g,%.8g,%.8g,%.8g,%.8g",peak,db(e/on),db(d/(e+1.e-20)),std::sqrt(s/(m+1.e-20)),db(10*early/(e+1.e-20)),db(body/(.3*e+1.e-20)),db(tail/(e+1.e-20)));
 }
};
int main(){
 _mm_setcsr(_mm_getcsr()|0x8040);
 auto syn=std::make_unique<Synth>();auto fx=std::make_unique<Effects>();
 syn->prepare(hz);fx->prepare(hz);
 auto* f=std::fopen("samples.csv","wb"); if(!f)return 1;
 std::fprintf(f,"index,category,preset,note,seed,change,attack,release,cutoff,chorus,delay,reverb");
 for(const char* m:{"dry","fx"})for(const char* h:{"peak","db","tilt_db","side_mid","early_db","body_db","tail_db"})std::fprintf(f,",%s_%s",m,h);
 std::fprintf(f,"\n");
 for(int b=0;b<int(std::size(bank));b++){
   for(unsigned j=0;j<512;j++){
     auto patch=variant(b,j);auto again=variant(b,j);
     if(std::memcmp(&patch,&again,sizeof(Patch)))return 3;
     if(j==0&&std::memcmp(&patch,&bank[b].patch,sizeof(Patch)))return 4;
     for(float val:std::bit_cast<std::array<float,29>>(patch))
       if(!std::isfinite(val)||val<0||val>1){fprintf(stderr,"Invalid patch %d %u %.9g\n",b,j,val);return 5;}
   }
   for(int n:{48,60,72})for(int k=0;k<8;k++){
     unsigned seed=k==0||k>=5?0:std::array<unsigned,5>{0,71,1411,45678,851991}[k];
     auto p=variant(b,seed);
     if(k==5)p.cut=std::min(1.f,p.cut+.13f);
     if(k==6)p.attack=std::min(1.f,p.attack+.14f);
     if(k==7)p.release=std::min(1.f,p.release+.14f);
     syn->reset();fx->reset();syn->noteOn(n,.82f,p);
     Window a,c;
     for(int t=0;t<N;t+=128){
        int len=std::min(128,N-t);float l[128]{},r[128]{};
        if(t==on)syn->noteOff(n);
        syn->render(l,r,len,p);a.add(l,r,t,len);
        fx->process(l,r,len,p.drive,p.chorus,p.delay,p.time,p.feedback,p.reverb,p.size,p.damp);
        c.add(l,r,t,len);
     }
     if(c.peak<1.e-6||a.peak<1.e-6){fprintf(stderr,"Silent %d %d %d\n",b,n,k);return 6;}
     std::fprintf(f,"%d,\"%s\",\"%s\",%d,%u,%s,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f",b,bank[b].categoryEn,bank[b].nameEn,n,seed,k==5?"cut":k==6?"attack":k==7?"release":"normal",p.attack,p.release,p.cut,p.chorus,p.delay,p.reverb);
     a.print(f);c.print(f);std::fprintf(f,"\n");
   }
   std::fflush(f);
 }
 std::fclose(f);std::printf("PASS %zu patches x 512 seed checks and %zu paired dry+wet renders\n",std::size(bank),std::size(bank)*24);
}
