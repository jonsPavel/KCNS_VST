#include "../Source/Synth.h"
#include "../Source/Effects.h"
#include <cstdio>
using namespace landing;
int main(){
 Synth s;Effects fx;s.prepare(24000);fx.prepare(24000);
 FILE* out=fopen("build/map.f32","wb");
 for(int mode:{0,1})for(int f=0;f<8;f++)for(int reg:{0,1})for(int j=0;j<12;j++)for(int step=0;step<5;step++){
 int i=f*6+reg*3;auto v=vals(bank[i].patch);v[j]=step*.25f;
 auto q=mood(std::bit_cast<Patch>(v),f,mode,i,0);
 s.reset();fx.reset();int key=43+reg*22;s.noteOn(key,.8f,f,0);
 for(int k=0;k<150;k++){
 float a[320]{},b[320]{};if(k==54+reg*36)s.noteOff(key);
 s.render(a,b,320,q,float(mode));
 fx.process(a,b,320,q.drive,q.drift*.58f,q.echo,.11f+.49f*q.pulse,.19f+.59f*q.echo,q.space,.25f+.67f*q.space,.13f+.74f*(1-q.tone));
 fwrite(a,4,320,out);fwrite(b,4,320,out);
 }}
 fclose(out);
}
