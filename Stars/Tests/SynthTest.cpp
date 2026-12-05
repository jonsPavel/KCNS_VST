#include "../Source/Synth.h"
#include <cstdio>
#include <vector>
#include <chrono>
#include <random>
#include <cassert>
using namespace prism;
int main(){
    Synth s;
    std::mt19937 rng(173);
    float peak=0;
    for(int i=0;i<96;i++){
        Patch p{};auto u=[&]{return rng()/4294967296.f;};
        p.a=u();p.b=u();p.unison=u();p.detune=u();p.fine=u();p.mix=u();p.oct=u();p.cut=u();p.res=u();
        p.release=.1f;p.attack=.015f;p.sustain=.6f;p.decay=.3f;p.scan=u();p.env=u();p.fm=u();p.noise=.01f;
        auto render=[&](int block){
            s.prepare(std::array<double,4>{44100,48000,96000,192000}[i%4]);
            s.noteOn(i%90+20,.82f,p);
            std::vector<float> l(24576),r(l.size());
            for(int k=0;k<24576;){if(k==4096)s.noteOff(i%90+20);
                int n=std::min(block,(k<4096?4096:24576)-k);
                s.render(l.data()+k,r.data()+k,n,p); k+=n;}
            l.insert(l.end(),r.begin(),r.end());return l;
        };
        auto a=render(127),b=render(128);
        assert(a==b);assert(a.back()==0);
        float pk=0;for(float z:a){assert(std::isfinite(z));pk=std::max(pk,std::abs(z));}
        assert(pk>1e-6f);peak=std::max(peak,pk);
    }
    printf("96 patches, blocks 127 / 128 bit-identical, peak %.5f, sizeof(Synth) %zu shared tables %zu\n",peak,sizeof(Synth),sizeof(osc_detail::Tables));
    for(int voices:{1,16})for(int depth:{1,3,5}){
        Patch p{};p.a=.34f;p.b=.67f;p.oct=.75f;p.fine=.56f;p.mix=.45f;p.cut=.63f;p.sustain=.72f;p.fm=.15f;
        p.scan=.68f;p.depth=.41f;p.detune=.32f;p.unison=.25f*(depth-1);s.prepare(48000);
        for(int k=0;k<voices;k++)s.noteOn(37+3*k,.82f,p);
        using Clock=std::chrono::steady_clock;
        std::vector<double> times;
        for(int i=0;i<1200;i++){float l[128]{},r[128]{};
            auto start=Clock::now();s.render(l,r,128,p);auto end=Clock::now();
            assert(std::isfinite(l[127]));
            if(i>=200)times.push_back(std::chrono::duration<double,std::micro>(end-start).count());}
        std::sort(times.begin(),times.end());
        printf("voices %d unison %d 48k 128 frames, 1000 blocks: p50 %.2f us p99 %.2f us max %.2f us\n",voices,depth,times[499],times[989],times.back());
    }
}
