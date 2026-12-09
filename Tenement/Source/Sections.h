#pragma once
#include "Core.h"
namespace home {
// A correction belongs to a project position, role and band. The modulo
// slot alone is never sufficient to identify it. One entry per 40 ms.
struct Sections {
    std::array<std::atomic<uint64_t>,N> entries{};
    static uint64_t encode(int tick,int role,int band,int tenths){
        return (uint64_t(tick+1)<<32)|(uint64_t(role)<<16)|(uint64_t(band)<<8)|uint64_t(tenths);
    }
    static bool valid(uint64_t v,int slot){
        if(!v)return true;
        uint64_t tag=v>>32;
        return tag>0&&tag<=0x7fffffff&&(tag-1)%N==slot&&
            ((v>>16)&65535)>Off&&((v>>16)&65535)<Desk&&
            ((v>>8)&255)<B&&(v&255)>0&&(v&255)<=150;
    }
    int extra(int tick,int role,int band)const{
        if(tick<0)return 0;
        auto v=entries[tick%N].load(std::memory_order_relaxed);
        return (v&~255ULL)==encode(tick,role,band,0)?int(v&255):0;
    }
    static float depth(float base,int tenths){
        return base<=0||!tenths?base:std::min(.75f,base+.001f*tenths);
    }
    void clear(){for(auto& v:entries)v=0;}
    bool any()const{for(auto& v:entries)if(v.load())return true;return false;}
    static bool covered(int64_t packed,int t){
        return t>=0&&(packed>>32)==int64_t(t)+1&&uint32_t(packed)!=0;
    }
    bool eligible(int64_t packed,int t)const{
        return covered(packed,t)&&!entries[t%N].load(std::memory_order_relaxed);
    }
};
}
