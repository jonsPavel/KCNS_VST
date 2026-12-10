#include <juce_audio_processors/juce_audio_processors.h>
#include "../../Shared/Trace.h"
#include "Core.h"
#include "Modules.h"
#include "Blade.h"
#include "Whisper.h"
#include "Vocal.h"
#include "Pulse.h"
#include "Basement.h"
#include "Timbre.h"
#include "Meter.h"
#include "Optimizer.h"
#include "Forecast.h"
#include "Sections.h"
#include "TimelineState.h"
#include "Structure.h"
using namespace juce;
namespace home {
enum Index{RoleId,Group,Power,Limit,Scene,Then,Seed,Space,Motion,Key,Trim,Pan,Band,Cut,Language,
    EqOn,LoGain,MidGain,HiGain,CompOn,Thresh,Ratio,FieldOn,Spread,
    BladeOn,BladeKey,BladeLow,BladeMid,BladeHigh,DepthLow,DepthMid,DepthHigh,
    WhisperOn,WhisperThreshold,WhisperRange,WhisperGuard,WhisperLearn,
    PulseOn,PulseAttack,PulseBody,PulseTail,PulseLearn,
    BasementOn,SubDb,Translate,CenterBass,BasementLearn,Early,RoomGuard,RoomKey,YardLearn,QuickBass,RelayOn,Gate0,Gate1,Gate2,Gate3,Gate4,Gate5,
    RelDepth0,RelDepth1,RelDepth2,RelDepth3,RelDepth4,RelDepth5,RelRange0,RelRange1,RelRange2,RelRange3,RelRange4,RelRange5,RelAttack0,RelAttack1,RelAttack2,RelAttack3,RelAttack4,RelAttack5,RelRelease0,RelRelease1,RelRelease2,RelRelease3,RelRelease4,RelRelease5,VocalAuto,VocalMatch,EnsembleOn,PhrasesOn,PhraseLocal,Count};
struct Spec{const char* id;const char* name;float lo,hi,step,initial;};
static constexpr Spec spec[]={
{"role","Role",0,10,1,0},{"group","Room",0,32,1,0},{"power","Authority",0,100,.1f,0},
{"limit","Local limit",0,100,.1f,100},{"scene","Scene",0,5,1,0},{"then","Then",0,1,1,1},
{"seed","Seed",0,9999,1,708},{"space","Room depth",0,100,.1f,55},{"motion","Motion",0,100,.1f,32},
{"key","External duck",0,100,.1f,0},{"trim","Balance dB",-9,6,.01f,0},{"pan","Pan",-90,90,.1f,0},
{"band","Band",0,5,1,0},{"cut","Reduction",0,75,.1f,0},{"english","Display",0,1,1,1},
{"glass","Glass EQ",0,1,1,0},{"low","Glass low dB",-6,6,.05f,0},{"middle","Glass mid dB",-6,6,.05f,0},
{"high","Glass high dB",-6,6,.05f,0},{"breath","Breath compressor",0,1,1,0},
{"threshold","Breath threshold",-42,0,.1f,-18},{"ratio","Breath ratio",1,6,.05f,2},
{"field","Courtyard stereo",0,1,1,0},{"spread","Courtyard width",0,160,.1f,100},
{"blade","Blade enabled",0,1,1,0},{"blade_key","Blade external",0,1,1,0},
{"blade_lt","Blade low threshold",-60,0,.1f,-24},{"blade_mt","Blade mid threshold",-60,0,.1f,-26},
{"blade_ht","Blade high threshold",-60,0,.1f,-32},{"blade_lr","Blade low range",0,9,.1f,3},
{"blade_mr","Blade mid range",0,9,.1f,3},{"blade_hr","Blade high range",0,9,.1f,3},
{"whisper","Whisper enabled",0,1,1,0},{"whisper_t","Whisper threshold",-60,-6,.1f,-32},
{"whisper_r","Whisper range",0,12,.1f,5},{"whisper_g","Whisper guard",0,100,1,100},
{"whisper_learn","Whisper learn on build",0,1,1,0},
{"pulse","Pulse enabled",0,1,1,0},{"pulse_attack","Pulse attack",-9,6,.1f,0},
{"pulse_body","Pulse body",-9,6,.1f,0},{"pulse_tail","Pulse tail",-12,6,.1f,0},
{"pulse_learn","Pulse learn on build",0,1,1,0},
{"basement","Basement enabled",0,1,1,0},{"sub_db","Basement sub dB",-6,3,.1f,0},
{"translate","Basement harmonics",0,100,.1f,0},{"center_bass","Basement centre",0,100,.1f,0},
{"basement_learn","Basement learn on build",0,1,1,0},
{"early","Courtyard reflections",0,100,.1f,0},{"room_guard","Courtyard guard dB",0,12,.1f,0},
{"room_key","Courtyard external key",0,1,1,0},{"yard_learn","Courtyard learn on build",0,1,1,0},
{"short_notes","Basement short notes",0,1,1,0},
{"relay","Relay enabled",0,1,1,1},
{"relay0","Relay sub",0,1,1,1},{"relay1","Relay bass",0,1,1,1},
{"relay2","Relay body",0,1,1,1},{"relay3","Relay mids",0,1,1,1},
{"relay4","Relay presence",0,1,1,1},{"relay5","Relay air",0,1,1,1},
{"relay_depth0","Relay 1 Depth",0,150,1,100},
{"relay_depth1","Relay 2 Depth",0,150,1,100},
{"relay_depth2","Relay 3 Depth",0,150,1,100},
{"relay_depth3","Relay 4 Depth",0,150,1,100},
{"relay_depth4","Relay 5 Depth",0,150,1,100},
{"relay_depth5","Relay 6 Depth",0,150,1,100},
{"relay_range0","Relay 1 Range",0,12.1f,.1f,12.1f},
{"relay_range1","Relay 2 Range",0,12.1f,.1f,12.1f},
{"relay_range2","Relay 3 Range",0,12.1f,.1f,12.1f},
{"relay_range3","Relay 4 Range",0,12.1f,.1f,12.1f},
{"relay_range4","Relay 5 Range",0,12.1f,.1f,12.1f},
{"relay_range5","Relay 6 Range",0,12.1f,.1f,12.1f},
{"relay_attack0","Relay 1 Attack",1,100,1,9},
{"relay_attack1","Relay 2 Attack",1,100,1,9},
{"relay_attack2","Relay 3 Attack",1,100,1,9},
{"relay_attack3","Relay 4 Attack",1,100,1,9},
{"relay_attack4","Relay 5 Attack",1,100,1,9},
{"relay_attack5","Relay 6 Attack",1,100,1,9},
{"relay_release0","Relay 1 Release",1,500,1,9},
{"relay_release1","Relay 2 Release",1,500,1,9},
{"relay_release2","Relay 3 Release",1,500,1,9},
{"relay_release3","Relay 4 Release",1,500,1,9},
{"relay_release4","Relay 5 Release",1,500,1,9},
{"relay_release5","Relay 6 Release",1,500,1,9},
{"vocal_auto","Vocal trial on Listen",0,1,1,0},
{"vocal_match","Breath makeup dB",0,1.5f,.01f,0},
{"ensemble","Ensemble on Build",0,1,1,0},
{"phrases","Phrases on Build",0,1,1,0},
{"phrase_local","Track phrase return",0,1,1,1}};
static_assert(std::size(spec)==Count);
using State=AudioProcessorValueTreeState;
static State::ParameterLayout layout(){
    State::ParameterLayout l;
    for(auto& s:spec)l.add(std::make_unique<AudioParameterFloat>(ParameterID{s.id,1},s.name,NormalisableRange<float>(s.lo,s.hi,s.step),s.initial));
    return l;
}
struct Node;
struct Registry {CriticalSection lock;std::vector<Node*> nodes;};
static Registry& registry(){static Registry r;return r;}
struct Node:AudioProcessor {
    State state{*this,nullptr,"Tenement",layout()};
    std::atomic<float>* params[Count]{};
    Engine engine;
    Modules modules;
    Blade blade;
    Whisper whisper;
    vocal::Probe vocalProbe;
    std::atomic<bool> earlyWhisper{false};
    vocal::Match vocalGain;
    std::atomic<int> trialPass{0},trialRole{Off},lastVocal{-1};
    std::atomic<float> trialContrast{0},trialFocus{0};
    Pulse pulse;
    Basement basement;
    std::atomic<bool> smallSpeaker{false};
    std::array<std::atomic<float>,11> bassReadout{};
    std::array<std::atomic<uint32_t>,240> pulseTrace{};
    std::atomic<unsigned> pulseEnd{0};
    std::atomic<int> pulseHits{-1};
    int pulseCount=0;
    float beforeMax=0,afterMax=0;
    PulseConfig pulseConfig()const{return {bool(num(PulseOn)),get(PulseAttack),get(PulseBody),get(PulseTail)};}
    void resetPulse(){
        smallSpeaker=false;basement.clear();
        for(auto& v:bassReadout)v=0;
        pulse.reset();beforeMax=afterMax=0;pulseCount=0;pulseEnd=0;
        for(auto& v:pulseTrace)v=0;
    }
    std::atomic<bool> monitorRemoved{false};
    std::array<std::atomic<float>,240> reductionHistory{};
    std::atomic<unsigned> historyEnd{0};
    int historyCount=0,historyHop=480;
    float historyPeak=0;
    std::array<std::atomic<float>,3> attenuation{};
    BusMeter bus;
    BusCapture busCapture;
    RangeCapture rangeCapture;
    bool wasMetering=false;
    std::atomic<float> roomDrop{0};
    std::atomic<float> reduction{0},detector{-120},correlation{0},rate{48000};
    std::array<std::atomic<float>,16> spectrum{};
    std::atomic<float> riskIn{-1},riskOut{-1};
    std::array<std::atomic<uint32_t>,256> scope{};
    unsigned scopeIndex=0;
    Capture capture;
    Capture rendered;
    // Only the command thread publishes/reads the detail view. State reload
    // can invalidate a snapshot from a host thread without touching its data.
    Timbre timbre;
    std::atomic<bool> timbreReady{false};
    Basement::Filter auditHP[4];
    float highPower(float l,float r,int offset){
        float a=auditHP[offset].run(l),b=auditHP[offset+1].run(r);
        return .5f*(a*a+b*b);
    }
    std::atomic<bool> audit{false};
    std::atomic<float> measuredIn{-1},measuredOut{-1};
    float postFilters[2][5]{};
    std::array<std::atomic<int64_t>,N> timeline{};
    std::array<std::atomic<uint64_t>,N> voiceLane{};
    std::array<std::atomic<uint64_t>,N> phraseLane{};
    std::array<RelaySlot,N> relayLane{};
    std::atomic<float> phraseMeter{0};
    std::atomic<float> relayMeter[B]{};
    std::atomic<int> relayDriver[B]{};
    std::atomic<bool> hearRelay{false},relayLive{false};
    float relayMix=0;
    std::array<RelayControl,B> relayCache{};
    std::atomic<bool> timed{false};
    std::atomic<float> meter{0},post{0};
    std::atomic<bool> keyConnected{false};
    int64_t clock=0;
    MemoryBlock previous;
    Review review;
    Structure form;
    bool hasForm()const{
        return form.count && num(RoleId)==Desk && form.house==num(Group) && form.generation==stateGeneration.load();
    }
    Sections sections;
    std::atomic<int> auditDesk{0},auditionOwner{0}, auditionStart{0}, auditionEnd{0}, auditionHouse{0};
    std::atomic<float> auditionCut{0};
    std::atomic<bool> heardTrial{false},automationChanged{false};
    std::atomic<uint64_t> checkSettings{0};
    std::atomic<unsigned> stateGeneration{0};
    uint64_t signature()const{
        uint64_t h=1469598103934665603ULL;
        for(int j=0;j<Count;j++)if(j!=Language){
            auto x=get(j);uint32_t bits=0;std::memcpy(&bits,&x,sizeof(bits));
            h=(h^bits)*1099511628211ULL;
        }
        return h^stateGeneration.load()^(earlyWhisper.load()?0x100000000ULL:0ULL);
    }
    inline static std::atomic<int> next{0};
    int number=++next;
    Node():AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
        .withOutput("Output",AudioChannelSet::stereo(),true).withInput("Sidechain",AudioChannelSet::stereo(),false)){
        for(int i=0;i<Count;i++)params[i]=state.getRawParameterValue(spec[i].id);
        ScopedLock g(registry().lock);registry().nodes.push_back(this);
    }
    ~Node() override{ScopedLock g(registry().lock);stopTrial();std::erase(registry().nodes,this);}
    float get(int i)const{return params[i]->load(std::memory_order_relaxed);}
    int num(int i)const{return int(std::round(get(i)));}
    Rack rack()const{return {get(LoGain),get(MidGain),get(HiGain),get(Thresh),get(Ratio),get(Spread)*.01f,
        bool(num(EqOn)),bool(num(CompOn)),bool(num(FieldOn))};}
    void set(int i,float f){
        auto* p=state.getParameter(spec[i].id);
        p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(f));p->endChangeGesture();
    }
    const String getName()const override{return "Tenement";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 4.5;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return "Original";}
    void changeProgramName(int,const String&)override{}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    bool isBusesLayoutSupported(const BusesLayout& b)const override{
        auto m=b.getMainInputChannelSet(),k=b.getChannelSet(true,1);
        return m==b.getMainOutputChannelSet()&&(m==AudioChannelSet::mono()||m==AudioChannelSet::stereo())
        &&(k.isDisabled()||k==AudioChannelSet::mono()||k==AudioChannelSet::stereo());
    }
    void clearWhisper(){
        vocalGain={};hearRelay=false;relayMix=0;monitorRemoved=false;whisper.reset();historyPeak=0;historyCount=0;historyEnd=0;
        for(auto& v:reductionHistory)v=0;
    }
    void prepareToPlay(double fs,int)override{
        timbreReady=false;engine.prepare(fs);modules.prepare(fs);blade.prepare(fs);whisper.prepare(fs);
        pulse.prepare(fs);basement.prepare(fs);resetPulse();
        historyHop=std::max(1,int(std::round(.01*fs)));clearWhisper();
        capture.ear.prepare(fs);rendered.ear.prepare(fs);bus.prepare(fs);
        wasMetering=false;rate=float(fs);clock=0;
    }
    void reset()override{phraseMeter=0;engine.clear();modules.reset();blade.reset();clearWhisper();resetPulse();wasMetering=false;clock=0;}
    void releaseResources()override{}
    unsigned relayMask()const{
        unsigned mask=0;
        if(num(RelayOn))for(int k=0;k<B;k++)if(num(Gate0+k)&&get(RelDepth0+k)>0&&get(RelRange0+k)>0)mask|=1u<<k;
        return mask;
    }
    int64_t sectionCoverage(int t)const{
        return relayLane[t%N].load().coverage(timeline[t%N].load(),t,num(RoleId),num(Band),relayMask());
    }
    void processBlock(AudioBuffer<float>& buf,MidiBuffer&)override{
        ScopedNoDenormals nd;
        auto n=buf.getNumSamples();if(!n||!engine.len)return;
        bool have=false,running=false;
        auto expected=clock;
        if(auto* ph=getPlayHead())if(auto info=ph->getPosition())if(auto t=info->getTimeInSamples()){
            have=true;clock=*t;running=info->getIsPlaying();
        }
        timed.store(have);
        const bool collecting=capture.enabled.load();
        if(collecting)capture.begin();
        const int generation=capture.seen.load();
        const bool testing=collecting&&generation>0&&trialPass.load()==generation;
        if(testing&&vocalProbe.pass.load()!=generation)vocalProbe.begin(engine.sr,generation);
        const bool checking=audit.load();
        const bool measureRange=checking&&collecting&&running&&have;
        if(measureRange)rangeCapture.begin(generation,clock);
        if(checking&&running&&checkSettings.load()!=signature())automationChanged=true;
        if(checking && rendered.seen.load()!=rendered.request.load()){
            rendered.begin();
            for(auto& f:auditHP)f.set(engine.sr,150,true);
            for(auto& row:postFilters)for(auto& z:row)z=0;
        }
        if(collecting&&have&&!running){
            capture.finish();
            if(testing)vocalProbe.finish();
            if(checking)rendered.finish();
        }
        auto chain=rack();
        if(have&&clock!=expected)engine.yard.reset();
        auto pc=pulseConfig();
        if(have&&clock!=expected&&!basement.idle)basement.clear();
        bool allowSpeaker=!isNonRealtime()&&!checking&&!collecting;
        if(!allowSpeaker)basement.blend=0;
        if(have&&clock!=expected&&!pulse.idle)pulse.reset();
        BladeSettings bs;bs.on=num(BladeOn);bs.external=num(BladeKey);
        WhisperConfig ws{bool(num(WhisperOn)),get(WhisperThreshold),get(WhisperRange),.01f*get(WhisperGuard)};
        const bool deEssFirst=earlyWhisper.load()&&vocal::eligible(num(RoleId));
        const bool preview=monitorRemoved.load()&&!isNonRealtime()&&!checking&&!collecting;
        if(isNonRealtime()||checking||collecting)whisper.mix=0;
        for(int k=0;k<3;k++){bs.threshold[k]=get(BladeLow+k);bs.range[k]=get(DepthLow+k);}
        Settings s;s.role=num(RoleId);s.scene=num(Scene);s.seed=num(Seed);s.then=num(Then)!=0;
        bool metering=(s.role==Desk||s.role==Watch)&&(!have||running);
        const unsigned busToken=s.role==Desk&&have&&running?busCapture.request.load():0;
        const bool freshBus=busToken&&busCapture.begin(busToken,clock,int(std::round(engine.sr)),getMainBusNumOutputChannels());
        if(metering&&(freshBus||!wasMetering||clock!=expected)){
            if(busToken&&!freshBus)busCapture.broken=true;
            bus.reset();
        }
        wasMetering=metering;
        s.amount=(s.role>Off&&s.role<Desk)?std::min(get(Power),get(Limit))*.01f:0;
        BasementConfig bc{bool(num(BasementOn))&&s.role>Off&&s.role<Desk,
            std::pow(10.f,.05f*s.amount*get(SubDb))-1,.01f*get(Translate),.01f*get(CenterBass),bool(num(QuickBass))};
        bool audition=allowSpeaker&&smallSpeaker.load()&&bc.on&&s.amount>0;
        if(chain.field){
            s.early=.01f*get(Early);s.guard=1-std::pow(10.f,-.05f*get(RoomGuard));
            s.roomKey=bool(num(RoomKey));
        }
        s.trim=get(Trim);s.pan=.01f*get(Pan);s.band=num(Band);s.cut=get(Cut)*.01f;
        s.space=get(Space)*.01f;s.motion=get(Motion)*.01f;s.key=get(Key)*.008f;
        vocalGain.configure(s.amount,get(VocalMatch),chain.comp);
        const float baseCut=s.cut;
        s.enabledBands=relayMask();
        for(int k=0;k<B;k++){
            relayCache[k].set(engine.sr,get(RelDepth0+k),get(RelRange0+k),get(RelAttack0+k),get(RelRelease0+k));
        }
        s.controls=relayCache;
        const bool listenRelay=allowSpeaker&&hearRelay.load()&&s.amount>0;
        if(!allowSpeaker)relayMix=0;
        RelayFrame row;
        const bool previewCut=checking&&collecting&&have&&running&&!isNonRealtime()&&
            auditionOwner.load()!=0&&auditionHouse.load()==num(Group)&&!automationChanged.load();
        const int fromTick=previewCut?auditionStart.load():0,toTick=previewCut?auditionEnd.load():0;
        const int trialExtra=previewCut?int(auditionCut.load()):0;
        bool used=false;
        const float baseGain=std::pow(10.f,s.trim*s.amount*.05f);
        float gain=baseGain,phraseDb=0;int lastPhraseTick=-2;
        const bool followPhrase=s.trim<0&&s.amount>0&&phrase::eligible(s.role)&&num(PhraseLocal);
        bool stereo=getMainBusNumOutputChannels()==2;
        auto* l=buf.getWritePointer(0);auto* r=stereo?buf.getWritePointer(1):nullptr;
        auto aux=getBusBuffer(buf,true,1);
        int nk=aux.getNumChannels();keyConnected.store(nk>0);
        float in=0,out=0,curve=0;int old=-2;
        auto valid=[](float x){return std::isfinite(x)&&std::abs(x)<1000?x:0.f;};
        for(int i=0;i<n;++i,++clock){
            float a=valid(l[i]),b=r?valid(r[i]):a;
            in=std::max(in,std::max(std::abs(a),std::abs(b)));
            int sub=clock<0?-1:int(double(clock)*100./engine.sr);
            int tick=sub<0?-1:sub/4;
            if(testing&&running)vocalProbe.push(tick,a,b);
            if(sub!=old){
                old=sub;curve=0;s.voice={};s.splitYield=false;row={};
                s.cut=baseCut;
                if(followPhrase&&tick!=lastPhraseTick){
                    lastPhraseTick=tick;
                    float db=have&&tick>=0?phrase::read(phraseLane[tick%N].load(std::memory_order_relaxed),tick,s.role,s.trim):0;
                    phraseDb=db*s.amount;
                    gain=db>0?std::pow(10.f,(s.trim+db)*s.amount*.05f):baseGain;
                }
                if(have&&tick>=0){
                    auto z=timeline[tick%N].load(std::memory_order_relaxed);
                    row=relayLane[tick%N].load();
                    s.select(row,tick,sub%4);
                    if((row.header>>32)==uint64_t(tick)+1&&int((row.header>>28)&15)!=s.role)z=0;
                    if(s.splitYield||Sections::covered(z,tick)){
                        s.voice=Voice::decode(voiceLane[tick%N].load(std::memory_order_relaxed),tick,s.role,s.band);
                        curve=float((z>>(8*(sub%4)))&255)/255;
                        int extra=sections.extra(tick,s.role,s.band);
                        auto covered=row.coverage(z,tick,s.role,s.band,s.enabledBands);
                        if(previewCut&&tick>=fromTick&&tick<toTick&&sections.eligible(covered,tick)){
                            extra=trialExtra;used|=((covered>>(8*(sub%4)))&255)!=0;
                        }
                        s.cut=Sections::depth(baseCut,extra);
                    }
                }
            }
            float kl=nk?valid(aux.getSample(0,i)):0.f,kr=nk>1?valid(aux.getSample(1,i)):kl;
            float key=std::max(std::abs(kl),std::abs(kr));
            if(metering){
                bus.push(a,b,stereo);
                if(busToken)busCapture.observe(bus);
            }
            if(pc.on||!pulse.idle){
                float pl=a,pr=b;pulse.process(pl,pr,s.amount,pc);
                beforeMax=std::max({beforeMax,std::abs(a),std::abs(b)});
                afterMax=std::max({afterMax,std::abs(pl),std::abs(pr)});
                if(++pulseCount>=historyHop){
                    unsigned ix=pulseEnd.load(std::memory_order_relaxed);
                    auto encode=[](float x){return uint32_t(sat(.5f*x)*65535.f);};
                    pulseTrace[ix%240].store(encode(beforeMax)|(encode(afterMax)<<16),std::memory_order_relaxed);
                    pulseEnd.store(ix+1,std::memory_order_release);pulseCount=0;beforeMax=afterMax=0;
                }
            }
            const bool inspect=checking&&running&&collecting&&tick>=0&&rendered.count.load(std::memory_order_relaxed)<N;
            engine.process(a,b,key,s,curve,gain,capture,running&&collecting?tick:-1,sub&3,pulse.scale,
                           inspect?highPower(a,b,0):0.f);
            // Audition is blended after the rack so the compressor always
            // sees the same signal when the user holds Delta.
            float diffL=0,diffR=0;
            if(deEssFirst&&(ws.on||!whisper.idle)){
                diffL=a;diffR=b;
                whisper.process(a,b,s.amount,ws,preview,true);
                diffL-=a;diffR-=b;
            }
            modules.process(a,b,s.amount,chain);
            blade.process(a,b,kl,kr,nk>0,s.amount,bs);
            if(bc.on||!basement.idle)basement.process(a,b,s.amount,bc,audition);
            if(!deEssFirst&&(ws.on||!whisper.idle))whisper.process(a,b,s.amount,ws,preview);
            if(deEssFirst&&whisper.mix>0){
                a+=whisper.mix*(diffL-a);b+=whisper.mix*(diffR-b);
            }
            vocalGain.process(a,b,engine.pole);
            if(ws.on||historyCount){
                historyPeak=std::max(historyPeak,whisper.cut);
                if(++historyCount>=historyHop){
                    auto index=historyEnd.load(std::memory_order_relaxed);
                    reductionHistory[index%240].store(historyPeak,std::memory_order_relaxed);
                    historyEnd.store(index+1,std::memory_order_release);historyPeak=0;historyCount=0;
                }
            }
            relayMix+=engine.pole*((listenRelay?1.f:0.f)-relayMix);
            if(relayMix>1.e-6f){
                a+=relayMix*(engine.removedL-a);b+=relayMix*(engine.removedR-b);
            }
            if(inspect){
                auto bands=[&](float x,int channel){
                    Bands v;float prev=0;
                    for(int k=0;k<5;k++){
                        float& z=postFilters[channel][k];z+=engine.alpha[k]*(x-z);
                        v[k]=z-prev;prev=z;
                    }
                    v[5]=x-prev;return v;
                };
                float left=r?a:.5f*(a+b),right=r?b:left;
                auto u=bands(left,0),v=bands(right,1);
                rendered.record(tick,u,v,left,right,sub&3,highPower(left,right,2));
            }
            if((clock&15)==0){
                auto pack=[](float f){return uint32_t(32768+int(32767*std::clamp(f,-1.f,1.f)));};
                scope[scopeIndex++%256].store(pack(a)|(pack(b)<<16),std::memory_order_relaxed);
            }
            if(r){l[i]=a;r[i]=b;}else l[i]=.5f*(a+b);
            out=std::max(out,std::max(std::abs(a),std::abs(b)));
        }
        if(measureRange)rangeCapture.finish(generation,clock);
        if(busToken)busCapture.publish(busToken,clock,bus.high,bus.totalStereo+bus.stereo,bus.totalMono+bus.mono);
        phraseMeter.store(phraseDb,std::memory_order_relaxed);
        relayLive=s.splitYield;
        for(int k=0;k<B;k++){
            relayMeter[k]=engine.cut[k];
            relayDriver[k]=s.splitYield&&s.independent[k]>0&&(s.enabledBands&(1u<<k))?row.driver(k):Off;
        }
        if(used)heardTrial=true;
        meter.store(in);post.store(out);
        if(bc.on||!basement.idle){
            auto& z=basement;
            float values[]={z.f0,z.certainty,z.full,z.before,z.after,z.gate,z.harm[0],z.harm[1],z.harm[2],z.harm[3],z.harm[4]};
            for(int j=0;j<11;j++)bassReadout[j].store(values[j],std::memory_order_relaxed);
        }
        for(int k=0;k<3;k++)attenuation[k].store(blade.bands[k].cut,std::memory_order_relaxed);
        roomDrop.store(engine.yard.duck);
        reduction.store(modules.gr);detector.store(modules.detectorDb);correlation.store(modules.correlation);
    }
    void getStateInformation(MemoryBlock& dst)override{
        auto tree=state.copyState();
        auto saveLane=[&](Identifier id,const auto& lane,bool required){
            MemoryOutputStream stream;
            for(auto& cell:lane){
                auto v=cell.load();
                if(v)stream.writeInt64(int64_t(v));
            }
            if(!stream.getDataSize()&&!required)return;
            if(!stream.getDataSize())stream.writeInt64(0);
            tree.setProperty(id,stream.getMemoryBlock().toBase64Encoding(),nullptr);
        };
        saveLane("curve",timeline,true);
        saveLane("phrasesLane",phraseLane,false);
        saveLane("voiceLane",voiceLane,false);
        saveLane("sections",sections.entries,false);
        MemoryOutputStream independent;
        bool hasRelay=false;
        for(int i=0;i<N;i++){
            auto f=relayLane[i].load();
            if(!f.header)continue;
            hasRelay=true;
            independent.writeInt64(int64_t(f.header));
            for(int k=0;k<3;k++)independent.writeInt64(int64_t(f.word(k)));
        }
        if(hasRelay)tree.setProperty("relayData",independent.getMemoryBlock().toBase64Encoding(),nullptr);
        tree.setProperty("version",12,nullptr);
        if(earlyWhisper.load())tree.setProperty("earlyWhisper",1,nullptr);
        tree.setProperty("riskIn",riskIn.load(),nullptr);tree.setProperty("riskOut",riskOut.load(),nullptr);
        for(int i=0;i<16;++i)tree.setProperty(Identifier("ear"+String(i)),spectrum[i].load(),nullptr);
        if(auto xml=tree.createXml())copyXmlToBinary(*xml,dst);
    }
    void setStateInformation(const void* bytes,int size)override{
        if(auto xml=getXmlFromBinary(bytes,size))if(xml->hasTagName("Tenement")){
            auto tree=ValueTree::fromXml(*xml);
            int version=int(tree.getProperty("version",1));
            if(version<1||version>12)return;
            using Kind=timelineState::Kind;
            std::vector<uint64_t> curve(N),layers(N),local(N),phrases(N);
            auto loadLane=[&](Identifier id,std::vector<uint64_t>& out,Kind kind){
                MemoryBlock bytes;
                if(!bytes.fromBase64Encoding(tree[id].toString())||!timelineState::length(bytes.getSize(),version))return false;
                MemoryInputStream stream(bytes,false);
                for(int i=0;i<int(bytes.getSize()/8);i++)
                    if(!timelineState::insert(out,uint64_t(stream.readInt64()),version,i,kind))return false;
                return true;
            };
            if(!loadLane("curve",curve,Kind::Curve))return;
            if((version==9||(version>=11&&tree.hasProperty("voiceLane")))&&!loadLane("voiceLane",layers,Kind::Voice))return;
            if((version==8||(version>=9&&tree.hasProperty("sections")))&&!loadLane("sections",local,Kind::Section))return;
            if(version>=12&&tree.hasProperty("phrasesLane")&&!loadLane("phrasesLane",phrases,Kind::Phrase))return;
            std::vector<RelayFrame> saved(N);
            if(version==10||(version>=11&&tree.hasProperty("relayData"))){
                MemoryBlock blob;
                if(!blob.fromBase64Encoding(tree["relayData"].toString())||
                    !blob.getSize()||blob.getSize()>32*(version==10?LegacyFrames:N)||blob.getSize()%32)return;
                MemoryInputStream source(blob,false);
                for(size_t i=0;i<blob.getSize()/32;i++){
                    RelayFrame f;f.header=uint64_t(source.readInt64());
                    if(!f.header)return;
                    auto slot=((f.header>>32)-1)%N;
                    for(int k=0;k<3;k++)f.unpack(k,uint64_t(source.readInt64()));
                    if(!f.valid(int(slot))||saved[slot].header)return;
                    saved[slot]=f;
                }
            }
            earlyWhisper=int(tree.getProperty("earlyWhisper",0))==1;
            tree.removeProperty("earlyWhisper",nullptr);
            phraseMeter=0;
            tree.removeProperty("phrasesLane",nullptr);
            for(int i=0;i<N;i++)phraseLane[i]=phrases[i];
            tree.removeProperty("relayData",nullptr);
            for(int i=0;i<N;i++)relayLane[i].store(saved[i]);
            hearRelay=false;lastVocal=-1;trialPass=0;
            tree.removeProperty("voiceLane",nullptr);
            for(int i=0;i<N;i++)voiceLane[i]=layers[i];
            tree.removeProperty("sections",nullptr);
            for(int i=0;i<N;i++)sections.entries[i]=local[i];
            ++stateGeneration;auditionOwner=0;
            smallSpeaker=false;
            pulseHits=-1;
            monitorRemoved=false;
            for(int i=0;i<N;i++)timeline[i].store(int64_t(curve[i]));
            tree.removeProperty("curve",nullptr);
            riskIn=float(tree.getProperty("riskIn",-1.f));riskOut=float(tree.getProperty("riskOut",-1.f));
            for(int i=0;i<16;++i)spectrum[i]=float(tree.getProperty(Identifier("ear"+String(i)),0.f));
            timbreReady=false;measuredIn=-1;measuredOut=-1;
            for(int i=EqOn;i<Count;++i){
                if(tree.getChildWithProperty("id",spec[i].id).isValid())continue;
                ValueTree param("PARAM");
                param.setProperty("id",spec[i].id,nullptr);
                param.setProperty("value",spec[i].initial,nullptr);
                tree.appendChild(param,nullptr);
            }
            state.replaceState(tree);
        }
    }
    void apply(const Plan& p,const Stats& stats){
        if(num(BasementOn)&&num(BasementLearn)){
            auto z=Basement::learn(stats,p);
            if(z.valid){set(SubDb,z.subDb);set(Translate,z.colour);set(CenterBass,z.mono);}
        }
        pulseHits=-1;
        if(num(PulseOn)&&num(PulseLearn)){
            auto cfg=pulseConfig();
            int hits=Pulse::learn(stats,cfg);
            if(hits){set(PulseAttack,cfg.attack);set(PulseBody,cfg.body);set(PulseTail,cfg.tail);}
            pulseHits=hits;
        }
        const bool autoVoice=num(VocalAuto)&&vocal::eligible(stats.role)&&stats.amount>0;
        lastVocal=-1;
        if(autoVoice){
            int generation=capture.seen.load();
            if(trialPass.load()==generation&&trialRole.load()==stats.role){
                auto decision=vocalProbe.result(generation);
                int id=decision.id;
                if(id>=0){
                    auto c=vocal::breath(id);auto w=vocal::whisper(id);
                    if(c.comp){set(Thresh,c.threshold);set(Ratio,c.ratio);}
                    if(w.on){set(WhisperThreshold,w.threshold);set(WhisperRange,w.range);set(WhisperGuard,w.guard*100);}
                    set(CompOn,c.comp?1.f:0.f);set(WhisperOn,w.on?1.f:0.f);
                    bool moved=earlyWhisper.exchange(vocal::whisperFirst(id))!=vocal::whisperFirst(id);
                    set(VocalMatch,decision.makeup);
                    trialContrast=decision.contrast[id];trialFocus=decision.focus[id];
                    lastVocal=id;
                    if(moved)updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
                }
            }
        }else if(num(WhisperOn)&&num(WhisperLearn)&&stats.amount>0)
            set(WhisperThreshold,Whisper::learn(stats,get(WhisperThreshold)));
        if(num(YardLearn)&&stats.amount>0){
            int role=stats.role;
            float depth=role==Lead?12.f:role==Drums?9.f:role==Double?36.f:role==Guitar?27.f:
                        role==Synth?32.f:role==FX?43.f:0.f;
            float risk=sat(p.riskBefore*2.f);
            set(Early,depth*(1-.4f*risk));
            set(RoomGuard,depth>0&&role!=Lead?9.f*risk:0.f);
        }
        riskIn=p.riskBefore;riskOut=p.riskAfter;
        Auditory energy{};
        for(int k=0;k<stats.n;++k)for(int i=0;i<16;++i)energy[i]+=stats.f[k].bands[i];
        for(int i=0;i<16;++i)spectrum[i]=energy[i]/std::max(1,stats.n);
        for(int j=0;j<3;++j)set(LoGain+j,p.eq[j]);
        set(EqOn,1);set(Spread,p.width*100);set(FieldOn,1);
        set(Trim,p.trim);set(Pan,p.pan*100);set(Band,float(p.band));set(Cut,p.depth*100);
        sections.clear();++stateGeneration;
        for(auto& x:timeline)x.store(0);
        for(auto& x:voiceLane)x.store(0);
        phraseMeter=0;
        for(auto& x:phraseLane)x.store(0);
        for(int i=0;i<int(p.phrase.size());++i){
            int t=stats.f[i].time;
            phraseLane[t%N].store(phrase::encode(t,stats.role,p.phrase[i]));
        }
        for(auto& x:relayLane)x.store({});
        for(int i=0;i<p.count;++i){
            int slot=p.tick[i]%N;
            if(!p.relay.empty())relayLane[slot].store(p.relay[i]);
            if(!p.voice.empty())voiceLane[slot].store(p.voice[i]);
            timeline[slot].store(((int64_t(p.tick[i])+1)<<32)|p.fine[i]);
        }
    }
    bool clearLocal(){
        const ScopedLock lock(registry().lock);
        if(!sections.any()||audit.load()||capture.enabled.load())return false;
        // Preserve one coherent Compare point across the whole linked house.
        for(auto* n:registry().nodes)if(n==this||(num(Group)&&n->num(Group)==num(Group)
            &&n->num(RoleId)>Off&&n->num(RoleId)<Desk))n->getStateInformation(n->previous);
        sections.clear();++stateGeneration;timbreReady=false;measuredIn=-1;measuredOut=-1;
        updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
        return true;
    }
    enum Action{Listen,Build,Send,Undo,Variant,Check,Report,Try,Keep,Cancel,Series,Predict,Retry};
    // Called with the registry lock from the editor. A change on any
    // participating channel invalidates the whole comparison.
    Review::VocalMix::Result vocalMixSnapshot()const{
        const auto& v=review.vocals;
        if(!v.result.id||(review.phase!=Review::Offer&&review.phase!=Review::NoMove))return {};
        size_t i=0;
        for(auto* n:registry().nodes){
            if(n==this||n->num(Group)!=num(Group))continue;
            int role=n->num(RoleId);
            if(role==Desk)return {};
            if(role<=Off||role>=Desk)continue;
            if(i>=v.tracks.size())return {};
            const auto& t=v.tracks[i++];
            if(n->number!=t.id||n->signature()!=t.signature||int(std::round(n->rate.load()))!=t.rate)return {};
        }
        return i==v.tracks.size()?v.result:Review::VocalMix::Result{};
    }
    #include "ReviewActions.inc"
    int armPass(const std::vector<Node*>& peers,Action op){
        if(op==Check)busCapture.arm();
        for(auto p:peers){
            p->timbreReady=false;p->measuredIn=-1;p->measuredOut=-1;
            if(p->auditionOwner.load()!=number)p->auditionOwner=0;
            p->auditDesk=op==Check?number:0;
            p->heardTrial=false;p->automationChanged=false;p->checkSettings=p->signature();
            if(op==Check)p->rendered.arm();
            p->trialPass=0;
            if(op==Listen){
                p->lastVocal=-1;
                int role=p->num(RoleId);
                if(p->num(VocalAuto)&&vocal::eligible(role)&&p->get(Limit)>0){
                    p->vocalProbe.reserve();
                    p->trialRole=role;
                    p->trialPass=p->capture.request.load()+1;
                }
            }
            p->capture.arm();p->audit.store(op==Check);
        }
        return int(peers.size());
    }
    int startTrial(const std::vector<Node*>& peers){
        auto* node=peers[review.target];
        review.issue=Review::Issue::None;review.issueId=0;review.offset={};
        review.busVerdict=BusPass::Verdict::Unavailable;review.mixAfter={};
        review.finding={};review.trial=review.trialRaw=0;
        node->auditionStart=review.first;node->auditionEnd=review.end;
        node->auditionHouse=review.house;node->auditionCut=float(std::lround(10*(review.to-review.from)));
        node->auditionOwner=number;review.phase=Review::Playing;
        return armPass(peers,Check);
    }
    int group(Action op){
        const ScopedLock lock(registry().lock);
        if(op==Listen||op==Build)form={};
        if(op==Cancel){stopTrial();review={};return 0;}
        if(op!=Report&&op!=Try&&op!=Keep&&op!=Series&&op!=Predict&&op!=Retry){stopTrial();review={};}
        auto fail=[&](int code){
            if(review.phase==Review::Playing||op==Retry){
                stopTrial();
                using I=Review::Issue;
                review.mismatch(code==-6?I::Transport:code==-4?I::Capture:I::Setup);
            }
            return code;
        };
        if(num(Group)==0||num(RoleId)!=Desk)return fail(-1);
        std::vector<Node*> peers;
        for(auto* p:registry().nodes)if(p!=this&&p->num(Group)==num(Group)){
            if(p->num(RoleId)==Desk)return fail(-2);
            if(p->num(RoleId)>Off&&p->num(RoleId)<Desk)peers.push_back(p);
        }
        if(peers.empty())return fail(-3);
        if(op==Retry){
            if(!review.canRetry())return -5;
            if(!sameSetup(peers))return fail(-5);
            return startTrial(peers);
        }
        if(op==Report&&review.phase==Review::Playing&&!sameSetup(peers))return fail(-5);
        if(op==Try||op==Keep||op==Series||op==Predict){
            const bool extend=op==Series&&review.canExtend();
            if(!sameSetup(peers)||(op==Keep?review.phase!=Review::Better:!extend&&review.phase!=Review::Offer)){
                stopTrial();review.mismatch(Review::Issue::Setup);return -5;
            }
            auto* node=peers[review.target];
            if(op==Keep){
                for(auto* p:peers)p->getStateInformation(p->previous);
                int amount=int(std::lround(10*(review.to-review.from)));
                for(int t=review.first;t<review.end;t++){
                    auto z=node->sectionCoverage(t);
                    if(node->sections.eligible(z,t))
                        node->sections.entries[t%N]=Sections::encode(t,review.role,review.band,amount);
                }
                ++node->stateGeneration;review.phase=Review::Saved;
                node->updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true));
                for(auto* p:peers){p->timbreReady=false;p->measuredIn=-1;p->measuredOut=-1;}
                return 1;
            }
            if(op==Predict){
                auto& forecast=review.prediction;
                if(forecast.pick<0)return -7;
                forecast.active=true;review.to=forecast.rows[forecast.pick].depth;
            }
            if(extend){
                if(!review.extendForecast())return -7;
            }else if(op==Series)review.beginSeries();
            return startTrial(peers);
        }
        if(op==Listen||op==Check)return armPass(peers,op);
        std::vector<Stats> data(op==Build||op==Report?peers.size():0);
        int active=0;
        if(op==Build||op==Report){
            for(size_t i=0;i<peers.size();++i){
                auto p=peers[i];auto& c=p->capture;
                if(c.interrupted.load()&&c.request.load()==c.seen.load())return fail(-6);
                if(p->num(RoleId)==Kick)data[i].role=Kick; // Reserve priority even without a usable capture.
                if(!c.request.load()||c.seen.load()!=c.request.load()||c.count.load()<5||!p->timed.load())continue;
                data[i].read(c,p->num(RoleId));data[i].phraseEnabled=p->num(PhraseLocal)!=0;
                data[i].amount=op==Build?buildAmount(get(Power),p->get(Limit)):0.f;active+=data[i].n>0;
            }
            if(active<2)return fail(-4);
        }
        if(op==Report){
            std::vector<Stats> wet(data.size());
            for(size_t i=0;i<peers.size();++i){
                auto* p=peers[i];auto& c=p->rendered;
                if(!p->audit.load()||p->auditDesk.load()!=number||c.seen.load()!=c.request.load())return fail(-4);
                if(data[i].n)wet[i].read(c,p->num(RoleId));
                wet[i].amount=data[i].amount=0;
            }
            auto before=optimise(data),after=optimise(wet);
            for(size_t i=0;i<peers.size();++i){
                peers[i]->audit.store(false);peers[i]->auditDesk=0;
                peers[i]->capture.enabled.store(false);
                auto* node=peers[i];
                node->timbre=Timbre::compare(node->capture,node->rendered);
                node->timbreReady=node->timbre.active>0;
                if(!data[i].n||!wet[i].n)continue;
                peers[i]->measuredIn=before[i].riskBefore;
                peers[i]->measuredOut=after[i].riskBefore;
            }
            ratePass(peers,data,wet,after);
            stopTrial();
            if(review.recordTrial()){
                if(!sameSetup(peers)){review.mismatch(Review::Issue::Setup);return -5;}
                return startTrial(peers);
            }
            // The per-track meters describe only the most recent replay.
            // Never display them as measurements of a different winner.
            if(review.series.winner>=0&&review.series.winner!=review.series.current)
                for(auto* n:peers){n->timbreReady=false;n->measuredIn=-1;n->measuredOut=-1;}
            return active;
        }
        if(op==Variant)set(Seed,float((num(Seed)*73+41)%10000));
        auto plans=op==Build?optimise(data,num(EnsembleOn)!=0,num(PhrasesOn)!=0):std::vector<Plan>{};
        if(op==Build){
            std::vector<Structure::Input> inputs;
            for(size_t i=0;i<data.size();++i)if(data[i].n)
                inputs.push_back({&peers[i]->capture,data[i].role});
            form=Structure::analyse(inputs,num(Group),stateGeneration.load());
            // Preserve existing off-centre sources and place centred layers on
            // the lighter side. Keep the original optimiser for opt-out tracks.
            float bias=0;
            std::vector<size_t> movable;
            for(size_t i=0;i<data.size();++i){
                auto& a=data[i];if(!a.n)continue;
                float sum=0,weight=0;
                for(int j=0;j<a.n;j++){
                    float e=0;for(float b:a.f[j].e)e+=b;
                    sum+=e*a.f[j].balance;weight+=e;
                }
                float base=sum/std::max(weight,1.e-15f);
                auto& p=plans[i];
                if(peers[i]->num(YardLearn)&&a.amount>0){
                    if(std::abs(base)>.14f)p.pan=0;
                    else if(p.pan!=0)movable.push_back(i);
                    bias+=a.level*base;
                }else bias+=a.level*(base+p.pan*a.amount);
            }
            std::stable_sort(movable.begin(),movable.end(),[&](size_t i,size_t j){return data[i].level>data[j].level;});
            for(auto i:movable){
                auto& p=plans[i];
                p.pan=std::abs(p.pan)*(bias>0?-1.f:1.f);
                bias+=data[i].level*p.pan*data[i].amount;
            }
        }
        int changed=0;
        for(size_t i=0;i<peers.size();++i){
            auto p=peers[i];
            p->capture.enabled.store(false);
            p->timbreReady=false;p->measuredIn=-1;p->measuredOut=-1;p->audit.store(false);
            p->auditDesk=0;p->auditionOwner=0;
            if(op==Undo){
                if(!p->previous.isEmpty()){
                    MemoryBlock tmp;p->getStateInformation(tmp);
                    p->setStateInformation(p->previous.getData(),int(p->previous.getSize()));
                    p->previous.swapWith(tmp);++changed;
                }
                continue;
            }
            // Snapshot skipped peers too. Compare must never replay an older pass.
            p->getStateInformation(p->previous);
            if(op==Build&&(!data[i].n||data[i].amount<=0))continue;
            if(op==Build){
                p->apply(plans[i],data[i]);
            }
            for(int j:{Power,Scene,Then,Seed,Space,Motion})p->set(j,get(j));
            ++changed;
        }
        return changed;
    }
};
}
#include "Editor.h"
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new home::Node();}
