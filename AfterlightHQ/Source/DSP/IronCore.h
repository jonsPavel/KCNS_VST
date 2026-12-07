#pragma once
#include <cmath>
#include <algorithm>
// Unitless shunt model. Source loss is proportional to the magnetising
// current; integrate the remaining winding voltage into flux. Work in
// input-referred units so that drive automation does not rescale old flux.
struct IronCore {
    double phi=0, linear=0, domain=0;
    static constexpr double leak=.15;
    static double loss(double f,double d,double lag) noexcept {
        const double u=f*d;
        const double n=u*u;
        return f*(leak+.067*n/(1.+.012*n))+.00042*(f-lag);
    }
    // Midpoint update, one bounded domain relaxation step. Returns the
    // excess voltage relative to a linear core driven by the same input.
    double residual(double x,double drive,double dt) noexcept {
        const double k=125.66370614359172*dt;
        const double p=phi+.5*k*(x-loss(phi,drive,domain));
        const double r=linear+.5*k*(x-leak*linear);
        const double rate=24.*dt+12.*drive*std::abs(p-phi);
        const double move=(p-domain)*rate/(1.+rate);
        const double drop=loss(p,drive,domain+.5*move);
        phi+=k*(x-drop);linear+=k*(x-leak*r);domain+=move;
        return leak*r-drop;
    }
};
