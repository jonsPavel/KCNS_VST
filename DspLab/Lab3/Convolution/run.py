import csv,datetime as dt,hashlib,os,statistics as st,subprocess as sp
from pathlib import Path
import numpy as np
from scipy.signal import fftconvolve
os.chdir(Path(__file__).resolve().parent)
dest=Path('runs')/dt.datetime.now(dt.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
dest.mkdir(parents=True)
print(dest,flush=True)
sp.run(['cmd','/c','build.cmd'],check=True)
with (dest/'raw.csv').open('wb') as f,(dest/'info.txt').open('wb') as err:
    sp.run([str(Path('build/bench.exe').resolve())],cwd='build',stdout=f,stderr=err,check=True)
with (dest/'info.txt').open('a') as f:
    for p in ['bench.cpp','build/libfftw3f-3.dll']:
        print(p,hashlib.sha256(Path(p).read_bytes()).hexdigest(),file=f)
raw=list(csv.DictReader((dest/'raw.csv').read_text().splitlines()))
assert len(raw)==126
def read(name):return np.fromfile('build/'+name+'.f32',np.float32).astype(np.float64)
x=read('input')
summary=[]
for k in (64,80,96,112,128,256,512,1024,2048,4096,65536):
    ref=fftconvolve(x[:65536],read(f'h{k}'))
    ref=np.pad(ref,(0,len(x)-len(ref)))
    for b in (64,128):
        for a in ('fir','fft'):
            if k==65536 and a=='fir':continue
            sub=[r for r in raw if r['algorithm']==a and int(r['frames'])==b and int(r['taps'])==k]
            assert len(sub)==3 and len(set(r['checksum'] for r in sub))==1
            y=read(f'{a}_{b}_{k}')
            diff=y-ref
            l2=np.sqrt(np.sum(diff**2)/np.sum(ref**2))
            peak=np.max(np.abs(diff))
            assert l2<1e-5 and peak<2e-5,(b,k,a,l2,peak)
            row=dict(frames=b,taps=k,algorithm=a,buffer_bytes=int(sub[0]['buffer_bytes']),blocks=sum(int(r['count']) for r in sub))
            for key in ('p50_us','p99_us','batch_us','max_us'):
                row[key]=(max if key=='max_us' else st.median)(float(r[key]) for r in sub)
            row.update(relative_l2=float('%.6g'%l2),max_abs=float('%.6g'%peak))
            summary.append(row)
with (dest/'summary.csv').open('w',newline='') as f:
    table=csv.DictWriter(f,fieldnames=summary[0])
    table.writeheader();table.writerows(summary)
print(len(summary),'verified, max relative L2',max(r['relative_l2'] for r in summary))
