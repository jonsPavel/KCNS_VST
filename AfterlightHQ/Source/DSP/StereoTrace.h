#pragma once
#include <algorithm>
#include <cmath>
// Additional control signal for Max Ch only. A short crest and a long note
// of equal amplitude leave different traces. No audio or lookahead buffer.
struct StereoTrace {
    double recent=0, average=0, depth=0;
    double a=0,b=0,rise=0,fall=0;
    void prepare(double fs) noexcept {
        recent=average=depth=0;
        a=-std::expm1(-1./(.003*fs));
        b=-std::expm1(-1./(.029*fs));
        rise=-std::expm1(-1./(.014*fs));
        fall=1./fs;
    }
    double tick(double x,int model,double pr,double memory,double speed) noexcept {
        constexpr double release[]={.081,.136,.106,.300,.081,.174,.225};
        constexpr double sensitivity[]={1.,1.,1.,.54,1.,.89,.75};
        const double energy=std::min(4.,2.*x*x);
        recent+=a*(energy-recent);
        average+=b*(energy-average);
        // Remove stationary ripple, notably on bass notes. Weigh the falling edge
        // more heavily. Saturation and a 12 dB cap bound repeated hits.
        const double delta=average-recent;
        const double amount=std::max(0.,std::abs(delta)-.18*std::max(average,recent)-.0008);
        const double intensity=amount/(amount+.032);
        const double target=(delta>0?11.8:5.2)*intensity*sensitivity[model];
        const double time=release[model]*(.44+1.12*memory)*speed;
        depth+=(target-depth)*(target>depth?rise:std::min(1.,fall/time));
        return depth*std::min(1.,pr*2.)*std::min(1.,memory*2.);
    }
};
