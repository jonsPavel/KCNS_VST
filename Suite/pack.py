from pathlib import Path as P
import zipfile,hashlib
with zipfile.ZipFile('KillingCNS-Windows-x64.zip','w',8) as z:
 for file in ('Install.cmd','Undo.cmd','KillingCNS.ps1','Readme-RU.txt'):z.write(file)
 for n,pic,clip in [('Chaos','Rift/Rift.png','Chaos-Switch.wav'),('Stars','Stars.png','Stars-Switch.mp3'),('Landing','Then.png','Switch.wav')]:
  f=P(f'{n}.vst3/Contents/x86_64-win/{n}.vst3')
  assert hashlib.sha256(f.read_bytes()).hexdigest() in P('KillingCNS.ps1').read_text('utf8')
  z.write(f)
  d=P('..')/n
  z.write(P('../References')/n/'RU1.png','Preview/'+n+'.png')
  z.write(d/'Demo'/clip,'Listen/'+n+P(clip).suffix)
  z.write(d/'README.md','Docs/'+n+'.md')
 z.write('../Shared/VisualLanguage.md','Docs/VisualLanguage.md')
 z.write('../Measures/Measures.md','Docs/Measures.md')
 z.write('../Landing/Tests/influence.csv','Docs/Landing.csv')
with zipfile.ZipFile('KillingCNS-Windows-x64.zip') as z:
 assert z.testzip() is None
 print(z.namelist())
