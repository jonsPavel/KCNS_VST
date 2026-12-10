// Offline envelope probe. Run from the project root with local QA/voice.f32.
// Deliberately isolate level contrast from the filter bank and audio callback.
#include "Optimizer.h"
#include <fstream>
#include <iostream>
using namespace home;
int main(){
    std::ifstream file("QA/voice.f32",std::ios::binary);
    std::vector<double> power;
    float frame[1920];
    while(file.read(reinterpret_cast<char*>(frame),sizeof(frame))){
        double e=0;for(float x:frame)e+=double(x)*x;
        power.push_back(e/1920);
    }
    if(power.size()<100||power.size()>1000)return 1;
    double peak=*std::max_element(power.begin(),power.end());
    if(!(peak>0))return 1;
    for(int db:{-22,-24,-26,-28,-30}){
        Stats lead,bed,dub;
        lead.role=Lead;bed.role=Guitar;dub.role=Double;
        lead.level=dub.level=.02f;bed.level=.16f;
        lead.n=10;bed.n=dub.n=int(power.size())+100;
        for(int i=0;i<bed.n;i++){
            for(auto* a:{&lead,&bed,&dub})a->f[i].time=i;
            lead.f[i].e[3]=.0004f;bed.f[i].e[3]=.0256f;
            double shape=i>=50&&i<50+int(power.size())?power[i-50]/peak:0;
            dub.f[i].e[3]=.0004f*(i<10?1:.0009+shape*std::pow(10.,db/10.));
        }
        auto p=optimise({lead,bed,dub},true,true);
        auto& curve=p[1].phrase;
        if(curve.size()!=size_t(bed.n)||curve[30]<=0||curve[bed.n-25]<=0)return 2;
        int held=0;
        for(int i=0;i<int(power.size());i++)held+=curve[50+i]==0;
        std::cout<<"TTS peak frame dB="<<db<<" zero-return frames="<<held<<"/"<<power.size()<<std::endl;
    }
}
