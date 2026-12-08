"""Deterministic physical proxies, rendered via the release VST3, no devices."""
from pathlib import Path
import sys
import numpy as np, soundfile as sf
from scipy.signal import lfilter, resample_poly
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
fs=48000
rng=np.random.default_rng(1506)
tau=2*np.pi
def stem(kind,events):
    out=np.zeros(4*fs)
    for start,duration,note,amp in events:
        begin=int(start*fs)
        t=np.arange(min(int(duration*fs),len(out)-begin))/fs
        f=440*2**((note-69)/12)
        if kind==0:
            a=.47*np.sin(tau*(54*t+2.5*(1-np.exp(-48*t))))*np.exp(-9*t)
            a+=.095*rng.normal(size=t.shape)*np.exp(-440*t)
        elif kind==1:
            a=sum(np.sin(tau*f*j*(1+.00008*j*j)*t)*np.sin(.19*np.pi*j)*
                np.exp(-(2.2+.24*j*j)*t)/(j**1.35) for j in range(1,16))
            a=.43*a*(1-np.exp(-1100*t))+.034*rng.normal(size=t.shape)*np.exp(-240*t)
        else:
            phi=tau*(f*t+1.65*(1-np.exp(-62*t)))
            a=.38*np.tanh(1.7*np.sin(phi))*np.exp(-.73*t)
            a+=.092*np.sin(2*phi)*np.exp(-2*t)+.06*rng.normal(size=t.shape)*np.exp(-350*t)
        out[begin:begin+len(t)]+=a*amp*np.clip((duration-t)/.035,0,1)
    return out.astype('float32')
kick=stem(0,[(i,.46,0,a) for i,a in [(0,1),(.75,.8),(1,1),(1.625,.7),(2,1),(2.75,.85),(3,1),(3.5,.85)]])
bass=stem(1,[(i*.5,.47,n,.9 if i%2 else 1) for i,n in enumerate([28,35,38,35,31,38,35,30])])
sub=stem(2,[(0,1.45,28,1),(1.5,.46,26,.87),(2,.94,24,1),(3,.94,26,1)])
def render(x,role,cfg,on,bs):
    e=daw.RenderEngine(fs,bs)
    a=e.make_playback_processor('audio',np.stack([x,x]))
    p=e.make_plugin_processor('fx',str(root.parent/'Dist/Tenement.vst3'))
    for i,v in [(0,role/10),(2,1),(37,on),(38,(cfg[0]+9)/15),(39,(cfg[1]+9)/15),(40,(cfg[2]+12)/18)]:
        p.set_parameter(i,v)
    e.load_graph([(a,[]),(p,['audio'])])
    e.render(4.)
    y=e.get_audio().T.astype(float)
    assert np.isfinite(y).all() and p.get_latency_samples()==0
    return y
pairs=[]
for name,x,role,cfg in [('kick',kick,4,(4,-1.5,-6)),('bass',bass,6,(-3,2,-2)),('808',sub,6,(3,-2,-5))]:
    a=render(x,role,cfg,0,128)
    b=render(x,role,cfg,1,128)
    err=np.max(abs(b-render(x,role,cfg,1,511)))
    assert err<1.e-5 and np.max(abs(a-b))>.01
    def change(s,t):
        k=slice(int(s*fs),int(t*fs))
        return 10*np.log10(np.mean(b[k]**2)/np.mean(a[k]**2))
    print(name,cfg,'delta blocks',err,'first event dB',change(.004,.015),change(.05,.075),change(.23,.34))
    pairs.append((a,b))
mix=[]
for j in range(2):
    mix.append(np.vstack([pairs[0][j]+.92*pairs[1][j],pairs[0][j]+.65*pairs[2][j]]))
pairs.append(mix)
rows=[a*10**((-20-loud(a))/20) for pair in pairs for a in pair]
full=np.vstack(rows)
tp=np.max(abs(resample_poly(full,4,1,axis=0)))
full*=min(1,.84/tp)
path=root.parent/'Pulse-060.wav'
sf.write(path,full,fs,subtype='PCM_24')
back,_=sf.read(path)
levels=[loud(x) for x in np.split(back,np.array([4,8,12,16,20,24,32])*fs)]
print('LUFS',list(map(float,levels)))
assert np.ptp(levels)<.01
print('PASS 8 parts, 40 seconds, matched loudness, zero reported latency')