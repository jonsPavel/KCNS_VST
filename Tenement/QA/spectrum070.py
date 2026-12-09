from pathlib import Path
import numpy as np, soundfile as sf
x,fs=sf.read(Path(__file__).resolve().parents[1]/"Basement-070.wav")
a,b,c,d=x.reshape(4,8,fs)
def db(x):return 20*np.log10(np.maximum(x,1e-10))
for i,n in enumerate([28,28,31,26,24,24,26,23]):
    f=440*2**((n-69)/12)
    sl=slice(int(fs*.25),int(fs*.85))
    t=np.arange(fs)[sl]/fs
    w=np.hanning(len(t))
    h=np.exp(-2j*np.pi*f*np.arange(1,7)[:,None]*t)*w*2/w.sum()
    amps=db(abs(np.array([q[i,sl] for q in (a,b,c,d)])@h.T))
    diff=db(np.sqrt(np.mean((b[i]-a[i]).reshape(100,-1)**2,axis=1)))
    print(round(f,2),'dominant H',amps.argmax(1)+1,'first 10ms bin > -50dBFS (ms)',10*np.argmax(diff>-50))
    if not i: print('H1..6 dBFS peak',amps.round(1),'diff RMS dBFS',diff[:22].round(1))
