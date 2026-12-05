#include <juce_graphics/juce_graphics.h>
#include <cstdio>
#include <vector>
#include <algorithm>
using namespace juce;
void background(Graphics& g,int w,int h){
    g.fillAll(Colour(0xff161c25));
    g.setColour(Colour(0xff293441));
    for(int x=0;x<w;x+=32)g.drawVerticalLine(x,0,(float)h);
    for(int y=0;y<h;y+=32)g.drawHorizontalLine(y,0,(float)w);
    for(int k=0;k<16;k++){
        float d=w/20.f;
        g.setColour(Colour(0xff344352));g.fillEllipse(k*w/16.f,h*.78f,d,d);
        g.setColour(Colour(0xff131b26));g.fillEllipse(k*w/16.f+3,h*.78f+3,d-6,d-6);
    }
}
int main(){
    puts("width,height,points,redraw,p50_us,p99_us,ms_per_sec_60fps,checksum");
    for(int w:{800,1600})for(int bins:{128,2048})for(int clip:{0,1}){
        int h=w/2;
        Image im(Image::ARGB,w,h,true,SoftwareImageType{});{Graphics g(im);background(g,w,h);}
        std::vector<double> d;
        for(int rep=-30;rep<500;rep++){
            auto t=Time::getHighResolutionTicks();
            {Graphics g(im);
            if(clip)g.reduceClipRegion(0,0,w,h*3/4);
            background(g,w,h);
            Path p;
            for(int i=0;i<bins;i++){
                float x=(float)i/(bins-1),y=h*(.38f+.12f*std::sin(27.f*x+rep*.06f)+.05f*std::sin(170*x+rep*.1f));
                if(i)p.lineTo(w*x,y);else p.startNewSubPath(0,y);
            }
            g.setColour(Colour(0xff87ffde));g.strokePath(p,PathStrokeType(1.5f));}
            auto dt=Time::getHighResolutionTicks()-t;
            if(rep>=0)d.push_back(dt*1.e6/Time::getHighResolutionTicksPerSecond());
        }
        std::sort(d.begin(),d.end());
        uint64 hash=0;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++)hash=hash*31+im.getPixelAt(x,y).getARGB();
        printf("%d,%d,%d,%s,%.3f,%.3f,%.3f,%llu\n",w,h,bins,clip?"clip":"full",d[249],d[494],d[249]*.06,(unsigned long long)hash);
    }
}
