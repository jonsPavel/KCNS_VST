#pragma once

#include <juce_graphics/juce_graphics.h>
#include <array>
#include <cmath>
#include <cstdint>

namespace chaos::scene_detail
{
using G = juce::Graphics;
using C = juce::Colour;
using P = juce::Point<float>;
using Rect = juce::Rectangle<float>;
constexpr float tau = 6.28318530718f;
inline float fract(float x) { return x - std::floor(x); }
inline float hash(std::uint32_t v)
{
    v ^= v >> 16; v *= 0x7feb352du; v ^= v >> 15; v *= 0x846ca68bu; v ^= v >> 16;
    return static_cast<float>(v >> 8) * (1.f / 16777216.f);
}
inline void glow(G& g, P p, float r, C c, float alpha)
{
    juce::ColourGradient gradient(c.withAlpha(alpha), p, c.withAlpha(0.f), p.translated(r, 0), true);
    gradient.addColour(.45, c.withAlpha(alpha * .34f));
    g.setGradientFill(gradient);
    g.fillRect(Rect(p.x-r, p.y-r, 2*r, 2*r));
}
inline void dot(G& g, P p, float r)
{
    if (r < .95f) g.fillRect(p.x - r, p.y - r, r*2, r*2);
    else g.fillEllipse(p.x-r, p.y-r, r*2, r*2);
}
inline void stars(G& g, Rect a, std::uint32_t seed, float t, C cold, C warm, bool absolute)
{
    for (unsigned i=0; i<94; ++i)
    {
        const auto k = seed + i*11u;
        float h = hash(k), v = hash(k+1);
        float x = a.getX() + a.getWidth()*hash(k+2);
        float y = a.getY() + a.getHeight()*fract(v - t*(.004f+.011f*h)*(absolute?4.f:1.f));
        float alpha = (.25f + .15f*std::sin(t*1.3f+tau*v))*(1.f-std::abs(2.f*fract((y-a.getY())/a.getHeight())-1.f));
        g.setColour((h>.45f ? cold : warm).withAlpha(alpha));
        dot(g,{x,y},.31f+.6f*h);
        if (i%13==0) g.drawLine(x-2.5f,y,x+2.5f,y,.6f);
    }
}

// A real bounded Lorenz trajectory. The seed sets its initial conditions.
// Camera movement and particle travel are analytic, so repaint rate never changes the orbit.
inline void attractor(G& g, Rect area, std::uint32_t seed, float t, float energy, C a, C b, bool absMode)
{
    const auto mid=area.getCentre();
    const float h=area.getHeight(), w=area.getWidth(), phase=tau*hash(seed);
    const float sx=juce::jmin(w*.0143f,h*.034f), sy=h*.0164f;
    const float motion=(absMode?1.36f:.32f)*t;
    const float breath=1.f+.028f*std::sin(motion)+energy*.046f;
    const float yaw=.69f+.16f*std::sin(.61f*motion+phase);
    const float cy=std::cos(yaw),sn=std::sin(yaw);
    const float roll=.10f*std::sin(motion+.3f)+.10f;
    const C light = a.interpolatedWith(juce::Colours::white,.74f);
    glow(g,mid.translated(-sx*11,-h*.04f),h*.51f,b,.18f);
    glow(g,mid.translated(sx*11,h*.04f),h*.51f,a,.14f);
    struct XYZ {float x,y,z;};
    constexpr int count=2048;
    std::array<P,count> pts;
    std::array<float,count> depths;
    const float rho=27.4f+hash(seed+81)*1.3f;
    const auto field=[rho](XYZ v) -> XYZ
    {
        return {10.f*(v.y-v.x), v.x*(rho-v.z)-v.y, v.x*v.y-2.66666667f*v.z};
    };
    XYZ p{.1f+hash(seed+11),.4f+hash(seed+22),1.3f};
    constexpr float dt=.018f;
    for (int i=-240;i<count;++i)
    {
        auto v=field(p);
        auto k=field({p.x+v.x*dt*.5f,p.y+v.y*dt*.5f,p.z+v.z*dt*.5f});
        p.x+=dt*k.x; p.y+=dt*k.y; p.z+=dt*k.z;
        if(i<0)continue;
        float x=(p.x*cy+p.y*sn), z=25.f-p.z, depth=(p.y*cy-p.x*sn)*.073f;
        float y=z*.96f+x*roll+depth*2.f;
        if(absMode)
        {
            const float angle=.68f*std::sin(y*.141f+motion)+.38f*std::sin(x*.19f-motion*.73f);
            const float c=std::cos(angle),s=std::sin(angle);
            float u=c*x-s*y;
            y=(s*x+c*y)*.83f+2.4f*std::sin(depth*5.f+motion);
            x=u*.93f;
        }
        pts[i]={mid.x+x*sx*breath, mid.y+y*sy*breath};
        depths[i]=juce::jlimit(0.f,1.f,.5f+depth*.68f);
    }
    juce::Path strand; strand.preallocateSpace(3*70);
    for (int j=0;j<count-1;j+=64)
    {
        strand.clear(); strand.startNewSubPath(pts[j]);
        const int end=juce::jmin(j+64,count-1);
        for(int i=j+1;i<=end;i++)strand.lineTo(pts[i]);
        const float f=float(j)/count;
        const auto colour=b.interpolatedWith(a,.5f+.47f*std::sin(f*17.f+phase+motion*.33f));
        g.setColour(colour.withAlpha(.095f+.20f*f));
        g.strokePath(strand,juce::PathStrokeType(.76f+.24f*f));
    }
    // Phase-coherent travelling beads with short tails, perspective and sparse hot cores.
    const float flow=t*(absMode?93.f:35.f);
    for(unsigned j=0;j<174;++j)
    {
        const float u=fract((flow*(.65f+hash(j+66)*.65f))/float(count-2)+hash(j*17+seed))*(count-2);
        const int i=static_cast<int>(u);
        const float f=u-i;
        auto q=pts[i]+(pts[i+1]-pts[i])*f;
        float depth=depths[i];
        auto colour=b.interpolatedWith(a,depth).interpolatedWith(light,.22f*hash(j+449));
        if(j%13==0)
        {
            glow(g,q,8.f+energy*6.f,colour,.24f);
            g.setColour(light.withAlpha(.92f));
            dot(g,q,1.48f+energy*.9f);
        }
        else
        {
            g.setColour(colour.withAlpha(.45f+.54f*depth));
            dot(g,q,.41f+depth*.85f);
            if(absMode&&i>1)g.drawLine({pts[i-1],q},.7f);
        }
    }
    if(absMode)
    {
        glow(g,mid,h*.23f,b,.35f);
        for(int i=0;i<50;i++)
        {
            const float angle=hash(seed+i)*tau+motion*.24f;
            const float u=fract(hash(seed+i+51)+t*.36f);
            const P axis(std::cos(angle)*sx*34.f,std::sin(angle)*sy*27.f);
            g.setColour((i%2?a:b).withAlpha(.36f*(1.f-u)));
            g.drawLine({mid+axis*(u*u),mid+axis*(u*u+.045f*u)},.8f);
        }
    }
}

// A split star crossing a moving terrain. Silhouettes are opaque, so the farther
// contours, dust and solar fragments are occluded naturally as they descend.
inline void rift(G& g, Rect area, std::uint32_t seed, float t,float energy,C a,C b,bool absMode)
{
    const float w=area.getWidth(),h=area.getHeight(), x0=area.getX(),y0=area.getY();
    const float phase=hash(seed)*tau, speed=absMode?1.45f:.28f;
    const float time=t*speed;
    const P centre(area.getCentreX(),y0+h*(.392f+.018f*std::sin(time*.68f)));
    const float r=juce::jmin(w*.122f,h*.196f)*(1.f+.084f*energy);
    const auto pearl=a.interpolatedWith(juce::Colours::white,.60f);
    glow(g,centre,r*2.34f,b,.23f);
    glow(g,centre,r*1.53f,a,.25f);
    for(int j=0;j<3;++j)
    {
        float sr=r*(1.14f+j*.18f+.027f*std::sin(time*1.1f+j));
        g.setColour(a.withAlpha(.26f-j*.081f));
        g.drawEllipse(centre.x-sr,centre.y-sr,sr*2,sr*2,.7f);
    }
    for(int j=0;j<68;++j)
    {
        float angle=tau*j/68.f+time*.07f;
        P v(std::cos(angle),std::sin(angle));
        float len=(j%4==0?.08f:.021f)+.044f*hash(seed+j);
        g.setColour((j%4?b:a).withAlpha(.44f));
        g.drawLine({centre+v*(1.38f*r),centre+v*((1.38f+len)*r)},.68f);
    }
    if(!absMode)
    {
        juce::ColourGradient sun(pearl,centre.x,centre.y-r,b,centre.x,centre.y+r,false);
        sun.addColour(.36,a);g.setGradientFill(sun);
        g.fillEllipse(centre.x-r,centre.y-r,2*r,2*r);
        const C night(0xff0c0c19);
        for(int j=0;j<9;++j)
        {
            float k=j*.106f+.015f*std::sin(time+j*.53f);
            float half=r*std::sqrt(juce::jmax(0.f,1.f-k*k));
            g.setColour(night.withAlpha(.94f));
            g.fillRect(centre.x-half-1,centre.y+r*k,2*half+2,.68f+.58f*j);
        }
    }
    else
    {
        g.setColour(C(0xff070710)); dot(g,centre,r*.995f);
        for(unsigned j=0;j<82;++j)
        {
            float ang=j*tau/82.f+time*.11f;
            P axis(std::cos(ang),std::sin(ang));
            float k=hash(j+seed);
            float u=.81f+.12f*std::sin(ang*5-time)+.17f*k;
            auto q=centre+axis*(u*r);
            const float drift=.18f*std::sin(k*32+time*1.9f);
            g.setColour(b.interpolatedWith(a,k).withAlpha(.54f+.44f*k));
            g.drawLine({q,centre+axis*(r*(1.07f+drift+k*k*.5f))},.75f+1.4f*k);
            if(j%3==0)dot(g,q,1.15f);
        }
        glow(g,centre,r*.72f,a,.34f);
        g.setColour(pearl.withAlpha(.92f));dot(g,centre,2.9f+energy*2.f);
    }
    const float drift=time*.56f;
    juce::Path line;line.preallocateSpace(340);
    for(int j=0;j<10;++j)
    {
        const float d=j/9.f;
        const auto hue=a.interpolatedWith(b,d);
        line.clear();
        for(int i=0;i<=96;++i)
        {
            float u=i/96.f,x=u*2.f-1.f;
            float q=std::abs(x),longitude=x*5.f+phase+j*.79f+drift*(.25f+.65f*d);
            float ridge=.54f+.35f*d-(.19f+.11f*d)*q;
            float wave=.068f*std::sin(longitude*1.34f)+.032f*std::sin(longitude*3.4f+j)+.02f*std::cos(9.5f*longitude+phase);
            ridge+=wave*(.38f+q)+.024f*std::sin(j*1.9f+x*3.f+time);
            if(absMode)ridge-=.16f*std::pow(std::abs(std::sin(longitude*2.f+time)),12.f)*(.5f+energy);
            P p(x0+u*w,y0+h*ridge);
            if(i==0)line.startNewSubPath(p);else line.lineTo(p);
        }
        auto base=C(0xff0a0b13).interpolatedWith(hue,.16f*(1.f-d));
        juce::Path field(line);
        field.lineTo(area.getRight(),area.getBottom());field.lineTo(x0,area.getBottom());field.closeSubPath();
        g.setGradientFill(juce::ColourGradient(base,0,y0+h*(.28f+.36f*d),C(0xff090b13),0,area.getBottom(),false));
        g.fillPath(field);
        g.setColour(hue.withAlpha(.69f-.34f*d));
        g.strokePath(line,juce::PathStrokeType(.8f+.4f*d));
    }
    // Rising embers fan out from the valley floor. In the inverted field they fall inward.
    for(unsigned i=0;i<126;++i)
    {
        const auto k=seed+i*23u;
        const float speedScale=.11f+.18f*hash(k+3);
        float u=fract(hash(k)+t*speedScale*(absMode?1.65f:1.f));
        if(absMode)u=1.f-u;
        const float edge=hash(k+7)-.5f;
        const float x=.5f+edge*(.17f+u*.67f)+.031f*std::sin(phase+u*7+hash(k+9)*4);
        const float y=.955f-u*(.36f+.30f*hash(k+11));
        P q(x0+w*x,y0+h*y);
        g.setColour((i%6==0?pearl:a.interpolatedWith(b,hash(k+4))).withAlpha(.86f*juce::jmax(0.f,std::sin(3.14159265f*u))));
        if(absMode)g.drawLine(q.x,q.y,q.x+edge*6,q.y-3.8f*hash(k+5),.88f);
        else dot(g,q,.3f+.84f*hash(k+6));
    }
}
} // namespace chaos::scene_detail

namespace chaos
{
inline void drawDesignerScene(juce::Graphics& g, juce::Rectangle<float> area, int skin, bool absolute,
                              std::uint32_t seed, float seconds, float energy, juce::Colour accent, juce::Colour secondary)
{
    if(area.isEmpty())return;
    juce::Graphics::ScopedSaveState save(g);
    if(!g.reduceClipRegion(area.getSmallestIntegerContainer()))return;
    energy=juce::jlimit(0.f,1.f,energy);
    scene_detail::stars(g,area,seed,seconds,accent,secondary,absolute);
    if(skin==2)scene_detail::attractor(g,area,seed,seconds,energy,accent,secondary,absolute);
    else scene_detail::rift(g,area,seed,seconds,energy,accent,secondary,absolute);
}
} // namespace chaos
