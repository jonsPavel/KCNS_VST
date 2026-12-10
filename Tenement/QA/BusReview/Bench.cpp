#include "BusReview.h"
#include "Meter.h"
#include <chrono>
#include <iostream>
#include <vector>
using namespace home;
int main(){
    std::cout<<"BusCapture_bytes="<<sizeof(BusCapture)<<" BusPass_bytes="<<sizeof(BusPass)<<'\n';
    for(int fs:{48000,96000})for(int bs:{64,128,512}){
        BusMeter meter;meter.prepare(fs);
        BusCapture cap;
        std::vector<double> times[2];
        std::vector<float> input(bs);
        for(int pass=0;pass<8;pass++){
            bool active=(pass%4==1||pass%4==2);
            if(active)cap.arm();else cap.cancel();
            meter.reset();
            for(int i=0;i<550;i++){
                for(int j=0;j<bs;j++)input[j]=float(.15*std::sin((i*bs+j)*.071));
                auto start=std::chrono::steady_clock::now();
                unsigned id=cap.request.load();
                if(id&&cap.begin(id,i*bs,fs,2))meter.reset();
                for(float x:input){meter.push(x,.9f*x,true);if(id)cap.observe(meter);}
                if(id)cap.publish(id,(i+1)*bs,meter.high,meter.totalStereo+meter.stereo,meter.totalMono+meter.mono);
                double us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count();
                if(i>=50)times[active].push_back(us);
            }
            if(active&&(!cap.read().audible()||cap.read().broken))return 1;
        }
        for(int k=0;k<2;k++){
            auto& a=times[k];std::sort(a.begin(),a.end());
            std::cout<<fs<<" "<<bs<<" active="<<k<<" n="<<a.size()<<" median_us="<<a[999]<<" p99_us="<<a[1979]
                     <<" max_us="<<a.back()<<" late="<<(a.end()-std::upper_bound(a.begin(),a.end(),bs*1.e6/fs))<<'\n';
        }
    }
}
