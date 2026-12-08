from pathlib import Path
import numpy as np, soundfile as sf
from scipy.signal import resample_poly, butter, sosfilt
root=Path(__file__).resolve().parent
a,fs=sf.read(root/'phrase.wav')
print('TTS',fs,len(a)/fs)
a=resample_poly(a,48000,fs)
a*=.75/np.max(np.abs(a))
a=np.pad(a,(2400,(-len(a)-2400)%4800+9600))
a.astype('<f4').tofile(root/'voice.f32')
for fs in (44100,48000,96000,192000):
    t=np.arange(fs)/fs
    r=np.random.default_rng(1729).normal(size=fs)
    def noise(lo,hi):
        z=sosfilt(butter(4,[lo,hi],fs=fs,btype='bandpass',output='sos'),r)
        return z/np.mean(z*z)**.5
    items=[.08*noise(4200,9200),.005*noise(900,9800),.15*np.sin(2*np.pi*6200*t),
           .13*np.sin(2*np.pi*190*t)+.03*np.sin(2*np.pi*1520*t)+.008*noise(5000,12000),
           .07*noise(4500,8500)+.03*np.sin(2*np.pi*190*t),np.zeros_like(t)]
    np.array(items,dtype='<f4').tofile(root/f'probes{fs}.f32')