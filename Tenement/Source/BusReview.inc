// Desk result only. No reads of audio-thread working memory.
using V=BusPass::Verdict;
const auto verdict=rv.busVerdict;
const auto& a=rv.mixBefore;
const auto& b=rv.mixAfter;
const bool measured=verdict!=V::Unavailable&&verdict!=V::Timing&&verdict!=V::Silence;
String reason;
switch(verdict){
    case V::Ok: reason=tr("Шина в допуске","Bus within limits");break;
    case V::Peak: reason=tr("Пик достиг 0 дБ или вырос выше","New or worse overload");break;
    case V::Mono: reason=tr("Потери в моно выросли","More loss in mono");break;
    case V::Level: reason=tr("Слишком изменился RMS","RMS shift too large");break;
    case V::Crest: reason=tr("Изменился пик относительно RMS","Peak to RMS ratio changed");break;
    case V::Timing: reason=tr("Не совпал проход шины","Bus passes differ");break;
    case V::Silence: reason=tr("Один из проходов без звука","One pass was silent");break;
    default: reason=tr("Только дорожки · нет суммы","Tracks only · no bus signal");break;
}
const bool local=verdict==V::Mono&&b.loss.start>=0;
if(local){
    reason=tr("Потеря в моно с +","Mono loss at +")+String(b.lossSeconds(),2)+tr(" с · "," s · ")+String(b.lossMs())+tr(" мс"," ms");
}
g.setColour(light.withAlpha(.05f));g.fillRoundedRectangle(27,368,544,111,6);
txt(tr("ШИНА  /  ПРОБА","BUS  /  TRIAL"),{40,372,143,24},15,dim,Justification::centredLeft);
txt(reason,{185,372,371,24},16,verdict==V::Ok?light:amber,Justification::centredRight);
if(measured){
    const String names[]={tr("Пик ≈ дБTP","Peak ≈ dBTP"),"RMS / dBFS",local?tr("Моно · участок / дБ","Mono · local / dB"):tr("Моно / дБ","Mono / dB")};
    const float before[]={a.peak(),a.rms(),local?b.loss.before:a.fold()},after[]={b.peak(),b.rms(),local?b.loss.after:b.fold()};
    for(int i=0;i<3;i++){
        int x=34+178*i;
        txt(names[i],{x,399,172,24},15,dim);
        bool warning=(i==0&&verdict==V::Peak)||(i==1&&verdict==V::Level)||(i==2&&verdict==V::Mono)||verdict==V::Crest;
        txt(String(before[i],2)+String::fromUTF8("  →  ")+String(after[i],2),{x,425,172,39},19,warning?amber:paper);
    }
}else{
    txt(tr("Поставь пульт на общую шину и повтори один и тот же отрезок.","Place Desk on the mix bus and repeat the same range."),{38,402,522,48},16,paper);
}
