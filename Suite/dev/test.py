from pathlib import Path
import tempfile,subprocess,sys,zipfile
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from make import render,here,old,current,rel
with tempfile.TemporaryDirectory(dir=here/'dev') as tmp:
    t=Path(tmp)
    live=t/'isolated'/'VST3'
    for n in current:
        dest=t/rel(n)
        dest.parent.mkdir(parents=True)
        dest.write_bytes(n.encode())
    script=render(t).replace('[Environment]::GetFolderPath([Environment+SpecialFolder]::CommonProgramFiles)',"(Join-Path $PSScriptRoot 'isolated')")
    assert 'CommonProgramFiles' not in script
    path=t/'sandbox.ps1'
    path.write_text(script,encoding='utf-8-sig')
    def run(a='Install',valid=True):
        r=subprocess.run(['powershell.exe','-NoProfile','-ExecutionPolicy','RemoteSigned','-File',str(path),'-Action',a],capture_output=True)
        print(r.returncode,r.stdout.decode('cp866','replace')[:64],r.stderr.decode('cp866','replace')[:1000])
        assert (r.returncode==0)==valid
    run()
    run()
    run('Undo')
    assert not list(live.iterdir())
    for n in old:
        dest=live/rel(n)
        dest.parent.mkdir(parents=True)
        with zipfile.ZipFile(here.parent/'Backups'/'BeforeStars'/(n+'.zip')) as z:
            dest.write_bytes(z.read('Dist/'+rel(n)))
    before={p.relative_to(live):p.read_bytes() for p in live.rglob('*') if p.is_file()}
    fault=script.replace('foreach($n in $new.Keys){if((inspect $live', "throw 'Injected failure after activation'"+chr(10)+'   foreach($n in $new.Keys){if((inspect $live')
    assert fault!=script
    path.write_text(fault, encoding='utf-8-sig')
    run('Install',False)
    assert before=={p.relative_to(live):p.read_bytes() for p in live.rglob('*') if p.is_file()}
    path.write_text(script, encoding='utf-8-sig')
    run()
    assert not (live/'Prism.vst3').exists()
    for n in current:assert (live/rel(n)).read_bytes()==n.encode()
    (live/rel('Stars')).write_bytes(b'unknown')
    run('Undo',False)
    run('Install',False)
    (live/rel('Stars')).write_bytes(b'Stars')
    run('Undo')
    assert not (live/'Stars.vst3').exists()
    assert before=={p.relative_to(live):p.read_bytes() for p in live.rglob('*') if p.is_file()}
    print('PASS')


