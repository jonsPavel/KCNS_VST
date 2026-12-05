import csv,statistics,datetime,os,shutil,sys,subprocess
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
if '--build' in sys.argv or not Path('build/stft.exe').exists():
    subprocess.run(['cmd','/c','build.cmd'],check=True)
out=Path('runs')/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
out.mkdir(parents=True)
with (out/'raw.csv').open('wb') as f,(out/'info.txt').open('wb') as g:
    subprocess.run(['build/stft.exe'],stdout=f,stderr=g,check=True)
with (out/'raw.csv').open() as f:rows=list(csv.DictReader(f))
assert len(rows)==30
with (out/'summary.csv').open('w',newline='') as f:
    w=csv.writer(f)
    w.writerow('n,hop,library,stft_frames,batch_size,p50_us,p99_batch_us,max_batch_us,relative_l2,max_abs,pair_max_abs,ms_per_audio_second48'.split(','))
    for n in (1024,2048,4096):
        for lib in ('FFTW','RealFFT'):
            g=[r for r in rows if r['library']==lib and int(r['n'])==n]
            assert {int(r['pass']) for r in g}==set(range(1,6))
            assert all(int(r['batch_size'])==64 and int(r['observations'])==300 for r in g)
            med=lambda k:statistics.median(float(r[k]) for r in g)
            mx=lambda k:max(float(r[k]) for r in g)
            assert mx('relative_l2')<1e-5 and mx('pair_max_abs')<1e-5
            w.writerow([n,n//4,lib,96000,64,med('p50_us'),med('p99_batch_us'),mx('max_batch_us'),mx('relative_l2'),mx('max_abs'),mx('pair_max_abs'),round(med('p50_us')*48/(n//4),6)])
if not Path('summary.csv').exists():shutil.copy2(out/'summary.csv','summary.csv')
print(out)
print((out/'summary.csv').read_text())
