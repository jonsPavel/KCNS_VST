"""Append new summaries to separate local SQLite tables without replacing prior measurements."""
import csv,hashlib,sqlite3,re,os
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
db=sqlite3.connect('lab2.sqlite')
with db:
    db.execute('CREATE TABLE IF NOT EXISTS sources(path TEXT,sha256 TEXT,rows INTEGER,PRIMARY KEY(path,sha256))')
    for section in ('FFT','Drive','Threads','Neural','Native','Graph','Host'):
        for file in sorted(Path(section).glob('runs/*/summary.csv')) if section!='Host' else [Path('Host/gui.csv')]:
            key=file.as_posix()
            digest=hashlib.sha256(file.read_bytes()).hexdigest()
            if db.execute('SELECT 1 FROM sources WHERE path=? AND sha256=?',(key,digest)).fetchone():continue
            with file.open(encoding='utf-8-sig') as f:reader=csv.reader(f); cols=next(reader);rows=list(reader)
            assert rows and all(re.fullmatch(r'[A-Za-z0-9_]+',k) for k in cols)
            assert all(len(row)==len(cols) for row in rows)
            types=['TEXT' if k in ('mode','library','model','device','graph','hash','redraw','checksum') else 'NUMERIC' for k in cols]
            fields=','.join('"'+c+'" '+t for c,t in zip(cols,types))
            table='results_'+section.lower()
            db.execute(f'CREATE TABLE IF NOT EXISTS {table} (source TEXT,sha256 TEXT,{fields})')
            db.executemany(f'INSERT INTO {table} VALUES ('+','.join('?'*(len(cols)+2))+')',[(key,digest,*r) for r in rows])
            db.execute('INSERT INTO sources VALUES(?,?,?)',(key,digest,len(rows)))
assert db.execute('PRAGMA integrity_check').fetchone()[0]=='ok'
print(db.execute('SELECT path,rows FROM sources').fetchall())
db.close()
