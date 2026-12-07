"""Offline Afterlight regression. Python 3.11 stdlib, Windows x64, local Craft ReferenceHost."""
from pathlib import Path
from array import array
from collections import defaultdict
from statistics import mean
from math import pi,sin,exp,isfinite,log10
from datetime import datetime, timezone
import argparse, csv, hashlib, json, shutil, subprocess, sys

QA=Path(__file__).resolve().parent
BASE=QA.parents[1]
REF=BASE/'OpalStudy/Audit'
HOST=BASE/'LA-2A/app/build/ReferenceHost_artefacts/Release/ReferenceHost.exe'
BIN=Path('Contents/x86_64-win/Afterlight.vst3')
BUNDLE=QA.parent/'release/Afterlight_artefacts/Release/VST3/Afterlight Night HQ.vst3'
def sha(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def write(f,rows):
    with f.open('w',newline='',encoding='utf8') as out:csv.writer(out,delimiter='\t').writerows(rows)
def test(out,manifest):
    subprocess.run([str(HOST),str(out),str(manifest),'afterlight'],cwd=QA,check=True,timeout=240,creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
def smoke(run):
    rows=[]
    settings='Model=0.5|Peak Reduction=0.64|Drive=0.65|Tube=1|Mid Presence=0.28|Mix=1'
    for rate in (44100,48000,88200,96000,192000):
        raw=array('f')
        for i in range(rate):
            t=i/rate
            a=.025 if t<.12 or t>.58 else .78
            x=a*(.8*sin(2*pi*180*t)+.2*sin(2*pi*2100*t))
            y=.5*a*sin(2*pi*250*t)
            z=.9*sin(2*pi*110*t) if t<.4 else 0.
            raw.extend((x,y,z,-z*.125))
        f=run/f'{rate}.f32';f.write_bytes(raw.tobytes())
        def add(name,bs=128,ctrl='',external=0):
            rows.append([name,f.name,rate,bs,external,settings+'|'+ctrl,'x'])
        add('base'+str(rate),128,'Then=0|Memory=0.5|Bias=0.5')
        add('vary'+str(rate),-1024,'Then=0|Memory=0.5|Bias=0.5')
        add('ext'+str(rate),17,'Then=1|Memory=1|Bias=1|External=1|Link Mode=0.75|Limiter=1',1)
        if rate==48000:
            for n,c in {'fast':'Memory=0|Then=0','slow':'Memory=1|Then=0','then':'Memory=0.5|Then=1','low':'Bias=0|Then=0','high':'Bias=1|Then=0','bypass':'Bypass=1','dry':'Mix=0|Then=0','dryThen':'Mix=0|Then=1','repeat':'Then=0|Memory=0.5|Bias=0.5'}.items():add(n,128,c)
            src=array('f', (v for j,v in enumerate(raw) if j%4<2))
    manifest=run/'ctrl.renders';write(manifest,rows)
    out=run/'control';test(out,manifest)
    got={}
    for name,_,fs,*_ in rows:
        sig=array('f');sig.frombytes((out/(name+'.f32')).read_bytes())
        if len(sig)!=2*fs or not all(map(isfinite,sig)):raise RuntimeError(f'{name}: short or nonfinite')
        got[name]=sig
    src=array("f",[0]*112)+src[:-112]
    def peak(a,b):return max(abs(v-w) for v,w in zip(a,b))
    def rms(sig):return 10*log10(max(1.e-24,mean(v*v for v in sig)))
    metrics={'finite_cases':len(rows),'block_max':max(peak(got['base'+str(fs)],got['vary'+str(fs)]) for fs in (44100,48000,88200,96000,192000)),
             'bypass_max':peak(src,got['bypass']),'dry_max':peak(src,got['dry']),'dry_then_max':peak(src,got['dryThen']),
             'repeat_max':peak(got['base48000'],got['repeat']),
             'memory_release_delta_db':rms(got['slow'][57600:86400])-rms(got['fast'][57600:86400]),
             'then_peak_difference':peak(got['base48000'],got['then']),'bias_peak_difference':peak(got['low'],got['high'])}
    issues=[k for k,v in metrics.items() if (k.endswith('_max') and v>1e-5) or (('difference' in k or 'delta' in k) and abs(v)<1e-6)]
    metrics['check']=issues
    (run/'smoke.json').write_text(json.dumps(metrics,indent=2))
    print('CTRL',metrics,flush=True)
    return issues
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--smoke',action='store_true');ap.add_argument('--bundle',type=Path,default=BUNDLE)
    args=ap.parse_args()
    if (HOST.parent/'Dist/Afterlight.vst3').exists():raise RuntimeError('Host sibling bundle would shadow release')
    if not HOST.is_file():raise FileNotFoundError(HOST)
    tag=datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S%fZ');run=QA/'runs'/tag
    bundle=QA/'app/Dist/Afterlight.vst3'
    source=args.bundle/BIN.parent/args.bundle.name
    digest=sha(source)
    (bundle/BIN).parent.mkdir(exist_ok=True,parents=True)
    shutil.copyfile(source,bundle/BIN)
    if sha(bundle/BIN)!=digest:raise RuntimeError('Copy mismatch')
    run.mkdir(parents=True)
    print('Run', run,'SHA256',digest,flush=True)
    (run/'info.json').write_text(json.dumps({'sha256':digest,'host':sha(HOST),'utc':tag,'source':str(args.bundle)},indent=2))
    issues=smoke(run)

    if sha(bundle/BIN)!=digest:raise RuntimeError('Bundle changed while running')
    if issues:raise SystemExit('Check '+str(issues))
if __name__=='__main__':main()


