"""points.py <copy>: which points of which robe hop: how often, how far, where in the cloth (row = u, column = v) and which other cloth or body is near"""
import sys,time,struct
import numpy as np
from procmem import *
from jerk import piece
n=int(sys.argv[1]); c=C(n); cl=c.q(c.g+0x108); t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); sl=[int(x,16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)',t)[-1]]
for nm,d,e in [('me',c.barn+0xb0,2)]+[('friend%d'%i,x,4) for i,x in enumerate(sl)]:
    a,m=piece(c,cl,d,e) or (0,0)
    if not m: continue
    A=[]; last=None; end=time.time()+3
    while time.time()<end:
        f=c.rd(c.b+0x3c94294,4)
        if f==last: time.sleep(.0004); continue
        last=f; time.sleep(.005); A.append(np.frombuffer(c.rd(cl+0x2a0080+a*16,16*m),'<f4').reshape(-1,4)[:,:3])
    A=np.array(A); s=np.linalg.norm(np.diff(A,axis=0),axis=2); uv=np.frombuffer(c.rd(cl+0x378080+a*8,8*m),'<f4').reshape(-1,2); p=np.array(c.f(d+0x10,3))
    b=np.where(s.max(0)>.02)[0]; print(nm,'points',m,'hopping',len(b),'colour?')
    for i in b[np.argsort(-s.max(0)[b])][:9]: 
        x=A[:,i]-p; print('  %3d uv %.2f %.2f hop max %.0f mm, frames hopping %d of %d, two places %s | %s'%(i,*uv[i],1000*s[:,i].max(),(s[:,i]>.02).sum(),len(s),np.round(x[s[:,i].argmax()],3),np.round(x[s[:,i].argmax()+1],3)))
