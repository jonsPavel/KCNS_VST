"""Run after Checks.exe. A/B uses one common gain. Delta is separate."""
from pathlib import Path
import numpy as np, soundfile as sf
from scipy.signal import resample_poly
root=Path(__file__).resolve().parent
fs=48000
x=np.fromfile(root/'review_speech.f32',dtype='<f4').reshape(2,10*fs,2,2).astype(float)
assert np.isfinite(x).all() and np.array_equal(x[0,:,:,0],x[1,:,:,0])
a,b=x.sum(axis=-1)
delta=a-b
def peak(y):return np.max(np.abs(resample_poly(y,4,1,axis=0)))
def rms(y):return np.sqrt(np.mean(y*y))
g=.80/max(peak(a),peak(b))
pair=np.concatenate((a,b))*g
assert peak(pair)<.9 and rms(delta)>0
boost=min(10**(24/20),.44/peak(delta*g))
print("Common gain dB",20*np.log10(g),"change in sum RMS dB",20*np.log10(rms(b)/rms(a)))
print("Delta gain vs pair dB",20*np.log10(boost),"delta vs A dB",20*np.log10(rms(delta)/rms(a)))
sf.write(root.parent/'Review-0100.wav',pair,fs,subtype='PCM_24')
sf.write(root.parent/'Review-Delta-0100.wav',delta*g*boost,fs,subtype='PCM_24')
print("PASS identical lead samples, A/B 10 + 10 s, delta 10 s")
