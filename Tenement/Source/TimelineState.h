#pragma once
#include "Sections.h"
#include "Phrases.h"
namespace home::timelineState {
enum class Kind { Curve, Voice, Section, Phrase };
// Up to v10 the saved index used a one-minute ring. Re-index all layers
// by absolute project time, including a pass starting after minute one.
inline bool insert(std::vector<uint64_t>& out,uint64_t value,int version,int index,Kind kind){
    if(!value)return true;
    if(version<3&&kind==Kind::Curve){
        if((value>>8)>0x7fffffff)return false;
        value=((value>>8)<<32)|((value&255)*0x01010101ULL);
    }
    auto tag=value>>32;
    if(!tag||tag>0x7fffffff)return false;
    if(version<=10&&int((tag-1)%LegacyFrames)!=index)return false;
    int dest=int((tag-1)%N);
    if(dest>=int(out.size())||out[dest])return false;
    if(kind==Kind::Voice&&!Voice::valid(value,dest))return false;
    if(kind==Kind::Section&&!Sections::valid(value,dest))return false;
    if(kind==Kind::Phrase&&(version<12||!phrase::valid(value)))return false;
    out[dest]=value;
    return true;
}
inline bool length(size_t bytes,int version){
    return version<=10?bytes==LegacyFrames*8:bytes>=8&&bytes<=N*8&&bytes%8==0;
}
}
