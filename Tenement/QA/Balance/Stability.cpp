#include "Optimizer.h"
#include <iostream>
#include <iomanip>
#include <cassert>
using namespace home;
static void put(Stats& a,int role,int count,float rms,int start=0){
    a.n=count;a.role=role;a.level=rms;
    for(int i=0;i<count;i++){Frame& f=a.f[i];f={};f.time=start+i;f.e[3]=rms*rms;f.peak=1.4f*rms;f.full=rms*rms;f.correlation=1;}
}
static void level(Stats& a){
    double e=0;for(int i=0;i<a.n;i++)e+=a.f[i].e[3];a.level=float(std::sqrt(e/a.n));
}
int main(){
    std::cout<<std::fixed<<std::setprecision(4);
    std::vector<Stats> d(5);
    int roles[]={Lead,Guitar,Synth,Kick,Bass};
    for(int j=0;j<5;j++)put(d[j],roles[j],100,weight(roles[j])*.052f);
    auto ref=optimise(d);
    auto& lead=d[0];lead.f[25].e[3]=.64f;lead.f[25].peak=.98f;level(lead);
    auto burst=optimise(d);
    std::cout<<"single loud 40 ms: lead trim delta "<<burst[0].trim-ref[0].trim<<" dB\n";
    put(lead,Lead,100,.052f);
    for(int i=100;i<1000;++i){lead.f[i].time=i;lead.f[i].e[3]=1.e-7f;}
    lead.n=1000;level(lead);auto gap=optimise(d);
    std::cout<<"36 s quiet bed below phrase: lead trim delta "<<gap[0].trim-ref[0].trim<<" dB\n";
    put(lead,Lead,100,.052f);
    d.resize(6);put(d.back(),Double,100,.003f);
    auto one=optimise(d);
    d.resize(13);for(int j=6;j<13;j++)put(d[j],Double,100,.003f);
    auto eight=optimise(d);
    std::cout<<"one vs eight quiet doubles: lead trim delta "<<eight[0].trim-one[0].trim<<" dB\n";
    std::cout<<"one vs eight quiet doubles: kick trim delta "<<eight[3].trim-one[3].trim<<" dB\n";
#ifdef STABLE
    assert(std::abs(burst[0].trim-ref[0].trim)<.1f && burst[0].trim<=0);
    assert(std::abs(gap[0].trim-ref[0].trim)<.01f);
    for(int j=0;j<5;j++)assert(std::abs(one[j].trim-eight[j].trim)<.01f);
    std::reverse(d.begin(),d.end());auto rev=optimise(d);
    for(size_t j=0;j<d.size();j++)assert(std::abs(rev[d.size()-1-j].trim-eight[j].trim)<1.e-5);
    d.resize(3);put(d[0],Lead,100,.06f);put(d[1],Synth,100,.06f*weight(Synth));put(d[2],Kick,100,.06f*weight(Kick));
    auto before=optimise(d);
    d.resize(4);put(d[3],FX,1,.6f);
    auto hit=optimise(d);
    assert(hit[3].trim<=0);
    for(int j=0;j<3;j++)assert(std::abs(before[j].trim-hit[j].trim)<.01f);
    put(d[0],Lead,100,.01f);d[0].f[9].peak=.99f;
    assert(optimise(d)[0].trim<=0);
    put(d[0],Lead,100,.01f);assert(optimise(d)[0].trim>0);
    d[0].amount=0;assert(optimise(d)[0].trim==0);
    put(d[0],Kick,100,.1f);
    for(int i=0;i<100;i++)d[0].f[i].e[3]=.01f*std::exp(-.13f*i);
    level(d[0]);auto decay=balance::estimate(d[0]);
    assert(decay.support==100&&std::abs(decay.rms-d[0].level)<1.e-6f);
    put(d[0],Lead,100,.003f);d[0].f[10].e[3]=.81f;level(d[0]);
    assert(balance::estimate(d[0]).rms<.0031f);
    std::cout<<"PASS natural decay and high-contrast peak\n";
    std::cout<<"PASS permutation, transient FX, sample peak guard, quiet lead, opt out\n";
#endif
}
