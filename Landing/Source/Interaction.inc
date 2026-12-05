 bool black(int i)const{return (0x54a>>(i%12))&1;}
 R rectKey(int i)const{
   int w=0;for(int k=0;k<i;k++)if(!black(k))w++;
   float x=512+w*31.f;
   return black(i)?R{x-10,565,19,35}:R{x,565,29,55};
 }
 int keyAt(Pt t)const{
   for(int pass=1;pass>=0;pass--)for(int i=0;i<=24;i++)if(int(black(i))==pass&&rectKey(i).contains(t))return (p.octave+1)*12+i;
   return -1;
 }
 void signature(Graphics& g){
   Path tag;
   String strokes="m 7 21 l 18 1 m 8 16 l 30 4 m 8 16 l 26 19 m 24 16 l 28 10 m 30 7 l 31 6 m 30 17 l 42 0 m 36 16 l 48 1 m 42 16 l 47 10 m 50 6 l 52 4 m 49 16 l 54 10 52 15 62 10 61 15 67 13 m 76 10 q 70 9 66 16 l 76 11 56 29 83 14 m 97 4 q 90 0 81 14 q 80 19 96 11 m 96 17 l 105 3 106 14 118 0 m 137 2 q 107 11 127 10 q 144 10 115 21";
   tag.restoreFromString(strokes);g.setColour(dim.withAlpha(.61f));g.strokePath(tag,PathStrokeType(1.25f),AffineTransform::scale(.79f).translated(18,46));
 }
 void help(Graphics& g){
   static const char* ru[]={"Два близких голоса бьются друг о друга.","Добавляет скрежет и звон.","Слышнее воздух между нотами.","Звук теряет равновесие.","Задаёт внутреннюю дрожь.","Заставляет звук медленно блуждать.","Смягчает начало ноты.","Продлевает звук после отпускания.","Открывает верхние частоты.","Делает края звука грубее.","За стеной кто-то отвечает.","Отодвигает стены.","Меняет общую громкость.","Услышать этот же звук спустя годы."};
   static const char* en[]={"Two close voices beat against one another.","Bring out the scrape and ring.","Hear the air between notes.","Let the sound lose its footing.","Shape the inner pulse.","Let the sound wander.","Soften the start of the note.","Hold the sound after key release.","Open the top end.","Roughen the edges.","Someone answers behind the wall.","Move the walls away.","Set the entire output level.","Hear this sound years later."};
   static const char* rd[]={"Близкие частоты то усиливают, то гасят друг друга. Для медленного дыхания гудка начни с малого.","Выводит вперёд звонкие составляющие. Если в аккорде теряется нота, убавь металл.","Подмешивает шум к тональной основе. Для далёкого радио добавь шум, затем смягчи тон.","Меняет изгиб высоты. Малое значение оставит мелодию узнаваемой, большое подойдёт для тревожного эффекта.","Модулирует звучание внутри ноты. Удерживай одну клавишу и следи за повторением акцентов.","Медленное движение оживляет длинные ноты. Убавь его, если интервал перестал читаться.","Растягивает подъём огибающей. Для удара оставь коротким, для гула сделай плавнее.","Замедляет спад после снятия клавиши. Уменьши, если соседние аккорды сливаются.","Регулирует яркость спектра. Добавь верх для шипения или убери его, чтобы спрятать звук за дверью.","Нелинейное насыщение добавляет гармоники. Сравни при одинаковой громкости, чтобы услышать фактуру.","Добавляет отдельные повторения. Короткая нота и пауза помогут расслышать ответ.","Добавляет рассеянный хвост. Проверь на быстрых нотах, не смазывается ли ритм.","Общий уровень после обработки. Оставь запас для аккордов и долгих хвостов.","Сейчас даёт весь диапазон. Тогда меняет синтез и отражения текущего звука и следующих вариаций без смены зерна."};
   static const char* ed[]={"Nearby frequencies reinforce and cancel. Start low for a slow breathing drone.","Brings out ringing partials. Ease back if a chord loses its pitch.","Blends noise with pitch. Add hiss and soften Tone for distant radio.","Shapes pitch curvature. Keep it low for a melody or raise it for a disturbing effect.","Modulates the held sound. Sustain a key to follow the repeating accents.","Slow motion animates long notes. Reduce it if the interval is hard to hear.","Extends the envelope rise. Keep it short for a strike or longer for a drone.","Slows the fade after release. Shorten if successive chords bleed together.","Shapes spectral brightness. Add treble for hiss or cut it to suggest a closed door.","Nonlinear saturation adds harmonics. Compare at matched levels to hear the texture.","Adds distinct repetitions. Play a short note and leave room for the reply.","Adds a diffuse tail. Check fast notes for loss of rhythmic detail.","Overall level after effects. Leave headroom for chords and long tails.","Now opens the entire range. Then reshapes synthesis and reflections for this sound and future variations, keeping the same seed."};
   int h=drag>=0?drag:hover;
   auto message=h>=0&&h<=13?(deep?tr(rd[h],ed[h]):tr(ru[h],en[h])):tr("Выбери звук в верхнем меню. Вариация сохранит его характер.  •  Shift — точно, двойной щелчок — сброс.","Browse sounds above. Variation keeps their character.  •  Shift for fine control, double-click to reset.");
   if(h==Reflect)message=deep?tr("Два тёмных отражения через 312 и 470 мс. Сыграй отрывисто и добавь объём, чтобы расслышать ответ.","Two filtered taps at 312 and 470 ms. Play short notes and raise Space to reveal the reply."):tr("На площадке выше повторяют твои шаги.","Your steps return from upstairs.");
   txt(g,message,{18,511,964,43},16,deep?ink:dim);
 }
 void paint(Graphics& g) override{
   palette();g.fillAll(bg);int i=p.current;auto& q=bank[i];
   txt(g,tr("ПРОЛЁТ","LANDING"),{20,10,144,36},30,ink,true,Justification::centredLeft);signature(g);
   button(g,Prev,"<");button(g,Next,">");box(g,area(Library),hover==Library?line:panel);
   txt(g,tr(q.groupRu,q.group)+"   /   "+tr(q.branchRu,q.branch),{228,17,310,20},14,dim);
   txt(g,tr(q.nameRu,q.name),{228,35,310,30},21,ink,true);txt(g,"+",{531,21,21,40},18,accent);
   button(g,Generate,tr("Вариация","Variation"),true);button(g,Seed,"# "+String(p.seed.load()));button(g,Lang,tr("EN","RU"));
   scene(g);
   for(int j=0;j<3;j++){float y=84.f+j*135;box(g,{421,y,562,129},panel);
     const char* r[]={"01   /   ИСТОЧНИК","02   /   ДВИЖЕНИЕ","03   /   ПРОСТРАНСТВО"};
     const char* e[]={"01   /   SOURCE","02   /   MOTION","03   /   SPACE"};
     txt(g,tr(r[j],e[j]),{439,y+2,230,21},13,j==1?lamp:accent,true,Justification::centredLeft);
   }
   box(g,{17,396,389,107},panel);for(int j=0;j<13;j++)dial(g,j);
   auto r=area(Lever);box(g,{43,409,54,81},bg);box(g,{65,419,10,61},line);
   box(g,{49,then()?452.f:417.f,42,28},hover==Lever?ink:accent);
   for(int j=0;j<3;j++)box(g,{56,(then()?461.f:426.f)+4*j,28,1},line);
   txt(g,tr("СЕЙЧАС","NOW"),{117,413,100,35},18,then()?dim:ink,true,Justification::centredLeft);
   txt(g,tr("ТОГДА","THEN"),{117,449,100,35},18,then()?lamp:dim,true,Justification::centredLeft);
   button(g,Reflect,tr("След","Trace"),p.params[14]->getValue()>.5f);
   help(g);auto cur=p.cursor();button(g,Base,tr("Основа","Base"));button(g,Undo,"<",false,cur.first>0);button(g,Redo,">",false,cur.first+1<cur.second);
   button(g,Play,tr("Слушать","Audition"));button(g,Stop,tr("Стоп","Stop"));button(g,Down,"-");button(g,Up,"+");
   txt(g,String(p.octave.load()),{431,565,34,55},17,ink,true);
   for(int pass=0;pass<=1;pass++)for(int k=0;k<=24;k++)if(int(black(k))==pass){int n=(p.octave+1)*12+k;
     box(g,rectKey(k),n==key||n==p.note?lamp:pass?bg:dim,2);
     if(k%12==0)txt(g,"C"+String(n/12-1),rectKey(k).withTrimmedTop(36),12,bg,true);
   }
 }
 void menu(){
   PopupMenu root;
   for(int i=0;i<int(std::size(bank));){
     auto& f=bank[i];PopupMenu branches;
     while(i<int(std::size(bank))&&bank[i].family==f.family){
       auto& b=bank[i];PopupMenu items;
       while(i<int(std::size(bank))&&bank[i].family==f.family&&String::fromUTF8(bank[i].branch)==String::fromUTF8(b.branch)){
          items.addItem(i+1,tr(bank[i].nameRu,bank[i].name),true,i==p.current);i++;
       }
       branches.addSubMenu(tr(b.branchRu,b.branch),items);
     }
     root.addSubMenu(tr(f.groupRu,f.group),branches);
   }
   root.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(area(Library).toNearestInt())).withMinimumWidth(220),[safe=Component::SafePointer<Face>(this)](int id){if(safe!=nullptr&&id>0)safe->p.choose(id-1);});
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
   switch(h){
    case Reflect:set(14,1-p.params[14]->getValue());break;
    case Prev:case Next:{int n=int(std::size(bank));p.choose((p.current+(h==Prev?n-1:1))%n);break;}
    case Library:menu();break;
    case Generate:p.generate();break;
    case Base:p.choose(p.current);break;
    case Undo:case Redo:p.step(h==Undo?-1:1);break;
    case Lang:p.lang=1-p.lang;p.changed();break;
    case Play:p.key((p.octave+1)*12,2);break;
    case Stop:p.panic=true;break;
    case Down:case Up:p.octave=jlimit(0,6,p.octave+(h==Down?-1:1));p.changed();break;
    case Seed:entry.setVisible(true);entry.setText(String(p.seed.load()));entry.grabKeyboardFocus();entry.selectAll();break;
   }
   hover=-1;repaint();
 }
 void mouseDrag(const MouseEvent& e)override{
   if(drag==Lever){if(e.getDistanceFromDragStart()>3)p.params[13]->setValueNotifyingHost(e.position.y>=448?1.f:0.f);repaint();}
   else if(drag>=0)p.params[drag]->setValueNotifyingHost(jlimit(0.f,1.f,start+(e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY())/(e.mods.isShiftDown()?1100.f:165.f)));
   else if(e.mouseDownPosition.y>=565)switchKey(keyAt(e.position));
 }
 void mouseUp(const MouseEvent& e)override{
   if(drag==Lever&&e.getDistanceFromDragStart()<=3)p.params[13]->setValueNotifyingHost(e.position.x<105?1.f-start:e.position.y>=448?1.f:0.f);
   if(drag>=0){p.params[drag]->endChangeGesture();drag=-1;}switchKey(-1);repaint();
 }
 void set(int i,float v){auto a=p.params[i];a->beginChangeGesture();a->setValueNotifyingHost(jlimit(0.f,1.f,v));a->endChangeGesture();repaint();}
 void mouseDoubleClick(const MouseEvent& e)override{int i=hit(e.position);if(i>=0&&i<13)set(i,std::bit_cast<std::array<float,13>>(bank[p.current].patch)[i]);}
 void mouseWheelMove(const MouseEvent& e,const MouseWheelDetails& d)override{int i=hit(e.position);if(i>=0&&i<13)set(i,p.params[i]->getValue()+d.deltaY*(e.mods.isShiftDown()?.025f:.18f));}
