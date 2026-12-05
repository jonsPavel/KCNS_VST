from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from hashlib import sha256
import json, os
os.chdir(Path(__file__).resolve().parent)
dist=Path('Dist')
run=Path('Tests/Native/runs/20261204T230641.340682Z')
inner='Chaos.vst3/Contents/x86_64-win/Chaos.vst3'
digest=sha256((dist/inner).read_bytes()).hexdigest()
assert digest==json.loads((run/'meta.json').read_text())['plugin_sha256']
assert digest in Path('Install-Chaos.cmd').read_text()
(dist/'Install-Chaos.cmd').write_bytes(Path('Install-Chaos.cmd').read_bytes())
assert 'SUCCESS' in Path('Tests/pluginval.log').read_text()
assert '47 tests passed, 0 tests failed' in Path('Tests/validator.txt').read_bytes().replace(b'\0',b'').decode(errors='ignore')
assert Path('pv.log').read_text().count('PASS:')>=3 and 'PASS 5/5' in Path('pv.log').read_text()
def pack(name,files):
    with ZipFile(dist/name,'w',ZIP_DEFLATED,compresslevel=7) as z:
        for f in sorted(set(map(Path,files))):
            assert f.is_file(), f
            z.write(f,f.relative_to(dist) if dist in f.parents else f)
    with ZipFile(dist/name) as z:
        assert not z.testzip()
        if inner in z.namelist(): assert sha256(z.read(inner)).hexdigest()==digest
        print(name,len(z.namelist()),(dist/name).stat().st_size)
docs=['README.md','Engineering.md','Bank/README.md','Demo/Free-Demo.csv','Demo/Free.csv']
demo=['Demo/'+n for n in ['Chaos-Demo.mid','patches.csv','README.md','metrics.json']]
pack('Chaos-Windows-x64.zip',docs+demo+[dist/inner,'Install-Chaos.cmd','Demo/Chaos-Demo.mp3','Bank/Rift.wav','Demo/Free-Demo.wav','Demo/Free-AB.wav','Demo/Chaos-Switch.wav',*Path('Previews/Rift').glob('*.png')])
pack('Chaos-Source.zip',docs+demo+['build.cmd','CMakeLists.txt','Tests/Preview.cpp','Tests/then.py','package.py','Tests/Chaos.csv','Tests/preview.cmd','pv.log','Tests/validator.txt','Tests/pluginval.log',*run.glob('*'),'Bank/explore.py','Bank/analysis.csv',*(x for x in Path('Source').glob('*') if x.name!='MarsScenes.h')]+[f for d in ('Demo','EngineTests','Tests/Native') for f in Path(d).glob('*') if f.suffix in ('.cpp','.py','.cmd','.md','.txt')])


