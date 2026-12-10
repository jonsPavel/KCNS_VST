#include "Forecast.h"
#include <cassert>
#include <limits>
#include <iostream>
#include <chrono>
using namespace home;
static Stats tone(int role,int n){
    Stats a;a.role=role;a.amount=0;a.level=.1f;a.f.resize(n);
    for(int t=0;t<n;t++){
        if(role==Lead&&t%20>=10)continue;
        auto& f=a.f[a.n++];f.time=t+14990;f.e[3]=.01f;f.bands[7]=.01f;f.full=.01f;
        f.shortPower.fill(.01f);
    }
    return a;
}
int main(){
    Review::Forecast blocked;
    assert(!blocked.complete()&&!blocked.noPick());
    for(auto& row:blocked.rows){
        row.loss=1.251f;row.risk=.2f;row.assess(.4f);
        assert(row.computed&&!row.viable);
    }
    assert(blocked.complete()&&blocked.noPick());
    auto& test=blocked.rows[0];
    test.loss=1.25f;test.assess(.4f);assert(test.viable);
    test.risk=.399f;test.assess(.4f);assert(!test.viable);
    test.risk=std::numeric_limits<float>::quiet_NaN();test.assess(.4f);
    assert(!blocked.complete()&&!blocked.noPick()&&!test.viable);
    std::cout<<"PASS forecast availability and threshold reasons"<<std::endl;
    for(int fs:{44100,48000,96000}){
        std::vector<Stats> data{tone(Kick,100),tone(Bass,100)};
        for(auto& a:data)for(auto& f:a.f){
            f.bands={};f.bands[0]=.008f;f.bands[1]=.002f;
            f.e={};f.e[0]=.01f;
        }
        collective::Observation obs;
        auto measured=optimise(data,false,false,&obs);
        Review r;r.role=Bass;r.target=1;r.from=40;r.to=49;r.first=14990;r.end=15090;
        r.score=measured[0].riskBefore;
        Settings s;s.role=Bass;s.amount=1;
        auto run=[&](int rate,bool frozen,bool upper){
            for(auto& c:s.controls)c.set(fs,100,12.1f,9,9);
            s.controls[0].lastRate=float(rate);
            return forecast(r,data,obs,s,[&](int t){
                ForecastFrame f;f.editable=!frozen;
                if((t-r.first)%20<10)f.curve[0].fill(.8f);
                if(upper&&t==r.end-1)f.curve[2].fill(.1f);
                return f;
            });
        };
        auto old=run(0,false,false),phase=run(fs,false,false);
        assert(std::isfinite(phase.rows[2].risk)&&std::abs(old.rows[2].risk-phase.rows[2].risk)>1.e-5f);
        assert(run(fs,true,false).pick<0);
        assert(run(fs,false,true).rows[2].risk==run(0,false,true).rows[2].risk);
        BassProjection m;m.prepare(fs,2);
        BassProjection::Cuts cuts{};
        auto f=data[1].f[0];f.bands[0]*=.25f;
        assert(m.push(0,f,cuts,false)&&m.push(1,data[1].f[0],cuts,true));
        assert(std::abs(m.values[1][0][0]-collective::context(data[1],0)[0])<1.e-7f);
        assert(!m.push(0,Frame{},cuts,true));
    }
    std::cout<<"PASS bass projection, gaps, frozen, upper band fallback, 44.1/48/96 kHz"<<std::endl;
    for(int n:{100,1500,15000}){
        std::vector<Stats> data{tone(Lead,n),tone(Guitar,n)};
        collective::Observation obs;
        auto measured=optimise(data,false,false,&obs);
        assert(measured[0].riskBefore==optimise(data)[0].riskBefore);
        Settings s;s.role=Guitar;s.band=3;s.amount=1;
        Review r;r.from=50;r.to=58;r.first=14990;r.end=r.first+n;r.role=Guitar;r.target=1;
        r.score=measured[0].riskBefore;
        auto run=[&](bool frozen){
            return forecast(r,data,obs,s,[&](int t){
                ForecastFrame f;f.editable=!frozen;
                if((t-r.first)%20<10)f.curve[3].fill(.8f);
                return f;
            });
        };
        auto start=std::chrono::steady_clock::now();
        auto x=run(false);
        auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        std::cout<<"frames="<<n<<" risk="<<r.score<<" forecast_ms="<<ms<<" pick="<<x.pick<<std::endl;
        assert(x.pick>=0&&x.rows[0].risk>x.rows[2].risk&&x.rows[0].loss<x.rows[2].loss);
        assert(run(true).pick<0);
        s.enabledBands=0;assert(run(false).pick<0);
        s.enabledBands=63;s.amount=0;assert(run(false).pick<0);
        s.amount=1;s.controls[3].limit=.1f;assert(run(false).pick<0);
        assert(data[1].f[0].full==.01f);
    }
    std::cout<<"PASS forecast, active range, frozen, gates, zero authority, range cap, 10 min"<<std::endl;
}
