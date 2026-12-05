import numpy as np,csv,wave
from pathlib import Path
x=np.memmap('probe.f32',mode='r',dtype='<f4',shape=(3,48,17,48000))
def unit(a):return a/np.maximum(np.linalg.norm(a,axis=-1,keepdims=True),1e-12)
def feat(a):
 assert np.isfinite(a).all()
 env=unit(np.sqrt((a.reshape(-1,150,320)**2).mean(2)))
 z=abs(np.fft.rfft(a.reshape(-1,48,1000)*np.hanning(1000))).mean(1)
 sp=unit(np.sqrt(np.add.reduceat(z*z,np.unique(np.round(np.geomspace(1,500,80)).astype(int)),axis=1)))
 return np.hstack([env,sp])
def dist(x,y):
 return sum(np.sqrt(np.maximum(0,2-2*(x[...,k]@y[...,k].swapaxes(-2,-1))))*.5 for k in (slice(None,150),slice(150,None)))
a=np.array([feat(z).reshape(48,17,-1) for z in x])
D=np.array([dist(z,z[:,0,:]) for z in a])
parent=np.arange(48)
own=D[:,parent,:,parent].transpose(1,0,2)
other=D.copy()
other[:,parent,:,parent]=np.inf
margin=other.min(-1)-own
# Select two on 43 and 67 only. Prioritise identity in both probes, then diversity.
def pick(offset):
 valid=margin[:2,:,offset:offset+8].min(axis=0)>0
 best=own[:2,:,offset:offset+8].mean(axis=0)+valid*3
 first=best.argmax(-1)+offset
 gap=np.mean([dist(z[:,offset:offset+8],z[parent,first][:,None,:])[...,0] for z in a[:2]],axis=0)
 second=gap+valid*3
 second[parent,first-offset]=-1
 return np.stack([first,second.argmax(-1)+offset],axis=1)
names=[s.split(',')[6].strip('"') for s in Path('Bank.h').read_text('utf8').splitlines() if s.startswith('KC_LANDING(')]
def seed(i):return 23456+((i-1)%8)*9157
with open('results.csv','w',encoding='utf-8-sig',newline='') as f:
 w=csv.writer(f);w.writerow(['method','parent','seed','nearest','distance','pair_distance'])
 for tag,choices in [('baseline',np.tile([1,2],(48,1))),('fixed',np.tile([9,10],(48,1))),('search',pick(1)),('fixed_search',pick(9))]:
  near=D[2,parent[:,None],choices].argmin(-1)
  d=own[2,parent[:,None],choices]
  div=dist(a[2,parent,choices[:,0]],a[2,parent,choices[:,1]]).diagonal()
  print(tag,'family,branch,parent',*[int((near//k==parent[:,None]//k).sum()) for k in (6,2,1)],'median variation-parent, pair',np.median(d),np.median(div))
  for i in parent:
   for j in range(2):w.writerow([tag,names[i],seed(choices[i,j]),names[near[i,j]],d[i,j],div[i]])
 for k in [1,9]:
  near=D[2,:,k:k+8].argmin(-1)
  print('all8',k,(near==parent[:,None]).sum(),np.median(own[2,:,k:k+8]))
with wave.open('Compare.wav','wb') as out:
 out.setparams((1,2,24000,0,'NONE',''))
 for i in [5,10,13,26,42]:
  print(names[i],seed(choices[i,0]),seed(choices[i,1]))
  for j in [0,1,9,*choices[i]]:
   z=x[2,i,j].copy();z[-2400:]*=np.linspace(1,0,2400)
   z*=min(.65/abs(z).max(),.095/np.sqrt(np.mean(z*z)))
   out.writeframes((z*32767).astype('<i2').tobytes())
