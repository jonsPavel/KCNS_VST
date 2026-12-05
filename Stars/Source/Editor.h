#pragma once
#include "Processor.h"
#include "../../Shared/Trace.h"
#include "Help.h"
namespace prism {
using R=Rectangle<float>;using Pt=Point<float>;using C=Colour;
struct Face final:Component,private Timer{
 Processor& p;
 C bg{0xff0c1019},panel{0xff171e2c},line{0xff2e394b},ink{0xfff2f6ff},muted{0xffa4b2cb},a{0xff64ead3},b{0xffc7a2ff},c{0xffffbc72},blue{0xff7cbcff};
 enum{Lever=29,Prev=30,Library,Next,Generate,Base,Undo,Redo,Play,Lang,Stop,Down,Up,Seed,Close,Cat=50,Slot=70};
 int order[29]={0,2,7,9,1,3,4,8,10,11,12,20,5,6,17,18,19,13,14,15,16,21,22,23,24,25,26,27,28};
 const char* ruNames[29]={"Волна A","Волна B","Баланс","Интервал","Тонко","Унисон","Разброс","Суб","Шум","FM","Срез","Резонанс","Огиб.","Атака","Спад","Уровень","Релиз","Частота","Фильтр","Волны","Драйв","Хорус","Дилей","Время","Возврат","Реверб","Размер","Глушение","Выход"};
 const char* enNames[29]={"Wave A","Wave B","Balance","Semitone","Fine","Unison","Detune","Sub","Noise","FM","Cutoff","Res","Env","Attack","Decay","Sustain","Release","Rate","Filter","Scan","Drive","Chorus","Delay","Time","Feedback","Reverb","Size","Damping","Output"};
 bool browse=false,deep=false;int cat=0,hover=-1,drag=-1,key=-1;double since=0;
 float start=0,energy=0;Values last{};int lastN=-1,lastIdx=-1,lastLang=-1,lastSeed=-1;
 bool then()const{return p.params[Lever]->getValue()>=.5f;}
 bool wasThen=false;
 void palette(){
   bool t=then();
   bg=C(t?0xff0c0f17:0xff101714); panel=C(t?0xff191f2c:0xff202a27);
   line=C(t?0xff38445b:0xff404e46); muted=C(t?0xffa1b0ca:0xffb2beb5);
   a=C(t?0xffb9c9e9:0xffecca98);b=C(t?0xffb8a8ce:0xff9fd4c6);
   c=C(t?0xffc9a6ae:0xffe8a992);blue=C(t?0xff90b9ce:0xffabcda0);
 }
 TextEditor entry;
 explicit Face(Processor& pp):p(pp){
   palette();setOpaque(true);startTimerHz(24);addChildComponent(entry);entry.setBounds(820,86,116,39);entry.setInputRestrictions(6,"0123456789");
   entry.setColour(TextEditor::backgroundColourId,bg);entry.setColour(TextEditor::textColourId,a);entry.setFont(Font(FontOptions(19.f)));entry.setJustification(Justification::centred);
   entry.onReturnKey=[this]{if(entry.getText().isNotEmpty())p.choose(p.current,entry.getText().getIntValue());entry.setVisible(false);repaint();};
   entry.onEscapeKey=entry.onFocusLost=[this]{entry.setVisible(false);};
 }
 ~Face()override{stopTimer();entry.onFocusLost=nullptr;p.stopPreview=true;if(drag>=0)p.params[drag]->endChangeGesture();}
 String tr(const char* ru,const char* en)const{return String::fromUTF8(p.lang?en:ru);}
 String title(int i){
   if(then()){if(i==10)return tr("Пепел звезды","Star Ash");if(i==28)return tr("Отбой","Last Call");if(i==44)return tr("Щель под дверью","Under the Door");}
   return tr(bank[i].nameRu,bank[i].nameEn);}
 String category(int i){return tr(bank[i].categoryRu,bank[i].categoryEn);}
 String info(int i){
   if(then()){if(i==10)return tr("Высокий голос растворяется в холодном зале.","An upper voice fades into a cold hall.");if(i==28)return tr("Короткий октавный сигнал за стеной.","A short octave call behind the wall.");if(i==44)return tr("Пульсация квинты и глухой ответ из коридора.","A pulsing fifth and a muted reply from the hall.");}
   return tr(bank[i].infoRu,bank[i].infoEn);}
 void timerCallback()override{
   bool update=wasThen!=then();wasThen=then();
   if(hover>=0&&hover<=Lever&&!deep&&Time::getMillisecondCounterHiRes()-since>=5000){deep=true;update=true;}
   auto v=p.values();int n=p.note,i=p.current,l=p.lang,s=p.seed;
   if(update||last!=v||lastN!=n||lastIdx!=i||lastLang!=l||lastSeed!=s)repaint();
   float old=energy;energy=jmax(p.peak.load(),energy*.79f);
   if(energy>.001f||old>.001f)repaint(16,680,1168,91);
   last=v;lastN=n;lastIdx=i;lastLang=l;lastSeed=s;
 }
 void box(Graphics& g,R r,C col,float radius=8){g.setColour(col);g.fillRoundedRectangle(r,radius);}
 void txt(Graphics& g,String s,R r,float size,C col,bool bold=false,int align=Justification::centred){
    g.setColour(col);g.setFont(Font(FontOptions("Segoe UI",size,bold?Font::bold:Font::plain)));
    g.drawFittedText(s,r.toNearestInt(),align,1,.73f);
 }
 R area(int id)const{
   if(id>=0&&id<29){
     for(int j=0;j<29;j++)if(order[j]==id){
       int row=j<12?0:1;int col=j<12?j/4:j<17?0:j<21?1:2;
       int k=j<12?j%4:j<17?j-12:j<21?j-17:(j-21)%4;
       float w=row&&col==0?74.f:93.f;
       return {25.f+392*col+k*w,j>=21?(j<25?422.f:519.f):row?514.f:272.f,w,96};
     }
   }
   if(id>=Cat&&id<Cat+16)return {42.f+((id-Cat)/8)*219,198.f+((id-Cat)%8)*48,209,43};
   if(id>=Slot&&id<Slot+3)return {494,199.f+(id-Slot)*126,655,114};
   switch(id){
    case Lever:return {209,11,103,60};case Prev:return {319,17,38,48};case Library:return {359,10,310,60};case Next:return {670,17,38,48};
    case Generate:return {728,17,197,48};case Base:return {934,17,100,48};
    case Lang:return {1100,17,78,48};case Play:return {1042,17,51,48};
    case Seed:return {820,86,116,39};case Undo:return {951,86,44,39};case Redo:return {1059,86,44,39};case Stop:return {1113,86,66,39};
    case Down:return {22,716,40,40};case Up:return {85,716,40,40};case Close:return {1100,145,55,45};
   }return {};
 }
 int hit(Pt t)const{
   if(browse&&t.y>=138&&t.y<626){if(area(Close).contains(t))return Close;
     for(int i=Cat;i<Slot+3;i++)if(area(i).contains(t))return i;return -1;}
   for(int i=0;i<Close;i++)if(area(i).contains(t))return i;
   return -1;
 }
 void button(Graphics& g,int i,String s,bool active=false){
   auto r=area(i);box(g,r,active?(hover==i?a.brighter():a):hover==i?line:panel,7);
   txt(g,s,r.reduced(3),i==Generate?18:16,active?bg:ink,true);
 }
 String value(int i,float v){
   auto secs=[](float t){return t<1?String(roundToInt(t*1000))+" ms":String(t,2)+" s";};
   switch(i){
    case 3:return String(roundToInt(v*48)-24)+" st";case 4:return String(roundToInt(v*100)-50)+" ct";
    case 5:return String(1+roundToInt(v*4));case 6:return String(roundToInt(40*v))+" ct";
    case 10:{float f=30*std::pow(600.f,v);return f<1000?String(roundToInt(f))+" Hz":String(f/1000,1)+" kHz";}
    case 13:return secs(.002f+4*v*v);case 14:return secs(.01f+3*v*v);case 16:return secs(.015f+6*v*v);
    case 17:return String(.05f+15*v*v,2)+" Hz";case 23:return secs(.04f+.71f*v);
    case 26:return secs(.38f+6.1f*v*v);case 28:return v==0?"Mute":String(Decibels::gainToDecibels(v/.7f),1)+" dB";
    default:return String(roundToInt(100*v))+"%";
   }
 }

 #include "Starlight.inc"
 void dial(Graphics& g,int i,float v,C col){
    auto r=area(i); float x=r.getCentreX(),y=r.getY()+46;
    constexpr float diam[]={31,30,44,37,30,43,37,36,29,38,39,30,24,44,36,43,37,23,24,32,24,31,30,22,22,38,24,23,31};
    float rad=.5f*diam[i]; if(rad>18)rad=18+(rad-18)*.5f;
    auto patch=p.values();
    float activity=1;
    if(i==0)activity=1-patch[2];
    if(i==1||i==3||i==4)activity=jmin(1.f,patch[2]+patch[9]);
    if(i==6)activity=patch[5]>.124f?1.f:0.f;
    if(i==17)activity=jmin(1.f,(patch[18]+patch[19])*3);
    if(i==23||i==24)activity=jmin(1.f,patch[22]*3);
    if(i==26||i==27)activity=jmin(1.f,patch[25]*3);
    if(hover==i||drag==i)box(g,r.reduced(2),col.withAlpha(.09f),7);
    txt(g,tr(ruNames[i],enNames[i]),r.translated(0,-3).withHeight(18),15,ink,true);
    auto arc=[&](float radius,float angle,C co,float width){Path z;z.addCentredArc(x,y,radius,radius,0,-2.46f,angle,true);g.setColour(co);g.strokePath(z,PathStrokeType(width,PathStrokeType::curved,PathStrokeType::rounded));};
    float angle=-2.46f+4.92f*v;
    C rim=col.withAlpha(.45f+.55f*activity);
    imprint(g,i,v,x,y,rad,rim);
    arc(rad,2.46f,line.brighter(.12f),2.f);arc(rad,angle,rim,2.2f);
    if(i>=21&&i<=27){arc(rad+3,angle,rim.withMultipliedAlpha(.36f),1);}
    else if(i>=17&&i<=19){
        Path z;for(int n=0;n<=60;n++){float theta=-2.46f+4.92f*n/60,t=rad+3.8f+1.45f*std::sin(n*.52f);
         Pt pt(x+t*std::sin(theta),y-t*std::cos(theta));if(n)z.lineTo(pt);else z.startNewSubPath(pt);}
        g.setColour(rim.withMultipliedAlpha(.6f));g.strokePath(z,PathStrokeType(1));
    }else{
      for(int n=0;n<=16;n++){
        float theta=-2.46f+4.92f*n/16.f,s=std::sin(theta),c0=std::cos(theta);
        float len=(i>=13||i==3||i==4)?(n%4==0?3.8f:1.35f):1.f+3.f*std::abs(std::sin(n*1.16f));
        g.setColour(rim.withMultipliedAlpha(.55f));g.drawLine(x+(rad+2)*s,y-(rad+2)*c0,x+(rad+2+len)*s,y-(rad+2+len)*c0,1);
      }
    }
    float core=rad-3.25f;
    g.setGradientFill(ColourGradient(line,x,y-core,bg,x,y+core,false));g.fillEllipse(x-core,y-core,2*core,2*core);
    g.setColour(col);g.drawLine(x+core*.33f*std::sin(angle),y-core*.33f*std::cos(angle),x+core*.92f*std::sin(angle),y-core*.92f*std::cos(angle),2.f);
    txt(g,value(i,v),r.withTrimmedTop(76).withHeight(19),15,col,true);
 }
 void graph(Graphics& g,int k,Values& v,C col){
    float x=30+392*(k%3),y=k<3?181:425;
    R r{x,y,356,82};box(g,r,bg,5); Graphics::ScopedSaveState plotClip(g);g.reduceClipRegion(r.toNearestInt());g.setColour(line.withAlpha(.55f));
    for(int j=1;j<8;j++)g.drawVerticalLine(int(x+44.5f*j),y+2,y+80);
    for(int j=1;j<4;j++)g.drawHorizontalLine(int(y+20*j),x,x+356);
    auto linePath=[&](Path& path,C color,float width){g.setColour(color);g.strokePath(path,PathStrokeType(width,PathStrokeType::curved,PathStrokeType::rounded));};
    Random sky(721+k);for(int j=0;j<68;j++){
       float u=x+3+350*sky.nextFloat(),v0=y+3+76*sky.nextFloat(),size=sky.nextFloat()*1.3f+.55f;
       g.setColour(col.withAlpha(.14f+sky.nextFloat()*.37f));g.fillEllipse(u,v0,size,size);}
    if(k==4){
      float peak=x+14+v[13]*77,d=peak+14+v[14]*69,end=x+341-v[16]*78,h=y+71-60*v[15];
      Path z;z.startNewSubPath(x+6,y+71);z.lineTo(peak,y+10);z.quadraticTo(peak+4,h,d,h);z.lineTo(end,h);z.quadraticTo(end+9,y+71,x+350,y+71);linePath(z,col,2.3f);
      for(auto q:{Pt(peak,y+10),Pt(d,h),Pt(end,h)})g.fillEllipse(q.x-3,q.y-3,6,6);
    }else for(int j=k<2?8:0;j>=0;j--){
      Path z;for(int t=0;t<=340;t++){
        float u=t/340.f,f=0;
        if(k<2)f=41+(j?(j-4)*4:0)-Synth::wave(j?float(j-1)/7:v[k],u)*(j?17:29);
        if(k==2){float d=(u-v[10])*17;f=16+53/(1+std::exp(-d))-12*v[11]*std::exp(-d*d);}
        if(k==3)f=41-std::sin(u*6.283185f*(1+v[17]*3))*(9+20*v[18]);
        if(!t)z.startNewSubPath(x+8,y+f);else z.lineTo(x+8+t,y+f);
      }linePath(z,j?col.withAlpha(.19f):col,j?1.f:2.2f);
    }
 }
#include "Face.inc"



