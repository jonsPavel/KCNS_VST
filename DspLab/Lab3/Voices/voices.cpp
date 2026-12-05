#define NOMINMAX
#include <windows.h>
#include <immintrin.h>
#include <algorithm>
#include <random>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
constexpr int Max=128, Warm=128, N=2000, MaxFrames=128;
struct alignas(32) Patch {
    float phase[Max]{},step[Max]{},env[Max]{},attack[Max]{},filter[Max]{},z1[Max]{},z2[Max]{},left[Max]{},right[Max]{};
    explicit Patch(int voices){
        for(int i=0;i<voices;i++){
            phase[i]=float((i*67)%257)/257.f;
            step[i]=(55.f+float((i*137)%1249))/48000.f;
            attack[i]=0.0006f+float(i%7)*0.0002f;
            filter[i]=0.055f+float(i%11)*0.028f;
            float pan=0.1f+float((i*11+17)%43)/54.f;
            left[i]=sqrtf(1.f-pan)/voices; right[i]=sqrtf(pan)/voices;
        }
    }
};
struct Stereo {float l[MaxFrames],r[MaxFrames];};
__declspec(noinline) void scalar(Patch& s,int voices,int n,Stereo& o) {
    std::fill_n(o.l,n,0.f);std::fill_n(o.r,n,0.f);
    for(int j=0;j<voices;++j){
        auto p=s.phase[j],a=s.env[j],z=s.z1[j],y=s.z2[j];
        const auto d=s.step[j],c=s.filter[j],k=s.attack[j],l=s.left[j],r=s.right[j];
        for(int i=0;i<n;i++){
            p+=d;if(p>=1.f)p-=1.f;
            a+=(1.f-a)*k;
            const float x=(p+p-1.f)*a;
            z+=c*(x-z);y+=c*(z-y);
            o.l[i]+=y*l;o.r[i]+=y*r;
        }
        s.phase[j]=p;s.env[j]=a;s.z1[j]=z;s.z2[j]=y;
    }
}
inline float sum(__m256 x) {
    __m128 h=_mm_add_ps(_mm256_castps256_ps128(x),_mm256_extractf128_ps(x,1));
    h=_mm_add_ps(h,_mm_movehl_ps(h,h));
    return _mm_cvtss_f32(_mm_add_ss(h,_mm_shuffle_ps(h,h,_MM_SHUFFLE(1,1,1,1))));
}
__declspec(noinline) void packed(Patch& s,int voices,int n,Stereo& o){
    alignas(32) __m256 L[MaxFrames], R[MaxFrames];
    const auto one=_mm256_set1_ps(1.f);
    for(int j=0;j<voices;j+=8){
        auto p=_mm256_load_ps(s.phase+j),a=_mm256_load_ps(s.env+j),z=_mm256_load_ps(s.z1+j),y=_mm256_load_ps(s.z2+j);
        const auto d=_mm256_load_ps(s.step+j),c=_mm256_load_ps(s.filter+j),k=_mm256_load_ps(s.attack+j);
        const auto l=_mm256_load_ps(s.left+j),r=_mm256_load_ps(s.right+j);
        for(int i=0;i<n;++i){
            p=_mm256_add_ps(p,d);
            p=_mm256_sub_ps(p,_mm256_and_ps(_mm256_cmp_ps(p,one,_CMP_GE_OQ),one));
            a=_mm256_add_ps(a,_mm256_mul_ps(_mm256_sub_ps(one,a),k));
            const auto x=_mm256_mul_ps(_mm256_sub_ps(_mm256_add_ps(p,p),one),a);
            z=_mm256_add_ps(z,_mm256_mul_ps(c,_mm256_sub_ps(x,z)));
            y=_mm256_add_ps(y,_mm256_mul_ps(c,_mm256_sub_ps(z,y)));
            auto yl=_mm256_mul_ps(y,l),yr=_mm256_mul_ps(y,r);
            L[i]=j?_mm256_add_ps(L[i],yl):yl;
            R[i]=j?_mm256_add_ps(R[i],yr):yr;
        }
        _mm256_store_ps(s.phase+j,p);_mm256_store_ps(s.env+j,a);
        _mm256_store_ps(s.z1+j,z);_mm256_store_ps(s.z2+j,y);
    }
    for(int i=0;i<n;i++){o.l[i]=sum(L[i]);o.r[i]=sum(R[i]);}
}
long long tick(){LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart;}
int main(){
    LARGE_INTEGER f;QueryPerformanceFrequency(&f);
    fprintf(stderr,"MSVC %d QPC %lld Hz patch %zu bytes, packed temporary %d bytes\n",_MSC_FULL_VER,f.QuadPart,sizeof(Patch),2*MaxFrames*32);
    std::mt19937 rng(42);
    using Pair=std::pair<int,int>;
    std::vector<Pair> jobs;
    for(int n:{64,128})for(int v:{1,2,3,4,5,6,7,8,9,12,16,32,64,128})jobs.emplace_back(n,v);
    puts("pass,frames,voices,mode,p50_us,p99_us,max_us,late48,max_abs,relative_rms");
    for(int pass=1;pass<=3;pass++){
        std::shuffle(jobs.begin(),jobs.end(),rng);
        for(auto [n,v]:jobs){
            std::vector<Stereo> audio[2]={std::vector<Stereo>(N),std::vector<Stereo>(N)};
            Patch states[2]={Patch(v),Patch(v)};
            std::vector<double> times[2]={std::vector<double>(N),std::vector<double>(N)};
            int late[2]={};
            int first=rng()%2;
            for(int k=0;k<2;k++){
                int m=k^first;
                auto proc=m?packed:scalar;
                Stereo block{};
                for(int i=0;i<Warm;i++)proc(states[m],v,n,block);
                for(int i=0;i<N;i++){
                    auto t=tick();
                    proc(states[m],v,n,block);
                    auto end=tick();
                    audio[m][i]=block;
                    times[m][i]=(end-t)*1.e6/f.QuadPart;
                    late[m]+=times[m][i]>n*1.e6/48000;
                }
                std::sort(times[m].begin(),times[m].end());
            }
            double signal=0,noise=0,peak=0;
            for(int i=0;i<N;i++)for(int c=0;c<2;c++)for(int t=0;t<n;t++){
                auto a=c?audio[0][i].r[t]:audio[0][i].l[t];
                auto b=c?audio[1][i].r[t]:audio[1][i].l[t];
                double err=double(a)-b;
                peak=std::max(peak,std::abs(err));noise+=err*err;signal+=double(a)*a;
            }
            if(!(signal>0 && peak<1e-6 && sqrt(noise/signal)<1e-6))return 2;
            for(int m=0;m<2;m++)printf("%d,%d,%d,%s,%.4f,%.4f,%.4f,%d,%.9g,%.9g\n",pass,n,v,m?"avx2":"scalar",times[m][N/2-1],times[m][N*99/100-1],times[m].back(),late[m],peak,sqrt(noise/signal));
            fflush(stdout);
        }
    }
}
