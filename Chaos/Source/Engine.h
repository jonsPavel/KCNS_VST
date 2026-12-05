#pragma once

// Chaos v1. A recipe is pure data. The DSP, including all random streams,
// oscillator phases and reflection history, belongs to the instrument instance.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace chaos {

struct Patch {
    std::uint32_t seed = 298943u;
    int mode = 0, inner = 3, shape = 0;
    float duration = 1.2f, tone = .56f, motion = .4f, space = .38f;
    bool freeSound=false;
};

class Engine {
    static constexpr int voices = 16, tableSize = 4096, ringSize = 2048;
    static constexpr float pi = 3.14159265358979323846f;
    static float clip(float x, float lo, float hi) noexcept {
        return x < lo ? lo : x > hi ? hi : x;
    }
    static float unit(float x) noexcept { return clip(x,0.f,1.f); }
    static float valid(float x, float fallback) noexcept { return std::isfinite(x) ? x : fallback; }
    static float wrap(float x) noexcept { return x - std::floor(x); }
    static float advance(float& phase,float dx) noexcept {
        phase+=dx;
        if (phase>=1.f) phase-=1.f;
        return phase;
    }
    static float soft(float x) noexcept { return x/(1.f+.44f*std::abs(x)); }
    static float limiter(float x) noexcept {
        const float a=std::abs(x);
        if (a<=.68f) return x;
        const float d=a-.68f;
        return std::copysign(.68f+.29f*d/(.29f+d),x);
    }
    static float bendRatio(float semitones) noexcept { return std::exp2(semitones/12.f); }
    static std::uint32_t mix(std::uint32_t x) noexcept {
        x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu;
        return x^(x>>16);
    }
    struct Random {
        std::uint32_t state=1;
        std::uint32_t next() noexcept {
            std::uint32_t a=state; a^=a<<13; a^=a>>17; a^=a<<5;
            return state=a;
        }
        float u() noexcept {return float(next()>>8)*(1.f/16777216.f);}
        float sym() noexcept {return 2.f*u()-1.f;}
        float range(float a,float b) noexcept {return a+(b-a)*u();}
    };
    static Random rng(std::uint32_t x) noexcept {
        const auto h=mix(x); return {h ? h : 0x912f0be3u};
    }
    struct Controls {
        float tone, motion, space, duration;
    };
    static Controls clean(float t,float m,float s,float d) noexcept {
        return {unit(valid(t,.56f)),unit(valid(m,.4f)),unit(valid(s,.38f)),clip(valid(d,1.2f),.06f,12.f)};
    }
    struct Node { float freq=1.f, strength=0, offset=0, relation=1.f; };
    #include "Phenomena.inc"
    struct Voice {
        Phenomenon fx{};bool freeSound=false,audition=false;
        bool active=false, wild=false, shot=false, releasing=false;
        int key=0, algorithm=0, family=0;
        std::uint64_t age=0;
        Controls c{},goal{};
        Random noise{}, mutations{};
        double progress=0;
        float pitch=0, bend=1, gain=0;
        float attackInv=0, attack=0, level=0, sustain=0, shape=0;
        float releaseGain=1,releaseSpeed=0;
        float carrier=0, aux=0, low=0, vibrato=0, sweep=0, texture=0;
        float root=0, motionInc=0,vibInc=0, sweepDecay=1;
        float drift=0, octave=0, colour=0, width=0, noiseLevel=0;
        float resonance=0, cutoff=0, z1=0, z2=0, g=0, k=0;
        float fb=0, blend=0, tilt=0, strike=1, strikeDecay=1;
        float phase[8]{},ratio[8]{},amplitude[8]{},decay[8]{},energy[8]{},pan[8]{};
        Node nodes[8]{};
        float cursor=0, cursorSpeed=0, field=0,grain=0;
        float time=0, orbital=0, orbitRate=0, fold=0, warp=0, carrierRatio=0;
        float orbitX=0, orbitY=0, targetX=0, targetY=0, evolution=0;
        float walk=0, walkInc=0, hash=0, chaosRate=0, sideband=0;
        float dcX=0, dcY=0, prevL=0, prevR=0,tailL=0,tailR=0, fade=0;
        int delayA=0,delayB=0;
        int shade=0;float veil=0,veilLP=0,ghostPhase=0;
    };
    bool then=false;
    Controls map(const Voice& v,Controls c)const noexcept {
        if(!then)return c;
        // The same partials, event types and timing survive the switch.
        const bool dark=v.shade>=34&&v.shade<58, strain=v.shade>=58&&v.shade<75;
        const bool distant=v.shade>=75&&v.shade<90, still=v.shade>=90;
        c.tone=(dark?.36f:.62f)*c.tone+.045f;
        c.motion=(still?.28f:.64f)*c.motion+(strain?.31f:.08f);
        c.space=.58f*c.space+(distant?.41f:.21f);
        return c;
    }
    std::array<Voice,voices> bank{};
    // No heap, no reverb shared across notes. A new voice reads only samples
    // written since its own attack, so recycling a slot needs no ring clear.
    std::array<std::array<float,ringSize>,voices> history{};
    std::array<float,tableSize+1> sinus{};
    float sr=48000,invRate=1.f/48000.f, follow=0, dc=0, stealRate=0, bendGoal=1;
    float sin1(float phase) const noexcept {
        const float x=wrap(phase)*float(tableSize);
        // For tiny negative inputs wrap can round to exactly 1.
        const auto i=static_cast<unsigned>(x)&(tableSize-1);
        return sinus[i]+(x-static_cast<float>(static_cast<unsigned>(x)))*(sinus[i+1]-sinus[i]);
    }
    static float blep(float p,float step) noexcept {
        if(p<step){const float t=p/step;return t+t-t*t-1.f;}
        if(p>1.f-step){const float t=(p-1.f)/step;return t*t+t+t+1.f;}
        return 0;
    }
    static float anti(float step) noexcept { return unit((.472f-step)*12.f); }

    // Pick the strongest cells of a 6x8 random field, one per column. The
    // shortest closed path through those landmarks determines spectral motion.
    // The rows map to low-integer ratios, retaining pitch while noise moves.
    static void constellation(Voice& v, Random& r) noexcept {
        constexpr float scale[6]={1.f,1.5f,2.f,3.f,4.f,6.f};
        Node raw[8]{};
        int rows[8]{};
        for(int col=0;col<8;++col){
            float peak=-1;
            for(int y=0;y<6;++y){
                const float a=r.u();
                if(a>peak){peak=a; rows[col]=y;}
            }
            const float shift=v.wild ? r.sym()*.12f : 0.f;
            raw[col]={ scale[rows[col]]+shift, .08f+peak*peak*r.range(.15f,.97f),r.sym(),
                       scale[(rows[col]+int(r.next()%4u)+1)%6] };
        }
        int previous=int(r.next()&7u);unsigned visited=0;
        for(int j=0;j<8;++j){
            int next=previous;
            if(j!=0){
                int best=999;
                for(int i=0;i<8;++i) if(!(visited&(1u<<i))){
                    const int x=std::abs(i-previous),y=rows[i]-rows[previous];
                    const int distance=(x>4 ? 8-x : x);
                    const int cost=distance*distance+2*y*y;
                    if(cost<best){best=cost;next=i;}
                }
            }
            v.nodes[j]=raw[next];visited|=1u<<next;previous=next;
        }
        v.field=r.range(.5f,1.55f);
        v.cursorSpeed=r.range(.55f,4.25f);
        v.grain=r.range(.08f,.42f);
    }

    // Damped modal synthesis. Each mode is the analytic impulse response of
    // an underdamped oscillator. Ratios model strings, a free bar, a bell,
    // and circular membrane modes. A held key supplies sustained excitation.
    void modal(Voice& v, Random& r) const noexcept {
        static constexpr float families[4][8]={
            {1.f,2.f,3.f,4.f,5.f,6.f,7.f,8.f},
            {1.f,2.756f,5.404f,8.933f,13.344f,18.637f,24.81f,31.87f},
            {1.f,1.502f,2.f,2.402f,3.018f,4.17f,5.43f,6.87f},
            {1.f,1.594f,2.136f,2.296f,2.653f,2.918f,3.155f,3.501f}
        };
        const float stretch=r.range(.00002f,.002f),hardness=r.range(.18f,.88f);
        const float pos=r.range(.08f,.85f);
        for(int j=0;j<8;++j){
            float ratio=families[v.family][j];
            if(v.family==0)ratio*=std::sqrt(1.f+stretch*float(j*j));
            if(j)ratio*=1.f+r.sym()*(v.wild?.187f:.002f);
            v.ratio[j]=ratio;
            v.phase[j]=j==0?0.f:r.range(-.045f,.045f)+.05f;
            v.amplitude[j]=j==0?.82f:(.11f+.91f*std::abs(sin1(.5f*pos*float(j+1))))*
                    r.range(.52f,1.1f)/(1.f+j*(.56f-.48f*hardness));
            v.pan[j]=j ? r.range(-.75f,.75f) : 0.f;
            v.decay[j]=r.range(.65f,1.5f)*(.48f+.55f*j);
            v.energy[j]=1.f;
        }
    }

    void initialise(Voice& v,const Patch& p,int key,float velocity) noexcept {
        const float lastL=v.active ? v.prevL : 0.f,lastR=v.active ? v.prevR : 0.f;
        v=Voice{};
        v.fade=1;v.tailL=lastL;v.tailR=lastR;
        v.active=true;v.key=key;v.shot=p.shape==0;
        v.shade=int(mix(p.seed)%100);v.veil=float(then);v.c=v.goal=map(v,clean(p.tone,p.motion,p.space,p.duration));
        v.freeSound=p.freeSound;v.wild=p.mode==3&&!v.freeSound;
        v.algorithm=std::clamp(p.mode,0,2);
        std::uint32_t base=p.seed;
        if(v.wild){
            // Coupled logistic maps generate a second seed space. Random inner
            // selection uses the seed alone, never the order of MIDI events.
            auto x=rng(base^0xdff76329u);
            v.orbitX=x.range(.06f,.94f); v.orbitY=x.range(.06f,.94f);
            v.chaosRate=x.range(3.76f,3.98f);
            for(int j=0;j<19;++j){
                v.orbitX=v.chaosRate*v.orbitX*(1.f-v.orbitX);
                v.orbitY=.91f*(3.96f*v.orbitY*(1.f-v.orbitY))+.09f*v.orbitX;
                base=mix(base ^ std::uint32_t(v.orbitY*16777216.f) ^ x.next());
            }
            v.algorithm=(p.inner>=0&&p.inner<3)?p.inner:int(mix(base)%3u);
            v.orbitRate=x.range(1.8f,28.f);
            v.carrierRatio=x.range(.26f,3.8f);
            v.fold=x.range(.35f,1.55f);v.warp=x.range(.16f,.85f);
            v.sideband=x.range(.15f,.68f);
            v.targetX=v.orbitX;v.targetY=v.orbitY;
        }
        auto r=rng(base^0x854ce213u);
        v.noise=rng(base^0xab82f469u);v.mutations=rng(base^0x196cb771u);
        v.family=int(r.next()&3u);
        v.pitch=std::min(.417f,440.f*invRate*bendRatio(float(key-69)));
        v.bend=bendGoal;
        v.gain=.31f*velocity;
        v.motionInc=invRate*r.range(.07f,2.3f);
        v.vibInc=invRate*r.range(2.2f,7.2f);
        v.texture=r.u();v.vibrato=r.u();
        v.colour=r.u();v.width=r.range(.23f,.77f);
        v.noiseLevel=r.u()*r.u()*.33f;
        v.drift=r.range(-.013f,.013f);v.octave=r.u()<.47f ? 1.f : (r.u()<.68f ? 2.f : .5f);
        v.sweep=r.sym()*r.u()*(v.shot ? 1.65f : .085f);
        if(v.wild)v.sweep=r.range(-.7f,1.8f);
        v.sweepDecay=std::exp(-invRate/r.range(.012f,.15f));
        v.resonance=r.range(.51f,1.7f);
        v.cutoff=r.range(1.f,6.5f);v.blend=r.range(.21f,.86f);
        v.tilt=r.sym();
        v.sustain=r.range(.54f,.96f); v.shape=r.range(.6f,2.75f);
        const float attackTime=v.shot?std::min(v.c.duration*.15f,.001f+.028f*r.u()*r.u()):
            .002f+std::min(v.c.duration*.18f,.76f)*r.u()*r.u();
        v.attackInv=invRate/attackTime;
        v.strikeDecay=std::exp(-invRate/r.range(.003f,.048f));
        v.delayA=std::clamp(int(sr*r.range(.002f,.009f)),1,ringSize-2);
        v.delayB=std::clamp(int(sr*r.range(.011f,.020f)),2,ringSize-1);
        if(v.freeSound){
            configure(v.fx,p.seed,sr);
            v.attackInv=invRate/.0015f;
            return;
        }
        if(v.algorithm==1)modal(v,r);
        if(v.algorithm==2)constellation(v,r);
    }

    float subtract(Voice& v,float d,float lfo,float noise) const noexcept {
        const float p=v.carrier;
        const float pw=clip(v.width+lfo*.16f,.16f,.84f);
        float saw=2*p-1-blep(p,d);
        float square=(p<pw?1.f:-1.f)+blep(p,d)-blep(wrap(p-pw),d)+(1-2*pw);
        const float second=std::min(d*v.octave*(1+v.drift*(.55f+v.c.motion)),.47f);
        const float b=advance(v.aux,second);
        float body=0;
        switch(v.family){
            case 0:body=saw*.84f+.68f*(2*b-1-blep(b,second));break;
            case 1:body=square*.76f+.54f*sin1(b);break;
            case 2:body=.75f*saw+.52f*square+.6f*sin1(b);break;
            default:body=.66f*saw+.86f*sin1(p+.17f*sin1(b)*v.c.tone*anti(3*d));break;
        }
        const float source=body*anti(d)+noise*v.noiseLevel*(.24f+.76f*v.strike);
        // Topology-preserving state variable lowpass. Cutoff follows the
        // note and its transient, not the host block boundary.
        if((v.age&7u)==0){
            float cut=d*(1.12f+v.cutoff*(.12f+v.c.tone*v.c.tone*2.4f))
                *(1.f+v.strike*(.22f+v.colour*2.1f)+.45f*lfo);
            cut=clip(cut,65.f*invRate,.397f);
            v.g=std::tan(pi*cut);v.k=v.resonance;
        }
        const float h=source-v.z2;
        const float band=(v.z1+v.g*h)/(1+v.g*(v.g+v.k));
        const float lp=v.z2+v.g*band;
        v.z1=2*band-v.z1;v.z2=2*lp-v.z2;
        return .97f*soft((lp+v.tilt*.46f*band)*1.25f);
    }

    float modes(Voice& v,float d,float lfo,float noise,float& side) const noexcept {
        float y=0;
        const float brightness=.095f+.905f*v.c.tone;
        for(int j=0;j<8;++j){
            const float step=d*v.ratio[j]*(1.f+v.pan[j]*lfo*.017f);
            if(step>.475f)continue;
            const float ph=advance(v.phase[j],step);
            const float bias=j==0?1.f:brightness/(1.f+.15f*j*(1.f-brightness));
            const float sustain=v.shot ? 0.f : (.35f+.18f*lfo*v.pan[j]);
            const float amp=v.amplitude[j]*bias*anti(step)*(sustain+(1.f-sustain)*v.energy[j]);
            const float part=amp*sin1(ph);
            v.energy[j]*=1.f-std::min(.05f,v.decay[j]*invRate/v.c.duration);
            if(v.energy[j]<1.e-18f)v.energy[j]=0;
            y+=part;side+=part*v.pan[j];
        }
        side*=.56f;
        return soft(.92f*y+noise*v.strike*(.055f+.14f*brightness));
    }

    float fieldNode(const Node& a,const Voice& v,float d,float lfo) const noexcept {
        const float damp=anti(d*a.freq);
        const float b=sin1(v.low*(2.f*a.freq)+.1f*a.offset+.07f*lfo);
        const float c=sin1(v.low*(2.f*a.relation)+.15f*a.offset+.12f*b);
        return damp*b*a.strength+.48f*anti(d*a.relation)*c;
    }
    float fieldTone(Voice& v,float d,float lfo,float noise,float& side) const noexcept {
        const float speed=(.14f+v.c.motion*(v.shot?3.4f:1.9f))*(v.wild?1.6f:1.f);
        v.cursor+=invRate*v.cursorSpeed*speed*(v.shot?1.f+.19f/v.c.duration:1.f);
        if(v.cursor>=8)v.cursor-=8;
        const int idx=int(v.cursor);
        const float f=v.cursor-float(idx), w=f*f*(3.f-2.f*f);
        const float a=fieldNode(v.nodes[idx],v,d,lfo);
        const float b=fieldNode(v.nodes[(idx+1)&7],v,d,lfo);
        const float pm=(a+(b-a)*w)*v.field*(.035f+v.c.tone*.32f)*anti(4*d);
        const float mod=sin1(v.carrier+pm);
        const float grain=(1.f-w)*w*4.f;
        side=.43f*(a-b)*grain;
        return .68f*mod+.44f*(a+(b-a)*w)+noise*v.grain*(.5f*v.strike+.095f*grain);
    }

    void advanceChaos(Voice& v) const noexcept {
        v.walk+=v.orbitRate*invRate*(.22f+1.54f*v.c.motion);
        if(v.walk>=1.f){
            v.walk-=1.f;
            v.targetX=.987f*v.chaosRate*v.targetX*(1.f-v.targetX)+.013f*v.mutations.u();
            v.targetY=.88f*3.97f*v.targetY*(1.f-v.targetY)+.12f*v.targetX;
        }
        const float glide=std::min(1.f,invRate*(39.f+v.c.motion*300.f));
        v.orbitX+=glide*(v.targetX-v.orbitX);
        v.orbitY+=glide*(v.targetY-v.orbitY);
    }
    float beyond(Voice& v,float body,float d,float noise,float& side) const noexcept {
        // Non-integer sidebands, phase feedback and an independently drifting
        // waveshaper create a separate timbral space without losing the key.
        const float q=std::min(.453f,d*v.carrierRatio*(.42f+.83f*v.orbitY));
        advance(v.orbital,q);
        const float limit=anti(3.5f*d);
        const float satellite=sin1(v.orbital+limit*v.fb*.087f);
        const float entry=v.carrier+limit*satellite*v.warp*(.13f+.68f*v.orbitX);
        const float folded=sin1(entry+limit*v.fold*body*(.09f+.21f*v.c.tone));
        v.fb=folded;
        side+=satellite*.24f*v.orbitY+.19f*folded;
        const float gas=(noise*.095f*v.orbitX+body)*(.7f+v.sideband*satellite);
        return .87f*soft(gas)+(.34f+.48f*v.orbitY)*folded;
    }

    void beginRelease(Voice& v,float seconds) noexcept {
        if(v.releasing)return;
        v.releasing=true;v.releaseSpeed=invRate/seconds;
    }

    void add(Voice& v,int index,float* left,float* right,int n) noexcept {
        auto& ring=history[index];
        for(int i=0;i<n;++i){
            auto& c=v.c;
            c.tone+=(v.goal.tone-c.tone)*follow;
            c.motion+=(v.goal.motion-c.motion)*follow;
            c.space+=(v.goal.space-c.space)*follow;
            c.duration+=(v.goal.duration-c.duration)*follow;
            v.bend+=(bendGoal-v.bend)*follow;
            if((v.shot&&v.progress>=.99999996)||v.releaseGain<=0.f){ v.active=false;break; }
            v.attack=std::min(1.f,v.attack+v.attackInv);
            const float start=v.attack*(2.f-v.attack);
            const float u=unit(float(v.progress));
            const float tail=1.f-u;
            const float contour=tail/(1.f+v.shape*u*1.65f);
            float env=start*(v.shot?contour:v.sustain+(1.f-v.sustain)*contour);
            if(v.releasing){
                env*=v.releaseGain*v.releaseGain;
                v.releaseGain-=v.releaseSpeed;
            }
            v.level=env*v.gain;
            v.progress+=double(invRate)/c.duration;
            const float lfo=sin1(advance(v.texture,v.motionInc*(.37f+1.6f*c.motion)))*c.motion;
            const float vibrato=sin1(advance(v.vibrato,v.vibInc))*c.motion;
            float signal,side=0;
            if(v.freeSound){
                float shape=start;
                signal=phenomenon(v.fx,v.pitch*v.bend,u,v.shot,c,side,shape);
                v.level=shape*v.gain*(v.releasing?v.releaseGain*v.releaseGain:1.f);
            }else{
            if(v.wild)advanceChaos(v);
            const float erosion=v.wild ? (v.orbitX-.5f)*(.025f+.34f*c.motion) : 0.f;
            const float d=clip(v.pitch*v.bend*(1.f+v.sweep+.006f*vibrato+erosion),.12f*v.pitch,.441f);
            advance(v.carrier,d);advance(v.low,.5f*d);
            const float noise=v.noise.sym();
            float body=0.f;
            if(v.algorithm==0)body=subtract(v,d,lfo,noise);
            else if(v.algorithm==1)body=modes(v,d,lfo,noise,side);
            else body=fieldTone(v,d,lfo,noise,side);
            if(v.wild)body=beyond(v,body,d,noise,side);
            advance(v.root,std::min(.436f,v.pitch*v.bend));
            const float lowLift=unit((44.f-v.pitch*sr)/28.f);
            const float centre=sin1(v.root)+lowLift*.95f*sin1(v.root*4.f);
            const float anchor=(v.wild?.35f:.24f)+.46f*unit((d-.18f)*5.f);
            signal=.93f*body+anchor*centre;
            }
            v.veil+=(float(then)-v.veil)*follow;
            const bool strain=v.shade>=58&&v.shade<75;
            const float ghost=sin1(advance(v.ghostPhase,invRate*(strain?39.f+17.f*c.motion:.18f+2.4f*c.motion)));
            v.veilLP+=std::min(1.f,invRate*(3600.f+15500.f*c.tone))*(signal-v.veilLP);
            const float behind=.67f*v.veilLP+.33f*signal;
            signal+=v.veil*(behind*(.92f+ghost*(strain?.19f:.093f))-signal);
            side*=1.f-.18f*v.veil;
            // A per-voice DC blocker, then mono-compatible signed reflections.
            float x=signal-v.dcX+dc*v.dcY;v.dcX=signal;v.dcY=x;
            const int h=int(v.age&(ringSize-1));
            const float a=(v.age>=std::uint64_t(v.delayA))?ring[(h-v.delayA)&(ringSize-1)]:0.f;
            const float b=(v.age>=std::uint64_t(v.delayB))?ring[(h-v.delayB)&(ringSize-1)]:0.f;
            ring[h]=x;
            x+=v.veil*(.20f*b-.12f*a)*c.space;
            const float spread=(side+.33f*a-.27f*b+.13f*x*lfo)*c.space;
            const float vel=v.level*(1.f-.085f*c.space);
            const float l=(x+spread)*vel+v.tailL*v.fade;
            const float r=(x-spread)*vel+v.tailR*v.fade;
            if(!std::isfinite(l)||!std::isfinite(r)){v.active=false;break;}
            v.prevL=l;v.prevR=r;left[i]+=l;right[i]+=r;
            v.fade=std::max(0.f,v.fade-stealRate);
            v.strike=v.strike>1.e-18f?v.strike*v.strikeDecay:0.f;
            v.sweep=std::abs(v.sweep)>1.e-18f?v.sweep*v.sweepDecay:0.f;
            ++v.age;
        }
    }

public:
    Engine() noexcept {
        for(int i=0;i<tableSize;++i)sinus[i]=float(std::sin(6.283185307179586*double(i)/tableSize));
        sinus[tableSize]=sinus[0];prepare(48000);
    }
    void prepare(double sampleRate) noexcept {
        sr=float(std::clamp(std::isfinite(sampleRate)?sampleRate:48000.,8000.,768000.));
        invRate=1.f/sr;follow=1.f-std::exp(-invRate/.009f);
        dc=std::exp(-2.f*pi*9.f*invRate);stealRate=invRate/.003f;
        reset();
    }
    void reset() noexcept {
        for(auto& v:bank)v.active=false;
        bendGoal=1;
    }
    int activeVoices() const noexcept {
        int count=0;for(const auto& v:bank)count+=int(v.active);return count;
    }
    void noteOn(int midi,float velocity,const Patch& patch,bool audition=false) noexcept {
        midi=std::clamp(midi,0,127);
        velocity=unit(valid(velocity,0.f));
        if(velocity<=0){noteOff(midi);return;}
        Voice* pick=&bank[0];
        float best=std::numeric_limits<float>::max();
        for(auto& v:bank){
            if(!v.active){pick=&v;break;}
            const float weight=(v.releasing?0.f:v.shot?.38f:.8f)+v.level
                +(v.age<64?.6f:0.f)-.08f*unit(float(v.age)*invRate);
            if(weight<best){best=weight;pick=&v;}
        }
        initialise(*pick,patch,midi,velocity);pick->audition=audition;
    }
    void stopPreview() noexcept {
        for(auto& v:bank)if(v.active&&v.audition){v.releasing=true;v.releaseSpeed=std::max(v.releaseSpeed,invRate/.008f);}
    }
    void noteOff(int midi,bool audition=false) noexcept {
        for(auto& v:bank) if(v.active&&!v.shot&&v.key==midi&&v.audition==audition)
            beginRelease(v,.035f+.28f*v.c.duration);
    }
    void allNotesOff() noexcept {
        for(auto& v:bank)if(v.active){v.releasing=true;v.releaseSpeed=std::max(v.releaseSpeed,invRate/.024f);}
    }
    void pitchBend(float semitones) noexcept {
        bendGoal=bendRatio(clip(valid(semitones,0.f),-12.f,12.f));
    }
    void setThen(bool enabled) noexcept {then=enabled;}
    void controls(float tone,float motion,float space,float duration) noexcept {
        const auto value=clean(tone,motion,space,duration);
        for(auto& v:bank)if(v.active)v.goal=map(v,value);
    }
    void render(float* l,float* r,int n) noexcept {
        if(!l||!r||n<=0)return;
        while(n>0){
            const int count=std::min(n,128);
            float a[128]{},b[128]{};
            for(int i=0;i<voices;++i)if(bank[i].active)add(bank[i],i,a,b,count);
            for(int i=0;i<count;++i){
                if(l==r)l[i]+=limiter(.5f*(a[i]+b[i]));
                else { l[i]+=limiter(a[i]);r[i]+=limiter(b[i]); }
            }
            l+=count;r+=count;n-=count;
        }
    }
};
} // namespace chaos
