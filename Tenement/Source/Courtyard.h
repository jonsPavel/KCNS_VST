#pragma once
// Included by Core.h inside namespace home.
struct Courtyard {
    std::vector<float> history;
    int pos=0,age=0,taps[6]{};
    float hp=0,lp=0,slow=0,fast=0,rise=0,fall=0,level=0,duck=0;
    void reset(){pos=age=0;slow=fast=level=duck=0;}
    void prepare(float sr){
        reset();history.resize(int(.05f*sr)+2);
        constexpr float ms[]={8.3f,12.7f,19.9f,24.1f,32.3f,41.7f};
        for(int j=0;j<6;j++)taps[j]=int(std::round(.001f*ms[j]*sr));
        hp=1-std::exp(-6.2831853f*190/sr);lp=1-std::exp(-6.2831853f*5700/sr);
        rise=1-std::exp(-1/(.004f*sr));fall=1-std::exp(-1/(.145f*sr));
    }
    float read(int i)const{
        if(age<taps[i])return 0;
        int k=pos-taps[i];if(k<0)k+=int(history.size());return history[k];
    }
    void process(float l,float r,float early,float guard,float cue,float& left,float& right){
        float target=guard*cue;
        duck+=(target>duck?rise:fall)*(target-duck);
        if(target==0&&duck<1.e-6f)duck=0;
        level+=rise*(early-level);
        if(!early&&level<1.e-6f){level=slow=fast=0;age=pos=0;return;}
        float mid=.5f*(l+r);
        slow+=hp*(mid-slow);fast+=lp*(mid-slow-fast);
        history[pos]=fast;
        left=level*(.32f*read(0)-.19f*read(3)+.12f*read(4));
        right=level*(.31f*read(1)+.18f*read(2)-.13f*read(5));
        if(++pos==int(history.size()))pos=0;
        if(age<int(history.size()))++age;
    }
};
