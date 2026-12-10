#include "Vocal.h"
#include <iostream>
#include <fstream>
#include <cassert>
using namespace home;
int main(int argc,char**argv){
    assert(argc==2);std::ifstream file(argv[1],std::ios::binary);assert(file);
    vocal::Probe probe;probe.reserve();probe.begin(44100,1);
    float frame[14];int n=0;
    while(file.read((char*)frame,sizeof frame)){
        probe.push(n/1764,frame[12],frame[13]);++n;
    }
    probe.finish();auto d=probe.result(1);
    std::cout<<"choice "<<d.id<<" frames "<<d.frames<<" HF "<<d.bright<<" spread "<<d.spread<<"\n";
    for(int k=0;k<vocal::paths;k++)std::cout<<k<<" contrast "<<d.contrast[k]<<" focus "<<d.focus[k]<<" spill "<<d.spill[k]<<" loss "<<d.loss[k]<<" score "<<d.merit[k]<<"\n";
}
