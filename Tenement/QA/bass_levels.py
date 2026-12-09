"""Compare the 0.7.0 bass example with a gentler amount in the current VST3."""
from pathlib import Path
import numpy as np, soundfile as sf, sys
from scipy.signal import butter,sosfilt
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
x,fs=sf.read(root/'Basement-070.wav')
dry,old,_,_=x.reshape(4,-1)
t=np.arange(fs)/fs
part=[]
for i,n in enumerate([28,28,31,26,24,24,26,23]):
    f=440*2**((n-69)/12)
    p=2*np.pi*(t*f+.45*(1-np.exp(-48*t)))
    env=(1-np.exp(-170*t))*np.exp(-.94*t)*np.clip((.95-t)*16,0,1)
    part.append(.36*env*(np.sin(p)+.105*np.sin(2*p)+.05*np.sin(3*p)))
x=np.hstack(part)
def bass(amount):
    e=daw.RenderEngine(fs,128)
    a=e.make_playback_processor("in",np.array([x,x],np.float32))
    p=e.make_plugin_processor("fx",str(root/'Dist/Tenement.vst3'))
    for i,v in [(0,.6),(2,1),(42,1),(43,6/9),(44,amount),(45,0)]:p.set_parameter(i,v)
    e.load_graph([(a,[]),(p,['in'])]);e.render(8.)
    return e.get_audio()[0].copy()
gentle=bass(.2)
strong=bass(.55)
print('Max absolute difference vs old 55% render',np.max(abs(strong-old)))
assert np.max(abs(strong-old))<.0001
def hp(y):return sosfilt(butter(4,150,'highpass',fs=fs,output='sos'),y)
for a in [dry,gentle,strong]:
    print('Level above cutoff vs original dB',10*np.log10(np.mean(hp(a)**2)/np.mean(hp(dry)**2)))
sf.write(root/'Basement-Levels.wav',np.hstack([dry,gentle,strong]),fs,subtype='PCM_24')
