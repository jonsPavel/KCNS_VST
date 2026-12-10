#pragma once
namespace home {
class View final:public AudioProcessorEditor,private Timer{
    Node& p;
    using Box=Rectangle<int>;
    static constexpr int SeriesButton=Count+Node::Series,PredictButton=Count+Node::Predict,RetryButton=Count+Node::Retry,Tabs=RetryButton+1;
    static constexpr int Select=Tabs+10,Delta=Select+3,Small=Delta+1,Overlap=Small+1,ColourView=Overlap+1,MixView=ColourView+1,ClearLocal=MixView+1;
    static constexpr int MapToggle=ClearLocal+1,HearRelay=MapToggle+1,PickRelay=HearRelay+1,ResetRelay=PickRelay+B,ChannelList=ResetRelay+1,PrevTracks=ChannelList+1,NextTracks=PrevTracks+1,RowId=NextTracks+1,ZoneId=RowId+4,Last=ZoneId+Structure::limit-1;
    Box hit[Last+1]{};
    bool mapOpen=true,channelsOpen=false;
    int offset=0,shownHouse=-1;
    struct Reading {
        int id=0,role=0,band=0,driver=0;
        float amount=0,balance=0,returned=0,cut=0;
        bool enabled=false;
    };
    std::array<Reading,4> visible{};
    int focusZone=0;
    bool showTimbre=false,showMix=false;
    int page=0,selected=1,relayBand=3;
    int hover=-1,drag=-1;float start=0;uint32 entered=0;
    String msg; bool en=false;
    String tr(const char* ru,const char* eng)const{return String::fromUTF8(en?eng:ru);}
    String label(int j)const{
        if(j==PhrasesOn)return tr("Фразы","Phrases");
        if(j==EnsembleOn)return tr("Ансамбль","Ensemble");
        if(j==VocalAuto)return tr("Автовокал","Vocal Auto");
        if(j==VocalMatch)return tr("Возврат, дБ","Makeup, dB");
        if(j>=RelDepth0&&j<=RelDepth5)return tr("Глубина, %","Depth, %");
        if(j>=RelRange0&&j<=RelRange5)return tr("Предел, дБ","Range, dB");
        if(j>=RelAttack0&&j<=RelAttack5)return tr("Атака, мс","Attack, ms");
        if(j>=RelRelease0&&j<=RelRelease5)return tr("Возврат, мс","Release, ms");
        if(j>=PickRelay&&j<ResetRelay)return choice(Band,j-PickRelay);
        if(j==ResetRelay)return tr("Сброс","Reset");
        if(j==Tabs+9)return tr("Реле","Relay");
        if(j==HearRelay)return tr("Разница","Delta");
        if(j==RelayOn)return tr("Реле","Relay");
        if(j>=Gate0&&j<=Gate5)return choice(Band,j-Gate0);
        if(j==RetryButton)return tr("Повторить","Retry");
        if(j==PredictButton)return tr("Прогноз ×1","Predict ×1");
        if(j==SeriesButton&&p.review.canExtend())return tr("Ещё ×2","Two more");
        if(j==SeriesButton)return tr("Серия ×3","Series ×3");
        if(j==Count+7)return tr("Проба","Try");
        if(j==MapToggle)return mapOpen?tr("Ручки","Controls"):tr("Карта","Map");
        if(j>=ZoneId)return tr("Фрагмент","Passage");
        if(j==ClearLocal)return tr("Сброс участков","Clear sections");
        if(j==Count+8)return tr("Только здесь","Keep section");
        if(j==Count+9)return tr("Отмена","Dismiss");
        if(j==QuickBass)return tr("Короткие","Short notes");
        if(j==MixView)return tr("Вокал","Vocal mix");
        if(j==Overlap)return tr("Конкуренция","Overlap");
        if(j==ColourView)return tr("Тембр","Timbre");
        if(j==Early)return tr("Отражения, %","Early, %");
        if(j==RoomGuard)return tr("Защита, дБ","Guard, dB");
        if(j==RoomKey)return tr("Источник","Source");
        if(j==YardLearn)return tr("Обучение","Learn");
        if(j==Small)return tr("Держи · 150 Гц","Hold · 150 Hz");
        if(j==Tabs+8)return tr("Подвал","Basement");
        if(j>=BasementOn&&j<Count)return StringArray::fromTokens(tr("Подвал|Саб, дБ|Гармоники, %|Центр, %|Обучение","Basement|Sub, dB|Harmonics, %|Centre, %|Learn"),"|","")[j-BasementOn];
        if(j==Tabs+7)return tr("Пульс","Pulse");
        if(j>=PulseOn&&j<Count)return StringArray::fromTokens(tr("Пульс|Атака, дБ|Тело, дБ|Хвост, дБ|Обучение","Pulse|Attack, dB|Body, dB|Tail, dB|Learn"),"|","")[j-PulseOn];
        if(j==Delta)return tr("Держи · разница","Hold · Delta");
        if(j==Tabs+6)return tr("Шёпот","Whisper");
        if(j>=WhisperOn&&j<Count)return StringArray::fromTokens(tr("Шёпот|Порог, дБ|Предел, дБ|Защита, %|Обучение","Whisper|Threshold, dB|Range, dB|Guard, %|Learn"),"|","")[j-WhisperOn];
        if(j==Count+5)return tr("Проверить","Check");
        if(j==Count+6)return tr("Итог","Result");
        if(j>=Select)return StringArray{"95 Hz","1.85 kHz","7.2 kHz"}[j-Select];
        if(j>=Tabs)return StringArray::fromTokens(tr("Канал|Стекло  /  EQ|Вдох  /  COMP|Двор  /  M/S|Слух  /  ERB|Лезвие  /  DEQ","Channel|Glass  /  EQ|Breath  /  COMP|Courtyard  /  M/S|Ear  /  ERB|Blade  /  DEQ"),"|","")[j-Tabs];
        if(j>=BladeOn&&j<Count)return j>=DepthLow?tr("Предел, дБ","Range, dB"):j>=BladeLow?tr("Порог, дБ","Threshold, dB"):j==BladeKey?tr("Источник","Source"):tr("Лезвие","Blade");
        if(j>=Count)j-=Count-EqOn;
        else if(j>=EqOn)return StringArray::fromTokens(tr("Стекло|Низ|Середина|Верх|Вдох|Порог|Степень|Двор|Ширина","Glass|Low|Mid|High|Breath|Threshold|Ratio|Courtyard|Width"),"|","")[j-EqOn];
        const char* ru[]={"Роль","Дом","Власть","Предел","Сцена","Время","Зерно","Пространство","Движение","Внешний ключ","Баланс","Панорама","Полоса","Уступить","Язык","Слушать","Собрать","Передать","Сравнить","Вариант"};
        const char* names[]={"Role","House","Authority","Limit","Scene","Time","Seed","Space","Motion","External key","Balance","Pan","Band","Yield","Language","Listen","Build","Send","Compare","Variation"};
        return tr(ru[j],names[j]);
    }
    String choice(int i,int v)const{
        if(i==Group)return v?String(v):tr("Отключён","Unlinked");
        if(i==Band)return StringArray{"<105","105-280","280-750","750-2k","2k-5.7k",">5.7k"}[v];
        if(i==RoleId)return StringArray::fromTokens(tr("Выбери роль|Лид|Дабл|Гитара|Бочка|Ударные|Бас|Синт|Эффекты|Пульт|Наблюдатель","Choose role|Lead|Double|Guitar|Kick|Drums|Bass|Synth|FX|Desk|Observer"),"|","")[v];
        return StringArray::fromTokens(tr("Баланс|Окно|На пролёте|За стеной|До обрыва|Электричка","Balance|Window|Landing|Next door|Breaking point|First train"),"|","")[v];
    }
    #include "Findings.inc"
    String mismatchTitle()const{
        using I=Review::Issue;
        switch(p.review.issue){
            case I::Setup:return tr("Изменились условия","Setup changed");
            case I::Transport:return tr("Скачок позиции","Transport jump");
            case I::Capture:return tr("Неполный захват","Incomplete capture");
            case I::NotHeard:return tr("Проба не прозвучала","Trial not heard");
            case I::Automation:return tr("Параметры менялись","Parameters moved");
            case I::Start:return tr("Другое начало","Start changed");
            case I::Duration:return tr("Другая длина","Length changed");
            case I::Power:return tr("Изменилась динамика","Power profile changed");
            case I::Spectrum:return tr("Другой спектр","Spectrum changed");
            case I::Signal:return tr("Мало сигнала","Insufficient signal");
            case I::Bus:return tr("Шина не совпала","Bus mismatch");
            default:return tr("Проходы различаются","Passes differ");
        }
    }
    String mismatchHelp()const{
        using I=Review::Issue;
        const auto& off=p.review.offset;
        if(off.visible()){
            auto move=[&](int64_t samples){
                if(!samples)return tr("без изменений","unchanged");
                return String(std::abs(1000.*samples/off.rate),3)+
                    (samples<0?tr(" мс раньше"," ms earlier"):tr(" мс позже"," ms later"));
            };
            auto first=off.reference.first-off.actual.first;
            auto end=off.reference.end-off.actual.end;
            if(first==end)return tr("Сдвинь весь фрагмент на ","Shift the whole range ")+move(first)+
               tr(". Длину сохрани.",". Keep its length.");
            return tr("Начало — ","Start — ")+move(first)+tr(". Конец — ",". End — ")+move(end)+".";
        }
        switch(p.review.issue){
            case I::Setup:return tr("Проверь состав дома, настройки и частоту проекта. Начни с «Проверить».","Check group members, settings and sample rate. Start again with Check.");
            case I::Automation:return tr("Проверь автоматизацию параметров и начни новую проверку.","Check parameter automation and start a new Check.");
            case I::Bus:return tr("Проверь вход пульта, число каналов и границы фрагмента. Повтори тот же участок.","Check Desk input, channel count and playback boundaries. Replay the original range.");
            case I::NotHeard:return tr("Повтори в реальном времени на том же участке. Проба не работает при экспорте.","Replay the same range in real time. Trials are disabled during offline export.");
            case I::Power:case I::Spectrum:case I::Signal:
                return tr("Проверь входной звук и автоматизацию до плагина. Повтори с тем же материалом.","Check the input and upstream automation. Replay the same material.");
            case I::Capture:return tr("Запусти воспроизведение в DAW. Нужны время проекта и две активные дорожки.","Play in the DAW with host timing and two active tracks.");
            default:return tr("Восстанови границы выделения в DAW и повтори без петли и перемотки.","Restore the original selection in the DAW. Replay without looping or seeking.");
        }
    }
    String help(int i,bool detail)const{
        if(i==RetryButton)return detail?tr("Сохраняет предыдущие замеры. При изменении настроек начни с «Проверить».","Earlier measurements stay in the series. Changed settings require a new Check."):
            tr("Нажми, проиграй тот же фрагмент, останови и нажми «Итог».","Click, replay the same passage, stop and press Result.");
        if(i<0&&p.num(RoleId)==Desk&&p.review.phase==Review::Mismatch)return mismatchHelp();
        if(i<0&&p.num(RoleId)==Desk){
            const auto& rv=p.review;
            if(rv.phase!=Review::Mismatch&&i<=-2&&i>=-4&&-2-i<rv.series.count){
                const auto& row=rv.series.items[-2-i];
                if(row.measured&&!row.passed)return findingHelp(row.finding,row.verdict,row.bus,detail);
            }
            if(rv.phase==Review::Declined){
                if(rv.series.count)return tr("Ни одна проба не прошла. Наведи курсор на карточку, чтобы увидеть замер.",
                                             "No trial passed. Hover over a card to see the measurement.");
                return findingHelp(rv.finding,rv.busVerdict,rv.mixAfter,detail);
            }
        }
        if(i<0&&p.num(RoleId)==Desk&&p.review.phase==Review::Offer&&p.review.prediction.noPick())
            return tr("Прогноз без рекомендации. «Серия ×3» проверит все варианты. «Отмена» оставит звук как есть.",
                      "No predicted winner. Series ×3 measures all three. Dismiss keeps the original sound.");
        if(i<0&&p.num(RoleId)==Desk&&p.review.phase==Review::Offer&&p.review.prediction.pick>=0)
            return tr("Прогноз ×1 проверит одну глубину. Серия ×3 измерит все три. Проба использует исходное предложение.","Predict checks one estimated depth. Series measures all three. Try uses the original suggestion.");
        if(i<0&&p.num(RoleId)==Desk&&p.review.prediction.active&&p.review.phase==Review::Playing)
            return tr("Повтори тот же участок один раз, останови и нажми «Итог».","Replay the same range once, stop and press Result.");
        if(i<0&&p.num(RoleId)==Desk&&p.review.series.count&&p.review.phase==Review::Playing)
            return tr("Повтори тот же фрагмент, останови и нажми «Итог». Следующая проба подготовится автоматически.","Replay the same range, stop and press Result. The next trial will be armed automatically.");
        if(i<0&&p.num(RoleId)==Desk&&p.review.series.winner>=0&&p.review.phase==Review::Better)
            return tr("Выбран вариант с меньшей конкуренцией. «Только здесь» сохранит его на проверенном участке.","Selected a lower-overlap trial. Keep section saves it only within this range.");
        if(i<0&&p.num(RoleId)==Desk&&msg.isEmpty()&&
           (p.review.phase==Review::Better||p.review.phase==Review::Declined||p.review.phase==Review::Saved))
            return tr("На входе пульта измеряется весь проход. Моно показывает изменение уровня при сложении каналов.","Desk measures the full pass at its input. Mono shows the level change when folding down.");
        if(i<0&&channelsOpen&&p.num(RoleId)==Desk&&p.review.phase==Review::Idle&&msg.isEmpty())
            return tr("Нажми на значение в столбце «Фразы», чтобы отключить или вернуть поправку этой дорожки.","Click a Return value to bypass or restore the phrase curve on that track.");
        if(i==ChannelList)return detail?tr("Баланс и возврат учитывают Власть и Предел. Справа — сильнейшая уступка одной полосы в конце блока.","Balance and return include Authority and Limit. The right side shows the strongest band cut at block end."):tr("Посмотри, какие дорожки уступают место друг другу.","See which tracks make room for one another.");
        if(i==PrevTracks||i==NextTracks)return tr("Другие дорожки этого дома.","More tracks in this house.");
        if(i>=RowId&&i<ZoneId)return detail?tr("Кнопка оставляет кривую в проекте. Нажми ещё раз для возврата. Баланс и Реле продолжают работать.","The curve stays in the project. Click again to restore it. Balance and Relay keep working."):tr("Включить или убрать возврат в паузах только на этой дорожке.","Toggle the phrase return on this track alone.");
        if(i==PhrasesOn)return detail?tr("При сборке вернётся до 2 дБ из снятого Балансом в паузах лида от 400 мс. Для отмены выключи и собери заново.","Build restores up to 2 dB of Balance cuts in lead gaps of 400 ms or more. Switch off and rebuild to clear."):tr("После сборки гитара и синт выходят вперёд в паузах вокала.","After Build, guitar and synth step forward between vocal lines.");
        if(i==EnsembleOn)return tr("При следующей сборке сравнить уровни одновременно звучащих ролей. Проверь Баланс на каналах.","Next Build balances simultaneous roles. Inspect Balance on each channel.");
        if(i==VocalAuto)return detail?tr("На Lead и Double Build заменит настройки компрессора и деэссера. Compare вернёт прежнее состояние.","On Lead or Double, Build replaces compressor and de-esser settings. Compare restores the previous state."):tr("Включи до Listen для сравнения восьми обработок и обхода.","Enable before Listen to test eight vocal chains against bypass.");
        if(i==VocalMatch)return tr("Компенсация уровня после цепочки при включённом Breath. Тяни с Shift для точной настройки.","Post-chain gain while Breath is on. Shift-drag for fine control.");
        if(i>=PickRelay&&i<ResetRelay)return tr("Выбрать полосу для редактирования. Кнопка под индикатором включает обработку.","Select a band to edit. The button below its meter toggles processing.");
        if(i==ResetRelay)return tr("Вернуть четыре параметра выбранной полосы к исходным значениям.","Restore the four defaults for this band only.");
        if(i>=RelDepth0&&i<=RelDepth5)return tr("Множитель выученной уступки. 100% сохраняет решение Relay. Shift для точности.","Scale learned cuts. 100% follows Relay. Hold Shift for fine edits.");
        if(i>=RelRange0&&i<=RelRange5)return tr("Максимальное ослабление этой ветви при полной власти. Внешний ключ работает отдельно.","Cap this branch at full Authority. External key remains independent.");
        if(i>=RelAttack0&&i<=RelAttack5)return tr("Скорость ослабления. Длинная атака сохраняет начало ноты.","Time to reach 63% of the cut. Longer attacks let the onset through.");
        if(i>=RelRelease0&&i<=RelRelease5)return tr("Долгий возврат может приглушить следующую ноту.","Time for 63% recovery. Long releases may cover the next note.");
        if(i==HearRelay)return tr("Удерживай для прослушивания удалённого сигнала, включая внешний ключ. Отпусти перед записью.","Hold to hear the removed signal including external key. Release before recording.");
        if(i==RelayOn)return tr("Отключить выученные уступки. Внешний ключ работает независимо.","Bypass learned cuts. External key stays active.");
        if(i>=Gate0&&i<=Gate5)return tr("Нажми, чтобы защитить эту полосу от выученной уступки. Вверху показана ведущая роль за 40 мс.","Click to protect this band from learned cuts. The label shows the strongest driver over 40 ms.");
        if(i<0&&page==9)return msg.isNotEmpty()?msg:tr("Выбери частоту и тяни регулятор. Под индикаторами можно отключить полосы.","Select a frequency and drag a knob. Use the lower buttons to protect individual bands.");
        if(i==PredictButton)return detail?tr("Расчёт по шести полосам и времени срабатывания. Пик и моно проверяются на шине при повторе.","Estimated from six bands and their envelopes. Replay to check peak and mono at Desk."):tr("Повтори один раз для проверки выбранной глубины и нажми «Итог».","Replay once to verify the suggested depth, then press Result.");
        if(i==SeriesButton&&p.review.canExtend())return detail?
            tr("Замер сохранится в серии. Повтори тот же участок дважды, каждый раз нажимая «Итог». Отклонённая проба не победит.",
               "The measured trial stays in the series. Replay twice and press Result after each pass. Failed trials cannot win."):
            tr("Проверить две оставшиеся глубины.","Measure the other two depths.");
        if(i==SeriesButton)return detail?tr("Три прохода одного участка. Среди допущенных проб при близких оценках выбирается меньшая уступка. Сохранение вручную.","Replay one range three times. Similar passing scores favour a lighter cut. Keep the result manually."):tr("Сравнить три глубины. После каждого повтора останови и нажми «Итог».","Compare three depths. Stop and press Result after each replay.");
        if(i==Count+7)return tr("Проиграй тот же участок с пробной уступкой. Останови и нажми Итог. Проект пока не меняется.","Play the same passage with the trial cut. Stop and press Result. The project setting stays unchanged.");
        if(i==MapToggle)return tr("Переключить карту и регуляторы. Звук не изменится.","Switch between map and controls. Audio stays unchanged.");
        if(i>=ZoneId)return detail?tr("Буквы отмечают сходство ролей и спектра. Выдели интервал в DAW и запусти проверку.","Letters group similar roles and spectra. Set this range in your DAW and run Check."):tr("Выбери отрезок, чтобы увидеть время в проекте.","Select a passage to see its project times.");
        if(i==ClearLocal)return tr("Удалить локальные поправки этой дорожки. Вернуть через Сравнить на пульте.","Clear local changes on this track. Restore with Compare on Desk.");
        if(i==Count+8)return tr("Сохранить поправку только в проверенной области. Базовая уступка не меняется.","Keep only inside the checked range. Base Yield stays unchanged.");
        if(i==Count+9)return tr("Завершить пробу и закрыть предложение.","End the preview and clear the suggestion.");
        if(i==QuickBass)return detail?tr("Два совпавших периода разрешают ранние гармоники до 65% от заданной силы. На слайдах и аккордах проверь артефакты.","Two matching pitch estimates allow up to 65% of the selected strength early. Check slides and chords for artifacts."):tr("Помочь коротким басовым нотам.","Bring out short bass notes.");
        if(i==MixView||(i<0&&page==4&&showMix&&vocal::eligible(p.num(RoleId))))
            return detail?tr("Один и тот же фон. Слева исходный вокал, справа обработанный. Уровни выровнены. Показан наибольший рост, иначе самое заметное изменение.","Same backing. Input vocals on the left, level-matched processed vocals on the right. Largest rise first, otherwise largest change."):tr("Все лиды и даблы вместе. Меньше индекс — слабее пересечение. Это оценка, проверь на слух.","All leads and doubles together. Lower means less overlap. Check the estimate by ear.");
        if(i==ColourView)return detail?tr("Форма сравнивает доли 16 полос. 150 Гц показывает изменение доли верхней части спектра с поправкой на уровень.","Shape compares 16 band shares. HP 150 shows the level-matched change above the cutoff."):tr("Сравнить вход и выход последней проверки.","Compare input and output from the last Check.");
        if(i==Overlap)return tr("Посмотреть конкуренцию с голосом или бочкой.","Inspect competition with vocal or kick.");
        if(i<0&&page==4&&showTimbre&&p.timbreReady.load())return tr("Янтарная метка — самый заметный сдвиг. Измени предел на «Канале» и повтори проверку.","Amber marks the largest shift. Adjust Limit on Channel and repeat Check to compare.");
        if(i==Early)return detail?tr("Шесть отражений от 8 до 42 мс. Для гитары начни с 25%. На басе и бочке отключены.","Six reflections from 8 to 42 ms. Try 25% on guitar. Disabled for bass and kick."):tr("Добавить глубину ранними отражениями.","Add depth with early reflections.");
        if(i==RoomGuard)return detail?tr("Ослабляет отражения и хвост Space при конфликте. Атака 4 мс, возврат 145 мс. Прямой сигнал сохраняется.","Ducks early reflections and Space tails during overlap. 4 ms attack, 145 ms release. Dry level stays intact."):tr("Освободить место для голоса.","Make space for the voice.");
        if(i==RoomKey)return tr("Карта использует конфликты из Build. Для внешнего ключа направь голос на боковой вход.","Map uses conflicts from Build. For External, route a vocal to the sidechain.");
        if(i==YardLearn)return tr("При сборке подобрать отражения и защиту, учесть исходную панораму.","Fit reflections and guard on Build, taking existing stereo balance into account.");
        if(i==BasementOn)return tr("Открыть обработку низа.","Enable low-end processing.");
        if(i==Small)return detail?tr("Моно с фильтром 150 Гц, 24 дБ/окт. Проверь, слышен ли рисунок. Отпусти перед записью в реальном времени.","Mono with a 150 Hz high-pass at 24 dB/oct. Check the bass rhythm. Release before recording in real time."):tr("Удерживай, чтобы проверить бас без глубокого низа.","Hold to check the bass without deep lows.");
        if(i==SubDb)return detail?tr("Полка по центру около 90 Гц. При гуле попробуй −1 дБ и сравни атаку бочки.","Mid-channel shelf around 90 Hz. Try -1 dB for boom and check kick impact."):tr("Изменить вес саба.","Change the weight of the sub.");
        if(i==Translate)return detail?tr("Добавляет фильтрованные гармоники устойчивых нот. Начни с 20% на 808. На аккордах возможна шероховатость.","Adds filtered harmonics on steady bass notes. Try 20% on an 808. Chords can turn rough."):tr("Проявить бас на маленьких динамиках.","Bring bass notes out on small speakers.");
        if(i==CenterBass)return detail?tr("Ослабляет боковую составляющую ниже 90 Гц. Попробуй 40% на широком басе. Уже исчезнувший в моно звук не восстановится.","Reduces low side energy below 90 Hz. Try 40% on wide bass. It cannot recover a cancelled mono signal."):tr("Собрать низ ближе к центру.","Bring the low end towards the centre.");
        if(i==BasementLearn)return detail?tr("На роли Бас при сборке учитывает низ, ширину и конкуренцию с бочкой. Выключи перед сборкой, чтобы оставить ручные настройки.","On Bass, Build considers low energy, stereo spread and kick competition. Turn off to keep manual edits."):tr("Подобрать настройки баса при сборке.","Fit bass settings on the next Build.");
        if(i==PulseOn)return tr("Включить обработку огибающей.","Enable envelope shaping.");
        if(i==PulseLearn)return detail?tr("При сборке нужны минимум три удара бочки, ударных или баса. Проверь хвост на слух, затем выключи обучение для ручных правок.","Build needs three clear kick, drum or bass hits. Listen to the decay, then disable Learn to keep manual edits."):tr("Подобрать форму удара при следующей сборке.","Fit the envelope on the next Build.");
        if(i==PulseAttack)return detail?tr("Первые 16 мс с переходом к телу до 38 мс. Начни с +2 дБ на бочке и проверь запас по пикам.","First 16 ms, fading into the body by 38 ms. Try +2 dB on kick and check headroom."):tr("Выделить или смягчить начало удара.","Sharpen or soften the start of a hit.");
        if(i==PulseBody)return detail?tr("Меняет плотность после атаки, пока держится нота. На длинном 808 попробуй −1 дБ, чтобы освободить место.","Adjusts weight after the onset while the note holds. Try -1 dB on a sustained 808 to leave room."):tr("Изменить вес самой ноты.","Change the weight of the note.");
        if(i==PulseTail)return detail?tr("После 75 мс реагирует на спад уровня. Попробуй −3 дБ для гулкой бочки. Подъём усиливает и шум.","Follows falling level after 75 ms. Try -3 dB on a boomy kick. Boosting can bring up noise."):tr("Укоротить или подчеркнуть затухание.","Tuck away the decay or bring it forward.");
        if(i==Delta)return detail?tr("Удерживай при обычном воспроизведении. Если слышны целые слова, подними порог. При анализе и офлайн-рендере разница отключена.","Hold during playback. If whole words come through, raise Threshold. Unavailable during analysis and offline rendering."):tr("Удерживай, чтобы услышать убранный звук.","Hold to hear what Whisper removes.");
        if(i==WhisperOn)return tr("Включить обработку шипящих.","Enable sibilance reduction.");
        if(i==WhisperLearn)return detail?tr("При сборке на лиде и даблах берёт верхний процентиль ярких кадров. Для ручного порога выключи до следующей сборки.","Build sets the threshold from bright frames on Lead and Double tracks. Turn this off before rebuilding to keep manual edits."):tr("Подобрать порог при следующей сборке вокала.","Learn a vocal threshold on the next Build.");
        if(i==WhisperThreshold)return detail?tr("Порог по энергии около 6,2 кГц. Опускай до мягких согласных. При слишком низком пороге тускнеет дыхание.","Threshold around 6.2 kHz. Lower it until consonants soften. Too low can dull quiet breaths."):tr("Когда смягчать шипящие.","Set when sibilance is softened.");
        if(i==WhisperRange)return detail?tr("Предел в центре полосы при полной власти. Начни с 3 дБ. Слишком глубокая обработка портит дикцию.","Maximum centre cut at full control. Start at 3 dB. Excess reduction can blur diction."):tr("Насколько мягко должны звучать согласные.","Limit how far sharp consonants recede.");
        if(i==WhisperGuard)return detail?tr("Сравнивает отсчёты с прогнозом чистого тона. 100% бережёт свистящие ноты, но может оставить тонкий свист голоса.","Tests how closely a tone predicts the signal. At 100% it spares sustained notes but can miss a whistled S."):tr("Беречь звонкие ноты.","Protect sustained bright notes.");
        if(i==Count+5||i==Count+6)return tr("Проверить → проиграй тот же участок → останови → Итог. Открой «Слух» на дорожке.","Check → play the section → stop → Result. Open Ear on a track.");
        if(i>=Select)return detail?tr("Три полосы работают одновременно. Выбери 95 Гц для баса и проверь, как возвращается нота.","All three bands run together. Select 95 Hz for bass and listen to the note recover."):tr("Выбери полосу для настройки.","Select a band to edit.");
        if(i>=Tabs)return label(i);
        if(i==BladeKey)return detail?tr("Внешний вход слушает полосу ключа. Подай вокал на гитару и выбери 1,85 кГц. Без сигнала уступки нет.","The external input follows each key band. Feed the lead to guitar and try 1.85 kHz. A silent key causes no cut."):tr("Слушать сам канал или внешний ключ.","Listen to this track or an external key.");
        if(i>=BladeLow&&i<DepthLow)return detail?tr("Порог RMS в дБFS, колено 6 дБ. Для голоса опускай порог 7,2 кГц до ослабления шипящих на 1–2 дБ.","RMS threshold in dBFS with a 6 dB knee. On vocals lower the 7.2 kHz threshold until sibilants lose 1–2 dB."):tr("Опускай, чтобы полоса срабатывала чаще.","Lower it to catch quieter peaks.");
        if(i>=DepthLow&&i<Count)return detail?tr("При полной власти ослабление ограничено этой величиной. Начни с 2 дБ, чтобы бас не терял тело. Ноль отключает полосу.","Maximum cut at full authority. Start at 2 dB to preserve bass weight. Zero disables this band."):tr("Как глубоко приглушить эту полосу.","Limit how far this band can dip.");
        if(i==BladeOn)return tr("Включить динамический эквалайзер или обойти его.","Enable or bypass the dynamic EQ.");
        if(i==LoGain)return detail?tr("Полка 160 Гц. Убавь на 1 дБ при гуле, следи за телом баса.","160 Hz shelf. Try -1 dB for boom and check the weight of the bass."):tr("Меняет вес нижних нот.","Adjust the weight of low notes.");
        if(i==MidGain)return detail?tr("Колокол 1,8 кГц, Q 0,85. Уступи голосу 1 дБ на гитаре, не потеряй атаку.","1.8 kHz bell, Q 0.85. Try -1 dB on guitar for the lead and check the attack."):tr("Приближает или отдаляет середину.","Move the midrange forward or back.");
        if(i==HiGain)return detail?tr("Полка 7 кГц. Попробуй +1 дБ для воздуха и проверь шипящие.","7 kHz shelf. Try +1 dB for air, then check sibilance."):tr("Приоткрывает верх звука.","Open the top end.");
        if(i==Thresh)return detail?tr("Детектор RMS, мягкое колено 6 дБ. Опусти порог до ослабления 1–2 дБ и проверь акценты.","RMS detector, 6 dB soft knee. Lower to 1–2 dB reduction and check accents."):tr("Определяет, когда прижать громкие звуки.","Set where compression begins.");
        if(i==Ratio)return detail?tr("При 2 к 1 из 6 дБ сверх порога останется около 3 при полной власти. Береги атаку.","At 2:1 and full control, 6 dB above threshold becomes about 3. Check attacks."):tr("Сдерживает скачки громкости.","Tame changes in level.");
        if(i==Spread)return detail?tr("Меняет разность каналов. При 100% модуль нейтрален. Проверь моно после расширения.","Scales the side signal. 100% is neutral in this module. Check mono after widening."):tr("Раздвигает края, оставляя центр на месте.","Spread the sides around the centre.");
        if(i==EqOn||i==FieldOn||i==CompOn)return tr("Включить или обойти только этот модуль.","Enable or bypass this module only.");
        if(i<0)return msg.isNotEmpty()?msg:tr("Выбери роль и номер дома. На мастере выбери «Пульт» и тот же номер.","Pick a role and a house number. Use Desk with that number on the master.");
        if(i==Power)return detail?tr("Ограничивает изменения параметров. На 0% звучит оригинал. На пульте нажми «Передать» после правки.","Scales parameter changes. Zero restores the original. Press Send on the desk after editing."):tr("Насколько далеко отпустить микс от твоей версии?","How far can the mix move from yours?");
        if(i==Space)return detail?tr("Перекрёстные отражения затихают на атаках. Для ясного голоса попробуй 30%, длинный хвост может скрыть паузу.","Cross echoes duck on attacks. Try 30% on the lead. Long tails can fill the gaps."):tr("Добавляет ответ комнаты в паузах.","Hear a room answer in the gaps.");
        if(i==Motion)return detail?tr("Разные задержки слева и справа дают хорус. Для даблов попробуй 20% и проверь моно.","Modulated delays create chorus. Try 20% on doubles and check mono."):tr("Слегка раскачивает края звука.","Set the edges drifting.");
        if(i==Key)return detail?tr("Направь бочку в боковой вход баса. 30% ослабит низ на ударах. Без входа эффекта нет.","Route kick to the bass sidechain. Try 30% for low-end ducking. Requires a key."):tr("Уступает место внешнему сигналу.","Make room for another signal.");
        if(i==Limit)return detail?tr("Ограничивает общую власть на этой дорожке. Для защиты голоса поставь 0%.","Caps the applied authority on this track. Set 0% to protect the voice."):tr("Сохраняет характер этой дорожки.","Keep this track closer to the original.");
        if(i==Trim)return detail?tr("Усиление в дБ умножается на долю власти. При 50% из −4 дБ получится −2 дБ.","Gain in dB follows Authority. At 50%, −4 dB becomes −2 dB."):tr("Тише или громче в миксе.","Shift the track level.");
        if(i==Pan)return detail?tr("Меняет соотношение каналов. Для двух даблов попробуй −40 и +40, проверь моно.","Adjust channel balance. Try −40 and +40 for doubles and check mono."):tr("Перемещает звук вбок.","Move the sound sideways.");
        if((i==Cut||i==Band)&&p.num(RoleId)==Bass)return tr("Без отдельной бочки Build ищет низкие удары на Drums. После сборки поставь Yield на ноль для отключения.","Without a Kick track, Build looks for low hits on Drums. Set Yield to zero after Build to disable.");
        if(i==Cut||i==Band)return tr("Yield масштабирует выученные полосы. Смена Band оставляет одну полосу. Открой Реле для контроля.","Yield scales the learned bands. Changing Band selects a single band. Open Relay to inspect cuts.");
        if(i==Count)return tr("Запусти воспроизведение без зацикливания, до 10 минут. Затем останови и нажми «Собрать».","Play up to 10 minutes without looping. Stop and press Build.");
        if(i==Count+1)return tr("Пересчитать баланс, панораму и конфликты. Для слышимого результата подними власть.","Recalculate gain, pan and conflicts. Raise Authority for an audible result.");
        if(i==Count+2)return tr("Раздать сцену и власть участникам этого дома без повторного анализа.","Send scene and authority to this house without reanalysis.");
        if(i==Count+3)return tr("Переключить подключённые дорожки между двумя последними состояниями.","Toggle linked tracks between the last two states.");
        if(i==Count+4||i==Seed)return tr("Меняет рисунок отражений и скорость движения от зерна. На басе и бочке они отключены.","Seed varies echo timing and motion rate. Both are off on bass and kick.");
        return label(i)+tr("  ·  Нажми для выбора.","  ·  Click to select.");
    }
    void timerCallback()override{repaint();}
    int find(Point<int> pt){for(int i=0;i<=Last;++i)if(hit[i].contains(pt))return i;return -1;}
    void mouseMove(const MouseEvent&e)override{int i=find(e.getPosition());
        if(i<0&&p.num(RoleId)==Desk&&p.review.phase!=Review::Mismatch)
            for(int j=0;j<p.review.series.count;j++)
                if(Box(338+171*j,132,163,94).contains(e.getPosition()))i=-2-j;
        if(i!=hover){hover=i;entered=Time::getMillisecondCounter();repaint();}}
    void mouseExit(const MouseEvent&)override{hover=-1;p.hearRelay=false;p.monitorRemoved=false;p.smallSpeaker=false;}
    void mouseDown(const MouseEvent&e)override{
        if(e.mods.isCtrlDown()&&e.mods.isShiftDown()&&e.mods.isLeftButtonDown()&&Box(26,46,140,30).contains(e.getPosition())){
            p.set(Language,1-p.num(Language));hover=-1;msg.clear();repaint();return;
        }
        int i=find(e.getPosition());if(i<0)return;msg.clear();
        if(i==ChannelList){channelsOpen=!channelsOpen;offset=0;hover=-1;}
        else if(i==PrevTracks||i==NextTracks){offset=std::max(0,offset+(i==PrevTracks?-4:4));hover=-1;}
        else if(i>=RowId&&i<ZoneId){
            const auto row=visible[i-RowId];
            ScopedLock lock(registry().lock);
            if(p.num(RoleId)!=Desk||!shownHouse||shownHouse!=p.num(Group))return;
            for(auto* n:registry().nodes)if(n->number==row.id&&n->num(Group)==shownHouse&&
                n->num(RoleId)==row.role&&phrase::eligible(row.role)){
                n->set(PhraseLocal,1-n->num(PhraseLocal));break;
            }
        }
        else if(i>=PickRelay&&i<ResetRelay){relayBand=i-PickRelay;hover=-1;}
        else if(i==ResetRelay){
            for(int base:{RelDepth0,RelRange0,RelAttack0,RelRelease0})p.set(base+relayBand,spec[base+relayBand].initial);
        }
        else if(i==HearRelay){
            if(p.capture.enabled.load()||p.audit.load()||p.num(RoleId)<=Off||p.num(RoleId)>=Desk||std::min(p.get(Power),p.get(Limit))<=0)
                msg=tr("Заверши анализ и подними власть на дорожке.","Finish analysis and raise Authority on an active track.");
            else p.hearRelay=true;
        }
        else if(i>=RelayOn&&i<=Gate5)p.set(i,1-p.num(i));
        else if(i==MapToggle){mapOpen=!mapOpen;hover=-1;}
        else if(i>=ZoneId){focusZone=i-ZoneId;}
        else if(i==ClearLocal){
            msg=p.clearLocal()?tr("Поправки сброшены. Возврат через Сравнить.","Sections cleared. Use Compare to restore."):tr("Заверши проверку.","Finish the current pass first.");
            hover=-1;
        }
        else if(i==Overlap||i==ColourView||i==MixView){showTimbre=i==ColourView;showMix=i==MixView;hover=-1;}
        else if(i==Small){
            if(p.num(BasementOn)&&p.num(RoleId)>Off&&p.num(RoleId)<Desk&&std::min(p.get(Power),p.get(Limit))>0&&!p.capture.enabled.load()&&!p.audit.load())p.smallSpeaker=true;
            else msg=tr("Включи «Подвал», подними власть и заверши анализ.","Enable Basement, raise control and finish analysis.");
            hover=-1;
        }
        else if(i==Delta){
            if(!p.num(WhisperOn)||p.num(RoleId)<=Off||p.num(RoleId)>=Desk||std::min(p.get(Power),p.get(Limit))<=0)
                msg=tr("Включи «Шёпот» и подними власть на дорожке.","Enable Whisper and raise control on an active track.");
            else if(p.capture.enabled.load()||p.audit.load())msg=tr("Заверши анализ.","Finish analysis first.");
            else p.monitorRemoved=true;
            hover=-1;
        }
        else if(i>=Select){selected=i-Select;hover=-1;}
        else if(i>=Tabs){page=i-Tabs;hover=-1;}
        else if(i>=Count){
            int result=p.group(Node::Action(i-Count));
            if(i==Count+1){mapOpen=true;focusZone=0;}
            msg=result==-6?tr("Позиция изменилась. Повтори захват без петли и перемотки.","Transport jumped. Repeat capture without looping or seeking."):result==-5?tr("Условия изменились. Повтори проверку.","Setup changed. Run Check again."):result<0?(result==-2?tr("Два пульта. Раздели дома.","Duplicate desks. Choose separate houses."):result==-4?tr("Нужны две активные дорожки и время DAW. Повтори «Слушать».","Need two active tracks and host time. Listen again."):tr("Проверь номер дома и роли дорожек.","Check house number and track roles.")):
                label(i)+"   /   "+String(result)+tr(" дорожек"," tracks");
            hover=-1;
        }else if(i==PhrasesOn||i==EnsembleOn||i==VocalAuto||i==Then||i==EqOn||i==CompOn||i==FieldOn||i==BladeOn||i==BladeKey||i==WhisperOn||i==WhisperLearn||i==PulseOn||i==PulseLearn||i==BasementOn||i==BasementLearn||i==RoomKey||i==YardLearn||i==QuickBass)p.set(i,1-p.get(i));
        else if(i==RoleId||i==Group||i==Scene||i==Band){
            PopupMenu m;for(int v=0;v<=spec[i].hi;++v)m.addItem(v+1,choice(i,v),true,p.num(i)==v);
            m.showMenuAsync(PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(hit[i])),[safe=Component::SafePointer<View>(this),i](int n){if(safe&&n)safe->p.set(i,float(n-1));});
        }else{drag=i;start=p.get(i);p.state.getParameter(spec[i].id)->beginChangeGesture();mouseDrag(e);}
        repaint();
    }
    void mouseDrag(const MouseEvent&e)override{
        if(drag<0)return;auto& s=spec[drag];auto* a=p.state.getParameter(s.id);
        float v=drag==Power?float(e.x-hit[Power].getX())/hit[Power].getWidth():
            a->convertTo0to1(start)+float(e.getDistanceFromDragStartX()-e.getDistanceFromDragStartY())/(e.mods.isShiftDown()?1200.f:180.f);
        a->setValueNotifyingHost(sat(v));repaint();
    }
    void mouseUp(const MouseEvent&)override{p.hearRelay=false;p.monitorRemoved=false;p.smallSpeaker=false;if(drag>=0)p.state.getParameter(spec[drag].id)->endChangeGesture();drag=-1;}
    void focusLost(FocusChangeType)override{p.hearRelay=false;p.monitorRemoved=false;p.smallSpeaker=false;}
public:
    ~View()override{if(p.review.phase==Review::Playing)p.group(Node::Cancel);p.hearRelay=false;p.monitorRemoved=false;p.smallSpeaker=false;}
    View(Node& proc):AudioProcessorEditor(proc),p(proc){setSize(874,600);startTimerHz(12);}
    void showPage(int n,bool timbre=false,bool mix=false){page=n;showTimbre=timbre;showMix=mix;}
    void paint(Graphics& g)override{
        en=p.num(Language);bool then=p.num(Then),desk=p.num(RoleId)==Desk;
        for(auto& b:hit)b={};
        Colour bg(then?0xff10181d:0xff191d19),paper(0xffe2dfd4),dim(0xff9aa9ac),light(then?0xffa2c6cf:0xffb5ccb1),amber(0xffdab080);
        g.fillAll(bg);
        auto txt=[&](String s,Box b,float h,Colour c,int j=Justification::centred){
            g.setColour(c);g.setFont(FontOptions("Segoe UI",h,Font::plain));g.drawFittedText(s,b,j,1,.82f);};
        auto button=[&](int i,Box b,String s,bool hot=false){
            hit[i]=b;g.setColour(hot?light:paper.withAlpha(hover==i?.15f:.065f));g.fillRoundedRectangle(b.toFloat(),4);
            txt(s,b,16,hot?bg:paper);};
        txt(tr("Д О М","TENEMENT"),{26,15,182,34},26,paper,Justification::centredLeft);
        Path sign;sign.startNewSubPath(27,66);sign.quadraticTo(76,63,160,56);
        kc::ink(g,"KillingCNS",sign,17,dim);
        for(int i:{RoleId,Group,Scene}){
            int x=i==RoleId?210:i==Group?378:507,w=i==RoleId?157:i==Group?118:148;
            txt(label(i),{x,7,w,19},13,dim,Justification::centredLeft);
            button(i,{x,29,w,35},choice(i,p.num(i))+String::fromUTF8("   ▾"));
        }
        button(Then,{666,29,182,35},then?tr("●  Тогда","●  Then"):tr("○  Сейчас","○  Now"),true);
        // Apartment silhouettes with meter-driven lit windows.
        g.setColour(light.withAlpha(.05f));g.fillRect(0,82,874,156);
        int peers=0,frames=N;float peak=0;
        const bool listing=desk&&channelsOpen&&p.review.phase==Review::Idle;
        if(shownHouse!=p.num(Group)){shownHouse=p.num(Group);offset=0;}
        visible={};
        {ScopedLock lock(registry().lock);
        for(auto* n:registry().nodes){
            int role=n->num(RoleId);
            if(!shownHouse||n->num(Group)!=shownHouse||role<=Off||role>=Desk)continue;
            if(listing&&peers>=offset&&peers<offset+4){
                auto& r=visible[peers-offset];
                r.id=n->number;r.role=role;
                r.amount=.01f*std::min(n->get(Power),n->get(Limit));
                r.balance=n->get(Trim)*r.amount;
                r.enabled=n->num(PhraseLocal)!=0;
                r.returned=r.enabled&&r.amount>0?n->phraseMeter.load(std::memory_order_relaxed):0;
                for(int k=0;k<B;k++){
                    float cut=n->relayMeter[k].load(std::memory_order_relaxed);
                    if(cut>r.cut){r.cut=cut;r.band=k;r.driver=n->relayDriver[k].load(std::memory_order_relaxed);}
                }
            }
            ++peers;frames=std::min(frames,n->capture.count.load());peak=std::max(peak,n->post.load());}}
        bool showBus=desk||p.num(RoleId)==Watch;
        bool showMap=!showBus&&page==0&&p.sections.any();
        if(!showBus&&!showMap)for(int j=0;j<13;++j){
            int h=45+(j*73)%79,x=331+j*43;
            g.setColour(bg.brighter(.04f+.022f*(j%4)));g.fillRect(x,238-h,41,h);
            for(int y=0;y<h/15;++y)for(int u=0;u<3;++u){
                bool lit=(j*31+u*11+y*7)%13==2;
                g.setColour((lit?amber:light).withAlpha(lit?.57f:.095f));g.fillRect(x+6+11*u,246-h+y*15,6,7);
            }
        }
        for(int j=0;j<2;++j){Path rail;
            if(desk){
                rail.startNewSubPath(265,121+j*12);rail.quadraticTo(385,81+j*12,516,105+j*12);
            }else{
                rail.startNewSubPath(353,120+j*13);rail.quadraticTo(584,61+j*13,845,109+j*13);
            }
            kc::trace(g,en,j,rail,desk?10:11,dim.withAlpha(.28f));
        }
        if(showMap){
            int lo=2147483647,hi=-1;
            for(auto& a:p.timeline){
                int t=int(a.load()>>32)-1;
                if(t>=0){lo=std::min(lo,t);hi=std::max(hi,t);}
            }
            if(hi>=lo){
                int role=p.num(RoleId),band=p.num(Band);
                float w=487.f/(hi-lo+1);
                int top=0;bool parked=false;
                g.setColour(bg);g.fillRoundedRectangle(341,114,505,116,6);
                for(auto& a:p.timeline){
                    auto v=a.load();int t=int(v>>32)-1;if(t<lo||t>hi)continue;
                    float x=350+(t-lo)*w;
                    int depth=0;for(int j=0;j<4;j++)depth=std::max(depth,int((v>>(8*j))&255));
                    float h=depth*(38.f/255);
                    g.setColour(dim.withAlpha(.44f));g.fillRect(x,195-h,std::max(w,.9f),h);
                    auto patch=p.sections.entries[t%N].load();
                    if(!patch)continue;
                    int amount=p.sections.extra(t,role,band);
                    bool active=amount&&p.get(Cut)>0&&std::min(p.get(Power),p.get(Limit))>0;
                    parked|=!active;top=std::max(top,amount);
                    g.setColour(active?amber:dim);g.fillRect(x,198.f,std::max(w,.9f),4.f);
                }
                txt(tr("Локальные уступки","Local yield"),{351,120,178,23},16,light,Justification::centredLeft);
                txt(parked?tr("Есть неактивные участки","Some sections inactive"):
                    tr("До +","Up to +")+String(top*.1,1)+tr(" п.п."," pp"),{536,120,298,23},15,amber,Justification::centredRight);
                txt(String(lo*.04,2)+" s",{351,204,130,22},14,dim,Justification::centredLeft);
                txt(String((hi+1)*.04,2)+" s",{699,204,135,22},14,dim,Justification::centredRight);
            }
        }
        if(showBus){
            if(desk)button(PhrasesOn,{526,89,146,31},label(PhrasesOn)+(p.num(PhrasesOn)?"  +":"  -"),p.num(PhrasesOn));
            if(desk)button(EnsembleOn,{680,89,162,31},label(EnsembleOn)+(p.num(EnsembleOn)?"  +":"  -"),p.num(EnsembleOn));
            if(desk&&p.review.series.count&&p.review.phase!=Review::Mismatch){
                #include "Series.inc"
            }else if(desk&&(p.review.prediction.pick>=0||p.review.prediction.complete())&&p.review.phase!=Review::Mismatch&&
                     (p.review.phase==Review::Offer||p.review.prediction.active)){
                #include "Forecast.inc"
            }else{
            const String names[]={"M  /  LUFS","S  /  LUFS","60 s  /  LUFS","Peak  /  dBTP",tr("Моно  /  дБ","Mono  /  dB")};
            float values[]={p.bus.moment.load(),p.bus.shortTerm.load(),p.bus.integrated.load(),p.bus.tp.load(),p.bus.fold.load()};
            for(int i=0;i<5;i++){
                int x=339+i*103;float v=values[i];
                Colour colour=((i==3&&v>=-1)||(i==4&&v>-150&&v<-6))?amber:light;
                txt(names[i],{x,139,96,19},14,dim);
                txt(v<-150?String::fromUTF8("—"):String(v,1),{x,158,96,37},26,colour);
                g.setColour(dim.withAlpha(.18f));g.fillRect(x+7,204,82,4);
                float f=i<3?sat((v+50)/50):i==3?sat((v+48)/48):sat((v+18)/18);
                g.setColour(colour);g.fillRect(x+7,204,int(82*f),4);
            }
            }
        }
        txt(tr("ДОМ  ","HOUSE  ")+String(p.num(Group))+"    /    "+String(peers)+tr(" дорожек"," tracks"),{28,98,300,25},18,light,Justification::centredLeft);
        txt(desk?tr("Общий пульт","Mix desk"):choice(RoleId,p.num(RoleId))+"   #"+String(p.number),{26,126,297,40},30,paper,Justification::centredLeft);
        auto db=[](float x){return x>.00001f?String(20*std::log10(x),1):String::fromUTF8("—");};
        txt("IN   "+db(p.meter.load())+"     OUT   "+db(p.post.load())+"   dBFS",{28,174,300,22},15,dim,Justification::centredLeft);
        txt(desk?(tr("Захват   ","Capture   ")+String(peers?frames*.04:0.,1)+(peers&&frames==N?tr(" с · лимит   "," s · full   "):" s     ")+tr("Пик   ","Peak   ")+db(peak)):(p.keyConnected?tr("Ключ подключён","Key connected"):tr("Без внешнего ключа","No external key")),{28,200,300,22},15,amber,Justification::centredLeft);
        txt(tr("Оригинал","Original"),{27,250,160,24},17,dim,Justification::centredLeft);
        txt(tr("Власть плагину","Plugin control"),{640,250,207,24},17,dim,Justification::centredRight);
        txt(String(p.get(Power),1)+" %",{330,244,214,32},25,light);
        hit[Power]={29,276,816,31};float w=816*p.get(Power)/100;
        g.setColour(dim.withAlpha(.25f));g.fillRect(29,289,816,3);
        g.setColour(light);g.fillRect(29.f,289.f,w,3.f);g.fillEllipse(22+w,283,15,15);
        if(desk)for(int i=0;i<5;i++)button(Count+i,{27+i*166,319,156,37},label(Count+i),i==1);
        auto dial=[&](int i,int x,int y,int diameter){
            auto& s=spec[i];float v=(p.get(i)-s.lo)/(s.hi-s.lo);int r=diameter/2;
            hit[i]={x-62,y-r-6,124,diameter+36};
            for(int j=0;j<29;++j){
                float t=-2.32f+4.64f*j/28;float k=std::sin(t),c=-std::cos(t);
                g.setColour(j<=v*28?light:dim.withAlpha(.29f));float outer=r+(i==Motion?4+3*std::sin(t*7+v*6):4);
                g.drawLine(x+r*k,y+r*c,x+outer*k,y+outer*c,1.65f);}
            txt(String(p.get(i),i==Trim||i>=LoGain?1:0),{x-42,y-12,84,24},16,paper);
            txt(label(i),{x-66,y+r+4,132,21},14,dim);
        };
        if(!desk)for(int t=0;t<10;++t){
            auto caption=label(Tabs+t).upToFirstOccurrenceOf("  /",false,false);
            button(Tabs+t,{27+83*t,316,76,34},caption,page==t);
        }
        if(desk){
            auto& rv=p.review;
            bool available=p.hasForm()&&rv.phase==Review::Idle;
            if(listing){
                #include "Channels.inc"
            }else if(available&&mapOpen){
                auto& f=p.form;
                auto stamp=[](int tick){
                    return String(tick/1500)+":"+String(tick/25%60).paddedLeft('0',2)+"."+String(tick%25*4).paddedLeft('0',2);
                };
                auto letter=[](int id){return id<0?String("-"):String::charToString(juce_wchar('A'+id));};
                focusZone=std::clamp(focusZone,0,f.count-1);
                auto z=f.zones[focusZone];
                int origin=f.zones[0].first,finish=f.zones[f.count-1].end;
                auto pos=[&](int t){return 27+820*(t-origin)/(finish-origin);};
                txt(tr("КАРТА  /  ФАКТУРА","MAP  /  TEXTURE"),{27,367,175,28},16,light,Justification::centredLeft);
                txt(letter(z.letter)+"     "+stamp(z.first)+"  –  "+stamp(z.end),{210,367,445,28},19,paper);
                button(MapToggle,{718,367,129,28},label(MapToggle));
                for(int k=0;k<f.count;++k){
                    auto v=f.zones[k];
                    Box cell(pos(v.first),403,pos(v.end)-pos(v.first),41);
                    hit[ZoneId+k]=cell;
                    bool here=k==focusZone,repeat=z.letter>=0&&z.letter==v.letter;
                    auto ink=repeat?light:paper;
                    g.setColour(here?light:ink.withAlpha(hover==ZoneId+k?.32f:repeat?.21f:.085f));
                    g.fillRoundedRectangle(cell.reduced(1,0).toFloat(),4);
                    txt(letter(v.letter),cell,19,here?bg:ink);
                    if(repeat&&!here){g.setColour(light);g.fillRect(cell.reduced(3,0).removeFromBottom(2));}
                }
                txt(stamp(origin),{27,449,100,26},15,dim,Justification::centredLeft);
                txt(tr("Одинаковые буквы — похожее звучание","Matching letters mark similar textures"),{137,449,600,26},15,dim);
                txt(stamp(finish),{747,449,100,26},15,dim,Justification::centredRight);
            }else{
            if(rv.phase==Review::Mismatch&&rv.offset.visible()){
                #include "RangePanel.inc"
            }else if(rv.phase==Review::Better||rv.phase==Review::Saved||rv.phase==Review::Declined||
               (rv.phase==Review::Mismatch&&rv.busVerdict==BusPass::Verdict::Timing)){
                #include "BusReview.inc"
            }else{
                dial(Space,133,417,76);dial(Motion,318,420,64);dial(Seed,495,422,54);
            }
            if(available)button(MapToggle,{634,402,180,34},label(MapToggle));
            else if(rv.phase==Review::Idle){
            txt(tr("Слушать  →  проиграть фрагмент","Listen  →  play a section"),{590,388,267,27},16,light);
            txt(tr("Остановить  →  Собрать","Stop  →  Build"),{590,418,267,27},16,dim);
            }else{
                g.setColour(Colours::black.withAlpha(.19f));g.fillRoundedRectangle(584,368,263,111,6);
                bool done=rv.phase==Review::Better||rv.phase==Review::Declined||rv.phase==Review::Saved;
                String heading=rv.phase==Review::Playing&&rv.prediction.active?tr("Проверка прогноза","Verify prediction"):
                  rv.phase==Review::Playing&&rv.series.count?tr("Серия  ","Series  ")+String(rv.series.done+1)+" / "+String(rv.series.count):
                  rv.phase==Review::Better&&rv.series.winner>=0?tr("Выбрана проба  ","Selected trial  ")+String(rv.series.winner+1):
                  rv.phase==Review::Offer&&rv.prediction.noPick()?tr("Нет рекомендации","No recommendation"):
                  rv.phase==Review::Offer?tr("Пробная уступка","Trial yield"):
                  rv.phase==Review::Playing?tr("Проба · повтори фрагмент","Trial · replay section"):
                  rv.phase==Review::Better?tr("Конкуренция снизилась","Less overlap"):
                  rv.phase==Review::Declined?(rv.series.count?tr("Все пробы отклонены","All trials declined"):trialReason(rv.finding,rv.busVerdict)):
                  rv.phase==Review::Saved?tr("Применено","Applied"):
                  rv.phase==Review::Mismatch?mismatchTitle():tr("Нет поправок","No suggestion");
                txt(heading,{590,373,251,24},17,rv.phase==Review::Declined||rv.phase==Review::Mismatch?amber:light);
                if(rv.phase==Review::Mismatch){
                    String who=rv.issueId?tr("Дорожка #","Track #")+String(rv.issueId):String();
                    if(rv.series.count)who+=tr("   Замеров ","   Measured ")+String(rv.series.done)+" / "+String(rv.series.count);
                    txt(who,{589,397,253,22},15,paper);
                    txt(rv.canRetry()?tr("Повтори пробу","Retry trial")+String("  ")+String(rv.to,1)+" %":
                        tr("Начни новую проверку","Run a new Check"),{589,423,253,24},16,light);
                    txt(tr("Звук не сохранён","Trial not saved"),{589,447,253,22},15,dim);
                }else if(rv.target>=0){
                    txt(choice(RoleId,rv.role)+"   #"+String(rv.baseline[rv.target].id)+"   /   "+choice(Band,rv.band)+" Hz",{589,397,253,22},15,paper);
                    txt(tr("Уступка   ","Yield   ")+String(rv.from,1)+String::fromUTF8(" → ")+String(rv.to,1)+" %",{589,422,253,22},15,dim);
                    String m=choice(RoleId,rv.role==Bass?Kick:Lead)+"  /  RMS   "+String(rv.score,rv.phase==Review::Offer?4:3);
                    if(done)m+=String::fromUTF8(" → ")+String(rv.trial,3);
                    txt(m,{588,446,255,24},16,light);
                }else{
                    txt(tr("Собери и проверь один участок","Build and check one passage"),{588,407,255,24},15,dim);
                    txt(tr("без повторов и автоматизации.","without looping or automation."),{588,431,255,24},15,dim);
                }
            }
            }
            int firstButton=rv.phase==Review::Offer&&rv.prediction.pick>=0?PredictButton:Count+5;
            button(firstButton,{27,499,156,34},label(firstButton),firstButton==PredictButton);
            int resultButton=(rv.phase==Review::Offer||rv.canExtend())?SeriesButton:Count+6;
            if(rv.canRetry())button(RetryButton,{193,499,156,34},label(RetryButton),true);
            else if(rv.phase!=Review::Mismatch)button(resultButton,{193,499,156,34},label(resultButton));
            if(rv.phase==Review::Idle){
                button(ChannelList,{359,499,157,34},listing?tr("Назад","Back"):tr("Дорожки","Tracks"),listing);
                if(listing){
                    if(offset>0)button(PrevTracks,{565,499,62,34},"<");
                    txt(String(peers?offset+1:0)+" – "+String(std::min(offset+4,peers))+" / "+String(peers),{630,499,144,34},16,dim);
                    if(offset+4<peers)button(NextTracks,{782,499,65,34},">");
                }else txt(available&&mapOpen?tr("Выдели интервал в DAW и проверь.","Select this range in your DAW and check."):tr("Повтори фрагмент. Открой «Слух».","Replay the section. Open Ear."),{528,499,319,34},15,dim);
            }
            else{
                if(rv.phase==Review::Offer||rv.phase==Review::Better){
                    int cmd=rv.phase==Review::Offer?Count+7:Count+8;
                    button(cmd,{359,499,156,34},label(cmd),true);
                }else txt(rv.phase==Review::Playing?tr("Стоп → Итог","Stop → Result"):tr("См. Слух","See Ear"),{359,499,156,34},15,dim);
                button(Count+9,{525,499,156,34},label(Count+9));
                if(rv.target>=0&&rv.phase!=Review::Mismatch)
                    txt(String(rv.first*.04,2)+String::fromUTF8(" – ")+String(rv.end*.04,2)+" s",{687,498,162,35},15,amber);
                else if(rv.phase==Review::Mismatch&&rv.offset.visible())
                    txt(String(rv.offset.rate)+tr(" Гц"," Hz"),{688,499,159,34},15,dim);
                else txt(tr("При равном RMS","RMS matched"),{688,499,159,34},15,dim);
            }
        }else if(page==0){
            dial(Limit,83,408,72);dial(Trim,224,409,68);dial(Pan,359,410,58);dial(Space,494,410,64);
            dial(Motion,632,411,54);dial(Key,770,411,60);
            button(Band,{30,494,207,34},label(Band)+"   "+choice(Band,p.num(Band))+String::fromUTF8(" ▾"));
            button(Cut,{250,494,190,34},label(Cut)+"   "+String(p.get(Cut),1)+" %");
            button(Seed,{454,494,173,34},label(Seed)+"   "+String(p.num(Seed)));
            if(showMap)button(ClearLocal,{641,494,203,34},label(ClearLocal));
            else txt(tr("Тяни   /   Shift точно","Drag   /   Shift fine"),{639,494,204,32},14,dim);
        }else if(page==9){
            #include "RelayPanel.inc"
        }else{
            #include "Panels.inc"
        }
        txt(help(hover,Time::getMillisecondCounter()-entered>=5000),{26,545,823,39},15,amber,Justification::centredLeft);
    }
};
inline AudioProcessorEditor* Node::createEditor(){return new View(*this);}
}
