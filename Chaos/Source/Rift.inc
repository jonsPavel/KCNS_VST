bool library=false;
 double hoverAt=0;
 bool detailed=false;
 struct Entry {int seed,mode,inner,shape;float time,tone,motion,space;};
 inline static constexpr Entry sounds[]={
 #include "Factory.inc"
 };
 static_assert(std::size(sounds)==72);
 int branch()const{return 18*pr.index(1)+9*pr.index(3);}
 int selection()const{
   if(pr.index(Processor::Free))return -1;int seed=pr.index(0),base=branch();
   for(int i=0;i<9;i++)if(sounds[base+i].seed==seed)return i;
   return -1;
 }
 void choose(int i){
   auto s=sounds[branch()+i];auto next=pr.snapshot();
   float vals[]={float(s.seed),float(s.mode),float(s.inner),float(s.shape),s.time,s.tone,s.motion,s.space};
   for(int k=0;k<8;k++)next[k]=pr.p[k]->convertTo0to1(vals[k]);
   next[Processor::Free]=0;pr.storeSound(pr.snapshot(),next);preview();
 }
 String family(int k)const{
   static const char* r[]={"Уголь","Медь","Искра","Глина","Бронза","Хрусталь","Пещера","Течение","Блики","Бездна","Призрак","Корона"};
   static const char* e[]={"Ember","Copper","Spark","Clay","Bronze","Crystal","Cavern","Current","Glints","Abyss","Ghost","Corona"};
   int n=pr.index(1)*3+k;return tr(r[n],e[n]);
 }
 String variation(int k)const{
   return k==0?tr("Центр","Centre"):k==1?tr("Сдвиг","Shift"):tr("Край","Edge");
 }
 void headerBank(Graphics& g,Palette p){
   int i=selection();
   auto a=area(Style);rect(g,a,library||over==Style?p.line:p.panel,9);
   text(g,tr("БИБЛИОТЕКА","LIBRARY"),{454,14,216,20},12,p.a,Justification::centred,true,.13f);
   text(g,i<0?tr("Выбрать звук","Browse sounds"):family(i/3)+"  /  "+variation(i%3),{455,34,214,26},17,p.ink,Justification::centred,true);
   text(g,tr("РАЗЛОМ","RIFT"),{ru()?220.f:254.f,43,105,18},11,over==25?p.a:p.muted,Justification::centredLeft,true,.22f);
   bool on=pr.index(Processor::Then);
   rect(g,area(Lever),over==Lever?p.line:p.panel,8);
   rect(g,{740,15,29,48},p.bg,6);
   float y=on?41:18;rect(g,{737,y,35,19},p.a,4);
   g.setColour(p.bg.withAlpha(.6f));for(int k=0;k<3;k++)g.drawHorizontalLine(int(y)+6+k*4,744,765);
   text(g,tr("СЕЙЧАС","NOW"),{777,13,96,24},14,on?p.muted:p.a,Justification::centredLeft,true,.08f);
   text(g,tr("ТОГДА","THEN"),{777,38,96,24},14,on?p.a:p.muted,Justification::centredLeft,true,.08f);
 }
 void showBank(Graphics& g,Palette p){
   rect(g,{257,93,596,324},p.bg,12);
   text(g,name(pr.index(1))+"   /   "+(pr.index(3)?tr("Удержание","Sustain"):tr("Ваншот","One-shot")),{280,105,490,33},22,p.ink,Justification::centredLeft,true);
   g.setColour(over==27?p.a:p.ink);
   g.drawLine(811,115,824,128,1.8f);g.drawLine(824,115,811,128,1.8f);
   for(int i=0;i<3;i++){
     text(g,variation(i),{426.f+i*134,149,126,25},16,i?p.muted:p.a,Justification::centred,true);
     text(g,family(i),{280,181.f+i*57,140,49},18,p.ink,Justification::centredLeft,true);
   }
   int sel=selection();
   for(int i=0;i<9;i++){
     auto a=area(Styles+i);bool on=sel==i;auto s=sounds[branch()+i];
     rect(g,a,on?p.a:over==Styles+i?p.line:p.panel,7);
     text(g,String(s.seed),a,18,on?p.bg:p.ink,Justification::centred,true,0,true);
   }
   text(g,tr("Сверху вниз звук в среднем светлеет. Справа он дальше от центра.","Rows get brighter on average. Move right for more variation."),{279,361,550,34},16,p.muted);
 }
 void hover(int h,double t){
   if(h!=over){over=h;hoverAt=t;detailed=false;repaint();}
 }
 void tickHelp(double t){
   if(!detailed&&over>=Dials&&over<=Lever&&t-hoverAt>=5000){detailed=true;repaint();}
 }
 void help(Graphics& g,Palette p){
   int i=over-Dials;
   String title,body;
   if(i>=0&&i<5){
     const char* r[]={"Сколько живёт звук","Как свет сквозь штору","От штиля до ряби","От точки до широкого зала","Громкость всего инструмента"};
     const char* e[]={"How long a sound lives","Light through a curtain","From still water to ripples","From a point to a wide room","Volume of the whole instrument"};
     title=tr(r[i],e[i]);
     if(!detailed){
       const char* a[]={"Вправо — звук дольше тянется и медленнее затихает.","Вправо — больше света и острых граней в звуке.","Вправо — нота сильнее колышется и меняет окраску.","Вправо — звук шире раздвигается между ушами.","Вправо — громче. До упора влево — тишина."};
       const char* b[]={"Turn right for a longer sound and a slower fade.","Turn right for a brighter sound with sharper edges.","Turn right for more sway and changes in colour.","Turn right to spread the sound across the stereo field.","Turn right for louder sound. Fully left is silent."};
       body=tr(a[i],b[i]);
     }else{
       const char* a[]={"Ваншот доигрывает сам. При удержании клавиша задаёт длину ноты, а ручка меняет развитие звука и затухание после отпускания. Для щипка начни с 200 мс. Замок сохраняет время при генерации.",
       "Фильтр пропускает больше верхних гармоник. Если лид спорит с голосом, поверни влево и оставь вокалу место.",
       "Растёт глубина модуляции и вибрато. В «Решётке» ускоряется обход узлов. Для устойчивой мелодии начни с 15%, для зыбкого фона попробуй 70%.",
       "Ручка расширяет стереобазу за счёт бокового сигнала и коротких отражений. Для баса попробуй 10%, для фона — 65%. Проверь, что останется при сведении в моно.",
       "Общий уровень после сложения голосов. На громких пиках мягкое ограничение сглаживает вершины. Если аккорд теряет атаку, убавь на 3–6 дБ."};
       const char* b[]={"One-shots finish on their own. In Sustain, hold a key to set note length. Time shapes the evolution and release. Try 200 ms for a pluck. Lock to keep time when generating.",
       "The filter lets more upper harmonics through. Turn left if the lead competes with a vocal.",
       "Motion deepens modulation and vibrato. In Lattice it speeds up the walk between nodes. Try 15% for a stable melody or 70% for a drifting pad.",
       "The side signal and short reflections widen the stereo image. Try 10% on bass or 65% on a pad. Check how it sounds in mono.",
       "Gain after summing voices. Soft limiting rounds loud peaks. If chords lose their attack, back off by 3–6 dB."};
       body=tr(a[i],b[i]);
       if(i==1&&pr.index(1)==1)body=tr("Меняется вклад верхних резонансов. Как удар по чаше разными палочками — слева мягкий войлок, справа звонкий металл. Для стеклянного звона попробуй 80%.","Upper resonances change as if you switched from felt to a metal mallet. Try 80% for a glassy ring.");
       if(i==1&&pr.index(1)==2)body=tr("Узлы решётки сильнее изгибают фазу волны. Возникают дополнительные обертоны. Для тонкого мерцания попробуй 25%, для резких бликов — 80%.","Lattice nodes bend the phase more deeply, adding overtones. Try 25% for a shimmer or 80% for sharper glints.");
       if(i==1&&pr.index(1)==3)body=tr("Тембр меняет вложенный источник и глубину нелинейного изгиба волны. На высоких нотах могут появиться металлические призвуки. Убавь для более ясной высоты.","Tone shapes the inner engine and wave folding. High notes may gain metallic partials. Turn left for clearer pitch.");
     }
      if(pr.index(Processor::Free)&&i==1)body=detailed?tr("Меняет частоты источников и полосу шума. Шорох может стать тоньше, а удар — выше. Для близкой вариации начни с шага 5%.","Changes source frequencies and noise bandwidth. A rustle can thin out or an impact rise in pitch. Try a 5% step."):tr("Меняет окраску и высоту деталей.","Changes colour and the pitch of details.");
     if(pr.index(Processor::Free)&&i==2)body=detailed?tr("Меняет частоту событий и глубину колебаний. Убавь для редких капель, прибавь для плотной дроби.","Changes event rate and modulation depth. Turn left for sparse drops or right for a rapid roll."):tr("От редких всплесков до частой дрожи.","From sparse bursts to rapid flutter.");
   }else if(over==Lever){
     title=tr("Обратная линия","Return line");
     body=detailed?tr("Внизу верхние частоты уходят раньше, меняется пульсация и слышен отзвук в глубине. Верни рычаг вверх, чтобы сравнить исходный тембр на том же зерне.","Down softens the highs, changes the pulse and leaves a distant reflection. Flip up to compare the original timbre on the same seed."):tr("Вниз — звук словно доносится из прошлого.","Down makes the sound feel like a memory.");
   }else if(over==29){title=tr("Два пространства","Two worlds");body=tr("Свободный звук создаёт события и шумы. Нажми для перехода к четырём прежним синтезаторам и обратно.","Free sound generates events and textures. Click to switch to the four original engines and back.");
   }else if(over==25|| (!library&&over>=0&&over<4)){
     int k=over==25?4:over;
     const char* a[]={"Из насыщенной волны фильтр вырезает форму, как скульптор из камня.","Один удар будит восемь резонансов. Каждый затихает в своё время, как колокол после удара.","Из случайных высот вырастает тропа. Связанные вершины управляют обертонами и движением звука.","Малое изменение зерна меняет траекторию вложенного синтеза. Высота ноты остаётся ориентиром в буре.","Разрозненные мысли расходятся волнами. Ты выбираешь одну, даёшь ей высоту и ритм — и в шуме проступает музыка."};
     const char* b[]={"A filter carves a rich wave as a sculptor carves stone.","One strike wakes eight resonances. Each fades in its own time, like a bell.","Random heights form a trail. Connected peaks guide overtones and motion.","Small seed changes reshape the inner engine’s path. Pitch is your compass in the storm.","Scattered thoughts ripple outwards. Give one of them pitch and rhythm, and music emerges from the noise."};
     title=k==4?tr("Разлом","Rift"):name(k);body=tr(a[k],b[k]);
   }else return;
   float y=detailed?234.f:291.f;
   R a{269,y,572,406-y};rect(g,a,p.bg.withAlpha(.98f),11);border(g,a,p.a.withAlpha(.6f),11);
   text(g,title,{287,y+9,526,29},20,p.a,Justification::centredLeft,true);
   if(i>=0&&i<5&&!detailed)text(g,tr("Подробнее через 5 с","More after 5s"),{644,y+10,176,25},15,p.muted,Justification::centredRight);
   g.setFont(Font(FontOptions("Segoe UI",18,Font::plain)));g.setColour(p.ink);
   g.drawFittedText(body,287,int(y)+41,534,int(396-y-41),Justification::topLeft,detailed?5:3,.93f);
 }
