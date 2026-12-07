#pragma once
#include <algorithm>
#include <cmath>
#if defined(_M_X64) || defined(__SSE2__)
#include <emmintrin.h>
#endif

// Run on the shared 2x grid. The two 16*F+1 FIR kernels have a combined
// delay of 16 grid samples, matching both original lamp branches.
// Phase zero is the exact centre tap. Normalise each phase to unit DC.
template<int F> struct LampRate {
    double h[F][16]{},history[32]{},past[F][32]{};
    int head=0;
    double g=0.,state=0.;
    void prepare(double fs) noexcept {
        constexpr double pi=3.141592653589793;
        const double k=std::tan(pi*600./(fs*2.*F));g=k/(1.+k);
        for(int p=1;p<F;++p){
            double sum=0.;
            for(int j=0;j<16;++j){
                const double d=pi*(j+double(p)/F-8.);
                sum+=h[p][j]=std::sin(d)/d*(.42+.5*std::cos(d/8)+.08*std::cos(d/4));
            }
            for(auto& v:h[p])v/=sum;
        }
    }
    void clearHistory() noexcept {
        std::fill_n(history,32,0.);
        for(auto& row:past)std::fill_n(row,32,0.);
        head=0;state=0.;
    }
    static double dot(const double* a,const double* b) noexcept {
#if defined(_M_X64) || defined(__SSE2__)
        auto xy=_mm_setzero_pd(),zw=_mm_setzero_pd();
        for(int i=0;i<16;i+=4){
            xy=_mm_add_pd(xy,_mm_mul_pd(_mm_loadu_pd(a+i),_mm_loadu_pd(b+i)));
            zw=_mm_add_pd(zw,_mm_mul_pd(_mm_loadu_pd(a+i+2),_mm_loadu_pd(b+i+2)));
        }
        return _mm_cvtsd_f64(_mm_add_sd(xy,_mm_unpackhi_pd(xy,xy)))+
               _mm_cvtsd_f64(_mm_add_sd(zw,_mm_unpackhi_pd(zw,zw)));
#else
        double x=0,y=0,z=0,w=0;
        for(int i=0;i<16;i+=4){
            x+=a[i]*b[i];y+=a[i+1]*b[i+1];z+=a[i+2]*b[i+2];w+=a[i+3]*b[i+3];
        }
        return (x+y)+(z+w);
#endif
    }
    template<class Fn> double tick(double x,const Fn& shape) noexcept {
        if(--head<0)head=15;
        history[head]=history[head+16]=x;
        // At output time n, phases p>0 contribute samples from n-1-j.
        double y=0.;
        for(int p=1;p<F;++p)y+=dot(h[F-p],past[p]+head+1);
        for(int p=0;p<F;++p){
            const double v=p?dot(h[p],history+head):history[head+8];
            const double change=(v-state)*g,low=state+change;
            state=low+change;
            past[p][head]=past[p][head+16]=shape(v,low);
        }
        return (y+past[0][head+8])/F;
    }
};

// Global decision for both channels. Thresholds refer to the actual
// post-compression peak multiplied by drive, before the waveshaper.
struct QualityGate {
    int hold=0;
    int choose(int mode,double peak,double fs) noexcept {
        if(mode!=3){hold=0;return mode;}
        if(peak>=6. || (hold>0 && peak>=4.))hold=int(.25*fs);
        else if(hold>0)--hold;
        return hold>0?1:0;
    }
};
