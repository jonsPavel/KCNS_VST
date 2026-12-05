"""Offline paired sensitivity screen. Python 3.11 + NumPy. Does not write into Chaos."""
from pathlib import Path
import csv, hashlib, subprocess as sp, sys
import numpy as np
here=Path(__file__).resolve().parent
exe=here.parents[2]/'Chaos/Demo/work/render.exe'
modes=['Sub','Modal','Lattice','Abs-Sub','Abs-Modal','Abs-Lattice']
knobs=['Time','Tone','Motion','Space']
axes=['end_ms','cent_oct','flux','side_mid','early_oct']
N=76800
base=np.array([.9,.5,.5,.5])
step=np.array([.6,.35,.35,.35])
grid=np.vstack([base,base-np.diag(step),base+np.diag(step)]).round(4)
seeds=[298943,706512,412059,953072,11771,651293,455697,822721]
def render(m,h,n,seed):
    req=''.join(f'{N} {seed} {min(m,3)} {max(0,m-3)} {h} '+ ' '.join(map(str,row))+f' 2 0 {n} 104 43200 {n} 0\n' for row in grid)
    y=np.frombuffer(sp.check_output([exe],input=req.encode()),'<f4').reshape(9,N,2)
    assert np.isfinite(y).all()
    mid=(y[:,:,0]+y[:,:,1])*.5
    side=(y[:,:,0]-y[:,:,1])*.5
    width=np.sqrt((side**2).sum(1)/(mid**2).sum(1))
    power=(y**2).reshape(9,-1,480*2).mean(2)
    live=power>power.max(1)[:,None]*1e-4
    assert not live[:,-1].any() and live.any(1).all()
    end=10*(live.shape[1]-live[:,::-1].argmax(1))
    spec=np.abs(np.fft.rfft(mid.reshape(9,-1,1024)*np.hanning(1024),axis=2))
    mass=spec.sum(2)
    cent=(spec*np.fft.rfftfreq(1024,1/48000)).sum((1,2))/mass.sum(1)
    norm=spec/np.maximum(mass[:,:,None],1e-15)
    valid=mass>mass.max(1)[:,None]*.05
    pairs=valid[:,1:] & valid[:,:-1]
    flux=(np.linalg.norm(np.diff(norm,axis=1),axis=2)*pairs).sum(1)/pairs.sum(1)
    early=(spec[:,:10]*np.fft.rfftfreq(1024,1/48000)).sum((1,2))/mass[:,:10].sum(1)
    out=np.column_stack((end,np.log2(cent),flux,width,np.log2(early)))
    assert np.isfinite(out).all()
    return out
raw=here/'paired.csv'
if '--summarize' not in sys.argv:
    with raw.open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow(['engine','shape','note','seed','knob']+[k+'_'+a for k in ['low','mid','high'] for a in axes])
        for m,mode in enumerate(modes):
            for h,shape in enumerate(['shot','hold']):
                for n in [48,60,72]:
                    for seed in seeds:
                        r=render(m,h,n,seed)
                        for i,name in enumerate(knobs): w.writerow([mode,shape,n,seed,name,*r[i+1],*r[0],*r[i+5]])
            print(mode,flush=True)
    (here/'renderer.sha256').write_text(hashlib.sha256(exe.read_bytes()).hexdigest()+'  render.exe\n')
with raw.open() as f: data=list(csv.reader(f))[1:]
x=np.array([row[5:] for row in data],float).reshape(6,2,3,8,4,3,5)
with (here/'sensitivity.csv').open('w',newline='') as f:
    w=csv.writer(f); w.writerow(['engine','shape','axis','winner','median_delta','rises','monotone_up','wins','min_rises_per_note','min_rises_per_seed',*['median_abs_'+k for k in knobs]])
    for m,mode in enumerate(modes):
        for h,shape in enumerate(['shot','hold']):
            z=x[m,h].reshape(24,4,3,5)
            d=z[:,:,2]-z[:,:,0]
            a=np.median(abs(d),axis=0); k=a.argmax(0)
            for j,name in enumerate(axes):
                i=k[j]; pos=(d[:,i,j]>0).reshape(3,8)
                w.writerow([mode,shape,name,knobs[i],np.median(d[:,i,j]),pos.sum(),(np.diff(z[:,i,:,j],axis=1)>0).all(1).sum(),(abs(d[:,:,j]).argmax(1)==i).sum(),pos.sum(1).min(),pos.sum(0).min(),*a[:,j]])
