void browser(Graphics& g){
   box(g,{17,136,1166,483},panel,13);
   txt(g,tr("СЕМЕЙСТВА","FAMILIES"),{43,147,409,36},17,a,true,Justification::centredLeft);
   txt(g,category(cat*3),{496,147,582,36},23,ink,true,Justification::centredLeft);
   button(g,Close,"X");
   for(int i=0;i<16;i++){
     auto r=area(Cat+i);box(g,r,cat==i?a:hover==Cat+i?line:bg,6);
     txt(g,category(i*3),r.reduced(14,1),18,cat==i?bg:ink,true,Justification::centredLeft);
   }
   for(int i=0;i<3;i++){
     int j=cat*3+i;auto r=area(Slot+i);bool on=p.current==j;box(g,r,hover==Slot+i?line:bg);
     if(on)box(g,r.withWidth(4),a,2);
     txt(g,title(j),r.reduced(19,8).withHeight(32),22,on?a:ink,true,Justification::centredLeft);
     txt(g,info(j),r.reduced(19,0).withTrimmedTop(41).withHeight(25),16,muted,false,Justification::centredLeft);
     auto s=bank[j].patch;
     txt(g,"A  "+value(13,s.attack)+"     R  "+value(16,s.release)+"      /      "+tr("Хорус  ","Chorus  ")+value(21,s.chorus)+"     "+tr("Дилей  ","Delay  ")+value(22,s.delay)+"     "+tr("Реверб  ","Reverb  ")+value(25,s.reverb),r.reduced(19,0).withTrimmedTop(70).withHeight(31),16,b,true,Justification::centredLeft);
   }
 }
 bool black(int i){return (0x54a>>(i%12))&1;}
 R rectKey(int i){
   int w=0;for(int k=0;k<i;k++)if(!black(k))w++;
   float x=139+w*45.f;
   return black(i)?R{x-13,689,26,43}:R{x,689,43,72};
 }
 int keyAt(Pt t){
   for(int pass=1;pass>=0;pass--)for(int i=0;i<=36;i++)if(int(black(i))==pass&&rectKey(i).contains(t))return (p.octave+1)*12+i;
   return -1;
 }
 void signature(Graphics& g){
   Path tag;
   String strokes="m 7 21 l 18 1 m 8 16 l 30 4 m 8 16 l 26 19 m 24 16 l 28 10 m 30 7 l 31 6 m 30 17 l 42 0 m 36 16 l 48 1 m 42 16 l 47 10 m 50 6 l 52 4 m 49 16 l 54 10 52 15 62 10 61 15 67 13 m 76 10 q 70 9 66 16 l 76 11 56 29 83 14 m 97 4 q 90 0 81 14 q 80 19 96 11 m 96 17 l 105 3 106 14 118 0 m 137 2 q 107 11 127 10 q 144 10 115 21";
   tag.restoreFromString(strokes);g.setColour(muted.withAlpha(.67f));g.strokePath(tag,PathStrokeType(1.25f),AffineTransform::scale(.79f).translated(91,45));
 }
 void heading(Graphics& g){
   box(g,{18,12,65,57},bg.brighter(.052f),4);
   Random star(311);
   for(int j=0;j<39;j++){float x=20+60*star.nextFloat(),y=13+48*star.nextFloat();g.setColour(a.withAlpha(.27f+.5f*star.nextFloat()));g.fillEllipse(x,y,1.5f,1.5f);}
   for(int j=0;j<7;j++){float x=18+j*9.f,y=51+star.nextFloat()*10;g.setColour(line);g.fillRect(x,y,9.f,68-y);if(j%3==0){g.setColour(c);g.fillRect(x+3,y+2,2.f,3.f);}}
   g.setColour(bg);g.fillRect(42,12,3,57);g.fillRect(18,44,65,3);g.setColour(line);g.drawRect(18,12,65,57,1);
   g.setColour(a);g.drawLine(58,27,72,27,1);g.drawLine(65,18,65,36,1);g.fillEllipse(63,25,4,4);
   txt(g,tr("ЗВЁЗДЫ","STARS"),{94,10,112,34},26,ink,true,Justification::centredLeft);signature(g);
   box(g,area(Lever),hover==Lever?line:panel,5);box(g,{218,18,20,46},bg,4);
   box(g,{215,then()?43.f:19.f,26,20},a,3);
   g.setColour(bg);for(int j=-1;j<=1;j++)g.drawHorizontalLine((then()?53:29)+j*3,221,235);
   txt(g,tr("СЕЙЧАС","NOW"),{244,18,65,22},13,then()?muted:a,true);
   txt(g,tr("ТОГДА","THEN"),{244,42,65,22},13,then()?a:muted,true);
 }
 void paint(Graphics& g)override{
   palette();g.fillAll(bg);int i=p.current;auto v=p.values();auto plotted=vals(p.effectivePatch());heading(g);
   button(g,Prev,"<");button(g,Next,">");box(g,area(Library),hover==Library?line:panel);
   txt(g,category(i).toUpperCase()+"   /   "+tr("БИБЛИОТЕКА","LIBRARY"),{365,13,298,21},13,a,true);
   txt(g,title(i),{364,32,300,32},22,ink,true);
   button(g,Generate,tr("Новая вариация","New variation"),true);
   button(g,Base,tr("Оригинал","Original"));button(g,Play,String::fromUTF8("▶"));button(g,Lang,p.lang?"EN / ru":"RU / en");
   txt(g,info(i),{24,82,770,46},17,muted,false,Justification::centredLeft);
   button(g,Seed,"# "+String(p.seed.load()).paddedLeft('0',6));
   button(g,Undo,"<");button(g,Redo,">");auto [pos,total]=p.cursor();txt(g,String(pos+1)+" / "+String(total),{994,87,65,38},15,muted,true);button(g,Stop,tr("Стоп","Stop"));
   if(browse)browser(g);
   else{
     const char* ru[]={"Осциллятор A","Осциллятор B","Фильтр","Голоса и движение","Огибающая","Эффекты"};
     const char* en[]={"Oscillator A","Oscillator B","Filter","Voices & motion","Envelope","Effects"};
     C colors[]={a,b,c,blue,a,b};
     for(int k=0;k<6;k++){
       float x=18+392*(k%3),y=k>=3?383:137;
       box(g,{x,y,380,235},panel,10);box(g,{x+15,y+15,5,14},colors[k],2);
       txt(g,tr(ru[k],en[k]),{x+28,y+5,252,33},19,ink,true,Justification::centredLeft);
       const char* tags[]={"WT  01","WT  02","LP  12","LFO  01","ADSR","STEREO"};
       txt(g,tags[k],{x+252,y+5,113,33},14,colors[k],true,Justification::centredRight);
       if(k!=5)graph(g,k,plotted,colors[k]);
     }
     if(skyStyle==1)skyInk(g,0,4,a);else if(skyStyle==2)skyInk(g,21,25,b);else skyInk(g,12,17,blue);
     for(int j=0;j<29;j++)dial(g,order[j],v[order[j]],colors[j<12?j/4:j<17?3:j<21?4:5]);
   }
   box(g,{18,629,1164,48},panel);
   int h=drag>=0?drag:hover;
   String hint=tr("Выбери пресет вверху. Вариация сохранит его характер. Нажми ▶ для прослушивания.","Choose a preset above. Variations stay within its character. Press ▶ to audition.");
   if(h>=0&&h<29){auto& t=tips[h];hint=deep?tr(t.detailRu,t.detailEn):tr(t.ru,t.en);}
   if(h==Lever)hint=deep?tr("Меняет тембр, движение и пространство во время ноты. Подними рычаг, чтобы вернуть исходный звук с тем же зерном.","Changes tone, motion and space during the note. Lift the lever to hear the original with the same seed."):tr("Опусти рычаг, чтобы услышать тот же звук спустя годы.","Pull down to hear this sound years later.");
   if(h==Seed)hint=tr("Введи номер вариации и нажми Enter. Ноль возвращает оригинал.","Enter a variation number and press Enter. Zero recalls the original.");
   if(h==Generate)hint=tr("Новая версия исходного пресета. Ручные правки останутся в истории.","Build a new version of the parent preset. Your edits stay in history.");
   txt(g,hint,{34,630,1132,46},17,a,false,Justification::centredLeft);
   txt(g,tr("ОКТАВА","OCTAVE"),{20,685,106,30},14,muted,true);
   button(g,Down,"-");button(g,Up,"+");txt(g,String(p.octave.load()),{60,718,26,32},16,ink,true);
   int base=(p.octave+1)*12;
   for(int pass=0;pass<=1;pass++)for(int j=0;j<=36;j++)if(int(black(j))==pass){
     auto r=rectKey(j);bool on=key==base+j||(p.note==base+j&&energy>.008f);box(g,r,on?a:pass?C(0xff1c2333):C(0xffced6e3),4);
     if(j%12==0)txt(g,"C"+String((j+base)/12-1),r.withTrimmedTop(46),13,bg,true);}
   for(int j=0;j<13;j++)box(g,{1145,753.f-5*j,32,3},energy*16>j?(j>10?c:a):line,1);
 }
 void switchKey(int n){if(key==n)return;if(key>=0)p.key(key,0);key=n;if(n>=0)p.key(n,1);repaint();}
 void mouseMove(const MouseEvent& e)override{
   int h=hit(e.position);if(h==hover)return;hover=h;deep=false;since=Time::getMillisecondCounterHiRes();
   setMouseCursor(h<0?MouseCursor::NormalCursor:h<=Lever?MouseCursor::UpDownResizeCursor:MouseCursor::PointingHandCursor);repaint();
 }
 void mouseExit(const MouseEvent&)override{hover=-1;deep=false;repaint();}
 void mouseDown(const MouseEvent& e)override{
   int h=hit(e.position);if(h<0){switchKey(keyAt(e.position));return;}
   if(h<=Lever){drag=h;start=p.params[h]->getValue();p.params[h]->beginChangeGesture();return;}
   if(h>=Slot){p.choose(cat*3+h-Slot);browse=false;}
   else if(h>=Cat)cat=h-Cat;
   else switch(h){
    case Prev:case Next:p.choose((p.current+(h==Prev?count-1:1))%count);cat=p.current/3;break;
    case Library:cat=p.current/3;browse=!browse;break;
    case Close:browse=false;break;
    case Generate:p.generate();browse=false;break;
    case Base:p.choose(p.current);browse=false;break;
    case Undo:case Redo:p.step(h==Undo?-1:1);cat=p.current/3;break;
    case Lang:p.lang=1-p.lang;p.changed();break;
    case Play:p.key(60,2);break;
    case Stop:p.panic=true;break;
    case Down:case Up:p.octave=jlimit(0,6,p.octave+(h==Down?-1:1));p.changed();break;
    case Seed:entry.setVisible(true);entry.setText(String(p.seed.load()));entry.grabKeyboardFocus();entry.selectAll();break;
   }
   hover=-1;repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
    if(drag==Lever){if(e.getDistanceFromDragStart()>3)p.params[Lever]->setValueNotifyingHost(e.position.y>=41?1.f:0.f);repaint();}
    else if(drag>=0)p.params[drag]->setValueNotifyingHost(jlimit(0.f,1.f,start+(e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY())/(e.mods.isShiftDown()?1100.f:165.f)));
    else if(e.mouseDownPosition.y>=689)switchKey(keyAt(e.position));
 }
 void mouseUp(const MouseEvent& e)override{
    if(drag==Lever&&e.getDistanceFromDragStart()<=3){p.params[Lever]->setValueNotifyingHost(e.position.x<244?1.f-start:(e.position.y>=41?1.f:0.f));repaint();}
    if(drag>=0){p.params[drag]->endChangeGesture();drag=-1;}switchKey(-1);}
 void set(int i,float v){auto a=p.params[i];a->beginChangeGesture();a->setValueNotifyingHost(jlimit(0.f,1.f,v));a->endChangeGesture();repaint();}
 void mouseDoubleClick(const MouseEvent& e)override{int i=hit(e.position);if(i>=0&&i<29)set(i,vals(bank[p.current].patch)[i]);}
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& d)override{int i=hit(e.position);if(i>=0&&i<29)set(i,p.params[i]->getValue()+d.deltaY*(e.mods.isShiftDown()?.025f:.18f));}
};
struct Editor final:AudioProcessorEditor{
 Face face;
 explicit Editor(Processor& p):AudioProcessorEditor(p),face(p){
   addAndMakeVisible(face);face.setSize(1200,780);setResizable(true,true);setResizeLimits(840,546,1920,1248);
   if(auto* lim=getConstrainer())lim->setFixedAspectRatio(1200./780.);setSize(1200,780);}
 void resized()override{face.setTransform(AffineTransform::scale(jmin(getWidth()/1200.f,getHeight()/780.f)));}
 void paint(Graphics& g)override{g.fillAll(face.bg);}
};
inline AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
