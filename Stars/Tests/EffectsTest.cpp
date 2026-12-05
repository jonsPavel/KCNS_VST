#include "../Source/Effects.h"
#include <vector>
#include <chrono>
#include <cstdio>
#include <new>
#include <cstdlib>
#include <cassert>
static int allocations=0;
void* operator new(std::size_t n){++allocations;auto p=std::malloc(n);if(!p)throw std::bad_alloc();return p;}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
int main(){
    using prism::Effects;
    for(int sr:{8000,44100,48000,96000,192000}){
        Effects fx;fx.prepare(sr);
        const int n=sr*2;
        std::vector<float> l(n),r(n),a(n),b(n);
        for(int i=0;i<n;i++){l[i]=.3f*std::sin(i*.043f);r[i]=.4f*std::cos(i*.031f);}
        a=l;b=r;
        const int start=allocations;
        fx.process(l.data(),r.data(),n,0,0,0,0,0,0,0,0);
        assert(l==a&&r==b);
        fx.reset();
        auto run=[&](int block){
            for(int j=0;j<n;j+=block)fx.process(l.data()+j,r.data()+j,std::min(block,n-j),.35f,.4f,.24f,.21f,.38f,.38f,.65f,.34f);
        };
        auto clock=std::chrono::steady_clock::now();
        run(128);
        auto cost=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-clock).count()*128/n;
        l.swap(a);r.swap(b);fx.reset();run(73);
        assert(l==a&&r==b);
        auto impulse=[&](){fx.reset();std::fill(l.begin(),l.end(),0.f);r=l;l[0]=r[0]=1;};
        impulse();fx.process(l.data(),r.data(),n,0,0,1,0,.7f,0,0,0);
        int t=sr/25;
        assert(l[t]>.65f&&r[t]==0&&r[2*t]>.38f);
        impulse();fx.process(l.data(),r.data(),n,0,0,0,0,0,1,.86f,.43f);
        double tail=0;
        for(int i=sr/5;i<n;i++)tail+=std::abs(l[i]-r[i]);
        assert(tail>.001);
        float peak=0;
        for(int j=0;j<n;j+=128){
            fx.process(l.data()+j,r.data()+j,std::min(128,n-j),1,1,1,(j%256)?1.f:0.f,1,1,1,1);
            for(int i=j;i<std::min(n,j+128);i++){
                assert(std::isfinite(l[i])&&std::isfinite(r[i]));
                peak=std::max(peak,std::max(std::abs(l[i]),std::abs(r[i])));
            }
        }
        assert(start==allocations);
        std::printf("%d Hz: avg %.2f us/128, stereo tail %.3f, peak %.4f, process allocs %d\n",sr,cost,tail,peak,allocations-start);
    }
    puts("PASS dry bypass / block size 128 vs 73 / ping-pong timing / FDN tail / automation / reset");
}

