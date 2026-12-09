"""VST3 bass timing probe. Notes separated by 250 ms of true silence.
Four notes at each duration, ordered from shortest to longest."""
from pathlib import Path
import numpy as np, soundfile as sf, sys
from scipy.signal import butter, sosfilt, resample_poly
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
fs=48000
def render(x,hz,amount,block,quick=False):
    e=daw.RenderEngine(hz,block)
    a=e.make_playback_processor("bass",np.stack([x,x]).astype('float32'))
    p=e.make_plugin_processor("fx",str(root/'Dist/Tenement.vst3'))
    for i,v in [(0,.6),(2,1),(42,1),(43,6/9),(44,amount),(45,0),(51,int(quick))]:p.set_parameter(i,v)
    e.load_graph([(a,[]),(p,['bass'])]);e.render(len(x)/hz)
    y=e.get_audio()[0].copy().astype(float)
    assert np.isfinite(y).all() and p.get_latency_samples()==0
    return y
def hp(x):return sosfilt(butter(4,150,'highpass',fs=fs,output='sos'),x)
def rms(x):return np.sqrt(np.mean(x*x))
def delta(a,b):return 20*np.log10(rms(b)/rms(a))
def phrase(ms):
    n=int(fs*ms/1000)
    x=np.zeros(fs*6)
    t=np.arange(n)/fs
    start=[]
    for i,note in enumerate([28,31,26,24]):
        p=2*np.pi*t*440*2**((note-69)/12)
        env=(1-np.exp(-180*t))*np.exp(-.9*t)*np.clip((ms*.001-t)*80,0,1)
        j=fs//4+i*(n+fs//4)
        x[j:j+n]=.24*env*(np.sin(p)+.105*np.sin(2*p)+.05*np.sin(3*p))
        start.append(j)
    return x[:fs*{80:2,160:2,320:3,640:4}[ms]],start
all_parts=[]
for ms in [80,160,320,640]:
    x,starts=phrase(ms)
    dry,wet=[render(x,fs,a,128) for a in [0,.55]]
    assert np.max(abs(wet-render(x,fs,.55,511)))<1e-5
    delays=[]
    for j in starts:
        z=wet[j:j+ms*48]-dry[j:j+ms*48]
        ix=np.flatnonzero(np.mean(z.reshape(-1,480)**2,axis=1)>1.e-5)
        delays.append(int(ix[0]*10) if len(ix) else None)
    print(ms,"ms: HP150 delta dB",round(delta(hp(dry),hp(wet)),3),
          "full delta dB",round(delta(dry,wet),3),"first difference > -50 dBFS ms",delays)
    fast=render(x,fs,.55,128,True)
    assert np.max(abs(fast-render(x,fs,.55,511,True)))<1e-5
    fast_delays=[]
    for j in starts:
        z=fast[j:j+ms*48]-dry[j:j+ms*48]
        ix=np.flatnonzero(np.mean(z.reshape(-1,480)**2,axis=1)>1.e-5)
        fast_delays.append(int(ix[0]*10) if len(ix) else None)
    print("Short mode timing",fast_delays)
    print("Short notes HP150 dB",round(delta(hp(dry),hp(fast)),3),"full dB",round(delta(dry,fast),3))
    if ms==80:assert delta(hp(dry),hp(fast))>1
    all_parts.append((dry,wet,fast))
dry,wet,fast=[np.concatenate(x) for x in zip(*all_parts)]
# No gain compensation, no monitor boost. Identical gain for all three passes.
final=np.r_[dry,wet,fast]
assert np.max(abs(resample_poly(final,4,1)))<.98
sf.write(root/'Bass-Timing-090.wav',final,fs,subtype='PCM_24')
print('PASS same input, 128/511 samples. Seconds per pass',len(dry)/fs)
