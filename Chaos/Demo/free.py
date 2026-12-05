from pathlib import Path
import os,sys,csv,numpy as np,soundfile as sf
os.chdir(Path(__file__).resolve().parent)
sys.path.insert(0,'../../DspLab/Lab2/deps/daw')
import dawdreamer as daw
plugin=Path('../build/Chaos_artefacts/Release/VST3/Chaos.vst3').resolve()
def render(seed,free=1,t=1.2,n=60,tone=.55,motion=.38,space=.42):
    e=daw.RenderEngine(48000,128)
    p=e.make_plugin_processor('Chaos',str(plugin))
    for i,v in enumerate([(seed-1)/999998,0,1,0,((t-.06)/11.94)**.45,tone,motion,space,54/66,free]):p.set_parameter(i,float(v))
    assert int(p.get_parameter_text(0))==seed
    p.add_midi_note(n,105,0,.08);e.load_graph([(p,[])])
    e.render(t+.2);y=e.get_audio().T.copy()
    assert np.isfinite(y).all() and .0001<np.abs(y).max()<.99 and abs(y[-4000:]).max()==0
    return y
def features(y):
    a=y[:57600].mean(1);p=abs(np.fft.rfft(a))**2
    f=np.fft.rfftfreq(len(a),1/48000)
    return [p[abs(f-261.626)<8].sum()/p.sum(),p[f>4000].sum()/p.sum(),np.argmax(np.sum(a.reshape(-1,480)**2,axis=1))*.01,abs(y).max()]
def level(y):
    return y*min(.68/abs(y).max(),.104/np.sqrt((y*y).mean()))
seeds=np.random.default_rng(812).choice(999998,96,replace=False)+1
rows=[];bank=[]
for seed in seeds:
    a,b=render(seed,0),render(seed)
    rows.append([seed,*features(a),*features(b)]);bank.append(b)
with open('Free.csv','w',newline='') as f:
    w=csv.writer(f);w.writerow(['seed']+[a+'_'+b for a in ['classic','free'] for b in ['root','air','peak_seconds','peak']]);w.writerows(rows)
x=np.array(rows)
print('root share, high energy, late peak, min peak')
for i in [1,5]:print(np.median(x[:,i]),sum(x[:,i+1]>.2),sum(x[:,i+2]>.6),x[:,i+3].min(),flush=True)
order=[]
for col in [6,7,5]:
    for j in np.argsort(-x[:,col]):
        if j not in order:order.append(j)
        if len(order)%4==0:break
samples=[]
for i,j in enumerate(order):
    s=int(seeds[j]);t=[.18,.36,.5,.8,2.6,1.9,2.1,1.6,.65,.8,1.15,1.4][i]
    samples.append((s,t,render(s,1,t)))
with open('Free-Demo.csv','w',newline='') as f:
    w=csv.writer(f);w.writerow(['start','seed','seconds']);start=0
    for s,t,y in samples:w.writerow([round(start,3),s,t]);start+=len(y)/48000
sf.write('Free-Demo.wav',np.concatenate([level(y) for s,t,y in samples]),48000,subtype='PCM_24')
sf.write('Free-AB.wav',np.concatenate([level(render(int(seeds[j]),k)) for j in order[::2] for k in [0,1]]),48000,subtype='PCM_24')
print('PASS',len(rows))
