"""From a clean 0.12.1 source tree and this tree, reproduce both comparisons."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess as sp, sys, os
here=Path(__file__).resolve().parent
old=Path(sys.argv[1]).resolve()
new=here.parents[1]
out=Path.cwd()
def run(args,log=None):
    if log:
        with open(out/log,'w') as f: sp.run(args,cwd=work,check=True,stdout=f)
    else:sp.run(args,cwd=work,check=True)
def compile_test(root,src,defines):
    if os.name=='nt':
        run(['cl','/nologo','/std:c++20','/O2','/EHsc','/utf-8','/I'+str(root/'Source'),*['/D'+v for v in defines],src,'/Fe:check.exe'])
        return work/'check.exe'
    run(['g++','-std=c++20','-O2','-I'+str(root/'Source'),*['-D'+v for v in defines],src,'-o','check'])
    return work/'check'
with TemporaryDirectory() as tmp:
    work=Path(tmp)
    for version,root in [('1',old),('2',new)]:
        exe=compile_test(root,here/'Stability.cpp',['STABLE'] if version=='2' else [])
        run([exe],'012'+version+'.log')
        exe=compile_test(root,here.parent/'Core/Check.cpp',['UPDATED'])
        for probe in ['regular','silent','noisy']:
            args=[] if probe=='regular' else [probe]
            run([exe,probe+version+'.raw',*args],probe+version+'.csv')
    run([sys.executable,here/'listen.py',work,out/'Tenement-Trim-0122.wav'],'listen.log')
    run([sys.executable,here.parent/'Core/render.py','regular1.raw','regular2.raw',out/'Tenement-Balance-0122.wav'],'report.txt')
