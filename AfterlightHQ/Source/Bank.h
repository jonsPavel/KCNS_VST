#pragma once
static StringArray presetNames(bool ru){
 return ru ? StringArray{String::fromUTF8("Голос / Тихая строка"),String::fromUTF8("Голос / Ближе"),String::fromUTF8("Голос / На одном дыхании"),String::fromUTF8("Ритм / Первый удар"),String::fromUTF8("Ритм / Ломаный свет"),String::fromUTF8("Ритм / Шаги"),String::fromUTF8("Низ / Длинная нота"),String::fromUTF8("Низ / Пружина"),String::fromUTF8("Низ / Подвал"),String::fromUTF8("Пространство / Сквозняк"),String::fromUTF8("Пространство / Окно"),String::fromUTF8("Пространство / Погасло")}
 : StringArray{"Voice / Quiet line","Voice / Closer","Voice / One breath","Rhythm / First hit","Rhythm / Broken light","Rhythm / Footsteps","Bass / Long note","Bass / Spring","Bass / Basement","Space / Draught","Space / Window","Space / Lights out"};
}
struct Recipe {int model; float reduction,mid,makeup,drive,speed,memory,bias,mix; bool limit;};
static constexpr Recipe recipes[]={
 {4,.41f,.27f,.27f,.47f,.48f,.46f,.51f,1,false},
 {1,.51f,.40f,.255f,.56f,.40f,.32f,.54f,.91f,false},
 {6,.48f,.34f,.28f,.50f,.55f,.75f,.48f,.97f,false},
 {0,.48f,.38f,.28f,.48f,.66f,.18f,.50f,.75f,false},
 {2,.58f,.45f,.30f,.68f,.31f,.21f,.67f,.58f,true},
 {5,.50f,.33f,.28f,.57f,.45f,.53f,.44f,.72f,false},
 {3,.45f,.10f,.29f,.46f,.59f,.73f,.48f,.93f,false},
 {0,.40f,.14f,.28f,.50f,.34f,.17f,.52f,.85f,false},
 {2,.51f,.19f,.30f,.65f,.54f,.62f,.39f,.72f,true},
 {1,.32f,.62f,.25f,.44f,.68f,.56f,.55f,.61f,false},
 {4,.40f,.48f,.26f,.55f,.61f,.81f,.40f,.80f,false},
 {6,.52f,.22f,.29f,.61f,.74f,1,.33f,.76f,false}};
