Review::VocalMix::Result report;
{
    ScopedLock lock(registry().lock);
    for(auto* n:registry().nodes)
        if(n->num(RoleId)==Desk&&n->num(Group)==p.num(Group)){
            report=n->vocalMixSnapshot();break;
        }
}
if(!report.id){
    txt(tr("Нужна общая проверка","Check the group first"),{34,407,410,31},21,paper);
    txt(tr("Лид и фон вместе, без смены настроек","Lead and backing together, fixed settings"),{34,444,410,26},15,light);
    txt(tr("На пульте нажми «Проверить».","Press Check on Desk."),{471,425,380,26},16,dim);
    txt(tr("Проиграй фрагмент и нажми «Итог».","Play the passage and press Result."),{471,457,380,26},16,dim);
}else{
    auto left=Justification::centredLeft,right=Justification::centredRight;
    txt(tr("Пересечение","Overlap"),{41,375,160,23},15,dim,left);
    txt(tr("До","Before"),{206,375,68,23},14,dim,right);
    txt(tr("После","After"),{279,375,68,23},14,dim,right);
    txt(tr("Сдвиг","Change"),{351,375,90,23},14,dim,right);
    auto row=[&](int y,String name,Review::VocalMix::Row value){
        float d=value.delta();
        auto colour=d>Review::VocalMix::tolerance?amber:light;
        txt(name,{41,y,155,25},16,paper,left);
        txt(String(value.before,3),{203,y,71,25},16,dim,right);
        txt(String(value.after,3),{276,y,71,25},16,paper,right);
        txt((d>=.0005f?String("+"):String())+String(std::abs(d)<.0005f?0.f:d,3),{348,y,93,25},17,colour,right);
        g.setColour(dim.withAlpha(.25f));g.fillRect(41,y+29,399,4);
        float x=41+399*sat(value.before),z=41+399*sat(value.after);
        g.setColour(colour);g.fillRect(std::min(x,z),float(y+29),std::max(1.f,std::abs(z-x)),4.f);
        g.setColour(paper);g.fillRect(int(x),y+26,1,10);
        g.setColour(colour);g.fillEllipse(z-4,y+27.f,8.f,8.f);
    };
    row(403,report.leads==1?tr("Лид","Lead"):tr("Лиды · среднее","Leads · mean"),report.lead);
    row(454,choice(RoleId,report.role)+" #"+String(report.id),report.other);
    txt(tr("Меняется только вокал · уровни выровнены","Only vocals change · levels matched"),{40,503,402,24},14,dim,left);
    txt(tr("Вокальных дорожек","Vocal tracks"),{478,411,265,26},16,dim,left);
    txt(String(report.voices),{746,411,96,26},18,paper,right);
    txt(tr("Рост на фоне","Backing tracks with a rise"),{478,444,265,26},16,dim,left);
    txt(String(report.rises)+" / "+String(report.instruments),{735,444,107,26},18,report.rises?amber:light,right);
    line(478,479,843,479);
    txt(report.rises?tr("Проверь на слух дорожку #","Listen closely to track #")+String(report.id):
        tr("Заметного роста на фоне нет","No marked increase on backing"),{478,491,367,30},16,report.rises?amber:light,left);
}
