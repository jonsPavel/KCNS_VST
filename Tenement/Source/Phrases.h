#pragma once
#include "Core.h"
namespace home::phrase {
inline bool eligible(int role){return role==Guitar||role==Synth;}
inline uint64_t encode(int tick,int role,float db){
    auto cents=uint32_t(std::lround(100*db));
    return cents?((uint64_t(tick)+1)<<32)|(uint64_t(role)<<16)|cents:0;
}
inline bool valid(uint64_t v){
    auto cents=v&65535;
    return eligible(int(uint32_t(v)>>16))&&cents>0&&cents<=200;
}
inline float read(uint64_t v,int tick,int role,float trim){
    if((v>>32)!=uint64_t(tick)+1||int(uint32_t(v)>>16)!=role)return 0;
    return std::min(std::max(-trim,0.f),.01f*float(v&65535));
}
}
