"""Windows, Torch 2.8 cu128. CPU vs synchronous GPU including both transfers."""
from pathlib import Path
import csv, datetime, math, json, platform, time, statistics
import torch
from torch import nn

ROOT = Path(__file__).resolve().parent
STAMP = datetime.datetime.now(datetime.timezone.utc).strftime('%Y%m%dT%H%M%SZ')
WARM, N, PASSES = 100, 1000, 3
torch.manual_seed(1729)
torch.set_num_threads(1)
torch.set_num_interop_threads(1)
torch.backends.cuda.matmul.allow_tf32 = False
torch.backends.cudnn.allow_tf32 = False
assert torch.cuda.is_available(), 'CUDA device required for paired test'
device_name = torch.cuda.get_device_name(0)

def q(a, p):
    return sorted(a)[math.ceil(len(a) * p) - 1]

@torch.inference_mode()
def main():
    cpu = nn.Sequential(nn.Linear(16,32),nn.Tanh(),nn.Linear(32,16),nn.Tanh(),nn.Linear(16,1)).eval()
    import copy
    gpu = copy.deepcopy(cpu).to('cuda')
    out = ROOT/'runs'/STAMP
    out.mkdir(parents=True)
    meta = dict(stamp=STAMP, python=platform.python_version(), torch=torch.__version__,
                gpu=device_name, cuda=torch.version.cuda, parameters=sum(p.numel() for p in cpu.parameters()),
                seed=1729, cpu_threads=1, tf32=False, warmup=WARM, timed=N, passes=PASSES)
    (out/'meta.json').write_text(json.dumps(meta, indent=2))
    print(meta, flush=True)
    with (out/'timings.csv').open('w',newline='') as f, (out/'samples.csv').open('w',newline='') as fs:
        table=csv.writer(f)
        trace=csv.writer(fs)
        table.writerow('tracks,frames,device,run,count,p50_us,p95_us,p99_us,max_us,late48,p99_budget48_pct,max_abs'.split(','))
        trace.writerow(['tracks','frames','device','run','block','us'])
        for tracks,n in [(1,64),(32,64),(1,512),(32,512)]:
            shape=(2*tracks,n)
            data=torch.empty((16,*shape),pin_memory=True).uniform_(-0.8,0.8)
            inputs=list(data.unbind())
            history=torch.zeros((2*tracks,15))
            g_history=history.cuda()
            g_input=torch.empty(shape,device='cuda')
            result=torch.empty(shape,pin_memory=True)
            reference=torch.empty(shape)

            def apply(net,state,x):
                window=torch.cat((state,x),1)
                state.copy_(x[:,-15:])
                return net(window.unfold(1,16,1).contiguous()).squeeze(-1)

            def host(x):
                reference.copy_(apply(cpu,history,x))

            def card(x):
                g_input.copy_(x,non_blocking=True)
                result.copy_(apply(gpu,g_history,g_input),non_blocking=True)
                torch.cuda.synchronize()

            # Compare 16 consecutive blocks against the same input in a single call.
            whole=apply(cpu,torch.zeros_like(history),torch.cat(inputs,1))
            error=0.
            for i,x in enumerate(inputs):
                host(x)
                card(x)
                for value in (reference,result):
                    diff=(value-whole[:,i*n:(i+1)*n]).abs().max().item()
                    assert math.isfinite(diff) and diff < 1e-5, diff
                    error=max(error,diff)
            order=[('cpu',host),('cuda_roundtrip',card)]
            for run in range(1,PASSES+1):
                for name,func in order:
                    history.zero_()
                    g_history.zero_()
                    torch.cuda.synchronize()
                    for i in range(WARM):
                        func(inputs[i%16])
                    times=[]
                    for i in range(N):
                        x=inputs[(i+WARM)%16]
                        start=time.perf_counter_ns()
                        func(x)
                        times.append((time.perf_counter_ns()-start)/1000)
                    budget=n*1e6/48000
                    row=[tracks,n,name,run,N,q(times,.5),q(times,.95),q(times,.99),max(times),
                         sum(t>budget for t in times),q(times,.99)*100/budget,error]
                    table.writerow(row)
                    f.flush()
                    trace.writerows((tracks,n,name,run,i,t) for i,t in enumerate(times))
                    print(*row,flush=True)
                order.reverse()
    with (out/'timings.csv').open() as f:
        rows=list(csv.DictReader(f))
    with (out/'summary.csv').open('w',newline='') as f:
        w=csv.writer(f)
        w.writerow('tracks,frames,device,p50_us,p99_us,max_us,late48,p99_budget48_pct,max_abs'.split(','))
        for key in dict.fromkeys((r['tracks'],r['frames'],r['device']) for r in rows):
            group=[r for r in rows if (r['tracks'],r['frames'],r['device'])==key]
            assert len(group)==PASSES
            def agg(k,fn=statistics.median):
                return fn(float(r[k]) for r in group)
            w.writerow([*key,agg('p50_us'),agg('p99_us'),agg('max_us',max),int(agg('late48',sum)),
                        agg('p99_budget48_pct'),agg('max_abs',max)])
    assert len(rows)==24
    print('OK',out)

if __name__=='__main__':
    main()
