import numpy as np, wave
a=np.fromfile('build/then.raw','<f4').reshape(5,3,750,2,128).transpose(0,1,2,4,3).reshape(5,3,96000,2)
assert np.isfinite(a).all() and abs(a).max()<.986
assert np.array_equal(a[:,0,:38400],a[:,2,:38400])
delta=np.sqrt(np.mean((a[:,0,38400:70000]-a[:,2,38400:70000])**2,axis=(1,2)))
assert delta.min()>.00001
print('PASS 5/5 held-note switches, first 38400 frames identical. RMS differences',delta)
with wave.open('Demo/Chaos-Switch.wav','wb') as f:
 f.setparams((2,2,48000,0,'NONE',''))
 for row in a:
  for b in row[:2]:
   c=b.copy();c[-8000:]*=np.linspace(1,0,8000)[:,None]
   c*=min(.68/abs(c).max(),.09/np.sqrt(np.mean(c*c)))
   f.writeframes((c*32767).astype('<i2').tobytes())
