from pathlib import Path
import csv,datetime,hashlib,os,random,shutil,subprocess as sp,statistics as st
root=Path(__file__).resolve().parent
os.chdir(root)
plugin=(root/'../../Lab2/Host/release/AiLab_artefacts/Release/VST3/AiLab.vst3').resolve(strict=True)
exe=root/'probe.exe'
out=root/'runs'/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
out.mkdir(parents=True)
print(out,flush=True)
sp.run(['cmd','/c','build.cmd'],check=True)
binary=next(plugin.rglob('*.vst3'))
(out/'plugin.sha256').write_text(hashlib.sha256(binary.read_bytes()).hexdigest()+'\n')
env=dict(os.environ)
env.pop('AIVST_TEST_LOG',None)
data={}
stages=['base','load_scan','initialized','active','processed','released','unloaded']
rng=random.Random(448)
checks=[]
with (out/'raw.csv').open('w',newline='') as f:
    writer=csv.writer(f)
    writer.writerow('pass,instances,stage,private_bytes,working_set,step_ms,normalized_check'.split(','))
    for rep in range(1,8):
        order=[1,16,64];rng.shuffle(order)
        for n in order:
            lines=sp.check_output([exe,plugin,str(n)],env=env,text=True,timeout=30).splitlines()
            rows=list(csv.reader(lines))
            assert [x[0] for x in rows]==stages
            for stage,private,ws,ms,check in rows:
                writer.writerow([rep,n,stage,private,ws,ms,check])
                data[rep,n,stage]=(int(private),int(ws),float(ms))
                checks.append(float(check))
assert max(checks)-min(checks)<1e-7 and min(checks)>0
with (out/'summary.csv').open('w',newline='') as f:
    w=csv.writer(f);w.writerow('stage,instances,delta_private_kib,delta_ws_kib,step_ms,private_kib_per_added,ws_kib_per_added,private_kib_per_added_min,private_kib_per_added_max'.split(','))
    for s in stages[1:]:
        for n in [1,16,64]:
            def change(r,num,j):
                return (data[r,num,s][j]-data[r,num,'base'][j])/1024
            cols=[[change(i,n,j) for i in range(1,8)] for j in range(2)]
            ms=[data[i,n,s][2] for i in range(1,8)]
            marginal=['']*4
            if s in ('initialized','active','processed') and n>1:
                d=[[(change(i,n,j)-change(i,1,j))/(n-1) for i in range(1,8)] for j in range(2)]
                marginal=[round(x,3) for x in (st.median(d[0]),st.median(d[1]),min(d[0]),max(d[0]))]
            w.writerow([s,n,*[round(st.median(x),4) for x in [*cols,ms]],*marginal])
if not (root/'summary.csv').exists():shutil.copy2(out/'summary.csv',root/'summary.csv')
print((out/'summary.csv').read_text())
