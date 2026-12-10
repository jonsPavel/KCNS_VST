// Time only the phrase stage of Build with prepared levels and indices.
#include "Optimizer.h"
#include <chrono>
#include <iostream>
using namespace home;
using namespace home::collective;
int main(){
    constexpr int tracks=8;
    std::vector<Stats> data(tracks);
    std::vector<Lane> lanes(tracks);
    std::vector<balance::Level> levels(tracks);
    std::vector<int> times(N);
    std::vector<Window> mix(N);
    for(int j=0;j<tracks;++j){
        auto& a=data[j];a.role=j==0?Lead:j<4?Double:Guitar;
        a.level=.03f;a.n=N;a.f.resize(N);
        for(int i=0;i<N;++i){
            times[i]=i;lanes[j].index.push_back(i);
            a.f[i].time=i;
            a.f[i].e[3]=(j>=4||(i+7*j)%150<55)?.0009f:.00000081f;
        }
        levels[j]=balance::estimate(a);
    }
    for(int i=0;i<N;++i)mix[i].vocalActivity=keyActivity(data[0].f[i],levels[0].rms);
    std::vector<double> us;
    double checksum=0;
    for(int trial=0;trial<210;++trial){
        std::vector<Plan> plans(tracks);
        for(auto& p:plans)p.trim=-2;
        auto start=std::chrono::steady_clock::now();
#ifdef PREVIOUS
        buildPhrases(data,lanes,times,mix,levels,plans);
#else
        buildPhrases(data,lanes,times,levels,plans);
#endif
        auto end=std::chrono::steady_clock::now();
        for(auto& p:plans)for(float x:p.phrase)checksum+=x;
        if(trial>=10)us.push_back(std::chrono::duration<double,std::micro>(end-start).count());
    }
    std::sort(us.begin(),us.end());
    std::cout<<"8 tracks 10 min n=200 us median="<<us[99]<<" p99="<<us[197]<<" max="<<us.back()<<" checksum="<<checksum<<std::endl;
    return checksum>0?0:1;
}
