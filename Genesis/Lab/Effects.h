#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace landing {
// Stereo insert. Allocate only in prepare(). All time constants use seconds.
class Effects {
    static float unit(float x) noexcept {return std::isfinite(x)?std::clamp(x,0.f,1.f):0.f;}
    static float clean(float x) noexcept {return std::isfinite(x)&&std::abs(x)>1.e-22f?x:0.f;}
    struct Line {
        std::vector<float> data;
        int cursor=0;
        void set(int n){data.assign(std::max(n,4),0.f);cursor=0;}
        void reset() noexcept {std::fill(data.begin(),data.end(),0.f);cursor=0;}
        float read() const noexcept {return data[cursor];}
        float tap(float samples) const noexcept {
            int d=int(samples), i=cursor-d;
            if(i<0)i+=int(data.size());
            int last=i?i-1:int(data.size())-1;
            return data[i]+(samples-float(d))*(data[last]-data[i]);
        }
        void put(float x) noexcept {
            data[cursor]=clean(x);
            if(++cursor==int(data.size()))cursor=0;
        }
        float diffuse(float x) noexcept {
            float y=read()-.63f*x;
            put(x+.63f*y);
            return y;
        }
    };
    std::array<Line,2> chorusLines{},echo{};
    std::array<Line,6> scatters{};
    std::array<Line,8> room{};
    std::array<float,8> low{},gains{};
    std::array<float,7> param{};
    float rate=0, smoothing=0, phase=0, oldTap=0, newTap=0, fade=1;
    int gainCounter=0;
    bool fresh=true;
    static float saturate(float x,float amount) noexcept {
        const float gain=1.f+amount*amount*8.f;
        float z=x*gain;
        return x+amount*(z/(1.f+std::abs(z))*(1.12f-.34f*amount)-x);
    }
    static float triangle(float a) noexcept {
        if(a>=1)a-=1;
        const float t=4.f*std::abs(a-.5f)-1.f;
        return t*(1.5f-.5f*t*t);
    }
    void tail(float& l,float& r,float mix,float size,float damp) noexcept {
        // Cascaded allpasses feed both null-space and common-mode components.
        float a=l,b=r;
        for(int i=0;i<6;i+=2){a=scatters[i].diffuse(a);b=scatters[i+1].diffuse(b);}
        if(gainCounter==0){
            // Sample-rate-independent nominal low-frequency RT60: .38 to 6.48 s.
            float k=-6.90775528f/(rate*(.38f+6.1f*size*size));
            for(int j=0;j<8;j++)gains[j]=std::exp(k*float(room[j].data.size()));
        }
        gainCounter=(gainCounter+1)&63;
        float sum=0;
        for(int j=0;j<8;j++){
            low[j]=clean(low[j]+damp*(room[j].read()-low[j]));
            sum+=low[j];
        }
        // Householder reflection I - 2 vv' / (v'v), v=(1,...,1).
        for(int j=0;j<8;j++){
            float y=(j&1)?b:a;
            room[j].put(gains[j]*(low[j]-.25f*sum)+((j&2)?-.5f:.5f)*y);
        }
        const float wl=low[0]+low[3]-low[4]-low[7];
        const float wr=low[1]-low[2]+low[5]-low[6];
        l+=mix*(.24f*a+.38f*wl-.39f*l);
        r+=mix*(.24f*b+.38f*wr-.39f*r);
    }
public:
    void prepare(double sr){
        rate=float(std::clamp(std::isfinite(sr)?sr:48000.,8000.,768000.));
        smoothing=1.f-std::exp(-1.f/(.012f*rate));
        for(auto& line:chorusLines)line.set(int(rate*.030f)+3);
        for(auto& line:echo)line.set(int(rate*.75f)+4);
        constexpr float ap[]={.00317f,.00409f,.00767f,.00613f,.01237f,.01049f};
        constexpr float fdn[]={.02771f,.03113f,.03577f,.04133f,.04553f,.05249f,.06083f,.06919f};
        for(int i=0;i<6;i++)scatters[i].set(int(ap[i]*rate)|1);
        for(int i=0;i<8;i++)room[i].set(int(fdn[i]*rate)|1);
        reset();
    }
    void reset() noexcept {
        for(auto& line:chorusLines)line.reset();
        for(auto& line:echo)line.reset();
        for(auto& line:scatters)line.reset();
        for(auto& line:room)line.reset();
        low.fill(0);phase=0;fade=1;gainCounter=0;fresh=true;
    }
    void process(float* L,float* R,int n,float drive,float chorus,float delay,float time,
                 float feedback,float reverb,float size,float damp) noexcept {
        if(rate<=0||!L||!R||n<=0)return;
        float bright=1.f-unit(damp);
        std::array<float,7> target{unit(drive),unit(chorus),unit(delay),.84f*unit(feedback),
            unit(reverb),unit(size),1.f-std::exp(-6.2831853f*(1150.f+16750.f*bright*bright)/rate)};
        float samples=rate*(.04f+.71f*unit(time));
        if(fresh){fresh=false;param=target;oldTap=newTap=samples;}
        for(int i=0;i<n;i++){
            for(int j=0;j<7;j++){
                float d=target[j]-param[j];
                param[j]=std::abs(d)<1.e-6f?target[j]:param[j]+smoothing*d;
            }
            float l=saturate(clean(L[i]),param[0]),r=saturate(clean(R[i]),param[0]);
            phase+=.31f/rate;if(phase>=1)phase-=1;
            const float cl=chorusLines[0].tap(rate*(.012f+.0037f*triangle(phase)));
            const float cr=chorusLines[1].tap(rate*(.014f+.0042f*triangle(phase+.32f)));
            chorusLines[0].put(l);chorusLines[1].put(r);
            l+=.46f*param[1]*(cl-l);r+=.46f*param[1]*(cr-r);
            // Fade between stationary taps to keep delay automation pitch neutral.
            if(fade>=1 && std::abs(samples-newTap)>.01f){oldTap=newTap;newTap=samples;fade=0;}
            float dl=echo[0].tap(newTap),dr=echo[1].tap(newTap);
            if(fade<1){
                dl=fade*dl+(1-fade)*echo[0].tap(oldTap);
                dr=fade*dr+(1-fade)*echo[1].tap(oldTap);
                fade=std::min(1.f,fade+1.f/(.025f*rate));
            }
            echo[0].put(.5f*(l+r)+dr*param[3]);echo[1].put(.5f*(r-l)+dl*param[3]);
            l+=param[2]*(.67f*dl-.23f*l);r+=param[2]*(.67f*dr-.23f*r);
            tail(l,r,param[4],param[5],param[6]);
            L[i]=l;R[i]=r;
        }
    }
};
} // namespace landing

