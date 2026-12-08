#include "../Source/Meter.h"
#include <iostream>
#include <fstream>
#include <cassert>
int main(){
    std::ifstream in("matched.f32",std::ios::binary);
    home::BusMeter meter;meter.prepare(48000);
    for(int j=0;j<4;++j){
        meter.reset();
        for(int i=0;i<480000;++i){
            float x[2];in.read((char*)x,sizeof(x));assert(in);
            meter.push(x[0],x[1],true);
        }
        std::cout<<"scene "<<j<<" LUFS "<<meter.integrated.load()<<" TP "<<meter.tp.load()<<std::endl;
        assert(std::abs(meter.integrated.load()+18)<.01f);
    }
}