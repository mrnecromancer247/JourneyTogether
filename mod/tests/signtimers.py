"""signtimers.py <copy> <x> <z> <r> <seconds>: signed stones near a place: +0x40 song timer, +0x44 brightness, +0xa0 has a sign, +0xa1 switched off; prints changes."""
import sys,time; sys.path.insert(0,'.')
from procmem import *
n=int(sys.argv[1]); X,Z,r,T=map(float,sys.argv[2:6]); c=C(n); L=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); g=int(re.findall(r'game object ([0-9A-F]+)',L)[-1],16); b=c.q(g+0x1f0); S=[]
for i in range(c.rd(b+0x4038,4)[0]+256*c.rd(b+0x4039,1)[0]):
    p=c.q(b+0x38+8*i)
    if p:
        x,y,z=c.f(p+0x90,3)
        if (x-X)**2+(z-Z)**2<r*r: S.append((p,x,z))
t0=time.time(); last={}
while time.time()-t0<T:
    for p,x,z in S:
        a,bb=c.f(p+0x40,2); v=(a>0,c.rd(p+0xa0,2).hex())
        if last.get(p)!=v: last[p]=v; print('%5.2f s stone %.1f %.1f timer %.2f bright %.2f sign/off %s'%(time.time()-t0,x,z,a,bb,v[1]))
    time.sleep(.02)
