"""Compare the reproducible Matrix.inc runs from two JUCE checks."""
import sys, statistics
from pathlib import Path

def rows(path):
    out={}
    for line in Path(path).read_text(encoding="utf8").splitlines():
        if line.startswith("matrix role="):
            tokens=line.split()
            for entry in tokens[3:6]:
                depth,predict,measure,passed=map(float,entry.split("/"))
                key=tokens[1],tokens[2],depth
                assert key not in out
                out[key]=predict,measure,passed
    assert len(out)==72
    return out

a,b=map(rows,sys.argv[1:3])
assert a.keys()==b.keys()
assert all(a[k][1:]==b[k][1:] for k in a)
assert all(a[k]==b[k] for k in a if k[0]!="role=6")
for role in sorted({k[0] for k in a}):
    keys=[k for k in a if k[0]==role]
    errors=[[abs(run[k][0]-run[k][1]) for k in keys] for run in (a,b)]
    print(role,"n",len(keys),"MAE",*map(statistics.mean,errors),"max",*map(max,errors),
          "improved",sum(y<x for x,y in zip(*errors)))
    if role=="role=6":
        assert statistics.mean(errors[1])<statistics.mean(errors[0])
print("PASS unchanged measurements, verdicts and non-bass forecasts")
