#include "Synth.h"
#include "Trace.h"
#include "Effects.h"
#include <cstdio>
using namespace landing;
int main(){
 Synth s;Effects fx;Trace trace;
 s.prepare(24000);fx.prepare(24000);trace.prepare(24000);
 FILE* out=fopen("probe.f32","wb");if(!out)return 1;
 for(int key:{43,67,60})for(int i=0;i<48;i++)for(int h=0;h<=16;h++){
   int seed=h?23456+((h-1)%8)*9157:0;
   int family=bank[i].family;
   auto q=mood(variant(i,seed),family,true,i,h>8?0:seed);
   s.reset();fx.reset();trace.reset();s.noteOn(key,.84f,family,seed);
   for(int t=0;t<100;t++){
     if(t==60)s.noteOff(key);
     float a[480]{},b[480]{};
     s.render(a,b,480,q,1);
     trace.add(a,b,480,.29f*q.space,1);
     fx.process(a,b,480,q.drive,q.drift*.58f,q.echo,.11f+.49f*q.pulse,.19f+.59f*q.echo,q.space,.25f+.67f*q.space,.13f+.74f*(1-q.tone));
     for(int k=0;k<480;k++)a[k]=(a[k]+b[k])*.5f*q.gain/.7f;
     if(fwrite(a,4,480,out)!=480)return 2;
   }
 }
 return fclose(out);
}
