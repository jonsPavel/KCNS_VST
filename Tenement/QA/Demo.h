#pragma once
#include <fstream>
inline void demo(Clock& clk){
    constexpr int fs=48000,bs=128;
    int roles[]={Lead,Double,Double,Guitar,Kick,Drums,Bass,Synth,FX,FX};
    std::vector<std::unique_ptr<Node>> nodes;MidiBuffer midi;
    for(int role:roles){
        auto p=std::make_unique<Node>();p->setPlayHead(&clk);p->setRateAndBufferSizeDetails(fs,bs);
        p->prepareToPlay(fs,bs);p->set(RoleId,float(role));p->set(Group,17);nodes.push_back(std::move(p));
    }
    Node master;master.set(RoleId,Desk);master.set(Group,17);master.set(Power,95);
    master.set(Space,90);master.set(Motion,78);master.group(Node::Listen);
    std::ofstream output("compare.f32",std::ios::binary);
    for(int pass=0;pass<4;++pass){
        if(pass){
            master.set(Scene,pass==1?0.f:pass==2?3.f:4.f);
            int total=master.group(pass==1?Node::Build:Node::Send);
            if(total!=10)throw std::runtime_error("missing stems");
        }
        for(auto& node:nodes)node->reset();
        Random random(708);AudioBuffer<float> buf(2,bs);
        for(int start=0;start<fs*10;start+=bs){
            clk.t=start;float sum[bs][2]{};
            for(int j=0;j<10;++j){
                for(int i=0;i<bs;++i){
                    double t=double(start+i)/fs-(j==1?.021:j==2?.037:0.);
                    double x=0;
                    if(t>=0&&t<8){
                        int roots[]={33,29,36,31},mel[]={19,15,12,14};
                        double beat=std::fmod(t,2.),u=std::fmod(t,.5);
                        int m=roots[int(t/2)];
                        auto osc=[](double midi,double time){return std::sin(2764.601535*std::exp2((midi-69)/12)*time);};
                        double f=m+mel[int(beat*2)]+(j==1?.08:j==2?-.08:0);
                        double gate=(1-std::exp(-u*130))*std::min(1.,(.5-u)*30.);
                        if(j<3&&beat<1.5)x=(j?.072:.22)*gate*std::exp(-4*u)*(osc(f,u)+.32*osc(f+12,u)+.14*osc(f+24,u));
                        if(j==3)x=.13*gate*std::exp(-6*u)*(osc(m+24,u)+.6*osc(m+31,u)+.35*osc(m+40,u));
                        if(j==4&&int(beat*2)!=2)x=.49*std::sin(315*u+15*(1-std::exp(-39*u)))*std::exp(-15*u);
                        if(j==5)x=(random.nextFloat()-.5)*(.12*std::exp(-60*std::fmod(t,.25))+(int(beat*2)==2?.31*std::exp(-15*u):0.));
                        if(j==6)x=.38*gate*std::exp(-1.2*u)*(osc(m,u)+.26*osc(m+12,u));
                        if(j==7)x=.088*std::min(1.,(2-beat)*4)*(1-std::exp(-5*beat))*(osc(m+24,t)+osc(m+31,t)+osc(m+40,t));
                        if(j>=8&&beat>=1.5)x=.086*gate*std::exp(-6*u)*osc(m+(j==8?43:48),u);
                    }
                    buf.setSample(0,i,float(x));buf.setSample(1,i,float(x));
                }
                nodes[j]->processBlock(buf,midi);
                for(int i=0;i<bs;++i)for(int c=0;c<2;++c)sum[i][c]+=buf.getSample(c,i);
            }
            output.write(reinterpret_cast<char*>(sum),sizeof(sum));
        }
    }
    std::cout<<"PASS ten linked tracks, 4 scenes"<<std::endl;
}