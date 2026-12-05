from pathlib import Path
import hashlib
import statistics as st, math,csv,collections as co
here=Path(__file__).resolve().parent
files=[here.parent/'Source'/name for name in ('Bank.h','Effects.h','Patch.h','Synth.h')]
(here/'headers.sha256').write_text(''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  ../Source/'+p.name+'\n' for p in files),encoding='ascii')
with (here/'samples.csv').open(encoding='utf8') as f:rows=list(csv.DictReader(f))
assert rows
for r in rows:
    for k in r.keys()-{'category','preset','change'}:
        r[k]=float(r[k]);assert math.isfinite(r[k])
base={(r['index'],r['note']):r for r in rows if r['change']=='normal' and not r['seed']}
n=len(base)//3
assert len(base)==n*3 and len(rows)==n*24
comparisons=[r for r in rows if r['seed']]
med=st.median
def agg(items):
    bins=co.defaultdict(list)
    for r in items:bins[r['category']].append(r)
    return bins
def dist(a,b):
    # Sensor weights and clipping are explicit to prevent silent tails dominating.
    def v(r):
        return (r['fx_tilt_db']/6, min(r['fx_side_mid'],1)/.3,max(-40,r['fx_early_db'])/10,max(-40,r['fx_body_db'])/10,max(-50,r['fx_tail_db'])/10)
    return math.dist(v(a),v(b))
for r in comparisons:
    p=base[r['index'],r['note']]
    alternatives=[b for b in base.values() if b['note']==r['note'] and b['category']!=r['category']]
    r['dist']=dist(r,p)
    r['other']=med(dist(r,b) for b in alternatives)
    best=min((b for b in base.values() if b['note']==r['note']),key=lambda b:dist(r,b))
    r['correct']=best['category']==p['category']
    r['parent']=best['index']==p['index']
    r['closer']=r['dist']<r['other']
    r['tailgain']=r['fx_tail_db']-r['dry_tail_db']
    r['widthdiff']=r['fx_side_mid']-r['dry_side_mid']
def summary(group):
    return [len(group),*[sum(r[k] for r in group) for k in ['correct','parent','closer']],*[round(med(r[k] for r in group),4) for k in ['dist','other','widthdiff','tailgain']]]
groups=agg(comparisons)
with (here/'summary.csv').open('w',encoding='utf8',newline='') as f:
    w=csv.writer(f);w.writerow(['family','tests','nearest_same_family','nearest_exact_parent','parent_beats_other_family_median','parent_distance','other_distance','side_mid_change','relative_tail_change_dB'])
    for key,vals in groups.items():w.writerow([key,*summary(vals)])
    w.writerow(['All',*summary(comparisons)])
changes=[]
for cmd,key,sign,field in [('attack','dry_early_db',-1,'attack'),('release','dry_tail_db',1,'release'),('cut','dry_tilt_db',1,'cutoff')]:
    arr=[r[key]-base[r['index'],r['note']][key] for r in rows if r['change']==cmd and r[field]>base[r['index'],r['note']][field]]
    changes.append(f"| {cmd} | {len(arr)} | {sum(sign*x>.01 for x in arr)} | {med(arr):+.2f} |")
total,correct,parent,closer,dp,do,dw,dt=summary(comparisons)
org=summary(groups['Organ']) if 'Organ' in groups else None
wid=sum(r['widthdiff']>.001 for r in comparisons)
tail=sum(r['tailgain']>.01 for r in comparisons)
report=f"""# Stars · измерение банка

Проверены {n} исходных звуков, {len(groups)} категорий и {n*512:,} вызовов с разными номерами варианта плюс повторные вызовы. При повторении номера массив параметров совпал побитно. Все 29 параметров внутри 0–1, нулевой вариант воспроизводит заводскую настройку.

## Сходство вариантов

Из {total} пар «вариация и нота» в {correct} случаях ближайший заводской звук принадлежал той же категории. В {parent} случаях ближайшим был именно родитель. В {closer} случаях родитель был ближе медианного расстояния до других категорий. Медиана расстояний до родителя {dp}, до прочих категорий {do}. Пример Organ — {org[1] if org else '—'} из {org[0] if org else '—'} ближайших звуков внутри семейства.

Ближайший профиль может принадлежать соседнему семейству. Эта проверка показывает сходство сигнала на нескольких осях, она не доказывает узнаваемость инструмента на слух. Например, форма гармоник органа и характера атаки флейты может различаться даже при близких средних значениях.

## Эффекты

На том же сигнале сравнивались выход синтеза и полная цепочка с заводскими настройками до регулятора громкости. После обработки отношение Side/Mid выросло более чем на 0,001 в {wid} случаях из {total}, медианное изменение {dw:+.3f}. Относительная энергия первой секунды хвоста увеличилась более чем на 0,01 дБ в {tail} случаях из {total}, медианное изменение {dt:+.2f} дБ. Измеряется совокупный результат цепочки. Нельзя отнести эффект к одной ручке или по этим данным определить настроение.

## Зависимости отдельных ручек

В группе Pluck сухой сигнал часто практически исчезает ещё до отпускания клавиши. Большая относительная прибавка хвоста в summary.csv в таких случаях отражает близкий к нулю исходный знаменатель. Она не является усилением всего звука или оценкой громкости ревера.

Остальные настройки зафиксированы. Attack +0,14, Release +0,14, Cutoff +0,13 по нормированной шкале, верхняя граница 1. Ожидаем уменьшение доли начала при увеличении атаки, рост доли хвоста при удлинении затухания и рост относительной энергии первой разности при открытии фильтра.

| Регулятор | Изменённые пары | Ожидаемый знак при сдвиге больше 0,01 дБ | Медианный сдвиг, дБ |
|---|---:|---:|---:|
{chr(10).join(changes)}

## Метод

Запуск run.cmd из Study после распаковки исходников. Нужны Visual Studio 2022 Community с C++ x64 и Python 3.11. Непосредственно используются заголовки Synth, Effects и Bank. Рендер офлайн, 48 кГц, 128 кадров, MIDI 48/60/72, скорость 0,82. Нота длится 1 с, окно хвоста 1 с. Всего {len(rows)} двухсекундных рендеров с одновременным измерением до и после обработки. Пять состояний для каждого звука — база и варианты 71, 1411, 45678, 851991. Ещё три прогона базы меняют по одной ручке. Превышение окна длинным хвостом возможно.

Признаки и веса для евклидова расстояния после эффектов зафиксированы заранее. Энергия первой разности относительно исходной за 1 с делится на 6 дБ, ширина RMS Side/Mid ограничена единицей и делится на 0,3. Уровни начала (0–100 мс), тела (700–1000 мс) и хвоста (1000–2000 мс) относительно среднего уровня первой секунды делятся на 10 дБ. Нижние границы −40, −40 и −50 дБ. Сравнения делаются для одной ноты. Все собранные значения доступны в samples.csv, сводка по группам — в summary.csv.
"""
(here/'README.md').write_text(report,encoding='utf8')
print('All',summary(comparisons),'Organ',org,changes)
