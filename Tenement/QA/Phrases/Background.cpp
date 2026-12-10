// Deterministic modulated noise, band energies from Engine.
// Report detector decisions only, no playback or classification labels.
#include "Optimizer.h"
#include <iostream>
#include <random>
using namespace home;
int main(int argc,char**){
    // Separate seeds, wider noise modulation, variable burst level and fade.
    const bool varied=argc>1;
    const bool harmonics=argc>2;
    constexpr int count=32,frames=36;
    for(int hz:{25,40,50,60,65,70,75,80,100,250,1000}){
        int found=0;
        for(int seed=0;seed<count;seed++){
            Engine engine;engine.prepare(48000);
            std::mt19937 rng(seed+(varied?173:0));
            Stats a;a.n=frames;
            collective::Lane lane;
            for(int t=0;t<frames;t++){
                lane.index.push_back(t);
                auto& f=a.f[t];f.time=t;
                for(int i=0;i<1920;i++){
                    int pos=t*1920+i;
                    double phase=6.283185307179586*pos/48000;
                    float noise=float(double(rng())/4294967296.-.5);
                    float x=.001f*noise*(1+(varied?.18:.10)*std::sin(phase*1.3+seed));
                    if(t>=12&&t<24){
                        float gain=.00085f;
                        if(varied){
                            float fade=std::min(pos-12*1920,24*1920-1-pos)/2400.f;
                            gain=(.00065f+.00005f*(seed%6))*std::min(1.f,fade);
                        }
                        double p=hz*phase+seed;
                        double tone=std::sin(p);
                        if(harmonics)tone=(tone+.50*std::sin(2*p)+.35*std::sin(3*p)+.25*std::sin(4*p))/std::sqrt(1.435);
                        x+=gain*tone;
                    }
                    auto split=engine.split(x,0);
                    for(int b=0;b<B;b++)f.e[b]+=split[b]*split[b]/1920;
                }
            }
            std::vector<unsigned char> held;
            collective::markQuietReplies(a,lane,.012f,held,a.n);
            found+=!held.empty()&&held[18];
        }
        std::cout<<"Hz="<<hz<<" held="<<found<<"/"<<count<<std::endl;
    }
}
