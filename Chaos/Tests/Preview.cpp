#include "../Source/Editor.h"
#include <iostream>
#include <fstream>
using namespace chaos;
int main(){
 ScopedJuceInitialiser_GUI init;
 auto p=std::make_unique<Processor>();p->prepareToPlay(48000,128);Editor ed(*p);
 auto dir=File::getCurrentWorkingDirectory().getChildFile("Previews/Rift"); dir.createDirectory();
 auto save=[&](Image im,String name){FileOutputStream f(dir.getChildFile(name+".png")); f.setPosition(0);f.truncate();if(!PNGImageFormat{}.writeImageToStream(im,f))std::exit(3);};
 ed.panel.phase=1.7f;
 auto shot=[&](String n){save(ed.panel.createComponentSnapshot(ed.panel.getLocalBounds()),n);};
 shot("Rift");
 auto& ui=ed.panel;
 auto click=[&](int id){
   auto pt=ui.area(id).getCentre();auto t=Time::getCurrentTime();
   if(ui.hit(pt)!=id)std::exit(11);
   MouseEvent event(Desktop::getInstance().getMainMouseSource(),pt,ModifierKeys::leftButtonModifier,1,0,0,0,0,&ui,&ui,t,pt,t,1,false);
   ui.mouseDown(event);ui.mouseUp(event);
 };
 if(!p->index(Processor::Then))return 38;
 auto base=p->snapshot();
 auto selectNow=[&]{
   Pt pt(819,24);auto t=Time::getCurrentTime();
   MouseEvent e(Desktop::getInstance().getMainMouseSource(),pt,ModifierKeys::leftButtonModifier,1,0,0,0,0,&ui,&ui,t,pt,t,1,false);
   ui.mouseDown(e);ui.mouseUp(e);
 };
 selectNow();shot("Now");if(p->index(Processor::Then))return 39;
 click(Panel::Lever);if(p->snapshot()!=base)return 40;
 if(!p->current().freeSound||!p->lockTime)return 31;
 click(Panel::Make);auto a=p->snapshot();click(28);auto b=p->snapshot();
 if(a[0]!=b[0]||a[4]!=b[4]||a[5]==b[5]||a[6]==b[6]||a[7]==b[7])return 32;
 click(Panel::Back);if(p->snapshot()!=a)return 33;
 click(Panel::Forward);if(p->snapshot()!=b)return 34;
 click(29);if(p->current().freeSound)return 35;
 MemoryBlock old;{MemoryOutputStream os(old,false);for(int v:{0x43485331,1,0,4,0,1,3})os.writeInt(v);for(int i=0;i<9;i++)os.writeFloat(a[i]);}
 p->setStateInformation(old.getData(),int(old.getSize()));if(p->current().freeSound||p->index(0)!=int(std::round(p->p[0]->convertFrom0to1(a[0]))))return 36;
 std::cout<<"New sound, mutation, undo, redo, CHS1 legacy OK\n";
 if(p->index(Processor::Then))return 41;
 MemoryBlock legacy;{MemoryOutputStream os(legacy,false);for(int v:{0x43485332,1,0,3,0,1,3})os.writeInt(v);for(int i=0;i<10;i++)os.writeFloat(a[i]);}
 p->setStateInformation(legacy.getData(),int(legacy.getSize()));if(p->index(Processor::Then)||!p->current().freeSound)return 42;
 click(29);click(Panel::Lever);
 click(Panel::Russian);click(Panel::Hold);click(3);click(6);click(Panel::Make);
 if(p->index(1)!=3||p->index(2)!=2||p->index(3)!=1||p->lang!=0)return 12;
 auto seed=p->index(0);click(Panel::Back);click(Panel::Forward);if(p->index(0)!=seed)return 13;
 AudioBuffer<float> out(2,128);MidiBuffer midi;p->processBlock(out,midi);if(out.getMagnitude(0,128)==0)return 14;
 click(Panel::Stop);p->processBlock(out,midi);if(out.getMagnitude(0,128)!=0)return 15;
 click(Panel::Shot);click(Panel::English);click(26);if(!p->lockTime||p->lang!=1||p->index(3))return 16;
 for(int n=0;n<=36;n++){auto r=ui.keyRect(n);if(ui.keyAt({r.getCentreX(),r.getBottom()-5})!=48+n)return 17;}
 click(Panel::Russian);click(0);click(Panel::Style);
 for(int m=0;m<4;m++)for(int h=0;h<2;h++){
   click(m);click(Panel::Shot+h);
   for(int i=0;i<9;i++){
     click(Panel::Styles+i);
     if(ui.selection()!=i||p->index(0)!=ui.sounds[m*18+h*9+i].seed)return 18;
     if(i==3&&m==1&&!h)shot("Bank");
     if(i==0&&m==3&&h){click(Panel::English);shot("EN");click(Panel::Russian);}
     p->processBlock(out,midi);
   }
 }
 click(27);if(ui.library)return 20;
 click(Panel::Next);if(ui.selection()!=0)return 21;
 click(Panel::Prev);if(ui.selection()!=8)return 22;
 shot("Absolute");
 for(int m=0;m<4;m++){
   click(m);
   for(int i=0;i<5;i++){
     ui.hover(Panel::Dials+i,100);ui.tickHelp(5099);if(ui.detailed)return 23;
     if(!m&&!i)shot("Short");
     ui.tickHelp(5100);if(!ui.detailed)return 24;
     if(m==1&&i==1)shot("Detail");
     if(!m&&!i)shot("Time");
   }
 }
 ui.hover(25,0);shot("Idea");ui.hover(-1,0);
 if(ui.detailed)return 25;
 std::cout<<"PASS: 72 presets, arrows, 4999/5000ms, hover exit, preview, keys, Stop\\n";
 p->skin=5;click(Panel::English);p->lockTime=true;float length=p->val(4);
 for(int i=0;i<78;i++)p->generate(100+i);
 if(p->cursor()!=std::pair{63,64}||length!=p->val(4))return 4;
 for(int i=0;i<63;i++)if(!p->recall(-1)||p->index(0)!=176-i)return 5;
 if(p->recall(-1)||!p->recall(1))return 6;
 p->generate(123456);if(!p->recall(-1)||p->index(0)!=115)return 7;
 MemoryBlock data;p->getStateInformation(data);auto q=std::make_unique<Processor>();q->setStateInformation(data.getData(),(int)data.getSize());
 if(!q->index(Processor::Then))return 43;
 if(q->cursor()!=p->cursor()||!q->lockTime||q->skin!=3||q->lang!=1||!q->recall(1)||q->index(0)!=123456)return 8;
 std::cout<<"PASS: Rift legacy migration, 64-patch history overflow, branch recall, duration lock, save + restore\n";
 p->kill=true;p->processBlock(out,midi); std::ofstream file("build/then.raw",std::ios::binary);
 for(int fam=0;fam<5;fam++){
   const auto& patch=ui.sounds[18*(fam%4)+12];
   p->change(1,float(fam%4));p->change(2,float(patch.inner));p->change(3,1);p->change(Processor::Free,float(fam==4));
   p->change(0,float(fam==4?394271:patch.seed));p->change(4,1.4f);p->change(5,.68f);p->change(6,.53f);p->change(7,.41f);
   for(int variant=0;variant<3;variant++){
     p->reset();p->change(Processor::Then,float(variant==1)); midi.addEvent(MidiMessage::noteOn(1,52,.75f),0);
     for(int j=0;j<750;j++){
      if(j==300&&variant==2)p->change(Processor::Then,1);
      if(j==560)midi.addEvent(MidiMessage::noteOff(1,52),0);
      p->processBlock(out,midi);
      for(int ch=0;ch<2;ch++)file.write((char*)out.getReadPointer(ch),128*4);
     }
   }
 }
 std::cout<<"PASS: old CHS1/CHS2, lever, CHS3, render 5 x 3\n";
}


