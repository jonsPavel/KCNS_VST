#include "Vocal.h"
#include "Fixture.h"
#include "Basement.h"
#include <cassert>
#include <iostream>
#include <chrono>
using namespace home;
using namespace home::vocal;
int main(){
    assert(eligible(Lead)&&eligible(Double)&&!eligible(Drums)&&!eligible(Synth));
    int fails=0;
    for(int sr:{44100,48000,96000,192000}){
        Match gain;
        float pole=1-std::exp(-1.f/(.009f*sr));
        Basement bass;bass.prepare(sr);
        BasementConfig cfg{true,-.55f,.9f,.8f,false};
        int lastBass=0,lastGain=0;
        for(int i=0;i<sr;++i){
            float amount=i<sr/2?1.f:0.f;
            float a=.18f*std::sin(6.283185307*65*i/sr),b=i%2?.12f:0.f;
            float l=a,r=b;
            bass.process(l,r,amount,cfg,false);
            if(l!=a||r!=b)lastBass=i;
            l=a;r=b;gain.configure(amount,1.5f,true);gain.process(l,r,pole);
            if(l!=a||r!=b)lastGain=i;
        }
        std::cout<<"Bypass Hz="<<sr<<" bass ms="<<(lastBass+1-sr/2)*1000./sr
                 <<" makeup ms="<<(lastGain+1-sr/2)*1000./sr<<std::endl;
        if(lastGain>=sr*3/4||lastBass>=sr*3/4||lastGain<sr/2||lastBass<sr/2)++fails;
    }
    assert(!fails);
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
    for(int id:{7,8}){
        assert(whisperFirst(id)&&whisper(id).on&&breath(id).comp);
        assert(breath(id).threshold==breath(profile(id)).threshold);
        assert(whisper(id).range==whisper(profile(id)).range);
    }
    p.begin(48000,10);
    VocalFixture fixture;
    for(int i=0;i<96000;i++){
        float x=fixture.sample(i);
        p.push(i/1920,x,x);
    }
    p.finish();
    auto pick=p.result(10);
    std::cout<<"Vocal order "<<pick.id<<" score "<<pick.score<<" forward "<<pick.merit[3]<<" bytes "<<sizeof(Row)*N<<std::endl;
    assert(pick.id==7&&pick.merit[7]>pick.merit[3]);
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
