// The hidden lettering is static artwork. Keep its layout out of the animation loop.
 Image riftPrint;
 int printID=-1;
 uint32 printInk=0;
 void drawRiftPrint(Graphics& g,Palette p,int style=1){
   const bool en=!ru();
   const int id=style*2+int(en);
   if(printID!=id||printInk!=p.a.getARGB()){
     printID=id; printInk=p.a.getARGB();
     riftPrint=Image(Image::ARGB,598,326,true);
     Graphics ink(riftPrint);
     ink.addTransform(AffineTransform::translation(-256.f,-92.f));
     for(int j=0;j<2;++j){
       Path path;
       if(style==1){
         const float r=j?102.f:115.f;
         path.addCentredArc(555,222,r,r,0,-1.68f,1.68f,true);
       }else if(style==2){
         const float y=302.f+j*16.f;
         path.startNewSubPath(365,y);
         path.cubicTo(420,y+2,494,y+78,555,y+78);
         path.cubicTo(634,y+78,690,y+14,745,y-10);
       }else{
         if(j==0){
           path.startNewSubPath(276,188);
           path.cubicTo(344,128,366,204,426,155);
           path.quadraticTo(475,118,531,108);
         }else{
           path.startNewSubPath(579,108);
           path.cubicTo(685,123,666,196,742,165);
           path.quadraticTo(797,144,834,189);
         }
       }
       kc::trace(ink,en,j,path,style==3?11.f:13.f,p.a.withAlpha(style==2?.36f:.34f));
     }
   }
   g.drawImageAt(riftPrint,256,92);
 }
 void knob(Graphics& g,int i,Palette p,int skin){
   R a=area(Dials+i);
   int param=i+4;float norm=pr.p[param]->getValue();float value=pr.val(param);
   constexpr float scale[]={1.185f,1.081f,.993f,.667f,.625f};
   float x=a.getX()+60,y=a.getY()+65; const float pi=MathConstants<float>::pi;
   float low=-.78f*pi,high=.78f*pi,t=low+(high-low)*norm;
   auto point=[&](float an,float r){return Pt(x+r*std::sin(an),y-r*std::cos(an));};
   auto col=i==4?p.b:p.a;
   auto arc=[&](float r,float e,C c,float w){Path path;path.addCentredArc(x,y,r,r,0,low,e,true);g.setColour(c);g.strokePath(path,PathStrokeType(w,PathStrokeType::curved,PathStrokeType::rounded));};
   {
   Graphics::ScopedSaveState scaled(g);
   g.addTransform(AffineTransform::scale(scale[i],scale[i],x,y));
   // Visual cues use only the already-normalised control value.
   if(i==0){
     // Fading exposures along the elapsed arc.
     for(int j=1;j<=8;++j){
       const float u=float(j)/9.f;
       const float z=low+(t-low)*u;
       g.setColour(col.withAlpha(.06f+.25f*u));
       g.drawLine({point(z,32),point(z,47+3*u)},2.2f);
     }
     arc(49,t,col.withAlpha(.38f),1.1f);
   }else if(i==1){
     ColourGradient spectrum(p.b.withAlpha(.55f),x-51,y+14,col.brighter(.3f).withAlpha(.65f),x+51,y+14,false);
     spectrum.addColour(.48,p.line);
     Path rim;rim.addCentredArc(x,y,51,51,0,low,high,true);
     g.setGradientFill(spectrum);g.strokePath(rim,PathStrokeType(2.1f));
     auto spot=point(t,49);halo(g,spot.x,spot.y,10,col,.42f);
   }else if(i==2){
     for(int j=1;j<4;++j){
       Path ribbon;
       for(int k=0;k<=96;++k){
         float u=k/96.f;
         auto q=point(low+(high-low)*u,45+j*3+(1+5*norm)*std::sin(u*10*pi+j*.75f));
         if(k)ribbon.lineTo(q);else ribbon.startNewSubPath(q);
       }
       g.setColour(col.withAlpha(.32f-j*.06f));g.strokePath(ribbon,PathStrokeType(1.f));
     }
   }else if(i==3){
     // Receding reverberation, away from the readout.
     for(int j=6;j>=1;--j){
       const float dist=j*(2.f+5.4f*norm);
       const float r=40-dist*.25f;
       g.setColour(col.withAlpha(.34f-j*.045f));
       g.drawEllipse(x-r-dist,y-r+dist*.44f,r*2,r*2,1.4f+j*.66f);
     }
   }else{
     for(int j=1;j<=5;++j){
       const float a0=x-44-j*6.f, h=3+(6-j)*5*norm;
       g.setColour(col.withAlpha(.08f+.48f*norm));
       g.fillRoundedRectangle(a0,y-h,2.3f,2*h,1.f);
     }
   }
   g.setColour(p.bg);g.fillEllipse(x-36,y-33,72,72);
   g.setGradientFill(ColourGradient(p.line.brighter(.05f),x,y-35,p.bg,x,y+32,false));
   g.fillEllipse(x-32,y-32,64,64);g.setColour(p.panel);g.fillEllipse(x-30,y-30,60,60);
   if(skin==3){g.setColour(col.withAlpha(.16f));g.fillEllipse(x-14,y-14,28,28);g.setColour(p.panel);g.fillEllipse(x-11,y-17,24,24);}
   float weight=1.f;
   if(i==0&&pr.index(Processor::Shape))weight=.73f;
   if(i==2&&!pr.index(Processor::Free)&&pr.index(1)==1)weight=.6f;
   arc(38,high,p.line,2.5f);arc(38,t,col.withAlpha(weight),3);
   if(i==3){arc(44,t,col.withAlpha(.64f),1.7f);arc(50,t,col.withAlpha(.42f),1.4f);}
   if(i==2){Path wave;for(int k=0;k<=128;k++){
       float u=k/128.f;auto q=point(low+(high-low)*u,45+(1+5*norm)*std::sin(u*10*pi));
       if(k)wave.lineTo(q);else wave.startNewSubPath(q);}
       g.setColour(col.withAlpha(.64f));g.strokePath(wave,PathStrokeType(1.2f));}
   if(over==Dials+i||drag==param)halo(g,x,y,52,col,.19f);
   for(int m=0;m<=24&&i!=2&&i!=3;m++){
     float u=low+(high-low)*m/24.f;g.setColour((u<t?col:p.muted).withAlpha(m%4==0?.8f:.35f));
     g.drawLine(Line<float>(point(u,43),point(u,i==1?45.f+4.f*std::abs(std::sin(1.37f*m)):m%4==0?47.f:44.5f)),1);
   }
   auto tip=point(t,skin==4?38.f:26.f);
   g.setColour(col);
   if(skin==5){
     Path pointer;pointer.addTriangle(tip,point(t-.27f,10),point(t+.27f,10));g.fillPath(pointer);
     halo(g,tip.x,tip.y,10,col,.65f);
   }else if(skin!=4)g.drawLine(Line<float>(point(t,16),tip),3.f);
   g.setColour(col);float h=skin==4?4.5f:2.2f;g.fillEllipse(tip.x-h,tip.y-h,h*2,h*2);
   }
   float label=x+49*scale[i]+2+(i==1?8:i==2?12:0);
   const char* r[]={"Время","Тембр","Движение","Пространство","Выход"};
   const char* e[]={"Time","Tone","Motion","Space","Output"};
   text(g,tr(r[i],e[i]),{label,y-29,108,25},16,p.ink,Justification::centredLeft,true);
   String v=i==0?(value<1?String(roundToInt(value*1000))+tr(" мс"," ms"):String(value,2)+tr(" с"," s")):
    i==4?(value<=-59.95f?String("MUTE"):String(value,1)+tr(" дБ"," dB")):String(roundToInt(value*100))+"%";
   text(g,v,{label,y-2,108,29},20,col,Justification::centredLeft,true,0,true);
   if(i==0){
     C cc=pr.lockTime||over==26?p.a:p.muted;g.setColour(cc);g.fillRoundedRectangle(140,527,11,8,1.6f);
     Path lock;lock.addCentredArc(pr.lockTime?145.5f:152.f,527,3.5f,5,0,-pi*.55f,pi*.55f,true);g.strokePath(lock,PathStrokeType(1.4f));
     text(g,pr.lockTime?tr("Фикс.","Fixed"):tr("Случайно","Random"),{156,521,78,20},13,cc,Justification::centredLeft);
   }
 }
 int startKey()const{return 12*(pr.octave+1);}
 static bool black(int n){int x=n%12;return x==1||x==3||x==6||x==8||x==10;}
 R keyRect(int k)const{
   auto a=area(Keyboard);int w=0;for(int j=0;j<k;j++)if(!black(j))++w;
   float stride=a.getWidth()/22.f;
   if(black(k))return {a.getX()+stride*(w-.294f),a.getY(),stride*.588f,a.getHeight()*.615f};
   return {a.getX()+stride*w+.9f,a.getY(),stride-1.8f,a.getHeight()};
 }
 int keyAt(Pt pt)const{
   for(int k=0;k<=36;k++)if(black(k)&&keyRect(k).contains(pt))return startKey()+k;
   for(int k=0;k<=36;k++)if(!black(k)&&keyRect(k).contains(pt))return startKey()+k;
   return -1;
 }
 void drawKeys(Graphics& g,Palette p){
   rect(g,{24,575,1072,108},p.panel,12);
   text(g,tr("ОКТАВА","OCTAVE"),{35,589,109,25},13,p.muted,Justification::centred,true,.09f);
   for(int id:{Down,Up}){rect(g,area(id),over==id?p.line:p.bg,6);text(g,id==Down?String::fromUTF8("−"):"+",area(id),22,p.ink);}
   text(g,String(pr.octave.load()),{76,619,27,42},18,p.ink,Justification::centred,true);
   for(int pass=0;pass<2;pass++)for(int k=0;k<=36;k++)if(int(black(k))==pass){
     auto a=keyRect(k);auto note=startKey()+k;bool on=keyDown==note||(pr.lastNote==note&&energy>.018f);
     auto c=pass?C(0xff191d23):C(0xffd7dbe0);
     if(on)c=p.a;
     rect(g,a,c.darker(.28f),4);rect(g,a.withTrimmedBottom(4),c,3.4f);
     if(k%12==0)text(g,"C"+String(note/12-1),a.removeFromBottom(27),13,C(0xff33383f),Justification::centred,true,0,true);
   }
   auto a=area(Stop);if(over==Stop)rect(g,a,p.line,6);
   rect(g,{1044,611,13,13},p.muted,2);
   text(g,tr("СТОП","STOP"),{1017,629,66,20},12,p.muted,Justification::centred,true,.08f);
 }
 void paint(Graphics& g)override{
   int skin=pr.skin,mode=pr.index(1);bool wild=mode==3&&!pr.index(Processor::Free);auto p=palette(skin,wild);uint32_t seed=uint32_t(pr.index(0));
   if(pr.index(Processor::Then)){
     p={C(wild?0xffdb9cbc:0xffabc2db),C(wild?0xff7e86df:0xff9381ad),C(0xff0c1017),C(0xff1a202b),C(0xffe4e7ee),C(0xffa0acbd),C(0xff344053)};
   }
   g.fillAll(p.bg);
   R screen{256,92,598,326};
   if(!library&&g.clipRegionIntersects(screen.toNearestInt())){
     Graphics::ScopedSaveState clip(g);Path outline;outline.addRoundedRectangle(screen,13);g.reduceClipRegion(outline);
     g.fillAll(p.bg.darker(.2f));
     drawDesignerScene(g,screen,3,wild,seed,phase,energy,p.a,p.b);
     g.setGradientFill(ColourGradient(C(0xb0000000),0,418,C(0x00000000),0,347,false));g.fillRect(screen);
     drawRiftPrint(g,p);
     auto label=pr.index(Processor::Free)?tr("СВОБОДНЫЙ ЗВУК","FREE SOUND"):wild?tr("АБСОЛЮТНЫЙ ХАОС","ABSOLUTE CHAOS"):name(mode).toUpperCase();
     text(g,label,{276,377,287,28},14,p.a,Justification::centredLeft,true,.12f);
     auto n=MidiMessage::getMidiNoteName(pr.lastNote,true,true,4);
     text(g,n,{742,377,49,28},15,p.ink,Justification::centredRight,true,0,true);
     for(int i=0;i<9;i++){float h=3+energy*(6+11*std::abs(std::sin(phase*7+i*1.7f)));rect(g,{800.f+i*4,391-h*.5f,2.4f,h},i<energy*10?p.a:p.muted,1);}
   }
   if(library)showBank(g,p);
   help(g,p);
   border(g,screen,wild?p.a.withAlpha(.6f):p.line,13);
   if(g.clipRegionIntersects({0,0,1120,80}))drawHeader(g,p,skin,wild);
   if(g.clipRegionIntersects({24,92,220,326}))drawModes(g,p,mode);
   if(g.clipRegionIntersects({866,92,230,326}))drawBank(g,p);
   if(g.clipRegionIntersects({24,431,1072,131})){
     rect(g,{24,431,1072,131},p.panel,13);
     for(int i=0;i<5;i++){if(i==4){g.setColour(p.line);g.drawVerticalLine(22+215*i,451,542);}knob(g,i,p,skin);}
   }
   if(g.clipRegionIntersects({24,575,1072,108}))drawKeys(g,p);
 }
 void preview(){pr.key(60,2);}
 void mouseMove(const MouseEvent& e)override{
   int h=hit(e.position);if(h==over)return;hover(h,Time::getMillisecondCounterHiRes());
   setMouseCursor(h>=Dials&&h<Dials+5?MouseCursor::UpDownResizeCursor:h<0?MouseCursor::NormalCursor:MouseCursor::PointingHandCursor);repaint();
 }
 void mouseExit(const MouseEvent&)override{hover(-1,0);}
 void switchKey(int n){if(n==keyDown)return;if(keyDown>=0)pr.key(keyDown,0);keyDown=n;if(n>=0)pr.key(n,1);repaint();}
 void mouseDown(const MouseEvent& e)override{
   int h=hit(e.position);if(h<0)return;
   if(h==Lever){drag=Processor::Then;origin=pr.p[drag]->getValue();pr.p[drag]->beginChangeGesture();}
   else if(h>=Styles)choose(h-Styles);
   else if(h>=Dials&&h<Dials+5){drag=h-Dials+4;origin=pr.p[drag]->getValue();pr.p[drag]->beginChangeGesture();}
   else if(h<4)pr.change(1,float(h));
   else if(h<8)pr.change(2,float(h-4));
   else switch(h){
     case Shot:case Hold:pr.change(3,float(h-Shot));break;
     case 28:pr.mutate();preview();break;
     case 29:pr.change(Processor::Free,float(!pr.index(Processor::Free)));library=false;break;
     case Make:pr.generate();preview();break;
     case Listen:preview();break;
     case Stop:pr.kill=true;break;
     case Back:case Forward:if(pr.recall(h==Back?-1:1))preview();break;
     case Style:library=!library;break;
     case 27:library=false;break;
     case Prev:case Next:{int i=selection();choose(i<0?(h==Prev?8:0):(i+(h==Prev?8:1))%9);break;}
     case English:case Russian:pr.lang=(h==English);break;
     case Play:pr.animate=!pr.animate;break;
     case Down:case Up:pr.octave=jlimit(0,6,pr.octave+(h==Down?-1:1));break;
     case 26:pr.lockTime=!pr.lockTime;break;
     case Keyboard:switchKey(keyAt(e.position));break;
     case SeedBox:{
       auto p=palette(pr.skin,pr.index(1)==3);
       edit.setBounds(945,194,129,41);edit.setColour(TextEditor::backgroundColourId,p.bg);edit.setColour(TextEditor::textColourId,p.a);
       edit.setColour(TextEditor::focusedOutlineColourId,p.a);edit.setVisible(true);edit.setText(String(pr.index(0)),false);edit.grabKeyboardFocus();edit.selectAll();break;
     }
   }
   if(h==Play||h==Russian||h==English||h==Down||h==Up||h==26||h==Next||h==Prev||h==Style||h>=Styles)pr.updateHostDisplay(AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
   repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
   if(drag==Processor::Then){if(e.getDistanceFromDragStart()>3)pr.p[drag]->setValueNotifyingHost(e.position.y>=38?1.f:0.f);repaint();}
   else if(drag>=0){float u=origin+float(e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY())/(e.mods.isShiftDown()?1100.f:165.f);
     pr.p[drag]->setValueNotifyingHost(jlimit(0.f,1.f,u));repaint(24,431,1072,131);}
   else if(hit(e.mouseDownPosition)==Keyboard)switchKey(keyAt(e.position));
 }
 void mouseUp(const MouseEvent& e)override{
    if(drag==Processor::Then&&e.getDistanceFromDragStart()<=3)pr.p[drag]->setValueNotifyingHost(e.position.x<773?1-origin:e.position.y>=38?1.f:0.f);
    if(drag>=0){pr.p[drag]->endChangeGesture();drag=-1;}switchKey(-1);}
 void mouseDoubleClick(const MouseEvent& e)override{
   int i=hit(e.position)-Dials+4;
   if(i>=4&&i<=Processor::Output)pr.p[i]->setValueNotifyingHost(pr.p[i]->getDefaultValue());
 }
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& wheel)override{
   int i=hit(e.position)-Dials+4;
   if(i>=4&&i<=Processor::Output){
     auto* a=pr.p[i];a->beginChangeGesture();a->setValueNotifyingHost(jlimit(0.f,1.f,a->getValue()+wheel.deltaY*(e.mods.isShiftDown()?.02f:.15f)));a->endChangeGesture();repaint();
   }
 }
};
struct Editor final:AudioProcessorEditor{
 Panel panel;
 explicit Editor(Processor& p):AudioProcessorEditor(p),panel(p){
   addAndMakeVisible(panel);panel.setSize(1120,706);setResizable(true,true);setResizeLimits(784,494,1792,1130);
   if(auto* lim=getConstrainer())lim->setFixedAspectRatio(1120./706.);
   setSize(1120,706);
 }
 void resized() override{
   float z=jmin(getWidth()/1120.f,getHeight()/706.f);
   panel.setTransform(AffineTransform::scale(z));
 }
 void paint(Graphics& g)override{g.fillAll(C(0xff0b0d10));}
};
inline AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}

