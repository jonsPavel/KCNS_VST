import numpy as np, wave,csv
from pathlib import Path
a=np.fromfile('build/audio.raw','<f4').reshape(48,3,1125,2,128).transpose(0,1,2,4,3).reshape(48,3,-1,2)
assert np.isfinite(a).all() and abs(a).max()<.981
m=a.mean(3)
rms=np.sqrt(np.mean(m**2,axis=2))
assert rms.min()>.0001
sp=np.abs(np.fft.rfft(m[:,:,:96000].reshape(48,3,12,8000)*np.hanning(8000),axis=3)).mean(2)
cent=(sp@np.arange(4001))*6/sp.sum(2)
spec=sp/np.linalg.norm(sp,axis=2,keepdims=True)
dist=np.linalg.norm(spec-spec[:,1:2],axis=2)
assert dist[:,[0,2]].min()>.00001
with open('Tests/audio.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow(['patch','mode','mono_rms_db','centroid_hz','spectrum_distance_from_then','peak'])
 for i in range(48):
  for j,s in enumerate(['Now','Then','Then23456']):w.writerow([i,s,20*np.log10(rms[i,j]),cent[i,j],dist[i,j],abs(a[i,j]).max()])
print('RMS range dB',20*np.log10([rms.min(),rms.max()]),'peak',abs(a).max(),'median spectral distance NOW/THEN + variant/THEN',np.median(dist,axis=0))
for name,ids in [('Landing',[(i,1) for i in [5,8,13,21,26,33,39,42]]),('Switch',[(i,j) for i in [5,13,26,42] for j in [0,1]])]:
 with wave.open('Demo/'+name+'.wav','wb') as out:
  out.setparams((2,2,48000,0,'NONE',''))
  for i,j in ids:
   b=a[i,j].copy();b[-14400:]*=np.linspace(1,0,14400)[:,None];b*=min(.65/abs(b).max(),.1/rms[i,j]);out.writeframes((b*32767).astype('<i2').tobytes())
