"""grow.py <seconds>: every change of the scarf length (now, and charge) and of the found symbols in all copies."""
import sys,time; sys.path.insert(0,'.')
from procmem import *; from found import state,bits
cs={n:C(n) for n in (1,2,3,4)}; last={}; t=time.time()
while time.time()-t<float(sys.argv[1]):
    for n,c in cs.items():
        d=c.q(c.g+0x170); r=c.rd(d,0x1400); v=(struct.unpack('<3i',c.rd(c.barn+0x118,12)),struct.unpack_from('<2I',r,0x28),bits(state(r)[1][2]))
        if last.get(n)!=v: last[n]=v; print('%5.2f copy %d length/charge %s counters %s symbols %s'%(time.time()-t,n,v[0],v[1],v[2]),flush=True)
    time.sleep(.02)
