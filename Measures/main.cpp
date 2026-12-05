#include <bit>
#include <cstdio>
#include <array>
#include <memory>
#include "Chaos/Source/Engine.h"
#include "Prism/Source/Bank.h"
#include "Prism/Source/Synth.h"
#include "Prism/Source/Effects.h"
#include <xmmintrin.h>
int main(){
 _mm_setcsr(_mm_getcsr()|0x8040);
 constexpr int sr=24000,n=49152;
 static float l[n],r[n];
 auto c=std::make_unique<chaos::Engine>();c->prepare(sr);
 auto s=std::make_unique<prism::Synth>();s->prepare(sr);prism::Effects f;f.prepare(sr);
 for(int h=0;h<2;h++){
 auto file=fopen(h?"Stars.raw":"Chaos.raw","wb");
 for(int i=0;i<(h?16:24);i++)for(int k=0;k<(h?28:4);k++)for(float v:{.08f,.5f,.92f}){
 std::fill_n(l,n,0.f);std::fill_n(r,n,0.f);
 int key=40+((i*7)%30), t=(i%2)?28800:17400;
 if(!h){
 chaos::Patch p;p.seed=41908+i*7999;p.mode=i%4;p.freeSound=(i%3)!=0;p.shape=(i/4)%2;
 if(k==0)p.duration=.06f+11.94f*std::pow(v,1/.45f);
 if(k==1)p.tone=v;if(k==2)p.motion=v;if(k==3)p.space=v;
 c->reset();c->controls(p.tone,p.motion,p.space,p.duration);c->noteOn(key,.85f,p);
 c->render(l,r,t);c->noteOff(key);c->render(l+t,r+t,n-t);
 }else{
 auto a=std::bit_cast<std::array<float,29>>(prism::bank[i*3+i%3].patch);
 a[k]=v;auto p=std::bit_cast<prism::Patch>(a);
 s->reset();f.reset();s->noteOn(key,.85f,p);s->render(l,r,t,p);s->noteOff(key);s->render(l+t,r+t,n-t,p);
 f.process(l,r,n,p.drive,p.chorus,p.delay,p.time,p.feedback,p.reverb,p.size,p.damp);
 }
 fwrite(l,4,n,file);fwrite(r,4,n,file);
 }
 fclose(file);}
}

