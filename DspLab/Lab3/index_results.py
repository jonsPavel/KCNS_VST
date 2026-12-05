"""Verify and preserve measured CSV summaries. Never replace a prior database."""
import os,hashlib,csv,sqlite3,re,math
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
tables={s:Path(s)/'summary.csv' for s in ('Audio','LiveVST','WASAPI','Stress','Memory','Lean','STFT','Convolution','Band')}
tables['Voices']=Path('Voices/runs/20261204T184623Z/summary.csv')
tables['Crossover']=tables['Voices'].with_name('crossover.csv')
dest=Path('lab3.sqlite')
if dest.exists():raise FileExistsError('Use a fresh directory for a new snapshot')
db=sqlite3.connect(dest)
with db:
 db.execute('CREATE TABLE sources(name TEXT PRIMARY KEY, path TEXT, sha256 TEXT, n INTEGER)')
 for t,p in tables.items():
    with p.open(encoding='utf-8-sig') as f:r=csv.reader(f);keys=next(r);rows=list(r)
    assert rows and all(len(x)==len(keys) for x in rows)
    assert all(re.fullmatch('[A-Za-z0-9_]+',k) for k in keys)
    def typ(vals):
        try:
            for x in vals:
                if x and not math.isfinite(float(x)):return 'TEXT'
            return 'NUMERIC'
        except ValueError:return 'TEXT'
    fields=','.join('"'+k+'" '+typ(v) for k,v in zip(keys,zip(*rows)))
    db.execute(f'CREATE TABLE r_{t} ({fields})')
    db.executemany(f'INSERT INTO r_{t} VALUES ('+','.join('?'*len(keys))+')',[[v or None for v in row] for row in rows])
    db.execute('INSERT INTO sources VALUES(?,?,?,?)',(t,p.as_posix(),hashlib.sha256(p.read_bytes()).hexdigest(),len(rows)))
 assert db.execute('SELECT sum(measured_blocks),sum(late) FROM r_stress').fetchone()==(6300000,0)
 assert db.execute('SELECT sum(callbacks),sum(dsp_over_frame_period),sum(zero_padding) FROM r_livevst').fetchone()==(2982,0,0)
 assert db.execute('SELECT sum(blocks) FROM r_convolution').fetchone()==(1134000,)
 assert db.execute('SELECT sum(stft_frames) FROM r_stft').fetchone()==(576000,)
 assert db.execute('SELECT count(*) FROM r_band').fetchone()==(48,)
 assert db.execute('SELECT private_saved_kib FROM r_lean WHERE instances=64').fetchone()==(33520,)
 assert db.execute('PRAGMA integrity_check').fetchone()==('ok',)
print(db.execute('SELECT count(*),sum(n) FROM sources').fetchone())
db.close()
