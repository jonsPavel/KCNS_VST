#pragma once
#include "Balance.h"
namespace home::ensemble {
// Build thread only. One vote per active role; layers share their role's power.
using Roles=std::array<double,Desk>;
inline double active(const Frame& f,const balance::Level& l){
    double e=balance::energy(f);
    return e>=std::max(l.floor,.01*l.rms*l.rms)?std::min(e,l.ceiling):0.;
}
inline void fit(const std::vector<Stats>& data,const std::vector<balance::Level>& levels,
                const std::vector<int>& times,std::vector<Plan>& plans){
    std::vector<Roles> power(times.size(),Roles{});
    auto usable=[&](size_t j){
        int r=data[j].role;
        return r>Off&&r<FX&&levels[j].support>=8&&levels[j].rms>0;
    };
    auto each=[&](size_t j,auto fn){
        auto& a=data[j];size_t k=0;
        for(int i=0;i<a.n;i++){
            auto& f=a.f[i];double e=active(f,levels[j]);if(!e)continue;
            while(k<times.size()&&times[k]<f.time)++k;
            if(k<times.size()&&times[k]==f.time)fn(k,e);
        }
    };
    for(size_t j=0;j<data.size();j++)if(usable(j)){
        int r=data[j].role;double w=weight(r);
        each(j,[&](size_t k,double e){power[k][r]+=e/(w*w);});
    }
    for(size_t j=0;j<data.size();j++){
        auto& a=data[j];auto& p=plans[j];p.trim=0;
        if(!usable(j)||a.amount<=0)continue;
        Roles energy{},own{},shared{};int bucket=-1,count=0,frames=0;
        std::vector<float> differences,db;
        auto flush=[&](){
            if(count>=3){
                db.clear();db.push_back(0);
                // Compare each pair only on their common ticks. A short entrance
                // must not be measured against the entire sustained phrase.
                for(int r=Lead;r<FX;r++)if(shared[r]>=3)
                    db.push_back(float(10*std::log10(energy[r]/own[r])));
                if(db.size()>1){
                    differences.push_back(balance::median(db));
                    frames+=count;
                }
            }
            count=0;energy={};own={};shared={};
        };
        each(j,[&](size_t k,double){
            int t=times[k]/10;
            if(t!=bucket){flush();bucket=t;}
            auto& x=power[k];
            int votes=0;for(double v:x)votes+=v>0;
            if(votes<2)return;
            ++count;
            for(int r=Lead;r<FX;r++)if(r!=a.role&&x[r]>0){
                energy[r]+=x[r];own[r]+=x[a.role];++shared[r];
            }
        });
        flush();
        if(frames<25||differences.size()<4)continue;
        float delta=balance::median(differences);

        for(auto& v:differences)v=std::abs(v-delta);
        float spread=balance::median(differences);
        // Shrink unstable decisions. A narrow dead zone avoids chasing tiny errors.
        float trust=std::min(1.f,frames/75.f)/(1.f+.10f*spread);
        float gain=.72f*trust*std::copysign(std::max(0.f,std::abs(delta)-.35f),delta);
        float peak=.001f;
        for(int i=0;i<a.n;i++)peak=std::max(peak,a.f[i].peak);
        float cap=std::clamp(20*std::log10(.85f/peak),0.f,4.f);
        if(a.role!=Lead&&a.role!=Kick)
            cap*=1.f-std::clamp((p.riskBefore-.10f)/.30f,0.f,1.f);
        p.trim=std::clamp(gain,-6.f,cap);
    }
}
}
