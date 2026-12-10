// Use the processor's real band split. Match the burst to the same
// broadband background on each sample rate, including a mixed case.
{
    int failures=0;
    for(int sr:{44100,48000,96000})for(int hz:{25,50,60,80,100,200,1000,4000,-1}){
        Engine engine;engine.prepare(sr);
        auto a=signal(Double,.02f,0,32);
        collective::Lane lane;
        for(int t=0;t<a.n;t++){
            lane.index.push_back(t);
            auto& f=a.f[t];f.e={};
            for(int i=0;i<sr/25;i++){
                double phase=6.283185307179586*(t*(sr/25)+i)/sr;
                float x=.0006f*std::sin(700*phase);
                if(t>=12&&t<23){
                    if(hz<0)x+=.0006f*std::sin(25*phase)+.0006f*std::sin(1000*phase);
                    else x+=.00085f*std::sin(hz*phase);
                }
                auto split=engine.split(x,0);
                for(int k=0;k<B;k++)f.e[k]+=split[k]*split[k]/(sr/25);
            }
        }
        std::vector<unsigned char> held;
        collective::markQuietReplies(a,lane,.009f,held,a.n);
        bool detected=!held.empty()&&held[16];
        std::cout<<"sr="<<sr<<" burst="<<hz<<" quiet reply="<<detected<<std::endl;
        if(detected!=(hz<0||hz>=60))++failures;
    }
    assert(!failures);
    std::cout<<"PASS rumble, low voice tones and mixed bursts at three rates"<<std::endl;
}
