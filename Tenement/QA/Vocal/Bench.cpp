// Compare the optional Listen stage. No device, VST3 wrapper or playback.
#include "Vocal.h"
#include "Fixture.h"
#include <chrono>
#include <iostream>
int main(){
    using Clock=std::chrono::steady_clock;
    home::vocal::Probe probe;probe.reserve();
    for(int rate:{48000,96000}){
        probe.begin(rate,1);
        std::vector<double> timings;
        VocalFixture input;
        float audio[128];
        for(int k=0;k<4300;k++){
            for(int i=0;i<128;i++)audio[i]=input.sample((k*128+i)*48000LL/rate);
            auto start=Clock::now();
            for(int i=0;i<128;i++)probe.push((128*k+i)*25/rate,audio[i],audio[i]);
            auto end=Clock::now();
            if(k>=300)timings.push_back(std::chrono::duration<double,std::micro>(end-start).count());
        }
        probe.finish();
        std::sort(timings.begin(),timings.end());
        std::cout<<rate<<" paths="<<home::vocal::paths<<" frames="<<probe.published.load()
                 <<" block=128 n=4000 us median="<<timings[1999]<<" p99="<<timings[3959]
                 <<" max="<<timings.back()<<" bytes="<<probe.rows.size()*sizeof(home::vocal::Row)<<std::endl;
    }
}
