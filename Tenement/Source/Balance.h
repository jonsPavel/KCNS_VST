#pragma once
#include "Core.h"
namespace home::balance {
// Build only. Keep the absolute peak and the original 10 ms key envelopes intact.
struct Level {
    float rms=0;
    int support=0;
    double ceiling=1.e30,floor=0;
};
inline double energy(const Frame& f){
    double sum=0;
    for(float v:f.e)sum+=v;
    return std::isfinite(sum)&&sum>0?sum:0.;
}
inline Level estimate(const Stats& a){
    Level result{a.level,a.n};
    if(a.n<8)return result;
    std::vector<double> x;
    x.reserve(a.n);
    for(int i=0;i<a.n;++i){
        double e=energy(a.f[i]);
        if(e>1.e-12)x.push_back(e);
    }
    if(x.size()<8)return result;
    std::sort(x.begin(),x.end());
    // Isolated overshoots may not define an entire phrase. Recurrent drum
    // attacks are intentional. Do not winsorize drums or one-shot effects.
    bool impulse=a.role==Kick||a.role==Drums||a.role==FX;
    if(!impulse){
        double third=x[x.size()-3];
        result.ceiling=4*third;
    }
    double sum=0;for(auto e:x)sum+=std::min(e,result.ceiling);
    double mean=sum/x.size();
    // Reject low leakage relative to this source, not an absolute dBFS gate.
    // Two bounded passes. Preserve short intentional notes as their own data.
    for(int pass=0;pass<2;++pass){
        double threshold=mean*(impulse?.0004:.004);
        // A decaying kick can span the entire low end of the distribution.
        // Only discard a distinct low cluster separated by at least 8 dB.
        if(impulse){
            auto it=std::lower_bound(x.begin(),x.end(),threshold);
            if(it==x.end()||it==x.begin()||*it<6.31*it[-1])break;
        }
        double power=0;int n=0;
        for(auto e:x)if(e>=threshold){power+=std::min(e,result.ceiling);++n;}
        if(!n)break;
        mean=power/n;result.support=n;result.floor=threshold;
    }
    if(mean>0&&std::isfinite(mean))result.rms=float(std::sqrt(mean));
    return result;
}
inline float median(std::vector<float>& v){
    std::sort(v.begin(),v.end());return .5f*(v[(v.size()-1)/2]+v[v.size()/2]);
}
struct Reference{
    std::array<std::vector<float>,Desk> stable,all;
    void add(int role,const Level& level){
        float v=20*std::log10(level.rms/weight(role));
        all[role].push_back(v);
        if(level.support>=8)stable[role].push_back(v);
    }
    float centre(){
        std::vector<float> roles;
        for(auto& group:stable)if(!group.empty())roles.push_back(median(group));
        if(roles.size()<2){
            roles.clear();
            for(auto& group:all)if(!group.empty())roles.push_back(median(group));
        }
        return roles.empty()?0.f:median(roles);
    }
};
}
