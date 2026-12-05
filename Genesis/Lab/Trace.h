#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
namespace landing {
struct Trace {
 std::vector<float> buf; int pos=0,delay=0; float lo=0,hp=0,env=0,mix=0,rate=48000;
 void reset(){std::fill(buf.begin(),buf.end(),0.f);pos=0;lo=hp=env=mix=0;}
 void prepare(double r){rate=float(r);delay=int(.312*r);buf.resize(int(.47*r)+1);reset();}
 void add(float* l,float* r,int n,float amount,float then){
   if(buf.empty())return;
   const int len=int(buf.size());
   for(int k=0;k<n;k++){
    float x=.5f*(l[k]+r[k]);
    env+=(std::abs(x)-env)*std::min(1.f,(std::abs(x)>env?360.f:24.f)/rate);
    lo+=(x-lo)*std::min(1.f,(13100-8700*then)/rate);hp+=(lo-hp)*std::min(1.f,850.f/rate);
    buf[pos]=lo-hp;int t=pos-delay;if(t<0)t+=len;
    mix+=(amount-mix)*std::min(1.f,65.f/rate);
    float g=mix/(1+55*env),a=buf[t],b=buf[(pos+1)%len];
    l[k]+=g*(.8f*a+.17f*b);r[k]+=g*(.30f*a+.73f*b);
    if(++pos==len)pos=0;
   }
 }
};
}
