import csv, datetime, hashlib, itertools, os, random, statistics, subprocess
from pathlib import Path
base = Path(__file__).resolve().parent
plugin = (base/'../Host/release/AiLab_artefacts/Release/VST3/AiLab.vst3').resolve(strict=True)
out = base/'runs'/datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
out.mkdir(parents=True)
print(out,flush=True)
binary = next(plugin.rglob('*.vst3')) if plugin.is_dir() else plugin
(out/'plugin.sha256').write_text(hashlib.sha256(binary.read_bytes()).hexdigest()+'  '+binary.name+'\n')
keys='pass,rate,frames,mode,blocks,p50_us,p99_us,max_us,late,latency_samples,rms,dsp_p50_us,dsp_p99_us,mode_rows,output_sha256'.split(',')
groups={}
rng=random.Random(4422)
with (out/'raw.csv').open('w',newline='') as f:
    writer=csv.writer(f)
    writer.writerow(keys)
    for rep in range(1,4):
        jobs=list(itertools.product([48000,96000],[64,128,512],range(3)))
        rng.shuffle(jobs)
        for rate,n,m in jobs:
            log=out/f'p{rep}_{rate}_{n}_{m}'
            log.mkdir()
            data=subprocess.check_output([base/'native.exe',plugin,str(rate),str(n),str(m)],env=dict(os.environ,AIVST_TEST_LOG=str(log)),cwd=out,text=True,timeout=15).strip().split(',')
            assert list(map(int,data[:4]))==[rate,n,m,4000]
            [file]=log.glob('*.csv')
            with file.open() as h: records=list(csv.DictReader(h))
            assert len(records)==4256 and all(int(a['mode'])==m and int(a['frames'])==n for a in records)
            ticks=sorted(1e6*int(a['ticks'])/int(a['hz']) for a in records[256:])
            buf=out/'output.f32'
            assert buf.stat().st_size==4256*n*8
            digest=hashlib.sha256(buf.read_bytes()).hexdigest()
            buf.unlink()
            row=[rep,*data,ticks[1999],ticks[3959],len(records),digest]
            writer.writerow(row)
            f.flush()
            groups.setdefault((rate,n,m),[]).append(dict(zip(keys,row)))
        print('Pass',rep,flush=True)
with (out/'summary.csv').open('w',newline='') as f:
    writer=csv.writer(f)
    writer.writerow(['rate','frames','mode','blocks','p50_us','p99_us','max_us','late','dsp_p50_us','dsp_p99_us','latency_samples','verified_rows','output_equal'])
    for (rate,n,m),g in sorted(groups.items()):
        hashes={x['output_sha256'] for mode in range(3) for x in groups[(rate,n,mode)]}
        assert len(hashes)==1 and len(g)==3
        med=lambda key:statistics.median(float(x[key]) for x in g)
        writer.writerow([rate,n,['cpp','rust','hybrid'][m],12000,med('p50_us'),med('p99_us'),max(float(x['max_us']) for x in g),sum(int(x['late']) for x in g),med('dsp_p50_us'),med('dsp_p99_us'),med('latency_samples'),sum(x['mode_rows'] for x in g),1])
print('Verified',out/'summary.csv')
