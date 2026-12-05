"""Render two original, sample-free performances through Stars VST3 via DawDreamer."""
import csv, hashlib, json, sys
from pathlib import Path
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / 'DspLab/Lab2/deps/daw'))
import dawdreamer as daw

SR, BLOCK = 48000, 128
KEYS = 'a b mix oct fine unison detune sub noise fm cut res env attack decay sustain release rate depth scan drive chorus delay time feedback reverb size damp gain'.split()

def score():
    # 80 BPM, F# minor. A descending second acts as a recurring pickup.
    keyboard, bass, pad, pluck, bell, organ = [], [], [], [], [], []
    chords = [(42, [57,61,68]), (38, [57,61,66]), (33, [56,61,64]), (40, [56,59,66]),
              (42, [57,61,68]), (38, [57,61,66]), (35, [57,62,66]), (37, [56,59,65]),
              (42, [57,61,68])]
    for bar,(root,chord) in enumerate(chords):
        t = bar*4
        for j,n in enumerate(chord):
            keyboard.append((t+.04*j,n,73-7*j,2.9 if bar<8 else 3.6))
            if 2<=bar<=7:
                pad.append((t+.03*j,n-12,51+j*3,3.83))
        if bar>=1:
            bass.append((t,root,88,2.62))
        if 3<=bar<=7:
            bass.append((t+3.25,root+12,59,.44))
        if bar in (1,3,5,7):
            bell.append((t+2.5,chord[1]+12,65,.65))
        if 4<=bar<=7:
            for j,n in enumerate(chord[:2]):
                organ.append((t+1.5,n,48+j*6,1.18))
        if bar==8:
            bell.append((t+.25,73,66,.8))
    motifs = [
        [(2.5,73),(3.25,71)],[(0,69),(1.5,64),(2.25,66)],
        [(.5,68),(1.25,69),(1.75,73),(3.5,71)],[(0,68),(2,66),(3.25,64)],
        [(0,66),(.75,73),(1.5,76),(2.25,73),(3.25,71)],
        [(0,69),(1.5,66),(2,64),(2.75,61),(3.5,64)],
        [(.5,66),(1.25,69),(2,73),(3.25,71)],[(0,68),(1.5,65),(2.25,68),(3.5,65)],[(0,66)]]
    for i,seq in enumerate(motifs):
        for j,(b,n) in enumerate(seq):
            pluck.append((4*i+b,n,[97,71,85,64,77][j],.36 if i<8 else 1.2))
    return [(21,keyboard,-21),(3,bass,-22),(9,pad,-26),(12,pluck,-19),(15,bell,-25),(0,organ,-25)]

def perform(plugin, patch, notes, seconds):
    engine = daw.RenderEngine(SR,BLOCK)
    p = engine.make_plugin_processor('Stars',str(plugin))
    assert (p.get_num_input_channels(),p.get_num_output_channels())==(0,2)
    for i,key in enumerate(KEYS):
        v = float(patch[key])
        assert 0<=v<=1
        p.set_parameter(i,v)
    p.set_parameter(29,0.)  # Re-create legacy performance in NOW mode.
    for b,k,vel,d in sorted(notes):
        assert p.add_midi_note(k,vel,b*.75,d*.75)
    engine.load_graph([(p,[])])
    engine.render(seconds)
    x=engine.get_audio().T.copy()
    assert x.shape==(round(SR*seconds),2) and np.isfinite(x).all() and abs(x).max()>1e-5
    return x

def scale(x,db):
    # Reference the loudest tenth of short RMS windows, to avoid boosting sparse tails.
    levels=np.sqrt(np.mean(x.reshape(-1,SR//20,2)**2,axis=(1,2)))
    ref=np.mean(np.sort(levels)[-max(1,len(levels)//10):])
    return x*(10**(db/20)/ref)

def fade(x,seconds=.65):
    n=round(SR*seconds)
    x[-n:]*=np.cos(np.linspace(0,np.pi/2,n))[:,None]**2
    return x

def write(name,x):
    peak=float(np.max(abs(resample_poly(x,4,1,axis=0))))
    x=x*(.735/peak)
    sf.write(HERE/(name+'.wav'),x,SR,subtype='PCM_24')
    if 'MP3' in sf.available_formats():
        sf.write(HERE/(name+'.mp3'),x,SR,format='MP3',subtype='MPEG_LAYER_III',compression_level=.15)
    check,rate=sf.read(HERE/(name+'.wav'))
    assert check.shape==x.shape and rate==SR and abs(check).max()<1
    return dict(seconds=len(x)/SR,peak_dbfs=round(float(20*np.log10(abs(check).max())),2))

def main():
    plugin=(Path(sys.argv[1]) if len(sys.argv)>1 else HERE.parent/'build/Stars_artefacts/Release/VST3/Stars.vst3').resolve(strict=True)
    dll=plugin/'Contents/x86_64-win/Stars.vst3' if plugin.is_dir() else plugin
    with (HERE/'patches.csv').open(encoding='utf-8-sig',newline='') as f:
        rows=list(csv.DictReader(f))
    bank={(int(r['index']),int(r['seed'])):r for r in rows}
    start=min(k[0] for k in bank)
    info=dict(plugin=hashlib.sha256(dll.read_bytes()).hexdigest(),renderer='DawDreamer',rate=SR,block=BLOCK,tracks=[])
    # Same MIDI phrase, same patch and three parameter recipes. Each excerpt lasts 6 s.
    phrase=[(0,45,82,2.6),(0,57,86,1.7),(.04,60,87,1.7),(.08,64,83,1.7),
            (2,59,78,.6),(2.75,62,81,.58),(3.5,60,90,1.2),(3.5,64,80,1.2),(3.5,69,72,1.2)]
    parts=[]
    for seed in (0,12345,67890):
        part=perform(plugin,bank[start,seed],phrase,6)
        parts.append(fade(scale(part,-20)))
    info['organ']=dict(name=bank[start,0]['name'],seeds=[0,12345,67890],start_s=[0,6,12],
                       **write('Stars-Organ',np.concatenate(parts)))
    info['organ']['correlation_to_original']=[round(float(np.corrcoef(parts[0].ravel(),p.ravel())[0,1]),6) for p in parts[1:]]
    if any(np.array_equal(parts[0],p) for p in parts[1:]):
        raise ValueError('A generated organ variation rendered identically to the base.')
    mix=np.zeros((30*SR,2),dtype=np.float32)
    for index,notes,level in score():
        row=bank[start+index,0]
        x=perform(plugin,row,notes,30)
        mix+=scale(x,level)
        info['tracks'].append(dict(index=index+start,name=row['name'],category=row['category'],notes=len(notes),balance_db=level))
    info['piece']=write('Stars-Demo',fade(mix,2.0))
    report=json.dumps(info,indent=2,ensure_ascii=False)
    (HERE/'demo.json').write_text(report+'\n',encoding='utf-8')
    print(json.dumps(info))

if __name__=='__main__':
    main()
