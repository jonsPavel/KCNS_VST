#pragma once
#include "IronCore.h"
// Same reference curve at both ends, independent state. Integrate from the
// previous input to the current one in two half steps. The low-frequency
// loss is applied at the current sample, without delaying the dry path.
struct InputIronStage {
    IronCore core;
    double previous=0.;
    bool active=false;
    double tick(double x,double amount,double fs) noexcept {
        const double prev=previous;
        previous=x;
        if(amount<=0.){
            if(active){core={};active=false;}
            return x;
        }
        active=true;
        const double d=std::max(1.,amount);
        const double a=core.residual(.75*prev+.25*x,d,.5/fs);
        const double b=core.residual(.25*prev+.75*x,d,.5/fs);
        // Extrapolate the two midpoint losses to the end of this interval.
        return x+std::min(1.,amount)*(1.5*b-.5*a);
    }
};
