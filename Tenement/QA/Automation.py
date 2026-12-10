"""Exercise real VST3 host automation across fresh instances, without audio I/O."""
import sys, tempfile
from pathlib import Path
import numpy as np
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw

def render(audio,sr,block,state,control,save):
    e=daw.RenderEngine(sr,block)
    src=e.make_playback_processor('src',audio)
    fx=e.make_plugin_processor('mix',str(root/'Dist/Tenement.vst3'))
    if save:
        for idx,value in [(0,.4),(2,1.),(3,1.),(4,.6),(10,.3),(15,1.),(16,.24),
                          (19,1.),(20,.12),(22,1.),(23,.4),(24,1.),(32,1.),(33,.2),
                          (37,1.),(38,.78),(42,1.),(43,.2),(44,.9),(45,.8),(47,.6),(84,1.)]:
            fx.set_parameter(idx,value)
        fx.save_state(state)
    else:
        fx.load_state(state)
    curve=np.ones(audio.shape[1],dtype=np.float32)
    curve[:sr//2]=0
    curve[sr:2*sr]=0
    curve[2*sr:]=.6
    assert fx.set_automation(control,curve)
    e.load_graph([(src,[]),(fx,['src'])])
    e.render(3.)
    out=e.get_audio()
    assert np.isfinite(out).all() and not fx.get_latency_samples()
    return out

with tempfile.TemporaryDirectory() as td:
    for sr in (48000,44100,96000,192000):
        t=np.arange(sr*3)/sr
        audio=np.array([.19*np.sin(2*np.pi*65*t)+.06*np.sin(2*np.pi*h*t) for h in (731,937)],dtype=np.float32)
        for block in (128,511,64):
            state=str(Path(td)/'state.bin')
            runs=[render(audio,sr,block,state,ctrl,i==0) for i,ctrl in enumerate((2,2,3))]
            a,b,c=runs
            diff=np.max(abs(a-audio),axis=0)
            last=np.flatnonzero(diff[sr:2*sr])
            ms=(last[-1]+1)*1000/sr if last.size else 0
            print(sr,block,'dry ms',round(ms,2),'late error',diff[3*sr//2:2*sr].max(),
                  'reload',abs(a-b).max(),'limit',abs(a-c).max(),flush=True)
            assert not diff[:sr//3].any() and diff[3*sr//4:sr].max()>.01 and diff[-sr//2:].max()>.01
            assert np.array_equal(a,b) and np.array_equal(a,c)
            assert ms<250
print('PASS 36 renders, Authority, Limit, state recall, dry and re-entry')
