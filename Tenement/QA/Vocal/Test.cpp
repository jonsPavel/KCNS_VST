#include "Vocal.h"
#include <cassert>
#include <iostream>
#include <chrono>
using namespace home;
using namespace home::vocal;
int main(){
    assert(eligible(Lead)&&eligible(Double)&&!eligible(Drums)&&!eligible(Synth));
    Probe p;p.reserve();auto* rows=p.rows.data();
    assert(p.result(0).id==-1);
    for(int rate:{44100,48000,96000}){
        auto start=std::chrono::steady_clock::now();
        for(int type=0;type<6;type++){
            p.begin(rate,type+1);
            uint32_t seed=51;
            Blade::Filter noise;auto band=Blade::design(2,rate);
            int length=type==1?rate/2:rate*4;
            for(int i=0;i<length;i++){
                double t=double(i)/rate;
                float a=type==0?0.f:.10f;
                if(type==3)a=(i/(rate/2))%2?.167f:.044f;
                float x=a*std::sin(6.283185307*t*(type==4?6200:300));
                seed=1664525u*seed+1013904223u;
                if(type==5&&i%rate>rate*.7&&i%rate<rate*.8)
                    x=.15f*noise.run(float(seed>>8)/8388608.f-1,band);
                p.push(i*25/rate,x,x);
            }
            p.finish();auto d=p.result(type+1);
            std::cout<<rate<<" test "<<type<<" decision "<<d.id<<" score "<<d.score<<" makeup "<<d.makeup<<std::endl;
            assert(p.result(type+2).id==-1&&p.rows.data()==rows);
            if(type<2)assert(d.id==-1);
            if(type==2||type==4)assert(d.id==0);
            if(type==3)assert(d.id>0&&breath(d.id).comp&&!whisper(d.id).on);
            if(type==5)assert(d.id>0&&whisper(d.id).on);
            assert(d.makeup<=1.5f&&d.makeup>=0);
        }
        double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
        std::cout<<rate<<" probe time per second of synthetic input "<<elapsed*1000/20.5<<" ms\n";
    }
    std::vector<Row> r(100);
    for(int i=0;i<100;i++){
        float x=i<80?.001f:.01f;
        for(auto& v:r[i].p)v={x,.001f*x,.1f};
        for(int j=1;j<paths;j++)r[i].p[j].level*=i<80?.3f:.15f;
    }
    assert(choose(r.data(),100).id==0);
    Match m;m.configure(0,1.5f,true);assert(m.target==1);
    m.configure(1,1.5f,false);assert(m.target==1);
    m.configure(1,10,true);assert(m.target<=1.189f);
    std::cout<<"PASS bypass, short take, sustained tone, dynamic phrases, noisy bursts, excessive loss, generation and gain ceiling\n";
}
