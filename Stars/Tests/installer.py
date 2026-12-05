from pathlib import Path
from hashlib import sha256
import re
p=Path('build/Stars_artefacts/Release/VST3/Stars.vst3/Contents/x86_64-win/Stars.vst3')
s=Path('../Prism/Install-Prism.cmd').read_text().replace('Prism','Stars').replace('$dest=Join-Path $root $rel;',"""$dest=Join-Path $root $rel; if(Test-Path -LiteralPath (Join-Path $root 'Prism.vst3')){throw 'Prism is installed. Use the suite upgrade to avoid duplicate IDs.'};""")
Path('Install-Stars.cmd').write_text(re.sub('[a-f0-9]{64}',sha256(p.read_bytes()).hexdigest(),s),encoding='ascii')
