// Build once with 0.29 headers and /DOLD_METER, once with current headers.
#include "BusReview.h"
#include "Meter.h"
#include <iostream>
#include <cassert>
using namespace home;
int main(){
    BusCapture cap;
    BusMeter meter;
    constexpr int fs=48000;
    meter.prepare(fs);
    auto run=[&](int ms,int start,int mode){
        cap.arm();
        unsigned token=cap.request.load();
        int stop=ms*48;
        for(int k=0;k<stop;k+=511){
            if(cap.begin(token,k,fs,2))meter.reset();
            int end=std::min(k+511,stop);
            for(int i=k;i<end;i++){
                int u=i-48*start;
                bool flip=(mode==1&&u>=0&&u<9600&&(u<2880||u>=6720))||
                          (mode==2&&i>=stop-6240);
                meter.push(.1f,flip?-.1f:.1f,true);
#ifdef OLD_METER
                if(!meter.n)cap.append(meter.lastStereo,meter.lastMono);
#else
                cap.observe(meter);
#endif
            }
            cap.publish(token,end,meter.high,meter.totalStereo+meter.stereo,meter.totalMono+meter.mono);
        }
        return cap.read();
    };
    int split=0,tail=0;
    auto ref=run(2000,0,0);
    for(int i=0;i<100;i++){
        auto trial=run(2000,800+i,1);
        assert(trial.fold()>-1);
        split+=ref.compare(trial)==BusPass::Verdict::Mono;
        auto base=run(2000+i,0,0),last=run(2000+i,0,2);
        assert(last.fold()>-1);
        tail+=base.compare(last)==BusPass::Verdict::Mono;
    }
    std::cout<<"split="<<split<<"/100 tail="<<tail<<"/100\n";
#ifndef OLD_METER
    assert(split>40&&tail==100);
#endif
}
