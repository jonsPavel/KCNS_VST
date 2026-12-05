"""Prepare project-local tools on Windows. No global installation."""
from pathlib import Path
import sys,os,subprocess as sp,urllib.request as u,hashlib,zipfile
os.chdir(Path(__file__).resolve().parent)
base=Path('deps')
base.mkdir(exist_ok=True)
if not (base/'tools/cmake/data/bin/cmake.exe').is_file():
    sp.run([sys.executable,'-m','pip','install','--target','deps/tools','cmake==3.31.6'],check=True)
if not (base/'daw/dawdreamer').is_dir():
    sp.run([sys.executable,'-m','pip','install','--target','deps/daw','--no-deps','--only-binary=:all:','dawdreamer==0.9.0'],check=True)
for key,url,sha in [
 ('juce','https://codeload.github.com/juce-framework/JUCE/zip/refs/tags/8.0.6','89E32F3D989D43E87BEC3BAC82BB6EA19E58D96B14853C41A8151071598BA613'),
 ('pluginval','https://github.com/Tracktion/pluginval/releases/download/v1.0.4/pluginval_Windows.zip','C08E61CE3B96DB41636F8EC7E76F4C7E2C13EBDAC7FA1B5A1F52B4F32EC715AB')]:
    f=base/(key+'.zip')
    if not f.exists():u.urlretrieve(url,f)
    assert hashlib.sha256(f.read_bytes()).hexdigest().upper()==sha
    if not (base/key).exists():
        with zipfile.ZipFile(f) as z:z.extractall(base/key)
print("Tools ready.")
