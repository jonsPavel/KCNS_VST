#pragma once
#include "Core.h"
#include "Balance.h"
namespace home {
// Building at zero prepares the full plan but sends zero to playback.
// A channel ceiling of zero always excludes it from assignment.
inline float buildAmount(float authority,float ceiling){
    return .01f*std::min(authority>0?authority:100.f,ceiling);
}
// A shared nominal power allowance only for overlapping layers of one role.
// Active share uses source power and occupancy, never signed sample correlation.
inline std::vector<float> rolePenalty(const std::vector<Stats>& tracks,const std::vector<int>& times,
                                    const std::vector<balance::Level>* levels=nullptr){
    std::vector<float> penalty(tracks.size());
    for(int role:{Double,Guitar,Synth,FX}){
        int members=0;
        for(auto& a:tracks)if(a.role==role&&a.n>0&&a.level>1.e-7f&&std::isfinite(a.level))++members;
        if(members<2)continue;
        std::vector<double> total(times.size()),squares(times.size());
        auto each=[&](size_t track,auto fn){
            const auto& a=tracks[track];
            size_t k=0;
            for(int i=0;i<a.n;++i){
                auto& f=a.f[i];
                while(k<times.size()&&times[k]<f.time)++k;
                if(k==times.size()||times[k]!=f.time)continue;
                double e=balance::energy(f);
                if(levels){
                    auto& limits=(*levels)[track];
                    if(e<limits.floor)continue;
                    e=std::min(e,limits.ceiling);
                }
                if(e>1.e-12&&std::isfinite(e))fn(k,e);
            }
        };
        auto usable=[&](const Stats& a){return a.role==role&&a.n>0&&a.level>1.e-7f&&std::isfinite(a.level);};
        for(size_t i=0;i<tracks.size();++i)if(usable(tracks[i]))each(i,[&](size_t k,double e){total[k]+=e;squares[k]+=e*e;});
        for(size_t j=0;j<tracks.size();++j){
            auto& a=tracks[j];if(!usable(a)||a.amount<=0)continue;
            double sum=0,weight=0;
            each(j,[&](size_t k,double e){
                double count=total[k]*total[k]/squares[k];
                sum+=e*std::min(4.,10*std::log10(std::max(1.,count)));
                weight+=e;
            });
            if(weight>0)penalty[j]=float(sum/weight);
        }
    }
    return penalty;
}
}
