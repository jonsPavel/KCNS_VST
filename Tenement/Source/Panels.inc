// Common graph coordinates use a fixed layout so edits cannot move the target.
auto rack=p.rack();
const float amt=(p.num(RoleId)>Off&&p.num(RoleId)<Desk)?.01f*std::min(p.get(Power),p.get(Limit)):0.f;
auto line=[&](float x,float y,float xx,float yy,float alpha=.18f){
    g.setColour(dim.withAlpha(alpha));g.drawLine(x,y,xx,yy,1.f);};
const int x0=38,y0=380,gw=405,gh=130;
g.setColour(Colours::black.withAlpha(.2f));g.fillRoundedRectangle(26,367,430,171,6);
if(page==4){
    bool vocals=vocal::eligible(p.num(RoleId));
    button(Overlap,{475,369,vocals?137:182,30},label(Overlap),!showTimbre&&!(vocals&&showMix));
    button(ColourView,{vocals?619:665,369,vocals?101:182,30},label(ColourView),showTimbre);
    if(vocals)button(MixView,{727,369,120,30},label(MixView),showMix);
    if(vocals&&showMix){
        #include "VocalMixPanel.inc"
        txt(help(hover,Time::getMillisecondCounter()-entered>=5000),{26,545,823,39},15,amber,Justification::centredLeft);
        return;
    }
}
if(page!=3&&page!=8&&!(page==4&&showTimbre)){
    for(int i=0;i<5;i++)line(x0,y0+i*gh*.25f,x0+gw,y0+i*gh*.25f);
    for(int i=0;i<=6;i++)line(x0+gw*i/6.f,y0,x0+gw*i/6.f,y0+gh);
}
if(page<=3){
    int on=page==1?EqOn:page==2?CompOn:FieldOn;
    button(on,{481,370,109,28},p.num(on)?tr("Включён","Enabled"):tr("Обход","Bypass"),p.num(on));
    if(page==2){
        button(VocalAuto,{597,370,115,28},label(VocalAuto),p.num(VocalAuto));
        button(VocalMatch,{719,370,128,28},String("+")+String(p.get(VocalMatch),2)+" dB");
    }
    if(page==1)txt(amt==0?tr("Оригинал · 0%","Original · 0%"):tr("Власть  ","Control  ")+String(amt*100,1)+" %",
        {607,369,238,28},15,dim,Justification::centredRight);
}
if(page==1 || page==2){
    bool eq=page==1;
    Path curve;
    for(int i=0;i<=162;i++){
        float t=i/162.f,db=-48+48*t;
        float y=eq?.5f-Modules::responseDb(float(25*std::pow(800.,t)),p.rate.load(),amt,rack)/18.f:
            -(db-Modules::reductionDb(db,amt,rack))/48.f;
        if(!i)curve.startNewSubPath(x0,y0+sat(y)*gh);
        else curve.lineTo(x0+t*gw,y0+sat(y)*gh);
    }
    if(!eq)line(x0,y0+gh,x0+gw,y0,.45f);
    else line(x0,y0+gh*.5f,x0+gw,y0+gh*.5f,.55f);
    g.setColour(light);g.strokePath(curve,PathStrokeType(2.3f));
    txt(eq?"25 Hz":"-48 dB",{38,510,87,24},13,dim,Justification::centredLeft);
    txt(eq?"20 kHz":"0 dB",{347,510,95,24},13,dim,Justification::centredRight);
    if(eq){
        txt("700 Hz",{194,510,93,24},13,dim);
        txt("+9 dB",{45,380,52,19},12,dim);txt("-9 dB",{45,491,52,19},12,dim);
        dial(LoGain,538,458,63);dial(MidGain,665,457,76);dial(HiGain,790,457,57);
        txt("160 Hz",{484,514,108,23},13,amber);txt("1.8 kHz",{612,514,106,23},13,amber);
        txt("7 kHz",{739,514,102,23},13,amber);
    }else{
        auto db=p.detector.load();
        float x=x0+gw*sat((db+48)/48),y=y0+gh*sat((Modules::reductionDb(db,amt,rack)-db)/48);
        g.setColour(amber);g.fillEllipse(x-4,y-4,8,8);
        txt(tr("Вход, дБ","Input dB"),{180,510,112,22},14,dim);
        dial(Thresh,550,457,73);dial(Ratio,689,458,58);
        txt("GR",{759,421,84,21},14,dim);txt(String(p.reduction.load(),1)+" dB",{755,448,92,28},18,amber);
        int id=p.lastVocal.load();
        auto first=tr("Шёпот → Вдох","Whisper → Breath");
        auto last=tr("Вдох → Шёпот","Breath → Whisper");
        String status=tr("Атака 6 мс    /    Возврат 110 мс","Attack 6 ms    /    Release 110 ms");
        if(p.num(VocalAuto)){
            if(!vocal::eligible(p.num(RoleId)))status=tr("Выбери Лид или Дабл","Choose Lead or Double");
            else if(id<0&&p.earlyWhisper.load())status=first;
            else if(id<0)status=tr("Слушать и Собрать · нужно больше голоса","Listen + Build · need active vocal");
            else if(!id)status=tr("Сборка · оставлен обход","Build · bypass retained");
            else status=(vocal::whisperFirst(id)?first:id==3||id==6?last:vocal::breath(id).comp?tr("Вдох","Breath"):tr("Шёпот","Whisper"))+
                 " / Dyn "+String(p.trialContrast.load(),1)+" / HF "+String(p.trialFocus.load(),1)+" dB";
        }
        if(!p.num(VocalAuto)&&p.earlyWhisper.load()&&vocal::eligible(p.num(RoleId)))status=first;
        txt(status,{472,514,375,22},14,dim);
    }
}else if(page==3){
    float cx=241,cy=449;
    for(int i:{36,69}){g.setColour(dim.withAlpha(.25f));g.drawEllipse(cx-i,cy-i,2.f*i,2.f*i,1);}
    line(cx-69,cy-69,cx+69,cy+69);line(cx+69,cy-69,cx-69,cy+69);
    line(cx,cy-70,cx,cy+70,.4f);
    txt("L",{104,384,48,18},14,dim);txt("R",{328,384,48,18},14,dim);
    g.setColour(light.withAlpha(.54f));
    for(auto& sample:p.scope){
        uint32_t v=sample.load(std::memory_order_relaxed);if(!v)continue;
        float l=(int(v&65535)-32768)/32768.f,r=(int(v>>16)-32768)/32768.f;
        g.fillEllipse(cx+34*(r-l)-1,cy-34*(l+r)-1,2.5f,2.5f);
    }
    button(YardLearn,{599,370,99,28},label(YardLearn),p.num(YardLearn));
    button(RoomKey,{707,370,138,28},p.num(RoomKey)?tr("Внешний ключ","External key"):tr("Карта","Map"),p.num(RoomKey));
    dial(Spread,537,454,64);dial(Early,663,453,78);dial(RoomGuard,788,454,56);
    float rho=p.correlation.load();
    txt(tr("Связь","Corr.")+"  "+String(rho,2),{36,497,123,25},15,rho<0?amber:light);
    txt(tr("Панорама  ","Pan  ")+String(p.get(Pan),1),{316,497,127,25},15,dim);
    float loss=-20*std::log10(1-p.roomDrop.load());
    txt(tr("Комната   ","Room   ")+String(-loss,1)+" dB",{477,515,145,21},14,amber);
    g.setColour(dim.withAlpha(.25f));g.fillRect(626,523,212,4);
    g.setColour(amber);g.fillRect(626,523,int(212*sat(loss/12.f)),4);
}else if(page==8){
    bool on=p.num(BasementOn);
    button(BasementOn,{475,369,100,30},on?tr("Включён","Enabled"):tr("Обход","Bypass"),on);
    button(BasementLearn,{583,369,108,30},label(BasementLearn),p.num(BasementLearn));
    button(Small,{699,369,148,30},label(Small),p.smallSpeaker.load());
    dial(SubDb,532,455,70);dial(Translate,664,455,78);dial(CenterBass,794,457,55);
    float v[11]{};if(on)for(int i=0;i<11;i++)v[i]=p.bassReadout[i].load();
    txt(v[0]>0?String(v[0],1)+" Hz":tr("Нет тона","No pitch"),{36,376,159,36},25,paper);
    txt(v[0]>0?tr("Периодичность   ","Periodicity   ")+String(int(v[1]*100))+" %":"--",{201,377,238,30},15,dim);
    float mx=1.e-6f;for(int i=6;i<11;i++)mx=std::max(mx,v[i]);
    for(int i=0;i<5;i++){
        int x=51+78*i;float h=72*sat(1.f+std::log10(std::max(1.e-6f,v[i+6]/mx))/2.4f);
        g.setColour(dim.withAlpha(.12f));g.fillRect(x,419,64,72);
        g.setColour(i?light:amber);g.fillRect(float(x),491-h,64.f,h);
        txt(i?String("H")+String(i+1):String("F0"),{x,491,64,21},14,dim);
    }
    txt(tr("Гармоники на входе","Input harmonics"),{47,510,386,25},14,dim);
    auto ratio=[&](float x){return v[2]>1.e-9f?String(10*std::log10(std::max(1.e-9f,x/v[2])),1):String("--");};
    button(QuickBass,{475,513,120,25},label(QuickBass),p.num(QuickBass));
    txt(String("150 Hz    ")+ratio(v[3])+String::fromUTF8("  →  ")+ratio(v[4])+" dB",{598,511,249,26},16,amber);
}else if(page==7){
    bool enabled=p.num(PulseOn);
    button(PulseOn,{475,369,100,30},enabled?tr("Включён","Enabled"):tr("Обход","Bypass"),enabled);
    button(PulseLearn,{583,369,108,30},label(PulseLearn),p.num(PulseLearn));
    int hits=p.pulseHits.load();
    String status=tr("Форма удара","Transient shaper");
    if(p.num(PulseLearn)&&hits>=0)status=hits?String(hits)+tr(" атак"," onsets"):tr("Без изменений","No change");
    txt(status,{697,369,150,30},15,dim);
    dial(PulseAttack,533,455,76);dial(PulseBody,666,456,69);dial(PulseTail,792,456,61);
    auto end=p.pulseEnd.load(std::memory_order_acquire);
    Path dry,shaped,area;area.startNewSubPath(x0,y0+gh);
    for(unsigned j=0;j<240;j++){
        auto pair=enabled?p.pulseTrace[(end+j)%240].load(std::memory_order_relaxed):0u;
        auto height=[&](uint32_t v){
            float db=v?20.f*std::log10(v/32767.5f):-96.f;
            return y0+gh-sat((db+60.f)/66.f)*(gh-2);
        };
        float x=x0+gw*j/239.f,a=height(pair&65535),b=height(pair>>16);
        if(j){dry.lineTo(x,a);shaped.lineTo(x,b);}else{dry.startNewSubPath(x,a);shaped.startNewSubPath(x,b);}
        area.lineTo(x,b);
    }
    area.lineTo(x0+gw,y0+gh);area.closeSubPath();
    g.setColour(light.withAlpha(.10f));g.fillPath(area);
    g.setColour(amber);g.strokePath(dry,PathStrokeType(1.4f));
    g.setColour(light);g.strokePath(shaped,PathStrokeType(1.9f));
    txt("-2.4 s",{34,511,55,22},13,dim);
    txt(tr("Вход","Input"),{116,511,96,22},14,amber);
    txt(tr("С огибающей","Shaped"),{215,511,115,22},14,light);
    txt(tr("Сейчас","Now"),{375,511,67,22},14,dim);
    txt(tr("Власть   ","Control   ")+String(amt*100,1)+" %",{482,513,360,23},15,dim);
}else if(page==6){
    bool on=p.num(WhisperOn);
    button(WhisperOn,{475,369,100,30},on?tr("Включён","Enabled"):tr("Обход","Bypass"),on);
    button(WhisperLearn,{583,369,108,30},label(WhisperLearn),p.num(WhisperLearn));
    button(Delta,{699,369,148,30},label(Delta),p.monitorRemoved.load());
    dial(WhisperThreshold,533,455,76);
    dial(WhisperRange,666,456,65);
    dial(WhisperGuard,792,457,55);
    auto end=p.historyEnd.load(std::memory_order_acquire);
    Path linePath,area;
    float maxRecent=0;
    area.startNewSubPath(x0,y0);
    for(unsigned j=0;j<240;j++){
        auto a=on?p.reductionHistory[(end+j)%240].load(std::memory_order_relaxed):0.f;
        float db=-20.f*std::log10(std::max(1.e-5f,1-a));
        if(j>=230)maxRecent=std::max(maxRecent,db);
        float x=x0+gw*j/239.f,y=y0+1+sat(db/12)*(gh-2);
        if(!j)linePath.startNewSubPath(x,y);else linePath.lineTo(x,y);
        area.lineTo(x,y);
    }
    area.lineTo(x0+gw,y0);area.closeSubPath();
    g.setColour(light.withAlpha(.14f));g.fillPath(area);
    g.setColour(light);g.strokePath(linePath,PathStrokeType(1.9f));
    txt("-12 dB",{42,487,54,22},13,dim);
    txt("-2.4 s",{35,511,61,23},14,dim);
    txt(tr("Ослабление, дБ","Reduction, dB"),{125,511,223,23},14,dim);
    txt(tr("Сейчас","Now"),{375,511,67,23},14,dim);
    txt(p.monitorRemoved.load()?tr("Только разница","Delta monitor"):String("6.2 kHz   /   ")+String(maxRecent,1)+" dB",
        {482,513,360,23},15,amber);
}else if(page==5){
    button(BladeOn,{476,369,112,29},p.num(BladeOn)?tr("Включён","Enabled"):tr("Обход","Bypass"),p.num(BladeOn));
    bool ext=p.num(BladeKey);
    button(BladeKey,{599,369,247,29},ext?(p.keyConnected?tr("Внешний ключ","External key"):tr("Нет внешнего входа","No external input")):tr("Сигнал канала","Track input"),ext);
    std::array<float,3> actual{},limit{};
    for(int i=0;i<3;i++){
        actual[i]=p.attenuation[i].load();
        limit[i]=1-std::pow(10.f,-.05f*amt*p.get(DepthLow+i));
        button(Select+i,{476,408+i*42,112,34},label(Select+i),selected==i);
    }
    dial(BladeLow+selected,658,456,76);
    dial(DepthLow+selected,786,456,63);
    txt(tr("Ослабление   ","Reduction   ")+String(-20.f*std::log10(1.f-actual[selected]),1)+" dB",
        {602,513,238,23},15,amber);
    const double fs=p.rate.load();
    float xmax=float(std::min(20000.,.49*fs));
    for(int pass=0;pass<2;++pass){
        Path path;
        for(int i=0;i<=200;i++){
            float f=25*std::pow(xmax/25,i/200.f);
            float y=y0+2+(gh-3)*sat(-Blade::response(f,fs,pass?actual:limit)/12.f);
            if(!i)path.startNewSubPath(float(x0),y);else path.lineTo(x0+gw*i/200.f,y);
        }
        g.setColour(pass?light:dim.withAlpha(.5f));
        g.strokePath(path,PathStrokeType(pass?2.4f:1.2f));
    }
    for(int i=0;i<3;i++){
        int x=x0+int(gw*std::log(std::min(.44*fs,Blade::hz[i])/25)/std::log(xmax/25));
        if(i==selected)line(x,y0,x,y0+gh,.6f);
        txt(label(Select+i),{x-33,510,66,22},13,i==selected?amber:dim);
    }
    txt("-12 dB",{39,487,53,21},12,dim);
}else if(page==4&&showTimbre){
    const auto& z=p.timbre;
    if(!p.timbreReady.load()){
        txt(tr("Нет парных измерений","No paired measurements"),{33,417,416,31},21,paper);
        txt(tr("Пульт   /   Проверить   →   Итог","Desk   /   Check   →   Result"),{33,452,416,26},16,light);
        txt(tr("Проиграй один фрагмент без повтора.","Play one section without looping."),{472,438,375,24},16,dim);
        txt(tr("Останови и нажми Итог.","Stop playback and press Result."),{472,466,375,24},16,dim);
    }else{
        auto db=[](float x){return (x>.049f?String("+"):String())+String(std::abs(x)<.05f?0.f:x,1)+" dB";};
        auto pct=[](float x){return String(x*100,1)+" %";};
        auto sec=[](int t){return String(t*.04,2)+" s";};
        float scale=std::max(.05f,std::ceil(z.maximum*20.f)*.05f);
        txt(tr("Форма   ","Shape   ")+pct(z.change),{38,373,164,26},18,light,Justification::centredLeft);
        txt(tr("Пик   ","Peak   ")+pct(z.maximum)+"   /   "+sec(z.worst),{187,373,257,26},15,amber,Justification::centredRight);
        for(int j=0;j<4;j++)line(38,407+j*31,443,407+j*31);
        int peakBin=(z.worst-z.first)*Timbre::columns/(z.last-z.first+1);
        for(int j=0;j<Timbre::columns;j++){
            float h=93*sat(z.trace[j]/scale);
            g.setColour(j==peakBin?amber:light.withAlpha(.75f));
            g.fillRect(38.f+405.f*j/Timbre::columns,500-h,2.55f,h);
        }
        txt(sec(z.first),{38,505,125,24},14,dim,Justification::centredLeft);
        txt(tr("Шкала   ","Scale   ")+pct(scale),{159,505,166,24},14,dim);
        txt(sec(z.last+1),{319,505,124,24},14,dim,Justification::centredRight);
        auto row=[&](int y,String name,String value){
            txt(name,{478,y,239,27},16,dim,Justification::centredLeft);
            txt(value,{711,y,132,27},18,paper,Justification::centredRight);
        };
        row(406,tr("Уровень","Level"),z.muted?tr("Тишина","Muted"):db(z.level));
        row(438,tr("Срез 150 Гц · доля","HP 150 · relative"),z.hpValid?db(z.translation):String("--"));
        row(470,tr("Атака","Attack")+"   /   "+String(z.onsets),z.onsets?db(z.attack):String("--"));
        row(502,tr("Энергия в паузах","Output in gaps"),pct(z.tails));
    }
}else{
    float mx=1e-12f;
    for(auto& a:p.spectrum)mx=std::max(mx,a.load());
    for(int j=0;j<16;++j){
        float h=sat(1+std::log10(std::max(1.e-12f,p.spectrum[j].load())/mx)/6.f)*gh;
        g.setColour(j==0||j==5||j==10||j==15?amber:light);
        g.fillRect(40.f+j*25.3f,510-h,19.f,mx<=1e-12f?0.f:h);
    }
    for(int j:{0,5,10,15})txt(String(int(Ear::center(j)+.5))+" Hz",{21+j*25,511,67,21},12,dim);
    txt(tr("Прогноз","Estimate"),{475,411,135,36},16,dim,Justification::centredLeft);
    auto metric=[](float z){return z<0?String("--"):String(z,3);};
    txt(metric(p.riskIn.load())+String::fromUTF8("   →   ")+metric(p.riskOut.load()),{591,409,256,40},24,amber);
    txt(tr("Повтор","Replay"),{475,464,135,36},16,dim,Justification::centredLeft);
    txt(metric(p.measuredIn.load())+String::fromUTF8("   →   ")+metric(p.measuredOut.load()),{591,462,256,40},24,light);
    txt(tr("Вход   →   выход","Input   →   output"),{590,503,256,27},14,dim);
}
