"""Run after Checks.exe. Fixed gain across three passes, identical voice."""
from pathlib import Path
import numpy as np, soundfile as sf
from scipy.signal import resample_poly
root=Path(__file__).resolve().parent
fs=48000
y=np.fromfile(root/'courtyard.f32','<f4').reshape(3,10*fs,2).astype(float)
x=np.fromfile(root/'voice.f32','<f4')
x=np.pad(x,(0,10*fs-len(x)))
def power(z):return (z**2).reshape(-1,480,2).mean(axis=(1,2))
a,b=[power(z-y[0]) for z in y[1:]]
speech=(x*x).reshape(-1,480).mean(axis=1)>.025**2
assert speech.any() and np.all(b<=a*1.0001+1e-10)
loss=10*np.log10(b[speech].sum()/a[speech].sum())
print("Room only, voice active RMS > -32 dBFS, change dB",loss)
assert loss<-1
mix=y+.48*x[None,:,None]
mix[:,-1200:,:]*=np.linspace(1,0,1200)[None,:,None]
mix=mix.reshape(-1,2)
peak=np.max(np.abs(resample_poly(mix,4,1,axis=0)))
sf.write(root.parent/'Courtyard-080.wav',mix*(.84/peak),fs,subtype='PCM_24')
print('PASS 30 s, dry / room / room + external guard. Shared gain dB',20*np.log10(.84/peak))
