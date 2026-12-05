import numpy as np
a=np.memmap("build/map.f32",dtype='<f4',mode='r',shape=(2,8,2,12,5,150,2,320))
def norm(x):return x/(np.linalg.norm(x,axis=-1,keepdims=True)+1e-12)
def distance(x):
 x=norm(x)
 return .5*(np.linalg.norm(np.diff(x,axis=1),axis=-1).mean(1)+np.linalg.norm(x[:,0]-x[:,-1],axis=-1))
def score(z):
 m=z.mean(-2)
 env=np.sqrt((m*m).mean(-1))
 spec=abs(np.fft.rfft(m*np.hanning(320))).mean(-2)
 width=np.sqrt(np.mean(np.diff(z,axis=-2)**2,axis=(-1,-2,-3)))/(np.sqrt(np.mean(z*z,axis=(-1,-2,-3)))+1e-9)
 return distance(env)*.43+distance(spec)*.47+.1*np.ptp(width,axis=1)
d=np.array([score(z) for z in a.reshape(-1,12,5,150,2,320)]).reshape(2,8,2,12)
rank=lambda x:(np.median(x,axis=0)+np.percentile(x,90,axis=0))/2
r=rank(d.reshape(-1,12))
print(r)
np.savetxt('Tests/influence.csv',np.vstack([r,d.mean(2).reshape(16,12)]),delimiter=',',header='beat,metal,noise,bend,pulse,drift,attack,release,tone,drive,echo,space')
with open('Source/Scale.inc','w') as out:
 print('static constexpr float radius[]={'+','.join(map(str,np.round(14+15*np.sqrt((r-r.min())/(r.max()-r.min())),1)))+',18};',file=out)
 print('static constexpr float weight[][12]={',file=out)
 for row in d.mean(2).reshape(-1,12):
  print('{'+','.join('%.3ff'%x for x in np.clip(row/np.percentile(row,90),0,1))+'},',file=out)
 print('};',file=out)
