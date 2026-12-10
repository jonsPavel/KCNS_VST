#pragma once
#include <cmath>
#include <array>
#include <algorithm>
#include <atomic>
namespace home {
// Passive meter on the actual host bus, independent of inter-instance capture.
// 100 ms hops. Gated result covers at most 597 overlapping 400 ms blocks.
struct BusMeter {
    struct Biquad {
        double b0=1,b1=0,b2=0,a1=0,a2=0,x=0,y=0;
        double tick(double v){
            double out=b0*v+x;x=b1*v-a1*out+y;y=b2*v-a2*out;return out;
        }
    };
    Biquad shelf[2],hp[2];
    float ring[2][24]{},kernel[3][24]{};
    double bins[30]{},gate[597]{},power=0,mono=0,stereo=0;
    int at=0,filled=0,head=0,num=0,pos=0,n=0,hop=4800;
    double totalStereo=0,totalMono=0;
    float high=0;
    std::atomic<float> moment{-200},shortTerm{-200},integrated{-200},tp{-200},fold{-200};
    void reset(){
        for(auto& z:shelf)z.x=z.y=0;
        for(auto& z:hp)z.x=z.y=0;
        for(auto& a:ring)for(float& v:a)v=0;
        for(double& v:bins)v=0;
        at=filled=head=num=pos=n=0;totalMono=totalStereo=power=mono=stereo=high=0;
        moment=shortTerm=integrated=tp=fold=-200;
    }
    void prepare(double fs){
        constexpr double pi=3.141592653589793;
        fs=std::max(8000.,fs);hop=int(std::round(fs*.1));
        double k=std::tan(pi*1681.974450955533/fs),q=.7071752369554196;
        double h=std::pow(10.,3.999843853973347/20),b=std::pow(h,.4996667741545416);
        double d=1+k/q+k*k;
        shelf[0]=shelf[1]={(h+b*k/q+k*k)/d,2*(k*k-h)/d,(h-b*k/q+k*k)/d,2*(k*k-1)/d,(1-k/q+k*k)/d};
        k=std::tan(pi*38.13547087602444/fs);q=.5003270373238773;d=1+k/q+k*k;
        hp[0]=hp[1]={1,-2,1,2*(k*k-1)/d,(1-k/q+k*k)/d};
        for(int j=0;j<3;j++){
            double sum=0;
            for(int i=0;i<24;i++){
                double x=i-11-.25*(j+1);
                sum+=kernel[j][i]=float(std::sin(pi*x)/(pi*x)*(.42+.5*std::cos(pi*x/12)+.08*std::cos(pi*x/6)));
            }
            for(auto& v:kernel[j])v=float(v/sum);
        }
        reset();
    }
    static float lu(double e){return e>1.e-17?float(-.691+10*std::log10(e)):-200.f;}
    void push(float l,float r,bool two){
        for(int c=0;c<(two?2:1);++c){
            float a=c?r:l;
            double v=hp[c].tick(shelf[c].tick(a));power+=v*v;
            auto& row=ring[c];row[pos]=a;high=std::max(high,std::abs(a));
            float x=0,y=0,z=0;
            for(int i=0,t=pos;i<24;++i,t=t? t-1:23){
                x+=kernel[0][i]*row[t];y+=kernel[1][i]*row[t];z+=kernel[2][i]*row[t];
            }
            high=std::max({high,std::abs(x),std::abs(y),std::abs(z)});
        }
        if(++pos==24)pos=0;
        mono+=.25*(l+r)*(l+r);stereo+=.5*(l*l+r*r);
        if(++n!=hop)return;
        bins[at]=power/n;at=(at+1)%30;filled=std::min(30,filled+1);
        tp=high>0?20*std::log10(high):-200;
        fold=stereo>1.e-12?float(10*std::log10(std::max(1.e-10,mono/stereo))):-200.f;
        totalStereo+=stereo;totalMono+=mono;
        power=mono=stereo=0;n=0;
        if(filled<4)return;
        double e=0;for(int i=1;i<=4;++i)e+=.25*bins[(at+30-i)%30];
        moment=lu(e);
        if(filled==30){double s=0;for(auto a:bins)s+=a;shortTerm=lu(s/30);}
        gate[head]=e;head=(head+1)%597;num=std::min(597,num+1);
        constexpr double floorEnergy=1.172465304582298e-7;
        double sum=0;int count=0;
        for(int i=0;i<num;++i)if(gate[i]>floorEnergy){sum+=gate[i];++count;}
        double threshold=std::max(floorEnergy,.1*sum/std::max(1,count));
        sum=0;count=0;
        for(int i=0;i<num;++i)if(gate[i]>threshold){sum+=gate[i];++count;}
        integrated=lu(sum/std::max(1,count));
    }
};
}
