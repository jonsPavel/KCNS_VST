"""Compare the installed project builds offline without a sound device."""
from pathlib import Path
import sys, tempfile
import numpy as np
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root.parent/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
current=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root/"Dist"
def render(old,sr,bs,state,amount):
    engine=daw.RenderEngine(sr,bs)
    audio=np.random.default_rng(19).normal(0,.08,(2,sr)).astype('float32')
    player=engine.make_playback_processor("src",audio)
    path=(root/previous if old else current)/"Tenement.vst3"
    p=engine.make_plugin_processor("fx",str(path))
    if old:
        for i,v in [(0,.3),(2,amount),(4,.6),(7,.9),(8,.8),(22,1),(47,.55),(48,.8),(51,1)]:
            p.set_parameter(i,v)
        p.save_state(state)
    else:
        p.load_state(state)
    engine.load_graph([(player,[]),(p,["src"])])
    engine.render(1.)
    out=engine.get_audio()
    assert np.isfinite(out).all() and not p.get_latency_samples()
    assert np.array_equal(audio,out)==(amount==0)
    return out
with tempfile.TemporaryDirectory() as td:
    for previous in ("Dist-0129","Dist-0130","Dist-0131","Dist-0140","Dist-0150","Dist-0160","Dist-0170","Dist-0171","Dist-0180","Dist-0190","Dist-0200","Dist-0210","Dist-0220","Dist-0230","Dist-0240","Dist-0250","Dist-0260","Dist-0270","Dist-0280","Dist-0290","Dist-0300"):
        for sr in (44100,48000,96000):
            for bs in (64,511):
                for amount in (0, .81):
                    args=sr,bs,str(Path(td)/'saved.bin'),amount
                    a=render(True,*args)
                    b=render(False,*args)
                    print(previous,sr,bs,amount,np.max(abs(a-b)),flush=True)
                    assert np.array_equal(a,b)
print('PASS 504 renders, 252 pairs, zero latency')
