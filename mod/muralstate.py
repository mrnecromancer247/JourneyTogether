"""muralstate.py <seconds> <x> <z>: stones within 9 m in every copy (. switched off, - dark, # lit, o not there yet), murals and places, printed at every change."""
import sys,time; sys.path.insert(0,'.')
from procmem import *; from found import state,bits
T,X,Z=map(float,sys.argv[1:4]); cs={n:C(n) for n in (1,2,3,4)}; t=time.time(); last={}
while time.time()-t<T:
    for n,c in cs.items():
        b=c.q(c.g+0x1f0); r=[]
        for p in struct.unpack('<2048Q',c.rd(b+0x38,16384))[:struct.unpack('<I',c.rd(b+0x4038,4))[0]]:
            if p:
                o=c.rd(p,0xb0); x,y,z=struct.unpack_from('<3f',o,0x90)
                if (x-X)**2+(z-Z)**2<81: r.append((round(x,1),'o' if not o[0xa0] else '.' if o[0xa1] else '#' if struct.unpack_from('<f',o,0x40)[0]>0 else '-'))
        m=c.f(c.barn+0xc0,3); s=(''.join(v for _,v in sorted(r)),bits(state(c.rd(c.q(c.g+0x170),0x1400))[0]))
        if last.get(n)!=s: last[n]=s; print('%5.2f copy %d stones %s murals %s at %s'%(time.time()-t,n,s[0],s[1],[round(v,1) for v in m]),flush=True)
    time.sleep(.04)
