"""Isolate the first (48 <-> 96 kHz) half-band filter. Offline, double precision."""
import csv, os, sys
from pathlib import Path
import numpy as np
from scipy.signal import firwin, upfirdn, freqz

os.chdir(Path(__file__).resolve().parent)
dest=Path(sys.argv[1])
N=16384
def design(taps,beta):
    h=firwin(taps,.5,window=('kaiser',beta),scale=False)
    h[::2]=0; h[taps//2]=.5
    h[1::2]*=.5/h[1::2].sum()
    return h
def db(y):return round(float(20*np.log10(max(abs(y),1e-16))),4)
rows=[]
for length,beta in [(33,8),(65,8),(97,8),(129,8),(129,11)]:
    first=design(length,beta)
    for depth in [2,3]:
        filters=[first]+[design(65,8)]*(depth-1)
        for bin_id in [3121,5443]:
            x=.8*np.sin(2*np.pi*bin_id*np.arange(N)/N)
            v=np.tile(x,2)
            for h in filters:v=upfirdn(2*h,v,up=2)
            v=np.tanh(3.5*v)
            for h in filters[::-1]:v=upfirdn(h,v,down=2)
            a=np.abs(np.fft.rfft(v[N:2*N]))
            fund=a[bin_id];a[::bin_id]=0;a[-1]/=np.sqrt(2)
            delay=sum((len(h)-1)//(2**(i+1)) for i,h in enumerate(filters))
            f0=bin_id*48000/N
            f,response=freqz(first,worN=[20000.,3*f0],fs=96000.)
            rows.append(dict(taps_first=length,beta_first=beta,oversampling=2**depth,tone_hz=f0,
                             filter_delay_samples=delay,first_pass_20k_db=db(response[0]),
                             first_at_third_db=db(response[1]),peak_spur_hz=a.argmax()*48000/N,
                             residual_dbc=db(np.linalg.norm(a)/fund)))
with (dest/'filter_study.csv').open('x',newline='') as f:
    w=csv.DictWriter(f,fieldnames=rows[0]);w.writeheader();w.writerows(rows)
