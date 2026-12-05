"""Run offline tests against a real VST3 instrument; no DAW settings or audio devices are touched."""
from pathlib import Path
import csv,datetime as dt,hashlib,subprocess as sp,sys,os,json
root=Path(__file__).resolve().parent
os.chdir(root)
target=Path(sys.argv[1]).resolve(strict=True) if len(sys.argv)>1 else (root/'../../build/Chaos_artefacts/Release/VST3/Chaos.vst3').resolve(strict=True)
binary=target/'Contents/x86_64-win/Chaos.vst3' if target.is_dir() else target
assert binary.is_file(),binary
if not (root/'bin/check.exe').exists() or (root/'host.cpp').stat().st_mtime>(root/'bin/check.exe').stat().st_mtime:
    sp.run(['cmd','/c','build.cmd'],check=True)
out=root/'runs'/dt.datetime.now(dt.timezone.utc).strftime('%Y%m%dT%H%M%S.%fZ')
out.mkdir(parents=True)
print(out,flush=True)
meta={'plugin_sha256':hashlib.sha256(binary.read_bytes()).hexdigest(),'host_sha256':hashlib.sha256((root/'host.cpp').read_bytes()).hexdigest()}
(out/'meta.json').write_text(json.dumps(meta,indent=2))
with (out/'host.log').open('wb') as log:
    proc=sp.run([root/'bin/check.exe',target,*sys.argv[2:]],stdout=log,stderr=sp.STDOUT,cwd=out,timeout=240)
print((out/'host.log').read_text(errors='replace'),flush=True)
if proc.returncode:raise SystemExit(proc.returncode)
with (out/'checks.csv').open() as f:checks=list(csv.DictReader(f))
assert len(checks)==14
assert all(r['repeat_equal']==r['state_equal']==r['block127_equal']==r['offset_equal']==r['seed_diff']==r['pitch_diff']=='1' for r in checks)
meta['passed_signal_checks']=len(checks)
if (out/'timings.csv').exists():
    with (out/'attacks.csv').open() as f:attacks=list(csv.DictReader(f))
    assert len(attacks)==24
    meta['attack_blocks']=sum(int(r['blocks']) for r in attacks)
    meta['missed_attack_deadlines']=sum(int(r['late']) for r in attacks)
    meta['max_attack_p99_budget_pct']=max(float(r['p99_budget_pct']) for r in attacks)
    meta['attack_ceiling_hits']=sum(int(r['ceiling_hits']) for r in attacks)
    with (out/'timings.csv').open() as f:rows=list(csv.DictReader(f))
    assert len(rows)==72
    meta['measured_blocks']=sum(int(r['blocks']) for r in rows)
    meta['missed_deadlines']=sum(int(r['late']) for r in rows)
    meta['max_p99_budget_pct']=max(float(r['p99_budget_pct']) for r in rows)
    meta['min_note_peak']=min(float(r['peak']) for r in checks)
    meta['max_peak']=max(float(r['peak']) for r in rows)
    for r in rows:
        if r['sample_rate']=='48000' and r['frames']=='128' and r['voices'] in ['1','16']:
            print(r['mode'],r['voices'],r['p50_us'],r['p99_us'],r['late'])
(out/'meta.json').write_text(json.dumps(meta,indent=2))
print(meta,flush=True)
