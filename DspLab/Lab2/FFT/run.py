from pathlib import Path
import subprocess, statistics, datetime, csv, math, os, sys, json, hashlib, platform
os.chdir(Path(__file__).resolve().parent)
classic='--classic' in sys.argv
exe=Path('build/fft_classic.exe' if classic else 'build/fft_lab.exe')
if '--build' in sys.argv:
    subprocess.run(['cmd','/c','build.cmd']+(['classic'] if classic else []),check=True)
out=Path('runs')/(datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')+('_classic' if classic else ''))
out.mkdir(parents=True)
print(out,flush=True)
with (out/'raw.csv').open('wb') as f,(out/'check.log').open('wb') as g:
    subprocess.run([exe],stdout=f,stderr=g,check=True)
rows=list(csv.DictReader((out/'raw.csv').open()))
keys={(int(x['n']),x['library'],int(x['pass'])) for x in rows}
assert len(rows)==80 and keys=={(n,m,p) for n in (960,1024,2048,4096) for m in ('RealFFT','RustFFT_full','FFTW','KFR_classic' if classic else 'KFR') for p in range(1,6)}
for r in rows:
    assert all(math.isfinite(float(v)) for k,v in r.items() if k!='library')
    assert float(r['relative_l2'])<1e-5 and int(r['observations'])==6000
    assert 0 < float(r['p50_us'])<=float(r['p95_us'])<=float(r['p99_us'])<=float(r['max_us'])
with (out/'summary.csv').open('w',newline='') as f:
    w=csv.writer(f)
    fields=['p50_us','p95_us','p99_us','max_us','relative_l2','max_abs']
    w.writerow(['n','library',*fields])
    for n,m in sorted({(n,m) for n,m,p in keys}):
        group=[x for x in rows if int(x['n'])==n and x['library']==m]
        w.writerow([n,m,*[(statistics.median if field.startswith('p') else max)(float(x[field]) for x in group) for field in fields]])
print((out/'summary.csv').read_text())
files=['Cargo.lock','bench.cpp','rust.rs','CMakeLists.txt','prepare.py','run.py','build.cmd',str(exe),'build/libfftw3f-3.dll']
(out/'metadata.json').write_text(json.dumps(dict(system=platform.platform(),processor=platform.processor(),
    rust=subprocess.check_output(['rustc','-V'],text=True).strip(),sha256={x:hashlib.sha256(Path(x).read_bytes()).hexdigest() for x in files}),indent=2))
