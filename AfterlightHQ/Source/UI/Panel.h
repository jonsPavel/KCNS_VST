#pragma once
#include "WindowArt.h"

class Panel final : public AudioProcessorEditor, private Timer {
 using A=AudioProcessorValueTreeState::SliderAttachment;
 using CA=AudioProcessorValueTreeState::ComboBoxAttachment;
 const Colour white{0xffebeef4}, mist{0xffa2adbf}, dark{0xff0d1119};
 struct Skin : LookAndFeel_V4 {
  Colour ice{0xffadbfda},lilac{0xffb8a9d4},ember{0xffe9b38d};
  Skin(){
   setColour(ComboBox::backgroundColourId,Colour(0xff1b2331));setColour(ComboBox::outlineColourId,Colour(0xff2b3649));setColour(ComboBox::textColourId,Colour(0xffedf1fb));
   setColour(PopupMenu::backgroundColourId,Colour(0xff141925));setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff39465e));setColour(PopupMenu::textColourId,Colour(0xffeef2fc));
  }
  Font getComboBoxFont(ComboBox&)override{return Font(FontOptions(15,Font::bold));}
  Font getTextButtonFont(TextButton&,int)override{return Font(FontOptions(14,Font::bold));}
  void drawButtonText(Graphics& g, TextButton& button, bool over, bool down)override{
   if(button.getComponentID()!="then"){LookAndFeel_V4::drawButtonText(g,button,over,down);return;}
   g.setColour(Colour(0xffedf1fb));g.setFont(FontOptions(13.f,Font::bold));
   g.drawFittedText(button.getButtonText().trim(),38,1,60,button.getHeight()-2,Justification::centred,1);
  }
  void drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down)override{
   bool on=b.getToggleState();auto a=b.getLocalBounds().toFloat().reduced(.5f);
   Colour col=on?ice:Colour(0xff222c3c);
   if(b.getComponentID()=="power"&&on)col=ember;
   if(b.getComponentID()=="then"){
    g.setColour(Colour(0xff1a2130));g.fillRoundedRectangle(a,6);
    g.setColour(Colour(0xff090d15));g.fillRoundedRectangle(7,5,28,a.getHeight()-9,4);
    bool past=b.getProperties().getWithDefault("past",true);g.setColour(past?lilac:ice);int y=past?b.getHeight()-23:6;g.fillRoundedRectangle(8.f,float(y),26.f,17.f,3);
    g.setColour(Colour(0xff41495c));for(int j=0;j<3;j++)g.drawHorizontalLine(y+5+3*j,13.f,29.f);
    return;
   }
   g.setColour(col.brighter(down?.16f:over?.075f:0));g.fillRoundedRectangle(a,5);
  }
  void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float pos,float a,float b,Slider& s)override{
   auto c=Point<float>(x+w*.5f,y+h*.5f);float r=jmin(w,h)*.382f,t=a+(b-a)*pos;auto col=s.findColour(Slider::rotarySliderFillColourId);
   auto disk=[&](float size,float yy=0.f){g.fillEllipse(c.x-size,c.y-size+yy,2*size,2*size);};
   g.setColour(Colours::black.withAlpha(.42f));disk(r+2,3);
   ColourGradient bevel(Colour(0xff69788e),c.x,c.y-r,Colour(0xff111620),c.x,c.y+r,false);
   bevel.addColour(.36,Colour(0xff374050));g.setGradientFill(bevel);disk(r);
   g.setColour(Colour(0xff10151e));disk(r-1.7f);
   g.setGradientFill(ColourGradient(Colour(0xff384255),c.x,c.y-r,Colour(0xff141925),c.x,c.y+r,false));disk(r*.87f);
   for(int k=0;k<=40;k++){
    float angle=a+(b-a)*k/40;bool major=k%5==0;if(r<36&&!major)continue;
    g.setColour(col.withAlpha(major?.64f:.26f));
    g.drawLine({c.getPointOnCircumference(r+6,angle),c.getPointOnCircumference(r+(major?10:8),angle)},major?1.3f:.8f);
   }
   auto arc=[&](float end,Colour cl){Path p;p.addCentredArc(c.x,c.y,r+3,r+3,0,a,end,true);g.setColour(cl);g.strokePath(p,PathStrokeType(r>42?3.f:2.2f));};
   arc(b,Colour(0xff465266));arc(t,col);g.setColour(s.isMouseOverOrDragging()?Colours::white:col);
   g.drawLine({c.getPointOnCircumference(r*.47f,t),c.getPointOnCircumference(r*.86f,t)},r>42?3.3f:2.4f);
  }
 } skin;
 Effect& fx;
 bool ru=true,then=true,grView=true;
 int page=0,prevPreset=-100,hover=-1,idx=0;double since=0;
 static constexpr int key[9]={Reduction,Makeup,Input,Response,Memory,Mid,Drive,Bias,Mix};
 static constexpr int cx[9]={151,961,99,251,403,555,707,859,1011};
 static constexpr int diam[9]={148,134,77,90,106,68,86,65,77};
 std::array<Slider,9> d;
 std::array<Label,9> val;
 std::vector<std::unique_ptr<A>> att;
 std::array<TextButton,16> b;
 ComboBox ceiling,cut,ironBox,toneBox,frontBox,splitBox,rateBox,phraseBox;
 TextButton difference,keySolo,loadButton;
 unsigned restored=0;
 std::unique_ptr<CA> rangeAttach,hpAttach,ironAttach,toneAttach,frontAttach,splitAttach;
 void previewMode(){
   int mode=(fx.v(Bypass)>.5f||!isShowing())?0:difference.isDown()?1:keySolo.isDown()?2:0;
   if(mode && ticket)stopMatch();
   fx.monitor.store(mode);
 }
 ComboBox model,link,bank;std::unique_ptr<CA> ma,la;
 float needle=0,levels[4]{};std::array<std::array<float,260>,3> hist{};
 String tr(const char* en,const char* r) const{return String::fromUTF8(ru?r:en);}
 Colour tint(int i)const{return i==6||i==7?skin.ember:i==4||i==1?skin.lilac:skin.ice;}
 void text(Graphics& g,String s,int x,int y,int w,int h,float size,Colour col,bool bold=false,Justification j=Justification::centred){
  g.setColour(col);g.setFont(FontOptions(size,bold?Font::bold:Font::plain));g.drawFittedText(s,x,y,w,h,j,1,.80f);
 }
 void set(int i,float v){auto* p=fx.state.getParameter(ids[i]);p->beginChangeGesture();p->setValueNotifyingHost(v);p->endChangeGesture();}
 String display(int k){
  float v=fx.v(k);if(k==Response)return String(std::pow(10.,2*v-1),2)+String::fromUTF8(" ×");
  if(k==Input||k==Drive)return String((v-.5)*(k==Drive?80:40),1)+" dB";
  return String(k==Bias?(v-.5)*200:v*100,1)+" %";
 }
 unsigned ticket=0;
 float captured[Count]{},suggest=0,changeDb=0;
 bool ready=false;
 double noticeUntil=0;
 String message;
 void stopMatch(String why={}){
   ticket=0;ready=false;fx.rms.request.store(0);
   message=why;noticeUntil=Time::getMillisecondCounterHiRes()+3200;
 }
 void checkMatch(){
   if(!ticket)return;
   for(int k=0;k<Count;++k)if(captured[k]!=fx.v(k)){
     stopMatch(tr("Settings changed. Measure again.","Настройки изменились. Повтори замер."));return;
   }
   if(fx.rms.request.load()!=ticket){stopMatch();return;}
   if(ready||fx.rms.done.load(std::memory_order_acquire)!=ticket)return;
   const float db=fx.rms.result.load();
   if(db < -100.f){stopMatch(tr("Too quiet. Play a louder passage.","Слишком тихо. Выбери фрагмент погромче."));return;}
   const float scale=float(20.*std::log10(Effect::relativeMakeup(1.f)/Effect::relativeMakeup(0.f)));
   suggest=jlimit(0.f,1.f,captured[Makeup]+db/scale);
   changeDb=scale*(suggest-captured[Makeup]);
   if(std::abs(changeDb)<.05f){stopMatch(tr("No correction available or needed. Check peak headroom.","Поправка не нужна или ограничена. Проверь запас по пикам."));return;}
   ready=true;
 }
 void matchClick(){
   if(ticket){
     checkMatch();if(!ticket)return;
     if(ready){const auto goal=suggest;stopMatch(tr("Make-up updated. Compare with bypass.","Компенсация изменена. Сравни с обходом."));set(Makeup,goal);}
     else stopMatch();
     return;
   }
   if(fx.v(Bypass)>.5f||fx.v(Mix)<.01f){
     stopMatch(tr("Disable bypass and raise Mix.","Отключи обход и подними баланс."));return;
   }
   for(int k=0;k<Count;++k)captured[k]=fx.v(k);
   ticket=++fx.nextTicket;fx.rms.request.store(ticket,std::memory_order_release);
 }
 String matchCaption(){
   if(!ticket)return tr("Match RMS","Сравнить RMS");
   if(!ready)return tr("Cancel","Отмена");
   return tr("Apply ","Принять ")+(changeDb>0?String("+"):String())+String(changeDb,1)+" dB";
 }
 String tip(){
  if(fx.monitor.load()==1)return tr("Listening to gain reduction only. Release to return.","Слышно только снятое сжатием. Отпусти для возврата.");
  if(fx.monitor.load()==2)return tr("Detector after filtering, at reduced level.","Слушаешь отфильтрованный ключ с пониженным уровнем.");
  if(hover==20)return Time::getMillisecondCounterHiRes()-since>=5000?
   tr("Split saturates two bands around 600 Hz independently. HQ controls oversampling.","Порознь насыщает две полосы с разделом 600 Гц. HQ задаёт передискретизацию."):
   tr("With Tube on, Split keeps bass from roughening the highs as much.","С включённой лампой «Порознь» ослабляет влияние баса на верх.");
  if(hover==19)return Time::getMillisecondCounterHiRes()-since>=5000?
   tr("Input gain drives the core before compression. External sidechain stays independent.","После входного усиления, до сжатия. Меняет отклик внутреннего ключа. Внешний ключ независим."):
   tr("Shape the bass before it triggers compression.","Измени бас до того, как на него среагирует компрессор.");
  if(hover==18)return Time::getMillisecondCounterHiRes()-since>=5000?
   tr("Matched uses the 48 kHz tone curve across rates. Legacy recalls the original filters.","Единый сохраняет тембр 48 кГц при смене частоты. Прежний возвращает старые фильтры."):
   tr("Keep the same tone when exporting at another sample rate.","Сохрани тембр при экспорте на другой частоте.");
  if(hover==17)return Time::getMillisecondCounterHiRes()-since>=5000?
   tr("After Tube, before make-up. Bass and level drive the core. 50 ms transitions.","После лампы, до компенсации. Чем громче бас, тем сильнее насыщение. Переход 50 мс."):
   tr("Line is subtle. Steel thickens bass. Rift bends it.","Линия едва заметна. Сталь уплотняет бас. Разлом меняет его форму.");
  if(hover>=13){
   const char* a[]={"Cap compression without clipping peaks.","Hold to hear the part removed by compression.","Keep bass from moving the whole mix.","Hold to hear what triggers compression."};
   const char* r[]={"Ограничь глубину сжатия.","Зажми, чтобы услышать снятую часть.","Уменьши реакцию на бас.","Зажми, чтобы услышать, на что реагирует компрессор."};
   const char* ad[]={"Maximum gain reduction after Trace and Phrase. Not a peak ceiling.","Input-referred difference before tube and make-up, scaled by Mix.","6 dB/oct high-pass on the detector only. Includes external key.","Filtered detector input at -12 dB. In linked modes both ears hear the shared key."};
   const char* rd[]={"Максимум сжатия после «Следа» и «Фразы». Пики могут быть выше.","Разница до лампы и компенсации, с учётом баланса.","Фильтр 6 дБ/окт только в детекторе. Работает и с внешним ключом.","Ключ после фильтров, тише на 12 дБ. При связи каналов ключ общий."};
   int j=hover-13;
   return Time::getMillisecondCounterHiRes()-since>=5000?tr(ad[j],rd[j]):tr(a[j],r[j]);
  }
  if(ticket)return ready?tr("Adjust make-up once. Up to 9 dB. Check peaks before applying.","Разовая поправка до 9 дБ. Перед применением проверь пики."):
   tr("Play 3 seconds. Keep settings fixed.","Воспроизведи 3 секунды без изменения настроек.");
  if(Time::getMillisecondCounterHiRes()<noticeUntil)return message;
  if(hover==11)return Time::getMillisecondCounterHiRes()-since>=5000?
    tr("Auto moves between 4x and 8x after compression. All modes keep 56 samples.","Авто выбирает 4× или 8× по уровню после сжатия. Задержка всегда 56 отсчётов."):
    tr("Reduce aliasing at high Drive.","Снизить цифровой призвук при сильном насыщении.");
  if(hover==21)return Time::getMillisecondCounterHiRes()-since>=5000?
    tr("Adds magnetic memory and a gentle high shelf to output iron. No extra latency.","Память перемагничивания и мягкий спад верха на выходе. Без добавочной задержки."):
    tr("Enable output iron to soften the edge.","Включи железо на выходе, чтобы смягчить резкость.");
  if(hover==12)return Time::getMillisecondCounterHiRes()-since>=5000?
    tr("Contour returns up to 4 dB at attacks and fading tails. Watch peaks.","Контур возвращает до 4 дБ на атаке и затухании. Следи за пиками."):
    tr("Let attacks and long phrases breathe.","Сохранить начало слога и динамику фразы.");
  if(hover==10)return Time::getMillisecondCounterHiRes()-since>=5000?
   tr("Matches mean power including parallel mix. Does not measure LUFS or true peak.","Учитывает сухой сигнал и обработку. Сравнивает среднюю мощность, без LUFS и True Peak."):
   tr("Compare input and output over 3 seconds.","Сравнить громкость до и после за 3 секунды.");
  static const char* en[]={"Bring loud notes closer.","Restore the level after compression.","Set how hard the sound hits the cell.","Make the response quicker or slower.","Let the previous note linger.","Change which frequencies trigger compression.","Push the tube into colour.","Tilt the symmetry of the tube.","Bring the original signal back."};
  static const char* r[]={"Приблизь громкие ноты к тихим.","Верни громкость после сжатия.","Измени напор звука на входе.","Ускорь или замедли реакцию.","Оставь след предыдущей ноты.","Выбери, на какие частоты реагирует сжатие.","Добавь голосу ламповой окраски.","Измени симметрию ламповой окраски.","Верни часть исходного звука."};
  static const char* de[]={"Larger values lower the effective threshold. Watch GR and check whether consonants still cut through.","Raise the processed level. Match the bypass level by ear before judging tone.","Input gain affects the level entering the processor. A louder input can increase reduction.","Scales the time constants together. Above 1× the cell reacts more slowly. Listen to the spaces between hits.","Weights the slow part of recovery. Compare the same whisper after a shout and after silence.","Shapes detector sensitivity. Listen for how much a low note pulls the next syllable down.","Changes the level inside the tube. Switch Tube on and compare harmonics at equal output volume.","Shifts the symmetry of saturation. Turn Tube on and compare sustained notes around the centre.","Blends dry and processed sound. Restore some of the attack lost during strong compression."};
  static const char* dr[]={"Чем выше значение, тем ниже порог. Следи за GR и проверь, остались ли согласные разборчивыми.","Поднимает уровень обработанного сигнала. Перед оценкой тембра выровняй громкость с обходом.","Усиление перед сжатием. Громкий вход может сильнее прижать пики даже при прежнем пороге.","Меняет времена реакции вместе. Выше 1× ячейка медленнее. Послушай промежутки между ударами.","Усиливает роль медленного возврата. Сравни шёпот сразу после крика и после паузы.","Меняет чувствительность детектора по частоте. Послушай, как низкая нота прижимает следующий слог.","Уровень внутри лампового каскада. Включи лампу и сравни гармоники при одинаковой громкости.","Сдвигает симметрию насыщения. Включи лампу и сравни протяжную ноту по обе стороны от центра.","Смешивает исходный звук с обработанным. Верни часть атаки, если компрессор прижал её слишком сильно."};
  if(hover==9)return Time::getMillisecondCounterHiRes()-since>=5000?
   tr("Max Ch only. The gap between fast and slow levels leaves a short, shared reduction controlled by Memory.","Только «Максимум». Разница быстрой и медленной огибающих дополнительно сжимает оба канала. Длину задаёт «Память»."):
   tr("Keep a brief shadow after a loud hit.","После удара оба канала ненадолго становятся тише.");
  if(hover<0)return tr("Hover for 5 s   /   Double-click a value to edit","Наведи на ручку на 5 с   /   Двойной щелчок по числу для ввода");
  return Time::getMillisecondCounterHiRes()-since>=5000?tr(de[hover],dr[hover]):tr(en[hover],r[hover]);
 }
 void sync(bool force){
  then=fx.v(Mood)>.5f;skin.ice=Colour(then?0xffaebfdb:0xff8cdbdb);skin.lilac=Colour(then?0xffb9aad2:0xffaabff3);skin.ember=Colour(then?0xffdea885:0xffffc284);
  b[10].getProperties().set("past",then);
  auto& tree=fx.state.state;
  int n=int(tree.getProperty("preset",-1));
  if(force||n!=prevPreset){
   prevPreset=n;bank.clear(dontSendNotification);bank.addItemList(presetNames(ru),1);bank.setTextWhenNothingSelected(tr("Manual","Вручную"));bank.setSelectedId(n+1,dontSendNotification);
  }
  if(force){
   auto fill=[&](ComboBox& box,const StringArray& opts,const String& prefix,int k){
    box.clear(dontSendNotification);
    for(int i=0;i<opts.size();i++)box.addItem(prefix+" "+(i?opts[i]:tr("Off","выкл.")),i+1);
    box.setSelectedId(1+int(fx.v(k)),dontSendNotification);
   };
   toneBox.clear(dontSendNotification);
   toneBox.addItem(tr("Legacy","Прежний"),1);
   toneBox.addItem(tr("Matched","Единый"),2);
   toneBox.setSelectedId(1+int(fx.v(Matched)),dontSendNotification);
   splitBox.clear(dontSendNotification);
   splitBox.addItem(tr("Together","Вместе"),1);
   splitBox.addItem(tr("Split","Порознь"),2);
   splitBox.setSelectedId(1+int(fx.v(TubeSplit)),dontSendNotification);
   fill(frontBox,StringArray{"Off",tr("Line","Линия"),tr("Steel","Сталь"),tr("Rift","Разлом")},tr("Input iron","Железо входа"),InputIron);
   fill(ironBox,StringArray{"Off",tr("Line","Линия"),tr("Steel","Сталь"),tr("Rift","Разлом")},tr("Out","Выход"),Iron);
   fill(ceiling,grOptions,tr("Range","Предел"),RangeGR);
   fill(cut,hpOptions,tr("Key HP","Низ ключа"),KeyHP);
   difference.setButtonText(tr("Delta","Исчезнувшее"));keySolo.setButtonText(tr("Key solo","Ключ"));
   int old=link.getSelectedId();link.clear(dontSendNotification);link.addItemList(ru?StringArray{String::fromUTF8("Левый"),String::fromUTF8("Правый"),String::fromUTF8("Сумма"),String::fromUTF8("Максимум"),String::fromUTF8("Раздельно")}:links,1);link.setSelectedId(old,dontSendNotification);
  }
  for(int i=0;i<9;i++){
   if(!val[i].isBeingEdited())val[i].setText(display(key[i]),dontSendNotification);
   if(force){d[i].setColour(Slider::rotarySliderFillColourId,tint(i));val[i].setColour(Label::textColourId,tint(i));}
  }
  bool armed=bool(tree.getProperty("bankArmed",false)),B=bool(tree.getProperty("bankB",false));
  String s[]={fx.v(Limit)>.5f?tr("Limiter","Лимитер"):tr("Compressor","Компрессор"),tr("Treble","Верх"),tr("Tube","Лампа"),fx.v(External)>.5f&&fx.missingKey.load()?tr("No SC · internal","Нет SC · внутр."):tr("Ext. key","Внеш. ключ"),armed?(B?String::fromUTF8("B → A"):String::fromUTF8("A → B")):"A / B",tr("Window","Окно"),tr("Meter","Стрелка"),tr("History","История"),ru?"EN":"RU",tr("Bypass","Обход"),then?tr("    THEN","    ТОГДА"):tr("    NOW","    СЕЙЧАС"),grView?"GR":"OUT",tr("Trace","След"),matchCaption(),fx.v(Quality)>.5f?"HQ 4x":"HQ 2x",tr("Phrase","Фраза")};
  bool on[]={fx.v(Limit)>.5f,fx.v(Treble)>.5f,fx.v(Tube)>.5f,fx.v(External)>.5f,B,page==0,page==1,page==2,false,fx.v(Bypass)>.5f,false,false,fx.v(Trace)>.5f,ticket!=0,fx.v(Quality)>.5f,fx.v(Phrase)>.5f};
  loadButton.setToggleState(fx.v(CoreLoad)>.5f,dontSendNotification);
  loadButton.setEnabled(fx.v(Iron)>0.f);
  b[12].setVisible(int(fx.v(Link))==3);
  const int rate=int(fx.v(RateMode));
  if(force){
    phraseBox.clear(dontSendNotification);
    phraseBox.addItemList(StringArray{tr("Phrase off","Фраза выкл."),tr("Phrase","Фраза"),tr("Contour","Контур")},1);
    loadButton.setButtonText(tr("Load","Нагрузка"));
    rateBox.clear(dontSendNotification);
    rateBox.addItemList(StringArray{"HQ 2x","HQ 4x","HQ 8x","HQ 16x",tr("Auto","Авто")},1);
  }
  phraseBox.setSelectedId(fx.v(Phrase)<.5f?1:(fx.v(PhraseContour)>.5f?3:2),dontSendNotification);
  const auto caption=tr("Auto","Авто")+(rate==3?String(" ")+String(fx.qualityNow.load())+"x":String());
  if(rateBox.getItemText(4)!=caption)rateBox.changeItemText(5,caption);
  rateBox.setSelectedId(rate?rate+2:(fx.v(Quality)>.5f?2:1),dontSendNotification);

  for(int i=0;i<16;++i){b[i].setButtonText(s[i]);b[i].setToggleState(on[i],dontSendNotification);}
  for(int i:{6,7}){d[i].setEnabled(on[2]);val[i].setEnabled(on[2]);d[i].setAlpha(on[2]?1.f:.45f);}
 }
 void timerCallback()override{
  checkMatch();
  bool changed=then!=(fx.v(Mood)>.5f);
  const auto serial=fx.restoreSerial.load();
  if(serial!=restored){
    restored=serial;auto& t=fx.state.state;
    ru=bool(t.getProperty("russian",true));page=jlimit(0,2,int(t.getProperty("view",0)));
    grView=bool(t.getProperty("grMeter",true));needle=grView?1:0;changed=true;
  }
  sync(changed);
  int now=-1;auto pt=getMouseXYRelative();for(int i=0;i<9;i++)if(d[i].getBounds().contains(pt))now=i;
  if(b[12].isVisible()&&b[12].getBounds().contains(pt))now=9;
  if(b[13].getBounds().contains(pt))now=10;
  if(rateBox.getBounds().contains(pt))now=11;
  if(phraseBox.getBounds().contains(pt))now=12;
  if(ceiling.getBounds().contains(pt))now=13;
  if(difference.getBounds().contains(pt))now=14;
  if(cut.getBounds().contains(pt))now=15;
  if(keySolo.getBounds().contains(pt))now=16;
  if(ironBox.getBounds().contains(pt))now=17;
  if(toneBox.getBounds().contains(pt))now=18;
  if(frontBox.getBounds().contains(pt))now=19;
  if(splitBox.getBounds().contains(pt))now=20;
  if(loadButton.getBounds().contains(pt))now=21;
  if(now!=hover){hover=now;since=Time::getMillisecondCounterHiRes();}
  for(int i=0;i<4;i++){float a=fx.meters[i].load();levels[i]=std::isfinite(a)?jmax(0.f,a):0;}
  for(int i=0;i<3;i++)hist[i][idx]=levels[i];idx=(idx+1)%260;
  float t=grView?1-levels[2]/24.f:(Decibels::gainToDecibels(levels[1],-48.f)+48)/54.f;
  needle+=.24f*(jlimit(0.f,1.f,t)-needle);
  repaint(296,92,520,232);repaint(24,380,1064,34);repaint(18,640,1076,38);if(changed)repaint();
 }
 void scope(Graphics& g){
  Graphics::ScopedSaveState save(g);g.setOrigin(296,92);Path clip;clip.addRoundedRectangle(0,0,520,232,9);g.reduceClipRegion(clip);g.fillAll(dark);
  if(!page){
   alArt::window(g,then,ru,jlimit(0.f,1.f,levels[3]),jlimit(0.f,1.f,levels[2]/24));
   text(g,"GR",17,13,32,20,13,skin.ice,true);text(g,String(-levels[2],1)+" dB",20,31,110,27,23,white,true,Justification::centredLeft);
  }else if(page==1){
   Point<float> c(260,346);float r=274;
   for(int i=0;i<=60;i++){
    float a=-.88f+1.76f*i/60;g.setColour(i>53&&!grView?skin.ember:skin.ice);
    g.drawLine({c.getPointOnCircumference(r,a),c.getPointOnCircumference(r+(i%10==0?15.f:6.f),a)},1.5f);
    if(i%10==0){auto p=c.getPointOnCircumference(r+31,a);text(g,String(grView?i*4/10-24:i*9/10-48),int(p.x)-18,int(p.y)-10,36,20,15,white,true);}
   }
   g.setColour(skin.ember);g.drawLine({c,c.getPointOnCircumference(r+12,-.88f+1.76f*needle)},2.5f);
   text(g,grView?"GR   /   dB":"OUT   /   dBFS",146,146,228,38,19,mist,true);
  }else{
   for(int i=0;i<=4;i++){g.setColour(Colour(0xff242b39));g.drawHorizontalLine(44+i*40,18,501);text(g,String(-15*i),2,35+40*i,35,18,12,mist);}
   for(int q:{0,1,2}){Path path;for(int i=0;i<260;i++){float a=hist[q][(idx+i)%260];float y=44+160*jlimit(0.f,1.f,q==2?a/30:-Decibels::gainToDecibels(a,-60.f)/60);
     if(i==0)path.startNewSubPath(40,y);else path.lineTo(40+i*1.78f,y);}
    auto cl=q==0?skin.ice:q==1?skin.lilac:skin.ember;g.setColour(cl);g.strokePath(path,PathStrokeType(1.5f));text(g,q==0?"IN":q==1?"OUT":"GR   /   0 ... -30 dB",q==0?34:q==1?96:174,7,q==2?154:58,26,14,cl,true);
   }
  }
 }
 void backdrop(Graphics& g,int i,int y){
  float x=float(cx[i]),v=fx.v(key[i]),r=diam[i]*.38f;auto c=tint(i);
  if(i==6){g.setGradientFill(ColourGradient(c.withAlpha(v*.52f),x,y,c.withAlpha(0.f),x+64,y,true));g.fillEllipse(x-64,y-64,128,128);return;}
  for(int j=1;j<=3;j++){
   g.setColour(c.withAlpha((.08f+.19f*v)/j));float a=r+8+j*(i==0?8-5*v:3+4*v);
   if(i==4||i==8){float dx=i==4?-j*(3+5*v):(2*v-1)*j*6;g.drawEllipse(x-r+dx,y-r,2*r,2*r,1.35f);}
   else if(i<2)g.drawEllipse(x-a,y-a*.74f,2*a,1.48f*a,1.f);
   else {Path p;for(int z=-63;z<=63;z++){float yy=y+(3+j*3)*std::sin(z*(i==3?.025f+v*.13f:.044f)+j*.57f)+(i==7?(v-.5f)*z*.5f:0);
    if(i==5)yy=y+(5+j*2)*std::sin(z*(.08f+v*.18f))*std::sin(z*.03f);
    if(z==-63)p.startNewSubPath(x+z,yy);else p.lineTo(x+z,yy);}g.strokePath(p,PathStrokeType(.9f));}
  }
 }
public:
 explicit Panel(Effect& e):AudioProcessorEditor(e),fx(e){
  auto& t=fx.state.state;ru=bool(t.getProperty("russian",true));page=jlimit(0,2,int(t.getProperty("view",0)));grView=bool(t.getProperty("grMeter",true));needle=grView?1:0;
  setLookAndFeel(&skin);setSize(1112,682);
  addAndMakeVisible(toneBox);toneBox.setBounds(155,300,106,28);toneBox.setTitle("Match Tone");
  addAndMakeVisible(splitBox);splitBox.setBounds(976,300,95,28);splitBox.setTitle("Tube Split");
  addAndMakeVisible(frontBox);frontBox.setBounds(41,333,220,31);
  addAndMakeVisible(ironBox);ironBox.setBounds(851,333,137,31);
  addAndMakeVisible(ceiling);addAndMakeVisible(cut);
  ceiling.setBounds(236,604,145,30);cut.setBounds(542,604,168,30);
  difference.setBounds(387,604,139,30);keySolo.setBounds(716,604,94,30);
  for(auto* bt:{&difference,&keySolo}){
   addAndMakeVisible(*bt);bt->setColour(TextButton::textColourOffId,white);
   bt->onStateChange=[this]{previewMode();};
  }
  for(int i=0;i<9;i++){
   auto& s=d[i];auto& l=val[i];int sz=diam[i],y=i<2?207:506;
   addAndMakeVisible(s);s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);s.setTextBoxStyle(Slider::NoTextBox,false,0,0);
   s.setRotaryParameters(3.83f,8.73f,true);s.setTitle(titles[key[i]]);s.setBounds(cx[i]-sz/2,y-sz/2,sz,sz);
   att.push_back(std::make_unique<A>(fx.state,ids[key[i]],s));
   s.onValueChange=[this,i]{repaint(cx[i]-(i<2?120:76),i<2?130:440,i<2?240:152,i<2?155:125);};
   addAndMakeVisible(l);l.setBounds(cx[i]-63,i<2?267:560,126,i<2?32:24);l.setEditable(false,true);l.setFont(FontOptions(i<2?23.f:16.f,Font::bold));l.setJustificationType(Justification::centred);
   l.onTextChange=[this,i]{auto a=val[i].getText().replaceCharacter(',','.').retainCharacters("0123456789.-+");if(!a.containsAnyOf("0123456789"))return;
    double n=a.getDoubleValue();int k=key[i];double v=k==Drive?n/80+.5:k==Input?n/40+.5:k==Bias?n/200+.5:k==Response?(std::log10(jmax(.1,n))+1)*.5:n*.01;
    set(k,float(jlimit(0.,1.,v)));};
  }
  for(auto* c:{&model,&bank,&link})addAndMakeVisible(*c);
  model.addItemList(models,1);model.setBounds(481,32,151,35);bank.setBounds(210,32,258,35);link.setBounds(645,32,135,35);
  int pos[][4]={{41,300,106,28},{851,300,54,28},{910,300,61,28},{678,334,138,30},{792,32,67,35},{296,334,91,30},{392,334,92,30},{489,334,93,30},{1039,32,53,35},{981,32,50,35},{869,26,102,46},{587,334,85,30},{20,604,86,30},{922,604,170,30},{826,604,88,30},{128,604,93,30}};
  for(int i=0;i<16;i++){auto& a=b[i];addAndMakeVisible(a);a.setBounds(pos[i][0],pos[i][1],pos[i][2],pos[i][3]);a.setColour(TextButton::textColourOnId,dark);a.setColour(TextButton::textColourOffId,white);
   a.onClick=[this,i]{
    if(i==13){matchClick();sync(false);repaint();return;}
    int k=i==0?Limit:i==1?Treble:i==2?Tube:i==3?External:i==9?Bypass:i==10?Mood:i==12?Trace:i==14?Quality:i==15?Phrase:-1;
    if(k>=0)set(k,fx.v(k)>.5f?0.f:1.f);
    else if(i==4)fx.selectBank();
    else if(i==8){ru=!ru;fx.state.state.setProperty("russian",ru,nullptr);}
    else if(i==11){grView=!grView;page=1;fx.state.state.setProperty("grMeter",grView,nullptr);}
    else page=i-5;
    fx.state.state.setProperty("view",page,nullptr);sync(true);repaint();
   };
  }
  b[9].setComponentID("power");b[10].setComponentID("then");
  b[14].setVisible(false);b[15].setVisible(false);
  addAndMakeVisible(phraseBox);phraseBox.setBounds(112,604,116,30);phraseBox.setTitle("Phrase mode");
  phraseBox.onChange=[this]{
    const int id=phraseBox.getSelectedId();if(!id)return;
    if(id>1)set(PhraseContour,id==3?1.f:0.f);
    set(Phrase,id>1?1.f:0.f);
  };
  addAndMakeVisible(loadButton);loadButton.setColour(TextButton::textColourOnId,dark);loadButton.setColour(TextButton::textColourOffId,white);loadButton.setBounds(994,333,77,31);
  loadButton.onClick=[this]{set(CoreLoad,fx.v(CoreLoad)>.5f?0.f:1.f);};
  addAndMakeVisible(rateBox);rateBox.setBounds(b[14].getBounds());rateBox.setTitle("Lamp Rate");
  rateBox.onChange=[this]{
    int id=rateBox.getSelectedId();if(id<1)return;
    if(id<=2)set(Quality,id==2?1.f:0.f);
    set(RateMode,id<=2?0.f:float(id-2)/3.f);
  };
  sync(true);splitAttach=std::make_unique<CA>(fx.state,ids[TubeSplit],splitBox);frontAttach=std::make_unique<CA>(fx.state,ids[InputIron],frontBox);toneAttach=std::make_unique<CA>(fx.state,ids[Matched],toneBox);ironAttach=std::make_unique<CA>(fx.state,ids[Iron],ironBox);rangeAttach=std::make_unique<CA>(fx.state,ids[RangeGR],ceiling);
  hpAttach=std::make_unique<CA>(fx.state,ids[KeyHP],cut);ma=std::make_unique<CA>(fx.state,ids[Model],model);la=std::make_unique<CA>(fx.state,ids[Link],link);
  bank.onChange=[this]{int n=bank.getSelectedId()-1;if(n>=0)fx.loadPreset(n);};
  startTimerHz(30);
 }
 void visibilityChanged()override{if(!isShowing())fx.monitor.store(0);}
 ~Panel()override{difference.onStateChange=nullptr;keySolo.onStateChange=nullptr;fx.monitor.store(0);stopTimer();if(ticket)stopMatch();setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{
  g.fillAll(then?Colour(0xff0e1119):Colour(0xff0c161c));
  auto box=[&](int x,int y,int w,int h){g.setColour(then?Colour(0xff191f2b):Colour(0xff152630));g.fillRoundedRectangle(float(x),float(y),float(w),float(h),9);};
  text(g,"AFTERLIGHT HQ",22,11,182,34,22,white,true,Justification::centredLeft);
  Path tag;
  tag.restoreFromString("m 7 21 l 18 1 m 8 16 l 30 4 m 8 16 l 26 19 m 24 16 l 28 10 m 30 7 l 31 6 m 30 17 l 42 0 m 36 16 l 48 1 m 42 16 l 47 10 m 50 6 l 52 4 m 49 16 l 54 10 52 15 62 10 61 15 67 13 m 76 10 q 70 9 66 16 l 76 11 56 29 83 14 m 97 4 q 90 0 81 14 q 80 19 96 11 m 96 17 l 105 3 106 14 118 0 m 137 2 q 107 11 127 10 q 144 10 115 21");
  g.setColour(mist.withAlpha(.68f));g.strokePath(tag,PathStrokeType(1.4f),AffineTransform::scale(.76f).translated(18,46));
  text(g,tr("PRESET","ПРЕСЕТ"),212,9,175,20,13,mist,true,Justification::centredLeft);
  text(g,tr("CELL","ЯЧЕЙКА"),483,9,145,20,13,mist,true,Justification::centredLeft);
  text(g,tr("STEREO LINK","СВЯЗЬ КАНАЛОВ"),647,9,145,20,13,mist,true,Justification::centredLeft);
  box(20,88,262,286);box(830,88,262,286);box(20,418,1072,177);
  scope(g);
  for(int i=0;i<3;i++){
   int x=33+i*357;float v=i==2?levels[2]:Decibels::gainToDecibels(levels[i],-60.f);
   float amt=jlimit(0.f,1.f,i==2?v/30:(v+60)/60);auto cl=i==2?skin.ember:i==1?skin.lilac:skin.ice;
   text(g,i==0?"IN":i==1?"OUT":"GR",x,381,37,28,13,cl,true);
   g.setColour(Colour(0xff313846));g.fillRect(x+46,393,216,4);
   g.setColour(cl);g.fillRect(float(x+46+(i==2?216*(1-amt):0)),393.f,216*amt,4.f);
   text(g,i<2&&v<=-60?String::fromUTF8("−∞"):String(i==2?-v:v,1)+" dB",x+264,381,74,28,14,white);
  }
  const char* eng[]={"Peak reduction","Make-up gain","Input","Response","Memory","Mid presence","Drive","Bias","Mix"};
  const char* rus[]={"Сжатие","Компенсация","Вход","Отклик","Память","Середина ключа","Насыщение","Смещение","Баланс"};
  for(int i=0;i<9;i++){backdrop(g,i,i<2?207:506);text(g,tr(eng[i],rus[i]),cx[i]-74,i<2?99:427,148,25,i<2?19:16,white,true);}
  text(g,tip(),24,642,1064,31,16,hover<0?mist:white);
 }
};

