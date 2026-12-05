#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <array>
#include <vector>
#include <thread>
#include <cstdio>
#include <random>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace {
constexpr int warm=160, count=2000;
long long tick(){LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart;}
double usec;
void check(bool ok){if(!ok){std::fprintf(stderr,"test failed: %lu\n",GetLastError());std::abort();}}
struct alignas(64) Track {
    float samples[2][512]{};
    float state[2][4][2]{};
    unsigned rng=0;
    void run(int n){
        for(int c=0;c<2;c++){
            auto *p=samples[c];
            for(int i=0;i<n;i++){
                rng=1664525u*rng+1013904223u;
                p[i]=(int(rng>>8)-8388608)*0x1p-24f;
            }
            for(auto &z:state[c]){
                float a=z[0],b=z[1];
                for(int i=0;i<n;i++){
                    float v=p[i]*0.097631073f,y=v+a;
                    a=(v+v+0.94280904f*y)+b;
                    b=v-0.33333333f*y;
                    p[i]=y;
                }
                z[0]=a;z[1]=b;
            }
        }
    }
};
struct Graph {
    std::vector<Track> tracks;
    float out[2][512]{};
    int n;
    Graph(int voices,int frames):tracks(voices),n(frames){
        for(int j=0;j<voices;j++)tracks[j].rng=0x900daba1u+79u*j;
    }
    void process(int id,int workers){
        int num=int(tracks.size())/workers;
        for(int j=id*num;j<(id+1)*num;j++)tracks[j].run(n);
    }
    void mix(){
        for(int c=0;c<2;c++){
            std::fill_n(out[c],n,0.f);
            for(auto &tr:tracks)for(int i=0;i<n;i++)out[c][i]+=tr.samples[c][i];
        }
    }
};
// Synchronizing with sleeping workers models a host scheduling barrier.
// Never use this blocking code inside the process() method of a plug-in.
struct Pool {
    Graph& graph;
    int k;
    HANDLE start[3]{},done[3]{};
    std::thread th[3];
    std::atomic<bool> stop{false};
    Pool(Graph& g,int threads):graph(g),k(threads){
        for(int i=0;i<k-1;i++){
            start[i]=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            done[i]=CreateEventW(nullptr,FALSE,FALSE,nullptr);
            check(start[i]&&done[i]);
            th[i]=std::thread([this,i]{
                for(;;){
                    check(WaitForSingleObject(start[i],10000)==WAIT_OBJECT_0);
                    if(stop.load())return;
                    graph.process(i+1,k);
                    check(SetEvent(done[i])!=0);
                }
            });
        }
    }
    ~Pool(){
        stop=true;
        for(int i=0;i<k-1;i++){
            check(SetEvent(start[i])!=0);
            th[i].join();
            CloseHandle(start[i]);CloseHandle(done[i]);
        }
    }
    void run(){
        for(int i=0;i<k-1;i++)check(SetEvent(start[i])!=0);
        graph.process(0,k);
        if(k>1)check(WaitForMultipleObjects(k-1,done,TRUE,10000)==WAIT_OBJECT_0);
        graph.mix();
    }
};
struct Sampler {
    std::vector<float> bank;
    unsigned shift,seed=291781u;
    float out[2][512]{};
    explicit Sampler(int kib):bank(size_t(kib)*256){
        // Use the high bits of the hash as address, common 13 bits for sample
        // value. Same output at every bank size, different memory locality.
        shift=32;
        for(auto s=bank.size();s>1;s>>=1)--shift;
        for(size_t j=0;j<bank.size();j++)bank[j]=float(int(j>>(19-shift))-4096)*0x1p-16f;
    }
    void run(int n){
        for(int i=0;i<n;i++){
            float a=0,b=0;
            for(int j=0;j<16;j++){
                seed=1664525u*seed+1013904223u;
                float v=bank[seed>>shift];
                if(j&1)a+=v;else b+=v;
            }
            out[0][i]=a;out[1][i]=b;
        }
    }
};
struct Job {int n,tracks,workers,kib;};
template<typename Run> void bench(int pass,Job j,float (&out)[2][512],Run run){
    std::array<double,count> times;
    unsigned long long digest=14695981039346656037ull;
    int late=0;
    for(int i=-warm;i<count;i++){
        auto t=tick();run();auto dt=tick()-t;
        if(i<0)continue;
        times[i]=dt*usec;
        late+=times[i]>j.n*1e6/48000;
        for(auto& ch:out)for(int f=0;f<j.n;f++){
            check(std::isfinite(ch[f]));
            uint32_t v=0;std::memcpy(&v,&ch[f],4);
            digest=(digest^v)*1099511628211ull;
        }
    }
    std::sort(times.begin(),times.end());
    std::printf("%d,%s,%d,%d,%d,%d,%d,%.4f,%.4f,%.4f,%d,%016llx\n",pass,
        j.kib?"bank":"tracks",j.n,j.tracks,j.workers,j.kib,count,
        times[count/2-1],times[count*99/100-1],times.back(),late,digest);
    std::fflush(stdout);
}
}
int main(){
    LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);usec=1e6/freq.QuadPart;
    std::fprintf(stderr,"MSVC %d, QPC %lld Hz\n",_MSC_FULL_VER,freq.QuadPart);
    std::puts("pass,task,frames,tracks,threads,bank_kib,observations,p50_us,p99_us,max_us,late48,hash");
    std::mt19937 gen(2101145); std::vector<Job> jobs;
    for(int n:{64,128,512})for(int tracks:{4,32})for(int k:{1,2,4})jobs.push_back({n,tracks,k,0});
    for(int kib:{32,512,4096,32768,131072})jobs.push_back({128,0,1,kib});
    for(int p=1;p<=3;p++){
        std::shuffle(jobs.begin(),jobs.end(),gen);
        for(Job j:jobs){
            if(j.kib){
                Sampler s(j.kib);bench(p,j,s.out,[&]{s.run(j.n);});
            } else {
                Graph g(j.tracks,j.n);Pool pool(g,j.workers);
                bench(p,j,g.out,[&]{pool.run();});
            }
        }
    }
}
