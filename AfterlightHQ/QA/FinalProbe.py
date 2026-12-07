"""Post-build VST3 interaction matrix and original 4 x 4 second comparison."""
from compare import QA,write,test,sha,BIN
from pathlib import Path
from tempfile import TemporaryDirectory
import numpy as np,csv,wave
digest=sha(QA/'app/Dist/Afterlight.vst3'/BIN)
assert digest==sha(QA.parent/'Dist/Afterlight Night HQ.vst3/Contents/x86_64-win/Afterlight Night HQ.vst3')
print(digest)
def rms(x):return np.sqrt(np.mean(x*x))
def db(x):return 20*np.log10(max(1e-14,x))
rates=[44100,48000,88200,96000,176400,192000]
results=[]
with TemporaryDirectory(dir=QA) as tmp:
 w=Path(tmp);rows=[]
 for fs in rates:
  t=np.arange(int(1.6*fs))/fs
  env=np.interp(t,[0,.095,.1,.7,.73,1.0,1.05,1.57,1.6],[0,0,.72,.72,.047,.047,.0001,.0001,0])
  x=env*np.sin(2*np.pi*210*t)
  np.column_stack([x,x,x*0,x*0]).astype('<f4').tofile(w/f'{fs}.f32')
  for ph in range(3):
   for iron in (0,1):
    for load in range(2):
     opts=f'Peak Reduction=0.58|Model=0.5|Phrasing={int(ph>0)}|Contour={int(ph==2)}|Core Load={load}|Iron={iron}|Tube=0|Then=0|Mix=1|Input Gain=0.5|MakeUp Gain=0.23|Treble=1|Link Mode=0.75|External=0'
     key=f'{fs}_{ph}_{iron}_{load}'
     for tag,bs in [('',128),('v',-1024)]:rows.append([key+tag,f'{fs}.f32',fs,bs,0,opts,'x'])
 write(w/'probe.renders',rows);test(w/'out',w/'probe.renders')
 def read(key):
  y=np.fromfile(w/'out'/(key+'.f32'),'<f4').reshape(-1,2).astype(float)
  assert np.all(np.isfinite(y)) and np.max(np.abs(y))>1e-4
  return y[56:,0]
 for fs in rates:
  for ph in range(3):
   for iron in (0,1):
    for load in range(2):
     key=f'{fs}_{ph}_{iron}_{load}'
     y=read(key)
     assert np.array_equal(y,read(key+'v'))
     delta=rms(y-read(key[:-1]+'0'))
     assert (delta>1.e-8 if iron and load else delta==0)
     levels=[db(rms(y[int(a*fs):int(b*fs)])) for a,b in [(.10,.13),(.54,.68),(.8,.97),(1.4,1.53)]]
     results.append([fs,ph,iron,load,*levels,db(delta)])
  a,b,c=results[-12::4]
  print(fs,'dB vs compression only, attack/body/tail/low pilot',np.round(np.subtract(c[4:8],a[4:8]),4))
  assert c[6]>a[6]+.25 and abs(c[5]-a[5])<.05 and abs(c[7]-a[7])<.02
 with open(QA/'FinalMatrix.csv','w',newline='') as out:
  csv.writer(out).writerows([['Hz','phrase','iron','load','attack_dBFS','body_dBFS','tail_dBFS','pilot_dBFS','load_residual_dBFS'],*results])
 print('PASS 144 VST3 renders, fixed and variable, load isolation')
 fs=48000;t=np.arange(fs*4)/fs;x=np.zeros_like(t)
 for start,n,g,d in [(0.05,50,.86,.76),(.83,57,.37,.34),(1.2,60,.8,.54),(1.78,53,.45,.37),(2.17,52,.87,.7),(2.95,45,.74,.87)]:
  u=np.maximum(t-start,0);f=440*2**((n-69)/12);p=2*np.pi*f*u+.055*np.sin(31*u)
  e=np.minimum(1,u*350)*np.clip((d-u)*30,0,1)*np.exp(-2.6*u/d)
  x+=g*e*(.55*np.sin(p)+.24*np.sin(2*p+.12)+.14*np.sin(3*p)+.13*np.sin(.5*p)+.19*np.sin(9*p)*np.exp(-36*u))
 np.column_stack([x,x,x*0,x*0]).astype('<f4').tofile(w/'music.f32')
 rows=[]
 for j in range(4):
  opts=f'Peak Reduction=0.57|Model=0.5|Phrasing={int(j>=2)}|Contour={int(j>=2)}|Core Load={int(j==3)}|Iron=1|Tube=1|Lamp Rate=0.3333333|Drive=0.76|Then=0|Mix={int(j>0)}|Input Gain=0.5|MakeUp Gain=0.23|Treble=1|Link Mode=0.75'
  rows.append([f'music{j}','music.f32',fs,128,0,opts,'x'])
 write(w/'demo.renders',rows);test(w/'demoout',w/'demo.renders')
 clips=[]
 for j in range(4):
  a=np.pad(np.fromfile(w/'demoout'/f'music{j}.f32','<f4').reshape(-1,2)[56:,0].astype(float),(0,56));a[-600:]*=np.linspace(1,0,600)
  clips.append(a/rms(a))
 y=np.concatenate(clips);y*=.79/np.max(np.abs(y))
 with wave.open(str(QA.parent/'Night-HQ-Final.wav'),'wb') as f:
  f.setparams((1,3,fs,0,'NONE',''));f.writeframes(np.rint(y*8388607).astype('<i4').view('u1').reshape(-1,4)[:,:3].tobytes())
 print('PASS 4 x 4 s, RMS',db(rms(y)),'peak',db(max(abs(y))))
