#pragma once
#include <juce_graphics/juce_graphics.h>
#include <array>
namespace kc {
// Message thread only. Cache outlines at design resolution, independent of palette and zoom.
inline void ink(juce::Graphics& g, juce::String text, const juce::Path& line, float h, juce::Colour c) {
    using namespace juce;
    struct Stamp { String text; Path base, strokes; float height=0; };
    static thread_local std::array<Stamp,16> cache;
    static thread_local unsigned next=0;
    Graphics::ScopedSaveState state(g);
    g.setColour(c);
    for (auto& s:cache)
        if(s.height==h && s.text==text && s.base==line) {g.fillPath(s.strokes); return;}
    const float len=line.getLength();
    if(len<1 || text.isEmpty())return;
    GlyphArrangement row;
    row.addLineOfText(Font(FontOptions("Segoe Print",h,Font::plain)),text,0,0);
    if(!row.getNumGlyphs())return;
    auto& s=cache[next++%cache.size()];
    s.base=line;s.text=text;s.height=h;s.strokes.clear();
    float width=jmax(1.f,row.getGlyph(row.getNumGlyphs()-1).getRight());
    float k=jmin(1.18f,len/width), offset=(len-width*k)*.5f;
    for(int j=0;j<row.getNumGlyphs();++j) {
        auto& glyph=row.getGlyph(j);
        float x=(glyph.getLeft()+glyph.getRight())*.5f;
        float d=offset+x*k;
        auto p=line.getPointAlongPath(d);
        auto t=line.getPointAlongPath(jmin(len,d+1.5f))-line.getPointAlongPath(jmax(0.f,d-1.5f));
        Path outline; glyph.createPath(outline);
        float jitter=std::sin(17.29f*j+3.f);
        auto m=AffineTransform(k,-.29f,-x*k,0,1.f+.044f*jitter,.034f*h*jitter)
            .rotated(std::atan2(t.y,t.x)+.038f*jitter).translated(p);
        s.strokes.addPath(outline,m);
    }
    g.fillPath(s.strokes);
}
inline void trace(juce::Graphics& g,bool en,int sentence,const juce::Path& line,float h,juce::Colour c){
    const char* a=en?"Mathematics can bring order to what the mind cannot.":"Математика способна упорядочить то, что не может упорядочить сознание.";
    const char* b=en?"Art can find meaning in what mathematics has already put in order.":"А искусство способно найти смысл в том, что математика уже упорядочила.";
    ink(g,juce::String::fromUTF8(sentence?b:a),line,h,c);
}
}
