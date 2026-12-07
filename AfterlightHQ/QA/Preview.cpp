#include "../Source/Plugin.cpp"
#include <cstdio>
int main(){
 ScopedJuceInitialiser_GUI init;
 auto p=std::make_unique<Effect>();p->setRateAndBufferSizeDetails(48000,128);p->prepareToPlay(48000,128);
 if(p->v(RateMode)!=0||p->v(TubeSplit)!=0||p->v(InputIron)!=0||p->v(Matched)!=1)return 21;
 AudioBuffer<float> audio(2,128);MidiBuffer midi;
 for(int j=0;j<12;++j){
  p->loadPreset(j);
  p->reset();
  auto set=[&](int i,float x){p->state.getParameter(ids[i])->setValueNotifyingHost(x);};
  set(PhraseContour,j==0);set(CoreLoad,j==0);set(RateMode,j==0?1.f:j==1?2.f/3.f:0.f);set(TubeSplit,j==0?1.f:0.f);set(InputIron,j==0?1.f/3:j==1?1.f:0.f);set(Matched,j==1?0.f:1.f);set(Iron,j==0?2.f/3.f:j==1?1.f:0.f);set(RangeGR,j==0?.6f:0.f);set(KeyHP,j==0?3.f/7:0.f);set(Phrase,j!=1);set(Quality,j!=1);set(Link,j==0?.75f:1.f);set(Mood,j!=1);p->state.state.setProperty("view",j%3,nullptr);p->state.state.setProperty("russian",j!=1,nullptr);
  std::unique_ptr<AudioProcessorEditor> e(j<3?p->createEditor():nullptr);
  double sum=0,pk=0;int k=0;
  for(int b=0;b<750;b++){
   for(int i=0;i<128;i++,k++){
    double t=k/48000., a=fmod(t,.42);
    float z=float(.48*exp(-a*6)*(sin(1382*t)+.37*sin(2758*t)+.19*sin(5570*t)));
    for(int c=0;c<2;c++)audio.setSample(c,i,z);
   }
   p->processBlock(audio,midi);
   for(int i=0;i<128;i++){double x=audio.getSample(0,i);if(!std::isfinite(x))return 2;sum+=x*x;pk=std::max(pk,std::abs(x));}
   if(e && b%12==0)MessageManager::getInstance()->runDispatchLoopUntil(1);
  }
  if(e){
   auto im=e->createComponentSnapshot(e->getLocalBounds());MemoryOutputStream png;
   if(!PNGImageFormat().writeImageToStream(im,png)||!File::getCurrentWorkingDirectory().getChildFile("View"+String(j)+".png").replaceWithData(png.getData(),png.getDataSize()))return 3;
  }
  if(j==0){
    int tested=0;
    for(auto* child:e->getChildren())if(auto* box=dynamic_cast<ComboBox*>(child))if(box->getTitle()=="Lamp Rate"){
      for(int id:{1,2,3,4,5}){
        box->setSelectedId(id,sendNotificationSync);
        p->qualityNow.store(8);
        MessageManager::getInstance()->runDispatchLoopUntil(55);
        if(p->v(RateMode)!=std::max(0,id-2)||box->getSelectedId()!=id)return 38;
        if(id<3&&p->v(Quality)!=id-1)return 39;
        ++tested;
      }
    }
    if(tested!=5)return 40;
    int modes=0;
    for(auto* child:e->getChildren()){
      if(auto* box=dynamic_cast<ComboBox*>(child);box&&box->getTitle()=="Phrase mode"){
        for(int id:{1,2,3}){
          box->setSelectedId(id,sendNotificationSync);
          if(p->v(Phrase)!=float(id>1)||(id>1&&p->v(PhraseContour)!=float(id==3)))return 41;
          ++modes;
        }
      }
    }
    if(modes!=3)return 42;
    p->selectBank();set(CoreLoad,0);set(PhraseContour,0);p->selectBank();
    if(!p->v(CoreLoad)||!p->v(PhraseContour))return 43;
    p->selectBank();if(p->v(CoreLoad)||p->v(PhraseContour))return 44;
    puts("PASS Contour menu and A/B with Core Load");
    puts("PASS editor menu 2x/4x/8x/16x/Auto + caption update");
  }
  printf("%02d rms %.2f peak %.2f\n",j,10*log10(sum/k),20*log10(pk));
  if(pk<1e-5)return 4;
 }
 p->state.getParameter(ids[Iron])->setValueNotifyingHost(1.f);p->selectBank();p->state.getParameter(ids[Iron])->setValueNotifyingHost(1.f/3);p->loadPreset(3);p->selectBank();if(p->v(Iron)!=3||p->v(Model)!=6)return 5;
 MemoryBlock block;p->getStateInformation(block);Effect copy;copy.setStateInformation(block.getData(),int(block.getSize()));
 for(int i=0;i<Count;i++)if(copy.v(i)!=p->v(i))return 6;
 copy.selectBank();if(copy.v(Iron)!=1||copy.v(Model)!=0)return 7;
 // Simulate the previous APVTS schema, including both comparison banks.
 auto tree=p->state.copyState();
 tree.setProperty("schema",2,nullptr);
 for(auto id:{"contour","coreLoad"}){
  tree.removeChild(tree.getChildWithProperty("id",id),nullptr);
  for(auto bank:{"bankA_","bankB_"})tree.removeProperty(juce::Identifier(juce::String(bank)+id),nullptr);
 }
 tree.removeChild(tree.getChildWithProperty("id","rateMode"),nullptr);
 for(auto prop:{"bankA_rateMode","bankB_rateMode"})tree.removeProperty(prop,nullptr);
 MemoryBlock state98;
 if(auto xml=tree.createXml()) AudioProcessor::copyXmlToBinary(*xml,state98);
 Effect old98;for(auto id:{PhraseContour,CoreLoad})old98.state.getParameter(ids[id])->setValueNotifyingHost(1.f);old98.state.getParameter(ids[RateMode])->setValueNotifyingHost(1.f);
 old98.setStateInformation(state98.getData(),int(state98.getSize()));
 if(old98.v(CoreLoad)!=0||old98.v(PhraseContour)!=0||old98.v(RateMode)!=0||old98.v(Iron)!=3)return 34;
 old98.selectBank();if(old98.v(RateMode)!=0)return 35;
 old98.state.getParameter(ids[RateMode])->setValueNotifyingHost(1.f);
 old98.selectBank();if(old98.v(RateMode)!=0)return 36;
 old98.selectBank();if(old98.v(RateMode)!=3)return 37;
 puts("PASS 0.9.8 migration and rate A/B");
 tree.removeChild(tree.getChildWithProperty("id","tubeSplit"),nullptr);
 for(auto prop:{"bankA_tubeSplit","bankB_tubeSplit"})tree.removeProperty(prop,nullptr);
 MemoryBlock state97;
 if(auto xml=tree.createXml()) AudioProcessor::copyXmlToBinary(*xml,state97);
 Effect old97;old97.state.getParameter(ids[TubeSplit])->setValueNotifyingHost(1.f);
 old97.setStateInformation(state97.getData(),int(state97.getSize()));
 if(old97.v(TubeSplit)!=0||old97.v(Iron)!=3)return 30;
 old97.selectBank();if(old97.v(TubeSplit)!=0)return 31;
 old97.state.getParameter(ids[TubeSplit])->setValueNotifyingHost(1.f);
 old97.selectBank();if(old97.v(TubeSplit)!=0)return 32;
 old97.selectBank();if(old97.v(TubeSplit)!=1)return 33;
 puts("PASS 0.9.7 migration and independent tube A/B");
 tree.removeChild(tree.getChildWithProperty("id","inputIron"),nullptr);
 for(auto prop:{"bankA_inputIron","bankB_inputIron"})tree.removeProperty(prop,nullptr);
 MemoryBlock state96;
 if(auto xml=tree.createXml()) AudioProcessor::copyXmlToBinary(*xml,state96);
 Effect old96;old96.state.getParameter(ids[InputIron])->setValueNotifyingHost(1.f);
 old96.setStateInformation(state96.getData(),int(state96.getSize()));
 if(old96.v(InputIron)!=0||old96.v(Matched)!=1||old96.v(Iron)!=3)return 26;
 old96.selectBank();if(old96.v(InputIron)!=0)return 27;
 old96.state.getParameter(ids[InputIron])->setValueNotifyingHost(1.f);
 old96.selectBank();if(old96.v(InputIron)!=0)return 28;
 old96.selectBank();if(old96.v(InputIron)!=3)return 29;
 puts("PASS 0.9.6 migration and independent input + output iron A/B");
 tree.removeChild(tree.getChildWithProperty("id","matchedTone"),nullptr);
 for(auto prop:{"bankA_matchedTone","bankB_matchedTone"})tree.removeProperty(prop,nullptr);
 tree.setProperty("schema",2,nullptr);
 MemoryBlock state95;
 if(auto xml=tree.createXml()) AudioProcessor::copyXmlToBinary(*xml,state95);
 Effect old95;old95.setStateInformation(state95.getData(),int(state95.getSize()));
 if(old95.v(Matched)!=0||old95.v(Iron)!=3)return 22;
 old95.selectBank();if(old95.v(Matched)!=0||old95.v(Iron)!=1)return 23;
 old95.state.getParameter(ids[Matched])->setValueNotifyingHost(1.f);
 old95.selectBank();if(old95.v(Matched)!=0)return 24;
 old95.selectBank();if(old95.v(Matched)!=1)return 25;
 puts("PASS 0.9.5 schema 2 and independent matchedTone A/B");
 tree.setProperty("schema",1,nullptr);
 tree.removeChild(tree.getChildWithProperty("id","iron"),nullptr);
 for(auto prop:{"bankA_iron","bankB_iron"})tree.removeProperty(prop,nullptr);
 tree.removeChild(tree.getChildWithProperty("id","stereoTrace"),nullptr);
 for(auto prop:{"bankA_stereoTrace","bankB_stereoTrace"})tree.removeProperty(prop,nullptr);
 MemoryBlock legacy;
 if(auto xml=tree.createXml()) AudioProcessor::copyXmlToBinary(*xml,legacy);
 Effect prior;prior.state.getParameter(ids[Iron])->setValueNotifyingHost(1.f);prior.setStateInformation(legacy.getData(),int(legacy.getSize()));
 if(prior.v(Matched)!=0||prior.v(Iron)!=0||prior.v(Trace)!=0)return 8;
 for(int k=0;k<Trace;k++)if(prior.v(k)!=p->v(k))return 9;
 prior.selectBank();if(prior.v(Matched)!=0||prior.v(Iron)!=0||prior.v(Trace)!=0)return 10;
 puts("Schema 1 migration, recall, A/B and presets passed");
}
