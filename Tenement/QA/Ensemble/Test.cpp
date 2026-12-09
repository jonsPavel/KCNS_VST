#include "Optimizer.h"
#include <cassert>
#include <iostream>
using namespace home;
Stats track(int role,float relative,int width=10,int offset=0){
    Stats a;a.role=role;a.level=weight(role)*relative;
    for(int i=0;i<200;i++)if(i%10<width){
        auto& f=a.f[a.n++];f.time=i+offset;f.e[3]=a.level*a.level;
        f.peak=a.level*1.5f;f.correlation=1;
    }
    return a;
}
int main(){
    auto a=track(Lead,.04f),b=track(Synth,.04f),c=track(Guitar,.04f,3);
    auto equal=optimise({a,b,c},true);
    for(auto& p:equal)assert(p.trim==0);
    auto gap=optimise({a,track(Synth,.17f,10,200)},true);
    assert(gap[0].trim==0&&gap[1].trim==0);
    auto hot=track(Bass,.16f);
    auto mix=optimise({a,b,hot},true);
    assert(mix[2].trim==-6&&mix[0].trim==0);
    hot.amount=0;assert(optimise({a,b,hot},true)[2].trim==0);
    auto soft=track(Lead,.01f);
    auto rise=optimise({soft,b,c},true);
    assert(rise[0].trim==4);
    soft.f[0].peak=.94f;
    assert(optimise({soft,b,c},true)[0].trim==0);
    auto layers=optimise({a,b,b},true);
    assert(layers[1].trim<-.7f&&layers[1].trim==layers[2].trim);
    auto perm=optimise({b,a,b},true);
    assert(perm[1].trim==layers[0].trim&&perm[0].trim==layers[1].trim);
    auto lower=optimise({track(Lead,.02f),track(Synth,.02f),track(Synth,.02f)},true);
    for(int i=0;i<3;i++)assert(std::abs(lower[i].trim-layers[i].trim)<1.e-5);
    auto fx=optimise({a,b,track(FX,.18f)},true);
    for(auto& p:fx)assert(p.trim==0);
    auto few=track(Guitar,.18f);few.n=20;
    assert(optimise({few,b},true)[0].trim==0);
    assert(optimise({a,b,b})[1].trim==optimise({a,b,b},false)[1].trim);
    std::cout<<"PASS simultaneous balance, short entries, gaps, high bass, lock, quiet lead, peak cap, role stacking, permutation, half gain, FX, sparse support, default\n";
}
