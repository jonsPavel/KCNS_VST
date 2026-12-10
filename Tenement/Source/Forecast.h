#pragma once
#include "Review.h"
#include "BassProjection.h"
namespace home {
struct ForecastFrame {
    std::array<Quarters,B> curve{};
    bool editable=false;
    float extra=0;
};
// Command thread only. Use the measured wet spectrum as the reference.
// Approximate each 10 ms slice by the mean of its exponential envelope.
template<class Read> Review::Forecast forecast(const Review& r,const std::vector<Stats>& wet,
        const collective::Observation& obs,const Settings& s,Read read){
    using namespace collective;
    Review::Forecast out;
    if(r.target<0||size_t(r.target)>=wet.size()||obs.lanes.size()!=wet.size()||
       !s.enabledBands||s.amount<=0||r.from>=74.5f||r.from<=0)return out;
    const auto& target=wet[r.target];
    const auto& indexes=obs.lanes[r.target].index;
    if(!valid(target)||indexes.size()!=size_t(target.n))return out;
    const int key=r.role==Bass?Kick:Lead;
    Review steps;steps.from=r.from;steps.to=r.to;steps.beginSeries();
    struct Time {float decay,mean;};
    auto time=[](float ms){
        float x=10.f/(ms>0?ms:9.f),e=std::exp(-x);
        return Time{e,(1-e)/x};
    };
    Time up[B],down[B];
    for(int k=0;k<B;k++){
        up[k]=time(s.controls[k].lastAttack);down[k]=time(s.controls[k].lastRelease);
    }
    std::array<Bands,4> state{};
    std::vector<std::array<Bands,3>> ratios(target.n);
    double energy=0,projected[3]{};
    BassProjection bass;
    float fs=s.controls[0].lastRate;
    bool phase=r.role==Bass&&target.role==Bass&&fs>=8000&&fs<=768000;
    if(phase)bass.prepare(fs,target.n);
    int previous=-1;
    for(int i=0;i<target.n;i++){
        const auto& f=target.f[i];
        const bool gap=f.time!=previous+1;
        if(gap)state={};
        BassProjection::Cuts cuts{};
        previous=f.time;
        auto row=read(f.time);
        float depth[4]={(r.from+row.extra)*.01f};
        for(int j=0;j<3;j++){
            out.rows[j].depth=steps.series.items[j].depth;
            depth[j+1]=row.editable&&f.time>=r.first&&f.time<r.end?
                out.rows[j].depth*.01f:depth[0];
        }
        for(int k=0;k<B;k++){
            float before=0,after[3]{};
            for(int q=0;q<4;q++){
                float activity=(s.enabledBands&(1u<<k))?row.curve[k][q]:0.f;
                if(k>=2&&activity!=0)phase=false;
                float weight=f.shortPower[q]+1.e-16f;
                for(int j=0;j<4;j++){
                    auto& z=state[j][k];
                    float goal=s.amount*s.controls[k].target(activity*depth[j]);
                    auto coeff=goal>z?up[k]:down[k];
                    float gain=1-goal-(z-goal)*coeff.mean;
                    if(phase&&k<2)cuts[j][k][q]=1-gain;
                    z=goal+(z-goal)*coeff.decay;
                    (j?after[j-1]:before)+=weight*gain*gain;
                }
            }
            for(int j=0;j<3;j++)ratios[i][j][k]=after[j]/before;
            energy+=f.e[k];
            for(int j=0;j<3;j++)projected[j]+=f.e[k]*ratios[i][j][k];
        }
        if(phase)phase=bass.push(i,f,cuts,gap);
    }
    if(phase){
        energy=bass.energy;
        for(int j=0;j<3;j++)projected[j]=bass.power[j];
    }
    if(energy<=1.e-12)return out;
    auto mix=obs.mix;
    float minimum=2;
    for(int j=0;j<3;j++){
        auto& x=out.rows[j];
        if(projected[j]<=1.e-12)continue;
        float match=float(energy/projected[j]);
        x.loss=10*std::log10(match);
        for(int i=0;i<target.n;i++){
            int pos=indexes[i];
            auto& group=mix[pos].group(target.role);
            const auto& base=target.role==Bass?obs.mix[pos].bass:obs.mix[pos].bed;
            auto spec=context(target,i);
            if(phase){
                for(int k=0;k<3;k++)
                    group[k]=std::max(0.f,base[k]-spec[k]+match*bass.values[i][j][k]);
                continue;
            }
            for(int k=0;k<16;k++)
                group[k]=std::max(0.f,base[k]+spec[k]*(match*ratios[i][j][broad[k]]-1));
        }
        double sum=0;int n=0;
        for(size_t i=0;i<wet.size();i++)if(wet[i].role==key&&valid(wet[i])){
            sum+=evaluate(wet[i],obs.lanes[i],mix,nullptr);++n;
        }
        if(!n)return {};
        x.risk=float(sum/n);
        x.assess(r.score);
        if(x.viable)minimum=std::min(minimum,x.risk);
    }
    for(int j=0;j<3;j++)if(out.rows[j].viable&&out.rows[j].risk<=minimum+.002f){
        out.pick=j;break;
    }
    return out;
}
}
