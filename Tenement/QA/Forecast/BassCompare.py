"""Compare --bass logs generated from identical BassLines.inc inputs."""
import statistics, sys
from pathlib import Path

def read(path):
    rows={}
    for line in Path(path).read_text(encoding="utf8").splitlines():
        if not line.startswith("bass release="):
            continue
        _,release,case,*data=line.split()
        for part in data[:3]:
            depth,risk,actual,passed=map(float,part.split("/"))
            key=int(case.split("=")[1]),depth
            assert key not in rows
            rows[key]=(abs(actual-risk),actual,passed,release,*data[3:])
    assert len(rows)==36
    return rows

a,b=map(read,sys.argv[1:3])
assert a.keys()==b.keys() and all(a[k][1:4]==b[k][1:4] for k in a)
for group in (range(12),range(4),range(4,8),range(8,12),(5,6,7,9,10,11)):
    keys=[k for k in a if k[0] in group]
    old,new=([r[k][0] for k in keys] for r in (a,b))
    print(group,len(keys),"MAE",statistics.mean(old),statistics.mean(new),"max",max(old),max(new),
          "better",sum(x>y for x,y in zip(old,new)),"worse",sum(x<y for x,y in zip(old,new)))
for i in range(12):
    k=next(k for k in a if k[0]==i)
    print(i,a[k][4:],b[k][4:],round(sum(b[q][0]-a[q][0] for q in a if q[0]==i)/3,7))
print("PASS identical measured scores and pass flags")
