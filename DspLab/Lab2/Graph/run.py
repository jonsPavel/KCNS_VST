"""Offline multitrack VST3 graph. Run with CPython 3.11 x64 and NumPy."""
from pathlib import Path
import os,sys,time,csv,hashlib,datetime,statistics as st,random
import numpy as np
root=Path(__file__).resolve().parent.parent
sys.path.insert(0,str(root/'deps/daw'))
import dawdreamer as daw
vst=root/'Host/release/AiLab_artefacts/Release/VST3/AiLab.vst3'
assert vst.is_dir()
out=root/'Graph/runs'/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
out.mkdir(parents=True)
rng=random.Random(42)
def render(kind,m,n,x):
    e=daw.RenderEngine(48000,n)
    graph=[]
    ends=[]
    def source(i):
        p=e.make_playback_processor('s'+str(i),np.roll(x,31*i,axis=1))
        graph.append((p,[]))
        return p.get_name()
    last=source(0)
    for i in range(1 if kind=='one' else 16):
        if kind=='bus' and i:last=source(i)
        f=e.make_plugin_processor('f'+str(i),str(vst))
        f.set_parameter(0,m/2)
        assert f.get_parameters_description()[0]['currentValText']==['Cpp','Rust','Hybrid'][m]
        graph.append((f,[last]))
        last=f.get_name()
        ends.append(last)
    if kind=='bus':
        mix=e.make_add_processor('mix',[1/16]*16)
        graph.append((mix,ends))
    e.load_graph(graph)
    e.render(.1)
    t=time.perf_counter_ns()
    e.render(x.shape[1]/48000)
    ms=(time.perf_counter_ns()-t)/1e6
    y=e.get_audio()
    assert y.shape==x.shape and np.isfinite(y).all() and np.max(abs(y))>1e-6
    return ms,hashlib.sha256(y.tobytes()).hexdigest(),np.max(abs(y))
x=np.random.default_rng(4).uniform(-.1,.1,size=(2,48000*4)).astype(np.float32)
rows=[]
with (out/'raw.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['frames','graph','mode','rep','render_ms','sha256','peak'])
 for rep in range(3):
    jobs=[(n,kind,m) for n in (64,128,512) for kind in ('one','serial','bus') for m in (0,1,2)]
    rng.shuffle(jobs)
    for n,k,m in jobs:
        ms,h,peak=render(k,m,n,x)
        row=[n,k,['cpp','rust','hybrid'][m],rep,ms,h,peak]
        w.writerow(row);f.flush();rows.append(row)
with (out/'summary.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['frames','graph','mode','median_ms_4s','speed_x','outputs_match'])
 for n,k,m in sorted(set(tuple(r[:3]) for r in rows)):
    t=st.median(r[4] for r in rows if r[:3]==[n,k,m])
    same=len(set(r[5] for r in rows if r[:2]==[n,k]))==1
    w.writerow([n,k,m,round(t,4),round(4000/t,2),int(same)])
print(out)
