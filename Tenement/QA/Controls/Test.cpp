#include "Core.h"
#include <cassert>
#include <iostream>
#include <memory>
using namespace home;
int main(){
    for(int fs:{44100,48000,96000}){
        auto cap=std::make_unique<Capture>();
        Engine e;e.prepare(fs);
        Settings s;s.amount=1;s.splitYield=true;s.then=false;
        s.independent.fill(1);s.cut=.5f;s.role=Guitar;
        for(int k=0;k<B;k++)s.controls[k].set(fs,100,12.1f,9,9);
        s.controls[0].set(fs,0,12.1f,9,9);
        s.controls[1].set(fs,150,3,5,85);
        s.controls[2].set(fs,50,12.1f,9,9);
        s.controls[3].set(fs,150,12.1f,9,9);
        s.controls[4].set(fs,100,0,1,1);
        auto run=[&](int n){
            for(int i=0;i<n;i++){
                float x=.01f,y=.01f;e.process(x,y,0,s,0,1,*cap,-1);
                assert(std::isfinite(x)&&x==y);
            }
        };
        run(int(std::round(fs*.005)));
        float limit=1-std::pow(10.f,-.15f);
        assert(std::abs(e.cut[1]/limit-.63212f)<.002f);
        run(fs/4);assert(e.cut[0]==0&&e.cut[4]==0);
        assert(std::abs(e.cut[1]-limit)<.0001f);
        assert(std::abs(e.cut[2]-.25f)<.0001f&&std::abs(e.cut[3]-.75f)<.0001f);
        assert(std::abs(e.cut[5]-.5f)<.0001f);
        s.independent.fill(0);run(int(std::round(fs*.085)));
        assert(std::abs(e.cut[1]/limit-.367879f)<.0005f);
        assert(e.cut[2]<.0001f);
        float ext=0,old=0,ref=0;
        for(int i=0;i<fs;i++){
            float key=i<fs/3?.62f:0;
            ref+=e.pole*(key-ref);
            old=s.controls[1].step(old,ext,key,0,e.pole);
            assert(std::abs(ref-old)<.00001f);
        }
        e.clear();s.amount=0;s.independent.fill(1);run(100);
        for(float z:e.cut)assert(!z);
        std::cout<<fs<<" Hz PASS depth, range, attack, release, key, authority\n";
    }
}
