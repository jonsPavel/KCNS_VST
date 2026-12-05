#pragma once
#include "DesignerScenes.h"

namespace chaos {
struct Palette{Colour a,b,bg,panel,ink,muted,line;};
inline Palette palette(int skin,bool wild){
 auto a=Colour(wild?0xffdcff61:0xffffb86d),b=Colour(wild?0xff9065ff:0xffef689f);
 auto bg=Colour(0xff0b0d10).interpolatedWith(wild?b:a,wild?.105f:.012f);
 auto panel=Colour(0xff16191e).interpolatedWith(wild?b:a,wild?.132f:.022f);
 return {a,b,bg,panel,Colour(0xfff3f4f4),Colour(0xffabb1b8),panel.interpolatedWith(Colour(0xffc5ced9),.15f)};
}
inline float noise01(uint32 n){n^=n>>16;n*=0x7feb352du;n^=n>>15;n*=0x846ca68bu;n^=n>>16;return float(n>>8)/16777216.f;}
inline void halo(Graphics& g,float x,float y,float radius,Colour c,float strength){
 ColourGradient grad(c.withAlpha(strength),x,y,c.withAlpha(0.f),x+radius,y,true);
 grad.addColour(.45,c.withAlpha(strength*.29f));g.setGradientFill(grad);
 g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
}
}
