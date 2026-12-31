# dt.py <copy> <seconds>: the step of time the game uses in each frame, and the traveller's step
import sys,time; sys.path.insert(0,'.')
from procmem import *
import numpy as np
c=C(int(sys.argv[1])); clk=c.q(c.g+0x68); T=time.time(); last=None; R1=[]
while time.time()-T<float(sys.argv[2]):
    f=c.rd(c.b+0x3c94294,4)
    if f==last: time.sleep(.0004); continue
    last=f; R1.append((time.perf_counter()*1000,struct.unpack('<I',f)[0],c.f(clk+0xc)[0]*1000,*c.f(c.barn+0xc0,3)))
a=np.array(R1); d=a[:,2]; print('frames',len(a),'missed',int((np.diff(a[:,1])>1).sum()),'dt mean %.2f sd %.3f min %.1f max %.1f'%(d.mean(),d.std(),d.min(),d.max()))
print('dt histogram',dict(zip(*[x.tolist() for x in np.unique(np.round(d,0),return_counts=True)])))
g=np.diff(a[:,0]); print('real gap sd %.2f, over 25 ms: %d'%(g.std(),(g>25).sum()))
v=np.linalg.norm(np.diff(a[:,3:],axis=0),axis=1); i=v>1e-4; s=v[i]/np.median(v[i]) if i.any() else v; print('traveller step against the usual one: 1%% %.2f 50%% %.2f 99%% %.2f'%tuple(np.percentile(s,[1,50,99])) if i.any() else 'not walking')
