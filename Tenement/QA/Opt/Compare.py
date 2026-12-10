"""Compare scores and decisions before/after accumulation changes.
Usage: python QA/Opt/Compare.py old-check.log new-check.log old-bass.log new-bass.log
"""
import math
import sys
from pathlib import Path

def rows(path, category):
    result = {}
    for line in Path(path).read_text(encoding='utf8').splitlines():
        if not line.startswith(category + ' '):
            continue
        tag, role, case, *data = line.split()
        for value in data[:3]:
            depth, forecast, actual, passed = map(float, value.split('/'))
            key = role, case, depth
            assert key not in result and math.isfinite(forecast) and math.isfinite(actual)
            assert len(data) == 5 and data[3].startswith('predicted=') and data[4].startswith('winner=')
            result[key] = forecast, actual, passed, data[3], data[4]
    return result

def compare(category, count, old, new):
    a, b = rows(old, category), rows(new, category)
    assert len(a) == count and a.keys() == b.keys()
    assert all(a[k][2:] == b[k][2:] for k in a)
    for i, name in enumerate(('forecast', 'measured')):
        delta = [abs(a[k][i]-b[k][i]) for k in a]
        print(category, name, count, 'max_delta', max(delta), 'changed', sum(d != 0 for d in delta))
        # Strictly below 1% of the 0.002 review tolerance on these short cases.
        assert max(delta) < .00002
    errors = [abs(p-q) for p,q,*_ in b.values()]
    print(category, 'MAE', sum(errors)/len(errors), 'worst', max(errors),
          'above_0.002', sum(e > .002 for e in errors))
    for group in sorted({key[0] for key in b}):
        subset = [abs(p-q) for (role,_,_), (p,q,*_) in b.items() if role == group]
        print(group, len(subset), 'MAE', sum(subset)/len(subset), 'worst', max(subset),
              'above_0.002', sum(e > .002 for e in subset))
    # A common forecast offset cancels in the comparison between two depths.
    groups = {}
    for (role, case, depth), (p,q,*_) in b.items():
        groups.setdefault((role, case), []).append(p-q)
    assert all(len(v) == 3 for v in groups.values())
    spreads = [max(v)-min(v) for v in groups.values()]
    print(category, 'scenes', len(groups), 'max_pair_error', max(spreads),
          'scenes_above_0.002', sum(e > .002 for e in spreads))
    print('PASS', category, 'same depths, pass flags, predictions and winners')

if __name__ == '__main__':
    compare('matrix', 72, *sys.argv[1:3])
    compare('bass', 36, *sys.argv[3:5])
