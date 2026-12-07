#pragma once
#include <algorithm>
#include <cmath>

// A bounded behavioural fit, not a circuit reconstruction. Never share state
// between channels. Drive is linear (unity at 0 dB), bias 0..1, neutral at .5.
struct Lamp {
    double previous = 0., previousOutput = 0., residualDC = 0.;
    static double triode(double z, double b) noexcept {
        const double u = z * z;
        const double odd = z * (1. - u * (.00085238 + .000017669 * u)
                                             / (1. + .000034532 * u * u));
        const double even = u * (.00318387 + .000162708 * u)
                               / (1. + .000197536 * u * u);
        // Bias adjusts asymmetry and headroom together, keeping unit slope at zero.
        const double w = odd + (1. + .6 * b) * even;
        const double rail = w >= 0. ? 16.1944 + 2. * b : 5.25733 - .85 * b;
        const double a = w / rail;
        const double a2 = a * a, a4 = a2 * a2;
        return w / std::sqrt(std::sqrt(std::sqrt(1. + a4 * a4)));
    }

    double tick(double x, double driveLinear, double bias01, double fs) noexcept {
        const double drive = std::clamp(driveLinear, .01, 100.);
        const double bias = 2. * std::clamp(bias01, 0., 1.) - 1.;
        // Evaluate at 2x using linear midpoint interpolation. Low-pass only
        // the nonlinear residual, preserving dry alignment and small-signal HF.
        const double z = x * drive;
        const double now = triode(z, bias) / drive;
        const double mid = triode(.5 * (previous + x) * drive, bias) / drive;
        double y = .25 * (previousOutput + 2. * mid + now);
        // Matched linear path tends to zero at deep overload, preventing
        // large dry transients leaking through a heavily saturated stage.
        const double oldZ = previous * drive;
        y += .5 * (x - previous) / (1. + .002 * (z * z + oldZ * oldZ));
        previous = x;
        previousOutput = now;
        // AC coupling after the nonlinear stage. A 2 Hz corner also clears
        // the asymmetric offset when the outer treble network is disabled.
        residualDC += (12.56637061435917 / fs) * (y - residualDC);
        return y - residualDC;
    }
};
