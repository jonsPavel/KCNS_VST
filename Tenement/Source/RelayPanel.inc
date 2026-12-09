const bool enabled=p.num(RelayOn);
button(RelayOn,{27,361,106,28},enabled?tr("Включён","Enabled"):tr("Обход","Bypass"),enabled);
button(Cut,{141,361,137,28},label(Cut)+" "+String(p.get(Cut),1)+"%");
button(HearRelay,{286,361,153,28},tr("Держи · Δ","Hold / Delta"),p.hearRelay.load());
button(ResetRelay,{447,361,95,28},label(ResetRelay));
for(int k=0;k<B;k++){
    const int x=27+k*87;
    const float value=sat(p.relayMeter[k].load());
    const float gainDb=20.f*std::log10(std::max(1.e-5f,1.f-value));
    int role=p.relayDriver[k].load();
    bool armed=p.num(Gate0+k);
    auto colour=role==Lead?amber:light;
    button(PickRelay+k,{x,397,80,28},choice(Band,k),relayBand==k);
    g.setColour(paper.withAlpha(.05f));g.fillRoundedRectangle(float(x),429.f,80.f,75.f,3.f);
    txt(role>Off&&role<Desk&&value>.001f?choice(RoleId,role):String::fromUTF8("·"),
        {x,430,80,20},13,dim);
    txt(String(gainDb>-.005f?0.f:gainDb,2)+" dB",{x,450,80,23},15,value>.001f?colour:paper);
    for(int j=0;j<14;j++){
        g.setColour(colour.withAlpha(-gainDb>j*.86f?.92f:.12f));
        g.fillRect(x+6+j*5,479,3,16);
    }
    button(Gate0+k,{x,509,80,26},armed?tr("Вкл","On"):tr("Выкл","Off"),armed&&enabled);
}
const bool keyActive=p.keyConnected.load()&&p.get(Key)>0;
txt(choice(Band,relayBand)+" Hz   /   "+(keyActive?tr("Внешний ключ","External key"):p.relayLive.load()?
    tr("Реле","Relay"):tr("Одна полоса или пауза","Single band or idle")),
    {555,355,292,21},14,amber);
dial(RelDepth0+relayBand,628,404,44);
dial(RelRange0+relayBand,778,404,38);
dial(RelAttack0+relayBand,628,492,34);
dial(RelRelease0+relayBand,778,492,34);
