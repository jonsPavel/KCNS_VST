"""Chaos procedural sound demo and portable MIDI. Requires NumPy, SciPy and SoundFile."""
from pathlib import Path
import os, subprocess, struct, csv, hashlib, math, json
import numpy as np
from scipy.signal import lfilter,resample_poly
import soundfile as sf
HOME=Path(__file__).resolve().parent
os.chdir(HOME)
RATE=48000
BPM=80
PPQ=480
NBEAT=52
COUNT=round(NBEAT*RATE*60/BPM)
patches=[
    (298943,0,0,0,1.20,.47,.36,.43),
    (706512,1,0,0,2.46,.57,.34,.70),
    (412059,2,0,1,2.65,.40,.38,.64),
    (953072,3,2,0,2.51,.42,.77,.78)]
def render(patch,notes,total=COUNT):
    ev=[]
    for start,key,vel,duration in notes:
        a=round(start*RATE*60/BPM)
        b=round((start+duration)*RATE*60/BPM)
        ev.extend([(a,vel,key),(min(total,b),0,key)])
    ev.sort()
    line=' '.join(map(str,[total,*patch,len(ev)]))+'\n'
    line+=''.join(f'{t} {n} {v}\n' for t,v,n in ev)
    raw=subprocess.check_output([str(HOME/'work/render.exe')],input=line.encode())
    return np.frombuffer(raw,dtype='<f4').reshape((total,2))
def linear(db):
    return 10**(db/20)
def db(x):
    return 20*np.log10(np.maximum(1e-10,x))
def loudness(x):
    # BS.1770 48 kHz K weighting for stereo. Integrated loudness over 400ms blocks.
    y=lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],
              [1,-1.69065929318241,.73248077421585],x,axis=0)
    y=lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],y,axis=0)
    z=np.sum(y*y,axis=1)
    cs=np.r_[0.,np.cumsum(z)]
    lev=(cs[19200::4800]-cs[:-19200:4800])/19200
    lev=lev[lev>10**((-70+.691)/10)]
    if not len(lev):return -200
    return float(-.691+10*np.log10(lev[lev>lev.mean()*.1].mean()))
def peak(x):
    return max(float(np.max(np.abs(resample_poly(y,4,1,window=('kaiser',9.))))) for y in x.T)
def vlq(n):
    s=bytes([n&127]);n>>=7
    while n:
        s=bytes([128 | (n&127)])+s;n>>=7
    return s
def meta(kind,data):
    return bytes([255,kind])+vlq(len(data))+data
def midi_track(events):
    t=0;chunk=bytearray()
    for pos,order,data in sorted(events):
        chunk+=vlq(pos-t)+data
        t=pos
    chunk+=vlq(PPQ*NBEAT-t)+meta(47,b'')
    return b'MTrk'+struct.pack('>I',len(chunk))+chunk
def midi(notes_by_track):
    data=b'MThd'+struct.pack('>IHHH',6,1,1+len(notes_by_track),PPQ)
    data+=midi_track([(0,0,meta(3,b'CHAOS / First light')),(0,1,meta(81,(60000000//BPM).to_bytes(3,'big'))),
                     (0,2,meta(88,bytes([4,2,24,8]))),(0,3,meta(89,bytes([255,1])))])
    for ch,notes in enumerate(notes_by_track):
        events=[(0,0,meta(3,f'Chaos {ch+1} - Seed {patches[ch][0]}'.encode()))]
        for b,k,v,d in notes:
            events.extend([(round(b*PPQ),2,bytes([144+ch,k,v])),(round((b+d)*PPQ),1,bytes([128+ch,k,0]))])
        data+=midi_track(events)
    Path('Chaos-Demo.mid').write_bytes(data)
def score():
    layer=[[(4*i,62,98,2.5 if i==2 else .6)] for i in range(4)]
    pluck,bell,cloud,rip=layer
    # D minor. The recurring chromatic neighbour is only introduced above A.
    figures=[
        [(0,62,100),(1.5,69,70),(2.25,65,89),(3.5,64,46)],
        [(0,62,93),(.75,57,63),(2,60,88),(3,65,61)],
        [(.5,58,81),(1.5,62,88),(2.75,69,59),(3.5,67,74)],
        [(0,64,95),(1,61,71),(2.5,57,90)],
        [(0,62,102),(.75,69,51),(1.5,74,75),(2.25,65,93),(3.5,64,52)],
        [(0,62,90),(1.5,57,67),(2,60,94),(2.75,65,66),(3.5,69,49)],
        [(0,67,90),(1,62,79),(1.75,58,58),(2.5,64,86),(3.25,62,61)],
        [(0,61,84),(.75,57,59),(2,64,74),(3,61,51)]]
    for i,(low,mid,high) in enumerate([(38,53,69),(34,53,65),(31,50,70),(33,52,64),
                                       (38,53,72),(34,53,69),(31,50,67),(33,52,73)]):
        a=16+4*i
        cloud.append((a,low,95,3.24))
        if i>=2:cloud.append((a+.5,mid,49,2.5))
        for pos,n,v in figures[i]:pluck.append((a+pos,n,v,.22))
        bell.append((a+(2.5 if i%2==0 else 1.5),high,60 if i<4 else 70,.33))
        if i in (1,3,5,7):rip.append((a+2.75,57 if i%4==1 else 45,57,.31))
        if i in (4,6):rip.append((a+.5,74 if i==4 else 65,35,.28))
    cloud.append((48,38,84,2.2))
    bell.append((48,62,83,.6))
    pluck.append((48,50,76,.5))
    return [[(round(b*PPQ)/PPQ,k,v,(round((b+length)*PPQ)-round(b*PPQ))/PPQ)
             for b,k,v,length in notes] for notes in layer]
def main(vst_tracks=None,vst_hash=None):
    layers=score()
    midi(layers)
    stems=[];gains=[]
    # Balance by the loudness of each isolated opening note.
    for i,(p,notes) in enumerate(zip(patches,layers)):
        y=(render(p,notes) if vst_tracks is None else vst_tracks[i]).astype(float)
        probe=y[3*i*RATE:3*(i+1)*RATE]
        assert np.max(abs(probe))>1e-4
        level=loudness(probe)
        gain=[-21,-21.8,-23,-25][i]-level
        print(p[0],level,gain,db(np.max(abs(probe))))
        stems.append(y*linear(gain));gains.append(gain)
    x=sum(stems)
    x[-RATE//2:]*=np.cos(np.linspace(0,np.pi/2,RATE//2))[:,None]**2
    adjust=min(-17.0-loudness(x),-2.1-db(peak(x)))
    x*=linear(adjust)
    sf.write('Chaos-Demo.wav',x,RATE,subtype='PCM_24')
    test,sr=sf.read('Chaos-Demo.wav',always_2d=True)
    assert test.shape==(COUNT,2) and np.isfinite(test).all() and sr==RATE
    report=dict(seconds=COUNT/RATE,rate=RATE,peak_dbtp=round(float(db(peak(test))),2),
                lufs_i=round(loudness(test),2),rms_db=round(float(db(np.sqrt((test**2).mean()))),2),
                notes=[len(a) for a in layers],
                bar_levels=[round(loudness(a),2) for a in np.split(test,13)],
                source_sha256=hashlib.sha256(Path('../Source/Engine.h').read_bytes()).hexdigest())
    report['renderer']='DawDreamer VST3' if vst_tracks is not None else 'Engine.h'
    if vst_hash:report['plugin_sha256']=vst_hash
    report['master_after_relative_gain_db']=round(float(max(gains)+adjust+(6 if vst_tracks is None else 0)),4)
    print(report)
    assert report['peak_dbtp'] < -1.5 and report['lufs_i'] > -29
    assert min(report['bar_levels'])>-36
    if 'MP3' in sf.available_formats():
        sf.write('Chaos-Demo.mp3',test,RATE,format='MP3',subtype='MPEG_LAYER_III',compression_level=.15)
        mp3,sr=sf.read('Chaos-Demo.mp3',always_2d=True)
        assert abs(len(mp3)-COUNT)<2500 and sr==RATE
        report['mp3_peak_dbtp']=round(float(db(peak(mp3))),2)
        assert report['mp3_peak_dbtp']<0
    Path('metrics.json').write_text(json.dumps(report,indent=2)+'\n')
    with Path('patches.csv').open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow('track,intro_at_s,seed,mode_1to4,source_1to4,shape,duration_s,tone_pct,motion_pct,space_pct,relative_gain_db'.split(','))
        for i,(seed,mode,source,shape,duration,t,m,s) in enumerate(patches):
            w.writerow([i+1,3*i,seed,mode+1,source+1 if mode==3 else '',['shot','hold'][shape],
                       duration,round(t*100),round(m*100),round(s*100),round(gains[i]-max(gains),2)])
if __name__=='__main__':main()
