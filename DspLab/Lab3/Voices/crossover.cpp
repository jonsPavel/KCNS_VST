#define main voices_original_main
#include "voices.cpp"
#undef main
int main(){
    LARGE_INTEGER hz;QueryPerformanceFrequency(&hz);
    std::mt19937 rng(7);
    std::vector<std::pair<int,int>> tasks;
    for(int n:{64,128})for(int v:{1,2,3,4,8,9})tasks.emplace_back(n,v);
    puts("frames,voices,scalar_batch_median_us,avx2_batch_median_us,speedup,max_abs");
    std::shuffle(tasks.begin(),tasks.end(),rng);
    for(auto [n,v]:tasks){
        Patch s[2]={Patch(v),Patch(v)};
        Stereo buf[2]{};
        double med[2][101]{},peak=0;
        for(int rep=-1;rep<101;rep++){
            int first=rng()%2;
            for(int k=0;k<2;k++){
                int m=first^k;
                auto proc=m?packed:scalar;
                auto start=tick();
                for(int i=0;i<256;i++)proc(s[m],v,n,buf[m]);
                auto end=tick();
                if(rep>=0)med[m][rep]=(end-start)*1e6/hz.QuadPart/256;
            }
            for(int i=0;i<n;i++){
                peak=std::max(peak,std::abs(double(buf[0].l[i])-buf[1].l[i]));
                peak=std::max(peak,std::abs(double(buf[0].r[i])-buf[1].r[i]));
            }
        }
        for(auto& row:med)std::sort(row,row+101);
        if(peak>1e-6)return 2;
        printf("%d,%d,%.6f,%.6f,%.4f,%.8g\n",n,v,med[0][50],med[1][50],med[0][50]/med[1][50],peak);
    }
}
