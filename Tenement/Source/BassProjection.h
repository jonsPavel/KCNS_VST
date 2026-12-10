#pragma once
#include "Optimizer.h"
#include <complex>
namespace home {
// Command thread only. Project the two Relay cuts through the actual
// one-pole crossovers before taking power and applying auditory spread.
struct BassProjection {
    using Cuts=std::array<std::array<Quarters,2>,4>;
    using Low=std::array<float,3>;
    struct Bin{
        float x,y,xx,xy,yy;
        float residual(float a,float b)const{
            return std::max(.01f,1-2*(a*x+b*y)+a*a*xx+a*b*xy+b*b*yy);
        }
    };
    Bin bins[4]{};
    Low history[3][4]{};
    int count=0;
    double energy=0,power[3]{};
    std::vector<std::array<Low,3>> values;
    void prepare(double fs,int frames){
        values.resize(frames);
        for(int k=0;k<4;k++){
            auto delay=std::polar(1.,-6.283185307179586*Ear::center(k)/fs);
            auto low=[&](double hz){
                double p=std::exp(-6.283185307179586*hz/fs);
                return (1-p)/(1.-p*delay);
            };
            auto x=low(105),y=low(280)-x;
            bins[k]={float(x.real()),float(y.real()),float(std::norm(x)),
                     float(2*std::real(x*std::conj(y))),float(std::norm(y))};
        }
    }
    bool push(int i,const Frame& f,const Cuts& cuts,bool gap){
        float total=0;
        for(float v:f.bands)total+=v;
        if(!(total>1.e-15f&&f.full>0))return false;
        if(gap)count=0;
        energy+=f.full;
        float projected[3][4]{};
        for(int k=0;k<4;k++){
            float e[4]{};
            for(int q=0;q<4;q++)for(int j=0;j<4;j++)
                e[j]+=(f.shortPower[q]+1.e-16f)*bins[k].residual(cuts[j][0][q],cuts[j][1][q]);
            for(int j=0;j<3;j++)projected[j][k]=f.bands[k]*(e[j+1]/e[0]);
        }
        for(int j=0;j<3;j++){
            auto& p=projected[j];
            float delta=0;
            for(int k=0;k<4;k++)delta+=p[k]-f.bands[k];
            power[j]+=f.full*(1+delta/total);
            // Mirror collective::context on the projected spectrum.
            int n=std::min(count+1,4);
            for(int k=0;k<3;k++){
                float v=.83f*p[k]+.115f*p[k?k-1:0]+.055f*p[k+1];
                history[j][count%4][k]=v;
                float sum=0;
                for(int h=0;h<n;h++)sum+=history[j][h][k];
                values[i][j][k]=.6f*v+.4f*std::min(1.6f*v,sum/n);
            }
        }
        ++count;
        return true;
    }
};
}
