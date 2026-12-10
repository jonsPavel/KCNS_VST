#pragma once
// Inside home::collective. Build only. The timeline is sparse even in a
// continuous capture. A hole in project time must break every run.
// Keep long residuals from pulling the phrase reference down. Use the
// weakest frame in a sustained 160 ms window so a click cannot set it.
inline float phraseReference(const Stats& a,float rms){
    double sustained=0;
    for(int i=3;i<a.n;++i){
        if(a.f[i].time-a.f[i-3].time!=3)continue;
        double floor=balance::energy(a.f[i]);
        for(int k=1;k<=3&&floor>sustained;++k)
            floor=std::min(floor,balance::energy(a.f[i-k]));
        sustained=std::max(sustained,floor);
    }
    return std::max(rms,.4f*float(std::sqrt(sustained)));
}
// A short, low-level response bracketed by stable background can veto
// recovery. It cannot by itself establish a lead/instrument relationship.
inline void markQuietReplies(const Stats& a,const Lane& lane,float ref,
                             std::vector<unsigned char>& held,size_t size){
    constexpr int before=8,after=3,longest=50;
    const double ceiling=.018*ref*ref;
    if(a.n<before+4+after)return;
    std::array<double,before> history{};
    for(int i=0;i<before;i++)history[i]=balance::energy(a.f[i]);
    int next=before;
    for(int i=before;i+4+after<=a.n;++i){
        double e=balance::energy(a.f[i]);
        if(e>=ceiling||e<=0||a.f[i].time-a.f[i-before].time!=before)continue;
        // Refresh only the preceding eight frames, even after a long skip.
        for(int k=std::max(next,i-before);k<i;++k)history[k%before]=balance::energy(a.f[k]);
        next=i;
        double hi=0,lo=history[0],sum=0;
        for(double x:history){
            sum+=x;hi=std::max(hi,x);lo=std::min(lo,x);
        }
        double background=sum/before;
        if(lo<=0||hi>2*lo||e<1.413*background)continue;
        // Allow a soft onset and a varying syllable, but require a clear
        // crest relative to the background within the first four frames.
        double crest=0;
        int end=i;
        while(end<a.n&&end-i<=longest){
            double x=balance::energy(a.f[end]);
            if(x<1.413*background||x>=ceiling)break;
            if(end-i<4)crest=std::max(crest,x);
            ++end;
        }
        if(crest<2.512*background||end-i<4||end-i>longest||end+after>a.n||
           a.f[end+after-1].time-a.f[i].time!=end+after-1-i)continue;
        bool back=true;
        for(int k=end;k<end+after;++k)
            if(balance::energy(a.f[k])>1.42*background)back=false;
        if(!back)continue;
        // Compare increases above the local floor. A constant backing
        // tone should not disguise a new burst of sub-bass.
        double low=0,total=0;
        for(int b=0;b<B;b++){
            double base=0,burst=0;
            for(int k=i-before;k<i;k++)base+=a.f[k].e[b];
            for(int k=i;k<end;k++)burst+=a.f[k].e[b];
            double rise=std::max(0.,burst-base*(end-i)/before);
            if(b==0)low=rise;
            total+=rise;
        }
        if(low>=.875*total)continue;
        if(held.empty())held.resize(size);
        for(int k=i;k<end;++k)held[lane.index[k]]=1;
        i=end-1;
    }
}
inline void buildPhrases(const std::vector<Stats>& data,const std::vector<Lane>& lanes,
                         const std::vector<int>& times,
                         const std::vector<balance::Level>& levels,std::vector<Plan>& plans){
    // Keep this detector local to Phrases. Relay and review use the
    // unmodified activity in the shared observation.
    std::vector<unsigned char> held;
    std::vector<float> lead(times.size());
    for(size_t j=0;j<data.size();++j){
        const auto& a=data[j];
        if(a.role!=Lead||!valid(a))continue;
        float ref=phraseReference(a,levels[j].rms);
        markQuietReplies(a,lanes[j],ref,held,times.size());
        for(int i=0;i<a.n;++i){
            auto& strength=lead[lanes[j].index[i]];
            strength=std::max(strength,keyActivity(a.f[i],ref));
        }
    }
    std::vector<unsigned char> voice(times.size());
    bool open=false;
    for(size_t k=0;k<times.size();++k){
        if(k&&times[k]!=times[k-1]+1)open=false;
        open=lead[k]>=(open?.15f:.60f);
        voice[k]=open;
    }
    // A stray consonant should not reset an otherwise sustained solo.
    for(size_t i=0;i<times.size();){
        if(!voice[i]){++i;continue;}
        size_t first=i++;
        while(i<times.size()&&voice[i]&&times[i]==times[i-1]+1)++i;
        if(i-first<4)std::fill(voice.begin()+first,voice.begin()+i,0);
    }
    // A double can hold back the return, but cannot qualify a track
    // for Phrases. Require a continuous run on the same double.
    for(size_t j=0;j<data.size();++j){
        const auto& a=data[j];
        if(a.role!=Double||!valid(a))continue;
        float ref=phraseReference(a,levels[j].rms);
        markQuietReplies(a,lanes[j],ref,held,times.size());
        int run=0;
        for(int i=0;i<a.n;++i){
            if(i&&a.f[i].time!=a.f[i-1].time+1)run=0;
            if(keyActivity(a.f[i],ref)<(run?.15f:.60f)){run=0;continue;}
            if(++run<4)continue;
            if(held.empty())held.resize(times.size());
            for(int k=run==4?i-3:i;k<=i;++k)held[lanes[j].index[k]]=1;
        }
    }
    for(size_t j=0;j<data.size();++j){
        auto& a=data[j];auto& p=plans[j];
        if(!valid(a)||!phrase::eligible(a.role)||a.amount<=0||p.trim>=0)continue;
        auto active=[&](int i){return voice[lanes[j].index[i]]!=0;};
        // Require a sustained shared passage. Otherwise there is no evidence
        // for changing the role of this track relative to the lead.
        int shared=0;
        for(int i=0;i<a.n&&shared<4;++i){
            if(i&&a.f[i].time!=a.f[i-1].time+1)shared=0;
            shared=active(i)?shared+1:0;
        }
        if(shared<4)continue;
        auto occupied=[&](int i){return active(i)||(!held.empty()&&held[lanes[j].index[i]]);};
        float cap=std::min(2.f,-p.trim);
        for(int i=0;i<a.n;){
            if(occupied(i)){++i;continue;}
            int first=i++;
            while(i<a.n&&!occupied(i)&&a.f[i].time==a.f[i-1].time+1)++i;
            if(i-first<10)continue;
            if(p.phrase.empty())p.phrase.resize(a.n);
            // Fade in over 240 ms, withdraw before the next entrance.
            // No added cut under the lead, no positive net Balance.
            for(int n=first;n<i;n++){
                float w=std::min({1.f,(n-first)/6.f,(i-1-n)/4.f});
                p.phrase[n]=std::round(cap*w*100.f)*.01f;
            }
        }
    }
}
