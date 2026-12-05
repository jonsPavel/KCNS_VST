#pragma once
#include "Patch.h"
#include <cstdint>
#include <algorithm>

namespace prism {
// Mapping is always evaluated from the current raw automation state.
inline int scenario(int index,int seed) noexcept {
    uint32_t h=uint32_t(seed)*0x9e3779b9u+uint32_t(index)*0xdeadbeefu+0x4b434e53u;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;
    int r=int(h%100);
    return r<34?0:r<58?1:r<75?2:r<90?3:4;
}
inline float orbit(int family,int character) noexcept {
    // Semitones, only for the secondary wavetable. No wobble in the bass.
    constexpr float cents[]={4.8f,2.7f,7.9f,3.8f,1.6f};
    return family==1?0.f:.01f*cents[character];
}
inline Patch eclipse(Patch p,int family,int character) noexcept {
    const bool organ=family==0,bass=family==1,shortNote=family==4||family==5||family==6||family==7||family==11||family==12;
    const bool moon=character==0,dark=character==1,urgent=character==2,far=character==3,still=character==4;
    const float room=bass?.09f:shortNote?.55f:1.f;
    auto mix=[](float a,float b,float w){return std::clamp(a+(b-a)*w,0.f,1.f);};
    // Preserve organ registers, bass foundation, rhythmic attacks and MIDI.
    p.mix=mix(p.mix,urgent?.54f:.29f,bass?.08f:.20f);
    p.cut=mix(p.cut,.14f,dark?.39f:bass?.14f:shortNote?.18f:.24f);
    p.env*=urgent?.88f:.69f;
    p.res=mix(p.res,urgent?.56f:.18f,.25f);
    p.detune=mix(p.detune,urgent?.48f:.19f,bass?.02f:.18f);
    p.fm*=urgent?.94f:still?.48f:.71f;
    p.noise*=far?.96f:.71f;
    p.rate=mix(p.rate,urgent?.39f:.10f,still?.61f:.32f);
    p.depth=mix(p.depth,urgent?.33f:moon?.16f:.085f,bass?.08f:.31f);
    p.scan=mix(p.scan,urgent?.16f:.077f,organ||bass?.055f:.21f);
    if(!shortNote&&!bass&&!organ)p.attack=mix(p.attack,.24f,urgent?.08f:.19f);
    if(!organ&&!bass)p.sustain*=still?.91f:.96f;
    p.release=mix(p.release,.67f,room*(far?.25f:.14f));
    auto active=[](float v,float target,float depth){return v+(target-v)*depth*std::min(1.f,v*25);};
    p.drive=active(p.drive,urgent?.50f:.15f,.33f);
    p.chorus=active(p.chorus,moon?.45f:.31f,.41f*room);
    p.delay=active(p.delay,far?.55f:.32f,.38f*room);
    p.feedback=active(p.feedback,far?.64f:.42f,.49f*room);
    p.reverb=active(p.reverb,far?.68f:.51f,.47f*room);
    p.size=mix(p.size,.83f,.37f*room);
    p.damp=mix(p.damp,dark?.93f:.77f,.54f);
    return p;
}
}
