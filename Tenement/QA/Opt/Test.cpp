#include "../../Source/Optimizer.h"
#include <chrono>
#include <iostream>
#include <cassert>
using namespace home;
int main(){
    std::vector<Stats> test(5);
    Capture cap;
    cap.ear.prepare(48000);
    for(int j=0;j<4;++j){
        cap.arm();cap.begin();
        for(int t=0;t<96000;++t){
            float v=((j%2)||((t/128)%150<=65))?.25f*std::sin(6.283185307179586*t*(j<2?1400:63)/48000):0;
            Bands b{};b[j<2?3:0]=v;
            cap.record(t/1920,b,b,v,v);
        }
        test[j].read(cap,j==0?Lead:j==1?Guitar:j==2?Kick:Bass);
        test[j].amount=.85f;
    }
    auto a=optimise(test);
    for(auto& p:a)std::cout<<"band "<<p.band<<" depth "<<p.depth<<" risk "<<p.riskBefore<<" -> "<<p.riskAfter<<"\n";
    assert(a[1].band==3&&a[3].band==0&&a[1].depth>.10f&&a[3].depth>.10f);
    assert(a[0].depth==0&&a[2].depth==0&&a[4].count==0);
    assert(a[1].env[3]>0&&a[1].env[7]==0);
    assert(a[0].riskAfter<a[0].riskBefore&&a[2].riskAfter<a[2].riskBefore);
    for(float& e:test[0].f[3].e)e*=.0001f;
    for(float& e:test[0].f[3].bands)e*=.0001f;
    auto tail=optimise(test);
    assert(tail[1].env[3]==0&&tail[1].env[2]>0);
    std::cout<<"PASS no dynamic cut on -40 dB key tail\n";
    for(auto& f:test[1].f)f.time+=1000;
    auto d=optimise(test);
    assert(d[1].depth==0&&d[0].riskBefore==0&&d[1].riskAfter==0);
    test[3].amount=0;
    auto b=optimise(test);
    assert(b[3].trim==0&&b[3].depth==0&&b[3].width==1);
    std::vector<Stats> big(32);
    for(auto& s:big){
        s.role=Guitar;s.n=N;s.f.resize(N);s.level=.2f;
        for(int i=0;i<N;++i){
            auto& f=s.f[i];f.time=i;f.e.fill(.005f);f.bands.fill(.003f);f.correlation=.2f;
        }
    }
    big[0].role=Lead;
    auto start=std::chrono::steady_clock::now();
    auto y=optimise(big);
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
    std::cout<<"32 tracks x 15000 frames ms "<<ms<<"\n";
    auto risk=y[0].riskBefore;
    big.resize(2);
    assert(risk>optimise(big)[0].riskBefore);
    std::cout<<"PASS isolation, timing, group competition, locked source and silence\n";
}
