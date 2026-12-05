#pragma once
#include <cstdint>
namespace prism {
struct Patch {float a,b,mix,oct,fine,unison,detune,sub,noise,fm,cut,res,env,attack,decay,sustain,release,rate,depth,scan,drive,chorus,delay,time,feedback,reverb,size,damp,gain;};
static_assert(sizeof(Patch)==29*sizeof(float));
}
