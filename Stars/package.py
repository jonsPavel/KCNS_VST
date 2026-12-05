from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
from hashlib import sha256
import json,shutil,os
os.chdir(Path(__file__).resolve().parent)
dist=Path('Dist');dist.mkdir(exist_ok=True)
inner=Path('Stars.vst3/Contents/x86_64-win/Stars.vst3')
src=Path('build/Stars_artefacts/Release/VST3')/inner
digest=sha256(src.read_bytes()).hexdigest()
assert digest==json.loads(Path('Demo/demo.json').read_text(encoding='utf8'))['plugin']
assert digest in Path('Install-Stars.cmd').read_text()
assert 'PASS: 48' in Path('pv.log').read_text(encoding='utf8', errors='replace') and 'SUCCESS' in Path('Tests/pluginval.log').read_text(encoding='utf8',errors='replace')
assert '47 tests passed, 0 tests failed' in Path('Tests/validator.txt').read_bytes().replace(b'\0',b'').decode(errors='ignore')
for row in Path('Study/headers.sha256').read_text().splitlines():
    h,f=row.split();assert sha256((Path('Study')/f).read_bytes()).hexdigest()==h
(dist/inner).parent.mkdir(exist_ok=True,parents=True)
shutil.copyfile(src,dist/inner)
shutil.copyfile('Install-Stars.cmd',dist/'Install-Stars.cmd')
def pack(name,files):
    with ZipFile(dist/name,'w',ZIP_DEFLATED) as z:
        for f in sorted(set(map(Path,files))):z.write(f,f.relative_to(dist) if dist in f.parents else f)
    with ZipFile(dist/name) as z:
        assert not z.testzip()
        print(name,len(z.namelist()),(dist/name).stat().st_size)
docs=['README.md','Bank.md','Study/README.md','Study/summary.csv','Demo/demo.json']
pack('Stars-Windows-x64.zip',docs+[dist/inner,'Install-Stars.cmd',*Path('Previews').glob('*.png'),*Path('Demo').glob('*.mp3')])
pack('Stars-Source.zip',docs+['build.cmd','package.py','CMakeLists.txt','Install-Stars.cmd','pv.log','Demo/demo.py','Demo/patches.csv']+[x for d in ['Source','Tests','Study'] for x in Path(d).glob('*') if x.is_file() and x.suffix not in {'.obj','.exe','.pdb'}])

