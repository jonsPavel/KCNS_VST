#pragma once
// Included in namespace home. One tagged auxiliary spectral profile per 40 ms.
// The original envelope remains the 10 ms gate and manual Band override.
struct Voice {
    static bool eligible(int role){return role==Guitar||role==Synth;}
    static uint64_t tag(int tick,int role,int band){
        return ((uint64_t(tick)+1)<<32)|(uint64_t(role)<<28)|(uint64_t(band)<<24);
    }
    static uint64_t encode(int tick,int role,int band,const Bands& activity){
        if(!eligible(role)||band<1||band>4||tick<0)return 0;
        Bands w{};float sum=0;
        for(int j=2;j<=4;++j)if(j!=band){
            float x=sat((activity[j]-.12f)/.72f);
            w[j]=x*x*(3-2*x);sum+=w[j];
        }
        // Limit the combined additional weight, even for broadband material.
        uint64_t bits=0;
        for(int j=2;j<=4;++j)
            bits|=uint64_t(255.f*.88f*w[j]/std::max(1.f,sum))<<(8*(j-2));
        return bits?tag(tick,role,band)|bits:0;
    }
    static bool valid(uint64_t z,int slot){
        if(!z)return true;
        int r=(z>>28)&15,b=(z>>24)&15;
        auto t=z>>32;
        if(!t||t>0x7fffffff||(t-1)%N!=unsigned(slot)||!eligible(r)||b<1||b>4)return false;
        unsigned sum=0;
        for(int j=2;j<=4;++j){
            unsigned v=(z>>(8*(j-2)))&255;
            if(j==b&&v)return false;
            sum+=v;
        }
        return sum>0&&sum<=224;
    }
    static Bands decode(uint64_t z,int tick,int role,int band){
        Bands weights{};
        if(z&&tick>=0&&eligible(role)&&band>=1&&band<=4&&
           (z>>24)==(tag(tick,role,band)>>24)){
            for(int j=2;j<=4;++j)weights[j]=float((z>>(8*(j-2)))&255)/255.f;
        }
        return weights;
    }
};
