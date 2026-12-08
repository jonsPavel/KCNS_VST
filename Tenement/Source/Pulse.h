#pragma once
#include "Core.h"
namespace home {
struct PulseConfig {
    bool on=false;
    float attack=0,body=0,tail=0;
};
struct Pulse {
    int hold=0,holdTime=0,age=0,maxAge=0,refractory=0,phase=0;
    float ms=0,decay=0,slew=0,follow=0,baseline=0,held=0,reference=0,scale=1,target=1;
    int bodyStart=0,bodyEnd=0;
    unsigned events=0;
    bool idle=true,armed=true;
    void reset(){
        age=hold=phase=0;held=reference=baseline=0;scale=target=1;
        idle=armed=true;events=0;
    }
    void prepare(double fs){
        reset();ms=float(1000./fs);
        holdTime=int(.023*fs);refractory=int(.058*fs);maxAge=int(8*fs);
        bodyStart=int(.038*fs);bodyEnd=int(.075*fs);
        decay=float(std::exp(-1./(.018*fs)));slew=float(-std::expm1(-1./(.0012*fs)));
        follow=float(-std::expm1(-1./(.009*fs)));
    }
    static float smooth(float x){x=sat(x);return x*x*(3-2*x);}
    // Feed-forward peak hold spans a half cycle down to about 22 Hz.
    // A falling envelope can enter the tail. A sustained note stays in body.
    void process(float& l,float& r,float amount,const PulseConfig& c){
        const bool active=c.on&&amount>0;
        if(!active&&idle)return;
        idle=false;
        float peak=std::max(std::abs(l),std::abs(r));
        if(hold>0)--hold;else held*=decay;
        if(held<.00012f)armed=true;
        if(peak>.0006f&&(armed||(age>=refractory&&peak>1.65f*baseline))){
            age=0;reference=held=peak;armed=false;phase=0;++events;
        }
        // Renew near-equal crests too. A fractional period puts the next
        // sampled crest just below the previous one on long bass notes.
        if(peak>=held*.995f){held=std::max(peak,held);hold=holdTime;}
        baseline+=follow*(held-baseline);
        // Compare the decay to the body, not to the initial click.
        if(age==bodyStart)reference=0;
        if(age>=bodyStart)reference=std::max(reference,age<bodyEnd?peak:held);
        if(!active)target=1;
        else if(!phase){
            float t=age*ms;
            float attack=1-smooth((t-16)/22);
            float tail=smooth((t-75)/85)*smooth((.83f-held/(reference+1.e-12f))/.50f);
            float db=amount*(c.attack*attack+c.body*(1-attack-tail)+c.tail*tail);
            db*=smooth((held-.00012f)/.00048f);
            target=std::exp(.11512925465f*db);
            // Limit extra gain where there is little sample-peak headroom.
            if(target>1)target=std::min(target,std::max(1.f,.944f/(held+1.e-12f)));
        }
        phase=(phase+1)&15;age=std::min(age+1,maxAge);
        scale+=slew*(target-scale);
        if(target==1&&std::abs(scale-1)<.00001f)scale=1;
        l*=scale;r*=scale;
        if(!active&&scale==1)reset();
    }
    // Command thread only. Missing inactive frames are silence. Do not
    // interpolate a decay past the last captured active time.
    static int learn(const Stats& s,PulseConfig& cfg){
        if(s.amount<=0||s.n<10||(s.role!=Kick&&s.role!=Drums&&s.role!=Bass))return 0;
        const int first=s.f[0].time,last=s.f[s.n-1].time;
        if(last<first||last-first>=N)return 0;
        const int n=4*(last-first+1);
        std::vector<float> e(n);
        float peak=0;
        for(int i=0;i<s.n;++i)for(int k=0;k<4;k++){
            auto z=s.f[i].shortPower[k];
            e[4*(s.f[i].time-first)+k]=z;peak=std::max(peak,z);
        }
        if(peak<1.e-8f)return 0;
        std::vector<int> hits;
        for(int i=0;i<n;i++){
            if(e[i]<peak*.035f||(!hits.empty()&&i-hits.back()<7))continue;
            float past=0;
            for(int j=std::max(0,i-4);j<i;j++)past=std::max(past,e[j]);
            if(e[i]>past*3.5f)hits.push_back(i);
        }
        std::vector<float> bodies,tails;
        auto mean=[&](int a,int b){float sum=0;for(int j=a;j<b;j++)sum+=e[j];return sum/(b-a);};
        for(size_t j=0;j<hits.size();j++){
            int i=hits[j],end=j+1<hits.size()?hits[j+1]:n;
            if(end-i<14)continue;
            float head=std::max({e[i],e[i+1],e[i+2]});
            float body=mean(i+4,i+13);
            bodies.push_back(10*std::log10((body+1.e-12f)/head));
            if(end-i>=30)tails.push_back(10*std::log10((mean(i+18,i+30)+1.e-12f)/head));
        }
        if(bodies.size()<3)return 0;
        auto median=[](std::vector<float>& v){
            auto it=v.begin()+v.size()/2;std::nth_element(v.begin(),it,v.end());return *it;
        };
        float b=median(bodies);
        bool bass=s.role==Bass;
        float target=bass?-3.5f:s.role==Drums?-7.f:-9.f;
        float correction=std::clamp((b-target)*.30f,-2.f,2.f);
        cfg.attack=std::clamp(correction,-1.5f,bass?1.f:2.f);
        cfg.body=std::clamp(-.45f*correction,-.9f,.9f);
        if(tails.size()>=3){
            float t=median(tails);
            // Keep the long bass intact. Never manufacture a missing tail.
            cfg.tail=bass?0.f:-std::clamp((t+15.f)*.18f,0.f,2.5f);
        }
        return int(bodies.size());
    }
};
}
