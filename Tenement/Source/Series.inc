// A trial is measured only when Result completes. Never display forecasts.
const auto& series=p.review.series;
for(int j=0;j<series.count;++j){
    const auto& row=series.items[j];
    const int x=338+171*j;
    const bool done=row.measured,chosen=j==series.winner;
    const bool now=p.review.phase==Review::Playing&&j==series.current;
    const auto accent=chosen||now?light:done&&!row.passed?amber:dim;
    g.setColour(accent.withAlpha(chosen?.15f:.05f));g.fillRoundedRectangle(x,132,163,94,5);
    txt(tr("Уступка  ","Yield  ")+String(row.depth,1)+" %",{x,136,163,21},15,paper);
    txt(done?String(row.risk,4):String::fromUTF8("—"),{x,156,163,33},24,accent);
    String state=now?tr("Повтори участок","Replay range"):!done?tr("Ожидает","Pending"):
        chosen?tr("Выбрано","Selected"):row.passed?tr("В допуске","Passed"):
        trialReason(row.finding,row.verdict);
    txt(state,{x,191,163,24},15,accent);
    if(chosen||now){g.setColour(accent);g.fillRect(x+12,221,139,2);}
}
