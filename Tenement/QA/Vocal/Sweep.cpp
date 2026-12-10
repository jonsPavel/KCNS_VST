#include "Vocal.h"
#include <iostream>
using namespace home;
int main(){
    vocal::Probe p;p.reserve();
    int results[vocal::paths]={};
    for(int a:{14,18,22,26})for(int b:{10,15,20,25,30,40,55,70})for(int length:{3,5,7})for(int offset:{0,8,15}){
        p.begin(48000,1);unsigned seed=51;Blade::Filter noise;auto band=Blade::design(2,48000);
        for(int i=0;i<96000;i++){
            int t=i/1920;
            float x=((t%25)>=13?.01f*a:.044f)*std::sin(6.283185307*300*i/48000);
            seed=1664525u*seed+1013904223u;
            if(t%25>=offset&&t%25<offset+length)x=.01f*b*noise.run(float(seed>>8)/8388608.f-1,band);
            p.push(t,x,x);
        }
        p.finish();auto d=p.result(1);if(d.id>=0)results[d.id]++;
        if(vocal::whisperFirst(d.id))std::cout<<a<<" "<<b<<" "<<length<<" "<<offset<<" pick="<<d.id<<" score="<<d.score<<" prior="<<d.merit[vocal::profile(d.id)]<<std::endl;
    }
    for(int n:results)std::cout<<n<<" ";
}