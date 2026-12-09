"""Read four float renders from the directory passed as argv[1]."""
from pathlib import Path
import sys, wave, numpy as np
root=Path(sys.argv[1])
takes=[]; ref=None
for name in ['silent1','noisy1','silent2','noisy2']:
    v=np.memmap(root/(name+'.raw'),dtype='<f4',mode='r',shape=(2,576000,10,2))
    src=v[0,:144000]
    if ref is None:ref=src.copy()
    assert np.array_equal(src,ref)
    x=v[1,:144000].sum(axis=1,dtype=float)
    fade=np.sin(np.linspace(0,np.pi/2,480))**2
    x[:480]*=fade[:,None];x[-480:]*=fade[::-1,None]
    takes.append(x)
for offset in [0,2]:
    base,other=takes[offset:offset+2]
    ratio=np.mean((other-base)**2)/np.mean(base**2)
    print('difference relative to clean pass',10*np.log10(max(ratio,1e-15)),'dB')
audio=np.concatenate(takes)
assert np.isfinite(audio).all()
audio*=.76/np.max(abs(audio))
with wave.open(sys.argv[2],'wb') as f:
    f.setparams((2,2,48000,0,'NONE','NONE'))
    f.writeframes(np.rint(audio*32767).astype('<i2').tobytes())
