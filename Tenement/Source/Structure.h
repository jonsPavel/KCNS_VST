#pragma once
#include "Core.h"

namespace home {
// A guide to the last continuous Listen pass. Only accessed on the UI thread.
struct Structure {
    static constexpr int limit=10, step=5, radius=9, minimum=10;
    struct Zone { int first=0,end=0,letter=0; };
    std::array<Zone,limit> zones{};
    int count=0,house=0;
    unsigned generation=0;
    using Shape=std::array<float,Desk+16>;
    static float distance(const Shape& a,const Shape& b){
        float d=0;
        for(size_t j=0;j<a.size();++j){float x=a[j]-b[j];d+=x*x;}
        return std::sqrt(.5f*d);
    }
    struct Input { const Capture* capture; int role; };
    static Structure analyse(const std::vector<Input>& sources,int group,unsigned epoch){
        int first=0,end=0;
        for(auto in:sources){
            auto& c=*in.capture;
            int n=c.count.load(std::memory_order_acquire);
            if(n<minimum*step||in.role<=Off||in.role>=Desk)return {};
            int start=c.frames[0].time;
            if(start<0||start>2147483647-N)return {};
            for(int i=1;i<n;++i)if(c.frames[i].time!=start+i)return {};
            first=std::max(first,start);
            end=end?std::min(end,start+n):start+n;
        }
        if(end-first<minimum*step)return {};
        int bins=(end-first)/step;
        std::vector<Shape> x(bins);
        for(auto in:sources){
            auto& frames=in.capture->frames;
            for(int i=0;i<bins*step;i++){
                auto& f=frames[first-frames[0].time+i];
                if(!(f.full>1.e-8f))continue;
                auto& v=x[i/step];
                v[in.role]+=f.full;
                for(int b=0;b<16;++b)v[Desk+b]+=f.bands[b];
            }
        }
        // Equal vote per 200 ms, independent of absolute gain. Off represents silence.
        for(auto& v:x){
            float r=0,s=0;
            for(int j=1;j<Desk;j++)r+=v[j];
            for(int j=Desk;j<Desk+16;j++)s+=v[j];
            if(!std::isfinite(r+s))return {};
            if(r==0){v[Off]=1;continue;}
            for(int j=1;j<Desk;j++)v[j]=std::sqrt(.55f*v[j]/r);
            for(int j=Desk;j<Desk+16;j++)v[j]=std::sqrt(.45f*v[j]/std::max(s,1.e-20f));
        }
        auto mean=[&](int a,int b){
            Shape out{};
            for(int i=a;i<b;++i)for(size_t j=0;j<out.size();++j)out[j]+=x[i][j];
            for(float& f:out)f/=float(b-a);
            return out;
        };
        std::vector<float> score(bins);
        for(int i=minimum;i<=bins-minimum;++i)
            score[i]=distance(mean(i-radius,i),mean(i,i+radius));
        std::vector<int> cuts{0,bins};
        while(cuts.size()<=limit){
            int k=int(std::max_element(score.begin(),score.end())-score.begin());
            if(score[k]<.32f)break;
            cuts.push_back(k);
            std::fill(score.begin()+k-minimum+1,score.begin()+k+minimum,0.f);
        }
        std::sort(cuts.begin(),cuts.end());
        Structure result;
        result.house=group;result.generation=epoch;
        std::array<Shape,limit> anchors{};
        int classes=0;
        for(size_t i=1;i<cuts.size();++i){
            int a=cuts[i-1],b=cuts[i];
            auto shape=mean(a,b);
            int id=-1;
            if(shape[Off]<.75f){
                float best=.22f;
                for(int j=0;j<classes;++j){
                    float d=distance(shape,anchors[j]);
                    if(d<best){id=j;best=d;}
                }
                if(id<0){id=classes++;anchors[id]=shape;}
            }
            result.zones[result.count++]={first+a*step,b==bins?end:first+b*step,id};
        }
        return result;
    }
};
}
