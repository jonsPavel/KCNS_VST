#pragma once
#include <algorithm>
#include <cmath>

// Auxiliary input-referred winding, in parallel with the main IronCore.
// The drive scales the effective coercive distances, not stored flux.
// fs is the actual update rate (2 * project sample rate).
struct LoadedCore {
    double flux=0., soft=0., hard=0., load=0.;
    double k=0., relax=0., pole=0.;

    void reset() noexcept {flux=soft=hard=load=0.;}
    void prepare(double fs) noexcept {
        reset();
        const double dt=1./std::max(16000.,fs);
        k=125.66370614359172*dt;
        relax=32.*dt;
        const double g=std::tan(3.141592653589793*std::min(.40,6200.*dt));
        pole=g/(1.+g);
    }
    double tick(double x,double drive) noexcept {
        // A bounded, leaky Dahl element solved implicitly for each step.
        // Frozen-drive bounds are 0.18/d and 0.95/d, respectively.
        const double d=std::clamp(drive,1.,12.);
        const double mix=.022*d/(1.+.04*d);
        const double step=k*(x-.32*flux-mix*(.6*soft+.4*hard));
        flux+=step;
        const double distance=d*std::abs(step);
        soft=(soft+step)/(1.+relax+distance*(1./.18));
        hard=(hard+step)/(1.+relax+distance*(1./.95));
        // Finite winding loss and a shallow HF shelf for a loaded secondary.
        // Output is a signed voltage correction only, never a dry signal.
        const double v=(x-load)*pole;
        const double hf=x-(load+v);
        load+=2.*v;
        return -mix*(.6*soft+.4*hard+.38*hf);
    }
};
