#pragma once
#include <atomic>
#include <cmath>
#include <algorithm>
// One-shot measurement only. Message thread owns tickets, audio thread owns sums.
// For input x and wet signal w the desired wet gain g satisfies
// sum(((1-m)x + g*m*w)^2) = sum(x^2). C includes dry/wet correlation.
struct MatchRms {
    std::atomic<unsigned> request{0},done{0};
    std::atomic<float> result{0};
    unsigned active=0;
    int skip=0,left=0,count=0;
    double A=0,B=0,C=0,maxWet=0,maxDry=0;
    void reset() noexcept { request.store(0); active=0; left=0; }
    bool begin(double fs) noexcept {
        auto id=request.load(std::memory_order_acquire);
        if(!id){active=0;return false;}
        if(id!=active){
            active=id;skip=int(.15*fs);left=int(3*fs);count=0;
            A=B=C=maxWet=maxDry=0;
        }
        return left>0;
    }
    void push(double x,double wet,double mix) noexcept {
        if(skip>0||left<=0)return;
        const double a=x*(1.-mix),b=wet*mix;
        A+=b*b; B+=x*x-a*a; C+=a*b; ++count;
        maxWet=std::max(maxWet,std::abs(b));maxDry=std::max(maxDry,std::abs(a));
    }
    void frame() noexcept {
        if(skip>0){--skip;return;}
        if(left<=0||--left)return;
        double db=-1000.;
        if(B>count*1.e-7 && A>count*1.e-10){
            const double g=(std::sqrt(C*C+A*B)-C)/A;
            if(g>0 && std::isfinite(g)){
                db=std::clamp(20.*std::log10(g),-9.,9.);
                // Do not recommend boosting beyond the available measured headroom.
                if(db>0) db=std::min(db,20.*std::log10(std::max(1.,(.98-maxDry)/maxWet)));
            }
        }
        result.store(float(db),std::memory_order_relaxed);
        done.store(active,std::memory_order_release);
    }
};
