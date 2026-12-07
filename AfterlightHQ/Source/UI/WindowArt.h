#pragma once
#include "../../../Shared/Trace.h"

namespace alArt {
using namespace juce;
using XY = Point<float>;

inline Path quad(XY a, XY b, XY c, XY d) {
    Path p; p.startNewSubPath(a); p.lineTo(b); p.lineTo(c); p.lineTo(d); p.closeSubPath(); return p;
}
inline Colour rgb(unsigned hex) { return Colour(0xff000000u | hex); }

// Measured in panel coordinates. The two facades share one vertical edge.
inline XY wall(float x, float y) {
    return {x, 33.f + .313f * std::abs(433.f-x) + y * (1.f - .00155f * std::abs(433.f-x))};
}
inline Path plate(float x, float y, float w, float h) {
    return quad(wall(x,y),wall(x+w,y),wall(x+w,y+h),wall(x,y+h));
}
inline void haze(Graphics& g,float x,float y,float radius,Colour colour) {
    g.setGradientFill(ColourGradient(colour,x,y,colour.withAlpha(0.f),x+radius,y,true));
    g.fillRect(x-radius,y-radius,radius*2,radius*2);
}
inline Image streets(bool then,bool ru) {
    Image img(Image::ARGB,520,232,true,SoftwareImageType());
    Graphics g(img);
    auto hi = rgb(then ? 0xc9bdcf : 0xc4dcf0);
    auto lo = rgb(then ? 0x27263a : 0x203249);
    auto dusk = rgb(then ? 0x887589 : 0x809cb3);
    auto ink = rgb(then ? 0x0d101a : 0x0b1420);
    auto line=[&](float x,float y,float u,float v,Colour c,float w=1.f) {
        g.setColour(c); g.drawLine(x,y,u,v,w);
    };
    auto box=[&](int x,int y,int w,int h,Colour c) {
        g.setColour(c); g.fillRect(x,y,w,h);
    };
    Random rnd(28371);
    ColourGradient sky(ink,0,0,dusk,0,197,false);sky.addColour(.37,lo);sky.addColour(.73,lo.interpolatedWith(dusk,.46f));g.setGradientFill(sky);g.fillAll();
    for(int i=0;i<120;i++){
        float x=rnd.nextFloat()*520,y=rnd.nextFloat()*150;
        if(x<128 && y<80)continue;
        float r=.35f+1.14f*rnd.nextFloat();
        g.setColour(hi.withAlpha(.1f+.5f*rnd.nextFloat()));g.fillEllipse(x,y,r,r);
    }
    haze(g,198,110,78,hi.withAlpha(.14f));haze(g,198,110,36,hi.withAlpha(.23f));
    g.setGradientFill(ColourGradient(rgb(0xe9e6e2),198,92,hi.withAlpha(.68f),198,128,false));
    g.fillEllipse(180.f,92.f,36.f,36.f);
    for(int i=0;i<26;i++){
        int x=62+rnd.nextInt(215),y=106+rnd.nextInt(39);
        box(x,y,rnd.nextInt(108)+14,rnd.nextInt(3)+1,lo.withAlpha(.05f+.2f*rnd.nextFloat()));
    }
    // Distant apartment blocks and rooftop aerials vanish into the haze.
    for(int depth=0;depth<3;++depth){
        int x=-12;
        while(x<310){
            int w=18+rnd.nextInt(44), y=119+depth*25+rnd.nextInt(30);
            auto c=lo.interpolatedWith(dusk,.32f-depth*.15f);
            if(depth==2)c=ink.interpolatedWith(lo,.36f);
            box(x,y,w,234-y,c);box(x+3,y-4,11,5,c);
            if(rnd.nextBool()){box(x+w-7,y-14,1,15,c);box(x+w-11,y-11,9,1,c);}
            for(int a=x+3;a<x+w-3;a+=6)for(int b=y+5;b<226;b+=7)
                if(rnd.nextInt(5)==0)box(a,b,3,2,hi.withAlpha(.045f+.19f*rnd.nextFloat()));
            x+=w+rnd.nextInt(4);
        }
    }
    // A mast, two utility lines and their almost erased inscriptions.
    line(46,103,48,219,ink,2.4f);line(37,109,56,109,ink,1.5f);
    line(40,105,40,110,ink);line(52,105,52,110,ink);
    for(int j=0;j<2;j++){
        float dy=j*13.f;
        Path wire;wire.startNewSubPath(-4,88.f+dy);wire.quadraticTo(20.f,105.f+dy,46.f,106.f+dy);
        g.setColour(ink.withAlpha(.87f));g.strokePath(wire,PathStrokeType(.8f));
        // Gravity bows the line between the upper edge and the rooftop.
        Path cable; cable.startNewSubPath(26.f,-22.f+dy);cable.quadraticTo(67.f,3.f+dy,113.f,21.f+dy);cable.quadraticTo(260.f,77.f+dy,404.f,25.f+dy);cable.lineTo(531.f,-21.f+dy);
        g.setColour(ink.withAlpha(.78f));g.strokePath(cable,PathStrokeType(.75f));
        Path letters;letters.startNewSubPath(113.f,19.f+dy);letters.quadraticTo(260.f,75.f+dy,404.f,23.f+dy);
        kc::trace(g,!ru,j,letters,10.7f,hi.withAlpha(.34f));
        Path lower;lower.startNewSubPath(46,106.f+dy);lower.quadraticTo(181.f,181.f+dy,295.f,118.f+dy);
        g.setColour(ink.withAlpha(.8f));g.strokePath(lower,PathStrokeType(.85f));
    }
    auto wallTone=rgb(then?0x343343:0x354658);
    box(368,39,36,24,ink);box(384,10,1,48,ink);box(375,16,22,1,ink);box(380,12,1,8,ink);
    box(469,31,18,34,ink);box(471,29,14,3,ink);
    for(int side=0;side<2;++side){
        float left=side?433.f:277.f, wid=side?101.f:156.f;
        auto c=side?ink.interpolatedWith(lo,.34f):wallTone;
        g.setGradientFill(ColourGradient(c,left,52,ink,left,236,false));
        g.fillPath(plate(left,0,wid,238));
        g.setColour(hi.withAlpha(side?.09f:.22f));g.fillPath(plate(left,-1,wid,1.4f));
        g.setColour(ink);g.fillPath(plate(left,1,wid,4));g.fillPath(plate(left,9,wid,1));
        int cols=side?2:4;
        float unit=wid/float(cols);
        for(int ix=0;ix<cols;ix++){
            float x=left+unit*ix;
            g.setColour(ink.withAlpha(.7f));g.fillPath(plate(x,5,1,229));
            g.setColour(hi.withAlpha(.055f));g.fillPath(plate(x+1,5,.8f,229));
            for(int iy=0;iy<6;iy++){
                float y=13.f+iy*38.f;
                g.setColour(ink.withAlpha(.7f));g.fillPath(plate(x,y,unit,1));
                g.setColour(hi.withAlpha(.055f));g.fillPath(plate(x,y+1,unit,1));
                float wx=x+7,wy=y+8,ww=unit-14;
                g.setColour(ink.darker(.7f));g.fillPath(plate(wx-1,wy-1,ww+2,22));
                g.setColour(hi.withAlpha((side?.015f:.04f)+rnd.nextFloat()*.06f));
                g.fillPath(plate(wx,wy,ww,20));
                g.setColour(ink);g.fillPath(plate(wx+ww*.63f,wy,1.7f,20));g.fillPath(plate(wx,wy+5,ww,1));
                g.setColour(hi.withAlpha(side?.08f:.2f));g.fillPath(plate(wx-2,wy+21,ww+4,1.4f));
                if(ix==0 && !side){
                    g.setColour(ink);g.fillPath(plate(x-1,y+22,unit,12));
                    g.setColour(hi.withAlpha(.12f));g.fillPath(plate(x-1,y+22,unit,1));
                    for(int bar=0;bar<6;bar++)g.fillPath(plate(x+bar*6,y+22,.6f,12));
                }
            }
        }
    }
    // Insulators, downpipe and the catches on its mounting rings.
    g.setColour(ink);g.fillPath(plate(426,5,4,210));
    g.setColour(hi.withAlpha(.17f));g.fillPath(plate(426,5,1,210));
    for(int i=0;i<6;i++)g.fillPath(plate(425,19.f+i*38,6,1.4f));
    g.setGradientFill(ColourGradient(ink.withAlpha(0.f),50,166,ink,50,238,false));g.fillRect(0,166,520,68);
    for(int i=0;i<3800;i++)box(rnd.nextInt(520),rnd.nextInt(232),1,1,hi.withAlpha(rnd.nextFloat()*.055f));
    return img;
}

inline void window(Graphics& g, bool then, bool ru, float memory, float gr) {
    Graphics::ScopedSaveState state(g);
    static thread_local Image backgrounds[4];
    auto& base=backgrounds[(then?2:0)+(ru?1:0)];
    if(!base.isValid())base=streets(then,ru);
    g.setOpacity(1.f);g.drawImageAt(base,0,0);
    const float intensity=jlimit(0.f,1.f,.72f*memory+.28f*gr);
    const auto glow=rgb(then?0xe5a589:0xffcd80);
    const auto beam=glow.interpolatedWith(rgb(0xfff5da),.24f+.68f*intensity);
    const float x=362,y=97;
    auto centre=wall(x+12,y+10);
    haze(g,centre.x,centre.y,32.f+48.f*intensity,glow.withAlpha(.10f+.29f*intensity));
    g.setGradientFill(ColourGradient(beam.withAlpha(.6f+.4f*intensity),centre.x,centre.y+8,glow.withAlpha(.5f+.45f*intensity),centre.x,centre.y-11,false));
    g.fillPath(plate(x,y,25,20));
    g.setColour(rgb(0x533945).withAlpha(.62f));
    for(int i=0;i<3;i++){
        float a=x+i*1.45f,b=x+25-i*1.6f;
        g.fillPath(quad(wall(a,y),wall(a+1,y),wall(a+.9f-i,y+20),wall(a-i,y+20)));
        g.fillPath(quad(wall(b-1,y),wall(b,y),wall(b+i*.4f,y+20),wall(b-1+i*.4f,y+20)));
    }
    g.setColour(rgb(0x251f2b));g.fillPath(plate(x+15.4f,y,1.6f,20));g.fillPath(plate(x,y+5,25,1.1f));
    g.fillPath(plate(x+5,y+17,4,3));
    auto stem=wall(x+7,y+18);g.drawLine(stem.x,stem.y,stem.x-1,stem.y-5,.9f);g.fillEllipse(stem.x-3,stem.y-5,3,2);
    g.setColour(glow.withAlpha(.50f+.42f*intensity));g.fillPath(plate(x-2,y+21,29,1.4f));
    haze(g,centre.x,centre.y,19.f+9.f*intensity,beam.withAlpha(.08f+.18f*intensity));
}
}


