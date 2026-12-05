#pragma once
#include "Processor.h"
#include "Scenes.h"
#include "../../Shared/Trace.h"
namespace chaos {
using R=juce::Rectangle<float>;
using Pt=juce::Point<float>;
using C=juce::Colour;
struct Panel final:Component,private Timer {
 Processor& pr;

 TextEditor edit;
 enum { Prev=8,Next,Make,Listen,Back,Forward,Russian,English,Play,Stop,Down,Up,Shot,Hold,SeedBox,Style,Keyboard,Dials=30,Lever=35,Styles=40 };
 int over=-1,drag=-1,keyDown=-1;
 float origin=0,phase=0,energy=0;
 double clock=0;
 Processor::Snap last{};
 int look=-1,local=-1,oct=-1;
 bool anim=false;
 explicit Panel(Processor& p):pr(p){
   setOpaque(true);addChildComponent(edit);edit.setInputRestrictions(6,"0123456789");edit.setJustification(Justification::centred);
   edit.setFont(Font(FontOptions("Consolas",24,Font::bold)));edit.setSelectAllWhenFocused(true);
   edit.onReturnKey=[this]{commit();};edit.onFocusLost=[this]{commit();};edit.onEscapeKey=[this]{edit.setVisible(false);};
   clock=Time::getMillisecondCounterHiRes();startTimerHz(25);
 }
 ~Panel()override{stopTimer();edit.onFocusLost=nullptr;pr.clearKeys=true;if(drag>=0)pr.p[drag]->endChangeGesture();}
 bool ru()const{return pr.lang.load()==0;}
 String tr(const char* a,const char* b)const{return String::fromUTF8(ru()?a:b);}
 String name(int i)const{
   static const char* r[]={"Субтрактивный","Модальный","Решётка","Абсолютный хаос"};
   static const char* e[]={"Subtractive","Modal","Lattice","Absolute Chaos"};
   return tr(r[i],e[i]);
 }
#include "Rift.inc"
 void commit(){
   if(!edit.isVisible())return;
   int v=edit.getText().getIntValue();edit.setVisible(false);
   if(v>0&&v!=pr.index(0)){pr.generate(v);repaint();}
 }
 void timerCallback() override{
   double t=Time::getMillisecondCounterHiRes();float dt=float(jlimit(0.,.12,(t-clock)*.001));clock=t;tickHelp(t);
   auto s=pr.snapshot();int skin=pr.skin,lang=pr.lang,o=pr.octave;bool an=pr.animate;
   bool changed=last!=s||skin!=look||lang!=local||oct!=o||an!=anim;
   last=s;look=skin;local=lang;oct=o;anim=an;
   float old=energy;energy=jmax(.75f*energy,jmin(1.f,pr.level.load()*3.9f));
   if(an)phase+=dt*(.62f+pr.val(6)*.86f);
   if(changed)repaint();
   else{
     if(an&&!library&&isShowing())repaint(255,91,600,328);
     if(std::abs(old-energy)>.005f||energy>.015f)repaint(148,574,952,108);
   }
 }
 R area(int id)const{
   if(id==28)return {879,311,151,42};
   if(id==29)return {36,99,196,33};
   if(id>=0&&id<8&&pr.index(Processor::Free)&&!library)return {};
   if(id==26)return {135,519,100,31};
   if(id>=0&&id<4)return {36.f,138.f+49*id,196,43};
   if(id>=4&&id<8)return {36.f+(id-4)*50,366,46,37};
   if(id>=Dials&&id<Dials+5)return {24.f+(id-Dials)*215.f,431,212,131};
   if(id==25)return {212,9,166,57};if(id==Lever)return {726,8,156,61};
   if(id==27&&library)return {795,100,45,43};
   if(library&&id>=Styles&&id<Styles+9)return {426.f+(id-Styles)%3*134,181.f+(id-Styles)/3*57,126,49};
   switch(id){
    case Prev:return {409,16,40,43};case Next:return {675,16,40,43};
    case Style:return {451,11,222,55};
    case Russian:return {968,22,51,34};case English:return {1019,22,51,34};
    case Play:return {901,20,44,38};
    case Shot:return {879,135,101,38};case Hold:return {982,135,101,38};
    case Make:return {879,250,204,53};case Listen:return {1036,311,47,42};
    case Back:return {879,364,44,40};case Forward:return {1039,364,44,40};
    case Down:return {35,622,41,36};case Up:return {103,622,41,36};
    case Stop:return {1018,602,65,50};case SeedBox:return {879,188,204,53};
    case Keyboard:return {161,589,841,80};
   }return {};
 }
 int hit(Pt a)const{for(int i=0;i<49;i++)if(area(i).contains(a)&&!(i>=4&&i<=7&&pr.index(1)!=3))return i;return -1;}
 void text(Graphics& g,String s,R r,float sz,C c,int align=Justification::centred,bool bold=false,float track=0.f,bool mono=false){
   auto f=Font(FontOptions(mono?"Consolas":"Segoe UI",sz,bold?Font::bold:Font::plain)).withExtraKerningFactor(track);
   g.setFont(f);g.setColour(c);g.drawText(s,r,align,false);
 }
 void rect(Graphics& g,R r,C c,float radius=9){g.setColour(c);g.fillRoundedRectangle(r,radius);}
 void border(Graphics& g,R r,C c,float radius=9){g.setColour(c);g.drawRoundedRectangle(r.reduced(.5f),radius,1);}
 void arrow(Graphics& g,R r,C c,bool right){
   auto x=r.getCentreX(),y=r.getCentreY();float k=right?1.f:-1.f;
   g.setColour(c);Path a;a.startNewSubPath(x-3*k,y-6);a.lineTo(x+3*k,y);a.lineTo(x-3*k,y+6);g.strokePath(a,PathStrokeType(1.8f));
 }
 void orbit(Graphics& g,float x,float y,float r,C c,int count,float rot){
   g.setColour(c);
   for(int i=0;i<count;i++){
     Path a;a.addEllipse(-r,-r*.39f,r*2,r*.78f);
     g.strokePath(a,PathStrokeType(1.35f),AffineTransform::rotation(rot+MathConstants<float>::pi*i/count).translated(x,y));
   }
   g.fillEllipse(x-2.1f,y-2.1f,4.2f,4.2f);
 }
 void drawHeader(Graphics& g,Palette p,int skin,bool wild){
   orbit(g,50,38,22,p.a,wild?6:3,.19f);
   text(g,tr("ХАОС","CHAOS"),{87,10,194,53},37,p.ink,Justification::centredLeft,true,.105f);
   {
     Graphics::ScopedSaveState signature(g);
     const float x=ru()?211.f:245.f;

   Path tag;
   String strokes="m 7 21 l 18 1 m 8 16 l 30 4 m 8 16 l 26 19 m 24 16 l 28 10 m 30 7 l 31 6 m 30 17 l 42 0 m 36 16 l 48 1 m 42 16 l 47 10 m 50 6 l 52 4 m 49 16 l 54 10 52 15 62 10 61 15 67 13 m 76 10 q 70 9 66 16 l 76 11 56 29 83 14 m 97 4 q 90 0 81 14 q 80 19 96 11 m 96 17 l 105 3 106 14 118 0 m 137 2 q 107 11 127 10 q 144 10 115 21";
   tag.restoreFromString(strokes);g.setColour(p.muted.withAlpha(.75f));g.strokePath(tag,PathStrokeType(1.25f),AffineTransform::scale(.79f).translated(x,17));
    }
   for(int id:{Prev,Next,Play})if(over==id)rect(g,area(id),p.line,7);
   arrow(g,area(Prev),p.ink,false);arrow(g,area(Next),p.ink,true);
   headerBank(g,p);
   auto h=area(Play);g.setColour(pr.animate?p.muted:p.a);
   if(pr.animate){for(int i:{-1,1})g.fillRoundedRectangle(h.getCentreX()+i*4-1.5f,32.f,3.f,14.f,1.f);}
   else {Path a;a.addTriangle(917,31,917,47,930,39);g.fillPath(a);}
   rect(g,{966,20,106,38},p.panel,9);border(g,{966,20,106,38},p.line,9);
   for(int i:{Russian,English}){
     bool on=ru()==(i==Russian);if(on)rect(g,area(i),p.line,7);
     text(g,i==Russian?"RU":"EN",area(i),15,on?p.ink:over==i?p.a:p.muted,Justification::centred,true);
   }
   g.setColour(p.line);g.drawHorizontalLine(77,24,1096);
 }
 void drawModes(Graphics& g,Palette p,int mode){
   rect(g,{24,92,220,326},p.panel,13);
   bool free=pr.index(Processor::Free);
   rect(g,area(29),over==29?p.line:p.bg,7);
   text(g,free?tr("Свободный звук  ↔","Free sound  ↔"):tr("Синтез  ↔","Synth  ↔"),area(29),16,p.a,Justification::centred,true);
   if(free&&!library){
     text(g,tr("01   Выбери время","01   Set the time"),{42,157,192,34},18,p.ink,Justification::centredLeft,true);
     text(g,tr("02   Создай звук","02   Generate"),{42,206,192,34},18,p.ink,Justification::centredLeft,true);
     text(g,tr("03   Измени слегка","03   Mutate gently"),{42,255,192,34},18,p.ink,Justification::centredLeft,true);
     g.setColour(p.line);g.drawHorizontalLine(316,40,228);
     text(g,tr("От шороха до удара.","From rustle to impact."),{42,334,186,26},16,p.a,Justification::centredLeft,true);
     text(g,tr("От импульса до волны.","From pulse to wave."),{42,362,186,26},16,p.muted,Justification::centredLeft);
     return;
   }
   for(int i=0;i<4;i++){
     bool on=i==mode;auto r=area(i);
     if(on||over==i)rect(g,r,on?p.a.withAlpha(.115f):p.line.withAlpha(.62f),8);
     if(on)border(g,r,p.a.withAlpha(.45f),8);
     text(g,"0"+String(i+1),r.removeFromLeft(41),15,on?p.a:p.muted,Justification::centred,true,0,true);
     text(g,name(i),r,ru()?16.f:17.f,on?p.a:p.ink,Justification::centredLeft,true);
   }
   g.setColour(p.line);g.drawHorizontalLine(337,40,228);
   if(mode==3){
     text(g,tr("ИСТОЧНИК","SOURCE"),{42,339,190,26},12.8f,p.muted,Justification::centredLeft,true,.09f);
     for(int i=0;i<4;i++){bool on=pr.index(2)==i;auto a=area(i+4);rect(g,a,on?p.a:over==i+4?p.line:p.bg,7);
       text(g,i==3?tr("Авто","Auto"):"0"+String(i+1),a,15,on?p.bg:p.ink,Justification::centred,true);}
   }else{
     const char* a[]={"Осцилляторы и фильтр","Резонансы и затухание","Порядок из случайности"};
     const char* b[]={"Oscillators and filter","Resonance and decay","Order from randomness"};
     const char* c[]={"Пульс, бас, лид","Металл, стекло, струны","Орбиты и обертоны"};
     const char* d[]={"Pulse, bass, lead","Metal, glass, strings","Orbits and overtones"};
     text(g,tr(a[mode],b[mode]),{42,346,191,26},15,p.ink,Justification::centredLeft,true);
     text(g,tr(c[mode],d[mode]),{42,372,190,25},15,p.muted,Justification::centredLeft);
   }
 }
 void drawBank(Graphics& g,Palette p){
   rect(g,{866,92,230,326},p.panel,13);
   text(g,tr("ОГИБАЮЩАЯ","ENVELOPE"),{884,101,200,32},14,p.muted,Justification::centredLeft,true,.105f);
   rect(g,{877,133,208,42},p.bg,9);
   for(int j=0;j<2;j++){auto a=area(Shot+j);bool on=pr.index(3)==j;
     if(on||over==Shot+j)rect(g,a,on?p.line:p.panel,7);
     text(g,j?tr("Удержание","Sustain"):tr("Ваншот","One-shot"),a,15.5f,on?p.a:p.muted,Justification::centred,true);}
   rect(g,area(SeedBox),p.bg,8);
   text(g,tr("ЗЕРНО","SEED"),{890,189,67,51},13,p.muted,Justification::centredLeft,true,.07f);
   text(g,String(pr.index(0)).paddedLeft('0',6),{947,188,121,53},25,over==SeedBox?p.a:p.ink,Justification::centredRight,true,.065f,true);
   rect(g,area(Make),over==Make?p.a.brighter(.16f):p.a,9);
   int x=ru()?926:920;
   g.setColour(p.bg);g.drawRoundedRectangle(float(x-10),266,20,20,4,1.7f);
   for(auto u:{-5,5})for(auto v:{-5,5})g.fillEllipse(x+u-1.6f,276+v-1.6f,3.2f,3.2f);
   g.fillEllipse(x-1.6f,274.4f,3.2f,3.2f);
   text(g,tr("Создать","Generate"),{937,250,120,52},21,p.bg,Justification::centred,true);
   if(over==Listen)rect(g,area(Listen),p.line,8);border(g,area(Listen),p.line,8);
   Path t;t.addTriangle(1054,325,1054,339,1066,332);g.setColour(p.a);g.fillPath(t);
   rect(g,area(28),over==28?p.line:p.bg,8);
   text(g,tr("Слегка изменить","Mutate"),area(28),16,p.ink,Justification::centred,true);
   auto [pos,total]=pr.cursor();
   for(int id:{Back,Forward}){bool enabled=id==Back?pos>0:pos<total-1;
     if(enabled&&over==id)rect(g,area(id),p.line,7);
     arrow(g,area(id),enabled?p.ink:p.muted.withAlpha(.32f),id==Forward);}
   text(g,tr("ИСТОРИЯ","HISTORY"),{929,361,104,19},12,p.muted,Justification::centred,true,.1f);
   text(g,String(pos+1)+" / "+String(total),{923,380,116,24},16,p.ink,Justification::centred,true,0,true);
 }

#include "Panel.inc"
