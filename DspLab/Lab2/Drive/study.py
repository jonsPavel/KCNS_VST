"""Windows x64, Python 3.11 + NumPy + SciPy. Output is immutable per UTC run."""
import csv, json, subprocess, datetime, os, sys, statistics, shutil
from pathlib import Path
import numpy as np
import scipy
from scipy.signal import firwin, upfirdn

os.chdir(Path(__file__).resolve().parent)
run = Path('runs') / datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
run.mkdir(parents=True)
if '--collect' not in sys.argv:
    with (run/'compile.log').open('wb') as log:
        subprocess.run(['cmd', '/c', 'build.cmd'], check=True, stdout=log, stderr=subprocess.STDOUT)
    with open('build/timing.csv','wb') as out:
        subprocess.run([str(Path('build/drive.exe').resolve())],
                       cwd='build', stdout=out, check=True)
shutil.copy('build/timing.csv',run/'timing.csv')
rows=list(csv.DictReader((run/'timing.csv').read_text().splitlines()))
assert len(rows)==36
N=16384
bins=[769,3121,5443]
factors=[1,2,4,8]
models=['linear','tanh','rational','cubicRC']
y=np.fromfile('build/render.f32',dtype='<f4').reshape(4,4,3,-1,2,128).transpose(0,1,2,4,3,5).reshape(4,4,3,2,N)
assert np.isfinite(y).all()
h=firwin(65,.5,window=('kaiser',8.),scale=False)
h[::2]=0; h[32]=.5; h[1::2]*=.5/h[1::2].sum()
def cascade(x,depth,model):
    for _ in range(depth):x=upfirdn(2*h,x,up=2)
    if model==1:x=np.tanh(3.5*x)
    elif model==2:
        v=np.clip(3.5*x,-3,3); x=v*(27+v*v)/(27+9*v*v)
    elif model==3:
        a=np.pi*6000/(48000*2**depth)
        z=0.
        for i,s in enumerate(x):
            b=z+a*3.5*s
            # Double-precision real root of (1+a)v + a*v^3 = b
            p=(1+a)/a
            v=2*np.sqrt(p/3)*np.sinh(np.arcsinh((3*b/(2*a*p))*np.sqrt(3/p))/3)
            z=2*v-z
            x[i]=v
    for _ in range(depth):x=upfirdn(h,x,down=2)
    return x
def table(name,items):
    with (run/name).open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=items[0]);w.writeheader();w.writerows(items)
quality=[];summary=[];stats=[]
for depth,k in enumerate(factors):
    ref=cascade(np.r_[1.,np.zeros(255)],depth,0)
    ir=y[0,depth,0,1]
    delay=int(np.abs(ir).argmax())
    error=np.max(np.abs(ir[:len(ref)]-ref))
    assert delay==[0,32,48,56][depth] and error<2e-6
    for m,model in enumerate(models):
        for j,bin_id in enumerate(bins):
            signal=y[m,depth,j,0].astype(np.float64)
            # Coherent FFT. Remove all legal harmonics through Nyquist, keep folded spurs and noise.
            spectrum=np.abs(np.fft.rfft(signal))*2/N
            fund=spectrum[bin_id]
            spectrum[0]=0; spectrum[-1]/=np.sqrt(2)
            thd=np.linalg.norm(spectrum[2*bin_id::bin_id])/fund
            spectrum[bin_id::bin_id]=0
            residual=20*np.log10(max(1e-15,np.linalg.norm(spectrum)/fund))
            quality.append(dict(model=model,factor=k,tone_hz=48000*bin_id/N,
                      fundamental_dbfs=round(20*np.log10(fund),4),inband_thd_pct=round(100*thd,6),
                      nonharmonic_dbc=round(residual,3)))
        # 2,253 Hz test, last 512 samples including a preceding 512-sample warmup.
        inp=(.8*np.sin(2*np.pi*bins[0]*np.arange(1024)/N)).astype('f').astype('d')
        refout=cascade(inp,depth,m)
        err=float(np.max(np.abs(refout[512:1024]-y[m,depth,0,0,512:1024])))
        stats.append(dict(model=model,factor=k,linear_ir_abs_error=error,probe_max_abs_error=err))
        assert err<5e-5, (model,k,err)
        if m==0:continue
        subset=[r for r in rows if int(r['factor'])==k and int(r['model'])==m]
        assert len(subset)==3 and len({r['checksum'] for r in subset})==1
        p50,p99=(statistics.median(float(r[t]) for r in subset) for t in ['p50_us','p99_us'])
        summary.append(dict(model=model,factor=k,filter_delay_samples=delay,filter_delay_ms=round(delay/48,4),
                        p50_us=p50,p99_us=p99,max_us=max(float(r['max_us']) for r in subset),
                        p99_budget48_pct=round(p99*4.8/128,4),late48=sum(int(r['late48']) for r in subset),
                        instance_bytes=int(subset[0]['instance_bytes']),
                        residual_9144hz_dbc=quality[-2]['nonharmonic_dbc'],
                        residual_15946hz_dbc=quality[-1]['nonharmonic_dbc']))
table('quality.csv',quality);table('validation.csv',stats);table('summary.csv',summary)
(run/'meta.json').write_text(json.dumps(dict(numpy=np.__version__,scipy=scipy.__version__,rate=48000,
    channels=2,frames=128,passes=3,blocks_per_pass=3000,warmup=256),indent=2))
print(run);print((run/'summary.csv').read_text())

