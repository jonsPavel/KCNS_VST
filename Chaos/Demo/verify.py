"""Cross-check four MIDI tracks through the VST3 and the standalone DSP."""
import sys,struct,io,json,hashlib
from pathlib import Path
plugin=Path(sys.argv[1]).resolve()
import demo as d
import numpy as np
sys.path.insert(0,'../../DspLab/Lab2/deps/daw')
import dawdreamer as daw
def vlq(f):
    v=0
    while True:
        k=f.read(1)[0];v=(v<<7)|(k&127)
        if k<128:return v
def read_midi():
    f=io.BytesIO(Path('Chaos-Demo.mid').read_bytes())
    assert struct.unpack('>4sIHHH',f.read(14))==(b'MThd',6,1,5,d.PPQ)
    result=[]
    for i in range(5):
        kind,n=struct.unpack('>4sI',f.read(8));assert kind==b'MTrk'
        tr=io.BytesIO(f.read(n));pos=0;notes=[];held={}
        while tr.tell()<n:
            pos+=vlq(tr)
            status=tr.read(1)[0]
            if status==255:
                m=tr.read(1)[0];data=tr.read(vlq(tr))
                if m==81:assert int.from_bytes(data,'big')==750000
                if m==47:assert pos==d.NBEAT*d.PPQ
            else:
                assert (status&15)==i-1
                key,vel=tr.read(2)
                if status>>4==9:
                    assert key not in held
                    held[key]=(pos,vel)
                else:
                    assert status>>4==8
                    start,v=held.pop(key)
                    notes.append((start/d.PPQ,key,v,(pos-start)/d.PPQ))
        assert not held
        if i:result.append(sorted(notes))
    assert not f.read()
    assert list(map(len,result))==list(map(len,d.score()))
    return result
def vst(patch,notes):
    seed,mode,source,shape,duration,t,m,s=patch
    e=daw.RenderEngine(d.RATE,128)
    p=e.make_plugin_processor('chaos',str(plugin))
    assert (p.get_num_input_channels(),p.get_num_output_channels())==(0,2)
    for i,v in enumerate(((seed-1)/999998,mode/3,source/3,shape,((duration-.06)/11.94)**.45,t,m,s,54/66)):
        p.set_parameter(i,v)
    p.set_parameter(9,0.0)
    names=[p.get_parameter_text(i) for i in range(9)]
    print(names,flush=True)
    assert int(names[0])==seed
    for beat,key,vel,length in notes:
        assert p.add_midi_note(key,vel,beat*.75,length*.75)
    e.load_graph([(p,[])])
    e.render(d.COUNT/d.RATE)
    x=e.get_audio().T.copy()
    assert x.shape==(d.COUNT,2) and np.isfinite(x).all() and np.max(abs(x))>.001
    return x,names
if __name__=='__main__':
    info=[];audio=[]
    for patch,notes in zip(d.patches,read_midi()):
        y,names=vst(patch,notes)
        audio.append(y)
        z=d.render(patch,notes)*d.linear(-6)
        r=float(np.corrcoef(y.ravel(),z.ravel())[0,1])
        level=round(float(d.db(np.max(abs(y)))),3)
        diff=round(float(d.db(np.sqrt(np.mean((y-z)**2)))),3)
        print('Correlation',r,'VST peak',level,'Error RMS',diff,flush=True)
        info.append(dict(parameters=names,notes=len(notes),correlation=r,peak_dbfs=level,error_rms_dbfs=diff))
    dll=plugin/'Contents/x86_64-win/Chaos.vst3' if plugin.is_dir() else plugin
    result=dict(host='DawDreamer',rate=d.RATE,block=128,channels=[0,2],seconds=d.COUNT/d.RATE,
        plugin_sha256=hashlib.sha256(dll.read_bytes()).hexdigest(),tracks=info)
    Path('vst-check.json').write_text(json.dumps(result,indent=2)+'\n')
    assert min(x['correlation'] for x in info)>.99
    if '--mix' in sys.argv:d.main(audio,result['plugin_sha256'])
