#pragma once
#include "Bank.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <bit>
namespace landing {
using Values=std::array<float,13>;
inline Values vals(Patch p){return std::bit_cast<Values>(p);}
inline Patch mood(Patch p,int family,bool then,int index,int seed){
 if(!then)return p;
 unsigned h=(unsigned(seed)*2654435761u+unsigned(index)*2246822519u);h^=h>>16;
 int k=h%100;bool dark=k>=34&&k<58, panic=k>=58&&k<75,far=k>=75&&k<90,still=k>=90;
 p.beat=.19f+.64f*p.beat+(panic?.15f:0.f);
 p.metal=.08f+p.metal*(dark?.52f:.84f);
 p.noise=.06f+.72f*p.noise+(far?.12f:0.f);
 p.bend=.12f+.65f*p.bend+(panic?.18f:0.f);
 p.pulse=.08f+p.pulse*(still?.38f:.73f);
 p.drift=.24f+.62f*p.drift+(panic?.12f:0.f);
 p.attack=(family==4||family==5||family==6)?.86f*p.attack:.07f+.92f*p.attack;
 p.release=.12f+.85f*p.release;p.tone=.06f+(dark?.34f:.59f)*p.tone;
 p.drive=.06f+.65f*p.drive+(panic?.22f:0.f);
 p.echo=.09f+.59f*p.echo+(far?.2f:0.f);p.space=.24f+.65f*p.space+(far?.1f:0.f);return p;
}
struct Synth {
 float rate=48000,bend=1;
 struct Voice{
 int key=-1,fam=0;bool up=false;float vel=0,base=0,env=0,age=0,low=0,wind=0,dr=0,target=0,cycle=0,burst=0,dec=1;
 unsigned rng=1;std::array<float,10> phase{};
 float random(){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return float(rng>>8)*(2.f/16777216)-1;}
 };
 std::array<Voice,12> voices{};std::array<float,4097> table{};
 void reset(){voices={};bend=1;}
 void prepare(double r){rate=float(r);for(int i=0;i<=4096;i++)table[i]=float(std::sin(i*6.283185307179586/4096));reset();}
 void pitchBend(float semi){bend=std::exp2(semi/12);}
 void noteOff(int n){for(auto& v:voices)if(v.key==n)v.up=true;}
 void noteOn(int n,float vel,int fam,unsigned seed){
 noteOff(n);auto* a=&voices[0];for(auto& v:voices){if(v.key<0){a=&v;break;}if((v.up&&!a->up)||(v.up==a->up&&v.env<a->env))a=&v;}
 *a={};a->key=n;a->fam=fam;a->vel=vel;a->base=440*std::exp2((n-69)/12.f);a->rng=1u|(seed*76543u+n*8347u);a->burst=1;a->target=a->random();
 }
 float wave(float t){t-=std::floor(t);float x=t*4096;int j=int(x)&4095;return table[j]+(table[j+1]-table[j])*(x-std::floor(x));}
 void render(float* l,float* r,int n,Patch p,float then){
 float dt=1/rate,atk=dt/(.0015f+2.3f*p.attack*p.attack),rel=std::exp(-7*dt/(.048f+5*p.release*p.release));
 float lp=1-std::exp(-6.283185f*dt*(320+15100*p.tone*p.tone));
 for(auto& v:voices)if(v.key>=0){
 float f=v.base*bend,hitLoss=std::exp(-dt/(.055f+.87f*p.release)),tickLoss=std::exp(-dt/(.009f+.09f*p.release));
 for(int i=0;i<n;i++){
 v.env=v.up?v.env*rel:std::min(1.f,v.env+atk);if(v.up&&v.env<.0001f){v.key=-1;break;}
 float white=v.random();v.age+=dt;v.wind+=(white-v.wind)*std::min(1.f,dt*3400);
 v.cycle+=dt*(.39f+8.2f*p.pulse*p.pulse)*(1+.28f*p.drift*v.target);
 if(v.cycle>=1){v.cycle-=1;v.target=v.random();v.burst=.55f+.45f*v.target;}
 v.dr+=(v.target-v.dr)*dt*(1.2f+6*p.drift);v.burst*=tickLoss;
 float hz=f*(1+.019f*p.drift*v.dr), sep=(.14f+6.8f*p.beat*p.beat)*(1+.28f*v.dr);
 auto osc=[&](int j,float freq,float pm=0.f){float& ph=v.phase[j];ph+=freq*dt;ph-=std::floor(ph);return wave(ph+pm)*std::clamp(5.f-11.f*freq*dt,0.f,1.f);};
 float trem=wave(v.cycle), rough=osc(9,32+64*p.beat),sub=osc(8,hz*.5f);
 float a=0,b=0,m=p.metal,d=p.bend,w=p.noise;
 switch(v.fam){
 case 0:a=osc(0,hz)+.47f*sub;b=osc(1,hz+sep)+m*osc(2,hz*(2+.075f*d),.14f*d*rough);break;
 case 1:{float bow=.17f*d*(v.wind+rough*.32f);a=osc(0,hz,bow)+.57f*osc(1,hz*(1.46f+.12f*d),bow);
 b=m*(osc(2,hz*2.756f+sep,bow)+.55f*osc(3,hz*4.13f))+.24f*rough*a;break;}
 case 2:{float throat=osc(0,hz);a=.65f*throat+.28f*sub;
 float breath=.62f*throat+2*w*v.wind;
 b=breath*(osc(1,370+430*d+120*v.dr+sep)+.6f*m*osc(2,1210+540*trem*p.drift));break;}
 case 3:{float carrier=osc(0,hz,.18f*d*rough);a=.65f*carrier+.45f*sub;
 b=(.12f+.88f*v.burst)*(white*w*2+osc(1,2*hz+sep,.4f*m*carrier));break;}
 case 4:a=(.14f+1.8f*v.burst)*(osc(0,hz)+.36f*sub);b=v.burst*(m*osc(1,3.7f*hz+sep)+w*white*2+d*rough);break;
 case 5:v.dec*=hitLoss;a=(.13f+v.dec)*osc(0,hz);b=v.dec*(osc(1,hz*(2.02f+.24f*d)+sep)+m*osc(2,hz*3.93f)*v.dec);break;
 case 6:v.dec*=hitLoss;a=(.07f+1.65f*v.dec)*osc(0,hz*(.5f+1.7f*d*v.dec*v.dec));b=v.dec*v.dec*(m*osc(1,hz*1.41f+sep)+3*w*v.wind);break;
 default:{a=.52f*osc(0,hz);for(int k=0;k<4;k++){float x=v.age*(.021f+.15f*p.pulse)+k*.25f;x-=std::floor(x);
 b+=(.5f-.5f*wave(x+.25f))*osc(k+1,hz*std::exp2(4*x-2)+sep,.09f*d*rough);}b*=.48f+.52f*m;break;}
 }
 float src=(a+.68f*b+w*v.wind*(v.fam>=5?.42f*v.dec:.68f))*(1+.21f*p.pulse*trem+.15f*then*d*rough);
 v.low+=lp*(src-v.low);float amp=.131f*v.vel*v.env,side=.077f*(1+p.drift)*b;
 l[i]+=(v.low+side)*amp;r[i]+=(v.low-side)*amp;
 }
 }}
};
}
