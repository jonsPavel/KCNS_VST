"""Run on Windows x64 AVX2. Python 3.11+, no external packages."""
import csv,sys,sqlite3,statistics as st,subprocess as sp,datetime as dt
import os,winreg,hashlib,shutil,json,platform
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
build=Path('build')
exe=build/'lab.exe'
if '--collect' not in sys.argv:
    sp.run(['cmd','/c','build.cmd'],check=True)
    with (build/'raw.csv').open('wb') as out,(build/'check.txt').open('wb') as err:
        sp.run([exe],stdout=out,stderr=err,check=True)
def read(path):
    with path.open() as f:
        return [{k:v if k in ('mode','task') else float(v) if '.' in v or 'e' in v else int(v)
                 for k,v in r.items()} for r in csv.DictReader(f)]
raw=read(build/'raw.csv')
assert len(raw)==378 and len(set((r['pass'],r['task'],r['mode'],r['frames'],r['copies']) for r in raw))==378
assert 'validation' in (build/'check.txt').read_text()
stamp=dt.datetime.now(dt.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
out=Path('runs')/stamp
out.mkdir(parents=True)
for name in ['raw.csv','check.txt','compile.log','versions.txt']:shutil.copy(build/name,out/name)
with (out/'memory.csv').open('w') as f:
    f.write('pass,task,mode,copies,state_bytes,private_delta,probe\n')
    for i in range(1,4):
        for k in range(1,10):
            for m in range(3 if k in (7,9) else 2):
                f.write(str(i)+','+sp.check_output([exe,str(k),str(m)],text=True))
mem=read(out/'memory.csv')
with winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE,r'HARDWARE\DESCRIPTION\System\CentralProcessor\0') as key:
    cpu=winreg.QueryValueEx(key,'ProcessorNameString')[0].strip()
files=['host.cpp','kernels.cpp','kernels.rs','build.cmd','run.py']
meta=dict(cpu=cpu,os=platform.platform(),utc=stamp,logical=os.cpu_count(),
          check=(out/'check.txt').read_text().strip(),rust=(out/'versions.txt').read_text().splitlines()[0],
          sha256={s:hashlib.sha256(Path(s).read_bytes()).hexdigest() for s in files})
(out/'meta.json').write_text(json.dumps(meta,indent=2))
db=sqlite3.connect('measurements.sqlite')
with db:
    db.execute('CREATE TABLE IF NOT EXISTS runs(id TEXT PRIMARY KEY, metadata TEXT)')
    db.execute('INSERT INTO runs VALUES (?,?)',(stamp,json.dumps(meta)))
    for table,rows in [('timings',raw),('memory',mem)]:
        fields=','.join(k+' '+('TEXT' if isinstance(v,str) else 'REAL' if isinstance(v,float) else 'INTEGER') for k,v in rows[0].items())
        db.execute(f'CREATE TABLE IF NOT EXISTS {table}(run_id TEXT,{fields})')
        db.executemany(f'INSERT INTO {table} VALUES ('+','.join('?'*(len(rows[0])+1))+')',
                       [(stamp,*r.values()) for r in rows])
db.close()
print(out)
for script in ['report.py']:
    if Path(script).exists():sp.run([sys.executable,script,str(out)],check=True)
