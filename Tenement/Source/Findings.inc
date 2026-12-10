// Editor-only text. Use the stored replay, never the last live meter.
String trialReason(const Review::Finding& f,BusPass::Verdict verdict)const{
    using F=Review::Finding;
    using V=BusPass::Verdict;
    switch(f.kind){
        case F::Focus:return choice(RoleId,f.role)+" #"+String(f.id)+tr(" хуже"," masked");
        case F::Muted:return tr("Тишина","Muted");
        case F::Short:return tr("Мало сигнала","Too brief");
        case F::Gain:return tr("Малый эффект","Little benefit");
        case F::Raw:return tr("Нет выигрыша","No raw gain");
        case F::Level:return tr("Тише на ","Down ")+String(f.before-f.after,2)+tr(" дБ"," dB");
        case F::Shape:return tr("Смена тембра","Tone shift");
        case F::Onsets:return tr("Число атак","Attack count");
        case F::Attack:return tr("Слабее атака","Softer attack");
        default:break;
    }
    switch(verdict){
        case V::Mono:return tr("Потеря в моно","Mono loss");
        case V::Peak:return tr("Перегруз","Overload");
        case V::Level:return tr("Уровень шины","Bus level");
        case V::Crest:return tr("Динамика","Dynamics");
        case V::Silence:return tr("Нет сигнала","No signal");
        default:return tr("Отклонено","Declined");
    }
}
String findingHelp(const Review::Finding& f,BusPass::Verdict verdict,const BusPass& bus,bool detail)const{
    using F=Review::Finding;
    using V=BusPass::Verdict;
    const auto& before=p.review.mixBefore;
    auto pair=[](float a,float b,int digits){
        return String(a,digits)+String::fromUTF8(" → ")+String(b,digits);
    };
    auto db=[&](float a,float b){return pair(a,b,3)+tr(" дБ"," dB");};
    switch(f.kind){
        case F::Focus:return trialReason(f,verdict)+"   "+pair(f.before,f.after,5)+
            tr("   Конкуренция выросла больше чем на 0,003.","   Overlap rose by more than 0.003.");
        case F::Muted:return tr("После обработки дорожка почти не слышна.","The processed track is nearly silent.");
        case F::Short:return tr("Активных кадров меньше пяти. Проверь более длинный участок.","Fewer than five active frames. Check a longer passage.");
        case F::Gain:return (detail?tr("Нужно снижение хотя бы на 0,002 после выравнивания.  ","Need a drop of at least 0.002 after level matching.  "):
            tr("Конкуренция при равном уровне   ","Level-matched overlap   "))+pair(f.before,f.after,5);
        case F::Raw:return tr("Без выравнивания уровня конкуренция не снизилась.  ","Overlap did not fall at actual levels.  ")+pair(f.before,f.after,5);
        case F::Level:return tr("Потеря уровня дорожки больше 1,25 дБ.  ","Track loss exceeds 1.25 dB.  ")+db(f.before,f.after);
        case F::Shape:return tr("Изменение тембра выросло больше чем на 0,04.  ","Tone change increased by more than 0.04.  ")+pair(f.before,f.after,5);
        case F::Onsets:return tr("Изменилось число измеренных атак.  ","Measured attack count changed.  ")+pair(f.before,f.after,0);
        case F::Attack:return tr("Атака относительно тела ослабла больше чем на 1,5 дБ.  ","Attack relative to body fell by over 1.5 dB.  ")+db(f.before,f.after);
        default:break;
    }
    switch(verdict){
        case V::Peak:return tr("Пик шины   ","Bus peak   ")+db(before.peak(),bus.peak());
        case V::Mono:
            if(bus.loss.start>=0)
                return tr("Моно с +","Mono at +")+String(bus.lossSeconds(),2)
                    +tr(" с за "," s over ")+String(bus.lossMs())+tr(" мс   "," ms   ")+db(bus.loss.before,bus.loss.after);
            return tr("Сложение в моно   ","Mono fold   ")+db(before.fold(),bus.fold());
        case V::Level:return tr("RMS шины   ","Bus RMS   ")+db(before.rms(),bus.rms());
        case V::Crest:return tr("Пик относительно RMS   ","Peak relative to RMS   ")+db(before.peak()-before.rms(),bus.peak()-bus.rms());
        case V::Silence:return tr("В одном проходе шина молчала. Проверь маршрутизацию.","One bus pass was silent. Check routing.");
        default:return {};
    }
}
