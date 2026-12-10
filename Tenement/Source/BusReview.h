#pragma once
#include <atomic>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <memory>
#include <vector>

namespace home {
// Measurements at the actual Desk input. All logarithms run on the command thread.
struct BusPass {
    enum class Verdict { Unavailable, Ok, Timing, Silence, Peak, Mono, Level, Crest };
    bool present=false,broken=false;
    int64_t first=0,end=0;
    int rate=0,channels=0;
    double stereo=0,mono=0;
    float high=0;
    static float db(double energy){return float(10*std::log10(std::max(energy,1.e-12)));}
    float rms()const{return db(stereo/std::max<int64_t>(1,end-first));}
    float fold()const{return db(mono/std::max(1.e-20,stereo));}
    float peak()const{return db(double(high)*high);}
    bool audible()const{return stereo>1.e-10*(end-first);}
    struct Hop {float stereoEnergy,centreEnergy;};
    std::vector<Hop> hops;
    double tailStereo=0,tailMono=0;
    struct Loss {int start=-1;float before=0,after=0;int length=0;} loss; // samples from pass start
    double lossSeconds()const{return double(loss.start)/std::max(1,rate);}
    int lossMs()const{return int(std::round(1000.*loss.length/std::max(1,rate)));}
    int boundary(int index)const{
        int hop=int(std::round(rate*.1));
        return (index/2)*hop+(index%2)*(hop/2);
    }
    Loss localLoss(const BusPass& b)const{
        Loss worst;
        const double floor=std::max(1.e-6,.004*std::max(stereo,b.stereo)/std::max<int64_t>(1,end-first));
        auto inspect=[&](int start,int samples,double a,double m,double t,double c){
            if(samples<=0||std::min(a,t)<samples*floor)return;
            float x=db(m/a),y=db(c/t);
            if(x-y>3.f&&x-y>worst.before-worst.after)worst={start,x,y,samples};
        };
        // Four half-hops span exactly two meter hops even at odd rates.
        const int count=int(std::min(hops.size(),b.hops.size()));
        for(int i=4;i<=count;++i){
            double a=0,m=0,t=0,c=0;
            for(int j=i-4;j<i;++j){
                a+=hops[j].stereoEnergy;m+=hops[j].centreEnergy;
                t+=b.hops[j].stereoEnergy;c+=b.hops[j].centreEnergy;
            }
            int start=boundary(i-4),span=boundary(i)-start;
            inspect(start,span,a,m,t,c);
            // Also score the final incomplete hop together with the last
            // full window. A tiny tail never triggers a verdict on its own.
            if(i==count&&end-first>boundary(i)&&end-first<boundary(i+1))
                inspect(start,int(end-first-start),a+tailStereo,m+tailMono,t+b.tailStereo,c+b.tailMono);
        }
        return worst;
    }
    Verdict compare(const BusPass& b,Loss* detail=nullptr)const{
        if(detail)*detail={};
        using V=Verdict;
        if(!present&&!b.present)return V::Unavailable;
        if(!present||!b.present||broken||b.broken||first!=b.first||end!=b.end||
           rate!=b.rate||channels!=b.channels||end<=first)return V::Timing;
        if(!audible()&&!b.audible())return V::Unavailable;
        if(!audible()||!b.audible())return V::Silence;
        // Experimental tolerances. Check raw headroom before comparing shape.
        if(b.peak()>=0&&(peak()<0||b.peak()>peak()+.05f))return V::Peak;
        if(b.fold()<fold()-1.f)return V::Mono;
        if(hops.size()!=b.hops.size())return V::Timing;
        auto worst=localLoss(b);
        if(detail)*detail=worst;
        if(worst.start>=0)return V::Mono;
        if(std::abs(b.rms()-rms())>1.25f)return V::Level;
        if(std::abs((b.peak()-b.rms())-(peak()-rms()))>1.5f)return V::Crest;
        return V::Ok;
    }
};

// One audio writer. Reject a torn snapshot without waiting for another block.
struct BusCapture {
    static_assert(std::atomic<double>::is_always_lock_free&&std::atomic<int64_t>::is_always_lock_free);
    std::atomic<unsigned> request{0},stamp{0},published{0};
    std::atomic<bool> broken{false};
    std::atomic<int64_t> first{0},end{0};
    std::atomic<int> rate{0},channels{0};
    std::atomic<double> stereo{0},mono{0};
    std::atomic<float> high{0};
    unsigned serial=0; // command thread
    struct Slot {std::atomic<float> power{0},centre{0};};
    static_assert(std::atomic<float>::is_always_lock_free);
    static constexpr int capacity=12000;
    std::unique_ptr<Slot[]> slots; // allocated once on first Desk check, before request
    std::atomic<int> count{0};
    std::atomic<double> savedStereo{0},savedMono{0};
    template<class Meter> void observe(const Meter& meter){
        if(meter.n!=0&&meter.n!=meter.hop/2)return;
        checkpoint(meter.totalStereo+meter.stereo,meter.totalMono+meter.mono);
    }
    void checkpoint(double power,double centre){
        int i=count.load(std::memory_order_relaxed);
        if(i>=capacity)return;
        slots[i].power=float(power-savedStereo.load());
        slots[i].centre=float(centre-savedMono.load());
        savedStereo=power;savedMono=centre;
        count=i+1;
    }
    void arm(){if(!slots)slots=std::make_unique<Slot[]>(capacity);if(!++serial)++serial;request=serial;}
    void cancel(){request=0;}
    bool begin(unsigned token,int64_t position,int hz,int width){
        ++stamp;
        bool fresh=published.load()!=token;
        if(fresh){
            count=0;savedStereo=0;savedMono=0;first=position;rate=hz;channels=width;broken=false;
        }else if(end.load()!=position||rate.load()!=hz||channels.load()!=width)broken=true;
        return fresh;
    }
    void publish(unsigned token,int64_t stop,float peak,double energy,double centre){
        end=stop;high=peak;stereo=energy;mono=centre;published=token;
        ++stamp;
    }
    BusPass read()const{
        unsigned token=request.load(),s=stamp.load();
        if(!token)return {};
        BusPass p;
        p.present=published.load()==token;
        if(p.present){
            p.broken=broken.load();p.first=first.load();p.end=end.load();
            p.rate=rate.load();p.channels=channels.load();
            int size=count.load();
            p.hops.reserve(size);
            for(int i=0;i<size;i++)p.hops.push_back({slots[i].power.load(),slots[i].centre.load()});
            p.high=high.load();p.stereo=stereo.load();p.mono=mono.load();
            p.tailStereo=p.stereo-savedStereo.load();p.tailMono=p.mono-savedMono.load();
        }
        if((s&1)||s!=stamp.load()){p.present=true;p.broken=true;}
        return p;
    }
};
}
