import datetime as dt, csv, os, subprocess as sp, statistics as st, hashlib, sys
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
if len(sys.argv)==1:
    sp.run(['cmd','/c','build.cmd'],check=True)
    dest=Path('runs')/dt.datetime.now(dt.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
    dest.mkdir(parents=True)
    print(dest,flush=True)
    with (dest/'raw.csv').open('wb') as out, (dest/'info.txt').open('wb') as err:
        err.write(('bench.cpp SHA-256 '+hashlib.sha256(Path('bench.cpp').read_bytes()).hexdigest()+'\n').encode())
        err.flush()
        sp.run(['build/bench.exe'],stdout=out,stderr=err,check=True)
else:
    dest=Path(sys.argv[1])
with (dest/'raw.csv').open() as f:
    rows=list(csv.DictReader(f))
assert len(rows)==69
groups={}
signals={}
for r in rows:
    key=tuple(int(r[k]) for k in ('frames','tracks','threads','bank_kib'))
    groups.setdefault(key,[]).append(r)
    signals.setdefault(key[:2],set()).add(r['hash'])
assert len(signals)==7 and all(len(x)==1 for x in signals.values())
assert len(groups)==23 and all({int(r['pass']) for r in group}=={1,2,3} for group in groups.values())
print('69 rows. Matching full-output hashes, all 7 workloads.')
with (dest/'summary.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow(['frames','tracks','threads','bank_kib','p50_us','p99_us','max_us','late48','hash'])
    for key,g in sorted(groups.items()):
        p50,p99=[st.median(float(r[m]) for r in g) for m in ['p50_us','p99_us']]
        vals=[*key,p50,p99,max(float(r['max_us']) for r in g),sum(int(r['late48']) for r in g),g[0]['hash']]
        w.writerow(vals)
        print(*vals)
