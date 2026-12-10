#include "Review.h"
#include <chrono>
#include <iostream>
using namespace home;
// Only publication overhead for 32 track checks. No DSP or audio driver.
int main(){
    using Clock=std::chrono::steady_clock;
    std::array<RangeCapture,32> nodes;
    std::vector<double> elapsed;
    elapsed.reserve(20000);
    for(int i=0;i<21000;i++){
        auto first=int64_t(i)*128;
        auto t=Clock::now();
        for(auto& node:nodes){
            node.begin(1,first);
            node.finish(1,first+128);
        }
        auto stop=Clock::now();
        if(i>=1000)elapsed.push_back(std::chrono::duration<double,std::micro>(stop-t).count());
    }
    for(auto& node:nodes)if(node.read(1).end!=21000*128)return 1;
    std::sort(elapsed.begin(),elapsed.end());
    std::cout<<"RangeCapture bytes="<<sizeof(RangeCapture)<<" 32 tracks x 20000 blocks of 128, us median="
             <<elapsed[9999]<<" p99="<<elapsed[19799]<<" max="<<elapsed.back()<<std::endl;
}
