from pathlib import Path
import subprocess as sp, numpy as np, csv, os
from scipy.cluster.vq import kmeans2
from scipy.spatial.distance import cdist
import soundfile as sf
os.chdir(Path(__file__).resolve().parent)
rng=np.random.default_rng(5489)
presets=[]; report=[]; sounds=[]
def render(rows):
    req=''.join('72000 '+' '.join(map(str,row))+' 2 0 60 104 52800 60 0\n' for row in rows)
    return np.frombuffer(sp.check_output(['../Demo/work/render.exe'],input=req.encode()),'<f4').reshape(len(rows),-1,2)
def features(y):
    mono=y.mean(1)[:71680].reshape(-1,1024)
    rms=np.sqrt((mono**2).mean(1))
    spec=np.abs(np.fft.rfft(mono*np.hanning(1024),axis=1))
    mass=spec.sum(1)+1e-10
    norm=spec/mass[:,None]
    cent=(spec*np.fft.rfftfreq(1024,1/48000)).sum()/mass.sum()
    live=rms>.08*rms.max()
    flux=np.linalg.norm(np.diff(norm[live],axis=0),axis=1).mean()
    spread=np.std(y[:,0]-y[:,1])/np.std(y)
    return [np.log(cent),np.log1p(np.argmax(rms)),np.log1p(live.sum()),flux,spread,np.mean((norm[live]**2).sum(1))]
for m in range(4):
 for h in range(2):
    rows=[[int(rng.integers(1,1000000)),m,i%3 if m==3 else 3,h,round(float(np.exp(rng.uniform(*np.log([.5,5] if h else [.14,1.45])))),3),*rng.uniform(.07,.94,3).round(3)] for i in range(120)]
    audio=render(rows)
    X=np.array(list(map(features,audio)))
    assert np.isfinite(X).all()
    Z=(X-X.mean(0))/X.std(0); Z[:,0]*=1.65
    runs=[kmeans2(Z,3,iter=40,minit='++',seed=i) for i in range(16)]
    C,L=min((c for c in runs if min(np.bincount(c[1],minlength=3))>=6),key=lambda c:np.sum((Z-c[0][c[1]])**2))
    for rank,k in enumerate(C[:,0].argsort()):
        idx=np.where(L==k)[0]
        d=cdist(Z[idx],C[k:k+1])[:,0]
        order=idx[np.argsort(d)]
        a=order[0]; b=order[len(order)//2]; c=order[int(.83*len(order))]
        for j in idx: report.append([*rows[j],*X[j],rank,[a,b,c].index(j) if j in (a,b,c) else -1])
        for j in (a,b,c): presets.append(rows[j])
        y=audio[a][:64800].copy();y*=.55/np.max(abs(y));y[-2400:]*=np.linspace(1,0,2400)[:,None]
        sounds.append(np.pad(y,((0,7200),(0,0))))
assert len(set(p[0] for p in presets))==72
Path('../Source/Factory.inc').write_text(''.join('{'+','.join(map(str,p[:4]))+','+','.join(f'{v:.3f}f' for v in p[4:])+'},\n' for p in presets))
with open('analysis.csv','w',newline='') as f:
    w=csv.writer(f);w.writerow('seed mode inner hold duration tone motion space log_centroid log_peak_frame log_active_frames flux width concentration family variant'.split());w.writerows(report)
sf.write('Rift.wav',np.concatenate(sounds),48000,subtype='PCM_16')
print(len(report),len(presets),len(sounds))
