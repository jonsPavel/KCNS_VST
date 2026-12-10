// Exercise the actual competition estimator on a repeated one-second scene.
#include "Optimizer.h"
#include <cassert>
#include <iostream>
#include <chrono>
using namespace home;
int main(){
    double maxRisk=0,maxEq=0,analytic=0;
    int cases=0,over=0,changed=0;
    auto start=std::chrono::steady_clock::now();
    for(bool pulse:{false,true})for(float power:{.001f,.0001f,.00001f})
    for(float ratio:{.25f,.6f,1.5f,3.f}){
        Stats a;a.role=Guitar;a.amount=1;a.f.resize(N);
        collective::Lane lane;lane.index.resize(N);
        std::vector<collective::Window> mix(N);
        for(int i=0;i<N;i++){
            auto& f=a.f[i];f.time=i;lane.index[i]=i;
            auto& w=mix[i];w.vocalActivity=1;w.vocal.fill(1);
            f.shortPower.fill(power);
            for(int k=0;k<16;k++){
                // Keep the low bins constant across the context warmup.
                float z=pulse&&k>=4?.05f+.05f*((i%25*7+k*3)%19):1.f;
                f.bands[k]=power*z;
                f.e[collective::broad[k]]+=power*z;
                w.lead[k]=power;
            }
        }
        for(int i=0;i<N;i++){
            auto e=collective::context(a,i);
            for(int k=0;k<16;k++)mix[i].bed[k]=e[k]*ratio;
        }
        auto eval=[&](int n,Plan& plan){
            a.n=n;
            return collective::evaluate(a,lane,mix,&plan);
        };
        Plan shortPlan,longPlan;
        float before=eval(25,shortPlan),after=eval(N,longPlan);
        double drift=std::abs(double(before)-after);
        if(!pulse)analytic=std::max(analytic,std::abs(after-ratio/(1.+ratio)));
        maxRisk=std::max(maxRisk,drift);
        for(int j=0;j<3;j++)maxEq=std::max(maxEq,std::abs(double(shortPlan.eq[j])-longPlan.eq[j]));
        changed+=shortPlan.band!=longPlan.band;
        over+=drift>=.002;++cases;
        std::cout<<pulse<<" "<<power<<" "<<ratio<<" "<<before<<" "<<after<<" "<<drift<<"\n";
    }
    std::cout<<"cases="<<cases<<" drift="<<maxRisk<<" analytic="<<analytic<<" eq_db="<<maxEq
        <<" over="<<over<<" band_changes="<<changed<<" ms="
        <<std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()<<std::endl;
#ifndef BASELINE
    assert(maxRisk<1.e-6&&analytic<1.e-6&&maxEq<1.e-5&&!changed);
#endif
}
