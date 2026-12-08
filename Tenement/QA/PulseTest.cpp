#include "../Source/Pulse.h"
#include <iostream>
#include <cassert>
#include <memory>
using namespace home;
constexpr double pi=3.141592653589793;
int main(){
  for(int fs:{44100,48000,96000,192000}){
    for(int mode=0;mode<7;mode++){
      Pulse pulse;pulse.prepare(fs);
      PulseConfig cfg{true,mode==0?4.f:0.f,mode==1?-3.f:0.f,mode>=2?-6.f:0.f};
      float q=mode==4?.5f:mode==5?0.f:1.f;
      if(mode==6)cfg.on=false;
      double energy[3]{},out[3]{};
      for(int i=0;i<fs*2;i++){
        double t=(i%fs)/double(fs);
        float v=.32*std::sin(2*pi*(mode==3?32.:62.)*t)*(mode==3?1.:std::exp(-7.*t));
        float l=v,r=-v*.5f;
        pulse.process(l,r,q,cfg);
        assert(std::isfinite(l)&&r==-.5f*l);
        if(mode>=5||mode==3)assert(l==v);
        int k=t>=.004&&t<.015?0:t>=.05&&t<.075?1:t>=.23&&t<.34?2:-1;
        if(k>=0){energy[k]+=v*v;out[k]+=l*l;}
      }
      double a=10*std::log10(out[0]/energy[0]),b=10*std::log10(out[1]/energy[1]),c=10*std::log10(out[2]/energy[2]);
      std::cout<<fs<<" mode "<<mode<<" events "<<pulse.events<<" attack/body/tail "<<a<<" "<<b<<" "<<c<<std::endl;
      assert(std::abs(a-(mode==0?4:0))<.12&&std::abs(b-(mode==1?-3:0))<.12);
      assert(std::abs(c-(mode==2?-6:mode==4?-3:0))<.12);
      if(mode<5)assert(pulse.events==(mode==3?1u:2u));
    }
    Pulse p;p.prepare(fs);PulseConfig cfg{true,3,0,-4};
    for(int i=0;i<fs*2;++i){
        double t=double(i)/fs;
        float a=.3*std::sin(2*pi*55*t)*std::exp(-11*std::fmod(t,.25)),b=a;
        p.process(a,b,1,cfg);
    }
    std::cout<<"repeated 250ms, detected "<<p.events<<std::endl;
    assert(p.events==8);
    // A loud click at the head must not turn a stable 808 into a tail.
    p.reset();cfg={true,0,0,-9};
    double steady=0,processed=0;
    for(int i=0;i<fs;++i){
        double t=double(i)/fs;
        float a=.18*std::sin(2*pi*38*t)+.68*std::cos(2*pi*1600*t)*std::exp(-500*t),b=a;
        if(t>.25)steady+=a*a;
        p.process(a,b,1,cfg);
        if(t>.25)processed+=a*a;
    }
    std::cout<<"808 + click sustained change dB "<<10*std::log10(processed/steady)<<std::endl;
    assert(std::abs(10*std::log10(processed/steady))<.1);
    cfg.on=false;
    for(int i=0;i<fs/10;++i){float l=.1f,r=0;p.process(l,r,1,cfg);}
    assert(p.idle&&p.scale==1);
  }
  auto s=std::make_unique<Stats>();s->n=16;s->role=Kick;
  for(int i=0;i<s->n;i++){s->f[i].time=i;s->f[i].shortPower.fill(.12f);}
  PulseConfig cfg{true,1,2,3};
  assert(Pulse::learn(*s,cfg)==0&&cfg.attack==1&&cfg.body==2&&cfg.tail==3);
  std::cout<<"PASS phase isolation, retriggers, linked stereo, sustain, authority, bypass, sparse learn"<<std::endl;
}
