#include "LoadedCore.h"
#include "../../Source/DSP/IronCore.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstdint>
using namespace std;
constexpr double tau=6.283185307179586;
void check(bool ok){if(!ok){puts("FAILED");exit(9);}}
double db(double x){return 20*log10(max(1.e-12,x));}
struct Bin {
 double a=0,b=0;
 void add(double x,double p){a+=x*cos(p);b+=x*sin(p);}
 double mag(int n)const{return 2*hypot(a,b)/n;}
};
void sine(FILE* f,int fs,double drive,int hz,double amp){
  const int sr=fs*2;
  LoadedCore l;l.prepare(sr);IronCore m;
  Bin ref[3],wet[3];double s=0.;
  for(int i=0;i<sr;++i){
    double p=tau*hz*i/sr,x=amp*sin(p),y=x+m.residual(x,drive,1./sr),z=y+l.tick(x,drive);
    check(isfinite(z)&&abs(l.soft)<=.1800001/drive&&abs(l.hard)<=.9500001/drive);
    if(i>=sr/2){
      for(int k=0;k<3;++k){ref[k].add(y,p*(2*k+1));wet[k].add(z,p*(2*k+1));}
      s+=(y-z)*(y-z);
    }
  }
  auto val=[&](const Bin& z){return z.mag(sr/2);};
  const auto y=val(ref[0]),z=val(wet[0]);
  fprintf(f,"%d,%.0f,%d,%.3f,%.6f,%.6f,%.6f,%.5f,%.5f,%.5f,%.5f,%.5f\n",fs,drive,hz,amp,db(y/amp),db(z/amp),db(z/y),db(val(ref[1])/y),db(val(wet[1])/z),5*hz>=fs?NAN:db(val(ref[2])/y),5*hz>=fs?NAN:db(val(wet[2])/z),db(sqrt(s*4./sr)/amp));
}
void stress(int fs){
 int sr=fs*2;
 LoadedCore a,b;a.prepare(sr);b.prepare(sr);
 uint32_t seed=4445;double peak=0,tail=0;
 for(int i=0;i<2*sr;i++){
    seed=1664525u*seed+1013904223u;
    double x=i<sr/4?10000.:i<sr*.75?1.e4*(double(seed)/2147483648.-1):i<sr?-.85:0.;
    double d=i<sr*.75?1.+11.*((i/11)%2):12.;
    auto y=a.tick(x,d),z=b.tick(-x,d);
    check(isfinite(y)&&y==-z&&abs(a.soft)<=.1800001&&abs(a.hard)<=.9500001);
    peak=max(peak,abs(y));
    if(i>=sr*1.8)tail=max(tail,abs(y));
 }
 check(tail<1.e-6);
 a.reset();check(a.tick(0,4)==0);
 printf("stress fs=%d peak=%.3f tail_dBFS=%.2f\n",fs,peak,db(tail));
}
void loops(){
 LoadedCore m;m.prepare(96000);
 auto f=fopen("minor.csv","w");fprintf(f,"step,flux,soft,hard,weighted,correction\n");
 int t=0;double left=0,right=0;
 for(double end:{.22,.05,.15,.05,-.22,-.05,-.15,-.05,.22}){
   double start=m.flux;
   for(int i=1;i<=480;++i){
    double target=start+(end-start)*i/480;
    const double mix=.088/1.16;
    double x=(target-m.flux)/m.k+.32*m.flux+mix*(.6*m.soft+.4*m.hard);
    double y=m.tick(x,4.),u=.6*m.soft+.4*m.hard;
    if(t==1199)left=u;
    if(t==1679)right=u;
    if(i%8==0)fprintf(f,"%d,%.8f,%.8f,%.8f,%.8f,%.9f\n",t+1,m.flux,m.soft,m.hard,u,y);
    ++t;
   }
 }
 printf("nested loop at flux .10 rising %.7f falling %.7f delta %.7f\n",left,right,left-right);
 check(left-right>.01);
 fclose(f);
}
template<bool extra>void bench(FILE* f,int fs){
 constexpr int n=128,rep=10000;
 double buf[2][2*n];
 for(int c=0;c<2;c++)for(int i=0;i<2*n;i++)buf[c][i]=.71*sin(tau*(7+c)*i/(2*n)+.322*c);
 LoadedCore l[2];IronCore m[2];for(auto& p:l)p.prepare(2*fs);
 vector<double> us;us.reserve(rep);double sum=0;
 for(int j=-500;j<rep;j++){
  auto start=chrono::steady_clock::now();double out=0;
  for(int i=0;i<2*n;i++)for(int c=0;c<2;c++){
     double x=buf[c][i]+.001*(j%3);
     double y=m[c].residual(x,4.,.5/fs);
     if constexpr(extra)y+=l[c].tick(x,4.);
     out+=y;
  }
  auto dt=chrono::duration<double,micro>(chrono::steady_clock::now()-start).count();
  if(j>=0)us.push_back(dt);
  sum+=out;
 }
 sort(us.begin(),us.end());
 fprintf(f,"%d,%d,%.2f,%.2f,%.2f,%.10g\n",fs,int(extra),us[rep/2],us[rep*99/100],us.back(),sum);
}
int main(){
 auto f=fopen("sine.csv","w");auto b=fopen("timings.csv","w");
 fprintf(f,"fs,drive,hz,amplitude,base_dB,loaded_dB,change_dB,base_H3_dBc,loaded_H3_dBc,base_H5_dBc,loaded_H5_dBc,correction_dBr\n");fprintf(b,"fs,loaded,median_us,p99_us,max_us,checksum\n");
 for(int fs:{44100,48000,88200,96000,176400,192000}){
  stress(fs);
  for(int d:{1,4,12})for(int hz:{20,40,60,100,1000,10000})for(double amp:{.1,.7})sine(f,fs,d,hz,amp);
  if(fs==48000||fs==96000){bench<false>(b,fs);bench<true>(b,fs);}
 }
 loops();fclose(b);fclose(f);
 printf("PASS 216 tones, nested loop, stress, odd symmetry, reset. Extra bytes/channel %zu\n",sizeof(LoadedCore));
}

