// Editor-only snapshot. Never retain pointers to other processors.
if(offset>=peers&&offset>0){offset=std::max(0,(peers-1)/4*4);repaint();}
auto cell=[&](int col,int y,String value,Colour ink){
    constexpr int x[]={27,190,284,400,524,630,738,847};
    txt(value,{x[col],y,x[col+1]-x[col],23},15,ink,col?Justification::centred:Justification::centredLeft);
};
const String titles[]={tr("Дорожка","Track"),tr("Власть","Control"),tr("Баланс, дБ","Balance dB"),
    tr("Фразы, дБ","Return dB"),tr("Полоса, Гц","Band Hz"),tr("Уступка, дБ","Cut dB"),tr("Кому","Driver")};
for(int c=0;c<7;++c)cell(c,359,titles[c],dim);
if(!peers)txt(tr("Назначь дорожкам тот же дом, что и пульту.","Assign tracks to the same house as Desk."),{27,411,820,36},17,dim);
for(int i=0;i<4;i++){
    auto& r=visible[i];if(!r.id)continue;
    int y=384+27*i;
    g.setColour(dim.withAlpha(.14f));g.fillRect(27,y-2,820,1);
    cell(0,y,"#"+String(r.id)+"   "+choice(RoleId,r.role),paper);
    cell(1,y,String(r.amount*100,1)+"%",r.amount>0?light:amber);
    cell(2,y,String(r.balance,2),paper);
    if(phrase::eligible(r.role))
        button(RowId+i,{407,y,110,23},r.enabled?"+"+String(r.returned,2):tr("Выкл","Off"),r.enabled&&r.returned>0);
    else cell(3,y,"-",dim);
    bool cut=r.cut>.00058f;
    cell(4,y,cut?choice(Band,r.band):"-",light);
    cell(5,y,cut?String(20*std::log10(std::max(1.e-5f,1-r.cut)),2):"-",cut?amber:dim);
    cell(6,y,cut&&r.driver>Off&&r.driver<Desk?choice(RoleId,r.driver):"-",light);
}
