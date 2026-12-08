#include "../Source/Whisper.h"
#include <cassert>
#include <iostream>
#include <fstream>
#include <memory>
#include <string>
using namespace home;
int main(){
    WhisperConfig cfg{true,-32.f,6.f,1.f};
    for(int fs:{44100,48000,96000,192000}){
        std::ifstream src("probes"+std::to_string(fs)+".f32",std::ios::binary);
        for(int j=0;j<6;j++){
            Whisper w,d,half,off;
            for(auto* z:{&w,&d,&half,&off})z->prepare(fs);
            double in=0,out=0,db=0,part=0,err=0;
            for(int i=0;i<fs;i++){
                float v=0;src.read((char*)&v,4);assert(src);
                float a=v,b=-v,c=v,e=-v,f=v,g=-v,x=v,y=-v;
                w.process(a,b,1,cfg,false);d.process(c,e,1,cfg,true);
                half.process(f,g,.5f,cfg,false);off.process(x,y,0,cfg,true);
                assert(a==-b&&c==-e&&x==v&&y==-v&&std::isfinite(a));
                if(i>=fs/2){
                    in+=v*v;out+=a*a;db+=-20*std::log10(1-w.cut);
                    part+=-20*std::log10(1-half.cut);err=std::max(err,std::abs(double(a+c-v)));
                }
            }
            db/=fs-fs/2;part/=fs-fs/2;
            double delta=10*std::log10((out+1.e-16)/(in+1.e-16));
            std::cout<<fs<<" probe="<<j<<" RMS dB="<<delta<<" centre="<<db<<" half="<<part<<" null="<<err<<std::endl;
            assert(err<2.e-7&&db<6.01&&part<3.01);
            if(j==0||j==4){assert(delta<-2&&db>4&&part>2);}
            else assert(std::abs(delta)<.1);
            WhisperConfig bypass{};for(int i=0;i<fs/5;i++){float l=.2f,r=-l;w.process(l,r,1,bypass,false);}
            assert(w.idle);
        }
    }
    auto s=std::make_unique<Stats>();s->role=Lead;s->n=30;
    for(int i=0;i<s->n;++i)s->f[i].bands[12]=.001f;
    assert(std::abs(Whisper::learn(*s,-22)+38)<.01);
    s->role=Guitar;assert(Whisper::learn(*s,-22)==-22);
    s->role=Double;s->n=3;assert(Whisper::learn(*s,-22)==-22);
    std::cout<<"PASS detectors, linked stereo, null, bypass, limit, learn"<<std::endl;
}