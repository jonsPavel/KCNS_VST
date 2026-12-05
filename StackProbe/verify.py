import math as m,subprocess as sp,random,array,pathlib,json
def dump(seq):return array.array('d',seq).tobytes()
def render(x,rate):
 g=m.tan(m.pi*2200/rate);a=g/(1+g);z=0.
 for s in x:
  v=(m.tanh(2.7*s-.7*z)-z)*a
  y=z+v;z=y+v;yield y
rows=[]
for fs in [44100,48000,96000]:
 r=random.Random(42)
 x=[0.]*256+[1.]+[0.]*512+[m.sin(2*m.pi*440*i/fs) for i in range(8192)]+[m.sin(2*m.pi*12000*i/fs)*3 for i in range(8192)]+[r.uniform(-4,4) for _ in range(8192)]+[0.]*4096
 ref=list(render(x,fs))
 pathlib.Path('in.bin').write_bytes(dump(x))
 for tag,cmd in [('c',['./c.exe']),('cpp',['./cpp.exe']),('rs',['./rs.exe']),('cs',['dotnet','probe.dll'])]:
  prev=None
  for n in [1,32,64,127,512,1024]:
   sp.run(cmd+[str(fs),str(n)],check=True)
   out=pathlib.Path(tag+'.bin').read_bytes()
   y=array.array('d',out)
   assert len(y)==len(x) and all(map(m.isfinite,y)) and (prev is None or prev==out)
   prev=out; err=max(abs(s-t) for s,t in zip(ref,y));assert err<1e-12 and abs(y[-1])<1e-14
   rows.append(dict(rate=fs,block=n,impl=tag,error=err,samples=len(y)))
print(len(rows),len(x),{t:max(z['error'] for z in rows if z['impl']==t) for t in ('c','cpp','rs','cs')})
pathlib.Path('results.json').write_text(json.dumps(rows,indent=2))

