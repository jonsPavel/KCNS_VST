from pathlib import Path
import hashlib,zipfile,re
p=Path('README.md')
p.write_text(p.read_text(encoding='utf8').replace('«Гул» → «Шахта лифта» через соответствующую ветку','«Гул» → «Дрейф» → «Шахта лифта»'),encoding='utf8')
binary=next(Path('Dist').rglob('x86_64-win/Landing.vst3'))
sha=hashlib.sha256(binary.read_bytes()).hexdigest()
cmd=re.sub('[a-f0-9]{64}',sha,Path('../Prism/Install-Prism.cmd').read_text().replace('Prism','Landing'))
assert sha in cmd and 'Prism' not in cmd
Path('Install-Landing.cmd').write_text(cmd,encoding='ascii')
with zipfile.ZipFile('Dist/Landing-Windows-x64.zip','w',8) as z:
 z.write(binary,binary.relative_to('Dist'))
 for pat in ['Install-Landing.cmd','*.md','Demo/*wav','Previews/*png','Tests/*','Source/*','build.cmd','CMakeLists.txt']:
  for f in Path('.').glob(pat):
   if f.stat().st_size:z.write(f,f.as_posix())
with zipfile.ZipFile('Dist/Landing-Windows-x64.zip') as z:
 assert z.testzip() is None and hashlib.sha256(z.read(binary.relative_to('Dist').as_posix())).hexdigest()==sha
 print(len(z.namelist()),sha)

