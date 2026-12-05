#define NOMINMAX
#include <windows.h>
#define FFTW_DLL
#include "fftw3.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <immintrin.h>
#include <random>
#include <stdexcept>
#include <vector>
using V=std::vector<float>;
long long tick(){LARGE_INTEGER t;QueryPerformanceCounter(&t);return t.QuadPart;}
struct Direct {
    int b,k;
    V h,x;
    Direct(int b,const V& ir):b(b),k(int(ir.size())),h(ir.rbegin(),ir.rend()),x(k-1+b){}
    size_t bytes()const{return 4*(h.size()+x.size());}
    void reset(){std::fill(x.begin(),x.end(),0.f);}
    __declspec(noinline) void run(const float* in,float* out) {
        std::memcpy(x.data()+k-1,in,b*4);
        for(int i=0;i<b;i+=32){
            auto a=_mm256_setzero_ps(),c=a,d=a,e=a;
            const float* p=x.data()+i;
            for(int j=0;j<k;++j){
                auto v=_mm256_set1_ps(h[j]);
                a=_mm256_fmadd_ps(v,_mm256_loadu_ps(p+j),a);
                c=_mm256_fmadd_ps(v,_mm256_loadu_ps(p+j+8),c);
                d=_mm256_fmadd_ps(v,_mm256_loadu_ps(p+j+16),d);
                e=_mm256_fmadd_ps(v,_mm256_loadu_ps(p+j+24),e);
            }
            _mm256_storeu_ps(out+i,a);_mm256_storeu_ps(out+i+8,c);
            _mm256_storeu_ps(out+i+16,d);_mm256_storeu_ps(out+i+24,e);
        }
        std::memmove(x.data(),x.data()+b,(k-1)*4);
    }
};
struct FFT {
    int b,p,stride,pos=0;
    V input,output,spectrum,history,ir;
    fftwf_plan forward,inverse;
    FFT(int b,const V& taps):b(b),p((int(taps.size())+b-1)/b),stride(2*b+8),
        input(2*b),output(2*b),spectrum(stride),history(p*stride),ir(p*stride){
        auto z=reinterpret_cast<fftwf_complex*>(spectrum.data());
        forward=fftwf_plan_dft_r2c_1d(2*b,input.data(),z,FFTW_MEASURE);
        inverse=fftwf_plan_dft_c2r_1d(2*b,z,output.data(),FFTW_MEASURE);
        if(!forward||!inverse)throw std::runtime_error("FFT plan");
        for(int j=0;j<p;++j){
            std::fill(input.begin(),input.end(),0.f);
            for(int t=0;t<b && j*b+t<int(taps.size());++t)input[t]=taps[j*b+t]/(2*b);
            fftwf_execute(forward);
            std::copy_n(spectrum.data(),2*b+2,ir.data()+j*stride);
        }
        reset();
    }
    ~FFT(){fftwf_destroy_plan(forward);fftwf_destroy_plan(inverse);}
    size_t bytes()const{return 4*(input.size()+output.size()+spectrum.size()+history.size()+ir.size());}
    void reset(){pos=0;std::fill(input.begin(),input.end(),0.f);std::fill(history.begin(),history.end(),0.f);}
    __declspec(noinline) void run(const float* in,float* out) {
        std::memcpy(input.data(),input.data()+b,b*4);
        std::memcpy(input.data()+b,in,b*4);
        fftwf_execute(forward);
        std::memcpy(history.data()+pos*stride,spectrum.data(),(2*b+2)*4);
        std::fill(spectrum.begin(),spectrum.end(),0.f);
        int idx=pos;
        for(int j=0;j<p;++j){
            const float* x=history.data()+idx*stride;
            const float* h=ir.data()+j*stride;
            for(int i=0;i<stride;i+=8){
                auto a=_mm256_loadu_ps(x+i),v=_mm256_loadu_ps(h+i);
                auto cross=_mm256_mul_ps(_mm256_movehdup_ps(a),_mm256_permute_ps(v,0xb1));
                auto prod=_mm256_fmaddsub_ps(_mm256_moveldup_ps(a),v,cross);
                _mm256_storeu_ps(spectrum.data()+i,_mm256_add_ps(prod,_mm256_loadu_ps(spectrum.data()+i)));
            }
            if(--idx<0)idx=p-1;
        }
        if(++pos==p)pos=0;
        fftwf_execute(inverse);
        std::memcpy(out,output.data()+b,b*4);
    }
};
void save(const char* name,const V& data){
    auto f=fopen(name,"wb");if(!f||fwrite(data.data(),sizeof(float),data.size(),f)!=data.size())throw std::runtime_error("write");fclose(f);
}
template<class T> void check(T& op,const V& src,const char* name){
    V y(src.size());op.reset();
    for(int i=0;i<int(src.size());i+=op.b)op.run(src.data()+i,y.data()+i);
    save(name,y);
}
template<class T> void measure(T& op,const V& src,int k,const char* name,int pass,double tickus){
    int b=op.b;
    constexpr int count=3000;
    std::vector<double> d(count);
    V y(b);
    double sum=0,s=0;
    op.reset();
    int warm=std::max(256,(k+b-1)/b);
    for(int i=-warm;i<count;++i){
        auto ptr=src.data()+((i+warm)*b)%65536;
        auto t=tick();op.run(ptr,y.data());auto dt=tick()-t;
        if(i>=0){d[i]=dt*tickus;sum+=d[i];s+=y[i%b];}
    }
    std::sort(d.begin(),d.end());
    std::array<double,129> batches{};
    for(int i=0;i<int(batches.size());++i){
        auto t=tick();
        for(int j=0;j<32;++j)op.run(src.data()+((32*i+j)*b)%65536,y.data());
        batches[i]=(tick()-t)*tickus/32;
        s+=y[i%b];
    }
    std::sort(batches.begin(),batches.end());
    printf("%d,%d,%s,%d,%d,%zu,%.4f,%.4f,%.4f,%.5f,%.7f,%.12g\n",b,k,name,pass,count,op.bytes(),d[1499],d[2969],d.back(),sum/count,batches[64],s);
    fflush(stdout);
}
int main(){
    _mm_setcsr(_mm_getcsr()|0x8040);
    LARGE_INTEGER freq;QueryPerformanceFrequency(&freq);
    fprintf(stderr,"MSVC=%d QPC=%lld FFTW=3.3.5 x64\n",_MSC_FULL_VER,freq.QuadPart);
    std::mt19937 rng(317);
    auto noise=[&](){return (int(rng()%20001)-10000)/10000.f;};
    V x(131072);
    for(int i=0;i<65536;i++)x[i]=.24f*std::sin(.057f*i)+.10f*std::sin(.81f*i)+.2f*noise();
    x[0]=1.f;
    save("input.f32",x);
    puts("frames,taps,algorithm,pass,count,buffer_bytes,p50_us,p99_us,max_us,mean_us,batch_us,checksum");
    for(int k:{64,80,96,112,128,256,512,1024,2048,4096,65536}){
        V h(k);double energy=0;
        for(int j=0;j<k;++j){h[j]=noise()*std::exp(-5.f*j/k);energy+=double(h[j])*h[j];}
        for(auto& v:h)v=float(.55*v/std::sqrt(energy));
        h[0]+=.5f;h[k/3]+=.12f;h.back()+=.025f;
        char file[80];sprintf(file,"h%d.f32",k);save(file,h);
        for(int b:{64,128}){
            Direct direct(b,h); FFT fft(b,h);
            sprintf(file,"fft_%d_%d.f32",b,k);check(fft,x,file);
            if(k<=4096){sprintf(file,"fir_%d_%d.f32",b,k);check(direct,x,file);}
            for(int pass=1;pass<=3;pass++){
                bool first=(rng()&1)!=0;
                auto a=[&](){measure(fft,x,k,"fft",pass,1e6/freq.QuadPart);};
                if(first)a();
                if(k<=4096)measure(direct,x,k,"fir",pass,1e6/freq.QuadPart);
                if(!first)a();
            }
        }
    }
}

