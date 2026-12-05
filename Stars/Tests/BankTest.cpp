#include "../Source/Bank.h"
#include <array>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <iterator>
using namespace prism;
using Values=std::array<float,29>;
static Values unpack(Patch p){return std::bit_cast<Values>(p);}
int main(){
    static_assert(std::size(bank)==48);
    int count=0;
    for(int i=0;i<int(std::size(bank));++i){
        auto p=bank[i].patch;
        if (unpack(p)!=unpack(variant(i,0)))return 1;
        if(i>0&&((std::strcmp(bank[i-1].categoryEn,bank[i].categoryEn)==0)!=(i%3!=0)))return 2;
        for(std::uint32_t s=0;s<=4096;++s){
            auto q=variant(i,s);
            auto x=unpack(q);
            for(float v:x)if(!std::isfinite(v)||v<0||v>1)return 3;
            if(q.oct!=p.oct||q.unison!=p.unison||q.gain!=p.gain||q.time!=p.time)return 4;
            if(s!=0&&(x==unpack(p)||x!=unpack(variant(i,s))))return 5;
            if(i<3&&(q.a!=p.a||q.b!=p.b||q.sustain<.83f||q.fine!=p.fine||q.fm!=0))return 6;
            if((!p.delay&&q.delay)||(!p.chorus&&q.chorus)||(!p.reverb&&q.reverb)||(!p.sustain&&q.sustain))return 7;
            if(s)++count;
        }
    }
    std::printf("PASS: 48 factory centres, %d deterministic draws, 16 families, 12288 organ draws. Normalized bounds, tuning intervals, unison, gain, echo time and bypassed FX verified.\n",count);
}
