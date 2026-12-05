#define NOMINMAX
#include <windows.h>
#include <immintrin.h>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <cstring>
#include <random>
#include <vector>
#include <array>
// FIR half-band, 65 taps, Kaiser beta=8. Centre 0.5, odd taps scaled to sum 0.5.
constexpr float coeff[16]={
-5.41518339155e-05f, 1.71574204630e-04f, -4.02301130652e-04f, 8.06682477002e-04f,
-1.46190748809e-03f, 2.46401255964e-03f, -3.93139255700e-03f, 6.01220147761e-03f,
-8.90049506235e-03f, 1.28716036281e-02f, -1.83618318184e-02f, 2.61612126548e-02f,
-3.79438121754e-02f, 5.80768440754e-02f, -1.02668039258e-01f, 3.17159800247e-01f};
constexpr int B=128, N=16384, MAX=8;
struct Stage { float prev[32]{},even[32]{},odd[32]{}; };
struct Channel {Stage s[3];float z=0;};
struct Processor {
    Channel c[2];
    float tmpA[MAX*B],tmpB[MAX*B],e[MAX*B/2+32],o[MAX*B/2+32];
    // Eight neighbouring outputs, with x pointing to the first current sample.
    static __m256 phase(float* x){
        auto sum=_mm256_setzero_ps();
        for(int j=0;j<16;j++) {
            auto pair=_mm256_add_ps(_mm256_loadu_ps(x-j),_mm256_loadu_ps(x-31+j));
            sum=_mm256_add_ps(sum,_mm256_mul_ps(pair,_mm256_set1_ps(coeff[j])));
        }
        return sum;
    }
    void up(float* x,float* y,int n,Stage& s){
        std::memcpy(e,s.prev,128);std::memcpy(e+32,x,n*4);
        for(int i=0;i<n;i+=8){
            auto a=_mm256_loadu_ps(e+i+16);
            auto b=phase(e+32+i); b=_mm256_add_ps(b,b);
            auto lo=_mm256_unpacklo_ps(a,b), hi=_mm256_unpackhi_ps(a,b);
            _mm256_storeu_ps(y+2*i,_mm256_permute2f128_ps(lo,hi,0x20));
            _mm256_storeu_ps(y+2*i+8,_mm256_permute2f128_ps(lo,hi,0x31));
        }
        std::memcpy(s.prev,e+n,128);
    }
    void down(float* x,float* y,int n,Stage& s){
        std::memcpy(e,s.even,128);std::memcpy(o,s.odd,128);
        for(int i=0;i<n;i++){e[i+32]=x[2*i];o[i+32]=x[2*i+1];}
        for(int i=0;i<n;i+=8){
            auto a=_mm256_mul_ps(_mm256_set1_ps(.5f),_mm256_loadu_ps(e+i+16));
            _mm256_storeu_ps(y+i,_mm256_add_ps(a,phase(o+31+i)));
        }
        std::memcpy(s.even,e+n,128);std::memcpy(s.odd,o+n,128);
    }
    // Model 0 linear; 1 tanh; 2 rational clip; 3 implicit nonlinear RC with cubic conductance.
    void process(float* l,float* r,int factor,int model){
        const float a=3.14159265359f*6000.f/(48000.f*factor);
        for(int ch=0;ch<2;ch++){
            float* base=ch?r:l;
            float* x=base;float* y=tmpA; int n=B,depth=0;
            while(n<B*factor){
                up(x,y,n,c[ch].s[depth++]);n*=2;
                x=y; y=(y==tmpA?tmpB:tmpA);
            }
            if(model==1){
                for(int i=0;i<n;i++)x[i]=std::tanh(3.5f*x[i]);
            }else if(model==2){
                for(int i=0;i<n;i++){
                    const float v=std::clamp(3.5f*x[i],-3.f,3.f),t=v*v;
                    x[i]=v*(27.f+t)/(27.f+9.f*t);
                }
            }else if(model==3){
                float z=c[ch].z;
                for(int i=0;i<n;i++){
                    float b=z+a*3.5f*x[i],v=z;
                    for(int j=0;j<4;j++){
                        float t=v*v;
                        v-=(v*(1.f+a+a*t)-b)/(1.f+a+3.f*a*t);
                    }
                    z=2.f*v-z; x[i]=v;
                }
                c[ch].z=z;
            }
            while(depth){
                n/=2; if(depth==1)y=base;
                down(x,y,n,c[ch].s[--depth]);std::swap(x,y);
            }
        }
    }
};
long long ticks(){LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart;}
int main(){
    _mm_setcsr(_mm_getcsr()|0x8040);
    LARGE_INTEGER f;QueryPerformanceFrequency(&f);
    const int bins[]={769,3121,5443};
    float left[B],right[B];
    FILE* wav=nullptr; if(fopen_s(&wav,"render.f32","wb"))return 1;
    for(int m=0;m<=3;m++)for(int k:{1,2,4,8})for(int bin:bins){
        Processor dsp{};
        for(int start=-N;start<N;start+=B){
            for(int i=0;i<B;i++){
                int t=(start+i+N)%N;
                left[i]=float(.8*std::sin(6.283185307179586*bin*t/N));
                right[i]=start+i==0?1.f:0.f;
            }
            dsp.process(left,right,k,m);
            if(start>=0){
                fwrite(left,sizeof(float),B,wav);fwrite(right,sizeof(float),B,wav);
            }
        }
    }
    fclose(wav);
    std::mt19937 rng(1202);float in[64][2][B];
    for(auto& pair:in)for(auto& channel:pair)for(auto& s:channel)s=(int(rng()%16001)-8000)*.0001f;
    std::vector<std::pair<int,int>> jobs;
    for(int m:{1,2,3})for(int k:{1,2,4,8})jobs.emplace_back(m,k);
    const int obs=3000;
    printf("pass,model,factor,p50_us,p99_us,max_us,late48,checksum,instance_bytes,qpc_hz\n");
    for(int rep=1;rep<=3;rep++){
        std::shuffle(jobs.begin(),jobs.end(),rng);
        for(auto [m,k]:jobs){
            Processor dsp{};std::array<double,obs> d;double check=0; int late=0;
            for(int i=-256;i<obs;i++){
                auto& data=in[(i+256)%64];
                std::memcpy(left,data[0],4*B);std::memcpy(right,data[1],4*B);
                auto a=ticks();dsp.process(left,right,k,m);auto end=ticks();
                if(i<0)continue;
                d[i]=(end-a)*1e6/f.QuadPart;late+=d[i]>B*1e6/48000;
                check+=left[i%B]+right[B-1-i%B];
            }
            if(!std::isfinite(check))return 2;
            std::sort(d.begin(),d.end());
            printf("%d,%d,%d,%.4f,%.4f,%.4f,%d,%.9f,%zu,%lld\n",rep,m,k,d[obs/2-1],d[obs*99/100-1],d.back(),late,check,sizeof(Processor),f.QuadPart);
        }
    }
}
