#pragma once
#include <algorithm>
#include <cmath>

// Empirical key weighting from 143 sweeps at 48 kHz, PAR / Sharp.
// Cascaded trapezoidal one-pole shelves, isolated from the audible path.
struct Detector {
    double state[7]{}, pole[7]{}, weight[8]{};
    double lastFs=0, lastMid=-1;
    bool wasMax=false;
    void tune(double mid,double fs,bool maxCh) noexcept {
        static constexpr double freqs[]={42,122,330,1040,3770,7900,13000};
        static constexpr double knots[]={0,.04,.10,.16,.25,.50,.75,1};
        static constexpr double table[][8]={
            {0.874228,1.455471,1.630247,0.851541,0.794607,3.490596,1.999075,0.177363},
            {0.934964,1.868085,1.524462,0.934802,0.584876,3.772822,2.136221,0.150894},
            {1.137332,2.653149,1.466894,0.644913,0.508875,4.398173,2.439286,0.120313},
            {1.523524,3.175740,1.323813,0.478661,0.493763,4.768422,2.622346,0.106088},
            {2.221613,2.886540,1.156671,0.400220,0.507560,4.962050,2.707878,0.100003},
            {4.141351,1.975727,0.837137,0.299442,0.585311,4.903385,2.689386,0.101122},
            {4.589306,1.770247,0.719447,0.251978,0.623402,4.820181,2.647577,0.103746},
            {4.187298,1.648441,0.682361,0.243757,0.650096,4.733727,2.604479,0.106630},
            {1.531801,1.701959,0.710166,1.195405,2.792169,1.269716,0.648157,0.188758},
            {3.232268,1.177785,0.458814,0.678521,3.013200,1.358746,0.688327,0.165704},
            {2.694944,0.991986,0.389280,0.716040,3.026367,1.364190,0.690803,0.164857},
            {2.304963,0.903832,0.369827,0.755824,3.016876,1.360187,0.688901,0.165463},
            {1.992961,0.876451,0.374368,0.772271,3.014153,1.358961,0.688392,0.165618},
        };
        if(lastFs!=fs){
            lastFs=fs;
            for(int i=0;i<7;++i){
                double g=std::tan(3.141592653589793*std::min(.45,freqs[i]/fs));
                pole[i]=g/(1+g);
            }
        }
        lastMid=mid; wasMax=maxCh;
        mid=std::clamp(mid,0.,1.);
        int i=0;
        if(maxCh) i=8+std::min(3,int(mid*4));
        else while(i<6 && mid>knots[i+1]) ++i;
        double t=maxCh?mid*4-(i-8):(mid-knots[i])/(knots[i+1]-knots[i]);
        for(int k=0;k<8;++k)
            weight[k]=std::lerp(table[i][k],table[i+1][k],t)-(k==7?0.:1.);
    }
    double tick(double x,double mid01,double fs,bool maxCh) noexcept {
        if(lastFs!=fs||lastMid!=mid01||wasMax!=maxCh) tune(mid01,fs,maxCh);
        for(int i=0;i<7;++i) {
            const double v=(x-state[i])*pole[i];
            const double low=state[i]+v;
            state[i]=low+v;
            x+=weight[i]*low;
        }
        return x*weight[7];
    }
};
