from pathlib import Path
import datetime,csv,hashlib,random,os,subprocess as sp,statistics as st,shutil,tempfile
root=Path(__file__).resolve().parent
os.chdir(root)
rel='release/AiLab_artefacts/Release/VST3/AiLab.vst3'
paths={'instrumented':(root/'../../Lab2/Host'/rel).resolve(strict=True),'lean':(root/rel).resolve(strict=True)}
out=root/'runs'/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
out.mkdir(parents=True)
env=dict(os.environ)
env.pop('AIVST_TEST_LOG',None)
rng=random.Random(714)
probe=root/'../Memory/probe.exe'
data={}
with (out/'raw.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['pass','version','copies','private_kib','working_set_kib','probe'])
 for i in range(7):
    jobs=[(k,n) for k in paths for n in [1,16,64]];rng.shuffle(jobs)
    for k,n in jobs:
        a=sp.check_output([probe,paths[k],str(n)],env=env,text=True,timeout=30)
        marks={s:[int(p),int(r),float(v)] for s,p,r,ms,v in csv.reader(a.splitlines())}
        values=[(marks['processed'][j]-marks['base'][j])/1024 for j in [0,1]]
        data[k,n,i]=values
        w.writerow([i,k,n,*values,marks['processed'][2]])
with (out/'equivalence.csv').open('w',newline='') as f, tempfile.TemporaryDirectory(dir=out) as d:
 w=csv.writer(f);w.writerow(['mode','frames','rate','output_sha256'])
 for m in range(3):
    for n in (64,128,512):
        hashes=[]
        for path in paths.values():
            sp.check_output([(root/'../../Lab2/Native/native.exe').resolve(),path,'48000',str(n),str(m)],env=env,cwd=d,timeout=30)
            hashes.append(hashlib.sha256((Path(d)/'output.f32').read_bytes()).hexdigest())
        assert len(set(hashes))==1
        w.writerow([m,n,48000,hashes[0]])
with (out/'summary.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['instances','old_private_kib','lean_private_kib','old_ws_kib','lean_ws_kib','private_saved_kib','saved_percent'])
 for n in (1,16,64):
    values=[st.median(data[k,n,i][j] for i in range(7)) for j in range(2) for k in paths]
    delta=values[0]-values[1]
    w.writerow([n,*values,delta,round(delta*100/values[0],2)])
(out/'hashes.txt').write_text('\n'.join(k+' '+hashlib.sha256(next(path.rglob('*.vst3')).read_bytes()).hexdigest() for k,path in paths.items()))
if not Path('summary.csv').exists():shutil.copyfile(out/'summary.csv','summary.csv')
print(out,(out/'summary.csv').read_text())
