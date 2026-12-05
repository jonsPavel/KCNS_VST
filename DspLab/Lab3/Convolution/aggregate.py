"""Pool complete raw series under runs/. Preserve existing aggregate by using a new file."""
from pathlib import Path
import os, csv, statistics
os.chdir(Path(__file__).resolve().parent)
def read(path):return list(csv.DictReader(path.read_text().splitlines()))
sources=sorted(path.parent for path in Path('runs').glob('*/summary.csv'))
assert sources
def key(row):return (row['frames'],row['taps'],row['algorithm'])
series=[read(d/'raw.csv') for d in sources]
assert all(len(rows)==126 for rows in series)
data=read(sources[0]/'summary.csv')
for d in sources:
    check=read(d/'summary.csv')
    assert len(check)==len(data)==42
    for i,row in enumerate(check):
        for col in ('frames','taps','algorithm','buffer_bytes'):
            assert row[col]==data[i][col]
for i,row in enumerate(data):
    group=[r for rows in series for r in rows if key(r)==key(row)]
    assert len(group)==3*len(sources)
    for col in ('p50_us','p99_us','batch_us','max_us'):
        row[col]=(max if col=='max_us' else statistics.median)(float(r[col]) for r in group)
    for col in ('relative_l2','max_abs'):
        row[col]=max(float(read(d/'summary.csv')[i][col]) for d in sources)
    row['blocks']=sum(int(r['count']) for r in group)
dest=Path('summary.csv')
if dest.exists():dest=Path('summary_'+sources[-1].name+'.csv')
with dest.open('x',newline='') as f:
    writer=csv.DictWriter(f,fieldnames=data[0]);writer.writeheader();writer.writerows(data)
print(dest, len(data),sum(row['blocks'] for row in data))
