#include "../Source/Engine.h"
#include <algorithm>
#include <cstdio>
#include <array>
#include <chrono>
#include <numeric>
#include <vector>
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <cstdint>
using namespace chaos;
int main(){
    Engine e;
    printf("Engine=%zu bytes Patch=%zu bytes\n",sizeof(e),sizeof(Patch));
    constexpr int maxN=32000;
    std::vector<float> a(maxN),b(maxN),c(maxN),d(maxN);
    float peak=0;
    for(int mode=0;mode<4;++mode){
        float minRms=2.f,maxRms=0;
        int worst=0;
        auto patch=Patch{};
        patch.mode=mode;
        for(int k=0;k<144;++k){
            int sr=(k%3==0?44100:k%3==1?48000:96000);
            int key=24+(k*7)%70;
            patch.seed=(k==143?0:((k+1)*4564173u));
            patch.shape=k%2;patch.inner=(k/2)%4;
            patch.tone=float((k*3)%17)/16;
            patch.motion=float((k*7)%17)/16;
            patch.space=float((k*5)%17)/16;
            patch.duration=.13f;
            int n=int(sr*.32f);
            int off=int(.064*sr);
            auto render=[&](std::vector<float>& left,std::vector<float>& right,int block){
                std::fill_n(left.data(),n,0.f);std::fill_n(right.data(),n,0.f);
                e.noteOn(key,1.f,patch);
                for(int j=0;j<n;){
                    if(j==off)e.noteOff(key);
                    int cnt=std::min(block,(j<off?off:n)-j);
                    e.render(left.data()+j,right.data()+j,cnt);
                    j+=cnt;
                }
            };
            e.prepare(sr);
            render(a,b,512);
            assert(e.activeVoices()==0);
            e.noteOn(60,.5f,Patch{33,2,3,0,.06f,0,0,0});
            std::fill(c.begin(),c.end(),0.f);std::fill(d.begin(),d.end(),0.f);
            e.render(c.data(),d.data(),n);
            render(c,d,127);
            assert(!memcmp(a.data(),c.data(),n*4)&&!memcmp(b.data(),d.data(),n*4));
            double power=0;
            for(int j=0;j<n;++j){
                assert(std::isfinite(a[j])&&std::isfinite(b[j]));peak=std::max({peak,std::abs(a[j]),std::abs(b[j])});
                power+=a[j]*a[j]+b[j]*b[j];
                if(patch.shape==0&&j>=int(sr*patch.duration)+1)assert(a[j]==0&&b[j]==0);
            }
            const float rms=float(std::sqrt(power/(2*n)));
            if(rms<minRms){minRms=rms;worst=k;}
            maxRms=std::max(rms,maxRms);assert(rms>.0001f);
        }
        printf("Mode %d: verified 144 patches, rms_db=%.2f to %.2f worst=%d\n",mode,20*log10(minRms),20*log10(maxRms),worst);
    }
    for(int mode=0;mode<4;++mode)for(int voices:{1,16}){
        int n=128;
        std::vector<double> dt;
        dt.reserve(3000);e.prepare(48000);
        for(int k=0;k<voices;++k)e.noteOn(40+3*k,.83f,Patch{unsigned(511+k),mode,3,1,3.f,.6f,.5f,.5f});
        for(int i=0;i<3100;++i){
            std::fill_n(a.data(),n,0.f);std::fill_n(b.data(),n,0.f);
            auto t=std::chrono::steady_clock::now();
            e.render(a.data(),b.data(),n);
            auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-t).count();
            if(i>=100)dt.push_back(us);
            for(int j=0;j<n;++j){assert(std::isfinite(a[j])&&std::isfinite(b[j]));peak=std::max({peak,std::abs(a[j]),std::abs(b[j])});}
        }
        std::sort(dt.begin(),dt.end());printf("Mode %d %d voices 128 frames: p50=%.2f us p99=%.2f us max=%.2f us\n",mode,voices,dt[1499],dt[2969],dt.back());
        e.allNotesOff();e.render(a.data(),b.data(),2000);assert(!e.activeVoices());
    }
    printf("Max abs %.5f\n",peak);assert(peak<.971f);
    e.prepare(44100);
    for(int i=0;i<4096;++i){
      auto bad=std::numeric_limits<float>::quiet_NaN();
      e.noteOn(i%128,.7f,Patch{unsigned(i),i%4,(i/4)%4,(i/16)%2,i%2?12.f:bad,bad,1,1});
      e.pitchBend(i%2?12.f:-12.f);
      e.controls(bad,i%2?1.f:0.f,1,12);
      std::fill_n(a.data(),256,0.f);std::fill_n(b.data(),256,0.f);
      e.render(a.data(),b.data(),256);
      for(int j=0;j<256;++j)assert(std::isfinite(a[j])&&std::isfinite(b[j])&&std::abs(a[j])<.971f&&std::abs(b[j])<.971f);
    }
    e.reset();assert(e.activeVoices()==0);puts("PASS");
}

