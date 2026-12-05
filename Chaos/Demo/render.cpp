// Offline test harness for the exact engine used by Chaos.
// One stdin record describes one independent MIDI track. stdout = interleaved f32.
#include "../Source/Engine.h"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <memory>
#include <algorithm>
#include <vector>
#include <io.h>
#include <fcntl.h>
struct Event { int pos, note, velocity; };
int main() {
    _setmode(_fileno(stdout), _O_BINARY);
    int frames, ne;
    unsigned seed;
    int mode, source, shape;
    float duration, tone, motion, space;
    while (std::scanf("%d %u %d %d %d %f %f %f %f %d",
        &frames, &seed, &mode, &source, &shape, &duration, &tone, &motion, &space, &ne)==10) {
        if(frames<1 || frames>48000*60 || ne<1 || ne>8192) return 2;
        chaos::Patch p{seed,mode,source,shape,duration,tone,motion,space};
        auto synth = std::make_unique<chaos::Engine>();
        synth->prepare(48000.0);
        synth->controls(tone,motion,space,duration);
        std::vector<Event> es(ne);
        int cursor=0;
        for(auto& e:es) {
            if(std::scanf("%d %d %d",&e.pos,&e.note,&e.velocity)!=3 || e.pos<cursor || e.pos>frames) return 3;
            cursor=e.pos;
        }
        es.push_back({frames,-1,0});
        cursor=0;
        std::vector<float> result(2*frames);
        for(auto e:es) {
            while(cursor<e.pos) {
                int n = std::min(128,e.pos-cursor);
                float l[128]{},r[128]{};
                synth->render(l,r,n);
                for(int i=0;i<n;i++) {
                    if(!std::isfinite(l[i])||!std::isfinite(r[i]))return 4;
                    result[2*(cursor+i)]=l[i];result[2*(cursor+i)+1]=r[i];
                }
                cursor+=n;
            }
            if(e.note>=0) {
                if(e.velocity>0)synth->noteOn(e.note,e.velocity/127.f,p);
                else synth->noteOff(e.note);
            }
        }
        if(std::fwrite(result.data(),sizeof(float),result.size(),stdout)!=result.size())return 5;
    }
    return 0;
}
