"""Offline VST3 check. Run from QA with the project's DawDreamer path."""
import sys
from pathlib import Path
import numpy as np
import soundfile as sf
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
plugin=str(root/'Dist/Tenement.vst3')
def render(fs,bs,amount,scene):
    e=daw.RenderEngine(fs,bs)
    t=np.arange(fs*2)/fs
    x=np.array([.34*np.sin(2*np.pi*t*49),.28*np.sin(2*np.pi*t*552+0.23*np.sin(2*np.pi*t*6347))],np.float32)
    x[:,fs:]=0
    a=e.make_playback_processor('audio',x)
    p=e.make_plugin_processor('tenement',plugin)
    for i,v in [(0,.3),(2,amount),(4,scene/5),(7,.9),(8,.8),(15,1),(16,.62),(17,.26),(18,.6),(19,1),(20,.40),(21,.45),(22,1),(23,.8),(24,1),(26,.24),(27,.3),(28,.3),(29,.7),(30,.7),(31,.7),(32,1),(33,.15),(34,.65),(35,.9),(37,1),(38,.8),(39,.5),(40,.35),(42,1),(43,.5),(44,.6),(45,.4),(47,.7),(48,1)]:
        p.set_parameter(i,v)
    e.load_graph([(a,[]),(p,['audio'])])
    e.render(2.)
    y=e.get_audio()
    assert np.isfinite(y).all() and p.get_latency_samples()==0
    if not amount: assert np.array_equal(x,y)
    else: assert np.max(abs(y-x))>.01 and np.max(abs(y[:,fs+2000:]))>.0001
    return y
for fs in (44100,48000,96000):
    for scene in (3,4):
        for amount in (0,1):
            a=render(fs,64,amount,scene)
            b=render(fs,511,amount,scene)
            d=np.max(abs(a-b))
            print(fs,scene,amount,'max delta',d,flush=True)
            assert d<1e-5
print('PASS 24 VST3 renders')





