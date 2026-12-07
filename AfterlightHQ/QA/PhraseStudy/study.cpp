#include "PhraseMemory.h"
#include "../../Source/DSP/Cell.h"
#include "../../Source/DSP/Studio.h"
#include <cstdio>
#include <cstdlib>
#include <random>

constexpr double tau=6.283185307179586;
struct Window {
    const char* name;double start,stop;
    double gr=0.,classic=0.,current=0.,maximum=0.,minimum=100.;int count=0;
    void add(double t,double r,double c,double m){
        if(t<start||t>=stop)return;
        gr+=r;classic+=r-c;current+=r-m;maximum=std::max(maximum,r-m);minimum=std::min(minimum,r-m);++count;
    }
};
void check(bool ok,int code){if(!ok){std::printf("FAIL %d\n",code);std::exit(code);}}
void bounds(double y,double x){
    check(std::isfinite(y)&&y>=0.&&y<=x&&x-y<=4.+1.e-10&&x-y<=.65*x+1.e-10,2);
}
double run(int fs,bool dynamic,FILE* stream) {
    PhraseMemory contour;contour.prepare(fs);
    Phrasing classic;classic.prepare(fs);
    Cell cell;
    const int family=6;
    const auto* mem=calibration::memory+4*family;
    const double coeff=-std::expm1(-1./(fs*.0018));
    double rates[]={-std::expm1(-1./(fs*mem[0])),-std::expm1(-1./(fs*mem[1])),-std::expm1(-1./(fs*mem[2])),mem[3]};
    Window windows[]={
        {"click",.100,.110},{"click_silence",.180,.240},{"lead_onset",.400,.420},
        {"sustain",1.10,1.30},{"quiet_tail",1.44,1.60},{"noise_floor",1.80,2.00},
        {"repeat",2.20,2.22},{"bass_hold",2.9,3.2},{"silence",3.5,4.0}
    };
    for(int i=0;i<4*fs;i++){
        const double t=double(i)/fs;
        const double key=t<.1?0.:t<.110?.6*std::sin(tau*1900*t):t<.4?0.:
            t<1.30?.5*std::sin(tau*180*t):
            t<1.60?.04*std::sin(tau*180*t):
            t<2.0?.0001*std::sin(tau*970*t):
            t<2.20?0.:t<3.20?.4*std::sin(tau*35*t):0.;
        const double gr=dynamic?std::max(0.,cell.attenuate(key,coeff,family,.48,rates,.5,fs)):8.;
        const double c=classic.tick(key,gr,1.),m=contour.tick(key,gr);bounds(m,gr);
        for(auto& w:windows)w.add(t,gr,c,m);
    }
    for(auto& w:windows){
        check(w.count>0,3);
        w.gr/=w.count;w.classic/=w.count;w.current/=w.count;
        fprintf(stream,"%d,%d,%s,%.3f,%.3f,%.7f,%.7f,%.7f,%.7f,%.7f\n",fs,dynamic,w.name,w.start,w.stop,w.gr,w.classic,w.current,w.minimum,w.maximum);
        if(fs==48000)printf("dynamic %d %-15s gr %.4f old %.4f contour %.4f min %.4f max %.4f\n",dynamic,w.name,w.gr,w.classic,w.current,w.minimum,w.maximum);
    }
    if(!dynamic){
       check(windows[0].current>1.,4);check(windows[2].current>1.,5);check(windows[3].current<.02,6);
       check(windows[4].current>1.,7);check(windows[5].current<.02,8);
       check(windows[7].maximum<.1,9);check(windows[8].current<.001,10);
    }
    return windows[4].current;
}
int main(){
    FILE* out=nullptr;check(!fopen_s(&out,"phrases.csv","w"),11);
    std::fprintf(out,"sample_rate,dynamic_GR,section,start_s,stop_s,input_GR_dB,classic_restore_dB,contour_restore_dB,min_restore_dB,max_restore_dB\n");
    double minimum[2]{100,100},maximum[2]{0,0};
    std::mt19937 rng(1007);
    for(int fs:{44100,48000,88200,96000,176400,192000}){
        for(int d:{0,1}){
          double m=run(fs,d,out);
          maximum[d]=std::max(m,maximum[d]);minimum[d]=std::min(m,minimum[d]);
        }
        PhraseMemory pos,neg;
        pos.prepare(fs);neg.prepare(fs);
        for(int j=0;j<fs;++j){
            double x=double(int(rng()))/2147483648.;
            double r=j%137==0?0.:double(rng()%96001)/1000.;
            double a=pos.tick(x,r),b=neg.tick(-x,r);bounds(a,r);check(a==b,12);
        }
        pos.prepare(fs);check(pos.tick(0.,8.)==8.,13);
    }
    fclose(out);
    for(int d:{0,1}){
        printf("dynamic %d tail spread %.8f dB\n",d,maximum[d]-minimum[d]);
        check(maximum[d]-minimum[d]<.025,14);
    }
    puts("PASS 6 sample rates, 2 GR models, 9 windows, reset, sign, 0..96 dB bounds");
}
