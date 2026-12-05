#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <iterator>

namespace landing {
struct Patch {float beat, metal, noise, bend, pulse, drift, attack, release, tone, drive, echo, space, gain;};
struct Preset {int family; const char *group,*groupRu,*branch,*branchRu,*name,*nameRu; Patch patch;};
using PatchVector = std::array<float,13>;
static_assert(sizeof(Patch)==sizeof(PatchVector));
namespace details {
constexpr Patch pct(int b,int m,int n,int x,int p,int d,int a,int r,int t,int v,int e,int s,int g=66) {
    return {b/100.f,m/100.f,n/100.f,x/100.f,p/100.f,d/100.f,a/100.f,r/100.f,t/100.f,v/100.f,e/100.f,s/100.f,g/100.f};
}
}
#define KC_LANDING(i,g,r,b,br,n,nr,...) {i,g,r,b,br,n,nr,details::pct(__VA_ARGS__)}
inline constexpr Preset bank[]={
// Beat metal noise bend pulse drift attack release tone drive echo space [gain]
KC_LANDING(0,"Drone","Гул","Slow beats","Биения","Night bus","Ночной рейс",19,12,10,12,8,23,48,60,31,18,10,22),
KC_LANDING(0,"Drone","Гул","Slow beats","Биения","Empty depot","Депо",26,25,13,14,13,30,58,84,47,14,29,75),
KC_LANDING(0,"Drone","Гул","Friction","Трение","Live wire","Провод",86,65,11,25,24,29,16,39,76,58,10,16),
KC_LANDING(0,"Drone","Гул","Friction","Трение","Grid fault","Замыкание",73,42,31,40,31,48,27,67,47,77,31,40),
KC_LANDING(0,"Drone","Гул","Adrift","Дрейф","Waterline","Ватерлиния",42,18,15,60,15,88,81,85,33,16,22,70),
KC_LANDING(0,"Drone","Гул","Adrift","Дрейф","Lift shaft","Шахта лифта",55,38,19,84,27,71,43,72,56,30,53,62),
KC_LANDING(1,"Bowed metal","Смычок","Drag","Волочение","Rust trail","След ржавчины",27,51,40,21,9,18,66,43,31,51,7,27),
KC_LANDING(1,"Bowed metal","Смычок","Drag","Волочение","Chain link","Звено",31,59,58,41,21,42,45,52,50,36,25,41),
KC_LANDING(1,"Bowed metal","Смычок","Screech","Визг","Last tram","Трамвай",51,95,16,62,22,40,15,35,79,58,17,26,58),
KC_LANDING(1,"Bowed metal","Смычок","Screech","Визг","Brake dust","Колодки",75,88,47,37,41,26,6,21,69,73,7,12,58),
KC_LANDING(1,"Bowed metal","Смычок","Resonance","Резонанс","Long rail","Рельс",21,77,8,19,12,25,31,91,61,16,47,76),
KC_LANDING(1,"Bowed metal","Смычок","Resonance","Резонанс","Tank wall","Цистерна",54,73,18,37,18,46,49,77,36,25,24,88),
KC_LANDING(2,"Breath","Дыхание","Whisper","Шёпот","Close by","У виска",13,9,87,15,17,31,24,34,62,12,6,14),
KC_LANDING(2,"Breath","Дыхание","Whisper","Шёпот","Next room","За стеной",25,15,76,24,24,51,46,67,37,14,20,62),
KC_LANDING(2,"Breath","Дыхание","Vowels","Гласные","No reply","Нет ответа",23,30,29,44,14,48,49,74,62,21,33,64),
KC_LANDING(2,"Breath","Дыхание","Vowels","Гласные","Mouth shut","Без слов",39,19,21,35,8,28,37,49,29,40,12,29),
KC_LANDING(2,"Breath","Дыхание","Gasp","Одышка","Fourth floor","Четвёртый",48,12,70,44,81,43,6,22,50,32,13,16),
KC_LANDING(2,"Breath","Дыхание","Gasp","Одышка","Thin air","Разрежение",36,31,53,75,68,69,18,45,72,14,36,56),
KC_LANDING(3,"Radio","Эфир","Static","Шипение","Snow screen","Снег",12,15,95,10,12,22,12,19,75,21,6,8),
KC_LANDING(3,"Radio","Эфир","Static","Шипение","Basement TV","Телевизор",33,28,81,33,26,44,30,35,34,53,16,28),
KC_LANDING(3,"Radio","Эфир","Tuning","Поиск","Wrong band","Не та волна",30,59,33,82,21,84,35,45,74,25,13,21),
KC_LANDING(3,"Radio","Эфир","Tuning","Поиск","Cold signal","Позывной",68,38,48,67,34,72,53,67,48,40,52,48),
KC_LANDING(3,"Radio","Эфир","Dropouts","Обрывы","Dead line","Разрыв",49,45,54,45,92,37,3,16,58,64,13,12),
KC_LANDING(3,"Radio","Эфир","Dropouts","Обрывы","Relay","Реле",24,27,69,18,72,59,15,31,43,37,63,42),
KC_LANDING(4,"Clock","Часы","Dry ticks","Щелчки","Latch","Щеколда",17,64,17,14,81,8,1,9,70,35,4,5),
KC_LANDING(4,"Clock","Часы","Dry ticks","Щелчки","Floorboard","Половица",31,23,42,26,68,17,2,16,33,53,8,14),
KC_LANDING(4,"Clock","Часы","Stumble","Сбой","Half step","Полшага",72,58,26,59,87,82,5,22,64,41,18,21),
KC_LANDING(4,"Clock","Часы","Stumble","Сбой","Lost minute","Минута",45,30,57,38,61,71,12,42,42,22,30,40),
KC_LANDING(4,"Clock","Часы","Counterpulse","Отзвук","Late knock","Стук",39,38,19,18,73,25,3,30,46,18,81,31),
KC_LANDING(4,"Clock","Часы","Counterpulse","Отзвук","Round trip","По кругу",58,77,9,24,57,35,11,61,72,27,69,73),
KC_LANDING(5,"Glass","Стекло","Chips","Осколки","Cut","Порез",41,87,31,28,22,14,1,17,83,36,14,23,58),
KC_LANDING(5,"Glass","Стекло","Chips","Осколки","Dust","Крошка",59,69,54,45,38,32,4,28,59,51,28,12,61),
KC_LANDING(5,"Glass","Стекло","Chime","Звон","One pane","Окно",15,77,4,8,12,11,2,74,73,8,16,39),
KC_LANDING(5,"Glass","Стекло","Chime","Звон","Winter hall","Зимний зал",26,86,9,17,17,25,8,96,60,14,48,89),
KC_LANDING(5,"Glass","Стекло","Warp","Излом","Hot glass","Расплав",64,54,14,85,18,73,29,79,41,41,24,58),
KC_LANDING(5,"Glass","Стекло","Warp","Излом","Ice crack","Трещина",81,85,21,65,39,59,6,57,68,27,54,37),
KC_LANDING(6,"Impact","Удар","Thud","Глухой","Heel","Каблук",16,12,19,37,8,15,1,13,28,38,6,10),
KC_LANDING(6,"Impact","Удар","Thud","Глухой","Steel door","Дверь",30,38,33,61,15,23,2,28,42,62,13,26),
KC_LANDING(6,"Impact","Удар","Cave-in","Обвал","Ceiling","Потолок",63,47,66,74,26,52,4,55,47,71,28,54,59),
KC_LANDING(6,"Impact","Удар","Cave-in","Обвал","Sinkhole","Провал",49,20,51,93,38,33,9,73,22,58,43,69,61),
KC_LANDING(6,"Impact","Удар","Aftershock","Толчки","Twin knocks","Два стука",38,28,29,44,78,27,1,42,39,42,73,28),
KC_LANDING(6,"Impact","Удар","Aftershock","Толчки","Underfoot","Под ногами",58,15,36,71,64,56,6,69,25,34,60,57),
KC_LANDING(7,"Spiral","Спираль","Slow climb","Подъём","Fifth floor","Пятый этаж",22,16,14,24,9,22,76,81,38,11,18,48),
KC_LANDING(7,"Spiral","Спираль","Slow climb","Подъём","No stairs","Без ступеней",34,34,23,35,17,34,54,93,56,25,37,82),
KC_LANDING(7,"Spiral","Спираль","Rush","Разгон","Slipstream","Сквозняк",57,47,55,85,49,69,19,42,61,35,21,38),
KC_LANDING(7,"Spiral","Спираль","Rush","Разгон","Overrun","Перегон",79,76,25,94,65,83,7,29,76,59,35,26,59),
KC_LANDING(7,"Spiral","Спираль","Loops","Петли","Return","Возврат",28,36,24,51,74,45,34,66,49,23,84,59),
KC_LANDING(7,"Spiral","Спираль","Loops","Петли","No exit","Без выхода",51,57,37,68,88,66,23,84,32,49,70,83)
};
#undef KC_LANDING
static_assert(std::size(bank)==48);

inline Patch variant(int i, std::uint32_t seed) noexcept {
    i=std::clamp(i,0,int(std::size(bank))-1);
    const Patch parent=bank[i].patch;
    if(!seed) return parent;
    std::uint32_t state=seed^(0x9e3779b9u*(1u+std::uint32_t(i)));
    auto bipolar=[&](){
        auto u=(state+=0x9e3779b9u);
        u=(u^(u>>16))*0x7feb352du; u=(u^(u>>15))*0x846ca68bu;
        return float((u^(u>>16))>>8)*(2.f/16777216.f)-1.f;
    };
    float tension=bipolar(), texture=bipolar(), distance=bipolar(), speed=bipolar();
    PatchVector delta{.085f*tension,.078f*texture,.072f*texture-.025f*distance,
        .060f*tension+.030f*speed,.071f*speed,.066f*tension+.033f*speed,
        -.036f*speed+.024f*distance,.077f*distance-.023f*speed,
        .065f*texture-.048f*distance,.065f*tension+.026f*texture,
        .061f*distance+.042f*speed,.118f*distance,0};
    const auto base=std::bit_cast<PatchVector>(parent);
    auto p=base;
    for(int k=0;k<12;++k){
        const float bound=std::min({.12f,.75f*base[k],.75f*(1.f-base[k])});
        p[k]+=std::clamp(delta[k]+.019f*bipolar(),-bound,bound);
    }
    // Keep every seed inside half the minimum within-family parent separation.
    float sq=0.f;
    for(int k=0;k<12;++k) sq+=(p[k]-base[k])*(p[k]-base[k]);
    if(sq>.27f*.27f) {
        const float scale=.27f/std::sqrt(sq);
        for(int k=0;k<12;++k) p[k]=base[k]+scale*(p[k]-base[k]);
    }
    return std::bit_cast<Patch>(p);
}
}


