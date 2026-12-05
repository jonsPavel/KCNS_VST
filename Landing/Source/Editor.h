#pragma once
#include "Processor.h"
#include "../../Shared/Trace.h"
namespace landing {
using R=Rectangle<float>;using Pt=Point<float>;using C=Colour;
struct Face final:Component,private Timer {
 Processor& p;
 C bg,panel,line,ink{0xffeee9df},dim{0xffabb3bd},accent,lamp;
 enum {Lever=13,Prev,Library,Next,Generate,Base,Undo,Redo,Play,Lang,Stop,Down,Up,Seed,Reflect,End};
 int hover=-1,drag=-1,key=-1; bool deep=false;
 double since=0;float start=0,energy=0;
 std::array<float,15> last{};int idx=-1,num=-1,language=-1,lastNote=-1;
 TextEditor entry;
 String tr(const char* ru,const char* en)const{return String::fromUTF8(p.lang?en:ru);}
 bool then()const{return p.params[13]->getValue()>=.5f;}
 explicit Face(Processor& pp):p(pp){
   setOpaque(true);palette();startTimerHz(24);addChildComponent(entry);entry.setBounds(788,21,104,42);entry.setInputRestrictions(6,"0123456789");
   entry.setColour(TextEditor::backgroundColourId,bg);entry.setColour(TextEditor::textColourId,ink);entry.setFont(Font(FontOptions(18.f)));entry.setJustification(Justification::centred);
   entry.onReturnKey=[this]{if(entry.getText().isNotEmpty())p.choose(p.current,entry.getText().getIntValue());entry.setVisible(false);repaint();};
   entry.onEscapeKey=entry.onFocusLost=[this]{entry.setVisible(false);};
 }
 ~Face()override{stopTimer();entry.onFocusLost=nullptr;p.stopPreview=true;if(drag>=0)p.params[drag]->endChangeGesture();}
 void palette(){
   bg=C(then()?0xff101319:0xff171817);panel=C(then()?0xff1b202b:0xff242822);line=C(then()?0xff394353:0xff465146);
   accent=C(then()?0xffabc2dd:0xffe6bc87);lamp=C(then()?0xffb5a7d7:0xffb8d3b1);
 }
 void timerCallback()override{
   bool update=false;
   if(((hover>=0&&hover<=13)||hover==Reflect)&&!deep&&Time::getMillisecondCounterHiRes()-since>=5000){deep=true;update=true;}
   for(int i=0;i<=14;i++){auto v=p.params[i]->getValue();if(last[i]!=v){last[i]=v;update=true;}}
   if(update||idx!=p.current||num!=p.seed||language!=p.lang||lastNote!=p.note)repaint();
   idx=p.current;num=p.seed;language=p.lang;lastNote=p.note;
   float old=energy;energy=jmax(p.peak.load(),energy*.82f);
   if(old>.0001f||energy>.0001f)repaint(16,84,391,307);
 }
 void box(Graphics& g,R r,C col,float radius=4){g.setColour(col);g.fillRoundedRectangle(r,radius);}
 void txt(Graphics& g,String s,R r,float size,C col,bool bold=false,int align=Justification::centred){
    g.setColour(col);g.setFont(Font(FontOptions("Segoe UI",size,bold?Font::bold:Font::plain)));g.drawFittedText(s,r.toNearestInt(),align,1,.75f);
 }
 R area(int id)const{
   if(id>=0&&id<12)return {430.f+138*(id%4),109.f+135*(id/4),136,108};
   switch(id){
    case Reflect:return {225,423,67,45};case 12:return {296,397,98,105};case Lever:return {29,405,201,84};
    case Prev:return {176,20,36,44};case Library:return {218,14,340,56};case Next:return {564,20,36,44};
    case Generate:return {615,20,157,44};case Seed:return {788,21,104,42};case Lang:return {911,20,69,44};
    case Base:return {17,565,102,55};case Undo:return {125,565,38,55};case Redo:return {168,565,38,55};
    case Play:return {219,565,96,55};case Stop:return {321,565,63,55};
    case Down:return {399,565,33,55};case Up:return {464,565,33,55};
   }return {};
 }
 int hit(Pt pt)const{for(int i=0;i<End;i++)if(area(i).contains(pt))return i;return -1;}
 void button(Graphics& g,int id,String s,bool on=false,bool enabled=true){
   auto r=area(id);box(g,r,on?(hover==id?accent.brighter():accent):hover==id?line:panel);
   txt(g,s,r.reduced(3),16,on?bg:enabled?ink:dim.withAlpha(.48f),true);
 }
 #include "Imprint.inc"
 #include "Mural.inc"
 void dial(Graphics& g,int i){
    static const char* ru[]={"Биения","Металл","Шорох","Изгиб","Пульс","Дрейф","Атака","Хвост","Тон","Нагрев","Эхо","Объём","Выход"};
    static const char* en[]={"Beating","Metal","Noise","Bend","Pulse","Drift","Attack","Release","Tone","Drive","Echo","Space","Output"};
    auto r=area(i);float x=r.getCentreX(),y=r.getY()+54,v=p.params[i]->getValue();auto col=i>=4&&i<8?lamp:accent;
    if(hover==i||drag==i)box(g,r.reduced(3),col.withAlpha(.08f));
    txt(g,tr(ru[i],en[i]),r.withHeight(20),16,ink,true);
    #include "Scale.inc"
    float rad=radius[i],w=i<12?weight[bank[p.current].family+8*int(then())][i]:.65f;
    auto point=[&](float a,float d){return Pt{x+d*std::sin(a),y-d*std::cos(a)};};
    auto arc=[&](float a,float z,float d,C c,float thick){Path path;path.addCentredArc(x,y,d,d,0,a,z,true);g.setColour(c);g.strokePath(path,PathStrokeType(thick,PathStrokeType::curved,PathStrokeType::rounded));};
    const float angle=-2.46f+4.92f*v;
    float track=rad+3;
    imprint(g,i,x,y,rad,v,col);
    arc(-2.46f,2.46f,track,line.brighter(.12f),2);
    arc(-2.46f,angle,track,col.withAlpha(.54f+.46f*w),1.45f+1.7f*w);
    g.setGradientFill(ColourGradient(line.brighter(.12f),x,y-rad,bg,x,y+rad,false));g.fillEllipse(x-rad,y-rad,2*rad,2*rad);
    g.setColour(col);g.drawLine(Line<float>(point(angle,rad*.43f),point(angle,rad-2)),2.4f);
    txt(g,String(roundToInt(v*100))+"%",r.withTrimmedTop(82).withHeight(20),15,col,true);
 }
 void scene(Graphics& g){
   Graphics::ScopedSaveState save(g);g.reduceClipRegion(17,84,389,306);g.setOrigin(17,84);
   auto dark=bg.darker(.64f);
   auto poly=[&](C c,std::initializer_list<Pt> pts){Path path;bool first=true;for(auto q:pts){if(first)path.startNewSubPath(q);else path.lineTo(q);first=false;}path.closeSubPath();g.setColour(c);g.fillPath(path);};
   g.setGradientFill(ColourGradient(line,186,84,dark,186,311,false));g.fillRect(0,0,389,306);
   poly(panel,{{0,0},{123,36},{123,198},{0,306}});poly(bg,{{389,0},{267,36},{267,198},{389,306}});
   poly(dark,{{0,0},{389,0},{267,36},{123,36}});
   g.setColour(line);for(int i=0;i<5;i++)g.drawLine(0,16.f+i*4,123,42.f+i*2,1);
   float level=jmin(1.f,energy*3);
   C light=lamp.interpolatedWith(ink,.26f+.54f*level);
   g.setGradientFill(ColourGradient(light.withAlpha(.2f+level*.21f),193,107,light.withAlpha(0.f),325,138,true));g.fillRect(0,0,389,237);
   g.setColour(dark);g.fillRect(143,53,101,115);
   Random rnd(736556);
   for(int i=0;i<3;i++)for(int j=0;j<2;j++){
     int x=148+i*31,y=58+j*55;
     g.setGradientFill(ColourGradient(light,x,y,accent.darker(.32f),x,y+50,false));g.fillRect(x,y,28,50);
     for(int k=0;k<15;k++){g.setColour(dark.withAlpha(.18f));g.drawVerticalLine(x+rnd.nextInt(28),float(y+rnd.nextInt(30)),float(y+38+rnd.nextInt(12)));}
     if(j){g.setColour(line);g.fillRect(x,y+28+i*2,28,22-2*i);g.setColour(light);for(int t=0;t<3;t++)g.fillRect(x+3+7*t,y+36+rnd.nextInt(5),3,4);}
   }
   g.setColour(bg);g.fillRect(137,166,113,4);
   for(int i=0;i<9;i++){
     float y=186.f+7*i+.71f*i*i,h=7.71f+1.42f*i,x=126.f-11*i,w=116.f+22*i;
     poly(line,{{x,y},{x+w,y},{x+w+11,y+h*.26f},{x-11,y+h*.26f}});
     g.setColour(dark);g.fillRect(x-11,y+h*.26f,w+22,h*.74f);
     g.setColour(accent.withAlpha(.23f));g.drawLine(x-11,y+h*.26f,x+w+11,y+h*.26f,1.2f);
   }
   graffiti(g);
   for(int side=0;side<2;side++){
     float a=side?242.f:126.f,b=side?381.f:-13.f;
     g.setColour(dark);for(int i=0;i<12;i++){float f=i/11.f;g.drawLine(a+(b-a)*f,140+49*f,a+(b-a)*f,188+154*f,2+f*3);}
     g.drawLine(a,140,b,189,7);g.setColour(line.brighter(.27f));g.drawLine(a,137,b,186,1.8f);
   }
   for(int i=0;i<1900;i++){g.setColour((i&1?ink:bg).withAlpha(.08f));g.fillRect(rnd.nextInt(389),rnd.nextInt(306),1,1);}
   txt(g,"05",{284,53,70,64},47,dim.withAlpha(.36f),true);
   g.setColour(dark.withAlpha(.8f));g.fillRect(0,277,389,29);
   for(int i=0;i<61;i++){g.setColour(i<level*61?accent:line);g.fillRect(13+6*i,289,4,5);}
 }
#include "Interaction.inc"
};
struct Editor final:AudioProcessorEditor{
 Face face;
 explicit Editor(Processor& p):AudioProcessorEditor(p),face(p){
   addAndMakeVisible(face);face.setSize(1000,640);setResizable(true,true);setResizeLimits(750,480,1750,1120);
   if(auto* lim=getConstrainer())lim->setFixedAspectRatio(1000./640.);setSize(1000,640);}
 void resized()override{face.setTransform(AffineTransform::scale(jmin(getWidth()/1000.f,getHeight()/640.f)));}
 void paint(Graphics& g)override{g.fillAll(face.bg);}
};
inline AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
