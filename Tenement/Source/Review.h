#pragma once
#include "Optimizer.h"
#include "Timbre.h"

namespace home {
// All analysis here happens on Desk commands, outside processBlock.
struct Review {
    enum Phase { Idle, NoMove, Offer, Playing, Better, Declined, Mismatch, Saved };
    Phase phase=Idle;
    struct Source {
        int id=0;
        uint64_t settings=0;
        std::vector<float> power;
        Auditory bands{};
        int start=-1;
        bool matches(const Source& b)const{
            if(id!=b.id||settings!=b.settings||start!=b.start||power.size()!=b.power.size())return false;
            auto near=[](const auto& a,const auto& z){
                double total=0,diff=0;
                for(size_t j=0;j<a.size();j++){
                    total+=a[j]+z[j];diff+=std::abs(a[j]-z[j]);
                }
                return diff<=.005*total+1.e-12;
            };
            return near(power,b.power)&&near(bands,b.bands);
        }
    };
    std::vector<Source> baseline;
    int target=-1,role=0,band=0,first=0,end=0,house=0;
    float from=0,to=0,score=0,trial=0,raw=0,trialRaw=0;
    Timbre original;
    std::vector<float> focus;
    // Match total power on each stem independently. Uniform gain alone must
    // leave the competition metric unchanged. A silent output cannot win.
    static bool matchPower(Stats& wet,double dryPower,double wetPower){
        if(!(dryPower>0&&wetPower>1.e-8*dryPower)||!wet.n)return false;
        float ratio=float(dryPower/wetPower),amp=std::sqrt(ratio);
        wet.level*=amp;
        for(auto& v:wet.energy)v*=ratio;
        for(int j=0;j<wet.n;j++){
            auto& f=wet.f[j];
            for(auto& v:f.e)v*=ratio;
            for(auto& v:f.bands)v*=ratio;
            for(auto& v:f.shortPower)v*=ratio;
            for(auto& v:f.shortLow)v*=ratio;
            for(auto& row:f.slices)for(float& v:row)v*=ratio;
            f.peak*=amp;f.full*=ratio;f.hp*=ratio;
        }
        return true;
    }
    static float meanRisk(const std::vector<Stats>& data,const std::vector<Plan>& plans,int key){
        double sum=0;int n=0;
        for(size_t i=0;i<data.size();i++)if(data[i].role==key&&data[i].n){
            sum+=plans[i].riskBefore;n++;
        }
        return n?float(sum/n):0.f;
    }
    bool passes(const Timbre& t)const{
        return !t.muted&&t.active>=5&&score-trial>=.002f&&trialRaw<raw&&
            t.level>=original.level-1.25f&&t.change<=original.change+.04f&&
            (!original.onsets||(t.onsets==original.onsets&&t.attack>=original.attack-1.5f));
    }
};
}
