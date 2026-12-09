"""Run after Checks.exe. A/B uses one common gain. Delta is separate."""
from pathlib import Path
import numpy as np, soundfile as sf
from scipy.signal import resample_poly
root=Path(__file__).resolve().parent
fs=48000
x=np.fromfile(root/'sections_speech.f32',dtype='<f4').reshape(2,10*fs,2,2).astype(float)
assert np.isfinite(x).all() and np.array_equal(x[0,:,:,0],x[1,:,:,0])
a,b=x.sum(axis=-1)
delta=a-b
assert np.array_equal(a[:2*fs],b[:2*fs])
assert np.array_equal(a[9*fs:],b[9*fs:])
ix=np.flatnonzero(np.max(np.abs(delta),axis=1)>1.e-7)
print('First and last differences above 1e-7 in seconds',ix[0]/fs,ix[-1]/fs)
print('Peak delta from 8 seconds onward',np.max(np.abs(delta[8*fs:])))
def peak(y):return np.max(np.abs(resample_poly(y,4,1,axis=0)))
def rms(y):return np.sqrt(np.mean(y*y))
g=.80/max(peak(a),peak(b))
pair=np.concatenate((a,b))*g
assert peak(pair)<.9 and rms(delta)>0
boost=min(10**(24/20),.44/peak(delta*g))
print("Common gain dB",20*np.log10(g),"change in sum RMS dB",20*np.log10(rms(b)/rms(a)))
print("Delta gain vs pair dB",20*np.log10(boost),"delta vs A dB",20*np.log10(rms(delta)/rms(a)))
sf.write(root.parent/'Sections-0110.wav',pair,fs,subtype='PCM_24')
sf.write(root.parent/'Sections-Delta-0110.wav',delta*g*boost,fs,subtype='PCM_24')
print("PASS identical lead samples, A/B 10 + 10 s, delta 10 s")
