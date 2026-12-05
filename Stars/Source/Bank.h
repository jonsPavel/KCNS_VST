#pragma once
#include "Patch.h"
#include <algorithm>
#include <cstdint>
#include <cstddef>

namespace prism {
struct Preset {
    const char *categoryRu,*categoryEn,*nameRu,*nameEn,*infoRu,*infoEn;
    Patch patch;
};
namespace factory {
struct Space {float drive, chorus, delay, seconds, feedback, reverb, size, damp;};
inline constexpr Space close{.10f,.04f,0,.105f,.11f,.055f,.21f,.55f},
 velvet{.14f,.22f,.048f,.242f,.21f,.16f,.44f,.72f},
 cathedral{.025f,.065f,.035f,.372f,.18f,.36f,.93f,.39f},
 mist{.04f,.34f,.13f,.417f,.42f,.31f,.85f,.64f},
 orbit{.085f,.19f,.235f,.375f,.44f,.21f,.69f,.41f},
 rock{.33f,.09f,.066f,.123f,.18f,.10f,.30f,.51f},
 glass{.01f,.12f,.125f,.255f,.30f,.26f,.70f,.29f},
 dry{.10f,0,0,.15f,.12f,0,.2f,.6f},
 cavern{.19f,.16f,.24f,.56f,.53f,.35f,.95f,.75f},
 hall{.07f,.145f,.025f,.195f,.16f,.22f,.6f,.47f};
// Authoring units are percent, semitones, cents, seconds and Hz. The DSP uses 0..1.
constexpr float root(float x){if(x<=0)return 0;float y=1;for(int n=0;n<15;n++)y=(y+x/y)*.5f;return y;}
constexpr Patch make(float a,float b,int ratio,int semis,int cents,int voices,int det,int sub,int noise,int fm,
                     int cut,int res,int env,float at,float dec,int sus,float rel,float hz,int depth,int scan,Space fx){
    return {a/8,b/8,ratio*.01f,(semis+24)/48.f,.5f+.01f*cents,(voices-1)/4.f,det*.01f,sub*.01f,noise*.01f,fm*.01f,
            cut*.01f,res*.01f,env*.01f,root((at-.002f)/4),root((dec-.01f)/3),sus*.01f,root((rel-.015f)/6),
            root((hz-.05f)/15),depth*.01f,scan*.01f,fx.drive,fx.chorus,fx.delay,(fx.seconds-.04f)/.71f,
            fx.feedback,fx.reverb,fx.size,fx.damp,.66f};
}
} // namespace factory
#define PRISM_ROW(ru,en,nr,ne,ir,ie,...) {ru,en,nr,ne,ir,ie,factory::make(__VA_ARGS__)},
inline constexpr Preset bank[]={
PRISM_ROW("Орган","Organ","Каменный свод","Stone Vault","Регистры 8′ и 4′. Держи аккорд, затем послушай хвост собора.","8' and 4' stops. Hold a chord and let the cathedral ring.",1,1,31,12,0,1,0,12,1,0,83,7,0,.032f,.33f,97,.19f,.25f,2,0,factory::cathedral)
PRISM_ROW("Орган","Organ","Ламповый дым","Valve Smoke","Мягкий нижний регистр и хорус для ночного соула.","A low stop and warm chorus for slow soul chords.",1,0,30,-12,1,1,0,7,0,0,66,8,4,.011f,.19f,92,.095f,4.7f,6,2,factory::velvet)
PRISM_ROW("Орган","Organ","Медный круг","Brass Halo","Высокий регистр и перегруз. Играй короткими аккордами.","Upper drawbar and drive. Try clipped chords.",1.12f,1,24,19,2,1,0,10,1,0,87,14,7,.004f,.18f,86,.074f,5.6f,11,1,factory::rock)
PRISM_ROW("Бас","Bass","Подвал","Cellar","Синус с нижней октавой. Сухой саб для редкого бита.","Sine and lower octave. Dry sub for sparse beats.",0,2,17,-12,0,1,0,26,0,0,49,5,6,.008f,.38f,86,.092f,.16f,0,0,factory::dry)
PRISM_ROW("Бас","Bass","Резиновый ток","Rubber Current","Короткий всплеск фильтра. Оставь паузу после каждой ноты.","A quick filter pop. Leave a gap between notes.",3,4,36,0,-4,1,0,35,0,4,34,46,54,.003f,.19f,33,.085f,1.7f,4,2,factory::close)
PRISM_ROW("Бас","Bass","Чёрный хром","Black Chrome","Жёсткая середина и перегруз для риффа в низком регистре.","Driven midrange for a low-register riff.",3.4f,5,42,12,-5,1,0,38,1,15,46,21,22,.005f,.39f,65,.135f,.72f,7,6,factory::rock)
PRISM_ROW("Лид","Lead","След кометы","Comet Trail","Две пилы и эхо 375 мс. Оставь место для ответной фразы.","Twin saws and a 375 ms echo. Leave space for the reply.",3,3,47,0,-8,3,30,9,0,0,75,11,12,.019f,.41f,80,.34f,4.5f,4,1,factory::orbit)
PRISM_ROW("Лид","Lead","Сломанный неон","Broken Neon","Узкий импульс с перегрузом прорезает плотный припев.","Driven pulse cuts through a dense chorus.",5,3,32,12,6,2,15,13,0,6,73,26,17,.004f,.2f,68,.16f,5,4,6,factory::rock)
PRISM_ROW("Лид","Lead","Тонкий лёд","Thin Ice","Мягкая атака, чистый верх и холодный отблеск эха.","A soft entrance with a bright, cold echo.",2,6,20,12,-3,1,0,0,1,6,72,8,8,.071f,.69f,73,.46f,4.8f,5,2,factory::glass)
PRISM_ROW("Пэд","Pad","Синий час","Blue Hour","Медленное раскрытие и широкий хорус под тихий вокал.","Slow bloom and wide chorus behind a quiet voice.",2,3,38,0,6,4,35,5,2,0,49,10,19,1.38f,1.4f,79,3.9f,.19f,11,10,factory::mist)
PRISM_ROW("Пэд","Pad","Солнечная пыль","Sun Dust","Октавное сияние и длинный зал для открытых аккордов.","Octave glow in a long hall. Play open voicings.",3,6,22,12,4,4,28,0,3,2,69,9,11,.65f,1.55f,88,2.6f,.32f,7,6,factory::cathedral)
PRISM_ROW("Пэд","Pad","Тень прилива","Undertow","Низкая волна с квинтой и далёким повтором.","Low swell with a fifth and distant repeats.",7,2,42,7,-5,3,26,10,4,9,45,20,15,2.15f,2,74,4.8f,.12f,17,15,factory::cavern)
PRISM_ROW("Щипок","Pluck","Иголка","Needle","Быстрый сухой щипок для шестнадцатых.","A fast dry pluck for sixteenths.",3,2,23,12,0,1,0,8,1,0,41,24,53,.002f,.13f,0,.067f,1,0,0,factory::close)
PRISM_ROW("Щипок","Pluck","По стеклу","On Glass","Звонкая октава даёт светлый след между нотами.","A chiming octave hangs between the notes.",2,6,32,12,1,2,10,0,1,5,59,19,33,.003f,.43f,0,.26f,.49f,1,3,factory::glass)
PRISM_ROW("Щипок","Pluck","Звонкий дождь","Silver Rain","Короткий импульс с пунктирным эхом при 120 BPM.","A short pulse with dotted-eighth echoes at 120 BPM.",5,1,35,0,-3,2,21,4,1,2,51,28,41,.005f,.27f,0,.19f,.6f,4,4,factory::orbit)
PRISM_ROW("Колокол","Bell","Сосулька","Icicle","Высокий стеклянный удар с медленным затуханием.","High glass strike with a lingering decay.",6,0,26,24,3,1,0,0,0,9,89,4,6,.003f,1.62f,0,1.37f,.35f,0,1,factory::glass)
PRISM_ROW("Колокол","Bell","Вечерний звон","Vespers","Тяжёлый колокол с нижней октавой и соборным хвостом.","A low octave gives the cathedral bell weight.",6,1,35,-12,0,1,0,8,1,4,72,7,6,.011f,2.68f,0,2.4f,.13f,2,0,factory::cathedral)
PRISM_ROW("Колокол","Bell","Кривая медь","Bent Copper","Расстроенные призвуки расходятся в длинном эхе.","Detuned partials scatter into a long echo.",6,8,24,17,16,2,13,0,2,23,78,12,11,.003f,1.14f,0,.87f,.78f,4,5,factory::cavern)
PRISM_ROW("Клавиши","Keys","Фетровый свет","Felt Light","Тихая атака и мягкий спад для аккордов под голосом.","Muted onset and mellow decay under a vocal.",2,0,36,12,1,1,0,7,2,2,53,8,26,.012f,.9f,18,.32f,.36f,1,0,factory::velvet)
PRISM_ROW("Клавиши","Keys","Плёнка","Tape Keys","Слегка расстроенные клавиши с мягким хорусом.","Slightly detuned keys with a soft chorus.",1,2,42,0,-10,2,18,2,4,0,62,12,15,.021f,.72f,43,.43f,.56f,6,5,factory::velvet)
PRISM_ROW("Клавиши","Keys","Белый зал","White Room","Чёткий верх и отражения для широких аккордов.","A crisp upper register with room for wide chords.",2,3,27,12,3,2,12,5,1,1,66,9,20,.006f,1.29f,26,.55f,.3f,2,2,factory::hall)
PRISM_ROW("Электропиано","Electric Piano","Тёплые язычки","Warm Tines","Колокольная атака и мягкий хорус для джазовых септаккордов.","Bell-like onset and mellow chorus for jazz sevenths.",0,6,17,12,1,1,0,3,0,7,60,7,32,.005f,1.45f,14,.39f,.41f,3,1,factory::velvet)
PRISM_ROW("Электропиано","Electric Piano","Холодная искра","Cold Spark","Высокий металлический призвук с коротким эхом.","A metallic top note with a short echo.",0,6,23,24,-4,1,0,0,0,14,73,8,24,.003f,1.03f,8,.32f,.7f,1,1,factory::glass)
PRISM_ROW("Электропиано","Electric Piano","Старый бар","Old Bar","Грубая атака, тёплый перегруз и быстрый спад.","A rough edge with warm drive and a quick decay.",2,1,32,12,4,1,0,7,2,8,51,19,30,.004f,.62f,22,.23f,4.2f,7,0,factory::rock)
PRISM_ROW("Струнные","Strings","Камерный свет","Chamber Light","Смычковое вступление и компактный зал для тихих созвучий.","A bowed entrance and small hall for quiet harmonies.",3,2,27,0,-4,3,14,0,3,0,65,7,10,.225f,.71f,83,.74f,.28f,3,3,factory::hall)
PRISM_ROW("Струнные","Strings","Ледяная арка","Ice Arch","Широкий октавный ансамбль с медленным вступлением.","A broad octave section with a slow entrance.",3,3,28,12,7,5,27,0,4,1,70,6,14,.86f,1.18f,89,2.08f,.36f,5,4,factory::cathedral)
PRISM_ROW("Струнные","Strings","Натянутый нерв","Taut Wire","Быстрые пульсации фильтра создают тревожное тремоло.","A fast filter pulse gives a tense tremolo.",3,5,19,0,8,3,23,5,3,1,58,14,16,.13f,.6f,77,.48f,6.2f,22,3,factory::velvet)
PRISM_ROW("Медные","Brass","Медный зов","Horn Call","Мягкий подъём фильтра для протяжной мелодии валторны.","A gentle filter swell for a horn-like melody.",3,4,23,0,-4,2,12,6,1,2,48,14,29,.092f,.57f,73,.23f,.31f,2,1,factory::hall)
PRISM_ROW("Медные","Brass","Фанфара","Fanfare","Резкая октавная атака для акцентов на сильной доле.","A sharp octave attack for downbeat accents.",3,3,33,12,3,3,17,4,2,1,61,18,34,.027f,.24f,51,.14f,1.2f,3,0,factory::rock)
PRISM_ROW("Медные","Brass","Дальний берег","Far Shore","Низкая квинта и тёмные повторы за линией горизонта.","Low fifths and dark repeats beyond the horizon.",3,1,25,7,-6,3,19,11,2,4,44,13,22,.38f,1.1f,88,1.37f,.22f,7,3,factory::cavern)
PRISM_ROW("Духовые","Woodwind","Вдох","Breath","Мягкий шум воздуха и чистая октава для флейтовой линии.","Soft air noise and a pure octave for a flute line.",0,2,18,12,2,1,0,0,8,1,72,7,6,.058f,.51f,82,.17f,4.7f,3,0,factory::hall)
PRISM_ROW("Духовые","Woodwind","Камыш","Reed","Полый прямоугольный тон для коротких ответных фраз.","A hollow square tone for short answering phrases.",4,2,35,0,-2,1,0,0,3,0,55,18,11,.029f,.25f,80,.113f,4.1f,4,1,factory::close)
PRISM_ROW("Духовые","Woodwind","Полярный ветер","Polar Wind","Свистящий верх и рассеянный воздух над длинной нотой.","A whistling upper register and diffuse breath on long notes.",2,0,28,19,6,2,12,0,11,3,71,23,9,.153f,.63f,78,.62f,.51f,8,5,factory::mist)
PRISM_ROW("Гитара","Guitar","Кедр","Cedar","Короткий щипок с тёплой серединой для переборов.","A warm midrange pluck for fingerpicked patterns.",2.4f,3,25,12,-2,1,0,4,3,2,45,11,41,.003f,.69f,5,.27f,.5f,0,1,factory::close)
PRISM_ROW("Гитара","Guitar","Двенадцать струн","Twelve Strings","Пара октав с лёгким биением для арпеджио.","A lightly detuned octave pair for arpeggios.",3,2,46,12,7,2,15,0,2,1,56,15,33,.005f,.92f,9,.4f,.68f,1,1,factory::glass)
PRISM_ROW("Гитара","Guitar","Ржавая струна","Rust String","Квинта и перегруз для приглушённого низкого риффа.","Fifth and drive for a muted low riff.",3,4,35,7,1,2,8,10,2,4,48,12,31,.003f,.31f,13,.12f,1.1f,0,0,factory::rock)
PRISM_ROW("Молоточки","Mallet","Палисандр","Rosewood","Круглая деревянная атака с коротким сухим спадом.","Rounded wooden strike with a short dry decay.",0,2,25,19,1,1,0,5,2,2,52,11,35,.002f,.29f,0,.122f,1,0,0,factory::close)
PRISM_ROW("Молоточки","Mallet","Олово","Pewter","Металлический удар со слабым тремоло и отражениями.","Metal strike with a soft tremolo and reflections.",0,6,38,12,3,1,0,0,0,8,72,10,15,.003f,.91f,0,.58f,5.1f,6,0,factory::hall)
PRISM_ROW("Молоточки","Mallet","Капли","Drops","Короткие звонкие капли чередуются с повтором 375 мс.","Short bright droplets answered by a 375 ms echo.",2,6,27,24,2,1,0,0,1,5,68,21,26,.004f,.32f,0,.19f,.7f,0,1,factory::orbit)
PRISM_ROW("Хор","Choir","Капелла","Chapel","Мягкие гласные и соборный хвост для тесных созвучий.","Soft vowels and a cathedral tail for close harmonies.",7,0,26,0,4,4,20,0,2,0,67,12,11,.48f,1.16f,89,2.16f,.27f,4,4,factory::cathedral)
PRISM_ROW("Хор","Choir","Шёпот","Whispers","Воздушная текстура с медленным движением гласных.","An airy layer with slow vowel motion.",7,2,34,12,-6,3,28,0,12,1,58,15,9,.75f,1.41f,80,2.78f,.18f,7,8,factory::mist)
PRISM_ROW("Хор","Choir","Низкий обет","Low Vow","Низкий вокальный слой с затемнёнными повторами.","A lower vocal layer with dark repeats.",7,1,36,-12,3,3,16,12,3,4,49,19,16,.29f,.85f,91,1.8f,.39f,9,5,factory::cavern)
PRISM_ROW("Звуковой пейзаж","Soundscape","Пыль звёзд","Star Dust","Медленный спектральный прилив. Удерживай ноту несколько секунд.","A slow spectral tide. Hold a note for several seconds.",8,6,34,12,-14,4,47,0,7,15,59,21,19,2.55f,2.28f,82,4.71f,.12f,19,28,factory::mist)
PRISM_ROW("Звуковой пейзаж","Soundscape","Свод пещеры","Cave Roof","Густой нижний слой с долгими отражениями в темноте.","A dense lower layer with long dark reflections.",7.5f,3,21,-12,7,3,35,13,9,14,39,32,21,1.7f,1.9f,87,5.43f,.21f,16,32,factory::cavern)
PRISM_ROW("Звуковой пейзаж","Soundscape","Полоса света","Light Band","Светлая квинта с пульсацией фильтра и эхом.","A bright fifth with a pulsing filter and echo.",5.5f,7,43,7,15,5,39,0,4,8,63,23,12,.87f,1.37f,77,3.22f,1.5f,23,33,factory::orbit)
PRISM_ROW("Эффекты","SFX","Искровой разряд","Arc Flash","Короткий шумовой разряд с резким закрытием фильтра.","A short noise discharge with a fast filter drop.",8,5,37,17,-17,1,0,0,49,42,33,42,59,.002f,.22f,0,.1f,8.4f,11,32,factory::rock)
PRISM_ROW("Эффекты","SFX","Подъём давления","Pressure Rise","Удерживай клавишу, пока фильтр медленно выходит наверх.","Hold the key while the filter slowly rises.",3,8,49,12,9,4,60,3,42,22,24,37,70,2.86f,.78f,88,1.15f,.35f,6,25,factory::hall)
PRISM_ROW("Эффекты","SFX","Радиомаяк","Radio Beacon","Узкая пульсация с металлическими повторами в стерео.","A narrow pulse with metallic stereo repeats.",6,5,35,13,20,1,0,0,11,36,52,55,16,.025f,.51f,65,.7f,3.8f,39,40,factory::orbit)
};
#undef PRISM_ROW

inline Patch variant(int index,std::uint32_t seed) noexcept {
    const int i=std::clamp(index,0,int(sizeof(bank)/sizeof(bank[0]))-1);
    auto p=bank[i].patch;
    if(!seed)return p;
    auto next=[&]{
        std::uint32_t x=(seed+=0x9e3779b9u);
        x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
        return (x>>8)*(2.f/16777216.f)-1.f;
    };
    const int family=i/3;
    const bool organ=family==0,bass=family==1,fx=family>=14;
    const float shade=next(),width=next(),life=next(),space=next();
    auto bound=[](float x){return std::clamp(x,0.f,1.f);};
    auto scale=[&](float& x,float delta){x=bound(x*(1+delta));};
    // All changes start from the authored centre. No parameter can random-walk away.
    // Keep tuning intervals, voice count, delay time and gain. Zero FX remain bypassed.
    if(!organ){
        const float radius=fx?.065f:bass?.013f:.026f;
        p.a=bound(p.a+radius*next());p.b=bound(p.b+radius*next());
        p.fine=bound(p.fine+next()*(bass?.017f:fx?.068f:.036f));
    }
    p.mix=bound(p.mix+(organ?.105f:.08f)*next());
    scale(p.detune,.24f*width);scale(p.sub,.21f*next());
    scale(p.noise,.31f*next());scale(p.fm,.24f*next());
    p.cut=bound(p.cut+shade*(bass?.045f:organ?.064f:.078f));
    scale(p.env,.14f*next());scale(p.res,.2f*next());
    scale(p.attack,.10f*life+.026f*next());scale(p.decay,.105f*life+.018f*next());
    scale(p.sustain,(organ?.021f:.065f)*next());scale(p.release,.11f*life+.025f*next());
    scale(p.rate,.085f*next());scale(p.depth,.19f*next());scale(p.scan,.22f*next());
    scale(p.drive,.18f*shade);scale(p.chorus,.28f*width);scale(p.delay,.21f*space);
    scale(p.feedback,.105f*space);scale(p.reverb,.24f*space);scale(p.size,.09f*space);
    scale(p.damp,-.11f*shade);
    return p;
}
} // namespace prism
