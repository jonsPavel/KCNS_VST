import numpy as np, subprocess,re,sys,wave
from pathlib import Path
def measure(x):
    p=subprocess.run(['ffmpeg','-hide_banner','-nostats','-f','f32le','-ar','48000','-ac','2','-i','pipe:0','-af','ebur128=peak=true','-f','null','-'],input=x.astype('<f4').tobytes(),stderr=subprocess.PIPE,check=True)
    s=p.stderr.decode(errors='replace').split('Summary:')[-1]
    return float(re.search(r'I:\s+([-0-9.]+) LUFS',s)[1]),float(re.search(r'Peak:\s+([-0-9.]+) dBFS',s)[1])
def db(x):return 10*np.log10(np.mean(x**2))
a=np.fromfile(sys.argv[1],'<f4').reshape(2,-1,10,2)
b=np.fromfile(sys.argv[2],'<f4').reshape(a.shape)
assert np.array_equal(a[0],b[0])
tracks=[b[0],a[1],b[1]]
for k,x in enumerate(tracks):
    lead=x[:,:,0][:,0]
    on=np.abs(lead)>.005
    print('pass',k,'lead vs doubles mono',db(lead[on])-db(x[on,1:3].sum(1).mean(1)),'lead vs all others mono',db(lead[on])-db(x[on,1:].sum(1).mean(1)),'bass vs kick',db(x[:,6])-db(x[:,4]))
mix=[x.sum(1,dtype=float) for x in tracks]
fade=np.sin(np.linspace(0,np.pi/2,480))**2
for x in mix:
    x[:480]*=fade[:,None];x[-480:]*=fade[::-1,None]
target=-18
for j,x in enumerate(mix):
    level,peak=measure(x)
    x*=10**((target-level)/20)
    print('trim for listening',target-level,'LUFS/dBTP',measure(x),'LR',np.corrcoef(x.T)[0,1])
    assert abs(measure(x)[0]-target)<.21 and measure(x)[1]<-1
    if j>0: print('relative null to raw',db(x-mix[0])-db(mix[0]))
print('relative null new vs prior',db(mix[2]-mix[1])-db(mix[1]))
with wave.open(sys.argv[3],'wb') as f:
    f.setparams((2,2,48000,0,'NONE','NONE'))
    f.writeframes(np.rint(np.concatenate([mix[0],mix[2],mix[1],mix[2]])*32767).astype('<i2').tobytes())
