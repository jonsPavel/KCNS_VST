#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <fstream>
extern "C" void cpp_process(unsigned,float*,float*,unsigned,float*);
extern "C" void rust_process(unsigned,float*,float*,unsigned,float*);
using namespace juce;
struct Lab final : AudioProcessor {
    AudioParameterChoice* mode;
    float eq[16]{},fir[128]{},delay[32769]{};
    struct Row { int mode,n; int64 dt; };
    std::array<Row,32768> rows{};
    int used=0;
    String logdir=SystemStats::getEnvironmentVariable("AIVST_TEST_LOG","");
    bool measure=logdir.isNotEmpty();
    Lab():AudioProcessor(BusesProperties().withInput("Input", AudioChannelSet::stereo(),true).withOutput("Output",AudioChannelSet::stereo(),true)){
        addParameter(mode=new AudioParameterChoice(ParameterID("mode",1),"Implementation",StringArray{"Cpp","Rust","Hybrid"},0));
    }
    ~Lab() override {
        if(!used||!measure)return;
        auto f=File(logdir).getChildFile(Uuid().toString()+".csv");
        std::ofstream out(f.getFullPathName().toStdString());
        out<<"mode,frames,ticks,hz\n";
        auto hz=Time::getHighResolutionTicksPerSecond();
        for(int i=0;i<used;i++)out<<rows[i].mode<<','<<rows[i].n<<','<<rows[i].dt<<','<<hz<<'\n';
    }
    const String getName() const override {return "AiLab";}
    bool isBusesLayoutSupported(const BusesLayout& x) const override {
        return x.getMainInputChannelSet()==AudioChannelSet::stereo() && x.getMainOutputChannelSet()==x.getMainInputChannelSet();
    }
    void reset() override {
        std::fill_n(eq,16,0.f);std::fill_n(fir,128,0.f);std::fill_n(delay,32769,0.f);
    }
    void prepareToPlay(double,int) override {reset();setLatencySamples(32);}
    void releaseResources() override {}
    void processBlock(AudioBuffer<float>& b,MidiBuffer&) override {
        ScopedNoDenormals no;
        int n=b.getNumSamples(),m=mode->getIndex();
        if(n==0||b.getNumChannels()<2)return;
        auto l=b.getWritePointer(0),r=b.getWritePointer(1);
        auto f=m==1?rust_process:cpp_process;
        auto g=m==0?cpp_process:rust_process;
        auto start=measure?Time::getHighResolutionTicks():0;
        f(1,l,r,n,nullptr); f(2,l,r,n,eq);g(3,l,r,n,nullptr);g(8,l,r,n,fir);f(5,l,r,n,delay);
        if(measure&&used<(int)rows.size())rows[used++]={m,n,Time::getHighResolutionTicks()-start};
    }
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    double getTailLengthSeconds()const override{return 10;}
    bool hasEditor() const override{return true;}
    AudioProcessorEditor* createEditor()override{return new GenericAudioProcessorEditor(*this);}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return "Test";}
    void changeProgramName(int,const String&)override{}
    void getStateInformation(MemoryBlock& b)override{MemoryOutputStream(b,false).writeInt(mode->getIndex());}
    void setStateInformation(const void* ptr,int size)override{
        if(size>=4)*mode=jlimit(0,2,MemoryInputStream(ptr,(size_t)size,false).readInt());
    }
};
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Lab();}
