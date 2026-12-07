#include "../Source/Plugin.cpp"
#include <cstdio>
#include <cstdlib>

// A mono program occupies channel 0. The optional stereo key occupies 1 and 2.
struct Measurement { float gr; double energy; };
static Measurement run(int fs, int mode, float right, bool bus=true, bool external=true) {
    Effect p;
    auto buses=p.getBusesLayout();
    buses.inputBuses.set(0,AudioChannelSet::mono());
    buses.outputBuses.set(0,AudioChannelSet::mono());
    buses.inputBuses.set(1,bus?AudioChannelSet::stereo():AudioChannelSet::disabled());
    if(!p.setBusesLayout(buses) || p.getMainBusNumInputChannels()!=1 ||
       p.getBus(true,1)->getNumberOfChannels()!=(bus?2:0)) std::exit(2);
    constexpr int block=127;
    p.setRateAndBufferSizeDetails(fs,block);
    p.prepareToPlay(fs,block);
    auto set=[&](int k,float v){p.state.getParameter(ids[k])->setValueNotifyingHost(v);};
    set(Link,mode/4.f);set(External,external);set(Mood,0);set(Tube,0);set(Trace,0);
    set(Input,.5f);set(Reduction,.5f);set(Mix,1);
    AudioBuffer<float> b(bus?3:1,block);
    MidiBuffer midi;
    double energy=0;
    for(int k=0;k<fs/2;k+=block){
        for(int i=0;i<block;i++){
            const auto phase=MathConstants<double>::twoPi*(k+i)/fs;
            b.setSample(0,i,float(.08*std::sin(233*phase)));
            if(bus){
                b.setSample(1,i,0.f);
                b.setSample(2,i,right*float(std::sin(1000*phase)));
            }
        }
        p.processBlock(b,midi);
        if(p.missingKey.load()!=(external&&!bus))std::exit(3);
        for(int i=0;i<block;i++){
            const double x=b.getSample(0,i);
            if(!std::isfinite(x))std::exit(4);
            if(k>=fs/4)energy+=x*x;
        }
    }
    const float gr=p.meters[2].load();
    if(!std::isfinite(gr)||energy<=0)std::exit(5);
    if(!bus&&external){
        set(External,0);
        p.processBlock(b,midi);
        if(p.missingKey.load())std::exit(6);
    }
    return {gr,energy};
}
int main(){
    ScopedJuceInitialiser_GUI init;
    for(int fs:{44100,48000,96000,192000}){
        const auto left=run(fs,0,.5f),right=run(fs,1,.5f),sum=run(fs,2,.5f),maxCh=run(fs,3,.5f);
        const auto silent=run(fs,1,0),half=run(fs,1,.25f);
        const auto fallback=run(fs,1,0,false),internal=run(fs,1,0,false,false);
        printf("%d Hz GR dB Left %.5f Right %.5f Mono %.5f Max %.5f fallback %.5f\n",
               fs,left.gr,right.gr,sum.gr,maxCh.gr,fallback.gr);
        if(left.gr!=silent.gr || left.energy!=silent.energy) return 7;
        if(right.gr<=left.gr+.1f || maxCh.gr<=left.gr+.1f || sum.gr<=left.gr+.1f) return 8;
        if(right.energy>=left.energy || maxCh.energy>=left.energy || sum.energy>=left.energy) return 9;
        // Mono is (L+R)/2. Max has its own detector weighting, so it need not match Right.
        if(std::abs(sum.gr-half.gr)>1.e-4f || std::abs(sum.energy-half.energy)>1.e-5*half.energy) return 10;
        if(fallback.gr!=internal.gr || fallback.energy!=internal.energy || internal.gr<=left.gr+.1f) return 11;
    }
    puts("PASS mono main + stereo key, silent left, active right, half sum, max, fallback and warning reset");
}
