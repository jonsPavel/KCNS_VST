#include "Optimizer.h"
#include "Modules.h"
#include "Vocal.h"
#include <fstream>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <iomanip>
#include <cassert>
using namespace home;
constexpr int fs=44100,T=7,frame=1764;
constexpr int roles[]={Bass,Drums,Guitar,Synth,Synth,Synth,Lead};
struct Pair {float l,r;};
using Row=std::array<Pair,T>;
using Audio=std::vector<Row>;
int first=0;
std::vector<Stats> analyse(const Audio& x){
    std::vector<Stats> a(T);
    auto cap=std::make_unique<Capture>();
    for(int j=0;j<T;j++){
        cap->arm();cap->begin();cap->ear.prepare(fs);Engine dsp;dsp.prepare(fs);
        for(int i=first*frame;i<int(x.size())&&i<=(first+N)*frame;i++){
            auto v=x[i][j];auto l=dsp.split(v.l,0),r=dsp.split(v.r,1);
            cap->record(i/frame,l,r,v.l,v.r,i/441%4);
        }
        cap->finish();
        a[j].read(*cap,roles[j]);
    }
    return a;
}
int main(int argc,char** argv){
    assert(argc>=4);
    std::ifstream f(argv[1],std::ios::binary|std::ios::ate);auto sz=f.tellg();
    assert(sz>0&&sz%sizeof(Row)==0);Audio x(sz/sizeof(Row));f.seekg(0);f.read((char*)x.data(),sz);assert(f);
    float q=std::stof(argv[3]);assert(q>=0&&q<=1);
    auto data=analyse(x);for(auto& a:data)a.amount=q;
    auto mode=std::getenv("TENEMENT_ENSEMBLE");
    auto plans=optimise(data,mode&&std::string(mode)=="1");
    std::ofstream trace(std::string(argv[2])+".trace");
    std::ofstream hits(std::string(argv[2])+".hits");
    for(auto h:drumkey::detect(data[1]))hits<<h.slot*.01<<" "<<h.confidence<<"\n";
    float bias=0;std::vector<int> order;
    for(int i=0;i<T;i++){
        auto& a=data[i];double sum=0,wt=0;
        for(int j=0;j<a.n;j++){
            float e=0;for(float b:a.f[j].e)e+=b;
            sum+=e*a.f[j].balance;wt+=e;
        }
        float base=sum/std::max(1.e-15,wt);
        if(std::abs(base)>.14f)plans[i].pan=0;
        else if(plans[i].pan)order.push_back(i);
        bias+=a.level*base;
    }
    std::stable_sort(order.begin(),order.end(),[&](int i,int j){return data[i].level>data[j].level;});
    for(int i:order){plans[i].pan=std::abs(plans[i].pan)*(bias>0?-1.f:1.f);bias+=data[i].level*plans[i].pan*q;}
    auto cap=std::make_unique<Capture>();
    std::cout<<"track,frames,trim,pan,low,mid,high,width,band,depth,risk_in,risk_pred,risk_out\n";
    auto snap=[](float v,float step){return std::round(v/step)*step;};
    for(int j=0;j<T;j++){
        auto& p=plans[j];Engine dsp;dsp.prepare(fs);Modules modules;modules.prepare(fs);
        Settings s;s.amount=q;s.role=roles[j];s.then=false;s.scene=0;
        s.pan=p.pan=snap(p.pan,.001);s.band=p.band;s.cut=p.depth;
        Rack rack;rack.field=rack.eq=true;rack.width=p.width=snap(p.width,.001);
        for(auto& v:p.eq)v=snap(v,.05f);
        rack.low=p.eq[0];rack.mid=p.eq[1];rack.high=p.eq[2];
        p.trim=snap(p.trim,.01);float gain=std::pow(10.f,.05f*q*p.trim);
        std::vector<uint32_t> curve(x.size()/frame+1);
        for(int k=0;k<p.count;k++)curve.at(p.tick[k])=p.fine[k];
        RelayFrame row;
        s.enabledBands=argc>4?unsigned(std::stoi(argv[4])):63;
        // Optional groups: track (1-based), band (1-based), depth, range, attack, release.
        if(argc>5&&(argc-5)%6)return 2;
        for(int arg=5;arg+5<argc;arg+=6)if(std::stoi(argv[arg])==j+1)
            s.controls.at(std::stoi(argv[arg+1])-1).set(fs,std::stof(argv[arg+2]),std::stof(argv[arg+3]),std::stof(argv[arg+4]),std::stof(argv[arg+5]));
        bool earlyWhisper=false;Whisper de;de.prepare(fs);WhisperConfig ws;vocal::Match match;
        if(vocal::eligible(s.role)&&q>0&&std::getenv("TENEMENT_VOCAL")&&std::string(std::getenv("TENEMENT_VOCAL"))=="1"){
            vocal::Probe probe;probe.reserve();probe.begin(fs,1);
            for(size_t i=0;i<x.size();i++)probe.push(int(i/frame),x[i][j].l,x[i][j].r);
            probe.finish();auto d=probe.result(1);
            std::cerr<<"Vocal choice "<<d.id<<" makeup "<<d.makeup<<" dB\n";
            if(d.id>=0){
                auto c=vocal::breath(d.id);
                rack.comp=c.comp;rack.threshold=c.threshold;rack.ratio=c.ratio;
                earlyWhisper=vocal::whisperFirst(d.id);ws=vocal::whisper(d.id);
                match.configure(q,d.makeup,c.comp);
            }
        }
        for(size_t i=0;i<x.size();i++){
            auto& v=x[i][j];float g=((curve[i/frame]>>(8*((i/441)%4)))&255)/255.f;
            if(i%frame==0){
                int tick=int(i/frame);
                auto it=std::lower_bound(p.tick.begin(),p.tick.begin()+p.count,tick);
                auto z=!p.voice.empty()&&it!=p.tick.begin()+p.count&&*it==tick?p.voice[it-p.tick.begin()]:0;
                row=!p.relay.empty()&&it!=p.tick.begin()+p.count&&*it==tick?p.relay[it-p.tick.begin()]:RelayFrame{};
                s.voice=Voice::decode(z,tick,s.role,s.band);
            }
            if(i%441==0)s.select(row,int(i/frame),int((i/441)%4));
            dsp.process(v.l,v.r,0,s,g,gain,*cap,-1);
            if(ws.on&&earlyWhisper)de.process(v.l,v.r,q,ws,false);
            modules.process(v.l,v.r,q,rack);
            if(ws.on&&!earlyWhisper)de.process(v.l,v.r,q,ws,false);
            match.process(v.l,v.r,dsp.pole);
            if(i%441==440){
                trace<<j<<' '<<i/441;
                for(int k=0;k<B;k++)trace<<' '<<dsp.cut[k]<<' '<<(row.header?row.driver(k):(j==0&&g>0?Drums:Off));
                for(int k=0;k<B;k++)trace<<' '<<s.cut*(s.splitYield?s.independent[k]:(k==s.band?g:g*s.voice[k]));
                trace<<'\n';
            }
            assert(std::isfinite(v.l)&&std::isfinite(v.r));
        }
    }
    std::ofstream out(argv[2],std::ios::binary);out.write((char*)x.data(),sz);assert(out);
    auto wet=analyse(x);for(auto& a:wet)a.amount=0;
    auto check=optimise(wet);
    for(int j=0;j<T;j++){
        auto& p=plans[j];std::cout<<j+1<<','<<data[j].n<<','<<p.trim<<','<<p.pan<<','<<p.eq[0]<<','<<p.eq[1]<<','<<p.eq[2]<<','<<p.width<<','<<p.band<<','<<p.depth<<','<<p.riskBefore<<','<<p.riskAfter<<','<<check[j].riskBefore<<'\n';
    }
}
