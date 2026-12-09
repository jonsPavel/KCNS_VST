#pragma once
// Included inside namespace home. Build coefficients once per parameter change.
struct RelayControl {
    float scale=1,limit=.75f,attack=0,release=0;
    float lastRate=0,lastAttack=0,lastRelease=0,lastRange=-1;
    void set(float fs,float depth,float range,float up,float down){
        scale=.01f*std::clamp(depth,0.f,150.f);
        if(lastRange!=range){
            lastRange=range;
            limit=std::min(.75f,1.f-std::pow(10.f,-.05f*std::clamp(range,0.f,12.1f)));
        }
        auto coefficient=[fs](float ms){
            // Zero sentinel selects the original 9 ms pole, bit-exactly.
            return std::abs(ms-9.f)<.0001f?0.f:1.f-std::exp(-1000.f/(ms*fs));
        };
        if(lastRate!=fs||lastAttack!=up)attack=coefficient(std::clamp(up,1.f,100.f));
        if(lastRate!=fs||lastRelease!=down)release=coefficient(std::clamp(down,1.f,500.f));
        lastRate=fs;lastAttack=up;lastRelease=down;
    }
    float target(float learned)const{return std::min(limit,learned*scale);}
    // Preserve the external sidechain envelope. Only the additional
    // contribution from Relay uses the user-selected time constants.
    float step(float old,float& external,float key,float value,float pole)const{
        float previous=external;
        external+=pole*(key-external);
        float gap=std::max(0.f,old-previous);
        float next=std::max(0.f,value-key);
        float speed=next>gap?attack:release;
        if(speed==0)return old+pole*(std::max(value,key)-old);
        return std::min(std::max(old,std::max(value,key)),external+gap+speed*(next-gap));
    }
};
