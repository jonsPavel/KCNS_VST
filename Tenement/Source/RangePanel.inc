// Command-thread snapshot. End is exclusive, matching DAW block positions.
const auto& off=rv.offset;
g.setColour(Colours::black.withAlpha(.19f));g.fillRoundedRectangle(27,368,544,111,6);
auto cell=[&](String label,int y,Colour colour){
    txt(label,{42,y,171,22},15,colour,Justification::centredLeft);
};
cell(tr("Границы в отсчётах","Sample positions"),374,dim);
cell(tr("Исходный проход","Original pass"),399,paper);
cell(tr("Повтор","Replay"),423,paper);
cell(tr("Поправка","Correction"),448,light);
auto column=[&](int x,String title,int64_t ref,int64_t played){
    auto value=[&](String s,int y,Colour colour){
        txt(s,{x,y,155,22},16,colour,Justification::centredRight);
    };
    value(title,374,dim);
    value(String(juce::int64(ref)),399,paper);
    value(String(juce::int64(played)),423,ref==played?dim:amber);
    value((ref>played?String("+"):String())+String(juce::int64(ref-played)),448,ref==played?dim:light);
};
column(223,tr("Начало","Start"),off.reference.first,off.actual.first);
column(399,tr("Конец","End"),off.reference.end,off.actual.end);
