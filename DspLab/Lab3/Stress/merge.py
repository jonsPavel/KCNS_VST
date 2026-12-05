"""Merge complete series by binary SHA. Original run folders never change."""
import csv,statistics as st,os,sys
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
folders=[Path('runs')/s for s in sys.argv[1:]] or sorted(Path('runs').glob('*'))
assert folders
sets={}
for folder in folders:
    with (folder/'summary.csv').open() as f:rows=list(csv.DictReader(f))
    assert len(rows)==99
    assert len({(r['rate'],r['test'],r['backend']) for r in rows})==99
    for r in rows:
        sets.setdefault((r['rate'],r['test'],r['backend']),[]).append(r)
assert len(set((p/'plugin.sha256').read_text() for p in folders))==1
assert len(sets)==99
keys=['rate','test','backend','reps','measured_blocks','p50_us','p99_us','p999_us','p999_min','p999_max','max_us','late','same_as_ref','checked_modes','first_last_different','zero_calls','invalid_l','invalid_r','invalid_post_reset','peak_index','last_ge_minus120','last_nonzero','declared_tail','max_after_tail']
with open('summary.csv','w',newline='') as f:
 w=csv.DictWriter(f,fieldnames=keys)
 w.writeheader()
 for key,group in sorted(sets.items()):
    assert len(group)==len(folders)
    first=group[0]
    row={k:first[k] for k in keys if k in first}
    row['reps']=len(group)
    if first['measured_blocks']:
        for field in ('p50_us','p99_us','p999_us'):
            row[field]=st.median(float(g[field]) for g in group)
        for field in ['measured_blocks','late']:row[field]=sum(int(g[field]) for g in group)
        row['max_us']=max(float(g['max_us']) for g in group)
        row['p999_min']=min(float(g['p999_us']) for g in group)
        row['p999_max']=max(float(g['p999_us']) for g in group)
    else:assert all(g==first for g in group)
    w.writerow(row)
print('Validated',len(folders),'runs')
