import csv
import numpy as np
for name,labels in [('Chaos','duration tone motion space'),('Stars','a b mix oct fine unison detune sub noise fm cut res env attack decay sustain release rate depth scan drive chorus delay time feedback reverb size damp')]:
 names=labels.split()
 x=np.memmap(name+'.raw','<f4','r').reshape(-1,len(names),3,2,48,1024)
 ds=[]
 for p in x:
  assert np.isfinite(p).all()
  mid=p.mean(2)
  side=(p[:,:,0]-p[:,:,1])/2
  def norm(q):return np.sqrt((q*q).sum(axis=(-2,-1),keepdims=True)+1e-15)
  z=np.stack([mid,side],axis=2)
  z=z/np.sqrt((z*z).sum((2,3,4),keepdims=True)+1e-15)
  spec=abs(np.fft.rfft(z*np.hanning(1024),axis=-1))
  spec/=np.sqrt((spec**2).sum((2,3,4),keepdims=True)+1e-15)
  env=np.sqrt((z*z).sum(-1))
  d=.75*np.linalg.norm((spec[:,[1,2,2]]-spec[:,[0,1,0]]).reshape(len(names),3,-1),axis=-1)+.25*np.linalg.norm((env[:,[1,2,2]]-env[:,[0,1,0]]).reshape(len(names),3,-1),axis=-1)
  ds.append(d)
 a=np.transpose(ds,(1,0,2)).reshape(len(names),-1)
 med,q=np.percentile(a,[50,90],axis=1)
 score=(med+q)/2
 with open(name+'.csv','w',newline='') as f:
  w=csv.writer(f);w.writerow(['index','param','median','p90','score'])
  for i in np.argsort(-score):
   print(i,names[i],round(score[i],4),flush=True);w.writerow([i,names[i],med[i],q[i],score[i]])
