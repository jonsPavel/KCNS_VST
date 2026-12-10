const auto& rv=p.review;
const auto& forecast=rv.prediction;
const bool measured=rv.phase==Review::Better||rv.phase==Review::Declined||rv.phase==Review::Saved;
for(int j=0;j<3;j++){
    const auto& row=forecast.rows[j];
    int x=338+171*j;
    bool selected=j==forecast.pick;
    Colour ink=selected?(rv.phase==Review::Declined?amber:light):dim;
    g.setColour(ink.withAlpha(selected?.14f:.05f));g.fillRoundedRectangle(x,132,163,94,5);
    txt(tr("Уступка  ","Yield  ")+String(row.depth,1)+" %",{x,136,163,22},15,paper);
    txt(tr("Прогноз  ","Estimate  ")+(row.computed?String(row.risk,4):String::fromUTF8("—")),{x,161,163,23},16,ink);
    String line=selected&&measured?tr("Замер  ","Measured  ")+String(rv.trial,4):
        selected?tr("К проверке","Verify"):row.viable?tr("Без замера","Unmeasured"):!row.computed?tr("Нет данных","No data"):
        row.loss>Review::Forecast::maxLoss?tr("Потеря ","Loss ")+String(row.loss,3)+tr(" дБ"," dB"):
        row.risk-rv.score>=.002f?tr("Конфликт сильнее","More overlap"):
        tr("Малый эффект","Little benefit");
    txt(line,{x,188,163,25},15,ink);
    if(selected){g.setColour(ink);g.fillRect(x+12,220,139,2);}
}
