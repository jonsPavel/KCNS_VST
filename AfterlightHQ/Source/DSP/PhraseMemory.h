#pragma once
#include <algorithm>
#include <cmath>

// Envelope contrasts only. No pitch, language, recording or future samples.
// Reset one independent instance per detector, copy it on stereo linking.
struct PhraseMemory {
    double peak=0.,note=0.,body=0.,active=0.,duty=0.,restore=0.;
    double k[7]{};
    void prepare(double fs) noexcept {
        *this={};
        constexpr double t[]={.0025,.050,.40,.008,.18,.0015,.014};
        for(int i=0;i<7;++i) k[i]=-std::expm1(-1./(fs*t[i]));
    }
    double tick(double key,double gr) noexcept {
        const double loss=std::max(0.,gr);
        const double e=std::min(16.,key*key);
        peak+=k[0]*(e-peak);
        note+=k[1]*(e-note);
        body+=k[2]*(e-body);
        // Instantaneous activity averaged separately from the energy poles.
        // A loud transient must not leave the noise gate open for a long tail.
        const double present=e/(e+1.e-5);
        active+=k[3]*(present-active);
        duty+=k[4]*(present-duty);
        const double hit=std::max(0.,(peak-2.*note)/(peak+note+1.e-5));
        const double end=std::max(0.,(body-1.35*note)/(body+note+1.e-5));
        const double onset=.48*hit*(peak/(peak+1.e-4));
        const double tail=.48*end*active*duty*(1.-hit);
        const double cap=std::min(4.,.65*loss);
        const double goal=std::min(cap,loss*(onset+tail));
        restore+=(goal-restore)*k[goal>restore?5:6];
        restore=std::min(cap,restore);
        return loss-restore;
    }
};
