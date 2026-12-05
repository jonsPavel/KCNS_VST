"""Crossed screen of 27 control settings, with disjoint seed and pitch holdout."""
import numpy as np, csv, subprocess as sp, itertools as it
from pathlib import Path
root=Path(__file__).resolve().parent
exe=root.parents[1]/'Chaos/Demo/work/render.exe'
grid=list(it.product([.30,.60,1.2],[.15,.5,.85],[.15,.5,.85]))
rows=[]
for seed,n in [(s,n) for s in [298943,706512,412059,953072,11771,651293] for n in [48,60]]+[(s,72) for s in [455697,822721]]:
    req=''.join(f'67200 {seed} 0 3 0 {t} {b} .5 {w} 1 0 {n} 104\n' for t,b,w in grid)
    y=np.frombuffer(sp.check_output([exe],input=req.encode()),'<f4').reshape(27,-1,2).astype(float)
    mid=y.mean(2); side=(y[:,:,0]-y[:,:,1])/2
    width=np.linalg.norm(side,axis=1)/np.linalg.norm(mid,axis=1)
    p=(y**2).reshape(27,-1,960).mean(2); mask=p>p.max(1)[:,None]*1e-4
    assert not mask[:,-1].any()
    end=(mask.shape[1]-mask[:,::-1].argmax(1))*10
    spec=abs(np.fft.rfft(mid[:,:66560].reshape(27,-1,1024)*np.hanning(1024),axis=2)).sum(1)
    cent=(spec*np.fft.rfftfreq(1024,1/48000)).sum(1)/spec.sum(1)
    for a,t,b,w in zip(grid,end,cent,width):rows.append([seed,n,*a,t,b,w])
with (root/'tree.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow('seed note Time Tone Space end_ms centroid_Hz side_mid'.split());w.writerows(rows)
x=np.array(rows).reshape(-1,3,3,3,8)
out=[]
for tag,group in [('train',x[:-2]),('holdout',x[-2:])]:
    z=group[...,5:].copy();z[...,:2]=np.log2(z[...,:2])
    z-=z.mean((1,2,3),keepdims=True)
    if tag=='train':scale=z.std((0,1,2,3))
    z/=scale
    if tag=='train': reference=z.mean(0,keepdims=True)
    def loss(axes):
        return np.mean((z-reference.mean(tuple(i for i in [1,2,3] if i not in axes),keepdims=True))**2)
    path=[] if tag=='train' else chosen[:]
    if tag=='train':
        for _ in range(3):path.append(min((i for i in [1,2,3] if i not in path),key=lambda i:loss(path+[i])))
        chosen=path[:]
    out.append([tag, ['','Time','Tone','Space'][path[0]],['','Time','Tone','Space'][path[1]],['','Time','Tone','Space'][path[2]],*[round(loss(path[:k])/loss([]),4) for k in range(4)]])
    for i in [1,2,3]:
        d=np.diff(group[...,4+i],axis=i)
        print(tag,i,int((d>0).sum()),d.size)
print(out)
with (root/'tree-results.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow('split first second third root L1 L2 L3'.split());w.writerows(out)
