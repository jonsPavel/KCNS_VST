"""Compare legacy Prism and Stars in isolated sequential VST3 renders."""
from pathlib import Path
import sys
import numpy as np
sys.path.append(str(Path('DspLab').resolve().parent.parent/'DspLab/Lab2/deps/daw'))
import dawdreamer as daw
def render(f, modern):
    e=daw.RenderEngine(48000,128)
    p=e.make_plugin_processor('compat',str(f.resolve()))
    if modern: p.set_parameter(29,0.)
    for i,v in [(12,.21),(13,.18),(18,.45),(25,.16)]: p.set_parameter(i,v)
    for n in [50,57,62]: p.add_midi_note(n,76,.2,1.5)
    e.load_graph([(p,[])])
    e.render(3.)
    return e.get_audio().copy()
a=render(Path('../Prism/Dist/Prism.vst3'),False)
b=render(Path('build/Stars_artefacts/Release/VST3/Stars.vst3'),True)
print('Peak original, new, abs diff', abs(a).max(),abs(b).max(),abs(a-b).max())
assert abs(a).max()>.001 and np.allclose(a,b,atol=1e-6)
