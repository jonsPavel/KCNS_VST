"""Read the metadata of one Pigments factory bank and aggregate .ffp folder counts only."""
from pathlib import Path
from collections import Counter
import re, json, struct, math
base=Path('C:/ProgramData/Arturia/Presets/Pigments/Factory/Factory')
types=Counter(); tags=Counter(); named=0; total=0
def meta(b):
    def integer():
        nonlocal b
        n,b=b.split(b' ',1)
        return int(n)
    def string():
        nonlocal b
        n=integer()
        assert 0<=n<=512 and b[n:n+1]==b' '
        x,b=b[:n],b[n+1:]
        return x.decode('utf8')
    assert string()=='serialization::archive'
    for _ in range(5):integer()
    title=string(); assert string()=='Factory'
    integer();string();kind=string()
    assert integer()==0 and integer()==0
    n=integer();assert 0<=n<=96 and integer()==0
    return title,kind,[string() for _ in range(n)]
for path in sorted(base.iterdir()):
    if not path.is_file():continue
    total+=1
    try:
        with path.open('rb') as f:title,k,t=meta(f.read(4096))
    except (ValueError,AssertionError,IndexError):continue
    types[k]+=1;tags.update(sorted(set(t)))
    named+=int(bool(k) and k.casefold() in title.casefold())
out={'Pigments':dict(files=total,parsed=sum(types.values()),type_in_title=named,types=types,top_tags=tags.most_common(15))}
for fx in ('Pro-C 2','Pro-Q 4','Pro-R 2'):
    root=Path.home()/'Documents/FabFilter/Presets'/fx
    folders=Counter();vectors=[]
    for f in sorted(root.rglob('*.ffp')):
        folders[f.relative_to(root).parts[0] if f.parent!=root else '.']+=1
        if fx=='Pro-C 2':
            with f.open('rb') as h:b=h.read(196)
            if b[:12]==struct.pack('<4sII',b'FC2p',2,46) and len(b)==196:
                x=struct.unpack_from('<46f',b,12)
                if all(map(math.isfinite,x)):vectors.append(x)
    out[fx]=dict(files=sum(folders.values()),folders=folders)
    if vectors:out[fx].update(fc2p46=len(vectors),variable_slots=sum(len(set(x))>1 for x in zip(*vectors)))
Path(__file__).with_name('catalog.json').write_text(json.dumps(out,ensure_ascii=False,indent=2),encoding='utf8')
print(out)

