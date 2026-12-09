"""Run from QA with v070/Tenement.vst3 extracted from 0.7.0."""
from pathlib import Path
import sys, numpy as np
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root.parent/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
def render(old):
    e=daw.RenderEngine(48000,128)
    x=np.random.default_rng(6).normal(0,.12,(2,48000)).astype('float32')
    a=e.make_playback_processor("a",x)
    plugin=(root/'QA/v070' if old else root/'Dist')/'Tenement.vst3'
    p=e.make_plugin_processor("p",str(plugin))
    if old:
        for i,v in [(0,.3),(2,.81),(4,.6),(7,.9),(8,.8)]:p.set_parameter(i,v)
        p.save_state("legacy070.bin")
    else:
        for i in range(15,51):p.set_parameter(i,1)
        p.load_state('legacy070.bin')
        assert p.get_parameter(14)==1
        print("switches",*[p.get_parameter(i) for i in (15,19,22,24,25,32,36,37,41,42,46,47,48,49,50)])
        assert all(p.get_parameter(i)==0 for i in (15,19,22,24,25,32,36,37,41,42,46,47,48,49,50))
    e.load_graph([(a,[]),(p,["a"])])
    e.render(1.)
    y=e.get_audio()
    assert np.max(abs(y-x))>.01
    return y
delta=np.max(abs(render(True)-render(False)))
print("legacy max delta",delta)
assert delta<1.e-5
print("PASS 0.7.0 recall")




