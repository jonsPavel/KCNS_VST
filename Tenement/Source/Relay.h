#pragma once
// Inside namespace home. One decision per 10 ms per band, plus the strongest
// driver over the 40 ms frame for display. Zero is a valid silent quarter.
struct RelayFrame {
    uint64_t header{};
    std::array<uint32_t,B> gains{};
    static uint64_t tag(int tick,int role,int band){
        return ((uint64_t(tick)+1)<<32)|(uint64_t(role)<<28)|(uint64_t(band)<<24);
    }
    bool matches(int tick,int role,int band)const{
        return tick>=0&&role>Off&&role<Desk&&band>=0&&band<B&&
            (header>>24)==(tag(tick,role,band)>>24);
    }
    // Presence only, for section review. Never use this union as audio gain.
    int64_t coverage(int64_t legacy,int tick,int role,int band,unsigned mask)const{
        if(!mask||tick<0||band<0||band>=B)return 0;
        if(!header||int64_t(header>>32)!=int64_t(tick)+1)return (mask&(1u<<band))?legacy:0;
        if(int((header>>28)&15)!=role)return 0;
        if(!matches(tick,role,band))return (mask&(1u<<band))?legacy:0;
        uint32_t active=0;
        for(int k=0;k<B;k++)if(mask&(1u<<k))active|=gains[k];
        return ((int64_t(tick)+1)<<32)|active;
    }
    int driver(int k)const{return int((header>>(4*k))&15);}
    float value(int k,int q)const{return float((gains[k]>>(8*q))&255)/255.f;}
    bool valid(int slot)const{
        auto t=header>>32;
        int r=(header>>28)&15,b=(header>>24)&15;
        if(header&&(!t||t>0x7fffffff||(t-1)%N!=unsigned(slot)||r<=Off||r>=Desk||b>=B))return false;
        for(int k=0;k<B;k++)if(driver(k)>=Desk||bool(driver(k))!=bool(gains[k]))return false;
        return true;
    }
    uint64_t word(int i)const{return uint64_t(gains[i*2])|(uint64_t(gains[i*2+1])<<32);}
    void unpack(int i,uint64_t v){gains[i*2]=uint32_t(v);gains[i*2+1]=uint32_t(v>>32);}
};
// One writer per node. An interrupted read falls back to silence, never spins.
struct RelaySlot {
    std::atomic<uint64_t> words[4]{};
    std::atomic<unsigned> seq{};
    void store(const RelayFrame& f){
        ++seq;
        words[0]=f.header;
        for(int i=0;i<3;i++)words[i+1]=f.word(i);
        ++seq;
    }
    RelayFrame load()const{
        auto s=seq.load();
        if(s&1)return {};
        RelayFrame f;f.header=words[0].load();
        for(int i=0;i<3;i++)f.unpack(i,words[i+1].load());
        return s==seq.load()?f:RelayFrame{};
    }
};
