#include "../Source/Blade.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <vector>
using namespace home;
int main(){
  for(int fs:{44100,48000,96000,192000})for(int i=0;i<3;++i){
    for(int mode=0;mode<6;++mode){
      Blade b;b.prepare(fs);BladeSettings s;
      s.on=mode!=0;s.external=mode>=3;
      for(int k=0;k<3;k++){s.range[k]=i==k?6.f:0.f;s.threshold[k]=-35;}
      double in=0,out=0;
      for(int t=0;t<fs;++t){
        float x=.3f*std::sin(2*Blade::pi*Blade::hz[i]*t/fs),l=x,r=-x;
        b.process(l,r,0,mode==3?x:0,true,mode==1?0:mode==5?.5f:1.f,s);
        assert(std::isfinite(l)&&l==-r);
        if(t>=fs/2){in+=x*x;out+=l*l;}
      }
      double db=10*std::log10(out/in);
      double ref=(mode==2||mode==3)?-6.:0.;
      assert(std::abs(db-ref)<.02);
      std::array<float,3> cut{};cut[i]=b.bands[i].cut;
      assert(std::abs(Blade::response(float(Blade::hz[i]),fs,cut)-db)<.02);
      s.on=false;
      for(int t=0;t<fs/3;t++){float l=.17f,r=l;b.process(l,r,0,0,false,1,s);}
      assert(b.idle);
    }
    std::cout<<fs<<" band "<<i<<" internal and external -6dB, bypass, silent key, graph PASS\n";
  }
  Blade b;b.prepare(48000);BladeSettings s;s.on=s.external=true;
  s.range[0]=s.range[2]=0;s.range[1]=6;s.threshold[1]=-45;
  for(int i=0;i<48000;++i){
    float a=.2f*std::sin(2*Blade::pi*1850*i/48000),z=a;
    b.process(a,z,.1f,.1f,false,1,s);
    assert(b.bands[1].cut==0);
  }
  // Test sustained half authority independently of the disconnected-key case.
  b.reset();
  for(int i=0;i<48000;++i){
    float a=.2f*std::sin(2*Blade::pi*1850*i/48000),z=a;
    b.process(a,z,z,z,true,.5f,s);
  }
  assert(std::abs(20*std::log10(1-b.bands[1].cut)+3)<.01);
  std::cout<<"PASS half authority\n";
  std::ifstream input("compare.f32",std::ios::binary);
  std::ofstream output("blade.f32",std::ios::binary);
  s.external=false;s.range[0]=3;s.range[1]=5;s.range[2]=4;
  s.threshold[0]=-24;s.threshold[1]=-33;s.threshold[2]=-39;
  b.reset();
  for(int i=0;i<480000;++i){
    float a[2];input.read((char*)a,sizeof(a));assert(input);
    b.process(a[0],a[1],0,0,false,1,s);
    output.write((char*)a,sizeof(a));
  }
}
