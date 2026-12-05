#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <immintrin.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>
using namespace std;
using Fn=void(*)(unsigned,float*,float*,unsigned,float*);
extern "C" void cpp_process(unsigned,float*,float*,unsigned,float*);
extern "C" void rust_process(unsigned,float*,float*,unsigned,float*);
constexpr int sizes[]={0,0,16,0,128,32769,32,0,128};
const char* names[]={"empty","gain","eq4","sat","fir64","delay","synth16","chain","firAVX","chainAVX"};
const char* modes[]={"cpp","rust","hybrid"};
using V=vector<float>;
struct Node {unsigned k; Fn fn; V state;};
struct Graph {
 vector<Node> nodes;
 int bytes=0;
 Graph(unsigned kind,int count,int mode){
   for(int i=0;i<count;i++){
     auto add=[&](unsigned k){
       bool rs=mode==1 || (mode==2 && (k==3 || k==4 || k==8));
       nodes.push_back({k,rs?rust_process:cpp_process,V(max(1,sizes[k]))});
       bytes+=sizes[k]*4;
     };
     if(kind==7 || kind==9){for(unsigned k:{1,2,3,4,5})add(k==4 && kind==9?8:k);}else add(kind);
   }
 }
 void run(float*l,float*r,unsigned n){
   for(auto&x:nodes)x.fn(x.k,l,r,n,x.state.data());
 }
};
long long ticks(){LARGE_INTEGER t; QueryPerformanceCounter(&t);return t.QuadPart;}
size_t privateBytes(){
 PROCESS_MEMORY_COUNTERS_EX info{};
 if(!GetProcessMemoryInfo(GetCurrentProcess(),(PROCESS_MEMORY_COUNTERS*)&info,sizeof info))exit(5);
 return info.PrivateUsage;
}
int main(int argc,char**argv){
 _mm_setcsr(_mm_getcsr()|0x8040);
 if(argc==3){
   int k=atoi(argv[1]),m=atoi(argv[2]);
   if(k<1||k>9||m<0||m>2)return 6;
   V l(128,0.01f),r(128,0.02f);
   Graph warm(k,1,m);warm.run(l.data(),r.data(),128);
   auto before=privateBytes();
   Graph g(k,256,m);g.run(l.data(),r.data(),128);
   auto after=privateBytes();
   printf("%s,%s,256,%d,%lld,%.8f\n",names[k],modes[m],g.bytes,(long long)after-(long long)before,l[0]);
   return 0;
 }
 LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);
 mt19937 rng(1234);
 V src(2*65536);
 for(float&x:src)x=(int(rng()%20001)-10000)*0.00005f;
 src[0]=1;src[65536]=-1;
 double err=0;
 for(int k=0;k<=9;k++){
   V ref=src; Graph a(k==8?4:k==9?7:k,1,0);
   a.run(ref.data(),ref.data()+65536,65536);
   for(int mode=0;mode<=((k==7||k==9)?2:1);mode++)for(int n:{1,64,127,512,777}){
     V test=src;Graph b(k,1,mode);
     for(int i=0;i<65536;i+=n)b.run(test.data()+i,test.data()+65536+i,min(n,65536-i));
     for(int i=0;i<int(test.size());i++){
       if(!isfinite(test[i])||!isfinite(ref[i]))return 2;
       err=max(err,abs(double(test[i])-ref[i]));
     }
   }
 }
 fprintf(stderr,"validation max_abs=%.12g QPC=%lld Hz MSVC=%d\n",err,freq.QuadPart,_MSC_FULL_VER);
 if(err>1e-5)return 3;
 puts("pass,task,mode,frames,copies,state_bytes,batch,observations,p50_us,p95_us,p99_us,max_us,mean_us,p99_pct48,p99_pct96,late48,late96,checksum");
 struct Job {int k,n,c;};
 vector<Job> jobs;
 for(int k=0;k<=9;k++)for(int n:{64,128,512})for(int c:{1,16})if(k!=0||c==1)jobs.push_back({k,n,c});
 for(int pass=1;pass<=3;pass++){
   shuffle(jobs.begin(),jobs.end(),rng);
   for(auto [k,n,c]:jobs){
     vector<int> modeset={0,1};if(k==7||k==9)modeset.push_back(2);
     shuffle(modeset.begin(),modeset.end(),rng);
     for(int m:modeset){
       Graph graph(k,c,m);
       const int batch=k==0?4096:1, obs=k==0?500:2000;
       V l(n),r(n);vector<double>d(obs);double sum=0,check=0;
       int late48=0,late96=0;
       for(int i=-160;i<obs;i++){
         int pos=((i+160)*n)%65536;
         copy_n(src.data()+pos,n,l.data());copy_n(src.data()+65536+pos,n,r.data());
         auto start=ticks();
         for(int b=0;b<batch;b++)graph.run(l.data(),r.data(),n);
         auto end=ticks();
         if(i<0)continue;
         double us=(end-start)*1e6/freq.QuadPart/batch;
         d[i]=us;sum+=us;check+=l[i%n]+r[n-1-i%n];
         late48+=us>n*1e6/48000;late96+=us>n*1e6/96000;
       }
       if(!isfinite(check))return 4;
       sort(d.begin(),d.end());double p99=d[obs*99/100-1];
       printf("%d,%s,%s,%d,%d,%d,%d,%d,%.9f,%.9f,%.9f,%.9f,%.9f,%.6f,%.6f,%d,%d,%.12g\n",
          pass,names[k],modes[m],n,c,graph.bytes,batch,obs,d[obs/2-1],d[obs*95/100-1],p99,d.back(),sum/obs,p99*4.8/n,p99*9.6/n,late48,late96,check);
       fflush(stdout);
     }
   }
 }
}
