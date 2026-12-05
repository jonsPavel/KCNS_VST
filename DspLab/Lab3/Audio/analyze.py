import csv,math,statistics,sys
from pathlib import Path
def q(a,p):
 return sorted(a)[math.ceil(len(a)*p)-1]
source=Path(sys.argv[1])
dest=source.with_name(source.stem+'_summary.csv') if len(sys.argv)==2 else Path(sys.argv[2])
with source.open() as f:r=list(csv.DictReader(f))
assert len(r)>100 and len(set(x['index'] for x in r))==len(r)
with dest.open('x',newline='') as f:
 w=csv.writer(f)
 w.writerow('driver,rate,frames,instances,callbacks,p50_us,p99_us,max_us,deadline_us,p99_percent,late,interval_p50_us,interval_p99_us,interval_max_us,interval_gt_1p5,driver_output_samples,overload_notifications,resync_notifications'.split(','))
 for k in [1,16]:
    a=[x for x in r if int(x['instances'])==k][32:]
    assert len(a)>12 and all(math.isfinite(float(x['probe'])) for x in a) and max(abs(float(x['probe'])) for x in a)>0
    x=a[0];rate=int(x['rate']);n=int(x['frames']);budget=n*1e6/rate
    d=[float(x['us']) for x in a];iv=[float(x['interval_us']) for x in a]
    row=[source.stem,rate,n,k,len(d),q(d,.5),q(d,.99),max(d),round(budget,3),round(q(d,.99)*100/budget,3),sum(t>budget for t in d),q(iv,.5),q(iv,.99),max(iv),sum(t>budget*1.5 for t in iv),x['reported_output_samples'],x['overloads'],x['resync']]
    print(row);w.writerow(row)
