from pathlib import Path
import numpy as np, soundfile as sf, csv
x=np.fromfile('build/pairs.raw','<f4').reshape(48,2,1125,2,128).transpose(0,1,2,4,3).reshape(48,2,-1,2)
assert np.isfinite(x).all() and abs(x).max()<.981
m=x.mean(3)
rms=np.sqrt(np.mean(m**2,axis=2))
assert rms.min()>.00001
sp=np.abs(np.fft.rfft(m.reshape(48,2,18,8000)*np.hanning(8000),axis=3)).mean(2)
cent=(sp@np.arange(4001))*6/sp.sum(2)
spec=sp/np.linalg.norm(sp,axis=2,keepdims=True)
dist=np.linalg.norm(spec[:,0]-spec[:,1],axis=1)
assert dist.min()>1.e-5
with open('Tests/Then.csv','w',newline='') as f:
 w=csv.writer(f);w.writerow(['index','rms_now_db','rms_then_db','centroid_now_hz','centroid_then_hz','distance','peak'])
 for i in range(48):w.writerow([i,*list(20*np.log10(rms[i])),*list(cent[i]),dist[i],abs(x[i]).max()])
print('48 pairs median distance',np.median(dist),'highest peak',abs(x).max(),'median centroid',np.median(cent,axis=0))
out=[]
for i in [0,10,28,44]:
 for j in range(2):
  y=x[i,j].copy();y[-9500:]*=np.linspace(1,0,9500)[:,None];y*=min(.65/abs(y).max(),.09/rms[i,j]);out.append(y)
sf.write('Demo/Stars-Switch.wav',np.concatenate(out),48000,subtype='PCM_24')
sf.write('Demo/Stars-Switch.mp3',np.concatenate(out),48000,format='MP3',subtype='MPEG_LAYER_III',compression_level=.15)
