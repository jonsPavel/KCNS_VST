from pathlib import Path
import hashlib,urllib.request,zipfile,os
os.chdir(Path(__file__).parent)
Path('build').mkdir(exist_ok=True)
def fetch(name,link,sha,files=None):
    path=Path(name)
    if not path.exists():
        path.parent.mkdir(parents=True,exist_ok=True)
        urllib.request.urlretrieve(link,path)
    if hashlib.sha256(path.read_bytes()).hexdigest()!=sha.lower():
        raise RuntimeError("Unrecognized download: "+name)
    with zipfile.ZipFile(path) as z:
        z.extractall('build',members=files)
fetch('../deps/fftw.zip','https://www.fftw.org/pub/fftw/fftw-3.3.5-dll64.zip',
      'CFD88DC0E8D7001115EA79E069A2C695D52C8947F5B4F3B7AC54A192756F439F',
      ['libfftw3f-3.dll','libfftw3f-3.def','fftw3.h','COPYING','COPYRIGHT','README-WINDOWS'])
fetch('kfr-7.1.0.zip','https://codeload.github.com/kfrlib/kfr/zip/refs/tags/7.1.0',
      'AD75FB87D6C8258A04E5B8E90916D0C7CC30486DE93B05E3A18E87005374D68D')
