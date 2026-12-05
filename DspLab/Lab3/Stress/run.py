"""Reproduce the offline VST3 stress pass. No audio device, no sound playback."""
from pathlib import Path
import os,csv,sys,subprocess as sp,hashlib,datetime as dt,random,tempfile
base=Path(__file__).resolve().parent
os.chdir(base)
if '--reuse' not in sys.argv:sp.run(['cmd','/c','build.cmd'],check=True)
plug=(base/'../../Lab2/Host/release/AiLab_artefacts/Release/VST3/AiLab.vst3').resolve(strict=True)
binary=next(plug.rglob('*.vst3'))
dest=base/'runs'/dt.datetime.now(dt.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
dest.mkdir(parents=True)
(dest/'plugin.sha256').write_text(hashlib.sha256(binary.read_bytes()).hexdigest()+'  '+binary.name)
print(dest,flush=True)
names='baseline variable inplace dense impulse nan inf stable64 dense64 flush guarded64 clean_pair clean_reference'.split()
fields='rate,scenario,mode,blocks,zero_calls,invalid_l,invalid_r,invalid_post_reset,peak_index,last_ge_minus120,last_nonzero,declared_tail,max_after_tail,p50_us,p99_us,p999_us,max_us,late'.split(',')
more='test,backend,measured_blocks,sha256,same_as_ref,checked_modes,first_last_different'.split(',')
data=[]
for rate in [44100,48000,96000]:
    for scenario in [0,1,2,3,4,5,6,9,12,11,7,8,10]:
        for mode in ([0] if scenario in [3,9,8] else [0,1,2]):
            data.append((rate,scenario,mode))
fixed=[j for j in data if j[1] not in [7,8,10]]
timed=[j for j in data if j[1] in [7,8,10]]
seed=int(sys.argv[sys.argv.index('--seed')+1]) if '--seed' in sys.argv else 1
random.Random(seed).shuffle(timed)
(dest/'seed.txt').write_text(str(seed))
refs={}
with (dest/'summary.csv').open('w',newline='') as f:
    w=csv.DictWriter(f,fieldnames=fields+more);w.writeheader()
    for rate,scenario,mode in fixed+timed:
        with tempfile.TemporaryDirectory(dir=dest) as wd:
            env=dict(os.environ);env.pop('AIVST_TEST_LOG',None)
            if scenario in (3,9):env['AIVST_TEST_LOG']=wd
            cmd=[base/'stress.exe',plug,str(rate),str(scenario),str(mode)]
            r=sp.run(cmd,env=env,cwd=wd,capture_output=True,text=True,timeout=20)
            if r.returncode:raise RuntimeError((cmd,r.returncode,r.stdout,r.stderr))
            values=r.stdout.strip().split(',')
            assert len(values)==len(fields),values
            row=dict(zip(fields,values))
            row.update(test=names[scenario],backend='rotating' if scenario in (3,8,9) else ['cpp','rust','hybrid'][mode])
            td=Path(wd)
            if scenario in [7,8,10]:
                row['measured_blocks']=100000
                assert int(row['blocks'])==101000
            else:
                for k in ['p50_us','p99_us','p999_us','max_us','late']:row[k]=''
            if scenario not in [4]:
                for k in ['peak_index','last_ge_minus120','last_nonzero','declared_tail','max_after_tail']:row[k]=''
            if scenario not in [5,6]:row['invalid_post_reset']=''
            if (td/'signal.bin').exists():
                h=hashlib.sha256((td/'signal.bin').read_bytes()).hexdigest()
                key=(rate,scenario in (11,12))
                if scenario in [0,12] and mode==0:refs[key]=h
                row.update(sha256=h,same_as_ref=int(h==refs[key]))
                assert row['same_as_ref']==1,row
            if scenario in (3,9):
                logs=list(td.glob('*.csv'));assert len(logs)==1
                with logs[0].open() as stream:events=list(csv.DictReader(stream))
                assert len(events)==int(row['blocks'])
                different=0
                for i,ev in enumerate(events):
                    n=int(ev['frames'])
                    last=((i+2*(min(n,15)-1))%3) if scenario==3 else ((i//16+1)%3)
                    if scenario==3 and last!=i%3:different+=1
                    assert int(ev['mode'])==last,(i,ev,last)
                row.update(checked_modes=len(events),first_last_different=different)
            w.writerow(row);f.flush()
print('Validated',len(data),'cases, timed blocks',len(timed)*100000)

