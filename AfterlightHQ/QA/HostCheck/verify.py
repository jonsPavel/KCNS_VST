"""Offline second-host regression. DawDreamer 0.9.0, Python 3.11 x64, NumPy."""
from pathlib import Path
from tempfile import TemporaryDirectory
import sys,argparse,hashlib,re,csv
import numpy as np
here=Path(__file__).resolve().parent
sys.path.insert(0,str(here.parents[2]/'DspLab/Lab2/deps/daw'))
import dawdreamer as dd
ap=argparse.ArgumentParser()
ap.add_argument('--label',default='candidate')
ap.add_argument('--bundle',type=Path,default=here.parents[1]/'Dist/Afterlight Night HQ.vst3')
args=ap.parse_args()
assert re.fullmatch('[a-zA-Z0-9_-]+',args.label)
bundle=args.bundle.resolve()
dll=bundle/'Contents/x86_64-win/Afterlight Night HQ.vst3'
digest=lambda:hashlib.sha256(dll.read_bytes()).hexdigest()
original=digest()
print(original)
def play(fs,n,x,mode,file):
    engine=dd.RenderEngine(fs,n)
    source=engine.make_playback_processor('source',x)
    p=engine.make_plugin_processor('insert',str(bundle))
    ids={z['name']:z['index'] for z in p.get_parameters_description()}
    assert p.get_latency_samples()==56
    if mode=='restore':
        p.load_state(str(file))
    else:
        params={'Mix':0} if mode=='dry' else {'Peak Reduction':.54,'Input Iron':1/3,'Iron':2/3,'Drive':.81,'Lamp Rate':1,'Tube Split':1,'Phrasing':1,'Contour':1,'Core Load':1,'Link Mode':.75,'Model':.5}
        for k,v in params.items():p.set_parameter(ids[k],v)
        if mode=='wet':p.save_state(str(file))
    engine.load_graph([(source,[]),(p,['source'])])
    engine.render(1.)
    y=engine.get_audio().copy()
    assert y.shape==x.shape and np.isfinite(y).all() and np.max(abs(y))>1e-5
    return y
with TemporaryDirectory(dir=here) as folder, (here/(args.label+'-daw.csv')).open('w',newline='') as fp:
    log=csv.writer(fp);log.writerow(['module_sha256','sample_rate','block','mode','peak','max_absolute_error','render_sha256'])
    for fs in (44100,48000,96000):
        t=np.arange(fs)/fs
        x=np.array([.65*np.sin(t*2*np.pi*60)+.05*np.cos(t*2*np.pi*7030),.42*np.sin(t*2*np.pi*170)],dtype=np.float32)
        x[:,fs//3:fs//2]*=.016
        dry=np.zeros_like(x);dry[:,56:]=x[:,:-56]
        file=Path(folder)/'test.state'
        for n in (128,32,511):
            for mode in ('dry','wet','restore'):
                y=play(fs,n,x,mode,file)
                if mode=='wet' and n==128:
                    ref=y
                    assert np.max(abs(ref-dry))>.01
                error=float(np.max(abs(y-(dry if mode=='dry' else ref))))
                log.writerow([original,fs,n,mode,float(np.max(abs(y))),error,hashlib.sha256(y.tobytes()).hexdigest()])
                print(fs,n,mode,error,flush=True)
                assert error<=1e-6
assert original==digest()
print('PASS 27 stereo renders in DawDreamer / dry latency, wet, state reloaded into new instance')
