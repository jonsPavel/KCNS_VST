#pragma once
#include <juce_graphics/juce_graphics.h>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace chaos
{
// Owned by the visualiser component. No render state is shared between editors.
struct MarsCache
{
    juce::Image plate;
    int key = -1;
};

namespace mars_detail
{
using C = juce::Colour;
using P = juce::Point<float>;
using G = juce::Graphics;
inline float sat (float x) { return std::clamp (x, 0.f, 1.f); }
inline float frac (float t) { return t - std::floor (t); }
inline float sq (float a) { return a * a; }
inline float ease (float t) { t = sat (t); return t * t * (3.f - t - t); }
inline float rand01 (uint32_t v)
{
    v ^= v >> 16; v *= 0x7feb352du;
    v ^= v >> 15; v *= 0x846ca68bu; v ^= v >> 16;
    return float (v >> 8) * (1.f / 16777216.f);
}
inline float noise (float x, float y)
{
    const int a = int (std::floor (x)), b = int (std::floor (y));
    const auto k = uint32_t (a) + uint32_t (b) * 2039u;
    float u = ease (x - float (a)), v = ease (y - float (b));
    const auto t = rand01 (k), w = rand01 (k + 2039u);
    return (t + (rand01 (k + 1u) - t) * u) * (1.f - v)
         + (w + (rand01 (k + 2040u) - w) * u) * v;
}
inline float terrain (float x, float y)
{
    float val = 0, weight = .46f;
    for (int i = 0; i < 6; ++i)
    {
        val += weight * noise (x, y);
        const auto u = 1.82f * x + 1.05f * y;
        y = 1.82f * y - 1.05f * x + 4.3f;
        x = u + 1.31f;
        weight *= .54f;
    }
    return val;
}
struct RGB
{
    float r, g, b;
    RGB operator+ (RGB c) const { return {r + c.r, g + c.g, b + c.b}; }
    RGB operator* (float a) const { return {r * a, g * a, b * a}; }
    void add (RGB a, float k) { *this = *this + a * k; }
    static juce::uint8 toByte (float x) { return juce::uint8 (std::clamp (x, 0.f, 255.f)); }
};
inline void bloom (G& g, P p, float r, C c, float opacity)
{
    if (opacity < .002f || r < .1f) return;
    juce::ColourGradient light (c.withAlpha (sat (opacity)), p, c.withAlpha (0.f), p + P (r, 0.f), true);
    light.addColour (.24, c.withAlpha (sat (opacity * .48f)));
    light.addColour (.62, c.withAlpha (sat (opacity * .10f)));
    g.setGradientFill (light);
    g.fillRect (p.x - r, p.y - r, 2.f*r, 2.f*r);
}
inline void star (G& g, P p, float size, C color)
{
    g.setColour (color);
    g.fillEllipse (p.x - size, p.y - size, size * 2.f, size * 2.f);
}

inline juce::Image makePlate (bool close, bool absMode)
{
    // The fixed terrain and illumination are rasterised only on a scene change.
    constexpr int w = 840, h = 420;
    constexpr float step = 600.f / float (w);
    juce::Image result (juce::Image::RGB, w, h, false, juce::SoftwareImageType {});
    juce::Image::BitmapData map (result, juce::Image::BitmapData::writeOnly);
    const float cx = close ? 346.f : 236.f, cy = close ? 726.f : 164.f, radius = close ? 550.f : 109.f;
    const RGB rim = close ? (absMode ? RGB {85,255,157} : RGB {82,194,253})
                          : (absMode ? RGB {250,49,186} : RGB {255,114,54});
    const RGB soil = close ? (absMode ? RGB {68,160,142} : RGB {176,83,50})
                           : (absMode ? RGB {183,49,137} : RGB {219,96,51});
    const RGB crater = absMode ? RGB {64,51,172} : RGB {134,47,22};
    const RGB haze = absMode ? RGB {55,14,98} : (close ? RGB {18,48,79} : RGB {47,20,21});
    for (int j = 0; j < h; ++j)
    {
        auto* dst = reinterpret_cast<juce::PixelRGB*> (map.getLinePointer (j));
        for (int i = 0; i < w; ++i)
        {
            const float x = (float (i) + .5f) * step, y = (float (j) + .5f) * step;
            const float u = (x - cx) / radius, v = (y - cy) / radius;
            const float q = u*u + v*v, d = (std::sqrt (q) - 1.f) * radius;
            const float grain = rand01 (uint32_t (i + j*w)) - .5f;
            const float angle = close ? (-v + u * .25f) : (.625f*u - .78f*v);
            const float lit = sat (.42f + .65f * angle);
            RGB pix;
            if (d >= 0)
            {
                const float line = y + (close ? -.33f : .34f) * (x - 300.f) - (close ? 92.f : 148.f);
                const float mist = 1.f / (1.f + sq ((line + 72.f*noise (x*.009f,y*.015f) - 32.f) / 40.f));
                const float cloud = .6f * noise (x*.025f,y*.05f) + .4f * noise (x*.139f,y*.147f);
                pix = RGB {6,7,14} + haze * (.04f + .83f * mist * cloud * cloud);
                pix.add (rim, lit * (.72f / (1.f + d*.93f) + (close ? .29f : .14f) / (1.f + d*.065f)));
                pix.add (RGB {1,1,1}, 5.f * grain);
                if (rand01 (uint32_t (i + j*w) ^ 56848u) > .9987f)
                    pix.add (RGB {.82f,.9f,1}, 153.f * sq (grain + .5f));
            }
            else
            {
                const float z = std::sqrt (std::max (0.f, 1.f - q));
                // Warped spherical map, branching ravines, crater rings and ochre strata.
                const float lon = u * (1.f + .67f * (1.f-z)), lat = v * (1.f + .47f * (1.f-z));
                const float scale = close ? 14.f : 3.5f;
                float a = (lon + .26f*lat)*scale + 3.f, b = (lat - .26f*lon)*scale + 5.f;
                const float warp = noise (a*1.43f, b*1.68f) - .5f;
                const float hills = terrain (a + warp*.49f, b*1.26f + warp*.9f);
                const float streak = terrain (a*1.93f + 1.32f*hills, b*7.8f + 4.f*hills);
                const float fissure = sat (1.f - std::abs (hills - .388f + warp*.07f) * 43.f);
                const float ca = a*2.9f, cb = b*3.2f;
                const auto cell = uint32_t (int (std::floor (ca))) + 12377u * uint32_t (int (std::floor (cb)));
                const float dx = frac (ca) - .3f - .4f*rand01 (cell), dy = frac (cb) - .3f - .4f*rand01 (cell+1u);
                const float dist = std::sqrt (dx*dx+dy*dy) / (.06f + .19f*rand01 (cell+2u));
                const float relief = (1.f - ease ((dist-.88f)*3.8f)) * (.48f + .52f*rand01 (cell + 9u));
                const float wall = sat (1.f-std::abs (dist-1.f)*6.f);
                const float light = close ? sat (.89f - z*1.68f + u*.23f) : sat (.16f + .92f*angle + z*.20f);
                const float albedo = .19f + hills*.91f + (streak-.4f)*1.07f
                                   + grain*.20f + wall*.31f - relief*(.19f + (dy-dx)*1.8f) - fissure*.19f;
                pix = absMode ? RGB {11,5,24} : RGB {10,7,13};
                pix.add (soil, (light * 1.18f + .025f) * albedo);
                pix.add (crater, light * .51f * ease ((hills - .41f)*7.f));
                pix.add (RGB {78,86,89}, light * ease ((streak-.51f)*5.f) * .75f);
                pix.add (rim, lit*(close ? .74f : .44f)/(1.f - d*(close ? .14f : .65f)));
                if (absMode) pix.add (close ? RGB {81,255,140} : RGB {24,225,248},
                                      fissure*fissure * sat (.4f + 1.65f*(streak-.4f)) * (.4f+.6f*light));
                if (d > -1.3f) pix.add (RGB {230,225,196}, lit*(1.f+d/1.3f)*.85f);
            }
            const float edge = 1.f - .31f * sq ((x-300.f)/300.f) - .15f * sq ((y-150.f)/150.f);
            pix = pix * edge;
            dst[i].setARGB (255, RGB::toByte (pix.r), RGB::toByte (pix.g), RGB::toByte (pix.b));
        }
    }
    return result;
}

inline void streak (G& g, P tip, P tail, float halfWidth, C color, float opacity)
{
    const auto diff = tail - tip;
    const float length = std::max (1.f, diff.getDistanceFromOrigin());
    const P norm (-diff.y/length * halfWidth, diff.x/length * halfWidth);
    juce::Path path;
    path.startNewSubPath (tip - norm);
    path.lineTo (tail); path.lineTo (tip + norm); path.closeSubPath();
    g.setGradientFill ({color.withAlpha (sat (opacity)), tip, color.withAlpha (0.f), tail, false});
    g.fillPath (path);
}
inline void plasma (G& g, P head, P axis, P normal, float length, float width,
                    C hot, C light, float fade, float seconds, bool warped)
{
    // Feather the sides in layers: dense near the nose, spreading as gas cools.
    for (int band=0;band<8;++band)
    {
        const float f = float(band)/7.f;
        const float w = width * (.08f + .92f*sq (1.f-f));
        const float len = length * (1.f-.43f*f);
        juce::Path flame;
        auto edge = [&](float s, float sign)
        {
            const float wave = std::sin (s*12.f - seconds * 9.f + f * 2.f);
            const float bend = s*(.7f-s)*width*(warped ? 1.75f : .65f)
                             + s * wave * (warped ? 6.f : 1.75f);
            const float spread = std::sqrt (s) * (1.f-s) * 2.55f;
            return head + axis * (s * len) + normal * (bend + sign*w*spread*(1.f + .12f*wave));
        };
        flame.startNewSubPath (head);
        for(int j=1;j<=21;++j)flame.lineTo (edge (float(j)/21.f,1.f));
        for(int j=20;j>0;--j)flame.lineTo (edge (float(j)/21.f,-1.f));
        flame.closeSubPath();
        const auto c = hot.interpolatedWith (light, f*f);
        const float alpha = (.075f + .87f*f*f) * fade;
        juce::ColourGradient gradient (c.withAlpha (alpha),head,hot.withAlpha (0.f),head+axis*len,false);
        gradient.addColour (.42, c.withAlpha (alpha*(.14f+.36f*f)));
        g.setGradientFill (gradient);
        g.fillPath (flame);
    }
}
} // namespace mars_detail

inline void drawMarsScene (juce::Graphics& g, juce::Rectangle<float> area, int skin, bool absolute,
                           uint32_t seed, float seconds, float energy, juce::Colour accent,
                           juce::Colour secondary, MarsCache* cache = nullptr)
{
    using namespace mars_detail;
    if (area.isEmpty()) return;
    MarsCache ephemeral;
    auto& state = cache != nullptr ? *cache : ephemeral;
    const bool close = skin == 5;
    const int key = (close ? 2 : 0) + (absolute ? 1 : 0);
    if (state.key != key || state.plate.isNull())
    {
        state.plate = makePlate (close, absolute);
        state.key = key;
    }
    G::ScopedSaveState saved (g);
    g.reduceClipRegion (area.toNearestInt());
    const float scale = std::max (area.getWidth()/600.f, area.getHeight()/300.f);
    g.addTransform (juce::AffineTransform::scale (scale).translated (area.getCentreX()-300.f*scale, area.getCentreY()-150.f*scale));
    g.setOpacity (1.f);
    g.drawImage (state.plate, juce::Rectangle<float> (0,0,600,300));
    const auto bright = C (0xfffff7de);
    const auto fire = absolute ? (close ? C (0xff57ffad) : C (0xffff328b))
                               : (close ? C (0xffff8543) : C (0xffff7833));
    const auto ice = absolute ? (close ? C (0xffc373ff) : C (0xff4efff5))
                              : (close ? C (0xff7fd9ff) : C (0xffffc584));
    const float t = seconds * (absolute ? 1.48f : 1.f);
    const float e = sat (energy);
    const float cycle = frac (t / (close ? 5.5f : 6.2f) + .33f);
    const float travel = sat (cycle/.64f);
    const float impact = sat ((cycle-.64f)/.36f);
    const float flare = (cycle < .64f ? std::pow (travel, 18.f)*.55f : std::exp (-impact*5.8f));
    const P contact = close ? P (368.f,177.f) : P (314.f,89.f);
    const P incoming = close ? P (-.836f,-.549f) : P (.95f,-.31225f);
    const P normal (-incoming.y,incoming.x);
    const float length = close ? 212.f : 142.f;
    const auto head = contact + incoming * (length * (1.f-travel*travel));
    const float fade = ease (cycle * 16.f) * (1.f - ease (impact*1.85f));
    const float kick = 1.f + .27f*e;
    for (int i = 0; i < 89; ++i)
    {
        const uint32_t k = seed + uint32_t (i)*2047u;
        const P p (rand01 (k)*600.f, rand01 (k+1)*300.f);
        if (close ? p.y > 169.f : p.getDistanceFrom (P (236.f,164.f)) < 112.f) continue;
        const float tw = .51f + .38f*std::sin (t*(.65f+rand01 (k+2)) + float (i));
        const float size = .48f + rand01 (k+3)*.7f;
        star (g,p,size,(i%4==0 ? ice : bright).withAlpha (tw));
        if (i%13 == 1)
        {
            bloom (g,p,8.f,ice,tw*.4f);
            g.setColour (bright.withAlpha (tw*.51f));
            g.drawLine (p.x-3.f,p.y,p.x+3.f,p.y,.55f);
            g.drawLine (p.x,p.y-3.f,p.x,p.y+3.f,.55f);
        }
    }
    // Foreshortened rubble and loose dust drift through the orbital plane.
    for (int i=0; i<78; ++i)
    {
        const auto k = (seed ^ 7919u) + uint32_t (i)*151u;
        const float z = rand01 (k + 1u);
        const float x = frac (rand01 (k) + t*(.003f + .014f*z)) * 650.f-25.f;
        const float y = (close ? 234.f - .14f*(x-320.f) : 197.f-.25f*(x-240.f))
                      + (rand01 (k+4u)-.5f)*86.f + 2.f*std::sin (float(i)+t*.7f);
        if (!close && sq (x-236.f) + sq (y-164.f) < sq (112.f) && i%4!=0) continue;
        const float r = .48f + 2.9f*z*z*z;
        const P p (x,y);
        star (g,p,r,(close ? ice : fire).withAlpha (.15f+.46f*z));
        if (z > .7f) star (g,p + P (-.24f*r,.32f*r),r*.92f,C (0xff100d19));
    }
    if (absolute)
    {
        // Inverted gravitation: broken cyan / violet lens arcs around the impact.
        for (int i=0; i<18; ++i)
        {
            const float u = frac (.17f * t + float (i)/18.f);
            const float radius = 6.f + (1.f-u)*(close ? 194.f : 145.f);
            const float a = t*(i%2 ? 1.0f : -1.2f) + 6.28f*rand01 (seed+uint32_t (i));
            juce::Path arc;
            arc.addCentredArc (contact.x, contact.y, radius, radius*(.50f+.08f*std::sin (t)),
                               close ? .2f : -.54f, a, a+.33f+1.8f*u, true);
            g.setColour ((i%2 ? ice : fire).withAlpha (.54f*std::sin (u*3.141593f)));
            g.strokePath (arc,juce::PathStrokeType (.65f + .8f*u));
        }
    }
    bloom (g,contact,(close ? 126.f : 92.f)*kick,fire,.26f + flare*.49f);
    if (fade > .001f)
    {
        const float scaleFire = (close ? 1.33f : 1.f)*kick;
        const float tail = (close ? 244.f : 209.f)*(1.f - .75f*impact);
        bloom (g,head,56.f*scaleFire,fire,fade*.85f);
        plasma (g,head,incoming,normal,tail,19.f*scaleFire,fire,bright,fade,t,absolute);
        for (int i=0; i<100; ++i)
        {
            const auto k = seed + 1721u*uint32_t (i);
            const float age = frac (t*(.55f + rand01 (k)*.39f) + rand01 (k+4u));
            const float side = (rand01 (k+3u)-.5f) * (10.f+age*44.f) * scaleFire;
            const auto p = head + incoming * (age*tail) + normal * side;
            g.setColour ((i%3==0 ? bright : fire).withAlpha (fade*(1.f-age)*.84f));
            g.drawLine ({p, p+incoming*(1.4f + 18.f*rand01 (k+1u))}, .44f+1.18f*rand01 (k+7u));
        }
        bloom (g,head,22.f*scaleFire,bright,.98f*fade);
        star (g,head,5.5f*scaleFire,bright.withAlpha (fade));
        if (close || absolute)
        {
            juce::Path rock;
            for (int i=0;i<11;i++)
            {
                float a = float(i)*.5712f + 1.73f*t;
                float r = (.66f+.34f*rand01 (seed+uint32_t (i)))*5.1f*scaleFire;
                P p=head+P (r*std::cos (a),r*std::sin (a));
                if (!i) rock.startNewSubPath (p); else rock.lineTo (p);
            }
            rock.closeSubPath();
            g.setColour (C (0xff381727).withAlpha (.92f*fade));g.fillPath (rock);
            g.setColour (fire.withAlpha (fade));g.strokePath (rock,juce::PathStrokeType (1.4f));
        }
    }
    if (impact > 0.f)
    {
        const float opacity = 1.f - ease (impact);
        const auto rise = close ? P (0.f,-1.f) : P (.685f,-.729f);
        const auto tangent = P (-rise.y,rise.x);
        for (int i = 0; i<177; i++)
        {
            const uint32_t k = seed + 277u*uint32_t (i);
            const float u = sat (impact*(.86f + rand01 (k)*.68f));
            const float speed = (24.f+144.f*rand01(k+1u))*kick;
            const float side = (rand01(k+2u)-.5f)*2.7f;
            auto flight = [&](float f){return contact + rise*(speed*(f-.83f*f*f)) + tangent*(side*speed*f);};
            const auto end = flight(u);
            g.setColour ((i%6==0 ? bright : (i%5==1 ? secondary : fire)).withAlpha (sat (opacity*(1.f-u)*1.7f)));
            g.drawLine ({flight (std::max (0.f,u-.04f)),end},.6f+1.5f*rand01(k+3u));
        }
        for (int i=0;i<3;i++)
        {
            const float u = sat (impact*1.4f - float (i)*.12f);
            const float r = std::sqrt (u) * (close ? 240.f : 112.f);
            if (r <= 0.f || u>=1.f) continue;
            juce::Path wave;wave.addEllipse (-r,-r*.16f,2.f*r,r*.32f);
            g.setColour ((i ? accent : bright).withAlpha (.7f*opacity*(1.f-u)));
            g.strokePath (wave,juce::PathStrokeType (1.8f-u), juce::AffineTransform::rotation (close ? .04f : .77f).translated (contact.x,contact.y));
        }
        bloom (g,contact,100.f*kick,fire,opacity*.89f);
        bloom (g,contact,51.f*kick,bright,opacity*.91f);
    }
    const float flash = sat (.026f+.048f*e+flare*1.4f);
    streak (g,contact,contact+P (180.f,0),2.5f,bright,flash);
    streak (g,contact,contact-P (180.f,0),2.5f,bright,flash);
    bloom (g,contact,24.f,bright,flash);
}
} // namespace chaos
