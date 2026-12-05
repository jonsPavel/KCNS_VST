import csv,datetime as dt,subprocess as sp,os,statistics as st,hashlib,sys
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
if len(sys.argv)==1:
    sp.run(["cmd","/c","build.cmd"],check=True)
    p=Path("runs")/dt.datetime.now(dt.timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    p.mkdir(parents=True)
    print(p,flush=True)
    with (p/'raw.csv').open('wb') as out,(p/'meta.txt').open('wb') as err:
        err.write((hashlib.sha256(Path('voices.cpp').read_bytes()).hexdigest()+' voices.cpp\n').encode())
        err.flush()
        sp.run(["build/voices.exe"],stdout=out,stderr=err,check=True)
else:
    p=Path(sys.argv[1])
with (p/'raw.csv').open() as f:r=list(csv.DictReader(f))
assert len(r)==168
keys=sorted({(int(x["frames"]),int(x["voices"])) for x in r})
assert len(keys)==28
with (p/'summary.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow('frames,voices,scalar_p50_us,avx2_p50_us,scalar_p99_us,avx2_p99_us,p50_speedup,scalar_max_us,avx2_max_us,late48,max_abs,relative_rms'.split(','))
    for n,v in keys:
        g=[x for x in r if int(x['frames'])==n and int(x['voices'])==v]
        assert len({(x['pass'],x['mode']) for x in g})==6
        order=['scalar','avx2']
        med=[st.median(float(x[k]) for x in g if x['mode']==m) for k in ['p50_us','p99_us'] for m in order]
        worst=[max(float(x['max_us']) for x in g if x['mode']==m) for m in order]
        err=[max(float(x[k]) for x in g) for k in ['max_abs','relative_rms']]
        assert max(err)<1e-6
        w.writerow([n,v,*med,round(med[0]/med[1],3),*worst,sum(int(x['late48']) for x in g),*err])
print((p/'summary.csv').read_text())
