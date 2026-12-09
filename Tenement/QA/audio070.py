"""Basement A/B with common gain. The last pair shares extra monitor gain."""
from pathlib import Path
import numpy as np, soundfile as sf, sys
from scipy.signal import butter, sosfilt, resample_poly
root=Path(__file__).resolve().parent
sys.path.insert(0,str(root.parents[1]/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
fs=48000
def render(x,enabled,bs):
    e=daw.RenderEngine(fs,bs)
    a=e.make_playback_processor("audio",np.array([x,x],np.float32))
    p=e.make_plugin_processor("fx",str(root.parent/'Dist/Tenement.vst3'))
    for i,v in [(0,.6),(2,1),(42,enabled),(43,6/9),(44,.55),(45,0)]:
        p.set_parameter(i,v)
    e.load_graph([(a,[]),(p,['audio'])]);e.render(len(x)/fs)
    assert p.get_latency_samples()==0
    y=e.get_audio()[0].astype(float)
    assert np.isfinite(y).all()
    return y
def rms(x):return np.sqrt(np.mean(x*x))
def delta(a,b):return 20*np.log10(rms(b)/rms(a))
def monitor(x):return sosfilt(butter(4,150,'highpass',fs=fs,output='sos'),x)
def sub(x):return sosfilt(butter(6,85,'lowpass',fs=fs,output='sos'),x)
t=np.arange(fs)/fs
part=[]
for i,n in enumerate([28,28,31,26,24,24,26,23]):
    f=440*2**((n-69)/12)
    p=2*np.pi*(t*f+.45*(1-np.exp(-48*t)))
    env=(1-np.exp(-170*t))*np.exp(-.94*t)*np.clip((.95-t)*16,0,1)
    part.append(.36*env*(np.sin(p)+.105*np.sin(2*p)+.05*np.sin(3*p)))
x=np.hstack(part)
a,b=render(x,0,128),render(x,1,128)
err=np.max(abs(render(x,1,511)-b))
print('block delta',err,'sub dB',delta(sub(a),sub(b)),'full dB',delta(a,b),'HP150 dB',delta(monitor(a),monitor(b)))
assert err<1.e-5 and abs(delta(sub(a),sub(b)))<.4 and delta(monitor(a),monitor(b))>1
smallGain=min(8.,.48/np.max(np.abs(monitor(b))))
final=np.hstack([a,b,smallGain*monitor(a),smallGain*monitor(b)])
print('shared monitor boost dB',20*np.log10(smallGain))
assert np.max(abs(resample_poly(final,4,1)))<.99
sf.write(root.parent/'Basement-070.wav',final,fs,subtype='PCM_24')
print('PASS 32 s A/B, same input and gain inside each pair')