import json,sys,csv,statistics as st
from pathlib import Path
p=Path(sys.argv[1])
def rows(file):
    with (p/file).open() as f: return list(csv.DictReader(f))
def aggregate(rs,keys,fields):
    result=[]
    for values in dict.fromkeys(tuple(r[k] for k in keys) for r in rs):
        group=[r for r in rs if tuple(r[k] for k in keys)==values]
        assert len(group)==3
        data=dict(zip(keys,values))
        for field in fields:
            vals=[float(r[field]) for r in group]
            data[field]=sum(vals) if field.startswith('late') else max(vals) if field=='max_us' else st.median(vals)
        result.append(data)
    return result
raw=rows('raw.csv')
timings=aggregate(raw,['task','mode','frames','copies'],['p50_us','p95_us','p99_us','max_us','mean_us','state_bytes','late48','late96'])
memory=aggregate(rows('memory.csv'),['task','mode'],['state_bytes','private_delta'])
with (p/'summary.csv').open('w',newline='') as f:
    writer=csv.DictWriter(f,fieldnames=timings[0])
    writer.writeheader()
    writer.writerows(timings)
meta=json.loads((p/'meta.json').read_text())
html=Path('template.html').read_text(encoding='utf-8')
for name,value in [('TIMINGS',timings),('MEMORY',memory),('META',meta)]:
    html=html.replace('@@'+name+'@@',json.dumps(value).replace('</','<\\/'))
(p/'AiVST-DspLab.html').write_text(html,encoding='utf-8')
print('Report ready',p)
