// Extra Result calculation only. Synthetic frames, no audio device.
#include "Review.h"
#include <chrono>
#include <iostream>
using namespace home;
int main(){
    constexpr int roles[]={Lead,Double,Guitar,Synth,Drums,Bass,Kick,FX};
    for(int frames:{1500,15000}){
        std::vector<Stats> dry(8);
        std::vector<Review::Source> sources(8);
        for(int j=0;j<8;j++){
            auto& a=dry[j];a.role=roles[j];a.level=.08f;a.n=frames;a.amount=0;
            a.f.resize(frames);
            for(int i=0;i<frames;i++){
                auto& f=a.f[i];f.time=i;f.e[3]=.0064f;f.shortPower.fill(.0064f);
                f.bands[6]=.0032f;f.bands[5+j]=.0032f;
            }
            auto& s=sources[j];s.rate=48000;s.id=j+1;s.span={0,1920LL*frames};s.power.resize(frames);
        }
        auto wet=dry;
        auto matched=optimise(wet);
        Review::VocalMix report;
        std::vector<double> elapsed;
        for(int n=0;n<22;n++){
            auto start=std::chrono::steady_clock::now();
            report.measure(dry,wet,matched,sources);
            auto finish=std::chrono::steady_clock::now();
            if(!report.result.id||report.result.rises)return 1;
            if(n>=2)elapsed.push_back(std::chrono::duration<double,std::milli>(finish-start).count());
        }
        std::sort(elapsed.begin(),elapsed.end());
        std::cout<<"8 tracks frames="<<frames<<" ms median="<<elapsed[9]<<" max="<<elapsed.back()<<std::endl;
    }
}
