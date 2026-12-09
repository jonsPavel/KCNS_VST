#pragma once
#include "Core.h"
namespace home {
// Read completed, aligned Check frames on the command thread. No audio is saved.
struct Timbre {
    static constexpr int columns=128;
    std::array<float,columns> trace{};
    int first=0,last=0,worst=0,active=0,onsets=0;
    float change=0,maximum=0,level=0,translation=0,attack=0,tails=0;
    bool hpValid=false,muted=false;
    static double db(double x){return 10*std::log10(std::max(x,1.e-12));}
    static Timbre compare(const Capture& dry,const Capture& wet){
        Timbre r;
        const int n=dry.count.load(std::memory_order_acquire);
        if(n<5||n!=wet.count.load(std::memory_order_acquire))return r;
        auto& a=dry.frames;auto& b=wet.frames;
        double peak=0;
        for(int i=0;i<n;i++){
            // Loops and jumps make a single project-time trace misleading.
            if(a[i].time!=b[i].time||(i&&a[i].time!=a[i-1].time+1))return {};
            peak=std::max(peak,double(a[i].full));
        }
        if(peak<1.e-8)return {};
        r.first=r.worst=a[0].time;r.last=a[n-1].time;
        double gate=std::max(1.e-9,peak*1.e-4),weight=0,dist=0;
        double in=0,out=0,h0=0,h1=0,tail=0,attackSum=0;
        for(int i=0;i<n;i++){
            auto& x=a[i];auto& y=b[i];
            if(x.full<gate){tail+=y.full;continue;}
            in+=x.full;out+=y.full;h0+=x.hp;h1+=y.hp;
            double u=0,v=0;
            for(int k=0;k<16;k++){u+=x.bands[k];v+=y.bands[k];}
            if(u<1.e-16)continue;
            double d=0;
            if(v<1.e-16)d=1;
            else for(int k=0;k<16;k++)d+=.5*std::abs(x.bands[k]/u-y.bands[k]/v);
            double w=std::sqrt(x.full);
            weight+=w;dist+=w*d;++r.active;
            int bin=i*columns/n;
            r.trace[bin]=std::max(r.trace[bin],float(d));
            if(d>r.maximum){r.maximum=float(d);r.worst=x.time;}
        }
        if(r.active<3||weight<=0)return {};
        r.change=float(dist/weight);
        r.muted=out<in*1.e-10;
        r.level=float(db(out/in));
        r.tails=float(tail/std::max(1.e-20,out+tail));
        r.hpValid=!r.muted&&h0>in*1.e-8&&h1>out*1.e-8;
        if(r.hpValid)r.translation=float(db(h1/out)-db(h0/in));
        // Compare the first 20 ms with the next 80 ms at the SAME dry onsets.
        auto q=[](const auto& f,int j){return double(f[j/4].shortPower[j%4]);};
        for(int j=4;j+10<=4*n;j++){
            double prev=0;
            for(int k=j-4;k<j;k++)prev+=q(a,k)*.25;
            if(q(a,j)<std::max(peak*.02,prev*8))continue;
            double head[2]{},body[2]{};
            for(int k=0;k<10;k++){
                auto& z=k<2?head:body;
                z[0]+=q(a,j+k);z[1]+=q(b,j+k);
            }
            if(head[0]>gate&&body[0]>gate&&head[1]>1.e-12&&body[1]>1.e-12){
                attackSum+=db(head[1]/body[1])-db(head[0]/body[0]);++r.onsets;
            }
            j+=9;
        }
        if(r.onsets)r.attack=float(attackSum/r.onsets);
        return r;
    }
};
}
