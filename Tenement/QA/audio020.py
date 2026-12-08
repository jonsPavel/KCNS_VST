from pathlib import Path
import numpy as np
import soundfile as sf
base=Path(__file__).resolve().parent
x=np.fromfile(base/'compare.f32',dtype='<f4').reshape(4,480000,2).astype(np.float64)
assert np.isfinite(x).all()
def rms(a):return np.mean(a*a)**.5
for row in x:row/=rms(row[:384000])
x*=.84/np.abs(x).max()
for i,row in enumerate(x):
    print(i,'RMS8',20*np.log10(rms(row[:384000])),'peak',abs(row).max(),'side RMS',rms(row[:,0]-row[:,1])/2)
    if i:assert rms(row-x[i-1])>.001
sf.write(base.parent/'Tenement-020.wav',np.vstack(x),48000,subtype='PCM_24')

