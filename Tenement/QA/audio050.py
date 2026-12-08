from pathlib import Path
import sys
import numpy as np, soundfile as sf
from scipy.signal import lfilter, resample_poly, butter, sosfilt
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root.parents[1]/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
def loud(a):
    y=lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],
              [1,-1.69065929318241,.73248077421585],a,axis=0)
    y=lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],y,axis=0)
    e=(y*y).sum(axis=1).reshape(-1,4800).mean(axis=1)
    blocks=np.convolve(e,np.ones(4)/4,'valid')
    blocks=blocks[blocks>10**((-70+.691)/10)]
    return -.691+10*np.log10(np.mean(blocks[blocks>blocks.mean()*.1]))
x=np.fromfile(root/'voice.f32',dtype='<f4')
assert len(x)<480000
x=np.pad(x,(0,480000-len(x)))
def render(on,bs):
    e=daw.RenderEngine(48000,bs)
    a=e.make_playback_processor('voice',np.stack([x,x]))
    p=e.make_plugin_processor('fx',str(root.parent/'Dist/Tenement.vst3'))
    for i,v in [(0,.1),(2,1),(32,on),(33,26.4/54),(34,7/12),(35,1)]:p.set_parameter(i,v)
    e.load_graph([(a,[]),(p,['voice'])])
    e.render(10.)
    y=e.get_audio().T.astype(float)
    assert np.isfinite(y).all() and p.get_latency_samples()==0
    return y
a=render(0,128)
b=render(1,128)
assert np.max(abs(b-render(1,511)))<1.e-5
d=a-b
print('Delta peak',np.max(abs(d)))
assert np.max(abs(d))>.03
def rms(x):return np.sqrt(np.mean(x*x))
for lo,hi in [(100,1600),(4200,9300)]:
    f=butter(5,[lo,hi],fs=48000,btype='bandpass',output='sos')
    print('Band',lo,hi,'dB change',20*np.log10(rms(sosfilt(f,b,axis=0))/rms(sosfilt(f,a,axis=0))))
a*=10**((-20-loud(a))/20)
b*=10**((-20-loud(b))/20)
mix=np.vstack([a,b,d])
peak=np.max(abs(resample_poly(mix,4,1,axis=0)))
if peak>.86:mix*=.86/peak
path=root.parent/'Whisper-050.wav'
sf.write(path,mix,48000,subtype='PCM_24')
out,fs=sf.read(path)
levels=[loud(v) for v in np.split(out,3)]
print('LUFS',levels)
assert abs(levels[0]-levels[1])<.01
print('PASS TTS A/B + raw difference, 128/511')