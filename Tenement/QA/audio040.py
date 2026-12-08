"""48 kHz, stereo. Independent fixed-coefficient check of gated loudness."""
from pathlib import Path
import numpy as np
import soundfile as sf
from scipy.signal import lfilter, resample_poly
root=Path(__file__).resolve().parent
x=np.fromfile(root/'compare.f32',dtype='<f4').reshape(4,480000,2).astype(float)
assert np.isfinite(x).all()
def loud(a):
    y=lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],
              [1,-1.69065929318241,.73248077421585],a,axis=0)
    y=lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],y,axis=0)
    e=(y*y).sum(axis=1).reshape(-1,4800).mean(axis=1)
    blocks=np.convolve(e,np.ones(4)/4,'valid')
    blocks=blocks[blocks>10**((-70+.691)/10)]
    return -.691+10*np.log10(np.mean(blocks[blocks>blocks.mean()*.1]))
def peak(a):
    return 20*np.log10(np.abs(resample_poly(a,8,1,axis=0,window=('kaiser',10))).max())
x=np.stack([x[0],np.fromfile(root/'blade.f32',dtype='<f4').reshape(480000,2)])
assert np.max(np.abs(x[0]-x[1]))>.01
for row in x:
    row*=10**((-18-loud(row))/20)
maxPeak=max(map(peak,x))
x*=10**(min(0,-1.5-maxPeak)/20)
path=root.parent/'Blade-040.wav'
sf.write(path,np.vstack(x),48000,subtype='PCM_24')
a,fs=sf.read(path)
assert fs==48000
levels=[]
for i,row in enumerate(a.reshape(x.shape)):
    levels.append(loud(row))
    tp=peak(row)
    print(i,'gated LUFS',levels[-1],'peak 8x dBTP',tp)
    assert tp<-1.4
assert np.ptp(levels)<.01
print('PASS matched scenes')
print('RMS difference',np.sqrt(np.mean((x[1]-x[0])**2)))


